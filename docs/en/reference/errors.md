[العربية](../../ar/reference/errors.md) | **English**

# Errors

SultanC treats failure as a value. This page specifies how errors are carried (`نتيجة` / `result` and `اختياري` /
`option`), passed up with `؟` / `?`, described with the `std.error` contract (`فشل` / `Error`), and reported when a
program stops. It also covers the optional language versions of an error message and the locale values that choose
among them. It is for programmers who write fallible code and for contributors working on std and the runtime
failure path.

## The layers

| Layer | What | Where |
|---|---|---|
| Carry | `نتيجة T, E` / `result T, E` and `اختياري T` / `option T` | compiler (`tools/generate/registry/type_registry.def`) |
| Pass up | the propagation operator `؟` / `?` | compiler, frontend expansion (`compiler/sultanc_expand/src/desugar/propagation.sn`) |
| Stop | the stop primitive `إنهيار` / `panic`: print a message and end the program | `library/core/src/panicking.sn`; the compiler knows it never returns |
| Contract | the `فشل` / `Error` value, its constructors and accessors | `library/std/src/error/` |
| Helpers | notes, wrapping, chain search, developer rendering, converters from typed std errors, context helpers for `؟` | `library/std/src/error/` |
| Language versions | optional per-language texts of one error, locale values, BCP 47 tags, direction isolation | `library/std/src/error/failure.sn`, `library/alloc/src/string/` (`language.sn`, `system_language.sn`, `bidi.sn`) |

Only the first layers live in the compiler: the carrying types, the `؟` expansion, and the knowledge that the stop
primitive never returns. Compiler diagnostics are a separate system. iSpeak and `compiler/sultanc_errors/**` own every compiler, runtime-trap and
interpreter message, and the frames a program prints when it ends on an error or stops (see
[Runtime failures of a program](#runtime-failures-of-a-program)). `std.error` imports nothing from the compiler and
defines no `SULTANC-` code, diagnostic record, severity or message registry. The runner's architecture suite
(`tests/runner/suites/architecture.sn`) fails if a file under `library/std/src/error/` imports a compiler package
(`sultanc_…`) or mentions `compiler/` or `SULTANC-`.

## Design rules

- **Any type can be an error.** `نتيجة T, E` takes any `E`. Typed error enums such as `خطأ_تحليل_عدد` and
  `خطأ_أمر` remain the primary API of std. `فشل` is the common shape for code that collects errors of different
  origins, and it is never required.
- **Code never inspects message text.** It decides on a typed enum or on a `فشل`'s identity, never on its message.
- **One author's message per `فشل`.** The message is the author's text in the author's language, and every function
  except the locale-aware ones works on it alone. Only the frame around it follows the program's language. Language
  versions are optional additions that only the functions taking a locale read.
- **Patterns use the canonical Arabic variant names** of typed std errors, also in English source
  (`examples/en/errors/results.sn`).

## Results and options

`result T, E` holds `result.ok(value)` (`نتيجة.نجح`) or `result.err(error)` (`نتيجة.فشل`), and `option T` holds
`option.some(value)` (`اختياري.موجود`) or `option.none` (`اختياري.لا_شيء`). `match` takes either apart, and `؟`
passes the error or the absence up.

```sultan
import std.io.stdio.println;
import std.string.number;

def divide(a: int, b: int): result int, string {
    if (b == 0) { return result.err("division by zero"); };
    return result.ok(a / b);
}

def first_item(values: &vector int): option int {
    if ((length(*values) as uint) == 0) { return option.none(); };
    return option.some((*values)[0]);
}

def main(): int {
    match divide(84, 2) with
    | result.ok(q) -> { println(int_to_text(q)); }
    | result.err(message) -> { println(message); };
    let empty: vector int = [];
    match first_item(&empty) with
    | option.some(v) -> { println(int_to_text(v)); }
    | option.none -> { println("no items"); };
    return 0;
}
```

## Propagation: `?`

`EXPR?` passes an error, or an absence, up to the caller, and gives the value otherwise. It is a postfix, like a call
or an index, and may stand on any operand in a function: a call argument, an operand, a condition, the subject, the
guard or an arm of a match, an element of a literal, the start of a chain (`open(p)?.read()?`). It binds tighter than
any operator: `&f()?` borrows the value, `*p?` is `*(p?)`, and `f()? as uint` converts the value.

| Form | Meaning on success |
|---|---|
| `f(EXPR?, …)`, `EXPR? + 1`, `EXPR?.name` | the value of the expression |
| `let x: T = EXPR?;` | `x` takes the value |
| `x := EXPR?;` | the place takes the value |
| `return EXPR?;` | the value is returned |
| `EXPR?;` | the value is dropped |

Operands are computed in order, so those before a `?` that leaves have been computed: they are destroyed on the way
out ([Temporaries](ownership.md#temporaries)). In a closure `?` returns from the closure, whose written result type
decides what it accepts.

Where no function runs there is nothing to return from: in a module value, a parameter's default and a `comptime`
value, outside a closure, `؟` is an unexpected token (`SULTANC-PARSE-SYNTAX`). `؟` (U+061F) and `?` are two spellings
of one token (`QUESTION_OPERATOR`, `tools/generate/registry/token_registry.def`).

```sultan
def divide(a: int, b: int): result int, string {
    if (b == 0) { return result.err("division by zero"); };
    return result.ok(a / b);
}

def half_quotient(a: int, b: int): result int, string {
    return result.ok(divide(a, b)? / 2);
}
```

The typing rules are:

- `EXPR: result T, E` in a function returning `result U, E` gives `T`. On an error the function returns
  `result.err(e)`. The error type must be the same `E`: `?` applies no conversion (no trait converts one error type into another), so a
  different error type is reported at the `؟`, naming both types (`SULTANC-CALL-ARGUMENT-TYPE-MISMATCH`). Convert
  explicitly with the [context helpers](#context-helpers).
- `EXPR: option T` in a function returning `option U` gives `T`. On `option.none` the function returns
  `option.none()`.
- In a function that returns neither, `؟` is a return type mismatch at the `؟` (`SULTANC-TYPE-RETURN-MISMATCH`,
  naming the function's type and the expression's). An option inside a function returning a result is
  `SULTANC-PATTERN-INVALID` at the `؟`.
- `return EXPR?;` returns `T` itself, so `T` must be the function's result type.

The arms follow the return type of the function, or of the closure, as written. `option …` gives option arms, and `result …` gives result arms. A named
type is followed through the type aliases the same file declares, through any number of them and through generic ones,
so `type MaybeInt = option int;` or `type Maybe<T> = option T;` gives option arms exactly as `option int` does, and
an alias of a result gives result arms. The expansion runs before name resolution, so it reads the aliases of its own
file only: a named type it cannot follow there (a record, an enum, or an alias imported from another module) gives
result arms. `tests/{ar,en}/language/propagation/option_alias.sn` covers a direct alias, an alias of an alias and a
generic alias, and `reject_option_alias_in_result.sn` and `reject_result_in_option_alias.sn` the mismatches.

### How it is built

`compiler/sultanc_expand/src/desugar/propagation.sn` expands every `?` right after parsing, before name
resolution, so names, types, patterns, the ownership flow (SSF), MSIR, every backend and the interpreter see
ordinary statements and expressions. In a function returning a result, `EXPR?` is the match expression

```text
(match EXPR with
 | hidden -> (match hidden with
     | result.ok(value) -> value
     | result.err(error) -> { return result.err(error); }))
```

and a `?` that is a statement's whole right-hand side is a match statement, which gives the value to its place. For
`let x: T = EXPR?;`:

```text
let x: T;
match EXPR with
| hidden -> {
    match hidden with
    | result.ok(value) -> { x := value; }
    | result.err(error) -> { return result.err(error); };
};
```

- `EXPR` is bound first to a hidden owned local, by an irrefutable binding pattern whose type is the expression's
  own, and the dispatching match is on that local, never on the call result.
- Each arm binds one payload, and the early return is the ordinary return, so the drop frame releases every owned
  local exactly once. `tests/{ar,en}/language/propagation/drops.sn` returns early 10^5 times from a function holding
  text, a vector and a box, and checks that the allocator's live bytes are equal before and after.
- The expansion is SultanC text appended after the unit's own text and parsed by the ordinary parser, as decorator
  expansion is, so every generated name has a source position. `EXPR` and an assignment's target keep their own
  positions; they are spliced in from the original statement. The hidden names start with `انتشار__`.
- The source map records each generated region and the `؟` it stands for (`compiler/sultanc_span/src/source_map/source_map.sn`,
  `إحالة_نص_مولد`), so a diagnostic inside the expansion is reported at the `؟`.

The C Stage0 implements the same expansion in its parser (`bootstrap/src/frontend/parser/parser_statement_propagation.c`):
a hidden temporary of inferred type, then the match. The compiler uses `؟`, for example in
`compiler/sultanc_interface/src/packages/package_graph.sn`, and so do std modules such as `std.fmt.fmt`.

## The std.error module

| Module | Arabic import | Contents |
|---|---|---|
| `std.error.failure` | `المكتبة.أخطاء.فشل` | the `فشل` value and its whole API |
| `std.error.from_os` | `المكتبة.أخطاء.من_نظام` | converters for std.fs, std.io and std.process |
| `std.error.from_number` | `المكتبة.أخطاء.من_عدد` | converter for std.num |
| `std.error.from_net` | `المكتبة.أخطاء.من_شبكة` | converters for std.net |
| `std.error.from_command` | `المكتبة.أخطاء.من_أمر` | converter for std.process.command's `خطأ_أمر` (domain `std.process`, kind `تشغيل`, `دخل_خرج` or `انتظار`, cause = the classified system error) |
| `std.error.from_fmt` | `المكتبة.أخطاء.من_تنسيق` | converter for std.fmt's `خطأ_تنسيق` (domain `std.fmt`, kind = the variant name, the byte offset, argument index or writer status as a note) |
| `std.error.context` | `المكتبة.أخطاء.سياق` | the context helpers for `؟` |
| `std.error.compile_time` | `المكتبة.أخطاء.وقت_الترجمة` | `compile_error_from` (`فشل_وقت_الترجمة_بخطأ`): an error value as a compile-time failure |
| `std.env.language` | `المكتبة.بيئة.لغة` | the locale value `لغة` / `Locale`, BCP 47 tags, Accept-Language |
| `std.env.system_language` | `المكتبة.بيئة.لغة_النظام` | the locale of the program's environment |
| `std.error.bidi` | `المكتبة.أخطاء.اتجاه` | direction isolation |

`أخطاء` is the Arabic spelling of the folder `error` (`library/std/src/std.sn`; see
[Modules and imports](modules-and-imports.md#roots)).

### The value

A `فشل` (`library/std/src/error/failure.sn`) holds:

- an **identity** `(النطاق, النوع)`, domain and kind. The domain names the owner, a module path such as `std.fs` or
  a package such as `payments`. The kind is a stable machine name inside that domain, such as `غير_موجود`. An empty
  kind means an ad-hoc error with no identity. This is the idea of gRPC's `ErrorInfo (domain, reason)` and the RFC
  9457 `type`;
- a **message** for developers: one sentence in the author's language, without a final period;
- an optional **cause**, another `فشل`, so errors form a chain;
- **notes**, in the order they were added;
- optional **language versions** of the message (see [Language versions](#language-versions)).

The value is opaque. Use the functions below, not its fields, so that fields can be added later. It owns text, a
vector and a box, so it is destroyed automatically like any owning value, and nothing needs releasing by hand.
Copies are explicit: the `استنسخ` / `clone` primitive or `انسخ_فشل`. Drop glue releases the text, the notes vector
and the boxed cause chain, and clone glue copies them.

### API

| Arabic | English | Signature | Meaning |
|---|---|---|---|
| `فشل` | `Error` | type | the error value |
| `فشل_من` | `error_new` | `(الرسالة: نص): فشل` | ad-hoc error, empty identity |
| `فشل_بهوية` | `error_with_kind` | `(النطاق: نص, النوع: نص, الرسالة: نص): فشل` | error with an identity |
| `فشل_بسبب` | `error_caused_by` | `(الرسالة: نص, السبب: فشل): فشل` | ad-hoc error wrapping a cause, which is moved in |
| `فشل_بهوية_وسبب` | `error_with_kind_caused_by` | `(النطاق: نص, النوع: نص, الرسالة: نص, السبب: فشل): فشل` | error with an identity wrapping a cause |
| `انسخ_فشل` | `error_copy` | `(&فشل): فشل` | independent deep copy, causes included; the same result as `استنسخ`, in a form Stage0 compiles |
| `رسالة_فشل` | `error_message` | `(&فشل): نص` | a copy of the message |
| `نطاق_فشل` | `error_domain` | `(&فشل): نص` | a copy of the domain |
| `نوع_فشل` | `error_kind` | `(&فشل): نص` | a copy of the kind |
| `له_سبب` | `error_has_cause` | `(&فشل): منطقي` | whether there is a cause |
| `سبب_فشل` | `error_cause` | `(&فشل): اختياري فشل` | a copy of the direct cause |
| `ملاحظات_فشل` | `error_notes` | `(&فشل): متجه نص` | a copy of the notes |
| `هل_من_نوع` | `error_is` | `(&فشل, النطاق: &نص, النوع: &نص): منطقي` | whether this error **or any cause in its chain** has the identity |
| `أضف_ملاحظة` | `error_add_note` | `(&متغير فشل, الملاحظة: نص): فراغ` | appends a note; the identity and message do not change (PEP 678) |
| `صف_فشل` | `error_describe` | `(&فشل): نص` | developer rendering, below |
| `اطبع_فشل` | `error_print` | `(&فشل): فراغ` | writes `صف_فشل` and a newline to standard error |

Accessors return owned copies, because Stage0 cannot return references. `هل_من_نوع` never matches an empty kind: an
ad-hoc error has no identity to match.

```sultan
import std.error.failure;
import std.io.stdio.println;

def main(): int {
    let root: Error = error_with_kind("std.fs", "not_found", "file not found");
    let wrapped: mutable Error = error_with_kind_caused_by("app", "config", "could not load the configuration", root);
    error_add_note(&mutable wrapped, "path: /etc/app.toml");
    println(error_describe(&wrapped));
    let domain: string = "std.fs";
    let kind: string = "not_found";
    if (error_is(&wrapped, &domain, &kind)) { println("found in chain"); };
    return 0;
}
```

### Developer rendering

`صف_فشل` gives the message, then each note on a line starting `ملاحظة: `, then for each cause in the chain a line
starting `بسبب: ` with the cause's message, followed by that cause's notes. Lines are separated by `\n`, with no
newline at the end. The two connector words are fixed text owned by std, in Arabic, the project's default language.
They are not iSpeak text, and `صف_فشل` never changes them, so an English author's messages appear between Arabic
connectors. `صف_فشل_بلغة` chooses the connectors by locale.

```text
أثناء بدء الخادم
ملاحظة: مسار الإعدادات من SULTANC_CONFIG
بسبب: تعذر قراءة الإعدادات
بسبب: ملف الإعدادات فارغ
ملاحظة: الحجم 0 بايت
```

### compile_error with an error value

`compile_error` (`فشل_وقت_الترجمة`, std.mem.type_info) takes text. `compile_error_from(error)` (`فشل_وقت_الترجمة_بخطأ`,
`std.error.compile_time`) takes a `فشل` and fails compile-time evaluation with its developer rendering (`صف_فشل`: the
message, its notes and its causes), reported as `SULTANC-COMPTIME-FAILED` like `compile_error`. It works wherever
`compile_error` does: in a `comptime` block, in a function evaluated through `comptime`, in a decorator, and on a
walked path of a copy specialized for compile-time arguments, where the compiler evaluates the whole call so the
error is rendered at compile time (`compiler/sultanc_const_eval/src/sites.sn`). A run-time path that reaches it
traps. It lives in its own module so that `std.error.failure` stays within the Stage0 language.

```sultan
import std.error.failure;
import std.error.compile_time;

def checked(comptime n: int, x: int): int {
    if (n > 10) {
        compile_error_from(error_with_kind("checked", "too_big", "n must be at most 10"));
    };
    return n + x;
}
```

`tests/{ar,en}/language/comptime/compile_error_from.sn` checks that a branch ruled out at compile time never fires;
`reject_compile_error_from.sn` and `reject_compile_error_from_block.sn` check the failure in a specialized copy and in
a `comptime` block.

### Converters from typed std errors

Each converter takes its typed error by reference, the shape of a converter function value (`دالة(&E): فشل`). The
domain is the module, the kind is the canonical Arabic name of the variant, and the message is a fixed Arabic
sentence. Details that vary are notes: the numeric status, the byte offset, the byte position.

| Converter | English | From | Domain | Kinds | Note |
|---|---|---|---|---|---|
| `فشل_من_فئة_خطأ_نظام` | `error_from_os_error_class` | `&فئة_خطأ_نظام` | `std.fs` | the 11 variants of `فئة_خطأ_نظام` | none |
| `فشل_من_خطأ_ملف` | `error_from_fs_error` | `&عدد`, a std.fs status | `std.fs` | as above | `رمز الحالة: N` |
| `فشل_من_خطأ_دخل_خرج` | `error_from_io_error` | `&عدد`, a std.io status | `std.io` | as above | `رمز الحالة: N` |
| `فشل_من_خطأ_عملية` | `error_from_process_error` | `&عدد`, a std.process status | `std.process` | as above | `رمز الحالة: N` |
| `فشل_من_خطأ_تحليل_عدد` | `error_from_integer_parse_error` | `&خطأ_تحليل_عدد` | `std.num` | `نص_فارغ`, `إشارة_بلا_أرقام`, `رقم_غير_صالح`, `تجاوز`, `سالب_لطبيعي` | `موضع البايت: N` for `رقم_غير_صالح` |
| `فشل_من_خطأ_تحليل_آيبي` | `error_from_ip_parse_error` | `&خطأ_تحليل_آيبي` | `std.net` | `صيغة_غير_صالحة`, `جزء_خارج_المدى` | none |
| `فشل_من_خطأ_تحليل_عنوان_مقبس` | `error_from_socket_address_parse_error` | `&خطأ_تحليل_عنوان_مقبس` | `std.net` | `صيغة_غير_صالحة`, `عنوان_غير_صالح`, `منفذ_غير_صالح` | none |
| `فشل_من_خطأ_تنسيق` | `error_from_fmt_error` | `&خطأ_تنسيق` | `std.fmt` | the 11 variants of `خطأ_تنسيق` | `موضع البايت: N`, `رقم الوسيط: N` or `رمز الحالة: N` |

std.fs, std.io and std.process report the inherited numeric runtime status (`عدد`, negative on failure), not an
enum. Their converters classify it with std.fs's `صنف_خطأ_نظام`, the target's file-error classifier, so the kind is
a `فئة_خطأ_نظام` variant (`-2` gives `غير_موجود` on Linux and macOS). Like that classifier, they are not meant for
socket statuses. The two std.net enums share the kind `صيغة_غير_صالحة`, which means invalid syntax in either.

std.fs's links, permissions, attributes and canonical paths, and std.env.variables, return
`نتيجة T, فئة_خطأ_نظام`, converted with `فشل_من_فئة_خطأ_نظام`. std.process.command returns `خطأ_أمر`
(`فشل_من_خطأ_أمر`). std.net.socket_names keeps
std.net's numeric statuses.

`examples/{ar,en}/errors/error_values.sn` shows a whole program.

### Context helpers

`std.error.context` provides plain functions for a result in passing, made to be used with `؟`. Each takes the
result by value and moves the success value through untouched, so an owning `T` (text, a vector) needs no plain
bound.

| Arabic | English | Signature | Meaning |
|---|---|---|---|
| `مع_سياق` | `with_context` | `<T>(نتيجة T, فشل, الرسالة: نص): نتيجة T, فشل` | on an error, a new ad-hoc `فشل` with this message whose cause is the error |
| `إلى_فشل` | `to_error` | `<T, E>(نتيجة T, E, حول: دالة(&E): فشل): نتيجة T, فشل` | a typed error converted by a converter function value, such as `فشل_من_خطأ_تحليل_عدد` |
| `مع_ملاحظة` | `with_note` | `<T>(نتيجة T, فشل, الملاحظة: نص): نتيجة T, فشل` | on an error, the same error with one more note |

```sultan
import std.error.failure;
import std.error.context;
import std.error.from_number;
import std.num;

def read_port(text: string): result int, Error {
    let port: int = to_error(parse_int(&text), error_from_integer_parse_error)?;
    return result.ok(port);
}

def main(): result int, Error {
    let port: int = with_context(read_port("80x"), "while starting the server")?;
    return result.ok(port);
}
```

### Constraints from Stage0

`std.error.failure`, `std.error.from_os`, `std.error.from_number` and `std.error.context` stay within what the C
Stage0 compiles: no copy primitive (hence `انسخ_فشل`), no reference returns, no references in records or mutable
locals, no calls in vector literals and no top-level constants. `library/std/tests/{ar,en}/error/stage0_contract.sn`
checks this when the runner is given a Stage0 binary in `SULTANC_STAGE0_BIN`. `std.error.from_net`
cannot meet it, because `std.net.socket_addr` already uses forms Stage0 rejects. The compiler does not import `std.error`.

## Language versions

Language versions are optional. An author may add the message of a `فشل` in other languages, each under a BCP 47
tag, and code that knows the reader's language passes a locale value and gets the matching text. Nothing else
changes: the identity, the author's message, `صف_فشل`, `هل_من_نوع`, the context helpers and the frame `main` prints
all work as before. There is no global locale. A locale is a value passed to the function that needs it, so a server
answers each request in its own language.

```sultan
import std.error.failure;
import std.env.language;
import std.io.stdio.println;

def main(): int {
    let failure: mutable Error = error_with_kind("settings", "empty", "الملف فارغ");
    error_add_language_version(&mutable failure, "en", "the settings file is empty");

    let header: string = "fr-CH, fr;q=0.9, en;q=0.8";
    let request: Locale = locale_from_accept_language(&header);
    println(error_text_in(&failure, &request));
    return 0;
}
```

`examples/{ar,en}/errors/languages.sn` shows a whole program.

### Versions on a `فشل`

The versions are a private field of `فشل`: a list of (tag, text) pairs in the order added.

| Arabic | English | Signature | Meaning |
|---|---|---|---|
| `أضف_نسخة_لغة` | `error_add_language_version` | `(&متغير فشل, الوسم: نص, النص: نص): فراغ` | adds the message in a language. The tag is stored in canonical case (`en_gb` becomes `en-GB`), and a second version under the same tag replaces the first. The tag is not validated: an ill-formed tag is never found by a lookup, but can still be the first version |
| `نص_فشل_بلغة` | `error_text_in` | `(&فشل, &لغة): نص` | the message of this error for a locale (lookup below); causes are not included |
| `صف_فشل_بلغة` | `error_describe_in` | `(&فشل, &لغة): نص` | `صف_فشل` for a locale (below) |
| `اطبع_فشل_بلغة` | `error_print_in` | `(&فشل, &لغة): فراغ` | writes `صف_فشل_بلغة` and a newline to standard error |

`نص_فشل_بلغة` follows the RFC 4647 section 3.4 lookup:

1. For each tag of the locale, most preferred first, it takes the version under exactly that tag, then under each
   shorter form of it down to its primary language (`ar-SA` to `ar`; `zh-Hant-TW` to `zh-Hant` to `zh`). A singleton
   left at the end is dropped with its subtag (`en-GB-x-test` to `en-GB`).
2. Otherwise it returns the author's message.
3. When that is empty, it returns the first version added.

A tag matches only a version as specific or less specific, so a locale `en` does not find a version `en-GB`.
Comparison is case-insensitive, since both sides are in canonical case. For a locale of one tag of one or two
subtags, the order is exact tag, base language, author's message, first version.

`صف_فشل_بلغة` is `صف_فشل` with three differences:

- The message of every error in the chain is chosen by `نص_فشل_بلغة` with the same locale, so a chain reads in one
  language as far as its versions go.
- The connector words follow the locale: `ملاحظة: ` and `بسبب: ` when its primary language is `ar` or it has no tag,
  and `note: ` and `caused by: ` for any other language. They are fixed std text, not iSpeak and not a translation
  table.
- A message or note after a connector whose direction differs from the connectors' (a Latin message after `بسبب: `,
  an Arabic one after `caused by: `) is wrapped in U+2068 … U+2069 (`std.error.bidi`). The first line, which has no
  connector, is left as it is.

Notes have no versions: they are details (a path, a status) in the author's text. With an Arabic locale and no
Arabic version, `صف_فشل_بلغة` gives exactly `صف_فشل` for Arabic text.

### Locales: `std.env.language`

| Arabic | English | Signature | Meaning |
|---|---|---|---|
| `لغة` | `Locale` | type | a language priority list (RFC 4647 section 2.3): one tag, or the ranges of an Accept-Language header, most preferred first; possibly no tag. Opaque |
| `لغة_من_وسم` | `locale_from_tag` | `(&نص): لغة` | a locale of one tag, in canonical case, spaces around it dropped, `_` accepted; a text that is not a well-formed tag gives a locale without a tag |
| `لغة_من_قبول_اللغة` | `locale_from_accept_language` | `(&نص): لغة` | the ranges of an HTTP `Accept-Language` header (RFC 9110 section 12.5.4) ordered by `q`, highest first, equal weights in the order written. A range of weight 0, the wildcard `*`, a range that is not a well-formed tag and an element with a malformed weight (`q=1.5`, `q=.5`, more than three decimals) are left out; other parameters are ignored |
| `وسوم_لغة` | `locale_tags` | `(&لغة): متجه نص` | a copy of the tags, most preferred first |
| `وسم_لغة` | `locale_tag` | `(&لغة): نص` | the most preferred tag, or empty |
| `اللغة_الأساسية` | `locale_language` | `(&لغة): نص` | the primary language of the most preferred tag (`ar-SA` gives `ar`), or empty |
| `انسخ_لغة` | `locale_copy` | `(&لغة): لغة` | a copy; the same as `استنسخ`, in a form Stage0 compiles |

`fr-CH, fr;q=0.9, en;q=0.8, *;q=0.5` gives `fr-CH`, `fr`, `en`.

BCP 47 tags (RFC 5646) are implemented once in std for any user:

| Arabic | English | Signature | Meaning |
|---|---|---|---|
| `وسم_لغة_صالح` | `is_language_tag` | `(&نص): منطقي` | whether the text is a well-formed tag: language (2 to 8 letters, with up to three extended subtags after 2 to 3 letters), script (4 letters), region (2 letters or 3 digits), variants, extensions, private use; or a private-use tag `x-…`. `_` is accepted as a separator. Registration is not checked, and the irregular grandfathered tags (`i-klingon`) are not accepted |
| `طبع_وسم_لغة` | `normalize_language_tag` | `(&نص): نص` | canonical case with `-` (RFC 5646 section 2.1.1): lower case, a region in upper case, a script in title case, all lower case after a singleton (`sr_latn_rs` gives `sr-Latn-RS`) |
| `اللغة_الأساسية_لوسم` | `language_tag_base` | `(&نص): نص` | the primary language subtag in lower case |
| `اختصر_وسم_لغة` | `truncate_language_tag` | `(&نص): نص` | one RFC 4647 lookup fallback step (`zh-Hant-CN` gives `zh-Hant`; `ar` gives empty) |

### The environment's locale: `std.env.system_language`

| Arabic | English | Signature | Meaning |
|---|---|---|---|
| `لغة_من_البيئة` | `locale_from_environment` | `(): لغة` | the program's locale: `SULTANC_LANG`, then `LC_ALL`, `LC_MESSAGES`, `LANG`, then the language the program was compiled with (`--lang`, written by the compiler into `std.panicking.messages`), then Arabic. Always one tag |

A value is read as described under [Runtime failures of a program](#runtime-failures-of-a-program): a tag or a
POSIX locale, with `C`, `POSIX`, empty and ill-formed values skipped. The runtime-failure path uses this same
function for the language of its frames, so std has one reading of these variables. It reads the environment on
every call; the result is a value, not a cache.

### Direction isolation: `std.error.bidi`

| Arabic | English | Signature | Meaning |
|---|---|---|---|
| `اتجاه_نص` | `text_direction` | type: `محايد` / `neutral`, `من_اليسار_إلى_اليمين` / `left_to_right`, `من_اليمين_إلى_اليسار` / `right_to_left` | a direction |
| `اتجاه_النص` | `text_direction_of` | `(&نص): اتجاه_نص` | the direction of the first strong character, skipping what lies inside isolates (UAX #9 P2 to P3): the direction a first-strong isolate gives the text |
| `اعزل_اتجاه` | `bidi_isolate` | `(&نص): نص` | U+2068 (first-strong isolate), the text, U+2069 (pop directional isolate) |
| `اعزل_اتجاه_في` | `bidi_isolate_in` | `(&نص, السياق: اتجاه_نص): نص` | the text isolated when its direction is strong and differs from the context's; otherwise an unchanged copy |

A character's direction comes from script ranges, not from the Unicode Bidi_Class table. Hebrew, Arabic, Syriac,
Thaana, NKo and the other right-to-left blocks are right-to-left, apart from their digits and combining marks.
Latin, Greek, Cyrillic, Armenian, the Indic and the East Asian scripts are left-to-right. Everything else, digits and
punctuation included, is neutral. Patterns use the Arabic variant names.

The compiler's iSpeak keeps its own isolation of quoted facts in Arabic terminal diagnostics
(`compiler/sultanc_errors/src/output/terminal.sn`): it isolates backtick-quoted spans while copying. std does not depend on
iSpeak and holds none of its tables.

### English versions of std's own errors

Every converter in `std.error.from_os`, `from_number` and `from_net` adds an English version (`en`) of
its Arabic message. The message, identity and notes are unchanged, and notes stay as written (`رمز الحالة: -2`).

`std.env.language`, `std.error.bidi`, `std.env.system_language` and the language functions of
`std.error.failure` are within the C Stage0's language, and `library/std/tests/{ar,en}/error/stage0_contract.sn`
calls each of them.

## Stopping a program

### `panic`

```sultan
import std.panicking;

def divide(a: int, b: int): int {
    if (b != 0) { return a / b; };
    panic("division by zero");
}
```

`إنهيار(الرسالة: نص)` (`std.panic.panic_info`) prints the frame "the program stopped" and the message, then ends the
process with status 1 through the std process exit, as `اخرج` / `exit` does. It is a std function, not a compiler
primitive. `انهيار` without a hamza names the same identifier.

- **Never returning.** The frontend identifies `إنهيار` of the trusted std module `process/panic.sn` by its RootID
  and module key, the way it authenticates the Linux kernel contract, and never by a spelling a user module could
  copy. It hands the symbol to MSIR lowering. A call statement to it ends its block in a trap, as a compile-time
  failure does, so a function returning a value needs no return after the call. The C Stage0 does the same
  (`bootstrap/src/semantic/never_return.c`): it identifies `إنهيار` by the canonical path of
  `library/core/src/panicking.sn` under the project root, ends the path in its flow check and emits `unreachable`
  after the call.
- **Abort semantics.** The process ends at once. Owned values that are still alive are not dropped, and the operating
  system reclaims the memory.

### Assertions

`تأكد` / `assert` and `تأكد_برسالة` / `assert_with_message` (`std.panicking`) stop the program through the same
path: the frame "the program stopped" with the reason "an assertion failed", the optional message under it, and
status 1. [Compile-time evaluation](comptime.md#stddebugassert) specifies them.

### Runtime checks

An integer operation whose result does not fit its type, an index past the end of a vector, a slice or a text, a
division or remainder by zero, and a shift by the width of its type or more stop the program as a panic does: through
`إنهيار` / `panic`, so the program's panic handler reports them, with the kind and the place in the source. With
`SULTANC_LANG=en`:

```text
error[SULTANC-RUNTIME-PROGRAM-STOPPED]: the program stopped
index 5 out of range for length 3 at src/main.sn:4:12
```

The other kinds read `integer overflow at …` (`تجاوز العدد الصحيح حدود نوعه عند …`), `division by zero at …`
(`قسمة على صفر عند …`) and `shift by 64 out of range for a 64-bit integer at …` (`إزاحة بمقدار 64 خارج المدى لعدد
صحيح من 64 بت عند …`). A slice `v[a..b]` outside its vector reads `slice start 6 out of range for length 5 at …`
(`بداية الشريحة 6 خارج المدى للطول 5 عند …`), `slice end 6 out of range for length 5 at …` (`نهاية الشريحة 6 خارج
المدى للطول 5 عند …`) or `slice from 3 to 1 ends before it starts at …` (`الشريحة من 3 إلى 1 تنتهي قبل أن تبدأ عند
…`), with the identities `بداية_شريحة_خارج_المدى`, `نهاية_شريحة_خارج_المدى` and `شريحة_معكوسة` (kinds 5, 6 and 7). A
split index of `split_mutable` past the length reads `split at 4 out of range for length 3 at …` (`القسمة عند 4 خارج
المدى للطول 3 عند …`, `قسمة_خارج_المدى`, kind 8). A slice of text `&s[a..b]` checks its bounds as a vector slice does
(kinds 5, 6 and 7), and then that each written bound falls on a character's boundary: a start a, or b + 1 past an end
b, that is not the text's length and whose byte continues a UTF-8 character reads `byte offset 1 is inside a
character at …` (`إزاحة البايت 1 داخل حرف عند …`, `إزاحة_داخل_حرف`, kind 9), with that offset
([Type system](type-system.md#text-slices-and-str)). The words are iSpeak's runtime-failure identities (`compiler/sultanc_runtime/src/failure_identity.sn`,
`تجاوز_عدد_صحيح`, `فهرس_خارج_المدى`, `قسمة_على_صفر`, `إزاحة_خارج_المدى`), which the compiler writes into
`std.panicking.messages` (`نص_فحص_تشغيل`) with the frames below; `{0}`, `{1}` and `{2}` in them stand for the
index, the length and the place (for a shift, its amount, the width and the place).

MSIR's checked integer operations and lowering's bounds checks trap. Before the optimization pipeline, the pass `compiler/sultanc_msir_transform/src/lowering/runtime_checks.sn` gives each check a branch to one cold block of
its own, which calls `فشل_فحص_تشغيل` (`std.panicking.runtime_check`) with the kind, the file (one text global per
file), the line and the column, and for an index the index and the length; nothing is formatted at the check. That
function writes the words in the program's language and panics with them. Every consumer of MSIR (x86_64, arm64,
wasm32, LLVM and the interpreter) therefore reports the same failure. The place is the start of the expression the
source wrote (`a + b`, `-x`, `v[i]`); an operation the compiler made reports its statement's place.

These checks report:

- add, subtract and multiply of every integer type, 128 bits included, signed and unsigned, including `-x` and a
  `uint` that would go below zero (add and subtract compute the wrapping result and test it; a multiply of 32 bits or
  fewer is computed in 64 bits, and one of 64 or 128 bits tests whether both operands fit in 32 bits before it
  divides the product back on the cold path);
- division and remainder by zero, and the least signed value divided by -1 (an integer overflow);
- a shift (`<<`, `>>`) by the width of its type or more, with the amount and the width; the amount is compared as
  unsigned, so a negative amount is past the width too. A left shift by less that shifts out a significant bit (for a
  signed type, one that changes the sign) is an integer overflow. Compile-time work keeps its own failure: such a
  shift there stops the compilation, as any trap there does;
- an index past the end of a vector, a slice or a text;
- a slice `v[a..b]` or `&s[a..b]` whose start or end is outside its vector or text, or whose end is before its start,
  and a slice of text with a bound inside a character.

These still trap: conversions that do not fit, a check in the module initializer, in std's task switch or in the report itself, and every check of
a program without std (bare metal), which has no report to call. The compiler loads `std.panicking.runtime_check` for
every program on a target std serves (`compiler/sultanc_interface/src/analysis/semantic_pipeline.sn`); a cold block is not counted in the
size the inliner limits (`compiler/sultanc_msir_transform/src/interprocedural/inliner.sn`).

A call stack that runs past its end stops the program the same way, with the words
`stack overflow: the call stack ran out of space` (`فيض المكدس: نفدت مساحة مكدس الاستدعاءات`, the identity
`فيض_المكدس`, kind 4 of `نص_فحص_تشغيل`), no place, and exit status 1:

```text
error[SULTANC-RUNTIME-PROGRAM-STOPPED]: the program stopped
stack overflow: the call stack ran out of space
```

An executable's entry first calls `ثبت_تقرير_فيض_المكدس` (`library/std/src/sys/pal/unix/stack_overflow/stack_overflow.sn`, which the compiler
loads for every program on a target std serves; the call is added by `ثبت_تقرير_فيض_المكدس_مسير` in
`compiler/sultanc_msir_transform/src/lowering/runtime_checks.sn`). It writes the message once, in the program's language, into a page of its own,
maps an alternate signal stack for the main thread (`std.sys.pal.unix.stack_overflow.signal_stack`; `std.thread` maps one on each thread it
starts) and installs a SIGSEGV handler on it. The handler is async-signal-safe: it allocates nothing and runs no
runtime check. When the kernel reports a fault in the guard of a std thread stack, or below the main thread's stack
top by no more than the stack limit (`RLIMIT_STACK`, as `std.sys.pal.unix.stack_overflow.stack_limit` may have raised it) and the kernel's
1 MiB guard gap, it writes the message with `write(2)` and ends the process with `exit_group(1)`. Any other fault
takes the signal's default action, as before. Every frame of a page or more probes its stack in its prologue
([Stack probes](targets.md)), so an overflow faults at the guard and never past it. The interpreter stops when a
call does not fit in the thread's stack of frames, with the same two lines and status 1
(`compiler/sultanc_interpreter/src/diagnostic_translation.sn`, `اكتب_فيض_مكدس_مفسر`), on the main thread and on a thread.

The report covers Linux and Android executables on x86-64 and AArch64, from the native and the LLVM backends. These
still end as the system ends them: macOS (whose std would need libSystem's `sigaction` and `sigaltstack`, and their
entries in the interpreter's extern table), Windows (std installs no vectored exception handler, so a stack overflow
ends with `STATUS_STACK_OVERFLOW`), FreeBSD and the other Linux architectures (other `sigaction` and `stack_t`
layouts), WebAssembly and bare metal; a thread whose stack is not one of std's stack slots (once all 1024 are in
use), an async package task's stack, and a thread std.thread did not start.

### Backtraces

Under the report of a panic, an assertion or a runtime check, a program prints where it was, or how to make it
say (`std.backtrace`, `library/std/src/backtrace/`). The environment variable `SULTANC_BACKTRACE` chooses:

| Value | Output |
|---|---|
| unset, `0` | the note ``note: run with `SULTANC_BACKTRACE=1` environment variable to display a backtrace`` |
| `full` | the heading `stack backtrace:` and every frame |
| any other value, `1` among them | the heading and the program's own frames |

With `SULTANC_BACKTRACE=1`:

```text
error[SULTANC-RUNTIME-PROGRAM-STOPPED]: the program stopped
index 5 out of range for length 2 at q.sn:1:36
stack backtrace:
   0: f
              at q.sn:1:29
   1: main
              at q.sn:4:5
```

Each frame shows its number, its function and, on the next line, its file, line and column: for the innermost
frame the statement that stopped, for the others the statement of the call that is running. The words follow the program's language
(`أثر المكدس:` and `عند …` in Arabic) and come from `std.panicking.messages` (kinds 10, 11 and 12). The short form
leaves out the frames of the report itself, before the frame that stopped (`std.backtrace`, the panic handler,
`فشل_فحص_تشغيل`, the assertions, `إنهيار`), and every frame after `main` (`الرئيسية`); `full` keeps them, with the
process entry as `<unknown>`.

- **Native programs** walk their own stack. `التقط_سياق_المستدعي` (`std.backtrace.capture`) gets a fixed body on each
  backend, bound by the MSIR fact `caller_context`: on x86-64 it stores the caller's stack pointer after the return,
  the return address and `rbp`; on AArch64 `sp`, `x30` and `x29`. From there std unwinds with the call-frame
  information of `.debug_frame` (DWARF 5, section 6.4), or of `.eh_frame` in the LLVM backend's executables, read
  from `/proc/self/exe`, and names each return address
  minus one with the functions of `.debug_info` and the line table of `.debug_line` (DWARF versions 2 to 5). An address inside an inlined
  call (`DW_TAG_inlined_subroutine`) shows one frame per inlined function, the innermost first, each placed at the
  call of the next one in, so a backtrace of an optimized program shows the same functions as one built with `-O0`.
- **The interpreter** answers `صف_إطار_المفسر` (MSIR fact `interpreter_frame`) from its own frames, one fact at a
  time (`compiler/sultanc_interpreter/src/execution/threads.sn`, `حقيقة_إطار_أثر_مضيف`): each frame's site names its function
  and place, and the scopes of its debug location give the inlined calls it is inside, as the native frames do.
- A frame whose function the debug information does not name shows `<unknown>`, without a place.

## Runtime failures of a program

A program prints why it ends through one path, `std.panicking.failure` (`library/std/src/panicking/failure.sn`), for native
executables (x86_64, arm64), wasm32, the LLVM backend and the interpreter alike. The output is the frame of a
runtime-failure identity, then the payload on the lines under it, on standard error.

| Identity | Frame (Arabic / English) | When |
|---|---|---|
| `SULTANC-RUNTIME-PROGRAM-ERROR` | `خطأ[…]: انتهى البرنامج بخطأ` / `error[…]: the program ended with an error` | `main` returned an error; payload: its `صف_فشل` text |
| `SULTANC-RUNTIME-PROGRAM-STOPPED` | `خطأ[…]: توقف البرنامج` / `error[…]: the program stopped` | `إنهيار` / `panic`; payload: its message |
| `SULTANC-RUNTIME-PROGRAM-STOPPED` with the reason `runtime.assertion-failed` | `… — فشل تأكيد.` / `… — An assertion failed.` | a failed `تأكد` / `assert`; payload: the optional message |

The frames are iSpeak's. The two identities and the reason are registered like every diagnostic
(`compiler/sultanc_error_codes/src/identity.sn`, `reason.sn`, `registry.sn`, both locales), and a frame is the headline a
diagnostic of that identity has on a terminal. A program cannot run iSpeak, so the compiler renders the frames in
both languages (`compiler/sultanc_interface/src/session/program_failure_text.sn`) and writes them, at every compilation, as the text of the
std module `std.panicking.messages` (a source overlay on `library/std/src/panicking/messages.sn`), together with the
language the program is compiled with. The file's own text is the Arabic rendering, which the C Stage0 and tools
read; `tests/{ar,en}/ispeak/check_program_failure_text.sn` checks it against the compiler's rendering. std holds no
table of its own.

The program's language is that of `لغة_من_البيئة()` (`std.env.system_language`), the one place std reads these
variables. It is the first of:

1. `SULTANC_LANG`;
2. `LC_ALL`, `LC_MESSAGES`, `LANG`;
3. the `--lang` the program was compiled with (with no `--lang`, Arabic; with `--lang=auto`, the compiler's host
   locale);
4. Arabic.

A value is a BCP 47 tag (`en-US`) or a POSIX locale (`ar_SA.UTF-8`, `de_DE@euro`, read as `ar-SA`, `de-DE`). A
locale whose primary language is `ar` gives Arabic frames, and any other language gives English. An empty value, `C`,
`C.…`, `POSIX` and a value that is not a language tag carry no language, and the next source is read, so a
`LANG=C.UTF-8` CI machine falls through to the compiled language.

### `main` returning nothing

`def main(): unit` (`عرف الرئيسية(): فراغ`) exits with status 0 when it returns. The program then starts at a
function that calls it and answers 0 (`غلف_بدء_بلا_ناتج_مسير`, `compiler/sultanc_interface/src/msir/module_builder.sn`), so every
backend's process entry receives an integer status, as for `main(): int`.

### `main` returning an error

```sultan
import std.error.failure;
import std.error.context;
import std.error.from_number;
import std.num;

def read_port(text: string): result int, Error {
    let port: int = to_error(parse_int(&text), error_from_integer_parse_error)?;
    return result.ok(port);
}

def main(): result int, Error {
    let port: int = with_context(read_port("80x"), "while starting the server")?;
    return result.ok(port);
}
```

On `نتيجة.نجح(n)` the program exits with status `n`. On `نتيجة.فشل(f)` it prints the frame "the program ended with an
error" and `صف_فشل(&f)`, then exits with status 1. With `SULTANC_LANG=en` the output of the program above is:

```text
error[SULTANC-RUNTIME-PROGRAM-ERROR]: the program ended with an error
while starting the server
بسبب: في النص محرف ليس رقما عشريا
ملاحظة: موضع البايت: 2
```

`compiler/sultanc_expand/src/desugar/entry_result.sn` does this in the frontend. In the root module, an entry function
(`الرئيسية` / `main`) without parameters whose result is written `نتيجة T, E` keeps its body under a hidden name
(`نقطة_دخول__…`), and the entry becomes an ordinary function returning `T`. It matches the hidden function's result,
returns the value, or calls `أبلغ_عن_خطأ_نقطة_الدخول` and returns 1. The generated text imports
`std.panicking.failure`. Every backend's entry adapter (`sultanc_abi/src/queries/executable_entry_query_context.sn`, the LLVM
`entry.sn`) and the interpreter thus see an entry with an exit status, and the entry check
(`SULTANC-ENTRYPOINT-INVALID-SIGNATURE`) applies to `T`: a `T` that is not an exit status is reported at the written
result type. An `E` that is not `فشل` / `Error` is reported at `E` itself, with the reason "the error type of `main`
must be `Error` (std.error)", the type written, and a fix that writes `Error` (`فشل` in an Arabic source) in its
place; the call the expansion makes is never named (`sultanc_interface/src/analysis/semantic_pipeline.sn`,
`تشخيصات_خطأ_نقطة_دخول_ليس_فشلا`).

Type names in diagnostics follow the message's language. A std type spelled in Arabic with an English alias
(`عام مرادف Error = فشل;`) is printed with that alias in English messages, so `--lang=en` shows `Error`, not
`فشل`, and generic arguments the same way; the first English alias of a declaration is recorded on its symbol
(`compiler/sultanc_middle/src/names/symbols.sn`, `الاسم_الإنجليزي`). The error is moved into the report and dropped on the normal return
path, so the program ends cleanly.

### The interpreter

`sultanc run` executes the same std code, so it prints the same frames. On a Unix host the interpreter gives a
program its own startup environment, entry for entry, as an `exec` would; where the host has none, the program sees
the language variables of the interpreter's environment (`SULTANC_LANG`, `LC_ALL`, `LC_MESSAGES`, `LANG`). A raw
Linux `exit_group` ends the interpretation with the status, so `exit`, `panic` and assertions end an interpreted
program with the native status.

A wasm32-wasi compiler (under a WASI runtime or in a browser) does not run programs, because a program cannot run
on its memory: `sultanc run` reports `SULTANC-TARGET-HOST-UNAVAILABLE` there. A program that only an executable can
run (one that imports C files, loads `-l` libraries or calls C functions the interpreter cannot call) is reported
first as `SULTANC-RUN-NEEDS-PROCESS` (environment, kind `run-needs-process`), since such a host cannot start a
process either; the diagnostic names the first such part: the external function's link name, the `-l` library, or
the C file. Run the program with a native `sultanc`, or build it and run the
executable.

```text
error[SULTANC-RUN-NEEDS-PROCESS]: `run` cannot run this program here: it needs an executable, and this host cannot start one
```

## Tests

The tests come in Arabic and English pairs, and the English one spells `?`.

- `tests/{ar,en}/language/propagation/` covers the four positions on results and options (native, interpreter and
  Stage0 agree), drop correctness over 10^5 early returns, and the rejections in a disallowed position, in a function
  returning no result, and on an option in a result function.
- `tests/{ar,en}/diagnostics/e2e/propagation_error_type.*` checks a different error type, reported at the `؟` with
  both types, in exact Arabic and English output.
- `library/std/tests/{ar,en}/error/` covers constructors and accessors, a three-level chain searched at each level, notes
  order, the exact `صف_فشل` text, `استنسخ` and `انسخ_فشل` round trips, every variant of every converted enum,
  the context helpers, the language lookup, Accept-Language parsing, the chain in several languages, bidirectional
  isolation, the Stage0 contract, and flat memory (`rss_flat.sn` and `language_rss_flat.sn` run 10^5 chains and check
  that the allocator's live bytes are equal before and after; the interpreter does not use the std allocator, so
  these run native only).
- `tests/{ar,en}/runtime/failure/` covers `main` returning an error (`SULTANC_LANG=ar` and `en`) and success, and
  `panic` and failed assertions in both program languages, with the exact standard error, exit status, and native
  and interpreter agreement. The runner's `// بيئة:` header sets the program's environment and
  `// خطأ-قياسي-ملف:` names the expected standard error.
- `tests/{ar,en}/runtime/failure/{overflow,index,division}_{ar,en}.sn` and `unsigned_below_zero_en.sn` cover the
  runtime checks: the frame, the kind and the exact place, in both program languages, native and interpreted.
- `tests/{ar,en}/ispeak/check_program_failure_text.sn` checks the words module against the compiler's rendering.

## Not yet supported

- Backtraces of native programs read Linux and Android executables on x86-64 and AArch64. Other systems have no
  reader: there a backtrace shows its heading and no frames. A stack overflow's report has neither the note nor a
  backtrace, as it is written from a signal handler.

- Catalog files, translation tools and `.ar()`-style sugar are out of scope.
- The payload of the frame `main` prints is `صف_فشل`, the author's messages. Printing it with `صف_فشل_بلغة` and the
  program's locale is not done.
- `؟` follows only the type aliases its own file declares: an option alias imported from another module gives result
  arms, so a function using `؟` on options names `option …` or a local alias in its signature.

## See also

- [Type system](type-system.md)
- [Ownership and destruction](ownership.md)
- [Compile-time evaluation](comptime.md)
- [Formatting](formatting.md)
- [Arabic terminology](arabic-terminology.md)
- [Interpreter](../internals/interpreter.md)
- [The SultanC Book](../book/ch00-00-introduction.md)
