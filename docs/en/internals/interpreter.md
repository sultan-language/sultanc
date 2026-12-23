[العربية](../../ar/internals/interpreter.md) | **English**

# The SultanC Interpreter

`sultanc run file.sn [-- args]` (also `interpret`) runs a program without producing an executable.
The interpreter executes the same verified MSIR that the Native and LLVM backends compile, including
the same std sources: there is no interpreter-only std and no forked std path. This page explains the
interpreter's design, its memory model and its bridges to the host, and is written for compiler
contributors. The sources are in `compiler/sultanc_interpreter/`.

The interpreter has one entry, the process's memory and one loop, as established interpreters keep
the run of a program apart from the loop that executes it. `run` executes the program's LLVM form on
the process's memory. The program reaches the interpreter as it reaches the native backends: in the
LLVM form, after the optimization pipeline at the requested level, with its 128-bit integers on 64-bit
words. An assembler turns each function into a code object of register instructions, and the register
loop runs them on the host's own memory with the layouts the compiled program has, as LLVM's
interpreter runs LLVM IR (`llvm/lib/ExecutionEngine/Interpreter/Execution.cpp`).

Compile-time evaluation does not run here: the type checker evaluates compile-time code on typed values
of its own, before lowering ([Compile-time evaluation](../reference/comptime.md), "How evaluation works").

| File | Role |
|---|---|
| `interpreter.sn` | the entry: a run's preparation (assembly, startup data) |
| `eval.sn` | the register loop (`شغل_مضيف`) |
| `code/code_object.sn` | code objects, the assembled program, the line information |
| `code/assembler.sn` | MSIR's LLVM form to code objects; the program's static data |
| `instructions/definitions.sn` | the register instructions, defined once: number and operands |
| `instructions/integer.sn`, `float.sn`, `calls.sn` | the register instructions' integer, float and outgoing-call work |
| `instructions/float_software.sn` | the float implementation compile-time evaluation uses, and the register loop for what IEEE 754 does not make one instruction (the saturating conversions at any width, minimum, maximum, fma, the rounding modes), computed on the raw bits and bit-identical to the hardware instructions ([Type System](../reference/type-system.md), "Float operations"); the register loop adds, subtracts, multiplies, divides, compares and takes f64 square roots with the host's own instructions, which IEEE 754 makes correctly rounded on every host |
| `memory/memory.sn` | the memory interface: whether `run` executes programs on this host's memory |
| `memory/host.sn` | process memory: width-exact loads and stores, atomics, regions, static data |
| `execution/thread_state.sn` | per-thread state: frames, contexts (a thread's, a task's) and their regions |
| `execution/threads.sn` | the program's threads on host threads, and failures on them |
| `execution/host_externs_generated.sn`, `host_environment.sn` | the host side of the bridges: the generated foreign-call table, the startup environment |
| `execution/host_memory.sn`, `host_dynamic.sn`, `load_libraries.sn` | host memory and the host's error codes, C functions found at run time, the `-l` libraries |
| `execution/host_requirements.sn` | what only an executable runs (the driver then runs the program as one) |
| `runtime_failures.sn`, `diagnostic_translation.sn` | a run's failures and how they are written |

## Running a program (`run`)

### Code objects

The assembler (`code/assembler.sn`) builds one code object per function the program needs, as an
established interpreter's assembler builds a function's code object from its instruction sequence: its
code, the registers a frame of it needs, the bytes of local memory its frames take, its parameters'
registers, and one line-information record per MSIR instruction (its function, block, instruction,
debug location and source origin), which a failure is reported at. What each operation and primitive
computes is the LLVM provider's lowering of it (`sultanc_codegen_llvm/src/lowering/lowering.sn`), which the
assembler follows operation by operation.

**Register form.** An instruction names its operands as registers of the frame (`ADD A B C` is
`R[A] := R[B] + R[C]`), never an implicit stack slot. MSIR is in SSA form
(each value is assigned once per execution of its definition), so each value is the register of its
number and nothing is moved to be computed on. A register holds a scalar (an integer of up to 64 bits,
zero-extended; a float's bits; an address) or, for a structure, an array, a vector type or a 128-bit
integer, the address of its bytes in a slot of the frame's local memory, as the LLVM provider holds
such a value by address with an alloca of its own. The instructions are defined once
(`instructions/definitions.sn`: number, operands, meaning), as established interpreters define theirs
in one table.

**Constants and control.** A scalar constant is set once per call, at the start of the block that
covers its uses: the nearest common dominator of the blocks that read it, moved up the dominator tree
out of loops, as global code motion places an instruction (Click, PLDI 1995). A call therefore sets
only the constants of the blocks it reaches, never a function's whole table. A text constant is built
at the start of each block that reads it, as the provider does. A switch whose tags are dense (at
least 4 cases, `cases * 100 >= range * 10`, the native backend's jump-table policy) goes through a
table indexed by the tag; any other switch compares its cases in order. A block's code follows its terminator's branches by code position, and the arguments a
branch gives its target's parameters are a parallel copy on that edge (the provider's PHIs, one per
predecessor edge). A compare whose only use is the block's conditional branch is fused with it.

**Immediate operands.** A scalar constant of at most 64 bits that is the operand of a fused 64-bit
compare (on either side; on the left the predicate is mirrored), of a 64-bit checked add or subtract,
or of a 64-bit wrapping add, is held in the instruction as an immediate word, as a machine's
instruction set gives its compares and adds an immediate form (x86-64 `cmp r, imm`, ARM64
`cmp x, #imm`). A constant every use of which is held that way is never set in a register, so a
function such as a recursive `fib`, whose constants are all compare and subtract operands, sets no
constants per call.

**One instruction per operation.** The assembler chooses the instruction an operation needs once, so
the loop never decides it again: a 64-bit compare is one instruction per predicate (eq, ne, ult,
ule, slt, sle; ugt, uge, sgt and sge swap the operands), and a 64-bit division or remainder one per
kind, as a code generator emits a separate opcode per operation and LLVM's interpreter splits
`icmp` by predicate (`executeICMP_EQ`, `executeICMP_ULT`, ...). Other widths take the general
instruction, which reads the width and the predicate. An overflow intrinsic's `{T, i1}` pair whose
every use reads a member is held in two registers, the result and the flag, and each
`extractvalue` is a copy of one of them, as LLVM's interpreter holds an aggregate as a value
(`GenericValue::AggregateVal`); a pair used whole stays in memory.

**Static data.** The program's globals, static closure environments and trait tables are laid out in
the process's memory before it starts, as the provider declares them (a scalar its initializer, a text
its header over static bytes, a vector its header over a static array; an environment's function,
count 2^62 and destructor; a table's destructor, size, alignment and methods). A function value is a
closure environment whose word 0 holds its function's handle (a tagged function number) where native
code holds a code address. External data the program declares is the host's, found by its loader; the
startup globals (`sultanc.bootstrap.argc/argv/envp`) are set as the native entry sets them
(`sultanc_codegen_llvm/src/back/entry.sn`), and on Windows the command line std reads through
`GetCommandLineW` and `CommandLineToArgvW` is the program's own.

### The loop

The register loop (`eval.sn`, `شغل_مضيف`) reads an instruction's number and dispatches with one switch,
as established interpreters do. A call pushes a frame on the thread's stack of frames and continues in
the callee; a return pops it and copies an aggregate result to the caller's slot. The stack of frames
keeps its slots once grown: a call takes the slot at the current depth and a return gives it back, as
an interpreter keeps its call records in one stack of slots rather than allocating one per call. The host stack does
not grow with the program's calls. A frame's registers and local memory are one region's, each frame
on top of its caller's, in one contiguous stack per thread. A region is reserved, not committed; a call past its end is the program's stack overflow,
reported as an executable reports it (status 1).

Allocation, growth and release call the program's own allocation providers (std `os/allocation.sn`) as
ordinary calls of the program, where the provider emits them: std's allocator and its counters run as
they do compiled. A trap ends the run with a failure at the instruction's site.

### Memory

The program runs on the process's memory (`memory/host.sn`): a load and a store are one host access
of the exact width, a getelementptr is the base plus the DataLayout's offsets, an alloca is the
frame's local memory, as in LLVM's interpreter (`visitAllocaInst`, `executeGEPOperation`,
`LoadValueFromMemory`, `StoreValueToMemory`). Atomic operations are host atomic operations,
sequentially consistent as the LLVM provider lowers every ordering. Raw kernel calls are the host's,
except `exit_group` on the main thread, which ends the run with its status.

### Threads and tasks

Each thread has a state of its own (`execution/thread_state.sn`), as established interpreters keep one
per thread: its running context (a stack of frames and its region), its suspended task contexts
and its loader. A thread of the program runs on a host thread of its own, in parallel, with no lock
around the loop: what the threads share is the program's own memory, which they synchronize as the
compiled program does. A thread's frames keep their local memory on its own host stack, which is
the stack the program gave it (std's thread-stack slot), as compiled frames do: the address of a
local names the running thread as in an executable, which std's per-thread allocation caches rely
on (`os/allocation.sn`, `مخبأ_من_عنوان_مكدس_مخصص`). The state is made before the host thread starts
and the host thread's entry binds it and runs the loop:

- on Linux and Android, the host thread is the program's own `clone` (its flags, its stack and its tid
  cells, so the kernel writes and clears the program's tid cell and join works unchanged), whose child
  runs the loop;
- on macOS and Windows, libpthread or kernel32 start it from the C entry the program made of a closure:
  the foreign call that passes that entry gets a host C entry in its place. Windows commits a thread's stack
  one guard page at a time, so the host entry first reads the stack's pages in order down to the frames'
  local memory, as the prologue of a function with a large frame does (`memory/host.sn`,
  `ثبت_صفحات_مكدس_مضيف`).

A trap on a program thread ends the process with status 101, writing the failure as the driver writes
a main-thread one. The async package's tasks are contexts of the thread: the context switch sets the running
context aside under a token and continues in another, as a coroutine has a stack of frames of its own.

### C functions

An extern call passes its arguments to the host function where the platform's C convention puts
them: one of the generated table's (below) on Windows and macOS, else one the host's dynamic loader
finds (see "Dynamic C functions"). The assembler asks the target's foreign ABI plan for each extern
(`حل_خطة_واجهة_دالة_خارجية_للهدف`, the plan the native backends lower the same call with) and turns it
into moves: a word to an integer or a float register or a stack slot, a record's bytes split into
registers and stack slots, the address of a copy for a record passed indirectly, the caller's slot for
a record returned through memory. A pointer is the address the program holds. A narrower integer is
extended as C passes it, and a narrower result is masked. A call shape at an address takes the C
function's address from its first argument, as C calls through a function pointer. A variadic call
places its variadic arguments by the target's variadic rule
(`طبق_حججا_متغيرة_على_خطة_خارجية_للهدف`, as LLVM's calling-convention tables do): on the stack, each
in an 8-byte slot, on Apple arm64; in x registers, named arguments too, on Windows on Arm; as
prototyped arguments elsewhere, with `AL` counting the vector registers on System V x86-64.

**Calls between program functions.** An argument of a direct call that nothing else reads, defined
in the call's block with no call or allocation in between, is computed in place: in the callee's
parameter register above the caller's frame, as a register machine's code generator computes
arguments into the registers the callee takes them in, so the call copies none of them. The assembler
assembles such a function twice, the first time to learn its frame's size, where the callee's frame
begins. A reserve of registers past each context's limit keeps those writes inside the region until
the call checks the callee's frame fits.

**Callbacks.** C calls a `@@c_abi` function at the address `c_function_address` gives it: one of a
fixed pool of host C entries (16 that return an integer, 16 that return a float), bound at run time
to that function, as an interpreter that writes no code at run time gives C static trampolines (the
closure trampolines libffi keeps where code cannot be written at run time). `c_function_address(f)`
is a function constant, and a constant naming a `@@c_abi` function assembles to the instruction that
binds its entry when its block runs (`تع_مدخل_رجوع`). An entry takes every argument register of the
convention and its first 16 stack words, finds the calling thread's state from an address on its own
stack (each thread records its state with the top of its host stack while its loop runs), reads the
function's arguments where its C plan puts them, runs the function in the loop and returns its
result. On Windows x64, where C passes arguments by position, a callback takes integer and pointer
arguments only.

### Startup data

The program's `argv` is its source path followed by its arguments; the first `--` after the source
only separates them. On Unix hosts its `envp` is the interpreter's own startup environment, entry for
entry, as an `exec` would pass it (`execution/host_environment.sn`). Both are tables in the program's
static data behind the canonical startup symbols (`sultanc.bootstrap.argc/argv/envp`) that std reads. std's auxv use is
`/proc/self/auxv` through ordinary system calls. On Windows std reads the command line through
`GetCommandLineW` and `CommandLineToArgvW`, which the foreign-call bridge answers with the program's
own arguments.

The program's current executable (`std.env.executable`) is the
interpreter's own path when interpreted. A program that starts a copy of itself
(`tests/*/stdlib/behavior/fs_lock.sn`) therefore runs that path with `interpret`, its source and `--`
before its own arguments, on every host.

## Host bridges

### The kernel bridge (Linux)

std's Linux code issues raw system calls. On the process's memory a raw system call is the host's
own, with the program's words (`instructions/calls.sn`): a pointer is the address the program holds,
and the kernel reads and writes the program's own bytes.

A fork-like `clone` therefore forks the interpreter. The child interpreter continues with the child's
path (close descriptors, `execve`, report a failure through the pipe, `exit`), so `std.process.child`
works as in an executable, and so does a streaming child of `std.process.command`: its pipes are
ordinary descriptors, and the SIGPIPE mask calls around a write to its input are the host's own
calls too. `exit_group` on the main thread ends the interpretation cleanly with the status.

Raw machine-memory words (`بدائي_اقرأ_ذاكرة_الآلة`, used by std's allocation provider on pages it
mapped) are host loads and stores of the program's addresses, as native code does. Like native code,
nothing checks such an address.

### The foreign-call bridge

On Windows and macOS, and for a program's own C functions on every host with a loader, an extern call
runs the host function through a generated table (`tools/generate/generate_host_externs.py` to
`execution/host_externs_generated.sn`). Every extern that std declares for the platform is
re-declared with its library and the same C type std gives it. A SultanC executable declares each
import once, and the LLVM backend rejects a second declaration of a different type, so every pointer
is spelled `*u8`, which is the same C type. The host loader binds the functions as for any
executable: the C functions are registered statically, in a host-function table.

Each argument is the word it is: an integer passes as is, a pointer as the host address the program
holds (`instructions/calls.sn`). The interpreter answers one group of externs itself: on Windows,
`GetCommandLineW`, `CommandLineToArgvW` and the `LocalFree` of its table give the program's own command
line, not the compiler's. errno (macOS, through `__error`) and the last-error code (Windows, through
`GetLastError`) are the host thread's own (`execution/host_memory.sn`).

**The generator rule.** `generate_host_externs.py` fails, naming the declaration, when std declares
an extern for macOS, Windows or WASI that the interpreter cannot call:

- a parameter or result that is neither an integer nor a pointer (a float, a record by value);
- a pointer result or a pointer-bearing record argument that the generator's list of contract-bounded
  externs (`SHIMS`) does not name;
- an extern outside `library/std/os/platform/`, where it would escape the audit.

`generate_host_externs.py --check` also fails when the generated table is out of date.

### Hosts that do not run programs

`run` executes programs on the hosts whose memory it runs them on: Linux and Android on x86-64 and AArch64,
macOS, and Windows on x86-64 and AArch64 (`memory/host.sn`). On FreeBSD it builds and runs every program as
an executable (`execution/host_requirements.sn`).

A wasm32-wasi compiler (`sultanc` under a WASI runtime or a browser shim) does not run programs: there the
compiler is a WebAssembly module, and a program's addresses would be its linear memory's. `sultanc run`
reports `SULTANC-TARGET-HOST-UNAVAILABLE`, and a native compiler runs the program. Such a host cannot start a
process either, so a program that only an executable runs (imported C files, `-l` libraries, C functions the
interpreter cannot call) is reported first as `SULTANC-RUN-NEEDS-PROCESS`, naming that part.

### Dynamic C functions

A C function that the program declares itself (`extern "libm.so.6" def pow(…)`,
`extern def labs(…)`) is not in the generated table. The bridge finds it at run time and calls it at
its address (`execution/host_dynamic.sn`, wired in `instructions/calls.sn`): it opens the library with
dlopen, finds the function with dlsym and calls it with the moves of its plan (below).

**Lookup.** The declared library is opened once and kept: `dlopen(name, RTLD_NOW)` on Linux and
macOS, `LoadLibraryW` on Windows. The function is found with `dlsym` or `GetProcAddress` once per
extern and cached by its ID. A declaration without a library is looked up in the process's global
scope (`dlsym(RTLD_DEFAULT)`), then in the platform C libraries: `libc.so.6` and `libm.so.6`;
libSystem; `msvcrt.dll`, `ucrtbase.dll` and `kernel32.dll`.

**The call.** The bridge calls a C function through a few call shapes at an address
(`extern def … = "*"`), declared for each host in `execution/host_dynamic.sn`. Each takes every
argument register of the convention (System V x86-64: six integer and eight float registers;
AAPCS64: eight and eight; Windows x64: the four positional slots) and 32 stack words, and they differ
only in their result: one integer, one float, two integers, two floats, an integer and a float, four
floats (an AAPCS64 homogeneous aggregate), or a record returned through memory, whose address goes in
the indirect-result register (`x8` on AAPCS64, the first argument register on x86-64). The plan's
moves fill the registers and the stack words, and the result's parts are stored in the caller's slot.
On System V x86-64 a shape is variadic after the address, so `AL` holds the vector-register count a
variadic callee needs. Every backend lowers a call shape with the same foreign plan as any extern
call.

A program's own `raw_c_call`, the primitive for a call at a run-time address with a fixed register
image, runs as that primitive in the host. It takes a result witness (`u64` for the integer return register,
`f64` for the floating-point one), the address, eight integer words and eight floating-point words.

| ABI | Lowering |
|---|---|
| System V x86-64 | Native: the extern-call plan of `(u64 x8, f64 x8)`, `CALL r11` with `AL = 8`. LLVM: every word a variadic argument (the same registers as a prototyped call: six integer registers then the stack, `xmm0` to `xmm7`; `AL` set) |
| AAPCS64 (Linux, Apple, Windows on Arm) | Native (Darwin) and LLVM: the prototyped `(i64 x8, double x8)` call, `BLR x16`. No variadic argument is passed, so Apple's rule that variadic arguments go on the stack never arises: a variadic callee (`snprintf`) receives its fixed arguments in registers |
| Windows x64 | LLVM: positional words, the first four as `double` variadic arguments (the Win64 variadic rule puts each in `xmm k` and copies it to `rcx`/`rdx`/`r8`/`r9`, so an integer or a float parameter finds the same bits), the next four on the stack |
| wasm32 | rejected at selection (no callable addresses) |
| Stage0 | System V x86-64 and AAPCS64, as LLVM |

The primitive needs `unsafe`.

**Supported signatures.** Every parameter and the result is an integer of any width (narrower ones
are sign- or zero-extended to 64 bits as C passes them, and a narrower result is masked), a boolean,
a pointer, `f32`, `f64` or a record by value, or the result is void; a variadic declaration
(`"snprintf...3"`) adds arguments of those types after its fixed ones. A pointer argument is the
address the program holds, and a pointer result is the address the function returns. The stack
arguments may take up to 256 bytes, and a record returned through memory up to 256 bytes.

A signature past those limits, or one the target's foreign plan rejects, is reported as
`SULTANC-INTERPRETER-UNSUPPORTED-EXTERNAL-CALL` with reason
`interpreter.runtime.external-signature-unsupported`. A library that cannot be loaded and a missing
function have their own reasons: `external-library-not-loaded`, with the loader's message, and
`external-symbol-not-found`.

**Linux and the static compiler.** The native Linux compiler is a static executable without the C
library, and a process that the kernel started without a dynamic loader cannot load glibc soundly:
`libc.so.6` needs ld.so's own state (its TLS setup, IFUNC resolution from ld.so's CPU features, the
link map). A small ELF loader in SultanC, reading shared objects for their dynamic imports, would
work only for objects with no such dependency, never for libc or libm, and would be a
second dynamic linker to maintain. The interpreter therefore calls dynamic C functions only where the
host provides a loader: a static executable cannot dlopen.

- A compiler that the system's dynamic loader started (an LLVM-enabled build, linked against libLLVM,
  so the C library is in the process) finds `dlopen`, `dlsym`, `dlerror` and `__errno_location` in
  the C library already mapped into it (`/proc/self/maps`, then that library's ELF dynamic symbol
  table: glibc 2.34 and later and musl define them in libc, older glibc in libdl).
- A static compiler has no loader: `sultanc run` builds and runs such a program as an executable
  (`execution/host_requirements.sn`), as it does for imported C files. A compiler linked against the
  C library (`-l c`) interprets it.

macOS and Windows executables always have a loader (libSystem's `dlopen`, kernel32's
`LoadLibraryW`). FreeBSD and Android compilers are static like the Linux one and do the same.

`tools/tests/interp_ffi_check.sh` runs `examples/{en,ar}/ffi/extern_call.sn` and
`tests/{en,ar}/runtime/ffi/libm_libc_calls.sn` (libm's `pow`, `ldexp`, `frexp` with an out-pointer
and `sqrtf`; libc's `strlen` and `snprintf`) natively and interpreted on Linux. It also runs them
under wine (`MODE=wine`, msvcrt) and checks their macOS imports (`MODE=macos`). In CI, whose compiler
is static, the test pair is an accept test.

`tools/tests/mac_interp_check.sh` runs the stdlib tests that meet host memory natively and
interpreted with `./build/sultanc` and prints a table of matches and differences, with the
interpreted stderr of each difference. It is plain POSIX sh for macOS's bash 3.2 and zsh, and writes
only under `build/tmp/`.

## Performance reference

The interpreter never asks a backend for code: the word-code machine engine that earlier releases tried
first ran the Native backend's instruction selection, and it was removed. Constants are operands of
their function (msir-and-codegen.md, "MSIR text form").

## Checking the interpreter against native code

`tools/tests/interp_sweep.sh` builds every example (`examples/{ar,en}`) and every run or differential
test (`tests/{ar,en}`) natively, runs it, and runs the same source with `sultanc run`, with the same
stdin (`/dev/null`), arguments and environment. It compares stdout, stderr and the exit status.

```sh
SC=build/sultanc bash tools/tests/interp_sweep.sh            # everything
SC=build/sultanc bash tools/tests/interp_sweep.sh examples/en/basics/hello.sn
```

The sweep takes about 30 minutes on 3 jobs, too long for `ci_run.sh`. The runner's differential tests
(`// اختبار: تفاضلي`) are the CI subset ([Tests](../contributing/tests.md)). The programs that do not
match natively are only those over the time limit: the slow allocator-counter loops
(`*rss_flat.sn`, the drop loops) and `examples/*/crypto/signatures.sn`. The sweep also skips the
files that are not programs, such as the modules of multi-file examples and the C extern example.

The Windows interpreter (`--target=x86_64-windows-msvc`, run under wine) agrees with the native Windows
executable on the `examples/en` programs except `signatures.sn` (time). On `tests/{ar,en}/stdlib`,
with the slow `*rss_flat.sn` loops left out, it agrees except `process_kill.sn`, which uses Unix-only
std names and does not build for Windows.

## Limitations

- Speed. The register loop calls a function for the integer and float work of most instructions and
  reads each operand through the code word that names it; it dispatches with one switch, not
  threaded code.
- Callbacks. A callback takes its arguments in registers and up to 16 stack words, no record by
  value in either direction, and no float on Windows x64; the pool binds at most 16 functions per
  result register; C may call it only on a thread the program started (C's own threads have no
  thread state). The address of a `@@c_abi` function written in static data (a global's initializer)
  is not a pool entry.
- macOS. The foreign-call bridge, including dynamic C functions, is built and import-audited for
  `arm64-darwin` and `x86_64-darwin`. The import audit does not run the bridge; Windows under wine
  exercises the same calls and dynamic calls on Linux.
- A program's own C functions need a dynamic loader in the interpreter's process. A static Linux,
  FreeBSD or Android compiler runs such a program as an executable (see "Dynamic C functions"). The
  CI compiler is static, so CI only checks the test pair, and `tools/tests/interp_ffi_check.sh` runs
  it.
- Hosts. The C calls of `tests/{en,ar}/runtime/ffi/c_*.sn` (variadic calls with stack arguments,
  records by value, a callback, functions found with `dlsym`) have run on x86-64 Linux. The AArch64,
  Apple and Windows placements come from the same foreign plan as the native backends' calls and are
  type-checked for each target, but have not run on those hosts.

## See also

- [MSIR and Native Code Generation](msir-and-codegen.md)
- [Compiler Architecture](compiler-architecture.md)
- [Safety Flow](safety-flow.md)
- [Platform Dependencies](../reference/platform-dependencies.md)
- [Tests](../contributing/tests.md)
