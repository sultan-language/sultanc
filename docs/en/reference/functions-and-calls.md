[العربية](../../ar/reference/functions-and-calls.md) | **English**

# Functions and calls: named arguments, defaults and parameter aliases

A call passes its arguments by position, by name, or both, and leaves out the parameters that have a
default. A parameter may have other spellings, so that a call can name it in either language. This page
gives the syntax, the rules the compiler checks, how a call is compiled, and the diagnostics.

## Syntax

```sultan
def open_link(host alias المضيف: &string, port alias المنفذ: u16 = 80, secure alias آمن: bool = false): bool {
    return secure || port == 443;
}

def main(): int {
    let h: string = "example.org";
    let a: bool = open_link(&h);
    let b: bool = open_link(&h, secure: true);
    let c: bool = open_link(&h, المنفذ: 8080);
    let d: bool = open_link(host: &h, port: 443);
    return 0;
}
```

- A **default** follows the parameter's type: `port: u16 = 80`.
- An **alias** follows the parameter's name: `port alias المنفذ` (`مرادف`). A parameter may have several,
  each after its own `alias`: `port alias المنفذ alias المرفأ`. An alias is not the name of its own
  parameter.
- A **named argument** is a spelling of a parameter, a colon and the value: `secure: true`. It is valid
  only as an argument of a call.

Any parameter may be named or left to its default: the first, the last, a method's, an external
function's. A trait's method declares names and defaults like any function.

## Rules

### How arguments fill parameters

Positional arguments fill the parameters from the first, in order. Each named argument fills the
parameter it names, by its name or any alias. Named arguments follow the positional ones in their
parameters' order, and may leave out any parameter that has a default. Every parameter that no argument
fills takes its default. It is an error to:

- write a positional argument after a named one (`SULTANC-CALL-POSITIONAL-AFTER-NAMED`);
- write a named argument before one whose parameter comes earlier
  (`SULTANC-CALL-NAMED-ARGUMENT-ORDER`);
- name a spelling no parameter has (`SULTANC-CALL-UNKNOWN-ARGUMENT-NAME`, which suggests the closest
  spelling);
- fill a parameter twice, by position and by name or by two names (`SULTANC-CALL-DUPLICATE-ARGUMENT`);
- leave out a parameter that has no default (`SULTANC-CALL-MISSING-ARGUMENT`).

A call that passes every argument by position is checked as before: too few or too many arguments is
`SULTANC-CALL-ARGUMENT-COUNT-MISMATCH`, unless the parameters left out all have defaults.

The location parameter of a `@@track_caller` function is filled by the call, never by an argument, and
cannot be named.

### Defaults are constants

A default is a constant, by the rule for module constants: a literal, a negated number, a named constant
(an immutable module value, `MAX_SIZE` or `config.MAX_SIZE`), an enum case or constructor of constants
(`color.red()`, `some(4)`, `none`), a record or tuple literal of constants, the null pointer, an empty
vector literal (`[]`). Anything else, a call of a function or a parameter of the function, is
`SULTANC-CALL-DEFAULT-NOT-CONSTANT`. The default is checked against the parameter's type where the
function is declared.

The default of a `&string` parameter is a text, a literal or a named text constant, borrowed for the call
as a text argument is (`label: &string = "none"`). A default of a type that owns memory (`items: vector int = []`,
`name: string = "x"`) is a new value at each call that takes it, owned by the call's parameter as any
argument would be.

A parameter whose type depends on a type parameter, of the function, of its impl or the trait's `Self`,
cannot have a default: its type differs from one call to the next (`SULTANC-CALL-DEFAULT-GENERIC`). A
generic function's other parameters may have defaults.

### Evaluation order

Written arguments are evaluated left to right as written, and defaults have no effects. Since named
arguments are written in parameter order, a call's arguments are written, evaluated and passed in one
order, whatever their values. Writing `place_digits(b: 3, a: 2)` is `SULTANC-CALL-NAMED-ARGUMENT-ORDER`,
whose message names the argument to write first and the one it follows:

```sultan
def place_digits(a: int, b: int = 0, c: int = 0): int { return a * 100 + b * 10 + c; }

def next_digit(): int { return 4; }

def main(): int {
    let x: int = place_digits(2, b: next_digit());     // 240: a, then b
    let y: int = place_digits(a: 1, c: next_digit());  // 104: b is left out and takes 0
    return x + y;
}
```

### Methods, traits and generic functions

A dot call names the parameters after the receiver: `c.grow(by: 2)`. A call through the type or the
trait names them all and writes the receiver by position: `Counter.grow(&mutable c, by: 1)`,
`Scaled.scaled(&c, 1, shift: 2)`.

A trait's method declares the names and defaults of its parameters, and every impl's method takes them:
an impl's method writes its parameters without defaults (`SULTANC-CALL-DEFAULT-IN-IMPL` otherwise), and
may give them other names, which a call does not use. A call of the method, through a dot, the trait's
name, or the bound of a type parameter (`value.scaled(factor: 2, shift: 1)` with `T: Scaled`), names the
trait's parameters and takes the trait's defaults. A default body's parameters may have defaults too.

A generic function's call infers its type arguments from the arguments it writes and from the expected
type, as any call does; explicit type arguments are written before the arguments:
`width_of<int>(&items, extra: 1)`.

### Aliases and names

Each spelling of a parameter, its name and its aliases, names it in a call, so two parameters cannot
share one (`SULTANC-CALL-ALIAS-CONFLICT`). A diagnostic about a parameter names it in the spelling of its
language when the parameter has one: an English message the parameter's English spelling, an Arabic one
its Arabic spelling.

Names and defaults belong to the declaration. A function value (a local, a parameter or a field of
function type) takes its arguments by position: naming one is
`SULTANC-CALL-NAMED-ON-FUNCTION-VALUE`. A constructor and a built-in function declare no parameter names.

The names of a public function's parameters, with their aliases, are part of its interface: renaming a
parameter or removing an alias breaks the callers that name it.

### External functions

An external function may declare names, aliases and defaults. The call is completed, in parameter order
and with the defaults in place, before the foreign call.

## How a call is compiled

The Type pass maps each call that names an argument or leaves one out to the callee's parameters
(`compiler/sultanc_typeck/src/expressions/named_arguments.sn`) and records the mapping. The frontend then rewrites the
call to the positional call in parameter order, with each default in place
(`compiler/sultanc_typeck/src/expressions/implicit_places.sn`), and types the rebuilt body again. Pattern analysis, the
unsafe check, MSIR lowering and the ownership analysis see ordinary positional calls only, so the moves
and borrows of a call are those of its written arguments, and the rules for calls apply unchanged.

## Diagnostics

| Identity | When |
| --- | --- |
| `SULTANC-CALL-UNKNOWN-ARGUMENT-NAME` | a named argument names no parameter |
| `SULTANC-CALL-DUPLICATE-ARGUMENT` | a parameter is given twice |
| `SULTANC-CALL-POSITIONAL-AFTER-NAMED` | a positional argument follows a named one |
| `SULTANC-CALL-MISSING-ARGUMENT` | a parameter without a default is left out |
| `SULTANC-CALL-DEFAULT-NOT-CONSTANT` | a default is not a constant |
| `SULTANC-CALL-DEFAULT-GENERIC` | a parameter whose type depends on a type parameter has a default |
| `SULTANC-CALL-NAMED-ON-FUNCTION-VALUE` | a function value is given a named argument |
| `SULTANC-CALL-DEFAULT-IN-IMPL` | an impl's method declares a default |
| `SULTANC-CALL-ALIAS-CONFLICT` | an alias is a spelling of another parameter |
| `SULTANC-CALL-NAMED-ARGUMENT-ORDER` | a named argument is written before one whose parameter comes earlier |

[Diagnostics](../book/appendix-03-diagnostics.md#calls) gives each one's explanation.

## See also

- [Functions](../book/ch03-03-how-functions-work.md)
- [Traits and implementations](traits.md)
- [Ownership and destruction](ownership.md)
