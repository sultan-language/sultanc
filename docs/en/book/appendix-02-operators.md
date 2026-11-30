[العربية](../../ar/book/appendix-02-operators.md) | **English**

# B. Operators and Symbols

The operators and symbols of SultanC, with the chapter that explains each. They are the same in Arabic
and English programs; only `?` and `,` have Arabic spellings too, `؟` and `،`.

## Operators

| Operator | Example | Meaning | Chapter |
| --- | --- | --- | --- |
| `+` `-` `*` `/` | `a + b` | arithmetic; integer `/` rounds toward zero | [3.2](ch03-02-data-types.md) |
| `%` | `a % b` | remainder, with the sign of `a` | [3.2](ch03-02-data-types.md) |
| `-` | `-a` | negation | [3.2](ch03-02-data-types.md) |
| `==` `!=` | `a == b` | equal, not equal; text compares by contents | [3.2](ch03-02-data-types.md), [8.2](ch08-02-strings.md) |
| `<` `<=` `>` `>=` | `a < b` | order comparisons, for numbers and characters | [3.2](ch03-02-data-types.md) |
| `&&` `\|\|` | `a && b` | and, or; the right side is evaluated only when needed | [3.2](ch03-02-data-types.md) |
| `!` | `!a` | not | [3.2](ch03-02-data-types.md) |
| `&` `\|` `^` | `a & b` | bitwise and, or, exclusive or | [3.2](ch03-02-data-types.md) |
| `~` | `~a` | bitwise not | [3.2](ch03-02-data-types.md) |
| `<<` | `a << n` | shift left | [3.2](ch03-02-data-types.md) |
| `>>` | `a >> n` | logical shift right: fills with zeros | [3.2](ch03-02-data-types.md) |
| `>>>` | `a >>> n` | arithmetic shift right: keeps the sign | [3.2](ch03-02-data-types.md) |
| `as` | `a as u8` | number conversion | [3.2](ch03-02-data-types.md) |
| `:=` | `x := 5;` | assignment to a `mutable` variable | [3.1](ch03-01-variables-and-mutability.md) |
| `&` | `&x` | a reference that reads | [4.2](ch04-02-references-and-borrowing.md) |
| `&mutable` | `&mutable x` | a reference that may change | [4.2](ch04-02-references-and-borrowing.md) |
| `&mutable` | `&mutable v[2..]` | a writable view of part of a vector | [8.1](ch08-01-vectors.md) |
| `*` | `*r` | the value a reference or pointer points at | [4.2](ch04-02-references-and-borrowing.md) |
| `?` | `f()?` | gives the value of `ok`, or returns the error | [9.2](ch09-02-recoverable-errors.md) |

## Symbols

| Symbol | Example | Meaning | Chapter |
| --- | --- | --- | --- |
| `:` | `let x: int` | introduces a type | [3.1](ch03-01-variables-and-mutability.md) |
| `=` | `let x: int = 5;` | the value in a declaration | [3.1](ch03-01-variables-and-mutability.md) |
| `;` | `x := 5;` | ends a statement | [1.2](ch01-02-hello-world.md) |
| `{ }` | `{ x: 1, y: 2 }` | a block; a record type or value | [3.5](ch03-05-control-flow.md), [5.1](ch05-01-defining-records.md) |
| `( )` | `f(x)`, `(1, 2)` | a call; a tuple; grouping | [3.3](ch03-03-how-functions-work.md) |
| `[ ]` | `[1, 2]`, `v[0]` | a vector; a position | [8.1](ch08-01-vectors.md) |
| `..` | `v[1..3]`, `v[2..]`, `0..10` | from one position or value up to another, the end excluded | [8.1](ch08-01-vectors.md), [6.2](ch06-02-match.md) |
| `..=` | `v[1..=3]`, `1..=9` | from one position or value through another, the end included | [8.1](ch08-01-vectors.md), [6.2](ch06-02-match.md) |
| `.` | `p.x`, `std.io` | a field, also through a reference; a path | [5.1](ch05-01-defining-records.md), [5.3](ch05-03-functions-on-records.md), [7.3](ch07-03-import-forms.md) |
| `,` `،` | `f(a, b)` | separates items; `،` (U+060C) is the same comma, and `sultanc fmt` writes `،` in Arabic sources | |
| `\|` | `\| Red \| Green` | starts an enum case or a `match` branch; "or" in a pattern | [6.1](ch06-01-defining-an-enum.md) |
| `->` | `\| 0 -> { … }` | introduces a `match` branch's block or value, or an anonymous function's body | [6.2](ch06-02-match.md), [10.3](ch10-03-closures.md) |
| `_` | `\| _ -> { }` | a pattern that matches anything | [3.5](ch03-05-control-flow.md) |
| `< >` | `Stack<T>` | type parameters | [10.1](ch10-01-generic-data-types.md) |
| `" "` | `"text\n"` | a string, with escapes | [8.2](ch08-02-strings.md) |
| `« »` | `«C:\files»` | a string without escapes | [8.2](ch08-02-strings.md) |
| `' '` | `'a'` | a character | [3.2](ch03-02-data-types.md) |
| `//` | `// note` | a comment, to the end of the line | [3.4](ch03-04-comments.md) |
| `@@` | `@@test` | an annotation on the next declaration | [11.1](ch11-01-writing-tests.md) |
| `0x` `0b` | `0xFF`, `0b1010` | hexadecimal and binary integers | [3.2](ch03-02-data-types.md) |
| `_` in numbers | `1_000_000` | separates digits | [3.2](ch03-02-data-types.md) |
