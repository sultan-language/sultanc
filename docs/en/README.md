<div align="center">

<img src="https://raw.githubusercontent.com/sultan-language/sultanc-vscode/main/icons/sultanc-logo.svg" alt="SultanC" width="110">

# SultanC

**A self-hosted systems programming language whose keywords exist in Arabic and in English.**

[![CI](https://github.com/sultan-language/sultanc/actions/workflows/ci.yml/badge.svg)](https://github.com/sultan-language/sultanc/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/sultan-language/sultanc?include_prereleases&label=release)](https://github.com/sultan-language/sultanc/releases)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue)](../../LICENSE)

[The Book](https://sultanc.dev/en/docs/book/title-page/) ·
[Documentation](https://sultanc.dev/en/docs/) ·
[Playground](https://sultan-language.github.io/playground/) ·
[Releases](https://github.com/sultan-language/sultanc/releases) ·
[Contributing](contributing/README.md)

[العربية](../../README.md) · **English**

</div>

---

This is the main source code repository for SultanC. It contains the compiler, the standard library and the
documentation.

SultanC compiles to native machine code and enforces memory safety through ownership and borrow checking at
compile time. Its keywords exist in Arabic and in English as two complete, equivalent surfaces of one
language, and every diagnostic is available in both. The compiler is written in SultanC and compiles itself;
every build is checked by a byte-for-byte self-host fixpoint (S3 == S4).

## Features

- Ownership, borrowing and move checking, performed before code generation
- Algebraic data types and exhaustive pattern matching
- Generics and compile-time evaluation
- Errors as values, with propagation through `?`
- Threads, atomics and synchronization primitives, with a compile-time check on thread captures
- MSIR, a verified intermediate representation modelled on LLVM IR
- Native x86-64 and ARM64 backends, and an LLVM backend for every other target
- Built-in linkers for ELF, Mach-O, PE/COFF and WebAssembly; no libc required on Linux and FreeBSD
- An interpreter that runs the same intermediate representation and standard library as compiled code

## Getting started

Prebuilt archives for Linux, macOS and Windows are published on the
[releases page](https://github.com/sultan-language/sultanc/releases). Each archive contains `sultanc`, the
package manager `supax`, the language server `sultanc-analyzer` and the standard library. The
[installation chapter](book/ch01-01-installation.md) of the book describes installation on each platform.

## Building from source

The build requires a C compiler, `git`, `curl` and `tar`. It starts from the WebAssembly seed committed to this
repository, so no existing SultanC compiler is needed, and the first build downloads the packages the compiler
imports.

```sh
git clone https://github.com/sultan-language/sultanc.git
cd sultanc
./build.sh
```

The compiler is written to `build/sultanc`. `./build.sh verify` checks the self-host fixpoint, and
`./build.sh --enable-llvm` includes the LLVM backend (LLVM 19 to 23). [Bootstrap](internals/bootstrap.md)
describes the seed, the build stages and the hosts without a native backend.

## Platform support

| Operating system | Architectures |
|---|---|
| Linux | x86_64, aarch64, riscv64, loongarch64, ppc64le, s390x, mips64el, sparcv9, i686, armv7 |
| macOS | arm64, x86_64 |
| Windows | x64, arm64 |
| FreeBSD | x86_64, aarch64, riscv64 |
| Android | x86_64, aarch64, armv7 |
| WebAssembly | WASI (wasm32); freestanding wasm32 and wasm64 |

x86_64 and arm64 are served by the native backends; every other target is built through LLVM. See
[Targets](reference/targets.md).

## Documentation

The documentation is published at [sultanc.dev](https://sultanc.dev/en/docs/)
and is built from the [`docs/`](..) directory.

- [The SultanC Book](book/SUMMARY.md): the language, from installation to complete programs
- [Reference](index.md#reference): the type system, ownership, traits, errors, concurrency and the standard library
- [Internals](index.md#internals): the compiler architecture, MSIR, the safety analysis and the bootstrap
- [The `sultanc` command](reference/command-line.md): every command-line option

## Contributing

Contributions are welcome. See the [contributor guide](contributing/README.md) for the repository layout,
development builds, the test suite and the documentation conventions. Report bugs and request features on the
[issue tracker](https://github.com/sultan-language/sultanc/issues).

## License

SultanC is distributed under the terms of the [MIT License](../../LICENSE).
