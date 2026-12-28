[العربية](../../ar/internals/compiler-architecture.md) | **English**

# Compiler Architecture

SultanC is a self-hosted compiler organized around explicit ownership of compiler facts. A
subsystem defines a concept once, and every other subsystem queries or consumes that result
instead of reconstructing it. This page describes the pipeline from source to executable, the
source layout of `compiler/`, and the rules that keep the subsystems separate. It is written for
people who change the compiler.

## Pipeline

```text
source
  -> tokens                       sultanc_lexer
  -> AST                          sultanc_parse, sultanc_ast
  -> expansion                    sultanc_expand (macros, derives, decorators, `?`)
  -> modules and names            sultanc_metadata, sultanc_resolve
  -> types and patterns           sultanc_typeck, sultanc_trait_selection, sultanc_pattern_analysis
  -> compile-time values          sultanc_const_eval
  -> MSIR generation              sultanc_msir_build (the IR and its verifier: sultanc_middle/src/msir)
  -> ownership                    sultanc_ssf (on MSIR, first)
  -> drop elaboration, passes     sultanc_msir_transform, sultanc_msir_dataflow
  -> code generation              sultanc_codegen_native or sultanc_codegen_llvm, or sultanc_interpreter
  -> object files                 sultanc_codegen_ssa/src/object
  -> linker                       sultanc_link
  -> executable
```

`sultanc_interface` runs the whole sequence, and `sultanc_driver` asks it to for each request (`check`, `run`, or a build with
`--emit=exe|obj|shared|reloc|module|asm|llvm-ir`). The entry point `compiler/sultanc/src/main.sn` only calls
the driver's process entry.

Each stage replaces syntax-level information with a semantic identity. English and Arabic source
spellings converge during lexing: later layers operate on canonical token, symbol and type
identities and have no language-specific semantic paths.

## Source layout

The compiler is packages. Each is a folder of `compiler/` with the package's name, its manifest
`Supax.toml` and its modules in `src/`; a module is imported by its package and its path in `src/`, so
`compiler/sultanc_span/src/source_map/source_file.sn` is `sultanc_span.source_map.source_file`. The
checkout is one workspace (`Supax.toml` at the root) with one `Supax.lock`. A package sees only the
packages its manifest names: an import of another is `SULTANC-MODULE-NOT-FOUND`, and a cycle between
packages is refused when they are resolved.

**Base: usable by every package, and knows no phase**

| Package | Responsibility |
| --- | --- |
| `sultanc_span` | Source files, spans, source maps, identifiers and spelling distance |
| `sultanc_runtime` | Names and contracts of the runtime primitives and services, wide integers |
| `sultanc_error_codes` | Every diagnostic identity and its reasons |
| `sultanc_error_messages` | iSpeak: every user-facing string, in Arabic and English |
| `sultanc_errors` | Diagnostic records, and their terminal and JSON output |
| `sultanc_apfloat` | Software floats, for the compiler's own use |
| `sultanc_target` | Target identity, the registry, target features and runtime symbols |
| `sultanc_lexer` | Tokens, keyword and identifier policy, lexical processing |
| `sultanc_parse` | Syntax: tokens to AST |

**Data: what the phases share, without the code that makes it**

| Package | Responsibility |
| --- | --- |
| `sultanc_ast` | The syntax tree |
| `sultanc_middle` | Names, types, patterns, compile-time values, the MSIR with its builder and verifier, and debug information |

**Engines: work that more than one phase asks for**

| Package | Responsibility |
| --- | --- |
| `sultanc_attr_parsing` | Reading `@@` attributes |
| `sultanc_jisr` | C headers and C sources as modules |
| `sultanc_metadata` | Module discovery, logical module identity and source location |
| `sultanc_trait_selection` | Trait resolution, dynamic dispatch, memory classification |
| `sultanc_abi` | Physical type layout (as LLVM's DataLayout), calling conventions, ABI classification |
| `sultanc_pattern_analysis` | Pattern meaning, exhaustiveness and reachability |
| `sultanc_msir_dataflow` | Analyses on MSIR: control flow, borrow flow, initialized places (as llvm/Analysis) |
| `sultanc_codegen_ssa` | What the code-generation providers share: selection contracts, allocation contracts, object and DWARF writers |

**Phases: each used only by the package that runs them**

| Package | Responsibility |
| --- | --- |
| `sultanc_expand` | Macros, derives, decorators, `?` propagation and the entry result |
| `sultanc_resolve` | Imports, scopes, visibility and lookup |
| `sultanc_typeck` | Type checking of declarations, statements and expressions |
| `sultanc_const_eval` | Compile-time evaluation |
| `sultanc_lint` | Unused names, imports, assignments and `mutable` |
| `sultanc_msir_build` | SultanC to MSIR: functions, expressions, statements, places, patterns, monomorphization |
| `sultanc_ssf` | The ownership and borrow checks, on MSIR before any optimization |
| `sultanc_msir_transform` | Drop elaboration, the transformations and the -O0 to -O3 pipelines (as llvm/Transforms and llvm/Passes) |
| `sultanc_interpreter` | Execution of verified MSIR |
| `sultanc_codegen_native` | The Native provider: selection, register allocation and encoding per architecture, objects and their assembly text |
| `sultanc_codegen_llvm` | The LLVM provider: MSIR to LLVM IR through libLLVM |
| `sultanc_link` | The built-in linkers (ELF, Mach-O, COFF, WebAssembly, SPIR-V) and archive reading |
| `sultanc_test_harness` | Finding `@@test` functions and the program that runs them |

**Top: runs the phases, and what is built on that**

| Package | Responsibility |
| --- | --- |
| `sultanc_interface` | Runs the phases in order: the analysis, the compile of a request, packages, inputs, the compilation cache |
| `sultanc_format` | The source formatter (`sultanc fmt`, and the library the language server calls) |
| `sultanc_doc` | The documentation pages of a package (`sultanc doc`) |
| `sultanc_c_header` | The C header of a program's exported functions (`--emit=header`) |
| `sultanc_ide` | What an editor asks: completion, navigation, renaming, incremental analysis |
| `sultanc_driver` | The command line, the process, the REPL |

**The program**: `sultanc` (`compiler/sultanc/src/main.sn`) only calls `sultanc_driver`.

These rules place a file:

1. A package depends on as few others as it can.
2. A phase is used only by the packages at the top, which run it. No phase imports another.
3. What several phases share is below them all, in `sultanc_ast` or `sultanc_middle`.
4. Shared data is apart from the code that makes it: the types are in `sultanc_middle`, and checking
   them is `sultanc_typeck`.
5. When a lower package needs a piece of a higher one, the piece moves down.
6. What the code-generation providers share is a package of its own.
7. The program only calls the driver.
8. Folders inside `src/` group modules by topic.

Around the compiler:

| Path | Responsibility |
| --- | --- |
| `library/std` | The user-facing standard library |
| `bootstrap`, `bootstrap-wasm`, `cmake` | The seed compilers and the stage build ([Bootstrap](bootstrap.md)) |
| `tests`, `tools` | Qualification suites, generators and audits |

## Frontend

### Names and modules

The name system owns declaration identity, scopes, visibility and symbol resolution. Module
loading owns the relation between logical modules and source files. Consumers use resolved
symbol and module identities and do not repeat lookup rules.

### Types

The type system owns canonical type identity, compatibility, conversion classification and
type-shape queries. Layout and ABI consume type information; they are not alternative type
systems.

### Patterns

Pattern analysis validates pattern meaning and coverage before lowering. MSIR receives the
result of that analysis, not source-pattern syntax that a backend would have to interpret.

### Memory and safety

Memory classification determines properties such as whether a type owns resources. The ownership
legality analysis on MSIR uses those facts to decide value state, moves, borrows, escapes and
control-flow merges. See [Safety Flow](safety-flow.md) and
[Ownership Analysis](ownership-analysis.md).

## MSIR

MSIR is the common execution representation for native code generation and interpretation. It
holds target-neutral operations and canonical IDs and passes through a verifier before any
consumer sees it. The contract is documented in [MSIR and Native Code Generation](msir-and-codegen.md).

## Targets and backends

The target layer composes platform facts. It owns the architecture, the operating system and
environment, the ABI, the object format, the runtime provider, register-rule identity,
backend and finalizer selection, and target support metadata.

Architecture backends own machine-code generation. They select and encode instructions and
expose architecture-specific register constraints. They do not decide operating-system policy or
choose Mach-O or ELF; that separation lets one architecture serve more than one platform without
embedding operating-system assumptions into instruction selection.

Linkers follow object formats, not code-generation providers. `compiler/sultanc_link/src/provider.sn` maps
a target's object format to its linker family, and every supported output of those families is
produced by SultanC's own linker with no C runtime. ELF executables that the built-in ELF linker
does not lay out go to an external linker, `ld.lld` (`$SULTANC_LINKER`, `compiler/sultanc_interface/src/output/external_linker.sn`);
see [Targets](../reference/targets.md) for the per-target status.

## Backend providers and compiler-build capabilities

Five facts about backends are easy to conflate. Each has one owner and one decision point.

| Fact | Owner | Decided by |
| --- | --- | --- |
| Backend that generates the current program | Driver request; default policy `مزود_الخلفية_المفضل` (`compiler/sultanc_target/src/native/backend_provider_query_context.sn`) | `--backend`, or the target default when absent |
| Backends included in a compiler executable | LLVM provider inclusion boundary, logical module `sultanc_codegen_llvm.llvm_codegen` | the build of that compiler (`--module-source`, `SULTANC_COMPILER_LLVM`) |
| Targets a backend supports | Target, `يدعم_مزود_الخلفية` | the registered target |
| External libraries a produced program needs | Linker, `compiler/sultanc_link/src/dependency/llvm.sn` | undefined LLVM C API symbols of the linked objects |
| LLVM available to the running compiler | `compiler/sultanc_codegen_llvm/src/back/toolchain.sn`, reached only through the inclusion boundary | the running compiler's own host loader |

The native provider is part of every SultanC compiler. The LLVM provider is a compiler-build
capability: the target of a compiler executable says nothing about which backends that
executable should contain. A Native-generated `arm64-darwin` compiler built by a WASI-hosted
compiler, for example, must not reference the LLVM C API, because its link would then need a
Darwin `libLLVM` that the WASI host cannot provide
(`SULTANC-LINK-LLVM-LIBRARY-MISSING`).

### The inclusion boundary

The logical module `sultanc_codegen_llvm.llvm_codegen` is the only way the driver
reaches LLVM. It exposes code generation (`ولد_مخرج_بمزود_إل_إل_في_إم`), the inclusion fact
(`مزود_إل_إل_في_إم_مضمن`) and the host libLLVM location (`موقع_مكتبة_إل_إل_في_إم_المضيف`). The
build of the compiler chooses its source:

- `compiler/sultanc_codegen_llvm/src/llvm_codegen.sn`, the default source, is the full provider. It
  imports the LLVM lowering, emission, debug-information and toolchain modules. Stage0 always
  compiles this source.
- `compiler/sultanc_codegen_llvm/src/unavailable.sn` has the same entry points and no LLVM module
  or LLVM C API reference. It is bound with
  `--module-source=sultanc_codegen_llvm.llvm_codegen=compiler/sultanc_codegen_llvm/src/unavailable.sn`.

`--module-source=<module>=<file>` is a driver option of the canonical logical environment. The
module is resolved exactly as an import from the root module spells it, and the file is recorded
as that module key's explicit source location (`أضف_موقع_مصدر_وحدة`), which the source locator
consults before deriving a path. The option replaces the source of an existing non-std module
only. An unknown module (`SULTANC-MODULE-NOT-FOUND`), a second binding or a direct input
(`SULTANC-MODULE-SOURCE-CONFLICT`), a missing file (`SULTANC-IO-INPUT-NOT-FOUND`) and a file that
is not `.sn` (`SULTANC-CLI-UNKNOWN-INPUT-TYPE`) are rejected before any module loads. The option
does not select a backend, a target or a library, and nothing in the compiler depends on the
file name of the program being compiled.

Inclusion is ordinary module reachability in the canonical logical environment. The two sources
of the boundary are alternatives for one module key and never coexist in a program. No
condition namespace was added for it because Stage0 accepts only `الهدف.<field>` predicates
over its own seven target fields and parses every arm of every file it loads, so a new
predicate in any module it loads would stop the bootstrap. An explicit module source is
invisible to Stage0, which compiles the default source.

### Availability rules

An explicit backend is used only if the running compiler includes it and the registered target
admits it.

- `--backend=llvm` on a compiler built without LLVM fails before any module is loaded with
  `SULTANC-BACKEND-UNAVAILABLE` (reason `llvm.backend-not-included`).
- A target that the native backend does not implement (`يدعم_مزود_الخلفية`) fails with the same
  diagnostic. Native-only compilers do not claim universal native coverage.
- With no `--backend`, the target default policy chooses Native where it is implemented and
  LLVM otherwise. On a compiler without LLVM the second case is `SULTANC-BACKEND-UNAVAILABLE`.
  No request ever falls back from one backend to the other.
- `sultanc version` prints the included backends (`backends: native` or `backends: native llvm`).

### Host LLVM and target LLVM

The libLLVM that the running compiler is linked with (`toolchain.sn`: `/proc/self/maps` on
Linux, `dladdr` on Darwin) is a host fact. The driver records it in the link plan only for
outputs whose target is the compiler's registered host target, and a compiler without LLVM has
none. Whether an output needs libLLVM is decided by the linker from the output's own undefined
LLVM C API symbols, never from the producer backend:

- a Native-only compiler has no such symbols and gets no libLLVM dependency;
- an LLVM-enabled compiler for another target, wasm32-wasi included, needs that target's libLLVM
  as an explicit link input or stops with `SULTANC-LINK-LLVM-LIBRARY-MISSING`;
- an arbitrary program that calls the LLVM C API keeps that requirement whichever backend
  generated it.

Unresolved symbols are never ignored. No compiler primitive exposes facts of the compiling
toolchain.

### Stages and self-hosting

Every build of the compiler is one compile of `compiler/sultanc/src/main.sn` at `-O2` by a previous compiler
([Bootstrap](bootstrap.md)). The build driver (`tools/build/steps.sn`, `ترجم_المترجم`) passes the
capability with every compile: without `--enable-llvm` it binds the LLVM boundary to `unavailable.sn`
(`--module-source=sultanc_codegen_llvm.llvm_codegen=compiler/sultanc_codegen_llvm/src/unavailable.sn`),
so a built compiler never depends on libLLVM unless its build asks for LLVM; with `--enable-llvm` it
adds the resolved libLLVM as a link input. The same arguments go to S2, S3 and every compiler `verify`
builds, so the capability survives self-hosting. The backend that generates a compiler (`--backend`)
is independent of the capability: Stage1 from the seed is Native-only and generates with the Native
backend, while an LLVM-enabled compiler can generate a Native-only or an LLVM-enabled compiler with
either backend. On a host without a Native backend (any but Linux, macOS and Windows on x86_64 and ARM64) a compiler that
regenerates itself must contain LLVM and generate with it.

The frozen C Stage0 has no capability input: it builds the default, LLVM-enabled compiler of the pinned
commit, which the release check links with libLLVM (`bootstrap/chain.sh`).

Every compile also passes `--package-graph=build/packages/package-graph.toml`: the compiler and the build
driver import packages, which the build fetches ([Packages](bootstrap.md#packages)).

Direct invocations of an existing compiler on `compiler/sultanc/src/main.sn` compile the on-disk, LLVM-enabled
source. They pass the package graph, and the binding for a Native-only result. A WASI-hosted compiler carries whatever
capability its build chose: to build one, bind the boundary to `unavailable.sn` (a WASI host has no
libLLVM to link), and pass the binding again whenever that compiler builds another Native-only compiler.

```sh
./build.sh                  # Native-only compiler (default)
./build.sh --enable-llvm    # full compiler (Native + LLVM)
./build.sh --enable-llvm --backend=llvm --with=build/sultanc   # full compiler, generated by LLVM

# Directly with an existing compiler
PACKAGES=--package-graph=build/packages/package-graph.toml
NATIVE_ONLY=--module-source=sultanc_codegen_llvm.llvm_codegen=compiler/sultanc_codegen_llvm/src/unavailable.sn
./build/sultanc compiler/sultanc/src/main.sn -O2 --backend=native "$PACKAGES" "$NATIVE_ONLY" -o build/sultanc-native-only
./build/sultanc compiler/sultanc/src/main.sn -O2 --target=wasm32-wasi "$PACKAGES" "$NATIVE_ONLY" -o build/sultanc.wasm
wasmtime run --dir=. build/sultanc.wasm --backend=native compiler/sultanc/src/main.sn \
    -O2 --target=arm64-darwin "$PACKAGES" "$NATIVE_ONLY" -o build/sultanc-arm64-darwin
```

### Backend loading and LLVM targets

The set of backends is fixed when the compiler is built: the LLVM provider is either compiled in or
replaced by its unavailable stub, and SultanC does not load backends dynamically. LLVM's own CMake (`llvm/docs/CMake.rst`, `LLVM_TARGETS_TO_BUILD`)
makes the target components of a libLLVM a property of that library's build, which is why target
support of the LLVM backend stays a target and libLLVM fact and not a compiler-build capability.

## Runtime boundary

`compiler/sultanc_runtime` defines compiler-visible low-level runtime contracts. Target runtime
providers implement those contracts for a platform. User-facing APIs belong in `library/std`. A
platform mechanism that generated code requires may live in the runtime or target layer, while a
library abstraction built on top of it belongs in the standard library. The same rule applies to
networking, DNS, synchronization, process and system services, and similar facilities.

## Bootstrap boundary

Bootstrap exists only to produce the first self-hosted compiler stage. The C Stage0 and the
WebAssembly seed are not second production implementations of SultanC. Production semantics and
runtime behavior are not moved into C or LLVM because the seed could express them more easily;
once Stage1 exists, the main compiler architecture is authoritative. The routes, the seed and the
constraints they put on compiler sources are described in [Bootstrap](bootstrap.md).

## Generated surfaces

Some language surfaces are generated from registries under `tools/generate/registry`
(`token_registry.def`, `type_registry.def`, `identifier_policy_registry.def`, and the system-call
tables). The registry is the source of truth. Generated compiler and bootstrap mirrors are derived
outputs and are never edited as independent policy owners.

## Diagnostics

Semantic subsystems report structured diagnostic identities and source locations. Presentation
selects language and format afterwards, so Arabic and English diagnostics describe the same
compiler event and are not separate error systems. See [iSpeak](ispeak/README.md).

## LSP boundary

A language server is a protocol and editor-semantic consumer. It consumes compiler facts and
standard-library functionality and does not reproduce parser, type, filesystem, JSON, URI or
Unicode policy in parallel.

### Completion

Completion at the cursor (`compiler/sultanc_ide/src/tooling_completion.sn`) works on a line that does not
parse yet. `رقع_مصدر_للإكمال` reads the text before the cursor: the context (a name, the members of
a value after `p.`, the constructors of a Type, a Type position, a record literal's missing fields,
a match's missing cases, a call argument, an import path), and the source with the unfinished
statement removed and its open brackets closed. A statement that ends with `;` is removed with the
blanks after it up to the end of its line, so what follows the cursor on its line (`;`, ` ;`, `);`,
`with`) leaves the same text as a line that ends at the cursor. The tool analyses that text as the
file's unsaved buffer, then asks `إكمال_عند_رقعة_واجهة` for the candidates. Those whose Type fits
what the place expects come first and are marked `يلائم_المتوقع`: the parameter's Type for a call
argument and, for the members of a value, also the Type a `let` writes (`let q: string = p.`), the
result Type of the function a `return` is in, and the parameter of the call the member access is an
argument of (`foo(p.)`).

### Incremental analysis

An editor's session (`compiler/sultanc_ide/src/incremental_analysis.sn`, `ابن_واجهة_في_جلسة`) keeps two
analysed states between requests: std and the packages, and those with every workspace module the
last edits do not reach. A request analyses only the modules after the largest kept state none of
whose modules changed: the changed modules, those the request before changed or the editor has
open, and every module that imports one of them. `إحصاء_جلسة_تحليل` gives the modules analysed,
reused and changed. Every request gives the result of a full analysis; IDs and the order of
diagnostics may differ.

A request that changed at most one module also keeps its final state, with the ownership analysis of
every module. When the texts then differ from that state's in one module only, and in no token
outside its function bodies (comments, spacing, bodies), no importer's facts can change: every
Symbol, Scope and Type the module declared keeps its ID, and an importer depends on the declarations
only. The session then takes a copy of that final state (made ahead by `جهز_جلسة_تحليل` when the
editor waits) and re-checks the module's bodies in it (early cutoff, `افحص_أجسام_وحدة_في_حالة` in
`semantic_pipeline.sn`): it moves the declarations' positions to the new text, binds each body again
in its function's scope (cut back to its parameters), types it, writes out its implicit places,
checks its unsafe operations, thread captures and patterns, sets a rejected body aside as a stage
does, and analyses the module's ownership alone, the others' coming from the final state (each moved
name, left-out function and diagnostic there is one module's). The new locals, scopes, Types and
Patterns are added to the ID spaces; the old bodies' Symbols lose their span and their scopes their
source span, so no query finds them. The kept final state is never changed: each such request starts
from it again, and what the old bodies leave behind does not grow over many edits. The request
reports one module analysed (none when no text differs from the final state's) and `قطع_مبكر`.

The session falls back to the stages above when it cannot account for the edit: a second module
differs from the final state, a token outside the bodies changed (an import, a signature, a
parameter name, a type, a top-level value, a new or removed declaration), the body of a generic
function or of one with compile-time parameters changed (its callers' facts and ownership read it),
the module has an annotation or `module` spellings, is the program's root, did not load, bind or
type whole, has a diagnostic or something set aside, or another module's diagnostic names a place in
its text, a module waits for an import's file, or the re-check meets a binding error, an unknown
name or a failure no body accounts for.

## Change discipline

When changing the compiler:

1. locate the subsystem that owns the fact;
2. change that owner;
3. update consumers through existing contracts;
4. remove obsolete paths after migration;
5. add focused qualification for the changed behavior.

Parallel semantic implementations, hardcoded target defaults and permanent compatibility copies
are avoided because they create conflicting sources of truth.

## See also

- [MSIR and Native Code Generation](msir-and-codegen.md)
- [Safety Flow](safety-flow.md)
- [Interpreter](interpreter.md)
- [Bootstrap](bootstrap.md)
- [Targets](../reference/targets.md)
- [Contributor guide](../contributing/README.md)
