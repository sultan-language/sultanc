[العربية](../../ar/reference/conditional-compilation.md) | **English**

# Conditional compilation

This page specifies conditional compilation: the `@@cfg` and `@@cfg_attr` attributes, the `cfg!` and
`cfg_select!` macros, the predicates they take, the configuration options and where they come from, the `--cfg` and `--check-cfg`
options, and the diagnostics. The [book chapter](../book/ch16-02-conditional-compilation.md) introduces them.

## Predicates

A *configuration predicate* is true or false for one compilation:

```text
predicate  = NAME
           | NAME "=" TEXT
           | "all" "(" predicates? ")"
           | "any" "(" predicates? ")"
           | "not" "(" predicate ")"
           | "true" | "false"
predicates = predicate ("," predicate)* ","?
```

| English | Arabic | True when |
| --- | --- | --- |
| `NAME` | the same name in either spelling | the option is set |
| `NAME = "value"` | `اسم = «قيمة»` | the option is set with that value |
| `all(a, b, ...)` | `كل(...)` | every predicate is true; `all()` is true |
| `any(a, b, ...)` | `أي(...)` | one predicate is true; `any()` is false |
| `not(a)` | `ليس(...)` | the one predicate is false |
| `true`, `false` | `صواب`, `خطأ` | always, never |

Every part of a predicate is read and evaluated, so a malformed or unexpected part is reported whatever
the other parts give. An option's value is a text literal. Values are written the same in both languages
(`"linux"`, `"64"`).

## Options

The target, the optimization level, the request and the command line set the options:

| English | Arabic | Values |
| --- | --- | --- |
| `target_os` | `نظام_تشغيل_الهدف` | `"linux"`, `"macos"`, `"ios"`, `"windows"`, `"android"`, `"freebsd"`, `"wasi"`, `"unknown"` (a browser), `"none"` (bare metal) |
| `target_arch` | `معمارية_الهدف` | the architecture's name in the target model (`"x86_64"`, `"aarch64"`, `"riscv64"`, ...); see [Architecture names](#architecture-names) |
| `target_family` | `عائلة_الهدف` | `"unix"`, `"windows"`, `"wasm"`; none on bare metal |
| `unix` | `يونكس` | set when `target_family = "unix"` |
| `windows` | `ويندوز` | set when `target_family = "windows"` |
| `target_env` | `بيئة_الهدف` | `"gnu"`, `"musl"`, `"msvc"`, or `""` when the system has one environment |
| `target_abi` | `واجهة_الهدف_الثنائية` | `"eabi"`, `"eabihf"`, or `""` |
| `target_endian` | `ترتيب_بايتات_الهدف` | `"little"`, `"big"` |
| `target_pointer_width` | `عرض_مؤشر_الهدف` | `"16"`, `"32"`, `"64"`, `"128"` |
| `target_vendor` | `مورد_الهدف` | the vendor part of the target triple (`"apple"`, `"pc"`, ...), else `"unknown"` |
| `target_has_atomic` | `للهدف_ذري` | `"8"`, `"16"`, `"32"`, `"64"` and `"ptr"`, each width the target's atomics take |
| `target_feature` | `ميزة_الهدف` | each processor feature the target's code may assume; see [Processor features](#processor-features) |
| `target_thread_local` | `محلي_خيط_الهدف` | set when the target gives each thread its own copy of a `@@thread_local` variable ([Thread-local values](concurrency.md#thread-local-values)); on any other target the annotation is rejected |
| `panic` | `إنهيار` | `"abort"`: a panic ends the process on every target. `"unwind"` is expected but no compilation sets it |
| `debug_assertions` | `تأكيدات_التصحيح` | set when the build is not optimized (`-O0`, or no `-O` outside `run`) |
| `test` | `اختبار` | set in a `sultanc test` build |
| `feature` | `ميزة` | each `--cfg 'feature="name"'`; Supax passes the package's enabled features this way |
| any other name | as written | each `--cfg NAME` or `--cfg 'NAME="value"'` |

`sultanc run` without `-O` optimizes nothing, as a build does ([the `sultanc` command](command-line.md)), so
`debug_assertions` is set there unless an `-O` above `-O0` is given.

### Architecture names

`target_arch` is the architecture's name in SultanC's target model, whatever the target triple calls it:

| Architecture in the triple | `target_arch` |
| --- | --- |
| `x86_64` | `"x86_64"` |
| `i686` | `"x86"` |
| `aarch64`, `arm64` | `"aarch64"` |
| `armv7`, `thumbv6m`, `thumbv7m`, `thumbv7em` | `"arm"` |
| `riscv32`, `riscv64` | `"riscv32"`, `"riscv64"` |
| `wasm32`, `wasm64` | `"wasm32"`, `"wasm64"` |
| `loongarch64` | `"loongarch64"` |
| `mips64el` | `"mips64"` |
| `powerpc64le` | `"powerpc64"` |
| `s390x` | `"systemz"` |
| `sparcv9` | `"sparcv9"` |
| `spirv64` | `"spirv64"` |
| `amdgcn` | `"amdgpu"` |
| `metal` | `"metal"` |
| `bpfel` | `"bpf"` |
| `nvptx64` | `"nvptx64"` |
| `avr`, `hexagon`, `lanai`, `msp430`, `ve`, `xcore` | the same name |

Three of these differ from the names other toolchains often use: `"systemz"` (elsewhere `"s390x"`),
`"sparcv9"` (elsewhere `"sparc64"`) and `"spirv64"` (elsewhere `"spirv"`). A predicate writes SultanC's
name.

### Processor features

`target_feature` holds the features the code generated for the target may assume: the baseline its code
generator selects, never a feature only some of the target's processors have. Its values are lower case:

| Target | `target_feature` |
| --- | --- |
| `x86_64` | `"fxsr"`, `"sse"`, `"sse2"`, `"x87"` |
| `i686` | `"x87"` |
| `aarch64` | `"fp"`, `"neon"`; on macOS (Apple M1) also `"aes"`, `"crc"`, `"dotprod"`, `"fp16"`, `"lse"`, `"rcpc"`, `"rdm"`, `"sha2"`, `"sha3"` |
| `armv7` (Linux, Android) | `"thumb2"`, `"v7"` |
| `thumbv6m` | `"mclass"` |
| `thumbv7m` | `"mclass"`, `"thumb2"`, `"v7"` |
| `thumbv7em` | `"dsp"`, `"mclass"`, `"thumb2"`, `"v7"`, and `"vfp4"` with `eabihf` |
| `riscv64` | `"a"`, `"c"`, `"d"`, `"f"`, `"m"` |
| `riscv32` | `"a"`, `"c"`, `"m"` |
| `loongarch64` | `"d"`, `"f"` |
| `wasm32`, `wasm64` | `"bulk-memory"`, `"nontrapping-fptoint"`, `"sign-ext"` |
| any other | none |

## Where `@@cfg` goes

`@@cfg(predicate)` (`@@تكوين(...)`) removes what it is written on when the predicate is false. The parser
removes it before names are resolved, so the removed code is parsed for syntax only: its names, types and
imports are never looked at, and its macro calls are not expanded. A true `@@cfg` changes nothing.

| Place | Example |
| --- | --- |
| an item: function, type, struct, enum, trait, impl, module value, macro | `@@cfg(unix) def open(): int { ... }` |
| an import | `@@cfg(unix) import std.os.unix.net;` |
| a struct's field | `struct s { a: int, @@cfg(test) probe: int }` |
| an enum's constructor | `enum e { a, @@cfg(feature = "x") b }` |
| a method or associated type in an impl or trait | `impl t { @@cfg(debug_assertions) def check(self: &Self): unit { ... } }` |
| a statement, the block's last expression included | `@@cfg(test) log(x);` |
| an element of a vector or tuple literal, or a call's argument | `[1, @@cfg(unix) 2]`, `f(a, @@cfg(unix) b)` |
| a match arm, after its `|` | `\| @@cfg(unix) e.b -> { ... }` |

A parenthesized expression is one value, so a false `@@cfg` cannot remove it (SULTANC-CFG-REMOVAL); put
the attribute on the statement or element that holds it. A statement's other attributes stay with it, as
do an arm's.

A false `@@cfg` may remove every arm of a match. No type is empty, so a match with no arm left covers no
value, and it is rejected as not exhaustive (SULTANC-PATTERN-NON-EXHAUSTIVE).

A name that only a removed item declares is unknown (SULTANC-NAME-UNKNOWN). The diagnostic notes that a
false `cfg` removed an item of that name, and shows the item as related source.

Two declarations of the same name under predicates that cannot both hold are the usual way to give one
function several implementations:

```sn
@@cfg(target_os = "linux")
def page_size(): int { return 4096; }

@@cfg(not(target_os = "linux"))
def page_size(): int { return 16384; }
```

## `@@cfg_attr`

`@@cfg_attr(predicate, attribute, ...)` (`@@وسم_مشروط(...)`) stands for its attributes when the predicate
is true and for nothing when it is false. It takes none or more attributes after the predicate, among them
`cfg` and `cfg_attr` themselves:

```sn
@@cfg_attr(not(debug_assertions), inline(always))
def hot(x: int): int { return x * 2; }
```

## `cfg!`

`cfg!(predicate)` (`تكوين!(...)`) is the predicate's value as a `bool` literal, written where an expression
goes. Both branches of an `if` on it are compiled, so each must type-check:

```sn
def main(): int {
    if (cfg!(debug_assertions)) { return 1; };
    return 0;
}
```

## `cfg_select!`

`cfg_select! { ... }` (`اختر_تكوينا!`) stands for the body of its first arm whose predicate is true:

```text
arm = (predicate | "_") "->" ( "{" tokens "}" | tokens ) ","?
```

A braced body is its tokens without the braces; an unbraced one runs to the next comma outside brackets.
`_` is always true, so it goes last. The call may stand where an item, a statement or an expression goes.
Every arm's predicate is read and evaluated, as `cfg!`'s is, so an unexpected option in any arm is warned
of. A call with no true arm is an error (SULTANC-CFG-SELECT-NONE).

```sn
cfg_select! {
    target_os = "linux" -> { def page_size(): int { return 4096; } }
    _ -> { def page_size(): int { return 16384; } }
}

def main(): int {
    let width: int = cfg_select! {
        target_pointer_width = "64" -> 64,
        _ -> 32
    };
    return width - 64;
}
```

## The command line

| Option | Effect |
| --- | --- |
| `--cfg NAME` | sets the option `NAME` |
| `--cfg 'NAME="value"'` | sets `NAME` with that value; repeat it for several values |
| `--check-cfg 'cfg(NAME, ...)'` | declares names as expected without a value |
| `--check-cfg 'cfg(NAME, values("a", "b"))'` | declares the values a name may take; `none()` adds the bare name and `any()` any value |

Both are accepted by every command that compiles: a build (`sultanc FILE -o OUT`), `run`, `check`, `test`
and `expand`, and both
may be written `--cfg=...` and `--check-cfg=...`. They key the compilation cache. The options apply to the
whole compilation: the program, std and every package it imports.

### Supax features

Supax passes each enabled feature of a package as `--cfg 'feature="NAME"'`, and declares the package's
features with `--check-cfg 'cfg(feature, values("a", "b", ...))'` so that a misspelled feature name is
warned of. A package's code writes `@@cfg(feature = "NAME")` (`@@تكوين(ميزة = «NAME»)`).

## Expected options

An option no target defines, the command line does not set and `--check-cfg` does not declare is
*unexpected*: its predicate is false and the compiler warns of it (SULTANC-CFG-UNEXPECTED), as it does
for a value no target takes (`target_os = "linx"`). The well-known names are expected with every value
some registered target gives them.

## Diagnostics

| Identity | When |
| --- | --- |
| `SULTANC-CFG-PREDICATE` | a predicate with arguments other than `all`, `any` or `not` |
| `SULTANC-CFG-MALFORMED` | a predicate that is not one of the forms above: a non-text value, `not()` with no or two predicates, `cfg(a, b)`, an empty `cfg()` |
| `SULTANC-CFG-REMOVAL` | a false `@@cfg` on a parenthesized expression |
| `SULTANC-CFG-UNEXPECTED` | a warning: an option or value the compilation does not expect |
| `SULTANC-CFG-SELECT-NONE` | a `cfg_select!` none of whose arms is true |
| `SULTANC-PATTERN-NON-EXHAUSTIVE` | a match whose arms a false `@@cfg` all removed |
| `SULTANC-NAME-UNKNOWN` | with a note: a name only a removed item declares |

## `sultanc expand`

`sultanc expand` prints the root module without the nodes a false `@@cfg` removed, with a `cfg!` call
replaced by its value and a `cfg_select!` call by the body it selects.

## Former target conditions

`@@cfg` is the one way to choose code by target. The top-level target conditions that came before it
(`if (target.platform == "linux") { ... }`) are removed, and a module that still writes one is rejected as
a syntax error. Each of their fields has an option:

| Target condition | `@@cfg` |
| --- | --- |
| `target.platform == "linux"` | `target_os = "linux"` |
| `target.platform == "freestanding"` | `target_os = "none"` |
| `target.architecture == "x86_64"` | `target_arch = "x86_64"` |
| `target.pointer_width == "64"` | `target_pointer_width = "64"` |
| `target.byte_order == "little"` | `target_endian = "little"` |

`&&`, `||` and `!` become `all`, `any` and `not`, and an `else` arm is the `not` of its condition.

## See also

- [The book: Conditional compilation](../book/ch16-02-conditional-compilation.md)
- [Targets](targets.md)
- [The `sultanc` command](command-line.md)
- [Macros](macros.md)
