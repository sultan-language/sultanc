[العربية](../../ar/reference/targets.md) | **English**

# Targets

`sultanc targets` lists the 40 registered compilation targets. This page records, for each one,
which backend generates its code, what standard library support it has, how its executable is
linked and how it is verified. It also describes where target-specific code lives in the
repository, for contributors who add or port a target.

## Backends

SultanC has two code-generation backends, selected with `--backend=native` or `--backend=llvm`.

The native backend is SultanC's own code generator and, with the built-in linkers, needs no
external toolchain. It is available for four targets: `x86_64-linux`, `arm64-darwin`,
`wasm32-wasi` and `wasm32-browser`. Requesting it for any other target reports
`SULTANC-BACKEND-UNAVAILABLE`.

The LLVM backend is available for every target and requires a compiler built with LLVM
(`./build.sh --enable-llvm`). It produces objects for every target. Targets without an object
format (NVPTX, XCore) are compiled with `--emit=asm`, which works for every target.

**Stack probes.** Every stack of an operating-system target ends in a guard page, so an access past its end faults
instead of reaching other memory. A function whose frame is a page or more probes its stack in the prologue, page by
page, before it allocates the frame: the first access past the stack's end then lands in the guard, whatever the
frame's size, and never beyond it. Windows needs this to commit its stack one page at a time; Linux, Android, FreeBSD
and macOS need it so a large frame does not step over the guard (std then reports the fault as a stack overflow, see
[Runtime checks](errors.md#runtime-checks)). The native x86-64 backend steps RSP down 4096 bytes at a time and reads
each new top, then sets RSP back before the prologue allocates the frame (`ألحق_مسبار_مكدس_سيستم_في_إكس`; Windows
keeps its `__chkstk`-style loop, `ألحق_مسبار_مكدس_ويندوز_إكس`). The native AArch64 backend moves SP by at most 4080
bytes per step and stores to each new top (`ألحق_طرح_مكدس_بمسبار_ذراع`). The LLVM backend marks every function it
defines for an operating-system target other than Windows, whose code generator already calls `__chkstk`, with
`"probe-stack"="inline-asm"` and `"stack-probe-size"="4096"` (`compiler/sultanc_codegen_llvm/src/back/optimization.sn`); an
architecture whose LLVM code generator has no inline probe keeps its frames unprobed. WebAssembly and freestanding
targets have no guard pages and no probes. A frame smaller than a page needs none, as it cannot step over a guard of
a page or more. The runner checks the probe in the object of `tests/{en,ar}/object/source/large_frame.sn`
(`tests/runner/suites/objects.sn`).

The `الدعم` (support) column of `sultanc targets` carries one of three values: `مضيف ذاتي`
(self-hosted, `arm64-darwin` and `x86_64-linux`), `ترجمة متقاطعة` (cross-compilation, every other
target) and `تجريبي` (experimental, none today).

## Target matrix

### Operating-system targets

These targets have the full standard library, including files, processes, sockets and threads
(except where noted). All of them use raw kernel calls or the platform's system interface and link
no libc; [Platform dependencies](platform-dependencies.md) lists every import.

| Target | Architecture | Backend | Executable | Verified run |
|---|---|---|---|---|
| `x86_64-linux` | x86_64 | native, LLVM | built-in ELF linker | native |
| `aarch64-linux-gnu` | aarch64 | LLVM | built-in ELF linker | qemu |
| `riscv64-linux-gnu` | riscv64 | LLVM | built-in ELF linker | qemu: 12 examples identical to x86_64 |
| `loongarch64-linux-gnu` | loongarch64 | LLVM | built-in ELF linker | qemu: the same 12 examples |
| `powerpc64le-linux-gnu` | powerpc64le | LLVM | built-in ELF linker | qemu: the same 12 examples |
| `s390x-linux-gnu` | s390x | LLVM | built-in ELF linker | qemu: the same 12 examples |
| `mips64el-linux-gnuabi64` | mips64el (n64) | LLVM | built-in ELF linker | qemu: the same 12 examples |
| `sparcv9-linux-gnu` | sparcv9 | LLVM | built-in ELF linker | qemu: the same 12 examples |
| `i686-linux-gnu` | x86 | LLVM | built-in ELF linker | qemu-i386: every example identical to x86_64 |
| `armv7-linux-gnueabihf` | arm | LLVM | built-in ELF linker | qemu-arm: every example identical to x86_64 |
| `x86_64-android` | x86_64 | LLVM | built-in ELF linker | qemu-user |
| `aarch64-android` | aarch64 | LLVM | built-in ELF linker | qemu-user |
| `armv7-android` | arm | LLVM | built-in ELF linker | qemu-arm |
| `arm64-darwin` | aarch64 | native, LLVM | built-in Mach-O linker | natively on arm64 (native backend) |
| `x86_64-darwin` | x86_64 | LLVM | built-in Mach-O linker | built |
| `x86_64-windows-msvc` | x86_64 | LLVM | built-in COFF linker | Wine |
| `aarch64-windows-msvc` | aarch64 | LLVM | built-in COFF linker | built |
| `x86_64-windows-gnu` | x86_64 | native, LLVM | built-in COFF linker | Wine |
| `aarch64-windows-gnu` | aarch64 | native, LLVM | built-in COFF linker | built |
| `x86_64-freebsd` | x86_64 | LLVM | built-in ELF linker | FreeBSD 14.2 amd64 VM |
| `aarch64-freebsd` | aarch64 | LLVM | built-in ELF linker | FreeBSD 14.5 VM under qemu |
| `riscv64-freebsd` | riscv64 | LLVM | built-in ELF linker | FreeBSD 14.5 VM under qemu |

A program linked with a C library needs the system's dynamic loader. The built-in ELF linker makes such
images for x86_64 and aarch64; on the other architectures `ld.lld` links them, and on `sparcv9-linux-gnu`
the system's own linker, `sparc64-linux-gnu-ld`. `$SULTANC_LINKER` names another one.

Linux and Android targets use the Linux kernel ABI directly. The 32-bit targets (`i686-linux-gnu`,
`armv7-linux-gnueabihf`, `armv7-android`) use the time64 and large-file system calls. On them, and
on every other target that lacks a divide instruction or a wide divide, the backend expands
division in IR so no compiler-rt is linked (see [What lives where](#what-lives-where)).

The `-windows-gnu` targets are Windows with the headers and the C runtime of MinGW-w64, which the package `c_windows` has,
so C is imported and linked for them on any host with nothing installed. A program without C is the same on both Windows
environments. With C, `long double` on `x86_64-windows-gnu` is the 80-bit one, the start and the parts of the runtime a
program holds itself are compiled into it from their sources, and the rest comes from the DLLs of Windows
(`api-ms-win-crt-*.dll`, the universal C runtime). `-l NAME` finds the library of a system DLL in the package's
definition files, and otherwise a `libNAME.a` or `NAME.lib` as on other systems.

The Android targets are for API level 29. A program with C needs the headers, libraries and start objects of the
Android kit (the `sysroot` folder of the NDK, named with `$SULTANC_C_SYSROOT`), and is then position-independent, as the
system's loader requires; a program without C needs no kit.

The FreeBSD targets use raw system calls with no libc. They require FreeBSD 13 or later (for
`close_range`) and are built against the 14.2 headers. The executable is static, with
`ELFOSABI_FREEBSD` and the `.note.tag` ABI note.

### WebAssembly

| Target | Backend | Executable | Notes |
|---|---|---|---|
| `wasm32-wasi` | native, LLVM | built-in wasm linker | the full std over WASI preview 1; sockets are limited to preopened ones; no processes, threads or file locks. C code is linked with the WASI C library, compiled from its sources in SultanC. Runs under a wasmtime-compatible runner. |
| `wasm32-browser` | native, LLVM | built-in wasm linker | freestanding: language core only. The heap grows the module's linear memory, the module imports nothing, and a failed run-time check traps. |
| `wasm64-unknown-unknown` | LLVM | objects | freestanding: language core only |

### Freestanding and accelerator targets

These targets have no OS layer; programs use the language core and `std` modules that do not
depend on an operating system.

| Target | Architecture | Output |
|---|---|---|
| `riscv32-unknown-elf` | riscv32 | objects, assembly |
| `avr-unknown-unknown` | avr | objects, assembly |
| `msp430-unknown-elf` | msp430 | objects, assembly |
| `thumbv6m-none-eabi` | arm (Cortex-M0/M0+) | objects with a Cortex-M entry, assembly |
| `thumbv7m-none-eabi` | arm (Cortex-M3) | objects with a Cortex-M entry, assembly |
| `thumbv7em-none-eabi` | arm (Cortex-M4/M7, soft-float calls) | objects with a Cortex-M entry, assembly |
| `thumbv7em-none-eabihf` | arm (Cortex-M4F/M7F, hardware-float calls) | objects with a Cortex-M entry, assembly |
| `hexagon-unknown-elf` | hexagon | objects, assembly |
| `lanai-unknown-unknown` | lanai | objects, assembly |
| `bpfel-unknown-none` | bpf | objects, assembly |
| `amdgcn-amd-amdhsa` | amdgpu | objects, assembly |
| `spirv64-unknown-unknown` | spirv64 | SPIR-V objects, assembly |
| `metal` | metal | the text of Apple's Metal language (`--emit=asm`), without LLVM |
| `nvptx64-nvidia-cuda` | nvptx64 | assembly only |
| `xcore-unknown-unknown` | xcore | assembly only |

These targets cannot be linked into an executable by SultanC: requesting `exe` reports
`SULTANC-LINK-OUTPUT-UNSUPPORTED`. Use `-c` or `--emit=obj` for objects and `--emit=asm` for
assembly.

They have no memory allocator. A program that needs storage at run time (`append`, a vector
literal) defines the functions marked `@@global_alloc`, `@@global_realloc` and `@@global_dealloc`; without them it
is rejected at that statement with `SULTANC-TARGET-FEATURE-UNSUPPORTED`. Library functions the program does not
reach are not compiled into its object, so they need no allocator.

The Cortex-M targets (`thumbv*-none-eabi[hf]`) use the LLVM backend only. The object of every program
with an entry carries the vector table and the reset handler (`compiler/sultanc_codegen_llvm/src/back/cortex_m_entry.sn`),
and is linked outside the compiler with the linker script
`library/std/src/sys/pal/none/arm/cortex_m/cortex_m.ld`.

### Not yet supported: ve-linux-gnu

`ve-linux-gnu` (NEC Vector Engine) compiles to objects and assembly but has no std OS layer. VE has
no kernel trap: a system call is a request to the VEOS daemon. The number and arguments are stored
in a per-thread shared-memory area whose address the VEOS and glibc start-up places in the thread
control block (`tcbhead_t.shm_offset`, glibc-ve `sysdeps/unix/sysv/linux/ve/sysdep.h`), and then
`monc` is issued. Porting needs that start-up protocol and VE hardware or an emulator to verify it.

## Graphics cards

`amdgcn-amd-amdhsa`, `nvptx64-nvidia-cuda`, `spirv64-unknown-unknown` (Intel and any card that takes SPIR-V) and
`metal` (Apple) compile for a graphics card. A function marked `@@gpu_kernel` is a program the card runs on many threads at once:

```sultanc
@@gpu_kernel
def scale(out: *mutable f32, x: [] f32, a: f32): unit {
    let i: uint = thread_index();
    unsafe { out[i] := a * x[i]; }
}
```

- It returns nothing and has no type parameters.
- Its parameters are numbers, `bool`, `char`, raw pointers, read-only slices of numbers, `bool` or `char`, and
  `disjoint_slice` and `group_memory` of the same. The processor passes a slice, disjoint or not, as its address and then its length, and a `bool` as one
  byte. Addresses are of the card's main memory.
- No code calls it; only the card starts it. Its name is a value in a program built with `--offload-arch=`
  ([A program that starts its kernels](#a-program-that-starts-its-kernels)).
- The card knows it by its own name, or by the one `@@export_name` gives. NVIDIA's names are of ASCII letters, digits,
  `_` and `$`, so there any other character is `$u`, its number in hexadecimal and `$`: `ضعف` is `$u636$$u639$$u641$`.
  Metal's are of letters, digits and `_`, so there it is `u`, the number and `_` (`u0636_u0639_u0641_`), and a `_`
  follows a name that is a word of Metal: `kernel` is `kernel_`.
- A program with a kernel builds for a graphics card, or with `--offload-arch=`. `sultanc check` and `sultanc doc` make
  no program, so they need neither.

`-march=` names the card. For NVIDIA it is `sm_70` or later, and `sm_70` without the option. An AMD card runs only the
code made for its own model, so a build with a kernel must name it (`-march=gfx1100`). SPIR-V has none: the card's
driver compiles it.

### Threads and groups

The card runs the threads of a kernel in one row, cut into groups of one size. `import std.gpu;` gives a thread its
place, and lets the threads of a group work together:

| Name | Meaning |
| --- | --- |
| `thread_index()` | the place of this thread among all the threads, from 0 |
| `thread_count()` | the number of all the threads |
| `group_index()` | the place of this thread's group, from 0 |
| `index_in_group()` | the place of this thread in its group, from 0 |
| `wait_for_group()` | waits until every thread of the group has come here |
| `group_memory<T>` | a small fast memory the threads of one group share |
| `disjoint_slice<T>` | main memory in which each thread has one place of its own |

```sultanc
import std.gpu;

@@gpu_kernel
def add_neighbour(out: *mutable f32, x: [] f32, shared: mutable group_memory<f32>): unit {
    let mine: uint = index_in_group();
    shared[mine] := x[thread_index()];
    wait_for_group();
    let next: uint = (mine + 1) % shared.length();
    unsafe { out[thread_index()] := shared[mine] + shared[next]; }
}
```

- The places are of type `uint`. The program that starts the kernel chooses the number of threads and the size of a
  group.
- `wait_for_group()` also orders memory: what each thread of the group wrote before it, all of them read after it.
  Every thread of the group calls it, or none does; the compiler does not check this, nor that a wait is missing.
- `group_memory<T>` is a parameter of a kernel, `mutable` when the threads write it. It holds no value until a thread
  writes one. `shared[i]` checks the place, and `shared.length()` is the number of its elements.
- `disjoint_slice<T>` is a parameter of a kernel too. `out.write(value)` writes the place of this thread's number and
  `out.read()` reads it; no thread reaches the place of another, so nothing in it is `unsafe`. Both check the place, and
  `out.length()` is the number of all the places.
- For AMD and SPIR-V the processor passes a `group_memory` as local memory and then its length. For NVIDIA it passes the
  length alone, and reserves one block for all of them: one after the other in their order, each from a multiple of 16
  bytes.
- A failed check, such as a place outside a slice, stops the kernel on NVIDIA and AMD. In SPIR-V and Metal it ends its
  thread alone, and tells nothing; in a program that holds its kernels they do tell
  ([A program that starts its kernels](#a-program-that-starts-its-kernels)).
- A SPIR-V kernel reaches no function that calls itself: it is `SULTANC-TARGET-FEATURE-UNSUPPORTED` at the call.
- In a program for any other target, a call to one of these functions that the program reaches is
  `SULTANC-TARGET-FEATURE-UNSUPPORTED`.

### Apple

`--target metal --emit=asm` writes the kernels of the program in Metal's own language, into `NAME.metal`; Apple's driver
compiles that text on the computer that runs it. The compiler writes it itself, so it needs no LLVM.

- The processor passes the addresses (a pointer, or a slice's address) as buffers in their order, from 0. The numbers
  and the lengths go together in one buffer after them, each at a multiple of its own size. `group_memory` is
  `threadgroup` memory in its order, and its length is among the numbers.
- Metal has no `f64`, no integer wider than 64 bits, no function that calls itself, no function kept in a value and no
  module value that the threads change. A kernel that reaches one of these is `SULTANC-TARGET-FEATURE-UNSUPPORTED` at
  the line that needs it.

### A program that starts its kernels

`--offload-arch=` builds one program for the processor that holds the code of its kernels for the cards it names,
separated by commas:

```sh
sultanc -O2 --offload-arch=metal scale.sn -o scale
sultanc -O2 --offload-arch=intel,nvidia:sm_80 scale.sn -o scale
```

| Value | Code in the program |
| --- | --- |
| `metal` | Metal's text, for Apple |
| `intel` | SPIR-V, for Intel and any driver that takes it; needs the LLVM backend |
| `nvidia`, `nvidia:sm_80` | NVIDIA's assembly; needs the LLVM backend |
| `amd:gfx1100` | an AMD shared object for that model; needs the LLVM backend and LLVM's linker `ld.lld` |

In such a program the name of a kernel is a value of the type `gpu_kernel<P>` of `std.gpu`, where `P` is the tuple of
its parameters' types. The [offload](https://github.com/supax0/offload) package takes that value and starts the kernel:

```sultanc
import std.gpu;
import offload;

@@gpu_kernel
def scale(out: *mutable f32, x: [] f32, a: f32): unit {
    let i: uint = thread_index();
    unsafe { out[i] := a * x[i]; }
}

def scaled(values: [] f32, a: f32): result vector f32, offload_error {
    let card: device = open_device()?;
    let count: uint = length(values) as uint;
    let x: mutable device_memory<f32> = card.allocate<f32>(count)?;
    let out: mutable device_memory<f32> = card.allocate<f32>(count)?;
    x.write(values)?;
    card.launch(scale, count, (&mutable out, &x, a))?;
    return out.read();
}
```

- The kernels are compiled with the program, once, and each card's code is made of that. So `@@cfg(target_arch = …)`
  in a kernel, or in what it calls, sees the program's own target.
- A kernel that one of the cards cannot run is an error of the build. `sultanc check --offload-arch=…` finds it without
  building.
- A function that asks the card for a place, such as `thread_index()`, is called by kernels only.
- In the code for `metal` and `intel` each kernel has one more parameter, last: the address of a `u32` that the
  program sets to 0. A thread whose check fails writes the number of the check there and ends. The `offload` package
  passes it, and returns `offload_error.kernel_panicked` with the file, line and column of the check. NVIDIA's and AMD's
  drivers say themselves that a kernel stopped, without the place.
- The code is in the format LLVM calls an offload binary: one for each card, with its triple, its model, the name the
  card's code gives each kernel, and the places of the checks.

## What lives where

| Layer | Owner | Notes |
|---|---|---|
| Kernel ABI (syscall numbers, flags, record layouts, byte order) | std: `library/std/src/sys/pal/**` | Linux tables are generated from each architecture's kernel UAPI headers (`tools/generate/generate_linux_syscalls.py`, `generate_linux_uapi.py`). The 32-bit ABIs take the `ilp32:` rows of `tools/generate/registry/linux_syscalls.def` (clock_gettime64, ppoll_time64, mmap2, _llseek, fcntl64). FreeBSD's are generated from its headers (releng/14.2) into `sys/pal/unix/freebsd`: one system-call table for every architecture (`generate_freebsd_syscalls.py`, `registry/freebsd_syscalls.def`, each row with its `syscalls.master` prototype), and the flag values, `struct stat` offsets and errno classification (`generate_freebsd_uapi.py`, read with a cross-targeting C preprocessor (`-E -dM`) and `offsetof`). |
| OS providers (files, processes, sockets, memory, clocks) | std | One guarded branch per OS in `library/std/src/sys/*.sn`. The direct-kernel provider in `sys/pal/unix/linux` also serves FreeBSD: it takes its numbers from the selected table (`syscalls/selection.sn`) and its constants from the selected kernel's values (`linux/uapi.sn` or `freebsd/uapi.sn`, same function names). Where FreeBSD's call differs, a FreeBSD block handles it: `fstatat` for `statx`, `getdirentries` records, `__getcwd`, `wait4` for `waitid`, `fork` for `clone`, `getrlimit`/`setrlimit` for `prlimit64`, and the `__sysctl` `hw.pagesize` for the procfs auxv. |
| Kernel entry instruction, `_start`, error-flag normalization | backend (`compiler/sultanc_codegen_llvm/{lowering,entry}.sn`) | The only per-architecture code outside std. i386 passes the number and sixth argument through a stack block so EBP can be saved. FreeBSD flags errors with the carry flag (amd64, arm64) or t0 (riscv) and a positive errno, which the sequence turns into -errno. Its `_start` takes the argument block from rdi, x0 or a0, and the executable carries the `.note.tag` ABI note (osrel 1402000) besides `ELFOSABI_FREEBSD`. |
| Arithmetic the target lacks | backend (`compiler/sultanc_codegen_llvm/src/lowering/wide_division.sn`; checked multiply in `lowering.sn`) | Expanded in IR so no compiler-rt is linked. 64-bit division on 32- and 16-bit targets is expanded, and so is division of every width on targets with no divide instruction (ARMv7-A, which does not guarantee SDIV/UDIV; AVR; MSP430; Hexagon; Lanai), by one restoring shift-and-subtract function per width (`sultanc.udivmodN`). On targets without a 128-bit product, the overflow of a checked 64-bit multiply is computed from the 32-bit halves by one function per signedness (`sultanc.umulov64`, `sultanc.smulov64`). SPARC V9 divides 8-, 16- and 32-bit operands in 64 bits (`SDIVX`/`UDIVX`) instead of the deprecated Y-register `SDIV`/`UDIV`, because QEMU 8.2's `sdiv` also divides by the zero-extended divisor and returns wrong narrow signed quotients. |
| Linking | built-in linkers (ELF, Mach-O, COFF, wasm); an external one for ELF programs with a C library on architectures other than x86_64 and aarch64 (`compiler/sultanc_interface/src/output/external_linker.sn`, `$SULTANC_LINKER`) | Static executables, no libc, unless the program links C. |

A native backend for a new architecture needs only the kernel entry and `_start`; the std layer is
shared with the LLVM backend.

## Verification

Each target is verified at the strongest level its environment allows.

| Level | Targets | Meaning |
|---|---|---|
| Native run | `x86_64-linux`; `arm64-darwin` on an arm64 Mac | the built executable runs on the host |
| qemu-user | aarch64, riscv64, loongarch64, powerpc64le, s390x, mips64el, sparcv9, i686 and armv7 Linux; the Android targets | examples run under `qemu-<arch>` and their output is compared with x86_64; a program that imports C uses the C library of its target, from Ubuntu's `libc6-<arch>-cross` packages |
| Wine | `x86_64-windows-msvc`, `x86_64-windows-gnu` | the PE executable runs under Wine |
| FreeBSD VM | `x86_64-freebsd`; `aarch64-freebsd` and `riscv64-freebsd` under qemu system emulation | examples run in a FreeBSD guest |
| WASI runner | `wasm32-wasi` | a wasmtime-compatible runner |
| CI runner | `x86_64-darwin` (`macos-15-intel`), `x86_64-windows-msvc` (`windows-2025`), `aarch64-windows-msvc` (`windows-11-arm`) | the compiler the host builds for itself runs there in the full CI tier (`.github/workflows/host.yml`; these runners are its first run on those systems): it builds and runs a program, interprets one, and runs every test module; `tools/audit/macos_imports_audit.py` also checks Mach-O imports against the SDK |
| Objects and assembly | freestanding and accelerator targets | the compiler produces objects or assembly |

On the 12-example qemu comparison for riscv64, loongarch64, powerpc64le, s390x, mips64el and
sparcv9, output is identical to x86_64. i686 and armv7 pass every example. On FreeBSD x86_64,
every buildable example is identical to x86_64 Linux and its system calls are checked with
`truss`. On the aarch64 and riscv64 VMs, every buildable example (87, built with the LLVM backend)
gives the same output and status as on x86_64 Linux. `io/logging` interleaves stdout and stderr
differently over ssh, with each stream identical. `tools/tests/freebsd_examples.sh` runs the
x86_64 examples on a Linux host through a ptrace system-call translator
(`tools/tests/freebsd_abi_emulator.c`).

### Cross-checking a Linux target

```sh
./build/sultanc --backend=llvm --target=riscv64-linux-gnu examples/en/fs/files.sn -o files
qemu-riscv64 ./files
```

### Regenerating the FreeBSD tables

The generators read only the `sys/` and `include/` headers of a FreeBSD source tree.

```sh
git clone --depth 1 -b releng/14.2 https://github.com/freebsd/freebsd-src
python3 tools/generate/generate_freebsd_syscalls.py --src freebsd-src
python3 tools/generate/generate_freebsd_uapi.py --src freebsd-src
```

### Running FreeBSD aarch64 and riscv64 under qemu

The official VM images run under qemu's system emulation (TCG; no KVM needed). On Ubuntu 24.04 the
packages are `qemu-system-arm qemu-system-misc qemu-efi-aarch64 u-boot-qemu opensbi`. The images
are in `https://download.freebsd.org/releases/VM-IMAGES/14.5-RELEASE/{aarch64,riscv64}/Latest/`:
`FreeBSD-14.5-RELEASE-arm64-aarch64-ufs.qcow2.xz` and
`FreeBSD-14.5-RELEASE-riscv-riscv64-ufs.qcow2.xz`. Check them against `CHECKSUM.SHA256`. The 14.2
release is no longer on the mirror; 14.5 runs binaries built against the 14.2 headers. Converting
an image with `qemu-img convert -c -O qcow2` halves its size.

```sh
# aarch64: UEFI firmware, virtio PCI devices, SSH on host port 2223
qemu-system-aarch64 -M virt -cpu cortex-a72 -smp 4 -m 2048 -display none \
  -bios /usr/share/qemu-efi-aarch64/QEMU_EFI.fd \
  -drive file=arm64-aarch64.qcow2,if=none,id=hd0,format=qcow2 -device virtio-blk-pci,drive=hd0 \
  -netdev user,id=n0,hostfwd=tcp:127.0.0.1:2223-:22 -device virtio-net-pci,netdev=n0 \
  -serial unix:ser-aarch64.sock,server,nowait -monitor none

# riscv64: OpenSBI, then U-Boot (S-mode), which boots the image's EFI loader; SSH on 2224
qemu-system-riscv64 -M virt -smp 4 -m 2048 -display none \
  -bios /usr/lib/riscv64-linux-gnu/opensbi/generic/fw_jump.bin \
  -kernel /usr/lib/u-boot/qemu-riscv64_smode/u-boot.bin \
  -drive file=riscv-riscv64.qcow2,if=none,id=hd0,format=qcow2 -device virtio-blk-device,drive=hd0 \
  -netdev user,id=n0,hostfwd=tcp:127.0.0.1:2224-:22 -device virtio-net-device,netdev=n0 \
  -serial unix:ser-riscv64.sock,server,nowait -monitor none
```

The images log `root` in on the serial console without a password. Over the console socket,
install a key in `/root/.ssh/authorized_keys`, add `PermitRootLogin prohibit-password` to
`/etc/ssh/sshd_config`, then run `sysrc sshd_enable=YES; service sshd keygen; service sshd start`
(sshd is off in the images, and generating the host keys takes several minutes on riscv64 under
TCG). Copy a program with `scp -P 2223` (or 2224) and run it over `ssh`. Under TCG on a 4-core host
the aarch64 VM boots in about 3 minutes and the riscv64 VM in about 10, and riscv64 programs run
roughly ten times slower than aarch64 ones.

## Limitations

- The native backend covers four targets; every other target needs the LLVM backend.
- `ve-linux-gnu` has no std OS layer.
- Freestanding and accelerator targets produce objects or assembly only.
- On `x86_64-darwin` and the Windows hosts, a run test executes only when its `// أهداف:` names that host; a test
  that names only `arm64-darwin` and `x86_64-linux` is compiled there but not run.
- `wasm32-wasi` has no processes, threads or file locks, and its sockets are limited to
  preopened ones.

## See also

- [Platform dependencies](platform-dependencies.md): every system interface std imports, per platform.
- [Concurrency](concurrency.md#os-threads): thread support per OS.
- [MSIR and code generation](../internals/msir-and-codegen.md): how backends and linkers fit together.
- [Bootstrap](../internals/bootstrap.md): building the compiler with or without LLVM.
