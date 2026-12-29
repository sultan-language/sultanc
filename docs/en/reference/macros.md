[العربية](../../ar/reference/macros.md) | **English**

# Macros

This page specifies pattern macros: their declaration, the rules and how a call is matched, the fragment kinds,
repetitions, where a call may stand, hygiene, imports, the diagnostics and `sultanc expand`. It is for
programmers who write macros and for contributors working on the expander
(`compiler/sultanc_expand/src/expansion.sn`).

## Declaration

```text
[@public] macro NAME {
    (PATTERN) -> { EXPANSION };
    ...
}
```

The Arabic surface is `[@عام] مجمل الاسم { (النمط) -> { التفصيل }; ... }`. `macro` / `مجمل` is a contextual
keyword: it starts a declaration only where a declaration may start and is followed by a name and `{`;
elsewhere it is an ordinary name. A macro is a declaration of its module, and `@public` / `@عام` exports it like a
function.

A call is `NAME!(TOKENS)`. `!` directly after a name and before `(` is free in the grammar (the logical not is a
prefix operator, and no other form puts `!` after a name), so the call form is unambiguous.

## Rules and matching

A macro has one or more rules. A call is matched against the rules in order, and the first rule whose pattern
matches the call's tokens completely is expanded. Literal tokens in a pattern match the same token; keywords match
in either language, so a pattern written in English matches an Arabic call. When no rule matches, the error
(`SULTANC-MACRO-NO-RULE`) points at the token where the closest rule (the one that matched furthest) stopped and
names what it expected there.

## Captures and fragment kinds

`$name: kind` captures one whole fragment:

| English | Arabic | Takes |
| --- | --- | --- |
| `expr` | `تعبير` | an expression |
| `ident` | `اسم` | one name |
| `type` | `نوع` | a type |
| `pattern` | `نمط` | a pattern |
| `block` | `كتلة` | a block `{ ... }` |
| `literal` | `صريح` | a literal, with an optional leading `-` |
| `stmt` | `جملة` | a statement |
| `item` | `تصريح` | a declaration |
| `tokens` | `رموز` | one token tree: a token, or a group in `()`, `[]` or `{}` |

A capture that cannot take the call's tokens is `SULTANC-MACRO-FRAGMENT`. A captured expression stays one operand:
when it is more than one token tree, the expansion puts it in parentheses, so `$x * $x` with `3 + 1` is
`(3 + 1) * (3 + 1)`.

## Repetitions

`$( ... ) SEP? OP` repeats the tokens inside: `*` zero or more times, `+` one or more, `?` zero or one. `SEP` is
an optional separator token between repetitions, such as `,` or `;`. A repetition matches greedily. In the
expansion, `$( ... ) SEP? OP` repeats once for each match of the captures it names; every capture keeps the depth
of repetitions it has in the pattern. A repetition may stand inside another: `[ $( [ $( $x ),* ] ),* ]` writes the
rows that `$( [ $( $x: expr ),* ] ),*` matched, an empty one included, and a capture of the outer repetition may be
named in the inner one. A rule that names an unknown capture, uses one outside its repetitions, repeats no capture,
writes an unknown kind or ends a repetition with anything but `*`, `+` or `?` is `SULTANC-MACRO-DEFINITION`.

## Where a call may stand

A call may stand for an expression, a statement, a pattern, a type or one or more declarations. Expansion happens
after parsing and before name resolution: the expansion is parsed in the position of the call, and calls in it are
expanded in turn. An expansion in expression position that is more than one token tree is put in parentheses; in
statement position, a `;` is added unless the expansion ends with `;` or `}`. Expansions nest at most 128 levels
(`SULTANC-MACRO-RECURSION-LIMIT`). An expansion may not declare imports (`SULTANC-MACRO-DEFINITION`).

## Hygiene

Hygiene is mixed-site:

- A local the expansion declares (with `let`, a parameter or a pattern binding) is visible only to the tokens of
  the same expansion. A caller's local of the same name is a different variable, and the expansion's local does not
  shadow it.
- A name the expansion uses and does not declare is looked up in the macro's own module first and then at the
  call site, also when it owns a member, names a method, bounds a type parameter or is the trait of an impl; what is
  private to the macro's module is open to it. A captured fragment keeps the caller's names.
- `Self` is the type of the impl or trait around it, and a method's first parameter `self` is its receiver, whichever
  tokens wrote them.
- `$module.name` / `$أصل.الاسم` names a declaration of the macro's module explicitly.

## Imports

A public macro is imported like a function: `from m import square;` makes `square!` visible,
`from m import square as sq;` makes it visible as `sq!`, and `import m;` sees every public macro of `m`. A macro used inside another module's expansion is
looked up where that expansion's macro is defined.

## The syntax API

`proc_macro` (`المولدات`) holds the syntax a generator reads and writes:

| Type | Arabic | What it is |
| --- | --- | --- |
| `token` | `رمز` | one token: its kind, text and place |
| `tokens` | `رموز` | a sequence of tokens; `count()`, `text()`, `as_integer()`, `error(message)` |
| `ident` | `معرف` | a name with its place; `text()`, `with_suffix(text)`, `error(message)` |
| `item` | `تصريح` | a struct, enum or function declaration: `name()`, `is_struct()`, `is_enum()`, `is_function()`, `type_parameters()`, `fields()`, `constructors()`, `tokens()`, `error(message)` |
| `field` | `حقل` | a struct field: `name()`, `field_type()` |
| `constructor` | `منشئ` | an enum case: `name()`, `payloads()` |
| `diagnostic` | `تشخيص` | an error a generator returns, with its message and place |

`empty_tokens()` (`رموز_فارغة`) is an empty sequence and `new_ident(text)` (`معرف_جديد`) a new name. A type that
implements `ToTokens` (`إلى_رموز`) can be interpolated in a quote: `token`, `tokens`, `ident`, `item`, string
literals, `int`, `uint` and `bool` do. An item's `tokens()` are the whole declaration without its annotations; they
start with `public` when it is public.

## Quotes

`quote { ... }` (`اقتبس { ... }`) is an expression whose value is the `tokens` it holds. It needs
`proc_macro` loaded.

- `$x` interpolates the value of the local `x`; `$(expression)` interpolates an expression.
- `$( ... ) sep? *|+|?` repeats its body once per element of the vectors it names (by `$v`), indexing each one,
  with the separator between rounds. Every vector a repetition names must have as many elements as the first. A
  value that is not a vector is written again in every round; a repetition that names no vector is an error.
- A repetition inside another goes over what the outer one gives: with `rows` a `vector vector int`,
  `$( [ $( $rows ),* ] )*` writes each row.
- A token from the program keeps its place, so an error reported on it points into the program.

Names in a quote are resolved where the quote's output is used: a generator's output is resolved at its site.

## Generators

A generator is a function marked `@@generator(kind, "name")` (`@@مولد(الصنف، «الاسم»)`). It runs while the
program is compiled, in the [compile-time evaluator](comptime.md): it reads syntax, returns
`result tokens, diagnostic`, and cannot perform I/O. A module sees the generators of the modules it imports.

| Kind | Arabic | Signature | Used as | Output |
| --- | --- | --- | --- | --- |
| `derive` | `اشتقاق` | `def g(input: &item)` | `@@derive(name)` on a declaration | after the declaration |
| `attribute` | `وسم` | `def g(arguments: &tokens, input: &item)` | `@@name` or `@@name(...)` on a declaration | in place of the declaration |
| `function` | `نداء` | `def g(arguments: &tokens)` | `name!(...)` | in place of the call |

```sn
from proc_macro import item, tokens, ident;
from proc_macro.diagnostic import diagnostic;

@@generator(derive, "FieldCount")
public def derive_field_count(input: &item): result tokens, diagnostic {
    if (!input.is_struct()) {
        return result.err(input.error("FieldCount needs a struct"));
    };
    let name: ident = input.name().with_suffix("_field_count");
    let n: int = length(input.fields()) as int;
    return result.ok(quote { def $name(): int { return $n; } });
}
```

The derives of the core traits (`Copy`, `Clone`, `Eq`, `Ord` and the others `@@derive`
lists) are built into the compiler: core itself uses them, so they cannot depend on a generator
compiled against core. Any other derive is a generator, as `Json` of the `json` package is: a name in `@@derive(...)` that a visible
generator of kind `derive` claims goes to that generator, and any other name to the built-in derives.

A module sees the generators of the modules it imports as it sees macros: all those of a module it imports
whole, and those a selective import names, by the generator's name or its function's. A generator is a public
function.

A generator's error is the program's (`SULTANC-COMPTIME-FAILED`), at the place it names. A generator's own module
is compiled once for the compilation, like any library.

## Built-in generators

| Call | Arabic | Value |
| --- | --- | --- |
| `include_text!("path")` | `ضمن_نصا!(«path»)` | the file's text, as a `string` |
| `include_bytes!("path")` | `ضمن_بايتات!(«path»)` | the file's bytes, as a `vector u8` |

The path is relative to the source that makes the call. The file is read when the program is compiled.
Its bytes are constant data of the program; each evaluation of `include_bytes!` makes a new vector with
a copy of them. A large file, such as a font or an image, compiles as fast as a small one.

## Diagnostics

| Identity | When |
| --- | --- |
| `SULTANC-MACRO-NO-RULE` | no rule matches the call |
| `SULTANC-MACRO-FRAGMENT` | a capture cannot take the call's tokens |
| `SULTANC-MACRO-RECURSION-LIMIT` | expansions nest more than 128 levels |
| `SULTANC-MACRO-DEFINITION` | a rule is malformed, or an expansion declares an import |
| `SULTANC-NAME-UNKNOWN` | the call names no visible macro |
| `SULTANC-COMPTIME-FAILED` | a generator returned an error, or could not run |

An error inside an expansion is reported at the call, with one note per expansion it went through (at most 16),
each naming the macro and pointing at its call.

## `sultanc expand`

`sultanc expand FILE` prints the root module after expansion, formatted, with its keywords in the file's language.
It accepts `--target` like `check`. Comments are not kept.

## See also

- [The book: Macros](../book/ch16-01-macros.md)
- [Compile-time evaluation](comptime.md)
- [Modules and imports](modules-and-imports.md)
