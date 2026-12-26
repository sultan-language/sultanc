[العربية](../../ar/internals/thread-local-storage.md) | **English**

# Thread-local storage

This page describes how SultanC gives every thread its own copy of a module-level value: the
`@@thread_local` annotation, the key it makes, the MSIR flag, and how each backend and the standard
library lay out and reach the storage. The user-facing description is in the reference
([Concurrency](../reference/concurrency.md#thread-local-values)) and the book
([Thread-local values](../book/ch15-05-thread-locals.md)).

## From the annotation to a key

`@@thread_local` (`@@محلي_الخيط`) marks a module-level `let NAME: T = INIT;` that has a type and an
initializer, is not external, and carries no other annotation (`SULTANC-THREAD-LOCAL-INVALID`
otherwise). A declaration that is not `mutable` becomes a key; a `mutable` one stays a thread-local
variable (below). `compiler/sultanc_expand/src/builtin/thread_local.sn` expands it,
before names are bound, into:

- two module variables marked thread-local in the AST: a state word (`int`) and a `vector T` that holds
  the value in its one element;
- a unit enum, the key's type, and a constant `NAME` of it;
- an implementation of `local_key<T>` (`مفتاح_محلي<ق>`, in `std.thread.local`) for that type, whose three
  storage methods answer the addresses of the two variables and run `INIT`.

Everything else (lazy initialization, borrow tracking, destruction) is ordinary SultanC in
`library/std/src/thread/local.sn`. A program calls the key's methods after `import std.thread.local;`.

Both variables start as zero on every thread: the state word 0 (no value) and an empty vector (all of
its words zero). A key's storage is therefore zero bytes in the template.

### The state word

| Value | Meaning |
|---|---|
| 0 | no value on this thread yet |
| -3 | the initializer is running; reaching the key from it stops the program |
| 1 | the value is there and not borrowed |
| 1 + n | the value is borrowed n times (shared) |
| -1 | the value is borrowed writably |
| -2 | the value was destroyed: the thread is ending |

The value is reached only through a function the key calls with a reference to it (`with_value`,
`with_borrow`, `with_borrow_mut`). The function's result type is bound `Detached`, so the reference
cannot leave the call. A conflicting borrow stops the program with a message, as a dynamically checked
cell does.

### Destruction

The first time a thread makes a value whose type has a destructor, the key registers a destructor on a
per-thread list (itself a thread-local vector). `std.thread` calls the exit hook after a spawned
thread's closure returns: the hook runs the list, the last registered first, until it is empty. A
destructor may reach other keys: a key whose value was destroyed answers `access_error.destroyed`
from `try_with_value` and stops the program from `with_value`. The main thread's values are not
destroyed, because the process ends when `main` returns.

## Thread-local variables

`@@thread_local let NAME: mutable T = INIT;` is a raw per-thread variable: every thread starts with its
own copy of `INIT`, and code reads and writes it inside `unsafe`, like any writable module variable.
It has no lazy initializer, no borrow tracking and no destructor. The front end keeps the declaration,
sets its thread-local flag and removes the annotation.

`INIT` must be a static constant (a number, a boolean, a float, null), so the template holds the
initial bytes at compile time and never needs a relocation. A nonempty vector or text, which a
writable module variable would otherwise get at program start, is rejected with
`SULTANC-COMPTIME-NON-CONSTANT` (`module_builder.sn`).

## MSIR

A global carries the flag `محلي_الخيط` (`compiler/sultanc_middle/src/msir/global_variable.sn`),
printed as `thread_local global` in MSIR assembly and read back by the parser. Instructions reach the
global through the ordinary `global address` operation: each code generator decides how a
thread-local address is formed. `برنامج_فيه_محليات_خيط` (module.sn) answers whether a program has any,
which decides whether the process entry installs a thread pointer.

## Supported targets

`هدف_يدعم_محليات_الخيط` (`compiler/sultanc_target/src/spec/target_model.sn`) is the one policy:

| Target | Storage |
|---|---|
| Linux and Android: x86_64, aarch64, i686, armv7, riscv64, loongarch64, powerpc64, s390x, mips64, sparcv9 | ELF TLS |
| FreeBSD: x86_64, aarch64, riscv64 | ELF TLS |
| macOS: arm64, x86_64 | Mach-O thread-local variables |
| Windows (MSVC): x86_64, aarch64 | the PE TLS directory |
| wasm32 | one thread: an ordinary global |
| every other target | `SULTANC-TARGET-FEATURE-UNSUPPORTED` at the annotation |

The native code generators (x86-64 and AArch64) and the LLVM provider support every row their
architectures appear in. The front end checks the policy when the target is known (`check --target`,
a build); the native output checks it again for every thread-local global it materializes.

## ELF: Linux, Android and FreeBSD

### Code

Code linked into the executable uses the local-exec model: the global lies at a link-time offset from
the thread pointer. The native code generators emit:

- x86-64 (variant II):

  ```
  mov  r, fs:[0]          ; the thread pointer's first word holds the thread pointer
  lea  r, [r + g@tpoff]   ; R_X86_64_TPOFF32
  ```

- AArch64 (variant I):

  ```
  mrs  x, tpidr_el0
  add  x, x, #:tprel_hi12:g, lsl #12      ; R_AARCH64_TLSLE_ADD_TPREL_HI12
  add  x, x, #:tprel_lo12_nc:g            ; R_AARCH64_TLSLE_ADD_TPREL_LO12_NC
  ```

The instruction is one selected instruction per architecture (`عنوان_عام_محلي_خيط`), so register
allocation sees one definition and the dead-code pass can remove it. On the other architectures LLVM
emits its own local-exec sequence, and the linker patches it.

A shared library's block lies where the dynamic loader puts it, so its code asks for the address
(`برنامج_مسير.مكتبة_مشتركة`):

- x86-64, general dynamic:

  ```
  data16 lea  rdi, [rip + g@tlsgd]        ; R_X86_64_TLSGD
  data16 data16 rex.W call __tls_get_addr ; R_X86_64_PLT32; the address comes back in rax
  ```

- AArch64, descriptors:

  ```
  adrp x0, :tlsdesc:g                     ; R_AARCH64_TLSDESC_ADR_PAGE21
  ldr  x1, [x0, :tlsdesc_lo12:g]          ; R_AARCH64_TLSDESC_LD64_LO12
  add  x0, x0, :tlsdesc_lo12:g            ; R_AARCH64_TLSDESC_ADD_LO12
  blr  x1                                 ; R_AARCH64_TLSDESC_CALL; the offset comes back in x0
  mrs  x16, tpidr_el0
  add  x0, x16, x0
  ```

This is another selected instruction (`نداء_عنوان_محلي_خيط`), which register allocation treats as a call
and the frame counts as one. An object (`-c`) has local-exec code: it is for programs.

### Object files

The ELF writer gathers an object's thread-local globals into one template section with `STT_TLS`
symbols (`SHF_ALLOC | SHF_WRITE | SHF_TLS`): `.tdata` (`SHT_PROGBITS`, the initial bytes) when any
byte is nonzero, else `.tbss` (`SHT_NOBITS`). A thread-local global whose data needs a relocation is
rejected.

### The linker

`compiler/sultanc_link/src/elf/final_image.sn` lays out the TLS sections together, the `SHT_PROGBITS` ones first
and then the `SHT_NOBITS` ones, with alignment P = max(section alignments, 16), and emits `PT_TLS` over
them: `p_filesz` covers the initial bytes and `p_memsz` the whole template. The thread-pointer layout
of each architecture is one fact, `نسق_محلي_خيط_إلف_للهدف` (target_model.sn), and the offset of a
symbol S is:

| Layout | Architectures | Offset |
|---|---|---|
| variant II | x86-64, i386, s390x, SPARC V9 | (S - start) - alignTo(memsz, P) |
| variant I | AArch64 (gap 16), ARM (gap 8), RISC-V and LoongArch (gap 0) | (S - start) + alignTo(gap, P) |
| variant I with a bias | MIPS and PowerPC 64 (bias 0x7000) | (S - start) - 0x7000 |

The linker patches every local-exec relocation of these architectures: `R_X86_64_TPOFF32`,
`R_386_TLS_LE` and `R_386_TLS_LE_32`, the `R_AARCH64_TLSLE_*` forms (the ADD forms, and the LDST forms
LLVM emits when it folds the low part into a load or store), `R_ARM_TLS_LE32`, `R_390_TLS_LE32` and
`_LE64`, `R_SPARC_TLS_LE_HIX22` and `_LOX10`, the `R_PPC64_TPREL16_*` forms, `R_MIPS_TLS_TPREL_HI16`
and `_LO16`, `R_RISCV_TPREL_HI20`, `_LO12_I` and `_LO12_S` (`R_RISCV_TPREL_ADD` only marks the add),
and the `R_LARCH_TLS_LE*` forms.

In a static image, right after the template, the linker reserves the main thread's block and defines
`sultanc.thread_pointer.main`, laid out as the variant says:

- variant II: the template copy, then the thread pointer, whose first word holds its own address;
- variant I: the gap (the thread control block), then the template copy; the thread pointer is the
  block's start plus the bias.

The main block is part of the writable segment's file bytes as far as the copy reaches, and after
relocation the linker copies the template's initial bytes into it, so the main thread starts with
them and needs no work at run time.

In an image with a dynamic loader (`PT_INTERP`), the loader makes the main thread's block from
`PT_TLS` and sets the thread pointer before the entry runs, as it does for any executable. There the
linker reserves no block and defines `sultanc.thread_pointer.main` as 0, which tells the entry to keep
the loader's thread pointer. The template then ends the writable data: its initial bytes are in the
writable segment's file part, where the loader copies them from, and the zero-fill data after it starts
past the whole template. The decision is the linker's, made when the image's kind is known, as a C
runtime links different start-up code into static and dynamic executables: the kernel does not clear
the thread pointer at `execve` on every architecture (s390x, MIPS and RISC-V keep it), so a zero test
at run time could not tell whether a loader ran.

In a shared library a global is reached through words the loader fills
(`compiler/sultanc_link/src/elf/thread_local_slots.sn`). They follow the global offset table, and each has a
dynamic relocation:

| Code | Words | x86-64 | AArch64 |
|---|---|---|---|
| general dynamic, local dynamic | the module's number, the offset in its block | `R_X86_64_DTPMOD64` | |
| descriptor | a function, its argument | `R_X86_64_TLSDESC` | `R_AARCH64_TLSDESC` |
| initial exec | the offset from the thread pointer | `R_X86_64_TPOFF64` | `R_AARCH64_TLS_TPREL64` |

Initial-exec code, which C compiled for a library may hold, sets `DF_STATIC_TLS`. Local-exec code in a
library is an error, since the offset it needs is not known.

### Process entry

When the program has thread-local globals, the entry loads the address of `sultanc.thread_pointer.main`,
skips the rest when it is 0, and otherwise installs it before anything else runs:

| Target | Installation |
|---|---|
| x86-64 Linux | store the block's own address in its first word, `arch_prctl(ARCH_SET_FS)` |
| x86-64 FreeBSD | the same store, `sysarch(AMD64_SET_FSBASE)` |
| i386 Linux | the same store, `set_thread_area` with a new descriptor, then load `gs` with its selector |
| AArch64 | `msr tpidr_el0` |
| ARM Linux | the `set_tls` system call; `__aeabi_read_tp` reads it back with `mrc p15` |
| RISC-V | `mv tp` |
| LoongArch | `move $tp` |
| PowerPC 64 | `r13`, after the TOC pointer is set up |
| s390x | the access registers `a0` and `a1` |
| MIPS 64 | `set_thread_area` |
| SPARC V9 | `%g7` |

The native encoder (x86-64 and AArch64, Linux and FreeBSD) and the LLVM provider's `_start` emit the
same sequence.

### New threads

In a program linked with the C library, `pthread_create` makes the block. In any other,
`ابدأ_خيط_لينكس` (`library/std/src/sys/thread/unix/linux.sn`) reads `PT_TLS` from the program
headers through the auxiliary vector (`AT_PHDR`, `AT_PHENT`, `AT_PHNUM`), in the target's word size and
byte order. If there is a template, it carves the thread's block from the top of the new thread's
stack, zeroes it, copies the template's `p_filesz` initial bytes from `p_vaddr` into the copy, lays it
out as the linker lays out the main block, and passes the thread pointer to `clone` with
`CLONE_SETTLS`. The kernel takes that word as the fifth argument on x86-64, s390x and LoongArch, and as
the fourth elsewhere; on i386 the word is the address of a `user_desc` for a new descriptor.

FreeBSD's thread start (`library/std/src/sys/thread/unix/freebsd.sn`) makes the block the same way
and passes it to `thr_new` as `tls_base`; the kernel sets the thread pointer from it (on RISC-V it adds
16, so std passes the thread pointer minus 16).

## Mach-O: macOS

macOS keeps thread-local variables behind descriptors that dyld manages:

- the template is in `__DATA,__thread_data` (`S_THREAD_LOCAL_REGULAR`), with the initial bytes;
- each variable has a 24-byte descriptor `{thunk, key, offset}` in `__DATA,__thread_vars`
  (`S_THREAD_LOCAL_VARIABLES`), and the global's symbol names the descriptor. The thunk word is bound to
  `__tlv_bootstrap`; the offset word is the variable's offset in the template.

The code generators call through the descriptor:

- arm64:

  ```
  adrp x0, g@TLVPPAGE          ; ARM64_RELOC_TLVP_LOAD_PAGE21
  ldr  x0, [x0, g@TLVPPAGEOFF] ; ARM64_RELOC_TLVP_LOAD_PAGEOFF12
  ldr  x16, [x0]
  blr  x16                     ; the address comes back in x0
  ```

- x86-64:

  ```
  movq g@TLVP(%rip), %rdi      ; X86_64_RELOC_TLV
  callq *(%rdi)                ; the address comes back in rax
  ```

Register allocation treats the sequence as a call: the registers a call may change are clobbered (on
arm64 the result is fixed in X0; on x86-64 it is moved from RAX, which is never allocated). The
accessor keeps more registers than that, so this is conservative.

SultanC's Mach-O linker relaxes the descriptor load for a descriptor in the image (arm64: the LDR
becomes an ADD; x86-64: the MOV becomes a LEA, as Mach-O linkers do), writes the offset word relative to the
template's first section and emits no rebase for it, binds the thunk word to `__tlv_bootstrap` like any
imported pointer, keeps `__thread_data` last among the file-backed sections and `__thread_bss` first
among the zero-fill ones, and sets `MH_HAS_TLV_DESCRIPTORS`. dyld then makes each thread's block from
the template on first use.

## PE/COFF: Windows

Windows keeps one TLS block per thread for each image, which the loader allocates for every thread,
the main one included, from the image's TLS directory:

- the object writer puts the thread-local globals' initial bytes in `.tls$`;
- the object that holds the process entry defines the directory, as a C runtime's TLS support does:
  `_tls_start` opening `.tls` and `_tls_end` in `.tls$ZZZ`, which the linker's ordering of grouped
  sections places around every `.tls$` contribution; `_tls_index`, where the loader stores the image's
  index; and `_tls_used` (`IMAGE_TLS_DIRECTORY64`: the template's start and end, the index's address, an
  empty callback array, no zero fill). The LLVM provider writes the same definitions beside `_start`.
- the linker points the TLS data directory at `_tls_used` and writes the largest alignment of the
  `.tls` contributions into its Characteristics, as LLD does.

The code generators read the thread's block from the TEB:

- x86-64 (`gs` is the TEB, r11 the encoder's scratch register):

  ```
  mov  r, gs:[0x58]               ; ThreadLocalStoragePointer
  mov  r11d, [rip + _tls_index]   ; IMAGE_REL_AMD64_REL32
  mov  r, [r + r11*8]
  lea  r, [r + g@SECREL32]        ; IMAGE_REL_AMD64_SECREL
  ```

- AArch64 (x18 is the TEB, x16 scratch):

  ```
  ldr  x, [x18, #0x58]
  adrp x16, _tls_index                    ; IMAGE_REL_ARM64_PAGEBASE_REL21
  ldr  w16, [x16, :lo12:_tls_index]       ; IMAGE_REL_ARM64_PAGEOFFSET_12L
  ldr  x, [x, x16, lsl #3]
  add  x, x, #:secrel_hi12:g, lsl #12     ; IMAGE_REL_ARM64_SECREL_HIGH12A
  add  x, x, #:secrel_lo12:g              ; IMAGE_REL_ARM64_SECREL_LOW12A
  ```

A SECREL value is the global's offset in the `.tls` output section, which is its offset in the
thread's block. LLVM lowers a thread-local global on Windows to the same sequence.

## LLVM

The provider marks a thread-local global `thread_local(localexec)` on ELF, `thread_local` in a shared library, and
`thread_local` (general-dynamic) on Mach-O and COFF. LLVM lowers every model on Mach-O to the descriptor
call. On COFF general-dynamic gives the TEB sequence above with its `_tls_index` load; for local-exec,
LLVM's x86-64 lowering assumes the image's TLS index is 0 and leaves the load out. Code reaches a
thread-local global through `llvm.threadlocal.address`, as LangRef asks, because its address depends on
the calling thread. On wasm32 the global stays an ordinary one. The
`_start` the provider writes for Linux and FreeBSD installs the main thread's pointer as above, and
the Windows `_start` comes with the TLS directory.

## The interpreter

The assembler writes the thread-local globals' initial values into a template in the interpreter's
static data. The interpreter gives every thread a block copied from that template and reaches it
through its own opcode. Its thread start makes the block; the kernel's `CLONE_SETTLS` is removed from
the clone flags, because the interpreter's own thread pointer must not change.

## The C bridge

The C bridge (`compiler/sultanc_jisr/src/translate/lower.sn`) puts a `_Thread_local` or `__thread` object on this same
storage:

- a scalar with a constant initializer (none, an integer or a float) becomes a thread-local
  variable: `@@thread_local let NAME: mutable T = INIT;`;
- every other thread-local object keeps its place in the bridge's data image, and each thread's copy
  of that image is one thread-local key (`ج_كتلة_الخيط`), a vector made from the image on the thread's
  first use and destroyed when the thread ends.

So C thread-local objects work exactly where the table above says, and nowhere else.

## Debug information

The DWARF writer describes a thread-local global's location as LLVM does: `DW_OP_const8u` with the
global's offset in its module's thread-local block, then the opcode that asks the debugger for the
current thread's copy. On ELF, which tunes for gdb, that is `DW_OP_GNU_push_tls_address`; on Mach-O,
which tunes for lldb, it is `DW_OP_form_tls_address`.

- ELF: the offset is relocated against the global's `STT_TLS` symbol with the architecture's DTPREL
  relocation (`R_X86_64_DTPOFF64`, `R_AARCH64_TLS_DTPREL64`, `R_386_TLS_LDO_32`, ...), and the linker
  writes S + A minus the start of `PT_TLS` (minus a further 0x8000 on MIPS and PowerPC 64, whose DTPREL
  is biased). LLVM describes AArch64 thread-locals only behind an option; SultanC does it by default,
  as on x86-64.
- Mach-O (arm64 and x86-64): the constant is the address of the global's descriptor in `__thread_vars`.
- COFF: CodeView describes the global with `S_GTHREAD32` (or `S_LTHREAD32` when it is private), its
  address the SECREL/SECTION pair of its offset in `.tls`.
- wasm32: an ordinary location. LLVM gives a wasm global a location relative to `__tls_base` only when
  it is `thread_local` in IR, which a one-thread wasm32 module never is.

## Limits

- A thread-local variable's initializer is a static constant; a thread-local global that needs a
  relocation is rejected.
- The main thread's values are not destroyed.
- Only the targets in the table above.
- A thread std starts with `clone` or `thr_new` has the program's thread-locals but not the C library's
  thread control block. A program linked with the C library on Linux and Android has no such thread: its
  threads are `pthread_create`'s ([Concurrency](../reference/concurrency.md#threads-and-the-c-library)).
