[العربية](../../ar/reference/formatting.md) | **English**

# Formatting

`std.fmt.fmt` formats a format string and its arguments: to new text, into a formatter or a byte buffer, to any
std.io writer, to standard output and error, and to a logger. A placeholder in braces selects an
argument and a format spec (fill, alignment, sign, width, precision and a type such as Display,
Debug or hexadecimal). The page covers the API, the format-string grammar, custom formatters and the
compile-time check, and is written for programmers who format text and for those who work on
`std.fmt`.

```sultan
import std.fmt.rt;
import std.fmt;
import std.io.stdio.print_formatted;

def main(): int {
    let name: string = "Sultan";
    match format("{:<8}|{:>5}|{:.2}", [fmt_arg.text(&name), fmt_arg.int(42), fmt_arg.f64(3.14159)]) with
    | result.ok(line) -> { let r: result uint, fmt_error = println_fmt("{}", [fmt_arg.text(&line)]); }
    | result.err(e) -> { return 1; };
    return 0;
}
```

The program prints `Sultan  |   42|3.14`. The format
string is a literal, so the compiler checks it against the arguments before the program runs.
More examples are in `examples/{en,ar}/fmt/` (`formatting`, `table`, `display`).

## Arguments

SultanC has no variadic functions, so the arguments are a vector of `fmt_arg` values, with one
constructor per type. A type of your own takes part through the `Display` and `Debug` traits
([Traits](traits.md)).

| Constructor | Holds |
|---|---|
| `int`, `uint` | `int`, `uint` |
| `i8` … `i128`, `u8` … `u128` | the fixed-width integers; the width matters for `x`, `o` and `b` of negative values |
| `f32`, `f64` | floats |
| `bool`, `char` | booleans and characters |
| `text` | `&string`: borrowed, never copied |
| `bytes` | `&vector u8` |
| `ints`, `texts` | `&vector int`, `&vector string` (Debug only) |
| `list` | `&vector fmt_arg`: any list, nested lists included (Debug only) |
| `custom` | `fn(&mutable formatter): result uint, fmt_error`, the Display and Debug of a user type |
| `named("x", value)` | another argument under a name, written by `{x}` |

Text and vectors are borrowed, so formatting copies nothing and the caller keeps its values. The
argument vector is passed by value, which costs nothing to move. A named argument owns its name, so
a `fmt_arg` moves into the call; `a.clone()` keeps one for a second call. It is usually a vector literal in
the call itself, which also lets the compiler check the format string against it. A call with
no arguments leaves the vector out: `format("{count}")`.

### Named and captured arguments

`fmt_arg.named("x", value)` gives an argument a name; `{x}`, `{x:>8}` and `{x:?}` write it, as
often as the string names it. Named arguments come after the positional ones, and `{}` counts the
positional ones only. A named `uint` gives a width or a precision: `{:w$}`, `{:.p$}`.

Named arguments are written in the call's vector literal, where the parser sees their names. A
name that no named argument has captures the local of that name in scope: `{count}` writes
`count` with its Display impl and `{count:?}` with its Debug impl. A name written both ways is
captured once, with both impls. A width or precision name, `{:width$}`, captures a `uint` local.
The parser appends each capture to the argument vector as a borrowed `fmt_arg.named`, so nothing
is copied and the local stays usable. Capturing needs the arguments to be a vector literal, or
none at all.

```
let count: int = 7;
let width: uint = 6;
format("[{count:>width$}] {count:?}")        // "[     7] 7"
format("{x} {}", [fmt_arg.int(1), fmt_arg.named("x", fmt_arg.int(2))])   // "2 1"
```

| Error | Reason |
|---|---|
| a name that is neither a named argument nor a local | `format.unknown-name` |
| two named arguments with one name | `format.duplicate-name` |
| a positional argument after a named one | `format.positional-after-named` |
| a captured local whose type has no Display impl (or Debug for `{x:?}`) | `format.capture-not-display` |
| a capture with arguments that are not a vector literal | `format.capture-needs-literal-arguments` |

## API

| Function | Writes to |
|---|---|
| `format(template, args): result string, fmt_error` | new text |
| `format_into(&mutable f, template, args): result uint, fmt_error` | a formatter, including the one a custom formatter is given |
| `write_fmt(&dest, writer, template, args)` | any std.io `writer<S>` |
| `format_to(&mutable out, template, args): result uint, fmt_error` | anything that implements `Write`: a `vector u8`, or a type of your own |
| `write_fmt_with(&mutable buffer, &dest, writer, template, args)` | any std.io `writer<S>`, reusing the caller's `vector u8` |
| `print_fmt`, `println_fmt`, `eprint_fmt`, `eprintln_fmt` | standard output or standard error, with or without a newline |
| `log_fmt(&logger, level, template, args)` (`log.logger`, in the `log` package) | a logger, at a level |

The write and print functions return the number of bytes written. The English print names carry
`_fmt` because `print` and `println` already name std.io's functions, and a program that imports
both would find the names ambiguous.

A `formatter` writes into a `Write` and holds a placeholder's spec; it owns no buffer. The trait has one
required function, `write_str(&mutable self, text: &str): result uint, fmt_error`, and `write_char`,
which calls it. `vector u8` implements it, so `new_formatter(&mutable bytes)` writes at the end of
`bytes`, and a loop that empties the vector (`truncate(bytes, 0)`) reuses its storage.

## The format string

```
format_string := text [ maybe_format text ] *
maybe_format  := '{' '{' | '}' '}' | format
format        := '{' [ argument ] [ ':' format_spec ] [ ws ] * '}'
argument      := integer | identifier
format_spec   := [[fill]align][sign]['#']['0'][width]['.' precision]type
fill          := character
align         := '<' | '^' | '>'
sign          := '+' | '-'
width         := count
precision     := count | '*'
type          := '' | '?' | 'x?' | 'X?' | 'x' | 'X' | 'o' | 'b' | 'e' | 'E'
count         := integer | integer '$' | identifier '$'
```

`{}` takes the next positional argument, `{N}` takes argument N, `{name}` takes the named
argument or captured local `name` (see [Named and captured arguments](#named-and-captured-arguments)),
and `{{` and `}}` are literal braces. Every argument must be used.

| Element | Behavior |
|---|---|
| Fill and alignment | `{:<8}` `{:^8}` `{:>8}` `{:*^9}`. Text is left-aligned by default and numbers right-aligned. Centering puts the odd fill character after. |
| Sign | `{:+}` always prints a sign. `-` is accepted and ignored. NaN never has a sign. |
| `#` | The alternate form: `0x`, `0o` and `0b` prefixes. Pretty Debug (`{:#?}`) puts list entries on their own lines, indented by four spaces. |
| `0` | Sign-aware zero padding: `{:08}` of -42 is `-0000042` and `{:#010x}` of 255 is `0x000000ff`. Fill and alignment are then ignored. Zero padding applies to NaN and inf too. |
| Width and precision | Literals or arguments. `{:1$}` takes the width from argument 1, `{:.2$}` the precision from argument 2, and `{:.*}` takes the precision from the next argument before the value. Both are at most 65535 (16 bits), and an argument must be a non-negative integer. |
| Precision | Truncates text, rounds floats and is ignored by integers. Rounding uses the exact value, half to even: `{:.1}` of 0.25 is `0.2` and of 0.35 is `0.3`. |

### Types

| Type | Integers | Floats | Text | Other |
|---|---|---|---|---|
| `{}` | decimal | shortest round trip, positional (`1e21` prints all its digits, `-0.0` is `-0`) | as is | `true`/`false`; a char; bytes as UTF-8 text |
| `{:?}` | decimal | shortest; exponent form below 1e-4 and from 1e16; `.0` for an integral value (`1.0`, `1e16`) | quoted and escaped | lists as `[a, b]`; a char quoted |
| `{:x}` `{:X}` | hexadecimal; a negative value's two's complement at its width | | | bytes as hex digits |
| `{:o}` `{:b}` | octal, binary | | | |
| `{:e}` `{:E}` | exponent form (`1.234e3`) | exponent form, shortest or with a precision (`1.2345e3`, `{:.2e}` is `1.23e3`) | | |
| `{:x?}` `{:X?}` | Debug in hexadecimal, also inside lists | | | |

A type that does not apply to an argument (`{:x}` of text, `{}` of a list) is the error
`mismatched_type`.

Float digits come from `std.num.imp.flt2dec`: the shortest decimal that reads back to the same value,
or, with a precision, the exact value rounded half to even (the modes of `digits_mode`).
Both try Grisu
(shortest and counted modes) and fall back to the exact big-integer algorithm when Grisu cannot be
sure (Grisu, then Dragon).

### Text width and Arabic

Width and precision of text count characters (Unicode scalar values). A letter and each of its
harakat are separate characters, so `{:>10}` of «مُحَمَّد» (8 characters) adds 2 fill
characters, and a precision of 2 keeps «مُ». A precision never cuts a character in the middle.
A caller that wants user-perceived characters measures them with the `unicode_segmentation`
package and pads the text itself.

`std.fmt` inserts no direction marks. The caller isolates bidirectional text where it needs to,
with `std.error.bidi`.

### Debug text

`{:?}` quotes text and escapes `\t \r \n \\ \0` and the quote. It writes control, format
(including the direction marks U+200E and U+200F, and isolates), separator (other than space),
private-use and unassigned characters as `\u{…}`. A combining mark
is escaped where it starts the value. A mark after a letter inside text is kept,
so Arabic harakat stay readable. Width does not apply to Debug text or chars.

## Display and Debug for your own types

`Display` writes a value for `{}`, `Debug` for `{:?}`. Each is given the formatter and returns the
bytes it wrote. `@@derive(Debug)` writes `Debug` from the type's members. `display_arg(&x)` and
`debug_arg(&x)` make the argument of a value, and a placeholder that names a local (`{p}`, `{p:?}`)
makes it itself.

```sultan
import std.fmt;
import std.fmt.rt;
import std.io.stdio.print_formatted;

struct Point { x: int, y: int }

impl Display for Point {
    def fmt(self: &Self, f: &mutable formatter): result uint, fmt_error {
        return format_into(f, "({}, {})", [fmt_arg.int((*self).x), fmt_arg.int((*self).y)]);
    }
}

impl Debug for Point {
    def fmt_debug(self: &Self, f: &mutable formatter): result uint, fmt_error {
        return f.debug_struct(&"Point").field(&"x", &(*self).x).field(&"y", &(*self).y).finish();
    }
}

def main(): int {
    let p: Point = { x: 1, y: 2 };
    let _r: result uint, fmt_error = println_fmt("{p} {p:?}");
    return 0;
}
```

It prints `(1, 2) Point { x: 1, y: 2 }`.

The builders `debug_struct(name)`, `debug_tuple(name)` and `debug_list()` write the Debug form, on one
line or, for `{:#?}`, one member per line, indented by four spaces. `field` and `entry` take a value
whose type implements `Debug` and give the builder back, so calls chain, and a loop assigns it again
(`list := list.entry(&x)`). `finish` writes the end and returns the bytes written. The members receive
the placeholder's spec: `{:02?}` pads each number.

`value.to_string()` is the text of a value whose type implements `Display` (the trait `ToString`, declared
with it and implemented for all of them). A `Display` that returns an error ends the program there.

## Custom formatters

A `custom` argument holds a closure that writes into the formatter, for a form that is not the type's
`Display` or `Debug`:

```sultan
import std.fmt.rt;
import std.fmt;
import std.io.stdio.print_formatted;

def show_minutes(seconds: int, f: &mutable formatter): result uint, fmt_error {
    return format_into(f, "{}:{:02}", [fmt_arg.int(seconds / 60), fmt_arg.int(seconds % 60)]);
}

def main(): int {
    let seconds: int = 125;
    let _r: result uint, fmt_error = println_fmt("{}", [
        fmt_arg.custom(fn(f: &mutable formatter): result uint, fmt_error -> show_minutes(seconds, f))
    ]);
    return 0;
}
```

The closure, as a `Display` or `Debug` impl, can read the placeholder's spec with `formatter_width`, `formatter_precision`,
`formatter_fill`, `formatter_align`, `formatter_alternate`, `formatter_sign_plus`,
`formatter_sign_aware_zero_pad`, `formatter_kind` and `formatter_debug`. It writes with
`format_into`, `write_str` and `write_char`, and honors width, alignment and precision with `pad`.
Output written without `pad` ignores the width.

The formatter's spec is restored after the closure, so the next element of a list gets the list's
spec. A custom element of a pretty-printed list is indented line by line.

### What a custom closure can capture

SultanC closures capture plain values only: numbers, booleans, enums and records of them, and
other closures. A value that owns text or vectors cannot be captured. Implement `Display` or `Debug` for
its type instead: `display_arg` and `debug_arg` borrow the value.

Capturing a reference, so that a formatter could borrow `&p` of a value that owns text, is not
supported because it cannot be made sound. A closure value is a counted environment whose function
type `fn(...)` carries no lifetime, and closures flow freely through parameters, fields, vectors
and returns. The ownership checker would have to treat every closure value as a possible borrow
carrier and every `fn` type as lifetime-bounded. A capture of
`&p` accepted without that could outlive `p`.

## Compile-time check

A literal format string is checked at compile time. The check applies to a call of a std format function (the functions of
`std.fmt.fmt` and of std.io's printing whose last two parameters are `القالب` and `الوسائط`) whose format
string is a literal.

For such a call, the type checker's compile-time evaluation calls std.fmt's checker
`format_compile_time_check` with the literal and, when the arguments are a vector literal, the
constructor of each element (`sultanc_const_eval/src/sites.sn`, `تحقق_تنسيق_ترجمة`), and the
call leaves no code. The checker formats the string into a scratch formatter with stand-in
arguments of those kinds, through the same parser as at run time, so the compile-time and run-time
checks cannot disagree. The cost per call is the formatting of one string. A check that cannot
finish (it runs out of budget) is dropped, and the run-time check of the same call still applies.

| The call | Checked at compile time |
|---|---|
| `format("{} {:x}", [fmt_arg.text(&t), fmt_arg.int(1)])` | everything: the syntax, the argument count, positional indices, that every argument is used, a type that fits each placeholder (`x` only for integers and bytes, `e` for numbers, `?` for lists), and that width and precision arguments are integers |
| an element that is not a constructor call (`[a]` with `a: fmt_arg`) | counted, its type not checked |
| arguments bound with `let` (`format("{} {}", args)`) | the syntax only; the arguments at run time |
| a format string built at run time (`format(template, args)`) | nothing; the run-time check below applies |

A rejected format string is `SULTANC-FORMAT-STRING` / `سلسلة_تنسيق_غير_صالحة`, with a reason per
error (see [Errors](#errors)) and, for an argument error, the argument's position, in Arabic and
English. The diagnostic points at the offending byte inside the literal (the `{` of the
placeholder, or the bad character), or at the whole literal for an unused argument or a literal
with escapes:

```
error[SULTANC-FORMAT-STRING]: invalid format string — The format argument's zero-based position is 1. The placeholder's format type does not apply to the argument it formats.
  --> main.sn:11:22..11:23
   |
11 |     match format("{} {:X}", [fmt_arg.int(1), fmt_arg.text(&name)]) with
   |                      ^
```

The tests are `library/coretests/tests/{ar,en}/fmt/compile_check.sn` and `reject_format_*.sn`.

## Errors

A format string that is not a literal is parsed and checked against the arguments at run time.
Each error is a
`fmt_error` value. `format` then returns no text, and the write and print functions write nothing. What
`format_into` and `format_to` wrote before the error stays written.

| Variant | Payload |
|---|---|
| `unclosed_brace` | offset of the `{` |
| `unmatched_close_brace` | offset |
| `invalid_spec` | offset |
| `unknown_type` | offset |
| `named_argument` | offset (kept for existing matches; std.fmt no longer returns it) |
| `missing_argument` | argument index |
| `unused_argument` | argument index |
| `mismatched_type` | argument index |
| `invalid_count` | argument index |
| `unknown_name` | offset of the name |
| `duplicate_name` | argument index |
| `positional_after_named` | argument index |
| `write_failed` | the writer's status |
| `custom_failed` | none |

At compile time the first nine are the reasons of `SULTANC-FORMAT-STRING`:
`format.unclosed-brace`, `format.unmatched-close-brace`, `format.invalid-spec`,
`format.unknown-type`, `format.named-argument`, `format.missing-argument`,
`format.unused-argument`, `format.mismatched-type` and `format.invalid-count`; then
`format.unknown-name`, `format.duplicate-name` and `format.positional-after-named`.

`std.error` converts the error with `error_from_fmt_error`; see
[Errors](errors.md).

## Spec tests

The spec tests, `library/coretests/tests/{en,ar}/fmt/spec_reference.sn`, check every element of the format-spec
mini-language against reference text for the same format strings and arguments. They are generated
by `tools/generate/generate_fmt_tests.py`.

## Performance

`format` and the write and print functions use one output buffer (or the caller's), reserved once for the
literal text and the arguments. The formatter allocates nothing itself: numbers, text, chars and booleans
are written straight to the output, a number's digits from a buffer on the stack. Padding needs
the width of the content, which for text with a width or precision is its count of characters. A run of 10^5 mixed formatting rounds leaves
the allocator's live bytes unchanged (`library/coretests/tests/{en,ar}/fmt/rss_flat.sn`).

## Limitations

- A capture names a local only: `{point.x}` and `{items[0]}` are not captures.
- Custom closures capture plain values only.
- Debug-only argument kinds (`ints`, `texts`, `list`) reject Display placeholders.

`std.string.format` (`format_text`, `format_int`, …) also exists as a set of older helpers; new code uses
`std.fmt`.

## See also

- [Errors](errors.md): converting `fmt_error` to the common error value.
- [Standard library coverage](std-coverage.md): what `std.fmt` covers and what it lacks.
- [Arabic terminology](arabic-terminology.md#formatting-stdfmt): the Arabic names in this page.
