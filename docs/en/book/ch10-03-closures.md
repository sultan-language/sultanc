[العربية](../../ar/book/ch10-03-closures.md) | **English**

# Closures

Writing a named function for every small comparison gets tedious. A function can also be written right
where it is needed, without a name:

```sultan ignore
fn(x: int): int -> x * 2
```

This is an *anonymous function*: `fn`, the parameters with their types, the return type, then `->` and
one expression whose value the function returns.

```sultan
import std.io.stdio.println;
import std.slice.join;
import std.slice.sort.unstable.heapsort;

def main(): int {
    let words: mutable vector string = ["banana", "fig", "apple"];
    sort_by(&mutable words, fn(a: &string, b: &string): int -> length(*a) - length(*b));
    println(join(&words, &", "));
    return 0;
}
```

```text
fig, apple, banana
```

The body of an anonymous function is one expression. When the work needs statements, a loop or a
`match`, write a named function and pass its name.

## Capturing values

An anonymous function can use the variables around the place where it is written. It *captures* them:

```sultan
import std.io.stdio.println;
import std.string.number;

def make_adder(amount: int): fn(int): int {
    return fn(value: int): int -> value + amount;
}

def main(): int {
    let add_ten: fn(int): int = make_adder(10);
    let add_two: fn(int): int = make_adder(2);
    println(int_to_text(add_ten(5)));
    println(int_to_text(add_two(add_ten(30))));
    return 0;
}
```

```text
15
42
```

Each call to `make_adder` produces a new function with its own `amount`. A function that carries
captured values with it is called a *closure*.

### How a closure captures

A closure takes each variable it uses in the lightest way its body allows:

- A value of a `Copy` type (a number, `bool`, `char`, a shared reference) is copied into the closure, as
  `amount` is above.
- Any other variable the body only reads is borrowed: the closure holds a shared reference to it.
- A variable the body changes (assigns, borrows as `&mutable`, appends to) is borrowed uniquely.

A variable is borrowed only where the body uses it: a body that reads `p.x` borrows `p.x`, so `p.y` can
still be changed while the closure may be called. A variable taken by value is taken whole.

```sultan
import std.io.stdio.println;
import std.string.number;

def add_one(counter: &mutable int): unit {
    *counter := *counter + 1;
}

def main(): int {
    let name: string = "Noor";
    let name_length: fn(): int = fn(): int -> length(name) as int;
    println(int_to_text(name_length()));
    println(name);

    let count: mutable int = 0;
    let bump: mutable fn(): unit + FnMut = fn(): unit -> add_one(&mutable count);
    bump();
    bump();
    println(int_to_text(count));
    return 0;
}
```

```text
4
Noor
2
```

`name_length` borrows `name`, so `name` is still there after it. `bump` borrows `count` uniquely, and
calling it changes it, so its binding is `mutable`, as a variable written through is: while
`bump` may still be called, nothing else reads or changes `count`. After its last call the borrow ends,
and `count` reads 2. The borrow checker treats these borrows like `&name` and `&mutable count` written
where the closure is: assigning to `name` while `name_length` may still be called, or making a second
closure that changes `count` before `bump`'s last call, is `SULTANC-BORROW-CONFLICT`.

### `move` closures

A closure that borrows a variable cannot outlive it. `move` before `fn` makes the closure take everything
it captures by value: an owning value moves into the closure, which owns it and frees it when the closure
itself goes away.

```sultan
import std.io.stdio.println;
import std.slice.join;

def make_greeter(greeting: string): fn(&string): string {
    return move fn(name: &string): string -> concat3(&greeting, &" ", name);
}

def main(): int {
    let hello: fn(&string): string = make_greeter("Hello");
    println(hello(&"Noor"));
    println(hello(&"Adam"));
    return 0;
}
```

```text
Hello Noor
Hello Adam
```

Without `move`, the closure would borrow the variable and outlive it:

```sultan fail
def make(): fn(): int {
    let text: string = "abc";
    return fn(): int -> length(text) as int;
}
def main(): int { return make()(); }
```

```text
error[SULTANC-BORROW-CLOSURE-ESCAPE]: closure outlives a local it borrows — The value involved is `text`. A closure that borrows a local outlives it.
  --> main.sn:2:5..2:30
   |
 2 |     let text: string = "abc";
   |     ^^^^^^^^^^^^^^^^^^^^^^^^^
   |
  = help: write `move` before `fn` so the closure takes what it captures by value
```

A closure written where a function type with `Detached` is expected takes its captures by value without
`move`: std's `spawn` takes `fn(): unit + Send + Detached + FnOnce`
([What a Thread May Capture](ch15-02-thread-captures.md)).
A closure passed to a generic function whose type parameters it decides is checked before the expected type is
known, so there it needs `move` (`SULTANC-THREAD-BORROW-CAPTURE` otherwise).

A closure that took a value may change its own copy when the captured variable is `mutable`: the copy
keeps its value from one call to the next, and the variable outside does not change. A closure that
changes a variable declared without `mutable` is `SULTANC-MUTABILITY-WRITE-TO-IMMUTABLE`, inside the
closure as outside it.

### `Fn`, `FnMut` and `FnOnce`

What the body does with its captures decides how the closure may be called. Its type names one of three
traits:

| Trait | Arabic | The closure | Its type |
|---|---|---|---|
| `Fn` | `قابل_للاستدعاء` | only reads what it captures | `fn(A): R` |
| `FnMut` | `قابل_للاستدعاء_بتغيير` | changes something it captures | `fn(A): R + FnMut` |
| `FnOnce` | `قابل_للاستدعاء_مرة` | passes on a captured value that is not `Copy` | `fn(A): R + FnOnce` |

Every `Fn` closure is also `FnMut`, and every `FnMut` closure is also `FnOnce`, so a closure converts to a
function type that names a later trait: a parameter of type `fn(): unit + FnOnce` accepts every closure,
and one of type `fn(): unit` accepts only `Fn` closures. A generic function bounds a type parameter by one
of them, with the signature after the trait:

```sultan
import std.io.stdio.println;
import std.string.number;

def twice<F>(f: mutable F): int where F: FnMut(): int {
    return f() + f();
}

def once<F>(f: F): int where F: FnOnce(): int {
    return f();
}

def next(counter: &mutable int): int {
    *counter := *counter + 1;
    return *counter;
}

def main(): int {
    let calls: mutable int = 0;
    println(int_to_text(twice(fn(): int -> next(&mutable calls))));
    println(int_to_text(once(fn(): int -> 7)));
    println(int_to_text(calls));
    return 0;
}
```

```text
3
7
2
```

`twice` calls `f` twice, so it asks for `FnMut`, and takes `f` as `mutable`: calling an `FnMut` value
changes it, so its binding must be `mutable`, or it must be reached through `&mutable`. `once` calls it
once and accepts any closure. Calling an `FnOnce` value moves it, so a second call is
`SULTANC-OWNERSHIP-USE-AFTER-MOVE`. Only an `Fn` value is `Copy`.

A closure whose kind is greater than the one expected is `SULTANC-BOUND-CLOSURE-KIND`, which names the
capture that made it so:

```sultan fail
def apply<F>(f: F): int where F: Fn(): int { return f(); }
def main(): int {
    let n: mutable int = 0;
    return apply(fn(): int -> match 0 with | _ -> { n := n + 1; n });
}
```

```text
error[SULTANC-BOUND-CLOSURE-KIND]: expected a closure that implements `Fn`, but this closure only implements `FnMut`: it changes `n`
```
 The full rules are in [Traits](../reference/traits.md#the-call-traits) and
[Ownership](../reference/ownership.md#capture-modes).

## A few general functions instead of many loops

With function parameters, a handful of general functions cover many loops. `keep` keeps the values that
pass a test; `fold` combines all values into one:

```sultan
import std.io.stdio.println;
import std.string.number;

def keep(values: &vector int, test: fn(int): bool): vector int {
    let output: mutable vector int = [];
    for (let i: mutable int = 0; i < length(*values); i := i + 1) {
        if (test((*values)[i])) {
            append(output, (*values)[i]);
        };
    }
    return output;
}

def fold(values: &vector int, start: int, combine: fn(int, int): int): int {
    let total: mutable int = start;
    for (let i: mutable int = 0; i < length(*values); i := i + 1) {
        total := combine(total, (*values)[i]);
    }
    return total;
}

def main(): int {
    let numbers: vector int = [1, 2, 3, 4, 5, 6];
    let evens: vector int = keep(&numbers, fn(n: int): bool -> n % 2 == 0);
    println(int_to_text(fold(&evens, 0, fn(a: int, b: int): int -> a + b)));
    println(int_to_text(fold(&numbers, 1, fn(a: int, b: int): int -> a * b)));
    return 0;
}
```

```text
12
720
```

The sum of the even numbers and the product of all numbers are two lines, with the loops written once.

## Summary

- `def name<T>(…)` and `type Name<T> = …;` declare generic functions and types; the compiler infers `T`
  at each call, and makes a copy for each type.
- `fn(A, B): R` is the type of a function; a named function's name is a value of that type.
- `fn(x: T): R -> expression` is an anonymous function with a one-expression body.
- An anonymous function captures the variables it uses: it is a closure. It copies `Copy` values,
  borrows what it only reads, and borrows uniquely what it changes; `move fn` takes everything by value.
- A closure's type names how it may be called: `Fn` (`fn(A): R`), `FnMut` (`+ FnMut`) or `FnOnce`
  (`+ FnOnce`).
- Generic code can take a function for comparing or combining values of a type parameter, or
  require a trait with a bound ([Traits and Implementations](../reference/traits.md)).
