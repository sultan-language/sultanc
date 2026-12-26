[العربية](../../ar/book/ch16-01-macros.md) | **English**

# Macros

A function takes values and returns a value. Some repetition is not about values but about code: the same
shape of statement written again and again with different names, a list of small declarations, a check that
should work for any number of arguments. A *macro* writes that code for you while the program compiles.

## A first macro

```sultan
macro square {
    ($x: expr) -> { $x * $x };
}

def main(): int {
    let n: int = square!(3 + 1);
    return n;
}
```

`macro square { ... }` declares a macro with one *rule*. The rule's left side, `($x: expr)`, is a pattern: it
captures one expression and names it `$x`. The right side, `{ $x * $x }`, is the *expansion*: the code the call is
replaced with. A call is the macro's name followed by `!` and the arguments in parentheses.

The captured expression stays one operand. `square!(3 + 1)` is `(3 + 1) * (3 + 1)`, which is 16, never
`3 + 1 * 3 + 1`.

`expr` is the capture's *fragment kind*. Others take a name (`ident`), a type (`type`), a pattern (`pattern`), a
block (`block`), a literal (`literal`), a statement (`stmt`), a declaration (`item`) or any one token tree
(`tokens`). In Arabic they are `تعبير`, `اسم`, `نوع`, `نمط`, `كتلة`, `صريح`, `جملة`, `تصريح` and `رموز`.

## Several rules and repetition

```sultan
def bigger(a: int, b: int): int {
    if (a > b) { return a; }
    return b;
}

macro max_of {
    ($a: expr) -> { $a };
    ($a: expr, $( $rest: expr ),+) -> { bigger($a, max_of!($( $rest ),+)) };
}

def main(): int {
    return max_of!(4, 17, 9, 12);
}
```

The rules are tried in order and the first that matches is used. `$( $rest: expr ),+` matches one or more
expressions separated by commas; in the expansion, `$( $rest ),+` writes them back with the same commas. `*` means
zero or more and `?` means zero or one. The second rule calls `max_of!` again on the rest, so the call ends when one
expression is left.

## Writing declarations

A call where a declaration may stand writes declarations:

```sultan
macro constants {
    ($( $name: ident = $value: literal ),* $(,)?) -> {
        $( def $name(): int { return $value; } )*
    };
}

constants!(port = 8080, retries = 3, timeout = 30,);

def main(): int {
    return retries() + timeout();
}
```

`$(,)?` accepts an optional trailing comma. A call may also stand for a statement, a type or a pattern.

## Hygiene

```sultan
macro swap {
    ($a: ident, $b: ident) -> {
        let temp: int = $a;
        $a := $b;
        $b := temp;
    };
}

def main(): int {
    let temp: mutable int = 1;
    let other: mutable int = 2;
    swap!(temp, other);
    return temp;
}
```

The macro's `temp` and the caller's `temp` are different variables, so this returns 2. A local the macro declares is
seen only by the macro's own code; the names the caller passes in keep their meaning. Functions and types the
macro names are looked up where the macro is defined first. This property is called *hygiene* (`صحة`).

## Sharing macros

A macro is private to its module. `@public macro name { ... }` exports it, and another module imports it like a
function: `from shapes import square;`, or `import shapes;` for all of its public macros.

## Seeing the expansion

`sultanc expand main.sn` prints the module after its macros are expanded. When a call matches no rule, the error
points at the token where the closest rule stopped and says what it expected; an error inside an expansion lists
the macro calls it came through.

## Generators

A pattern macro rewrites tokens by rules. A *generator* is an ordinary function that runs while the program
is compiled: it reads a declaration or a call's tokens and returns new tokens, built with `quote`:

```sn
from proc_macro import item, tokens, ident;
from proc_macro.diagnostic import diagnostic;

@@generator(derive, "FieldCount")
public def derive_field_count(input: &item): result tokens, diagnostic {
    let name: ident = input.name().with_suffix("_field_count");
    let n: int = length(input.fields()) as int;
    return result.ok(quote { def $name(): int { return $n; } });
}
```

A module that imports this one can write `@@derive(FieldCount)` on a struct and call `point_field_count()`.
Generators can also stand as an annotation (`@@generator(attribute, ...)`, replacing the declaration) or as a
call (`@@generator(function, ...)`, `name!(...)`). `include_text!("file")` and `include_bytes!("file")` are
built in.

## Summary

- `macro name { (pattern) -> { expansion }; ... }` declares a macro; `name!(...)` calls it.
- Captures `$x: kind` take whole fragments; `$( ... ) sep? *|+|?` repeats.
- The first matching rule wins; macros may call macros, up to 128 levels deep.
- Hygiene keeps a macro's locals apart from the caller's.
- Generators are compile-time functions over syntax; `quote { ... }` builds their output.

The [macros reference](../reference/macros.md) has the full rules.
