[العربية](../ar/index.md) | **English**

# SultanC Documentation

This is the documentation for SultanC, a self-hosted systems programming language whose keywords exist in
Arabic and English as two surfaces of the same syntax. The pages are grouped by purpose: the book
teaches the language, the reference specifies it, the internals describe how the compiler works, and the
contributing pages explain how to change it.

The [README](README.md) gives a short overview of the project and its build routes.

## Learn

| Page | What it covers |
| --- | --- |
| [Why SultanC](story.md) | The story of the language: why it started, how its compiler moved from a first prototype to C and then to SultanC itself, and its goal |
| [The SultanC Book](book/SUMMARY.md) | The language from installation to complete programs, chapter by chapter, with projects; every example is compiled and run by `tools/docs/check_guide.py` |

## Reference

| Page | What it covers |
| --- | --- |
| [The `sultanc` command](reference/command-line.md) | Building the compiler, the standard library's location, compiling, running, checking, cross-compiling, the LLVM backend and diagnostics |
| [Type system](reference/type-system.md) | Built-in and structural types, type identity, generics, numeric casts and wrapping arithmetic |
| [Traits and implementations](reference/traits.md) | Traits, impls, a type's own methods, method calls through a trait or a type |
| [Functions and calls](reference/functions-and-calls.md) | Named arguments, default arguments and parameter aliases |
| [Ownership and destruction](reference/ownership.md) | Moves, borrows, copies, drop glue, temporaries, vector capacity and the allocator |
| [Errors](reference/errors.md) | Results, propagation with `?`, `panic`, `std.error`, runtime failures and localized messages |
| [Compile-time evaluation](reference/comptime.md) | `comptime`, declaration annotations and compile-time assertions |
| [Macros](reference/macros.md) | Pattern macros: rules, captures, repetitions, where calls may stand, hygiene, imports and `sultanc expand` |
| [Conditional compilation](reference/conditional-compilation.md) | `@@cfg`, `@@cfg_attr`, `cfg!`, the configuration options, `--cfg` and `--check-cfg` |
| [Modules and imports](reference/modules-and-imports.md) | Import forms, packages and module identity |
| [Intrinsics](reference/intrinsics.md) | `std.intrinsics`: bit counts, byte swaps, rotations, spin hints, fences and the cycle counter |
| [Inline assembly](reference/inline-assembly.md) | `asm!(...)` on x86-64 and AArch64: operands, registers, modifiers, options and the rules to keep |
| [Concurrency](reference/concurrency.md) | Threads, atomics, `Arc`, `Mutex`, `RwLock`, `Condvar`, `Once`, channels and the capture check |
| [The source formatter](reference/formatter.md) | `sultanc fmt`: the canonical layout, `--check`, what the formatter refuses and its rules |
| [Documentation comments and `sultanc doc`](reference/documentation.md) | `///` and `//!`, the marks and links in them, the command and the pages it writes |
| [Formatting](reference/formatting.md) | `std.fmt`: format strings, arguments, custom formatters and the compile-time check |
| [Standard library coverage](reference/std-coverage.md) | What std provides, module by module |
| [Arabic text](reference/arabic-text.md) | Removing tashkeel and tatweel, search normalization, Arabic-Indic digits, words |
| [Targets](reference/targets.md) | Supported operating systems and architectures, and which backend serves each |
| [Platform dependencies](reference/platform-dependencies.md) | Every system function std imports, and what std implements itself |
| [Arabic terminology](reference/arabic-terminology.md) | The canonical Arabic vocabulary of the language, std and diagnostics |

## Internals

| Page | What it covers |
| --- | --- |
| [Compiler architecture](internals/compiler-architecture.md) | The pipeline from source to executable and the layout of `compiler/` |
| [MSIR and code generation](internals/msir-and-codegen.md) | The verified intermediate representation, the native and LLVM backends, and the linkers |
| [Safety flow](internals/safety-flow.md) | How moves, borrows, lifetimes and escapes are checked |
| [Ownership analysis](internals/ownership-analysis.md) | How initial MSIR states ownership and drop elaboration decides destruction |
| [Language wave design](internals/language-wave-design.md) | The design of the 0.1.2 language wave and where the build differs |
| [Interpreter](internals/interpreter.md) | `sultanc run`: execution model, memory model and host calls |
| [Bootstrap](internals/bootstrap.md) | The roots (the WebAssembly seed, the frozen C Stage0), the N-1 and seed-bump policies, the build driver and the CI tiers |
| [The compilation cache](internals/compile-cache.md) | What `sultanc` caches, the key, when nothing is stored and the limits |
| [Thread-local storage](internals/thread-local-storage.md) | `@@thread_local` keys, the MSIR flag, and the storage layout on ELF, Mach-O, LLVM and the interpreter |
| [TLS and cryptography](internals/tls.md) | The TLS 1.3 implementation in std and its cryptographic primitives |
| [iSpeak](internals/ispeak/README.md) | The message layer behind every diagnostic, in Arabic and English, and its [context contracts](internals/ispeak/context-contracts.md) |

## Contributing

| Page | What it covers |
| --- | --- |
| [Contributor guide](contributing/README.md) | Repository layout, development builds, the rules for compiler sources and documentation style |
| [Tests](contributing/tests.md) | Running the test suite, test directives and adding tests |
| [Examples](contributing/examples.md) | The example programs and how they are organized |
| [Releases](contributing/releases.md) | What a release holds, its version and how it is made |
| [Stability](contributing/stability.md) | What is stable, how breaking changes are made, editions and the steps to 1.0 |

## History

These pages are records of past decisions and migrations. They describe the project as it was when they
were written; the guide, reference and internals describe it as it is.

| Page | What it records |
| --- | --- |
| [Byte character literals](history/byte-literal-proposal.md) | A language proposal that has not been adopted |
| [iSpeak history](history/ispeak-history.md) | How the message layer was introduced |
| [iSpeak reason audit](history/ispeak-semantic-audit.md) | A review of every contextual-reason key |
| [Embedded runtime retirement](history/embedded-runtime-retirement.md) | Moving the compiler's embedded runtime into std |
| [OS migration inventory](history/os-migration-inventory.md) | Moving the operating-system layer into std |

## Keeping the documentation current

The implementation is authoritative. When a change alters a contract described here, update the page in
the same change rather than adding a separate status note. Style and conventions are in the
[contributor guide](contributing/README.md).
