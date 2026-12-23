[العربية](../../ar/reference/formatter.md) | **English**

# The source formatter

`sultanc fmt` writes SultanC source in its one canonical layout. It moves whitespace and nothing else:
every token, comment and direction mark stays, byte for byte and in order, and so do the line breaks
the author wrote. The formatter decides the indentation of each line, the spaces between two things on
one line, and the blank lines. The `fmt` command and the language server's formatting both use it
(`compiler/sultanc_format/`). The page is for programmers who format their code and for those who work on the
formatter.

## Running it

```sh
sultanc fmt main.sn src/        # format in place
sultanc fmt --check src/        # report, change nothing
sultanc fmt < main.sn           # standard input to standard output
sultanc fmt - < main.sn         # the same
```

A path is a file or a directory. A directory stands for every `.sn` file under it, at any depth, taken
in path order. With no path, or with `-`, the formatter reads standard input and writes the formatted
text to standard output.

A file is rewritten only when its layout changes. The new text is written beside the file and renamed
over it, so an interrupted run never leaves half a file. A file that fails is left as it was, and the
formatter goes on with the others.

`--check` writes nothing. It reports each file whose layout differs with `SULTANC-FMT-UNFORMATTED`, at
the first place the formatter would change, and it reports every such file: the error limit that ends a
build early does not shorten the list.

| Exit status | Meaning |
| --- | --- |
| 0 | Every input is formatted (and, without `--check`, written). |
| 1 | `--check` found an unformatted file, or an input does not lex or parse. |
| 3 | An input is missing or cannot be read or written. |
| 4 | An internal error: the formatter's self-check failed (see below). |

## What it refuses

The formatter lays out the language as it is. A source that does not lex or parse is refused with the
same diagnostics `sultanc check` gives for it, and nothing is written. So is a source that still uses a
former spelling or declaration form (`SULTANC-SYNTAX-RENAMED-SPELLING`,
`SULTANC-PARSE-FORMER-DECLARATION`): the diagnostic carries the fix, and the formatter does not apply it
on its own.

Every result is checked before it is used. The formatted text is lexed again and must hold the same
tokens, comments and marks, in the same order, and it must parse. If it does not, that is a formatter
bug: the formatter reports an internal error (`SULTANC-ICE-COMPILER-FAILURE`, phase `formatter`), exits
with 4 and writes nothing.

## What it changes

### Commas

A comma is written in the source's language: `,` in an English source, `،` (U+060C) in an Arabic one. A
source is English when its first line of code starts with a Latin letter. Both commas mean the same
everywhere. Commas inside comments and strings are text and stay as written.

### Lines

The formatter keeps the author's line breaks and adds none of its own, so a long line stays long and a
short statement split over lines stays split. It adds a line break in two places only: after a comment
(nothing else can follow a line comment on its line), and around a module declaration, which stands on
its own line.

Blank lines: at most one in a row, none at the start of the file and none at the end. Spaces at the end
of a line go. A CR LF line end becomes LF. The file ends with one line break.

### Indentation

Each level is four spaces. A line inside brackets (`{ }`, `( )`, `[ ]`) is one level deeper than the
line that opened them, and the line that closes them is at the opener's level. A line that continues a
statement is one level deeper than the statement's first line:

```sultan
def main(): int {
    let total: int = first()
        + second();
    let point: Point = {
        x: 1,
        y: 2
    };
    let rest: int = match total with
    | 0 -> 0
    | n -> {
        n - point.x
    };
    return rest;
}
```

The arms of a `match` (`|`) are at the level of the `match`. A line that follows an annotation
(`@@name`) starts the declaration it annotates, at the annotation's level.

### Spaces on a line

Between two tokens on one line there is one space or none:

- One space around a binary operator (`a + b`, `x := y`, `a && b`) and after `,`, `;` and `:`.
- Braces have a space inside and outside: `{ x: 1 }`, `if (ok) { … }`.
- No space before `,`, `;`, `:`, `.`, `)`, `]` or a `?` that propagates an error, and none after `(`,
  `[`, `.`, `!`, `~` or `@@`.
- A call and an index are closed up, `f(x)`, `v[1]`; so is a macro call with parentheses or brackets,
  `name!(x)`. A macro call with braces is spaced like a block: `cfg_select! { … }`.
- A prefix `-`, `*` or `&` is joined to its operand: `-x`, `*r`, `&v`. The formatter tells a prefix
  from a binary operator by what comes before it: after an operand it is binary, otherwise a prefix.
  The `in` of `for … in` is a keyword there, not an operand (`for x in &v`), and so is the `)` that
  closes the condition of `if` or `while` (`if (n > 0) -1 else 1`).
- A range has no spaces: `1..9`, `1..=9`, `v[2..]`. In a pattern, an open range gets one space where it
  meets a `|`, a `,` or an `->`: `| ..=0 ->`, `| 100.. ->`.
- A `?` in a bound is joined to the bound: `T: ?Sized`.
- In a macro rule, `$name` and `$(` are closed up, and a repetition's operator is joined to its `)` or
  separator, with one space after it: `$( $x: expr ),* $(,)?`.
- `<`, `>`, `>>` and `>>>` keep the spacing the author wrote: the tokens alone cannot tell type
  arguments (`vector<int>`) from a comparison or a shift. Before a number, `-` or `!` they compare, and
  get one space.
- Two tokens are never joined into one: a reference to a reference keeps its space, `& &Point`, because
  `&&Point` would lex as the operator `&&`.

### Comments and direction marks

A comment is copied as written. A comment on its own line is indented like the line of code after it.
A comment at the end of a line keeps the spaces before it (at least one), so aligned comments stay
aligned. A direction mark (an isolate or embedding control the lexer keeps) stays with what follows it
on its line, or else at the end of the line before it.

### Module declarations

In a folder's root file, each module declaration stands on its own line with single spaces inside it:

```sultan
module first { ar: أول, fr: premier };
module third = first.inner { ar: ثالث };
```

A module's spellings are names, so a spelling that matches a renamed keyword is not refused.

## Testing the formatter

Format tests (`// اختبار: تنسيق`) live in `tests/{en,ar}/format/cases/`. Each gives a source and the
text the formatter must produce (`// تنسيق-متوقع:`); the runner also checks that the output formats to
itself and still parses, and that a refused source is refused with the expected diagnostic
([Tests](../contributing/tests.md)). `tools/tests/format_test.sh` runs the command end to end, and
`tools/tests/format_corpus.sh` formats the compiler and the standard library and checks that the
formatted files hold the same tokens, that a second run changes nothing, and that a compiler built from
them writes the same objects as one built from the originals.

## See also

- [The `sultanc` command](command-line.md), "Formatting source files"
- [Macros](macros.md)
- [Modules and imports](modules-and-imports.md)
