[العربية](../../ar/internals/interpreter.md) | **English**

# The SultanC Interpreter

`sultanc run file.sn [-- args]` (also `interpret`) runs a program without producing an executable.
The interpreter executes the same verified MSIR that the Native and LLVM backends compile, including
the same std sources: there is no interpreter-only std and no forked std path. This page explains the
interpreter's design, its memory model and its bridges to the host, and is written for compiler
contributors. The sources are in `compiler/interpreter/`.

The interpreter has one entry, one memory interface with two sides, and two loops over it, as
established interpreters keep the run of a program apart from the loop that executes it:

- **`run` executes the program's LLVM form on the process's memory.** The program reaches the
  interpreter as it reaches the native backends: in the LLVM form, after the optimization pipeline at
  the requested level, with its 128-bit integers on 64-bit words. An assembler turns each function into
  a code object of register instructions, and the register loop runs them on the host's own memory with
  the layouts the compiled program has, as LLVM's interpreter runs LLVM IR
  (`llvm/lib/ExecutionEngine/Interpreter/Execution.cpp`).
- **Compile-time evaluation (CTFE) runs on the checked heap.** It runs MSIR before the LLVM form in the
  checked loop, with an instruction budget, a frame budget and no host effects: evaluation can never
  reach the compiler's own memory. The same checked loop runs `run` on a host whose memory a program
  cannot run on (WASI, where the compiler is a WebAssembly module).

| File | Role |
|---|---|
| `interpreter.sn` | the entry: a run's preparation (assembly, startup data), the CTFE boundary |
| `eval.sn` | the loops: the register loop (`شغل_مضيف`) and the checked loop (`شغل_حلقة_مفسر`) |
| `code/code_object.sn` | code objects, the assembled program, the line information |
| `code/assembler.sn` | MSIR's LLVM form to code objects; the program's static data |
| `instructions/definitions.sn` | the register instructions, defined once: number and operands |
| `instructions/integer.sn`, `float.sn`, `calls.sn` | the register instructions' integer, float and outgoing-call work |
| `instructions/checked.sn`, `checked_fast_paths.sn` | the checked loop's handlers and fast paths |
| `instructions/float_software.sn` | the float implementation compile-time evaluation uses, and the register loop for what IEEE 754 does not make one instruction (the saturating conversions at any width, minimum, maximum, fma, the rounding modes), computed on the raw bits and bit-identical to the hardware instructions ([Type System](../reference/type-system.md), "Float operations"); the register loop adds, subtracts, multiplies, divides, compares and takes f64 square roots with the host's own instructions, which IEEE 754 makes correctly rounded on every host |
| `memory/memory.sn` | the memory interface: which side a run takes |
| `memory/host.sn` | process memory: width-exact loads and stores, atomics, regions, static data |
| `memory/checked.sn` | the checked heap, places, byte views |
| `execution/thread_state.sn` | per-thread state: frames, contexts (a thread's, a task's) and their regions |
| `execution/threads.sn` | the program's threads on host threads, and failures on them |
| `execution/execution_state.sn`, `calls.sn`, `control_flow.sn`, `primitives.sn` | the checked loop's state, calls, edges and primitives |
| `execution/host_calls.sn`, `host_kernel_generated.sn`, `host_externs_generated.sn`, `host_environment.sn` | the host side of the bridges |
| `execution/foreign_calls.sn`, `host_memory.sn`, `host_dynamic.sn` | the foreign-call bridge: the checked side's marshalling, host memory, C functions found at run time |
| `values.sn` | the checked loop's values |

## Running a program (`run`)

### Code objects

The assembler (`code/assembler.sn`) builds one code object per function the program needs, as an
established interpreter's assembler builds a function's code object from its instruction sequence: its
code, the registers a frame of it needs, the bytes of local memory its frames take, its parameters'
registers, and one line-information record per MSIR instruction (its function, block, instruction,
debug location and source origin), which a failure is reported at. What each operation and primitive
computes is the LLVM provider's lowering of it (`backend/provider/llvm/lowering.sn`), which the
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
(`backend/provider/llvm/entry.sn`), and on Windows the command line std reads through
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
  the foreign call that passes that entry gets a host C entry in its place.

A trap on a program thread ends the process with status 101, writing the failure as the driver writes
a main-thread one. std.async's tasks are contexts of the thread: the context switch sets the running
context aside under a token and continues in another, as a coroutine has a stack of frames of its own.

### C functions

An extern call passes its arguments as the words they are (a pointer is the address the program
holds) to the host function: one of the generated table's (below) on Windows, macOS and WASI, else one
the host's dynamic loader finds (see "Dynamic C functions"). A narrower integer is extended as C
passes it, and a narrower result is masked. A call shape at an address takes the C function's address
from its first argument, as C calls through a function pointer. A variadic call passes its arguments
after the fixed ones as the host's convention does where the register image can: as prototyped ones
on Linux AArch64 and Windows x64, in x registers on Windows on Arm. Apple arm64 puts variadic arguments
on the stack and System V x86-64 counts a variadic float in AL, so those calls run in an executable.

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
closure trampolines libffi keeps where code cannot be written at run time). An entry takes the C
argument registers, finds the calling thread's state from an address on its own stack (each thread
records its state with the top of its host stack while its loop runs), runs the function in the loop
and returns its result. On Windows x64, where C passes arguments by position, a callback takes
integer and pointer arguments only.

## Compile-time evaluation and the checked loop

The sections below describe the checked loop: compile-time evaluation, and `run` on WASI.


### Dispatch

The loop borrows the verified program for the whole run, and each step borrows the current
instruction in place, with no copy of the instruction or of the block: dispatch runs directly on
the program's code. Frames live in a heap-allocated stack
(`حالة_تنفيذ_مفسر.المكدس`), so interpreted recursion never uses the host stack. A popped frame's slot
table is reused by the next call. Each frame owns one slot per MSIR value ID and a table of local
storage cells.

**Per-function facts.** The first call of a function builds its descriptor (`واصف_دالة_مفسر`,
`execution/execution_state.sn`): the slot count, the entry block, the parameter value IDs, and a
numeric descriptor per value ID with the width, signedness and kind (integer, character, float or
reference) resolved from its type through the registry. Handlers read an operand's width and sign from the descriptor table instead of
walking the type registry on every arithmetic and comparison instruction, which profiles showed to
be a fifth of the work.

**Reused frames and registers.** A returned frame keeps its slot table and its local cells at its
stack position, and the next activation there reuses them (`ادخل_إطار_دالة_مفسر`), so a warm call
allocates nothing. Verified MSIR defines every value before its uses, so stale slots need no
clearing, just as a register VM's registers do not. A SultanC call reads each argument straight from
the caller's slot into the callee's parameter slot (`نفذ_نداء_سلطان_مباشر_مفسر`,
`execution/calls.sn`). An edge stages its operands in one vector that the state reuses
(`حجج_الحواف`) instead of allocating a vector per edge.

**Native integer arithmetic.** Multiply, divide and shift evaluate with the host's own 64-bit
operations (`ضرب_خام_مفسر`, `اقسم_خام_طبيعي`, `ازح_يسارا_خام_مفسر`), masked to the operand width,
instead of one shift-and-add or restoring-division step per bit of the width.

**Fast paths.** The dispatch loop runs the instructions that a program executes most through
specialized handlers (`instructions/checked_fast_paths.sn`). They cover integer constants, arithmetic, comparison and conversion, loads
and stores through the common places, element-place formation, index extraction, the length and
append primitives, reference and place conversions, and branches. Each runs in one step: operands
are read in place, width and sign come from the descriptor table, the result is written straight
into its slot and the instruction pointer advances. A whole block's covered instructions and its
terminator run in an inner loop that does not re-derive the active frame and block each step.

An instruction that a fast path does not cover (another operand shape, a value not where it expects
it, an operation that would trap) changes nothing and falls through to the checked handler, which
executes it and reports any failure. CTFE always takes the checked path, which counts every
instruction against its budget.

**Recursion limit.** Unbounded recursion stops at 250 000 live frames instead of growing until the
host runs out of memory. A native program overflows its 8 MiB stack at a comparable depth, and the
interpreted program stops as that executable does (docs/en/reference/errors.md, "Runtime checks"):
the frame "the program stopped", then `stack overflow: the call stack ran out of space` in the
program's language, and status 1 (`اكتب_فيض_مكدس_مفسر`, on the main thread from the driver and on a
thread from `diagnostic_translation.sn`). Compile-time work that runs out of depth keeps its
compile-time diagnostic (reason `comptime.call-depth-exceeded`).

### Memory

Values are semantic (integers are raw bit patterns, records and tuples are member lists), but
storage follows the native model.

- A vector, slice or text value is a handle to one heap buffer (`قيمة_تشغيل.مخزن`), as a native value
  is a pointer to its storage. Copying the value copies the handle, and MSIR ownership (drop
  elaboration and the per-type glue every backend runs, [Ownership and Destruction](../reference/ownership.md))
  decides who releases it. Buffers of `u8` and text store raw bytes.
- `append` appends in place (amortized O(1)), and the release primitive frees the buffer. Each buffer
  keeps the vector's capacity as native code keeps it in the header: the growth policy's capacity for
  a literal, grown by append, raised by `reserve_exact`, and kept by pop and truncate.
  `capacity` therefore answers as it does in an executable. The length store of pop and
  truncate shortens a buffer by moving its kept elements into a new SultanC vector (O(kept), because
  the interpreter's own vectors only grow); a static buffer is copied first.
- A text literal is interned once per constant site and is static. It is never freed (the native
  allocator likewise ignores a literal's bytes), is copied before it grows, and is read-only.
- Boxes and closure environments are cells reused through free lists. Closure environments are
  reference counted exactly as the native header (count, destructor) counts them:
  `زيادة_مراجع_إغلاق`, `إنقاص_مراجع_إغلاق` and `مدمر_بيئة_إغلاق` run the same glue, so a captured owner is
  dropped when the last closure goes.
- Every slot has a generation. A stale handle (use after free, double release) is reported instead of
  reading reused storage.
- A place is a root (frame cell, global, box cell or buffer element) and a projection path.
  Projections never cross a handle: an element place is re-rooted at its buffer when it is formed, as
  native code reads the data pointer. Writes mutate in place.

Long-running programs therefore have bounded memory. An allocate-and-drop loop and a
closure-creating loop keep a flat resident set.

### Startup data

The program's `argv` is its source path followed by its arguments; the first `--` after the source
only separates them. On Unix hosts its `envp` is the interpreter's own startup environment, entry for
entry, as an `exec` would pass it. Both are materialized in interpreter buffers behind the canonical
startup symbols (`sultanc.bootstrap.argc/argv/envp`) that std reads. std's auxv use is
`/proc/self/auxv` through ordinary system calls. On Windows std reads the command line through
`GetCommandLineW` and `CommandLineToArgvW`, which the foreign-call bridge answers with the program's
own arguments.

The program's current executable (`std.env.executable`) is the
interpreter's own path when interpreted. A program that starts a copy of itself
(`tests/*/stdlib/behavior/fs_lock.sn`) therefore runs that path with `interpret`, its source and `--`
before its own arguments, on every host.

## Host bridges

### The kernel bridge (Linux)

On process memory a raw system call is the host's own, with the program's words (see "Memory" under
"Running a program"). On the checked heap, below, the bridge stages what the kernel reads and writes.

std's Linux code issues raw system calls. A call that std's contract table
(`std/os/platform/unix/linux/syscalls/operations.sn`) describes keeps its authenticated path: every
buffer is checked against the attested signature, staged, and only the transfer the contract allows
is copied back.

Any other raw call (a user program's own, `clone`, `execve`, `waitid`, `mmap`, socket options, `poll`
and so on) is marshalled from its runtime values, the way libffi marshals a foreign
call. Integers pass as words and a null pointer as 0. A pointer to integer storage (a `u8` or integer
vector from the referenced element on, or one integer variable) passes as the address of a host copy
of those bytes, with slack after it. A pointer to a table of string pointers (`execve`'s argv and
envp) passes as a host pointer table. Copies that the kernel changed are written back.

A fork-like `clone` therefore forks the interpreter. The child interpreter continues with the child's
path (close descriptors, `execve`, report a failure through the pipe, `exit`), so `std.process.child`
works as in an executable, and so does a streaming child of `std.process.command`: its pipes are
ordinary descriptors, and the SIGPIPE mask calls around a write to its input are marshalled like
`clone`. `exit_group` ends the interpretation cleanly with the status.

Raw machine-memory words (`بدائي_اقرأ_ذاكرة_الآلة`, used by std's allocation provider on pages it
mapped) are read and written on the host through `/proc/self/mem`, as native code does. Like native
code, nothing checks such an address. The compiler's own sources cannot use the machine-memory
intrinsic, because the C Stage0 that compiles them has none. The wasm linear-memory primitives exist
only in wasm32 std paths. A host-target program reaches them only on a WASI host, where reads and
the memory size are answered from the module's memory (see "`run` under WASI").

### The foreign-call bridge

On Windows and macOS, and for a program's own C functions on every host with a loader, an extern call
runs the host function through a generated table (`tools/generate/generate_host_externs.py` to
`execution/host_externs_generated.sn`). Every extern that std declares for the platform is
re-declared with its library and the same C type std gives it. A SultanC executable declares each
import once, and the LLVM backend rejects a second declaration of a different type, so every pointer
is spelled `*u8`, which is the same C type. The host loader binds the functions as for any
executable: the C functions are registered statically, in a host-function table.

On process memory each argument is the word it is. On the checked heap the marshalling
(`execution/foreign_calls.sn`) follows libffi. Each argument becomes one word.

- An integer passes as is (a boolean as 0 or 1), and a null pointer as 0.
- A pointer into a host region passes the region's host address.
- A pointer to interpreter storage passes the address of a host copy of the bytes it designates:
  integer elements, or a record in its C layout (natural alignment, 8-byte pointers). The copy is
  read back when the callee changed it.
- A pointer to a table of pointers (`posix_spawnp`'s argv and envp) passes a host table of the
  addresses of each pointee's copy.
- A pointer result is the argument it aliases (`getcwd` returns its buffer), a pointer into a known
  host region, or a new opaque host region.

Host addresses and pointers are converted with `memmove` and `memcpy` and a zero count, which return
their first argument. Host copies live in host memory (`execution/host_memory.sn`: `HeapAlloc` on
Windows, `calloc` on macOS).

**Host regions** (`memory/checked.sn`, `منطقة_مضيف_مفسر`) are memory that the host returned to the program,
each a provenance-tracked place. The bytes are mirrored in one
interpreter buffer of fixed length (`u8` elements as bytes, wider integers as values, one record per
element for a record pointee), so every read and write through a pointer into the region is
bounds-checked like any buffer access. A read-only region's mirror is static, so a write through it
fails as a write to a literal does. Before a call that receives a region, its changed mirror bytes
are written to the host, and afterwards the mirror is read back. When the host frees a region
(`FreeEnvironmentStringsW`, the previous context given to `CertEnumCertificatesInStore`), its buffer
is freed with it, so a later use is a stale-handle report. An opaque region, a pointer whose extent no
contract gives, has no elements: it can be compared and passed back to the host, and any dereference
is out of bounds.

**errno and the last-error code.** The interpreter keeps errno (macOS) and the Win32 last-error code
(Windows) in a cell of its own. It hands the cell to the host before every foreign call and takes it
back afterwards, so the interpreter's own host work between the
program's call and its errno read cannot change the value.

**Shims** answer the externs whose results point into host memory with an extent that only their
contract gives.

| Host | Extern | Shim |
|---|---|---|
| macOS | `__error` | a pointer to the errno cell |
| macOS | `opendir`, `readdir`, `closedir` (and the `$INODE64` names) | an interpreter DIR stream; `readdir` copies the host's 64-bit-inode `struct dirent` (the layout `directories.sn` reads) into a buffer valid until the next `readdir` |
| macOS | `getaddrinfo`, `freeaddrinfo` | the list rebuilt in interpreter memory (one record per node, the name and socket address copied); the host list is freed at once |
| macOS | `dladdr` | the host's answer for an address in a host region, the names copied; interpreter storage is in no image (0) |
| Windows | `GetLastError`, `SetLastError`, `WSAGetLastError` | the last-error cell |
| Windows | `GetCommandLineW`, `CommandLineToArgvW`, `LocalFree` | the interpreted program's own arguments |
| Windows | `GetEnvironmentStringsW` | a read-only host region up to the empty string that ends the block |
| Windows | `GetAddrInfoW`, `FreeAddrInfoW` | as `getaddrinfo` (the record type std declares gives each member's offset) |
| Windows | `CertEnumCertificatesInStore` | a read-only record region for the `CERT_CONTEXT`, whose encoded-bytes member points to a region of `cbCertEncoded` bytes |
| WASI | `fd_read`, `fd_write`, `sock_recv`, `sock_send` | a host iovec array (u32 buffer address, u32 length), each buffer staged like any pointer argument |
| WASI | `args_sizes_get`, `args_get`, `environ_sizes_get`, `environ_get` | the interpreted program's own arguments and environment |
| WASI | `proc_exit` | ends the interpretation with the status |

**The generator rule.** `generate_host_externs.py` fails, naming the declaration, when std declares
an extern for macOS, Windows or WASI that the interpreter cannot call:

- a parameter or result that is neither an integer nor a pointer (a float, a record by value);
- a pointer result or a pointer-bearing record argument without a shim;
- a shim that the generator lists and `foreign_calls.sn` does not implement;
- an extern outside `library/std/os/platform/`, where it would escape the audit.

`generate_host_externs.py --check` also fails when the generated table is out of date.

### `run` under WASI

A wasm32-wasi compiler (`sultanc` under a WASI runtime or a browser shim) runs `sultanc run` in the
interpreter, as on every host. On WASI, std's I/O is
`wasi_snapshot_preview1` imports, and the generated table re-declares each of them with the same
import module and name. The wasm32-wasi compiler is also the bootstrap seed, so the table imports only
what the seed's WASI host implements (`bootstrap-wasm/runtime/wasi.c`, signatures checked in `bootstrap-wasm/wasm2c/module.c`). std's other
imports (sockets, links, `fd_filestat_set_size`, `path_filestat_set_times`) answer `ENOSYS` until that
host gains them. The compiler and its host copies share the module's one linear memory, so a
host address is a linear-memory address and a pointer is its u32 word (`host_memory.sn`). Host copies
come from std's allocator. The shims in the table above handle the iovec calls, the program's
startup strings and `proc_exit`. std reads the startup strings with the linear-memory read primitive,
which the interpreter answers from the module's memory. Growing, writing and copying linear memory
remain unsupported. A WASI host cannot start processes, so a program that only an executable runs
(imported C files, `-l` libraries, a variadic or `@@c_abi` function, a call at an address, or an
extern outside the table) is reported as `SULTANC-RUN-NEEDS-PROCESS`, naming that part. It never
takes the executable route.

### Dynamic C functions

A C function that the program declares itself (`extern "libm.so.6" def pow(…)`,
`extern def labs(…)`) is not in the generated table. The bridge finds it at run time and calls it at
its address (`execution/host_dynamic.sn`, wired in `foreign_calls.sn`): it opens the library with
dlopen, finds the function with dlsym and loads the argument registers from a prepared call
interface, as libffi's `ffi_call` does.

**Lookup.** The declared library is opened once and kept: `dlopen(name, RTLD_NOW)` on Linux and
macOS, `LoadLibraryW` on Windows. The function is found with `dlsym` or `GetProcAddress` once per
extern and cached by its ID. A declaration without a library is looked up in the process's global
scope (`dlsym(RTLD_DEFAULT)`), then in the platform C libraries: `libc.so.6` and `libm.so.6`;
libSystem; `msvcrt.dll`, `ucrtbase.dll` and `kernel32.dll`.

**The call.** `raw_c_call` is the compiler's one primitive for a call at a
run-time address with the platform C calling convention (a call through a C function
pointer). It takes a fixed register image: a result witness (`u64` for the integer return register,
`f64` for the floating-point one), the address, eight integer words and eight floating-point words.

| ABI | Lowering |
|---|---|
| System V x86-64 | Native: the extern-call plan of `(u64 x8, f64 x8)`, `CALL r11` with `AL = 8`. LLVM: every word a variadic argument (the same registers as a prototyped call: six integer registers then the stack, `xmm0` to `xmm7`; `AL` set) |
| AAPCS64 (Linux, Apple, Windows on Arm) | Native (Darwin) and LLVM: the prototyped `(i64 x8, double x8)` call, `BLR x16`. No variadic argument is passed, so Apple's rule that variadic arguments go on the stack never arises: a variadic callee (`snprintf`) receives its fixed arguments in registers |
| Windows x64 | LLVM: positional words, the first four as `double` variadic arguments (the Win64 variadic rule puts each in `xmm k` and copies it to `rcx`/`rdx`/`r8`/`r9`, so an integer or a float parameter finds the same bits), the next four on the stack |
| wasm32 | rejected at selection (no callable addresses) |
| Stage0 | System V x86-64 and AAPCS64, as LLVM |

The primitive needs `unsafe`, and only the interpreter uses it.

**Supported signatures.** Every parameter and the result is an integer of any width (narrower ones
are sign- or zero-extended to 64 bits as C passes them, and a narrower result is masked), a boolean,
a pointer, `f32` or `f64`, or the result is void. At most eight integer and eight floating-point
arguments are allowed (Windows x64: eight in all, by position). A pointer argument is marshalled by
the bridge's rules above (host copies of interpreter storage, host regions, pointer tables), and a
pointer result is an argument it aliases, a known host region or a new opaque region. errno is
exchanged around each call (Linux: through `__errno_location`, which is also shimmed to the
interpreter's errno cell).

A record passed or returned by value, or more arguments, is reported as
`SULTANC-INTERPRETER-UNSUPPORTED-EXTERNAL-CALL` with reason
`interpreter.runtime.external-signature-unsupported`. A library that cannot be loaded and a missing
function have their own reasons: `external-library-not-loaded`, with the loader's message, and
`external-symbol-not-found`. Variadic arguments cannot be declared, so `snprintf` is called with its
fixed arguments only.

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
  table: glibc 2.34 and later and musl define them in libc, older glibc in libdl). Host blocks are
  anonymous mappings and bytes move through `/proc/self/mem`, so none of the bridge's own work needs
  the C library.
- A static compiler reports `SULTANC-INTERPRETER-UNSUPPORTED-EXTERNAL-CALL` with reason
  `interpreter.runtime.no-dynamic-loader`. Build the program, or interpret it with a compiler linked
  against the C library.

macOS and Windows executables always have a loader (libSystem's `dlopen`, kernel32's
`LoadLibraryW`). FreeBSD and Android compilers are static like the Linux one and report the same.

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

The figures below were measured with `/usr/bin/time` on x86_64-linux on an idle host, as wall-clock
seconds of the checked loop (compile-time evaluation's), which ran `run` before the register loop.
They show the order of magnitude, not a guarantee; the register loop executes the program's
assembled LLVM form instead.

| Program | Time |
|---|---|
| 10^6-iteration integer loop (`acc = (acc*31+i) mod p`) | 3.3 s |
| 200 GF(2^255-19) multiplications (Ed25519 inner loop) | 1.2 s |
| SHA-256 of 64 KiB, then a 32-bit FNV-1a over it | 10.0 s |
| sort 20 000 pseudo-random ints, then fold them | 14.9 s |
| gzip round trip over 16 KiB | 18.6 s |
| parse and re-stringify 1 000 JSON objects | 11.2 s |
| `examples/en/crypto/signatures.sn` (Ed25519; native: 1 s) | 283 s |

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
  threaded code. The checked loop is slower again: each fast-path handler re-reads its operands'
  descriptors and re-matches the operation.
- Callbacks. A callback takes at most six integer and eight float arguments and no record, and the
  pool binds at most 16 functions per result register; C may call it only on a thread the program
  started (C's own threads have no thread state). Variadic calls on Apple arm64, and with float
  variadic arguments on System V x86-64, run as an executable.
- macOS. The foreign-call bridge, including dynamic C functions, is built and import-audited for
  `arm64-darwin` and `x86_64-darwin`. The import audit does not run the bridge; Windows under wine
  exercises the same marshalling, host regions and dynamic calls on Linux.
- Variadic arguments and records passed by value are not supported. SultanC declares neither, and a
  record by value is reported.
- A program's own C functions need a dynamic loader in the interpreter's process. A static Linux,
  FreeBSD or Android compiler reports them (see "Dynamic C functions"). The CI compiler is static, so
  CI only checks the test pair, and `tools/tests/interp_ffi_check.sh` runs it.

## See also

- [MSIR and Native Code Generation](msir-and-codegen.md)
- [Compiler Architecture](compiler-architecture.md)
- [Safety Flow](safety-flow.md)
- [Platform Dependencies](../reference/platform-dependencies.md)
- [Tests](../contributing/tests.md)
