[العربية](../../ar/internals/jisr.md) | **English**

# Jisr: the C frontend

Jisr (جسر, "bridge") is SultanC's own C frontend. `import "x.h"` and `import "x.c"` go through it: it preprocesses,
parses and analyses the C file for the target being compiled and writes its declarations as a SultanC module. A `.c`
import is also compiled through the SultanC pipeline, so no C compiler is needed on any target. This page describes the
pipeline, the code owners, how C declarations map to SultanC, what compiled C code supports, how several C imports
share one program, how C diagnostics reach the user, and the limits. The user-facing rules are in
[Modules and imports](../reference/modules-and-imports.md#c-headers-and-sources).

## Pipeline

```text
import "x.c"  (module loading: compiler/sultanc_metadata/src/locator/source_locator.sn)
    |
    v
translate.sn   file lookup per target, preprocessor choice, a.c+b.c units, SULTANC_C_DUMP
    |
    v
jisr.sn        target data model, include search, host-header fallback
    |
    +--> lexer.sn -> preprocessor.sn -> parser.sn (+ types.sn, literals.sn, headers.sn)
    |
    +--> body.sn -> lower.sn     function bodies and initializers of a .c import
    |
    v
emit.sn        the SultanC module text; shared.sn and units.sn merge it with other C imports
```

The generated module is ordinary SultanC: the rest of the compiler (names, types, safety, MSIR, the Native and LLVM
backends and the interpreter) sees no C.

## Owners

| Concern | File |
|---|---|
| Spelling interner, tokens, hide sets, the diagnostic record handed to `compiler/sultanc_errors/src/foreign_c.sn`, the quoted-include directory rule | `compiler/sultanc_jisr/src/core.sn` |
| Translation phases 1-3: UTF-8 source (std.string.utf8), C23 identifiers (XID_Start/XID_Continue through the `unicode_ident` package), universal character names, pp-numbers, digraphs, splices, comments | `compiler/sultanc_jisr/src/parser/lexer.sn` |
| Integer, floating, character and string literals (C17 6.4.4, 6.4.5), escapes, u/U/L/u8 encodings | `compiler/sultanc_jisr/src/parser/literals.sn` |
| The C data model of a registered target (pointer width, LLP64/LP64/ILP32, 16-bit int, char and wchar_t signedness, long double, va_list kind) | `compiler/sultanc_jisr/src/units/target.sn` |
| The predefined macros of a target: Clang's | `compiler/sultanc_jisr/src/units/predefined_macros.sn` |
| The headers of a compiler (`stddef.h`, `stdarg.h`, `stdint.h`, `limits.h`, `float.h`, ...), with the names and types of Clang 20.1.2's. They are C files whose text is built into the compiler, so no program needs them beside it | `compiler/sultanc_jisr/src/headers/`, `compiler/sultanc_jisr/src/units/compiler_headers.sn` |
| The packages of C files a compilation has ([below](#the-packages-of-c-files)), and their folders | `compiler/sultanc_span/src/source_map/c_packages.sn` |
| The directories the headers of a target are in, and the C library's own macros | `compiler/sultanc_jisr/src/units/system_headers.sn` |
| The headers of macOS' frameworks | `compiler/sultanc_jisr/src/units/frameworks.sn` |
| The Windows SDK and Visual Studio's tools installed on a Windows host | `compiler/sultanc_jisr/src/units/windows_sdk.sn` |
| The parts of a C library that are in each program (glibc's `atexit` and `stat`, what MinGW-w64 adds to the DLLs of Windows, all of WASI's C library), compiled from its sources | `compiler/sultanc_jisr/src/units/c_library_parts.sn` |
| The builtins of Clang's processor headers (`__builtin_ia32_*`, `__builtin_neon_*`) as C over the lanes of their vectors | `compiler/sultanc_jisr/src/translate/processor_builtins.sn` |
| The functions the processor headers only declare (`_mm_pause`, `_InterlockedExchange`, ...), by their names | `compiler/sultanc_jisr/src/preprocessor/library_builtins.sn` |
| The `__builtin_*` functions that are C text: a definition over the predefined macros, or a C library function | `compiler/sultanc_jisr/src/preprocessor/builtins.sn` |
| `#include`/`#include_next`/`#import`, macros, `#if` arithmetic, `__has_*`, `#embed`, `#pragma once/pack/push_macro`, `_Pragma`, `__pragma` (the `-windows-msvc` targets), `#error`/`#warning`, the `cc -E -dD` reader | `compiler/sultanc_jisr/src/preprocessor/preprocessor.sn` |
| C types, record layout (System V and Microsoft bit-fields, packed, aligned, flexible arrays), compatibility | `compiler/sultanc_jisr/src/translate/types.sn` |
| The instructions behind the processor headers' builtins, and the features and constants each needs | `compiler/sultanc_jisr/src/preprocessor/x86_builtins.sn`, `x86_vector_builtins.sn`, `x86_builtin_rules.sn`, `arm64_builtins.sn` |
| Finding a processor's builtin in those tables by its name | `compiler/sultanc_jisr/src/preprocessor/builtin_tables.sn` |
| Which target features a C function has, and the calls that need more | `compiler/sultanc_jisr/src/translate/target_features.sn` |
| How C passes and returns a record by value on the target, as the words of a SultanC record | `compiler/sultanc_jisr/src/translate/value_passing.sn` |
| Declarations, declarators, extensions, `_Static_assert`, integer constant expressions | `compiler/sultanc_jisr/src/parser/parser.sn` |
| The arithmetic of integer constants wider than 64 bits | `compiler/sultanc_jisr/src/parser/integer_constants.sn` |
| Typed expression and statement trees of function bodies and initializers | `compiler/sultanc_jisr/src/translate/body.sn` |
| Lowering compiled C to SultanC (memory, control flow, va_list, 128-bit and `_BitInt` arithmetic, thread-locals) | `compiler/sultanc_jisr/src/translate/lower.sn` |
| The builtins of compiled code that are operations: checked arithmetic, bit counts, atomics | `compiler/sultanc_jisr/src/translate/builtin_operations.sn` |
| The operands, registers and text of an `asm` statement | `compiler/sultanc_jisr/src/translate/inline_assembly.sn` |
| `long double` wider than `double`, `_Float128`, `_Float16` and `__bf16`: their constants and their arithmetic in software | `compiler/sultanc_jisr/src/translate/long_double.sn` |
| Vectors, complex numbers and `_BitInt` wider than 128 bits: their operators as expressions on their parts | `compiler/sultanc_jisr/src/translate/compound_values.sn` |
| Arrays whose length is known at run time | `compiler/sultanc_jisr/src/translate/variable_arrays.sn` |
| The products an addition takes in with one rounding | `compiler/sultanc_jisr/src/translate/contraction.sn` |
| The calls of `cleanup` functions at the ends of scopes | `compiler/sultanc_jisr/src/translate/cleanup.sn` |
| The C `main`, constructors, destructors and `ifunc` resolvers | `compiler/sultanc_jisr/src/translate/program_start.sn` |
| Calls whose signature SultanC cannot spell, and the C entries of such functions | `compiler/sultanc_jisr/src/translate/c_calls.sn` |
| `asm` outside functions | `compiler/sultanc_jisr/src/translate/file_assembly.sn` |
| The files the text of an `asm` names (`.include`, `.incbin`) | `compiler/sultanc_jisr/src/translate/assembly_files.sn` |
| The functions, objects and labels the text of an `asm` names | `compiler/sultanc_jisr/src/translate/assembly_symbols.sn` |
| Sections of objects and functions | `compiler/sultanc_jisr/src/parser/sections.sn`, `compiler/sultanc_jisr/src/translate/section_objects.sn` |
| The SultanC module: records, opaque types, aliases, externs, constants, skipped declarations | `compiler/sultanc_jisr/src/translate/emit.sn` |
| One declaration per program across C imports | `compiler/sultanc_jisr/src/units/shared.sn` |
| Several translation units in one import (`a.c+b.c`) | `compiler/sultanc_jisr/src/units/units.sn` |
| Driver: data model, include search, the module for one file | `compiler/sultanc_jisr/src/jisr.sn` |
| Entry from module loading, file lookup, external preprocessor or compiler on request | `compiler/sultanc_jisr/src/translate/translate.sn` |

Generic text, ASCII, UTF-8, Unicode and path work comes from std (std.str, std.num.ascii, std.string.utf8,
std.path) or, for Unicode identifiers, the `unicode_ident` package. Only C's own rules stay in Jisr: what an identifier may contain, escape sequences, integer
suffixes, the quoted-include search.

## Preprocessing and include search

Jisr's own preprocessor is the default. `SULTANC_C_PREPROCESSOR=cc` selects the system C compiler's (`cc -E -dD`, or
`$CC`), whose output Jisr reads; any other value is `SULTANC-C-INVALID-PREPROCESSOR`. `SULTANC_C_DUMP=<file>` writes
the generated module.

The search order is the importer's directory, the folders the library's `jisr.h` names (below), `$SULTANC_C_INCLUDE`
(`:`-separated), then the target's directories (`system_headers.sn`):

1. The compiler's headers, which are in the compiler itself.
2. The processor headers (`immintrin.h`, `arm_neon.h`, ...), when the program has the package `c_vectors`.
3. The C library's. For the host's own target, the installed one when there is one: `/usr/include` and its multiarch
   directory, the macOS SDK, or on Windows the SDK and Visual Studio's tools. For every other target, and for a host
   without one, the headers in the package of the target's C library: the architecture's, the C library's, then the
   system's.
4. For the host's own target, the directories its other libraries keep their headers in.
5. The frameworks of the installed macOS SDK: `<Name/File.h>` is `Name.framework/Headers/File.h`, then
   `PrivateHeaders`, and a framework inside another is found from the outer one's headers.

`$SULTANC_C_SYSROOT` names a root whose directories take the place of 3 to 5.
Two systems do not let others give their C library: Android's headers come from its kit (name it with
`$SULTANC_C_SYSROOT`), and those of the `-windows-msvc` targets from an installed Visual Studio. Without them, and on a target
with no system, only the compiler's headers are available (`SULTANC-C-NO-SYSTEM-HEADERS`).

### The packages of C files

A program that has no C, or has C for the host's own system, needs none of these. C for another system needs one, which the
program names in its `Supax.toml`, once or for that system alone (`[target.'cfg(...)'.dependencies]`):

| Package | What it has | Targets |
|---|---|---|
| `c_vectors` | the headers of the vector instructions of x86 and ARM | every one |
| `c_linux` | glibc's headers, the kernel's, and what each glibc library exports | `*-linux-gnu*` |
| `c_windows` | MinGW-w64: headers, the parts of its runtime a program holds, definition files | `*-windows-gnu` |
| `c_macos` | the headers of macOS and the list of what its system library exports | `*-darwin` |
| `c_freebsd` | the headers of FreeBSD and what each library exports | `*-freebsd` |
| `c_wasi` | wasi-libc: headers and sources | `wasm32-wasi` |

They hold their projects' own files, each under its own licence, and a package with C files of its own may depend on them.
The compiler takes a package's folder from the package graph, and from `$SULTANC_C_PACKAGES/<name>` when the graph has none.
An `#include`, or an `import` of a header, that only a package would have satisfied names that package in its
error.

The macros a file finds defined are Clang's for the target (`predefined_macros.sn`). With the headers of a
package the C library's version is defined too (`__GLIBC_MINOR__`, `__FreeBSD_version`), so a header
declares what the oldest supported version has.

The declarations written are those of the imported file's family: the file and the other headers under its root (the
include directory it was found in, or a project file's directory). Other headers are read for their types, enumerators
and macros.

### The settings of a C library: `jisr.h`

A C library is written to be built with macros and include folders its own build system gives. In SultanC they are in a C
file beside its sources, `jisr.h`, which Jisr reads before the first line of each `.c` or `.h` file imported from that
folder or one below it, as `cc -include` does:

```c
#define HAVE_CONFIG_H 1
#pragma jisr include "../include"
```

- **Which one**: the nearest, from the C file's own folder up to the folder with `Supax.toml`. A program without
  `Supax.toml` has it in the C file's own folder alone. One file applies; it includes the one above it when it wants both
  (`#include "../jisr.h"`). So a library's settings never reach another package's C files (`ملف_إعداد_جسر`, `jisr.sn`).
- **`#pragma jisr include "FOLDER"`** adds an include folder, relative to the folder of the file with the line.
- **`#pragma jisr standard "c89"`** (or `"c90"`) is for a library older than C99: implicit `int`, and calls of functions
  without a declaration.
- These two are the only settings that are not C itself; another `#pragma jisr` there is `SULTANC-C-UNSUPPORTED`, and other
  C compilers ignore the line (C17 6.10.6p1). The libraries to link are the `link` clause's.
- What `jisr.h` defines is seen by the C files, not by the SultanC program: it is not part of the module.
- `SULTANC_C_PREPROCESSOR=cc` and `SULTANC_C_COMPILER=cc` give the same to the C compiler, with `-include` and `-I`.

## Declarations

| C | SultanC |
|---|---|
| integer and floating types | the type of the same width on the target (`int` is `i32`, `long` follows LP64/LLP64/ILP32; `__int128` and `_BitInt(65..128)` are `i128` / `u128`) |
| `char *` / `const char *` | `*mutable u8` / `*u8` |
| other pointers | typed: `*T`, `*mutable T`, `*unit`; `const` decides `*T` or `*mutable T` at each level |
| a pointer to a function, or to a type with no SultanC form | an address word of the target's pointer width |
| a struct whose C layout is SultanC's natural layout | a record (an array member is a tuple) |
| a union, a record with bit-fields, a packed record | opaque storage of the C size and alignment, `{ opaque: (u64, ...) }`; in a call, see "Records by value" |
| a struct or union only declared, one a header declares incomplete and only a `.c` unit defines, one with no SultanC layout | `public type NAME = opaque;`, its pointers `*NAME` / `*mutable NAME` |
| `typedef` | a type alias (an alias of an opaque type is the same type); of `void`, an alias of `unit`; of an array, an alias of a tuple; of a function type, nothing, without a warning (a pointer to it is an address word) |
| an `enum` tag | an alias of the enumeration's integer type, `enum_NAME` when an ordinary identifier has the name |
| a function | `public extern def` with parameters `p0`, `p1`, ...; an asm label is its link name |
| a variadic function | its fixed parameters and the link name `SYMBOL...N` (a C variadic call shape) |
| an object | external data, `public extern let x: mutable T = "x";`; without `mutable` when it is `const` |
| an array object, of known or unknown length | what its name gives in C, the address of its first element: `public extern let a: *mutable T = "a[]";`, `*T` when the elements are `const` |
| an enumerator, a C23 `constexpr` integer, an object-like macro whose expansion is a constant (`((destructor)-1)`, one cast to a function pointer, too) | `public let`, typed as C types it |
| a function-like macro whose body is one call of a prototyped function, each parameter a whole argument | a header function (below), typed by the callee's prototype |

A C name that is a SultanC keyword or builtin gets a trailing `_` and keeps its C symbol as link name. A name C reserves
for the implementation (`__x`, `_X`) is not written from a system header. A C name SultanC identifiers cannot spell is
left out of the module and spelled `_uXXXX` inside compiled code.

A `.c` import provides what it defines: its functions through their wrappers, and its objects with external linkage,
each declared as a header declares it and bound to the definition by its symbol; a thread-local scalar is the module
variable itself, and a thread-local array or record has no SultanC form. Its prototypes and `extern` object declarations name another file's or a library's, so
they are not written, and a name two imports mention has one declaration.

A declaration with no SultanC form is left out, never written with a wrong type: the module records it as
`// skipped NAME (file:line): c.skipped.... [SULTANC-C-...]` and the import reports a warning with that typed reason, unless
it is in a header of the system: warnings there are not reported, as in every C compiler. A
struct used only through pointers is ordinary C and has no diagnostic. The C lines the messages of an import quote come
from one table: each file is read once, with the offset of every line.

## Compiled `.c` imports

`body.sn` builds typed trees of every function body and initializer, and `lower.sn` turns them into SultanC: C memory
through raw pointers, a frame block per function, a global per object, structured control flow with a block
dispatcher for `goto`, irregular `switch` and computed `goto`, and va_list for System V, AAPCS64 and `char *` targets.
A va_list parameter is what the target's ABI says: a pointer to the caller's list (System V), a 32-byte structure passed
by value, so the callee moves its own copy (AAPCS64), or a plain pointer (Apple, Windows).
Supported: C11 statements and expressions, case ranges, compound literals, designated initializers, static locals,
initialized globals, function pointers, statement expressions, `_Generic`, variadic definitions, calls of C library
functions (variadic too), reads and addresses of C library objects, variable-length arrays in every dimension,
`__int128`, `_BitInt` of any width, complex numbers, GCC vectors, `_Atomic` and `volatile`, the attributes `cleanup`,
`constructor`, `destructor`, `alias`, `weak` and `ifunc`, thread-local objects (one copy per thread), `long
double` in the target's format, and the GCC and Clang builtins C libraries use.

**The translation unit.** A `.c` import compiles every function with external linkage that its translation unit
defines, whichever file the definition is in: a `.c` file or a project header the imported file includes counts as the
file itself does (C17 5.1.1.1), and an error in such a definition fails the import. System headers (found after the
`$SULTANC_C_INCLUDE` directories) and inline definitions, which are not external ones (6.7.4p7), are the exceptions.

**Alignment of objects.** An object is aligned as its declaration (`_Alignas`, `aligned`) or its type asks (6.7.5), in
each storage duration. On x86-64 an array of 16 bytes or more that asks for none is aligned to 16 bytes, as the ABI
wants. The frame starts at an address aligned to 16 bytes; when an object needs more, the block has
that much room more and starts at the next address so aligned. Each thread's copy of the thread-local objects does the
same.

Nothing is written in the frame when a function begins: an object without an initializer holds what was there (6.2.4p6,
6.7.9p10), and one with an initializer is written where its declaration stands, the rest of an array or a structure with
zeros (6.7.9p21). So a large array in a block costs only the elements the program uses.

**`switch` and `goto`.** A `switch` whose cases do not nest as SultanC's `match` does, and every `goto`, run in a block
dispatcher: one `match` over the block's number in a loop. A `switch` picks its block with one `match` too, so the
backends make a jump table of it and a function of hundreds of cases stays linear to compile. At -O1 and above the
dispatcher's jumps become direct ones ([State machines](msir-and-codegen.md#state-machines)).

**Arithmetic.** C integer arithmetic and every address computation (a member, an element, a frame or data offset) use
the wrapping primitives at the operation's own width: the C result modulo 2^N, one instruction, and no overflow check.
Division by zero stops the program with a message and raises no SIGFPE (it is undefined, C17 6.5.5p5). A bit-field in an
expression has type `int` when `int` holds its values (6.3.1.1p2).

**Objects.** Each array and record, of the file and of a function (`static`), is a global of its own in the section C
compilers give it: read-only data, data or zeroed data. A scalar is a SultanC module variable, and the unit's string
literals are one read-only object. A function reaches each by its constant address. The constants of an initializer are
the object's bytes in the program; the addresses in it are written when the unit is initialized.

**Lines and names in a debugger.** The SultanC text carries the C place of each statement as a comment line,
`//@LINE:COLUMN FILE`, which holds until the next one; `//@` ends it. The debug writers tell a debugger these places
(`source_map.sn`), after the `#line` directives before them (C17 6.10.4), and no place for the text that is not C. A C
function, its parameters, its variables and the unit's scalars have their C names (`c_debug_names.sn`). The function
through which SultanC code or another file enters the C function `f` is `f{{entry}}`: a breakpoint on `f` stops in the C
function.

**C types in a debugger.** The comment lines before a function or an object also give its C type and those of its
variables (`debug_types.sn` states their form): base types, pointers, arrays, structs, unions, bit-fields, enumerations,
typedefs, qualifiers and function types. `c_debug_records.sn` reads them, `c_debug_registration.sn` joins each variable
to its value, its place in the function's frame or its address, and the DWARF, CodeView and LLVM writers describe them as
C compilers do. A block with variables is a scope of its own, and a static object belongs to the block that declares it.
An array of variable length is shown by its address, since its number of elements is not described.

**Initializers.** The elements of each initializer are collected in a list of its own, so an array of unknown size is
complete before the next constant expression measures it. After a designator the list goes on with the member that
follows inside the designated object, and a braced list given again for an object replaces all of it (C17 6.7.9p17-19).
A compound literal outside every function is a static object (6.5.2.5p5).

**Transparent unions.** A parameter whose type is a union with `__attribute__((transparent_union))` has the type of the
union's first member, as the C ABI passes it (`connect` and `bind` of glibc under `_GNU_SOURCE`). An argument may have
the type of any member; in a definition the body sees the union, filled from the first member.

**`long double`.** x87's 80-bit format and binary128 have no SultanC scalar. A value is two words, and each operation is
a helper of the module that computes on 128-bit significands and rounds to nearest, ties to even, as the hardware does.
Where `long double` is `double` (Apple arm64, Windows but for `x86_64-windows-gnu`, whose format is x87's) it is `f64`.

**Builtins.** `builtins.sn` declares the ones that are ordinary C (`__builtin_memcpy`, `__builtin_fabs`) before the
file's first line; `body.sn` types the generic ones (`__builtin_add_overflow`, `__atomic_*`, `__sync_*`,
`__builtin_isnan`, `__builtin_choose_expr`) as expressions. An atomic object of 8 or 16 bits changes in a
compare-exchange loop on its word. The parser's constant evaluator computes the ones an integer constant expression may
call, so they work in `_Static_assert`, array bounds and enumerators.

**Compound values.** Jisr keeps a vector, a complex number and a `_BitInt` wider than 128 bits as a record, and
`compound_values.sn` writes each operator as expressions on its parts: `a + b` of two vectors is the vector of the sums of
their lanes. Each operand is evaluated once. The rules are Clang's (CodeGen/CGExprComplex.cpp, CGExprScalar.cpp):
multiplication and division of complex numbers treat infinities and NaNs as C17 annex G does, and
`__builtin_shufflevector`, `__builtin_convertvector`, `__builtin_elementwise_*` and `__builtin_reduce_*` are there too.

**Constants.** An integer constant expression is computed at the full width of its type, `__int128` and a `_BitInt` of any
width included; an operand of a cast may be a `float` or `double` constant. The enumerators of an enum with a value beyond
`int` all have the enum's type, as GCC gives them. A `switch` on a value wider than 64 bits finds its label by comparisons
in a balanced tree (`رقم_حالة_واسعة_جسر`).

**The processor headers.** `<immintrin.h>`, `<arm_neon.h>`, `<arm_acle.h>`, `<intrin.h>`, `<cpuid.h>` and those of the
other processors are Clang's own files. Their functions call builtins of the compiler, and `processor_builtins.sn` gives
the meaning of each as C over the lanes of its vectors: the code runs on every backend, in the interpreter, and on a
processor without the instruction. `asm` is used only for what C cannot say: control registers, fences, counters and
random numbers, and for the instructions after SSE4.2, which need the processor to have them. Their builtins are tables:
`x86_builtins.sn` and `x86_vector_builtins.sn` give the instruction and operands of each, `x86_builtin_rules.sn` the
features it needs and its constants' ranges, and `arm64_builtins.sn` those of NEON. x86 has the builtins of every
extension, AMX and AVX10.2 included, and AArch64 all of `<arm_neon.h>`; a function whose builtin is not there is reported
where it is used. The tiles of AMX have either the numbers the program gives them (`_tile_dpbssd`) or are values
(`__tile1024i`): such a value is kept in memory, and each function of values sets the shapes of the tiles, loads its
operands, stores the result and releases the tiles. `__builtin_cpu_supports` asks the processor. Some functions are only declared in these
headers and known to the compiler by their names, `_mm_pause` and `_mm_getcsr` among them and, for Windows, the
`_Interlocked` and bit functions of `<intrin.h>`; `library_builtins.sn` has them. A program that defines one of them
itself calls its own.

**Target features.** On x86, `-march=CPU`, `-mFEATURE` and `-mno-FEATURE` choose the processor C is compiled for, and
`__attribute__((target("avx2")))` adds to it for one function. The features of each processor and those a feature implies
are in `sultanc_target`'s `x86_features.sn`; the predefined macros (`__AVX2__`) follow from them. A call of a builtin or an
`always_inline` function that needs a feature its caller lacks is `SULTANC-C-TARGET-FEATURE`, which names the feature
(`target_features.sn`; the rules are Clang's, CodeGen/CodeGenFunction.cpp, checkTargetFeatures). The options change
imported C only: SultanC code uses the baseline of its target. A `target` attribute has no effect on AArch64.

**Fused multiply-add.** `a * b + c` of one expression is rounded once where the function's processor has the instruction,
as Clang's default is (`-ffp-contract=on`): on x86-64 with the `fma` feature, and always on AArch64, 64-bit RISC-V, POWER,
z/Architecture and LoongArch. Elsewhere, and across two statements, the product is rounded first. `#pragma STDC FP_CONTRACT` and `#pragma clang fp contract` turn it off and
on for the file or a block; `contract(fast)` means `on`. `contraction.sn` finds the products (the rules are Clang's,
CodeGen/CGExprScalar.cpp, tryEmitFMulAdd). SultanC's own `a * b + c` has two roundings on every target.

**Sections.** `__attribute__((section("NAME")))`, `#pragma section`, `#pragma clang section`, and on Windows
`__declspec(allocate("NAME"))` with `#pragma data_seg` and its like, put an object or a function in the section NAME of
the object file; on Apple systems the name is `segment,section`, with an optional type and attributes. `used` keeps a
definition nothing names, and `retain` keeps its section from the linker (`parser/sections.sn`,
`preprocessor/section_pragmas.sn`, `translate/section_objects.sn`). The bounds of a section are `__start_NAME` and
`__stop_NAME` on ELF and WebAssembly, for a NAME that is a C identifier, and `section$start$SEGMENT$NAME` and
`section$end$SEGMENT$NAME` as `asm` labels on Apple systems; on Windows sections `NAME$a` and `NAME$z` stand before and
after `NAME$m`. A use of a bound keeps the section in the program. An
object in a section the loader reads (`.init_array`, `.CRT$XCU`, `__DATA,__mod_init_func`) may hold the addresses of
functions; in the other sections an object whose value has addresses gets them when the program starts. WebAssembly has
sections of data only, so a function's is ignored there.

**`_Atomic` and `volatile`.** Every access of an `_Atomic` object is an atomic operation of its width, up to 8 bytes, in
sequential order unless the call names another; `<stdatomic.h>` is Clang's. A `volatile` access is made where it is
written, once, in program order, whether or not its value is used: an object of up to 8 bytes with one load or store of
its width. A `volatile` bit-field is read, and written after a read, in the word of its declared type when that word
lies in the structure and holds no member that is not a bit-field, else in a narrower one. An access of a larger
`volatile` object, or of a whole structure, is not one instruction, and a read of it that nothing uses is dropped.

**`asm` statements.** The compiler assembles them itself, on x86-64 and AArch64. `body.sn` parses the GNU form: outputs,
inputs, clobbers, named and tied operands, constants, condition outputs (`=@ccz`), operand modifiers, and variables
declared in a register (`register long x asm("x8")`). `inline_assembly.sn` chooses a register, memory or a constant for
each constraint. A function with the attribute `naked` is its `asm` statements alone, without an entry or an exit of the
compiler's: on x86-64, and on AArch64 for Apple systems and Windows; elsewhere the attribute is an error.
`lower.sn` writes the statement as a call of an external function whose link name is the statement:

```text
*asm|FILE:LINE|CONSTRAINTS|TEXT
```

(`compiler/sultanc_middle/src/msir/inline_assembly.sn`). No such symbol is linked: each backend puts the statement where
the call is. The Native backends assign the operands' registers, save what the statement changes, and assemble the text
(`inline_assembler.sn` of each architecture; the AT&T syntax on x86-64, and Intel's after `.intel_syntax`, which
`intel_syntax.sn` reads), byte for byte as the GNU assembler does: they are those of binutils 2.42 and, with them, what
2.47 added. `.code16`, `.code16gcc` and `.code32` begin code of the processor's other modes, until `.code64` or the end
of the text. The
instructions are its own tables (`instruction_templates.sn`, `apx_templates.sn` for what APX adds, and `vector_templates.sn` for AVX,
AVX-512 and the others with a VEX or EVEX prefix; on AArch64 `scalable_templates.sn` and `scalable_matcher.sn` for SVE and SME); its data and alignment directives and the numbers in them are in
`inline_assembly_text.sn` and `inline_assembly_float.sn`, its macros, repetitions, conditions and symbols with a value
(`.macro`, `.irp`, `.rept`, `.if`, `.set`) in `inline_assembly_macros.sn`. On AArch64, `ldr x0, =value` takes its value
from a literal pool, at `.ltorg` or after the code of the function, and `.arch`, `.cpu` and `.arch_extension` say which
instructions the text may have: SVE and SME ones need `.arch armv8-a+sve` or its like, and work on the registers the text
itself names. The LLVM backend writes an inline asm call. A
program with an `asm` statement is not interpreted: `sultanc run` builds it and runs it. A statement without text, a
compiler barrier, works on every target. An instruction the assembler does not know is `SULTANC-C-UNSUPPORTED` at the
statement's line. SultanC's own [`asm!(...)`](../reference/inline-assembly.md) lowers to the same call, so everything after
MSIR is one implementation.

An `asm goto` answers the number of the label it left by, and the block dispatcher goes there. An operand in an x87
register, `t`, `u` or any of them (`f`), is loaded before the text and stored after it, and one in an MMX register (`y`)
is moved there and back; the text itself ends with `emms`. `asm` outside functions defines functions: each becomes a function
whose whole code is its text (`file_assembly.sn`). A global variable declared in a register is read only, and only for the
stack or frame pointer.

*Sections and symbols of `asm`.* The text may put data and code in other sections: `.section`, `.pushsection`,
`.popsection`, `.data`, `.bss`, `.text`, and on ELF `.previous`, `.subsection` and `.data N`; on Apple systems the names
are `segment,section`, and `.const`, `.cstring` and their like work too. A statement has to end in the code it began in.
`inline_assembly_sections.sn` reads the directives, with the attributes each object format gives a name, and
`object/assembly_sections.sn` puts together what all statements of the program wrote to one section, in the order of the
functions; from there on it is a section like one of `__attribute__((section))`. What `asm` outside functions writes in
other sections goes with the function it stands in or after, or else with a function `ج_تجميع_N` of its own that is kept.

A name in the text that C declares, a function or an object, becomes an operand (constraint `s`), as does `"i"(&object)`
with or without an offset: the function is compiled and linked, and an object that is not a scalar gets a symbol of its
own. Any other name is a label, in the text of the same `.c` file, or a symbol of another file. C reads a label as an
`extern` object or function of its name. `.globl`, `.weak`, `.hidden`, `.protected`, `.internal`, `.local`, `.type` and
`.size` speak of labels; `.weak` of a C function or object is its attribute `weak`. An instruction or a field of data
that refers to another section gets the relocation the GNU assembler gives it: `call name`, `name(%rip)`,
`.quad name + 8`, `.long 1b - .`, and on AArch64 `bl`, `adrp`, `:lo12:name` (`name@PAGE` and `name@PAGEOFF` on Apple
systems) and `ldr x0, =name`. On x86-64 also `$name`, `name(,%rax,8)`, `.` for the place of the instruction, a jump to a
number, and the operators `@PLT`, `@GOT`, `@GOTPCREL`, `@GOTOFF`, `@GOTPLT`, `@PLTOFF`, `@SIZE`, `@TPOFF`, `@DTPOFF`,
`@GOTTPOFF`, `@TLSGD`, `@TLSLD`, `@TLSDESC` and `@TLSCALL` in ELF, `@SECREL32` on Windows and `@GOTPCREL` on macOS.
AArch64 in ELF has every operator of the GNU assembler's 64-bit table (`arm64/relocation_operators.sn`): the page and
the low bits (`:pg_hi21_nc:`), halves of an address for `movz`, `movn` and `movk` (`:abs_g0:` to `:abs_g3:`,
`:prel_g0:` to `:prel_g3:`), the global offset table (`:got:`, `:got_lo12:`, `:gotpage_lo15:`), and the thread-local
ones (`:tprel_*:`, `:dtprel_*:`, `:gottprel*:`, `:tlsgd*:`, `:tlsldm*:`, `:tlsdesc*:`), with `.tlsdesccall`.

Symbols can be made without a label: `.comm`, `.lcomm` and on ELF `.tls_common`; `.set` and its like, also of a symbol the
text does not define; `.struct` and `.offset` for the offsets of a structure; `.weakref`, a name for another symbol that
stays weak while nothing else asks for it; and on ELF `.symver`, for versions of a symbol. A name may stand in quotes, with
any byte in it. `.reloc` (ELF) asks for a relocation by name, and `.stabs` and its like write debug records on ELF and
Windows. `.uleb128`, `.sleb128` and `.org` take distances that are known only when everything is placed.

On ELF, `.section` takes groups (`"G"`, with `comdat`), `unique,N`, a section it is ordered with (`"o"`), `"d"`, and
numbers for its flags and its type; `.attach_to_group` puts the section into a group. On Windows `.linkonce` makes a
section one the linker keeps once. `.include` reads the statements of a file and `.incbin` its bytes; the name is looked
for as it is written, then in the include folders of the library (`#pragma jisr include`).

On x86-64, `.insn` makes an instruction from its parts, `.bundle_align_mode`, `.bundle_lock` and `.bundle_unlock` keep
instructions from crossing a boundary, and `.arch` names are checked. On AArch64 `NAME .req REGISTER` names a register.

A label is in the symbol table of the object, a local one too, unless its name begins with `.L`, or with `L` on Apple
systems; two statements, or two copies of one, may each have a local label of one name. On Apple systems what a label of
the table starts can move by itself, so the distance between two of them is two relocations at one field, as LLVM writes
it.

Each compiled function is wrapped by a public SultanC function with the C signature; the wrapper converts typed
pointers to the address words the compiled code uses, inside `unsafe`. Compiled code keeps a 128-bit integer in two
words; a wrapper, an extern and an object of another file convert it to and from `i128` / `u128` at the boundary, and a
`_BitInt(N)` coming in is brought within its N bits, whose higher bits the C ABI leaves unspecified (`من_تهجئة_جسر`).

### The start and the end of the program

A `.c` file that defines `main` is a program: `sultanc x.c -o x` compiles it, and the command's arguments are `argc` and
`argv`. The constructors of every imported file run before `main`, by priority and then in the order of the file; the
destructors run when the program ends, in the reverse order (`program_start.sn`). The chooser of an `ifunc` runs before the
constructors, and once.

A program linked with the C library starts through it, as a C program does: its first instruction calls
`__libc_start_main` (glibc) or `__libc_start1` (FreeBSD) with SultanC's `main`, so the library is
set up before any code of the program runs (`compiler/sultanc_codegen_native/src/x86_64/c_library_entry.sn`, the same file
for ARM64, and `compiler/sultanc_codegen_llvm/src/back/c_library_entry.sn`). A program without it starts by itself. Every way out of it (the return of the entry function, `std.process.exit`, the end of a panic) then calls the C
library's `exit`, so the functions registered with `atexit` run and the streams are written out
(`compiler/sultanc_msir_transform/src/lowering/c_process_exit.sn`).

**Android.** The start is the kit's own object, as for every program of that system: the link takes `crtbegin_dynamic.o`
before the program and `crtend_android.o` after the libraries, or `crtbegin_static.o` when every library found is an
archive (`كائنات_بدء_لربط`, `library_search.sn`), and SultanC gives `main` alone. They are looked for in the `-L`
directories and then in `$SULTANC_C_SYSROOT/usr/lib/TRIPLE/29` and `usr/lib/TRIPLE`; one that is missing is an error that
names it. A program with a shared library is position-independent, since the system's loader refuses any other: it runs
the constructors and destructors, from the arrays that `crtbegin_dynamic.o` starts and `crtend_android.o` ends. A static one has a fixed
address. A program without C has none of this and starts by itself, at a fixed address.

**Windows with Visual Studio** (`-windows-msvc`). A program with C code is linked with Microsoft's static C runtime, from
the folders of the installed Visual Studio and SDK or from `-L` and `$SULTANC_C_SYSROOT`: `libcmt`, `libvcruntime`,
`libucrt`, `legacy_stdio_definitions`, `kernel32` and `ntdll` (`أجزاء_مكتبة_سي`, `library_search.sn`). It starts at that
library's `mainCRTStartup`, which sets the library up and calls SultanC's `main`, and a DLL at its `_DllMainCRTStartup`,
which calls the DLL's `DllMain` when it has one. An inline function of a header, which every object that uses it defines,
is a weak definition. A program without C, or without an installed Visual Studio, starts by itself.

### The parts of the C library in the program

Some functions of a C library are not in the library a program links but in the program. Jisr compiles them from the C
library's own sources, in the package of the target's C library, when the program uses them (`c_library_parts.sn`): `symbols` beside the sources
says which file defines which name, and each file added may ask for others in turn. The folder's `jisr.h` holds the
macros and include folders the library is built with. A part may also be a SultanC file, whose `@@export_name`
functions have the names `symbols` gives; what its `extern` declarations name is added in turn.

- **glibc**: `atexit`, `at_quick_exit` and `pthread_atfork` (`src/static_functions.sn`).
- **MinGW-w64** (`-windows-gnu`): what it adds to the DLLs, such as its `printf` for the 80-bit `long double`, the
  mathematics of that type and the POSIX threads. A program that uses the C library also has its start, `crtexe.c`, which
  runs before every constructor and makes `argc` and `argv` (`src/start.sn`), and a `main` when the program has only a
  `WinMain` (`src/window_main.sn`). The functions of a DLL come from its
  definition file (`lib-common/*.def`), which the linker turns into an import library (`import_library.sn`).
- **WASI** (`wasm32-wasi`): the whole C library, since the system has no library to link. `-l wasi-emulated-signal` and
  the like give the parts that emulate what WASI lacks.

On all three the program ends through the C library's `exit`, which runs what `atexit` registered. std keeps its own heap
beside `malloc`'s. In WebAssembly, where both grow one linear memory, each uses only the pages its own `memory.grow` gave it
(`library/std/src/sys/alloc/heap.sn`).

Objects whose values are addresses (a table of strings or of functions) are filled when the program starts, before any
constructor and any thread, for each `.c` file it still uses (`هيئ_ملفات_سي_عند_الدخول_مسير`,
`compiler/sultanc_msir_transform/src/lowering/c_threads.sn`; C17 5.1.2p1). Threads, those C code starts and those of
`std.thread`, are in [Concurrency](../reference/concurrency.md#threads-and-the-c-library).

A `cleanup` function runs whenever the scope of its variable ends: at its last line, and by `return`, `break`, `continue`
or `goto` (`cleanup.sn`). `alias` gives a definition another name; `weak` lets another file's definition replace it, and an
undefined weak name is a null address.

### Header functions

A header has no object file, so the `static` and `inline` functions it defines have no symbol to link against. A
header import compiles them the same way (`jisr.sn` sets `أجسام_الترويسة`; `parser.sn` records the bodies of the
family's static and inline functions, not those of names C reserves for the implementation), and each gets a public
wrapper, so SultanC calls a header's inline function like its other functions. Only those the program can reach are checked and
lowered (`library_reachability.sn` of `sultanc_interface`). Its prototypes stay externs. A
function whose body Jisr cannot compile (one that uses `__try`, say) is left out: the warning
`SULTANC-C-FUNCTION-BODY-UNTRANSLATED` carries the C error as a note, and the module is written again without that
function (`lower.sn`, `اكتب_وحدة_مترجمة_جسر`). A module whose bodies all compile is written once.

The wrapper is one declaration line that ends with its C definition's place (line, column and file), so two imports whose headers include the
same header write the same line, and the second takes the function from the first (`shared.sn`): one public
function, not an ambiguous name. Each module still compiles its own copy for its own calls, as each C translation unit
has its own copy of a static function.

A function-like macro whose body is one call of a prototyped function, with each parameter a whole argument of it, is
one too (`macro_functions.sn`): the callee's parameter at that argument types the parameter, and its result the result.
Jisr writes `#undef NAME` and `static inline RESULT NAME(T1 p1, ...) { return BODY; }`, preprocesses it like the header,
gives its tokens the macro's file and line, and parses it after the unit. zlib's `deflateInit` and `inflateInit` are
such macros. Any other function-like macro is left out: with a warning (`SULTANC-C-MACRO-NOT-CONSTANT`) when the
imported header defines it, silently in a `.c` file, whose macros are its own code.

### Callbacks: functions with the C calling convention

Jisr compiles every translated C function, `static` ones included, with SultanC's C calling convention, `@@c_abi`. A pointer to such a
function is its machine address, `c_function_address(f)`, so C code calls it directly: a `qsort` comparator, a thread
start routine, a window procedure. There is no trampoline. One convention places a function's own parameters and
every call to it, and the prologue saves the registers that convention preserves:

- MSIR records the convention per function (`برنامج_مسير.دوال_اتفاقية_سي`), and the one convention query
  (`اتفاقية_دالة_مسير_للواجهة`) gives such a function the target's foreign C plan, for its own entry and for every
  call to it, on every backend.
- Its frame saves the registers the C convention preserves that SultanC code may change: R15 (the closure
  environment's register) on x86-64, and RDI, RSI and XMM6-XMM15 on Windows (`أضف_محفوظة_اتفاقية_سي_إكس`,
  `عائمة_اتفاقية_سي_إكس`). On AArch64 the internal
  convention already preserves the AAPCS64 callee-saved registers.
- The LLVM provider declares it without the hidden closure-environment parameter, like the process entry.
- `c_function_address(f)` lowers to the function constant typed `u64` (`اخفض_عنوان_دالة_سي_مسير`).

A `@@c_abi` function has a body, no type or compile-time parameters, and only integer, floating-point, boolean or
raw-pointer parameters and result, or records and tuples of those, which are C structs by value; anything else, and using it as a function value, is `SULTANC-C-ABI-MISUSE`.

The functions that keep a marker are listed below. A pointer to one of them is the address of its marker:

- a variadic definition, whose variadic arguments are 8-byte slots, not C's variadic convention;
- any function on a target that has no address of code in its data memory (AVR, BPF, the graphics processors).

On WebAssembly the address of a function is its index in the module's function table, as every C compiler there has it, and
a call through a pointer names the type of the function: one to a function of another type, or a null one, traps.

The same holds for SultanC code: `@@c_abi def compare(a: *i32, b: *i32): i32 { ... }` and
`c_function_address(compare)`. Such a function is no function value: a closure call passes an environment in the
internal convention, so using it as one is rejected (`SULTANC-C-ABI-MISUSE`). Under `sultanc run` C calls it through
the interpreter's pool of callback entries ([The SultanC Interpreter](interpreter.md#c-functions)); a host that does
not run programs on its own memory runs the program as an executable, as it does imported `.c` code.

C code also calls such a function by a name: `@@export_name("NAME")` before `@@c_abi` gives the function the name the C
files of the program declare it by, so that a part of a C program can be written in SultanC. The function is then the
C entry of `NAME` (`سجل_دالة_سي_للخفض`), as a function a `.c` import defines is, and SultanC code of another module may
declare it with `extern def`. An empty name, or one that holds a zero byte, is an error. On a function without `@@c_abi` it
is `SULTANC-C-ABI-MISUSE`.

A translated function that takes or returns a record or a 128-bit integer has a SultanC form that is not C's: Jisr passes
the address of a record and splits the integer in two words. Its C address is therefore that of a wrapper with C's
signature, which calls it: the C entry below, or the private `ج_مدخل_NAME` for a `static` function whose address is
taken (`اكتب_أغلفة_جسر`).

C gives a function one address in the whole program, whichever file takes it. A function with external linkage that
has the C convention therefore has a **C entry**: the public `@@c_abi` function `ج_مدخل_NAME` of its module
(`له_مدخل_سي_جسر`), and every `&f` of it is that entry's address. Another `.c` import takes the address of a function
it only declares through an **address extern**, whose link name is `&SYMBOL`, as `c_function_address` of that extern.
It declares no function. MSIR binds it to SYMBOL's C entry when a compiled `.c` import defines SYMBOL, just as it
binds the extern a call uses to the definition (`اربط_خارجيات_سي_للخفض`). Otherwise its address is SYMBOL's
(`اخفض_عنوان_رمز_خارجي_مسير`), as for a C library function. The library such an extern names is the symbol's, and
the program may also declare SYMBOL as a function or data. So a comparator one `.c` import defines and another
passes to `qsort` is called by the C library at the function's one address.

### SultanC functions called from C

An object (`-c`) or a shared library has the functions C calls under their C names: those with `@@export_name`, and the
functions of a `.c` file with external linkage. The variables of a `.c` file with external linkage, thread-local ones
too, have theirs. C code of any compiler declares one and is linked with the output as with any other:

```sh
sultanc -c shapes.sn -o shapes.o
cc main.c shapes.o -o program
```

Everything else in the output is local to it: the program's other functions, the data of its SultanC modules and what it
uses of std. So several
objects of SultanC can be in one program. In a shared library the C names are the exports:

```sh
sultanc --emit=shared shapes.sn -o libshapes.so
cc main.c libshapes.so -o program
```

Linux, Android, FreeBSD, macOS and Windows have shared libraries, on x86-64 and ARM64. Those of the ELF systems are
linked with the C library, which the program that loads them has. Any program loads them with the system's
loader (`dlopen`, `LoadLibrary`). An executable keeps the C names that its other link inputs use: an object, a member of
an archive the program needs, or a shared library (`sultanc_interface/src/output/program_names.sn`). So C code given to
the link calls the program back by name. No other C name but `main` stays in it.

A program's own definition of a name comes before the one of an ELF library it is linked with. So the library calls an
exported function through its procedure linkage table and reads an exported variable through its global offset table.
The attribute `visibility`, or `#pragma GCC visibility push(KIND)` until its `pop`, keeps a name inside the library
(`hidden`, `internal`) or its uses in the library bound to it (`protected`). On Apple systems, WebAssembly and Windows
`internal` is `hidden`, and `protected` says nothing.

A program's object defines `main` too, as C code does: the system's C compiler links it with its own start file
(`عرف_رئيسية_سي_مسير`). It and every other object end the process and start threads through the C library.

A library has no entry. The loader, or the C library's start for an object, runs its module initializer. For a DLL that
is `_DllMainCRTStartup`, which the compiler defines (`عرف_مدخل_مكتبة_ويندوز_مسير`): it runs the initializer when a
process loads the DLL, then calls the DLL's own `DllMain`, if it has one. The initializer (`ابن_بدء_المكتبة_مسير`):

1. fills the objects of the `.c` files whose values are addresses;
2. keeps `argc`, `argv` and `envp`, which the loaders of Linux, FreeBSD, Android and Apple systems give every initializer,
   for std's arguments and environment;
3. turns on the lock of std's allocator, for C code can call the output from any thread;
4. builds the module-level values that need code, and runs the constructors of the `.c` files.

### Their C header

`--emit=header` writes `NAME.h`, which C and C++ files include to call those functions (`compiler/sultanc_c_header`):

```sh
sultanc --emit=header shapes.sn
sultanc -c shapes.sn -o shapes.o
cc main.c shapes.o -o program
```

It declares every function with a body and `@@export_name`, the types those take and return, and the types these lead to. Their
documentation comments come with them.

| SultanC | C |
|---|---|
| `i8` … `i64`, `u8` … `u64` | `int8_t` … `int64_t`, `uint8_t` … `uint64_t` |
| `int`, `uint` | `int64_t`, `uint64_t` |
| `i128`, `u128` | `__int128`, `unsigned __int128` |
| `f32`, `f64`, `bool`, `char` | `float`, `double`, `bool`, `uint32_t` |
| `*T`, `*mutable T` | `const T *`, `T *` |
| a record | a `struct` of its name; `Pair<i32>` is `Pair_int32_t` |
| a tuple | a `struct` with the members `_0`, `_1`, …; as the field of a record, an array when its elements have one type |
| an enum with `@@repr(C)` or `@@repr(u8)` … and no values in it | an `enum`, or that integer; its constants are `Color_red` |
| a type of a C header | that type, and an `#include` of the header |

`@@repr(packed)` and `@@repr(align(N))` are written, and a `@@repr(transparent)` record is its one field. A type C has no form
for (text, a vector, an enum with values) can only be behind a pointer: a named one is declared without its members, and any other is `void`. A name C keeps
for itself gets a `_` after it. A comment stands for a function that C has no form for.

### Records by value

A call of C code compiled elsewhere, or by it, passes a record by the target's C ABI. A record written with C's own
fields is passed as it is. One written as opaque storage hides the class of its members, so the call takes it as
another record of the same size, `ج_تمرير_WORDS`, whose fields give each part the class C gives it
(`كلمات_تمرير_نوع_جسر`): on System V x86-64 an eightbyte holding only floating members is SSE and any other INTEGER, and
a packed record with a member off its alignment goes in memory; on AArch64 one to four members of one floating type,
overlapping ones in a union included, go in v registers; Windows x64 looks at the size alone. The record's name spells
its words, so every C import writes the same declaration and they share one type.

The other processors look at the members one by one, and each rule is the C compiler's: RISC-V, LoongArch, SPARC V9,
MIPS n64, PowerPC, System z, 32-bit ARM and i386 are in `compiler/sultanc_abi/src/calling_conventions/`. Where Clang and
GCC differ (SPARC V9, MIPS n64) it is GCC's, which builds the C libraries there. A complex number is a record with
`@@repr(complex)`: some of those conventions pass it unlike a structure of two members.

An alignment attribute on the record itself does not count on AArch64, except on Apple and Windows, where it does
(`محاذاة_أعضاء_تجميع_واجهة`). Apple starts a 128-bit value at any x register; elsewhere it starts at an even one.

### Calls through function pointers

A pointer to a function compiled in the same file is that function's machine address (above) or its marker, and a
call through a pointer first compares the pointer with those candidates and calls the matching one directly. Any other pointer is a
C function at a machine address: one returned by `dlsym`, or the address of a C library function, such as `labs` or
`objc_msgSend`. Its address is its symbol's, reached through the GOT on Mach-O and ELF.

Jisr is not a foreign-function layer: C becomes SultanC source and the compiler's own backends lower it. A call
through a C function pointer is lowered with the same per-target ABI code as a direct call, since the convention
belongs to the function type, not to the callee's name. SultanC expresses this with a **call shape at an address**: an extern whose link name is `*` (or `*...N` for a C variadic call with N fixed parameters).
Its first parameter is the address; the others and the result are the C signature
(`نادِ_عنوانا_جسر`, `شكل_عنوان_ل_جسر`):

```sultan
extern def خ_7_عنوان(p0: u64, p1: big): big = "*";
// struct big (*bn)(struct big) = dlsym(...);  r = bn(b);
r := خ_7_عنوان((bn as u64), b);
```

MSIR records it as an external function with `عند_عنوان` set. It names no symbol, so it is neither declared nor
linked, and several shapes may share one link name. Every backend plans the call from the C signature with the same
foreign-call planner as an extern by name (`حل_خطة_واجهة_دالة_خارجية_للهدف`), then calls through the address: the
x86-64 selector with `call *%r11`, AArch64 with `blr x16`, and LLVM with an indirect `call` of the planned signature
carrying the same `sret`/`byval` attributes. So whatever a direct C call can pass, a call through a pointer passes
the same way, records by value included:

| Target ABI | Record arguments | Record results |
|---|---|---|
| System V x86-64 (Linux, Apple x86-64, FreeBSD) | eightbyte classes in integer and SSE registers, all or nothing; a MEMORY record, or one that no longer fits, is copied onto the stack | in `rax`/`rdx`/`xmm0`/`xmm1`, or through a hidden pointer in `rdi` (MEMORY) |
| AAPCS64 (Linux, Apple arm64, Windows on Arm) | an HFA of up to four floats or doubles in `v` registers; up to 16 bytes in one or two `x` registers; anything larger as the address of a copy the caller makes | HFA in `v` registers, ≤16 bytes in `x0`/`x1`, otherwise into memory addressed by `x8` |
| Microsoft x64 | a record of 1, 2, 4 or 8 bytes as an integer in its positional slot; any other as the address of a copy the caller makes | 1, 2, 4 or 8 bytes in `rax`, otherwise through a hidden pointer in `rcx` |

Apple arm64 also has its own rules here, applied the same way: the caller extends narrow integers, stack arguments are
packed at their natural alignment, and variadic arguments always go on the stack. So
`((id (*)(id, SEL))objc_msgSend)(object, selector)` is the call a C compiler emits on Apple arm64 and x86-64: the method's own
non-variadic signature, with `x0`/`x1` (`rdi`/`rsi`) and `d0` for a `double`. A record-returning method uses
`objc_msgSend` with `x8` on arm64 and `objc_msgSend_stret` on x86-64, as in C: the source names the entry it calls.

A shape calls whatever its first argument holds with a signature nothing checks, so a call of it needs an `unsafe`
scope, like `raw_c_call` ([Safety Flow](safety-flow.md)). Jisr's function bodies are already in one.

Such a call is written for 64-bit x86-64 and AArch64 targets. Where the signature has a parameter or result with no SultanC
form (`long double` wider than `double`, a vector, `_Float16`), or the function called is a library's with such a
signature, Jisr places the arguments itself: a block of memory holds the argument registers and the stack arguments, and one
`asm` statement loads them, calls and stores the result registers (`c_calls.sn`). A function compiled here with such a
signature, and every variadic one, has a C entry that does the reverse, so its address can be given to any C code.

## Link clauses

`import "x.h" link "z", "m";` names the libraries an import needs. The parser reads the clause as part of
the text import (`compiler/sultanc_parse/src/parser/declarations.sn`; `link` and `اربط` are contextual words, so neither
is reserved) and keeps each name with its span (`مكتبة_بند_ربط`). Module loading records every library once, in
the order it meets them, in the source map (`خريطة_مصادر.مكتبات_الربط`, with the span of the first clause naming
each). The driver is the one consumer: a build resolves each name as it resolves an `-l` name
(`حل_مكتبات_الربط`) and links it after the program and the `-l` libraries; `run` resolves it as it resolves an `-l`
name to load (`حل_مكتبات_تحميل_تفسير_عملية`) and loads it after them. A name no directory provides is
`SULTANC-LINK-LIBRARY-NOT-FOUND` at the clause.

A program that compiles a `.c` file needs no clause for the C library. On a target whose programs name it (Linux,
FreeBSD, Android) the driver links `c` (`compiler/sultanc_interface/src/sources/c_sources.sn`), and after every other
input the libraries that make up the rest of it: `m`, `pthread`, `dl`, `rt` and `util` on Linux, `m`, `pthread` and
`util` on FreeBSD, `m` and `dl` on Android (`حل_أجزاء_مكتبة_سي`). Those are linked as needed
(`أصل_مدخل_ربط.حسب_الحاجة`): one becomes a dependency of the program only when its code uses it, and one the target
does not have is left out. A header alone (`.h`) links nothing: its library is the program's choice.

## Several C imports in one program

- **One declaration per program** (`shared.sn`): a declaration another C import of the same source root and target
  already exports with the same SultanC text is imported from it instead of written again. The frontend makes the names
  a C module takes from another C module part of its own (`compiler/sultanc_middle/src/names/modules.sn`), so every importer sees
  one symbol and one type. A structure a header only names (`struct sockaddr;`) is the one an earlier import's header
  defines, so the header that defines a structure is imported first, as the system's manuals order them.
- **Linkage between imports**: a C extern whose symbol names exactly one public function compiled from a `.c` import,
  with the same parameter and result types, is bound to it by MSIR (`compiler/sultanc_msir_build/src/functions/code_generation_function.sn`), so separately
  imported `.c` files call each other. Two pointers count as the same type: each file that includes a header has its own
  record for a `struct` in it, compatible in C (6.2.7p1), and the call passes the address as the definition's pointer
  type (`حجج_دالة_مربوطة_للخفض`). When two packages hold the same C library, each one's code is bound to the function its
  own package defines (`مرشح_مختار_سي`); a symbol the package does not define is bound to the only other definition.
- **Differing declarations**: a file that declares a function with other types than its definition (`int f();`,
  `void *` for a record's pointer) calls its C entry at its address, as that file declares it
  (`اربط_بعنوان_المدخل_سي`), because a linker symbol has no type. Two files may also declare one library function
  differently (`void abort()` and `int abort(void)`): each call follows its own declaration.
- **Externs of SultanC modules**: an `extern def` of a `.sn` file that names no library is bound as a header's prototype
  is. A variadic shape a header or a SultanC module declares (`= "total...1"`, one fixed parameter) calls the function at
  its C entry.
- **Variadic calls between files**: a compiled variadic function with external linkage also has a public slot entry,
  `ج_متغيرة_NAME`, which takes the variadic arguments as 8-byte slots. A C variadic call shape `X` of a function
  declared outside the system headers comes with a marshaller `X_بخانات`, which stores the arguments in slots (integers
  widened, addresses as words, floating values as `double`), and an extern `X_مدخل_خانات` of the slot entry
  (`اكتب_مرتب_خانات_جسر`). When MSIR binds that extern to a slot entry, it binds `X` to the marshaller too; otherwise
  `X` stays a C variadic call (a C library function), and the unused marshaller is dropped. This holds between
  separately imported `.c` files and between the units of one import.
- **Objects between files**: a compiled file exports a getter `ج_كائن_NAME` for each object it defines with external
  linkage, which runs the file's lazy initialization and returns the object's address; for a thread-local object, the
  running thread's copy (`اكتب_مداخل_الكائنات_جسر`). C code of another file reaches an object it declares `extern`
  through an extern of that getter, `خ_كK_NAME_كائن`. When no compiled file defines the object, MSIR binds the extern to
  `خ_كK_NAME_كائن_محلي`, the address of external data with the C symbol (a C library's object), typed as the object's
  public declaration is; a thread-local object of a C library has no such address, and its getter stays undefined at
  link time.
- **Units** (`units.sn`): `import "a.c+b.c"` compiles each unit on its own, numbers private names per unit (the C
  entry, slot entry and object getters keep their public names), and writes identical declarations once. A `struct`,
  typedef or constant one unit gives another meaning than an earlier unit is named `جN_NAME` for unit N
  (`افصل_أسماء_الوحدات_جسر`), so each file keeps its own (C17 6.2.1).

## Diagnostics

A C problem is a typed diagnostic: an identity (`SULTANC-C-*`), a C reason (`compiler/sultanc_error_codes/src/reason.sn`), the C
location as a byte column and length with the source line, typed facts (C name, C type, expected and found token,
counts, value, size, target), related locations (an earlier declaration) and the `#include` chain, innermost first.
iSpeak words it in English and Arabic; Jisr never writes message text. An error in the imported file's family, or in a definition of a
`.c` import's translation unit, fails the import; an error in a header the import only reads is the warning `SULTANC-C-READ-HEADER-UNTRANSLATED` with the C error
as a note, and one in the body of a header's function is `SULTANC-C-FUNCTION-BODY-UNTRANSLATED` (the function is not
imported). Warnings are printed when the import succeeds.

## Limits

Not C itself, and reported (`SULTANC-C-UNSUPPORTED` or a syntax error):

- Structured exception handling (`__try`, `__except`, `__finally`); nested functions and arrays of variable length inside
  a structure (GCC's own; Clang rejects both); `_Decimal32` and its like; `__builtin_apply` and `__builtin_va_arg_pack`.
- `scalar_storage_order` of the other byte order; `_Atomic` objects over 8 bytes and `_Atomic` records.
- In `asm`: a statement with text on a target other than x86-64 and AArch64. On x86-64 also `.arch .nonop`; an instruction
  the processor of `.arch` does not have is taken, but for those of AMX-TRANSPOSE and AMX-TF32, which need
  `.arch .amx_transpose` and `.arch .amx_tf32` as GNU's do.
  On AArch64 `name@GOTPAGE` and the thread-local forms of Apple systems.
- Bundles still on at the end of a text (`.bundle_align_mode 0` ends them), and an alignment of a bundle above 4096 bytes.
- `.linkonce` in `.text`, `.data`, `.bss` or the section of the function. The size of a C function in the symbol `.symver` gives it.
  What `.arch`, `.cpu`, `.arch_extension` and `.req` say holds for one text, not for the rest of the file. A file name in
  `.include` or `.incbin` that an argument of a macro gives is looked for as it is written alone.
- In the sections of `asm`: `.previous` and `.subsection` on Windows, an address of one byte on AArch64 outside Apple systems, and linking
  addresses of 1 and 2 bytes on them. The linker of SultanC keeps every copy of a `comdat` group and of a `.linkonce` section. `.previous` in a text that changed no section before it. A text with
  `.pushsection` whose `.popsection` is in another statement. One section with different attributes in two `.c` files. An
  object another imported `.c` file defines, by its name in the text.

Different from a C compiler:

- `__builtin_return_address` and `__builtin_frame_address` above the own frame answer 0.
- Redefining a function of the C library (`llabs`) changes the calls of this program, not a builtin's meaning.
- `_Float16` arithmetic on x86-64 rounds after every operation; Clang computes an expression of it in `float`.
- Division of complex numbers has the accuracy of LLVM's compiler-rt, not of libgcc.
- On ELF an undefined weak name is a null address; on COFF it is an ordinary undefined symbol.

- Each import that includes a header has its own type for a `struct` the header completes. C code passes such a pointer
  from one file to another; SultanC code that has two of them converts one (`p as *mutable s`, in `unsafe`).

Of the targets:

- On WebAssembly: a variadic function defined in an object another compiler made, a vector or a `_BitInt` of more than 128
  bits by value in a call of such an object, and the attribute `export_name`.
- A variable of a `.c` file whose value has addresses gets them when the output's initializer runs: code that runs
  before it reads 0.
- In a section the loader reads: the address of an object, of a function with variadic arguments, and of a function of
  another file or library that has parameters; on WebAssembly every address. Thread-local objects in a section.
- On Apple systems an image has the segments `__TEXT` and `__DATA` only: a section of another segment is in `__DATA`
  under its own name, and the bounds `segment$start$` and `segment$end$` of another segment are a link error.
- On the `-windows-gnu` targets: a program whose entry is `wmain`, and the callbacks of `__declspec(thread)`
  data with a destructor.
- A structure holding a `long double` by value on 32-bit x86, and `_Complex long double` by value there and on MIPS and
  SPARC.
- On Windows for AArch64, a variadic argument that would be split between registers and the stack.
- Thread-local objects of a C library that is linked and not compiled into the program.
- Under `sultanc run`, a `@@c_abi` function that takes or returns a record has no address the interpreter can give C.
- The Windows unwinder does not restore the saved XMM registers on an exception that passes through a callback; a normal
  return does.

## Tests

`tests/{en,ar}/compiler/c_abi_callbacks` and `tests/{en,ar}/diagnostics/c_abi`: C calls `@@c_abi` functions at their
addresses, and their misuse is rejected. `tests/{en,ar}/compiler/c_import_function_address`: the address of a function
of another `.c` import (a `qsort` comparator, one address in both files) and of a C library function.
`tests/{en,ar}/compiler/c_import_int128_declarations`: 128-bit integers in parameters, results and record fields.
`tests/{en,ar}/compiler/c_abi_records`: records and 128-bit integers by value, from SultanC to C, from C to SultanC and
through function pointers, unions, bit-fields, packed and aligned records included.
`tests/{en,ar}/compiler/c_import_record_layout`: sizes, alignments and offsets of the record layout rules.
`tests/{en,ar}/compiler/c_import_variadic_between_imports`: variadic calls between two `.c` imports.
`tests/{en,ar}/compiler/c_import_translation_unit`: functions defined in included files, called from another import.
`tests/{en,ar}/compiler/c_import_switch`, `c_import_long_double`, `c_import_builtins`, `c_import_sse2`,
`c_import_initializers` and `c_import_parameters` (transparent unions): the sections above of those names.
`tests/{en,ar}/compiler/c_import_asm`: the operands, clobbers, labels and conditions of `asm` statements on x86-64 and
AArch64. `tests/{en,ar}/compiler/c_import_sse_control`: the control register of SSE.
`c_import_asm_flow`: `asm goto`, x87 operands, symbols and `asm` outside functions. `c_import_asm_sections`: the
sections, labels and addresses of `asm` statements. `c_import_asm_forms`: instructions
and directives of many kinds, their bytes compared. `c_import_asm_directives`: symbols without a label, lengths, files,
groups, bundles and `naked`. `c_import_asm_scalable` and `c_import_asm_apx`: the same of SVE and
SME, and of APX. `c_import_asm_modes`: 16- and 32-bit code, and the instructions of later processors.
`c_import_asm_registers`: operands in MMX and x87 registers. `c_import_tiles`: the functions for the tiles of AMX and for
AVX10.2, where the processor has them. `c_import_local_storage`: objects of a block with and without an initializer.
`c_import_wide_vectors`: vectors wider than 16 bytes, target
attributes, over-aligned records by value, wide and mask registers, and edge values of the processor headers.
`c_import_vectors`,
`c_import_complex`, `c_import_wide_integers`, `c_import_wide_constants`, `c_import_processor_headers`, `c_import_atomics`, `c_import_variable_arrays`,
`c_import_program_ends`, `c_import_c89`, `c_import_inline_rules`, `c_import_own_names`, `c_import_type_names` and `c_import_details` (bit-fields, designators, flexible
arrays): the sections above.
`tests/{en,ar}/target/c_library_calls`: functions of the C library from C, on systems whose library is a package
too. `tests/{en,ar}/target/c_long_double_records`: `long double`, alone and in records, by value on each processor.
`tests/{en,ar}/compiler/c_import_sections`: objects and functions in sections, their bounds, and a function the loader
calls; `c_import_section_bounds`: the bounds of an empty list. `c_import_program_start`: the start through the C library. `c_package_missing`: the
package an error names. `c_export_name`: a SultanC function C calls by its name. `c_import_named_structure`: a
structure one header names and another defines. `c_import_packed`: packed and over-aligned records and
`aligned(1)` types. `c_import_overloads`: `overloadable` functions and constant `_Generic`.
`tests/runner/fixtures/c_program`: a C program the system's compiler links with objects of SultanC.
`tests/{en,ar}/compiler/c_import_settings`: the macros and include folder of a `jisr.h`, and that they stay in its folder.
`tests/{en,ar}/compiler/c_import_objects_between_imports`: an array, a record, a 128-bit integer, a scalar and a
thread-local object one `.c` import defines and another reads, writes and addresses. `tests/{en,ar}/compiler/c_import*`: headers and system headers, layout, macros, calls and variadics, compiled bodies, header inline functions,
C23 and extensions, linkage and shared declarations, units, thread-locals, opaque handles, Unicode identifiers,
warnings and rejected C (`c_import_errors`).
