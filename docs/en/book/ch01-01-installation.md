[العربية](../../ar/book/ch01-01-installation.md) | **English**

# Installation

SultanC is built from source. The compiler is written in SultanC, so the build starts from a small seed
that is part of the repository and uses it to build the real compiler. You do not need an existing
SultanC compiler.

> **Command line notation.** Lines in this book that start with `$` are commands you type in a
> terminal; do not type the `$`. Lines without it are what the command prints.

What you need depends on your system.

| Your system | Route | What you need |
| --- | --- | --- |
| Linux on x86_64 or ARM64 | WebAssembly seed | Git, a C compiler |
| macOS on Apple silicon (M1 and later) or Intel | WebAssembly seed | Git, a C compiler |
| Windows on x64 or ARM64 | WebAssembly seed | Git, a C compiler (MSVC) |
| any other system | WebAssembly seed, then an LLVM-enabled compiler | Git, a C compiler, LLVM 19 to 23 |

The difference is the backend: the part of the compiler that produces machine code. SultanC has its
own backend, called Native, for Linux, macOS and Windows on x86_64 and ARM64. On any other system the
compiler produces code through LLVM, so LLVM has to be installed before you build.

The compilers that macOS on Intel and Windows build for themselves have not been run on those systems
yet; the project's CI runners will be their first run.

## Linux (x86_64 and ARM64)

Install the tools with your distribution's package manager:

```console
$ sudo apt install git build-essential     # Debian, Ubuntu
$ sudo dnf install git make @c-development # Fedora
$ sudo pacman -S git base-devel            # Arch
```

Then build:

```console
$ git clone https://github.com/sultan-language/sultanc.git
$ cd sultanc
$ ./build.sh
build: translating the seed to C (bootstrap-wasm/seed/sultanc.wasm.zst)
build: compiling C (11 files)
build: seed compiler: build/bootstrap/seed/sultanc-stage1
build: building the build driver (tools/build)
build: building the compiler from compiler/ with the seed compiler
build: compiler: build/sultanc
```

The last line names the result: the compiler is `build/sultanc`. The first build starts from the seed;
every later `./build.sh` takes one step from the compiler you already have, and does nothing when the
compiler's sources have not changed. `./build.sh --verbose` also shows each command it runs.

Without a shell, one C file does the same build, with only the C compiler, and ends with the same
`build/sultanc`:

```console
$ cc -o build-bootstrap bootstrap-wasm/bootstrap.c && ./build-bootstrap
```

To check the compiler, `./build.sh verify` builds it, builds it again with itself, and requires the two
to be identical (`./build-bootstrap --verify` without a shell). The commands for maintainers
(`./build.sh seed-update`, `seed-check` and `chain`) are in [Bootstrap](../internals/bootstrap.md).

## macOS (Apple silicon and Intel)

The C compiler comes with Apple's command line tools:

```console
$ xcode-select --install
```

Then build with the same commands as on Linux:

```console
$ git clone https://github.com/sultan-language/sultanc.git
$ cd sultanc
$ ./build.sh
```

## Windows (x64 and ARM64)

`build.sh` needs a POSIX shell, so on Windows the one C file builds the compiler. Open a developer
command prompt of Visual Studio (it puts `cl` on the `PATH`), clone the repository and build:

```bat
> git clone https://github.com/sultan-language/sultanc.git
> cd sultanc
> cl /Fe:build-bootstrap.exe bootstrap-wasm/bootstrap.c
> build-bootstrap.exe --cc=cl
```

The compiler is `build\sultanc.exe`.

## Every other system

These systems have no Native backend. `./build.sh` (or `build-bootstrap`, which needs only a C compiler)
still ends with `build/sultanc`, but there it is the seed compiler: it runs on your system and generates
code only for the six Native targets and wasm32-wasi, and the build says so in one line.

A compiler that generates code for such a system itself goes through LLVM; [Bootstrap](../internals/bootstrap.md#hosts)
describes how to build one.

## The result

A build takes a few minutes. When it finishes, the compiler is `build/sultanc`. Check that it runs:

```console
$ build/sultanc --lang=en version
SultanC development
backends: native
```

`--lang=en` asks for English; without it, the compiler answers in Arabic. The last line lists the backends your compiler contains: `native`, `llvm`, or both.

## Installing `sultanc` and Supax

Supax is SultanC's package manager. It creates projects, fetches the packages they depend on, and
builds, runs and tests them. Its installer also puts `sultanc` and the standard library on your
`PATH`. Clone Supax next to the compiler and run the installer, giving it the compiler's folder:

```console
$ cd ..
$ git clone https://github.com/sultan-language/supax.git
$ cd supax
$ tools/install.sh ../sultanc
```

On Windows, run `tools\install.ps1` instead. Both put `sultanc`, `supax` and the standard library in
the folder `.supax` in your home folder, and add `.supax/bin` to your `PATH`. Open a new terminal and
check:

```console
$ sultanc --lang=en version
$ supax --lang=en --help
```

## Trying SultanC without installing

The [playground](https://sultan-language.github.io/playground/) compiles and runs SultanC in your
browser. It is enough for the programs in the first chapters of this book.
