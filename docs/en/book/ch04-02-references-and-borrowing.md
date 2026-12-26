[العربية](../../ar/book/ch04-02-references-and-borrowing.md) | **English**

# References and Borrowing

The last section ended with a problem: passing a value to a function moves it, so the caller loses it.
Most functions only need to look at a value. For them, the caller can lend the value instead of giving
it away.

## References

A *reference* points at a value that someone else owns. Its type is written `&T`, and a reference to a
variable is made with `&name`:

```sultan
import std.io.stdio.println;
import std.string.number;

def count(values: &vector int): int {
    return length(*values);
}

def main(): int {
    let numbers: vector int = [1, 2, 3];
    let n: int = count(&numbers);
    println(int_to_text(n + length(numbers)));
    return 0;
}
```

```text
6
```

`count(&numbers)` lends the vector: `count` gets a reference, and `main` keeps ownership. When `count`
returns, its reference ends, but the vector does not, because the reference never owned it. `main` can
use `numbers` afterwards.

Inside `count`, `*values` is the vector the reference points at. `*` follows a reference to its value;
this is called *dereferencing*.

Lending a value through a reference is called *borrowing*. As in life, what you borrow you must give
back, and you cannot give it to someone else.

You have used references since chapter 2: `trim(&line)`, `concat(&"You guessed: ", &guess)`. Text
functions take `&string` because they only read the text.

## Mutable references

A plain `&T` lets the borrower read, not change. To let a function change a value it borrows, lend it
with `&mutable`. The type is `&mutable T`, the call writes `&mutable name`, and the owner must itself be
`mutable`:

```sultan
import std.io.stdio.println;
import std.string.number;

def add_item(cart: &mutable vector string, item: &string): unit {
    append(*cart, clone(item));
}

def main(): int {
    let cart: mutable vector string = [];
    add_item(&mutable cart, &"bread");
    add_item(&mutable cart, &"milk");
    println(int_to_text(length(cart)));
    return 0;
}
```

```text
2
```

`append` adds an element at the end of a vector. `clone(item)` makes the cart its own copy of the text,
because `item` is only borrowed: the cart cannot keep a value that belongs to someone else. The next
section covers `clone`.

## The rules of references

The compiler checks two rules for every reference.

**First: a mutable reference excludes every other reference to the same value.** While one part of the
program may change a value, no other part may read it:

```sultan fail
def both(target: &mutable vector int, source: &vector int): unit {
    append(*target, length(*source));
}

def main(): int {
    let values: mutable vector int = [1];
    both(&mutable values, &values);
    return 0;
}
```

```text
error[SULTANC-BORROW-CONFLICT]: borrow conflict — The conflicting borrowed value is `values`. The value is borrowed mutably, so it cannot be used or borrowed again while that borrow is live.
  --> main.sn:7:27..7:34
   |
 7 |     both(&mutable values, &values);
   |                           ^^^^^^^ borrowed again here
   |
  ::: main.sn:7:10..7:25
   |
 7 |     both(&mutable values, &values);
   |          ^^^^^^^^^^^^^^^ borrowed here
   |
```

The message marks the use that conflicts, named by what it does (here a second borrow), and where the
other borrow was taken. When a variable holds that borrow, it also marks the later use of the variable
that keeps the borrow alive.

Why forbid this? `both` adds to `target` while reading `source`. If they are the same vector, adding an
element may move the vector's contents to a larger place in memory, and `source` would then point at
memory that was given back. This kind of bug, called a *data race* when threads are involved, is hard to
find because it depends on timing and sizes. The rule makes it impossible.

Any number of read-only references can exist at the same time, since reading cannot disturb other
readers.

**Second: a reference cannot outlive the value it points at.** Here a function returns a reference to
its own local variable:

```sultan fail
def dangle(): &string {
    let s: string = "hello";
    return &s;
}

def main(): int {
    let r: &string = dangle();
    return 0;
}
```

```text
error[SULTANC-BORROW-REFERENCE-ESCAPE]: reference escapes its valid scope — The escaping reference is `s`. A reference outlives the value it points to.
  --> main.sn:2:5..2:29
   |
 2 |     let s: string = "hello";
   |     ^^^^^^^^^^^^^^^^^^^^^^^^
   |
```

`s` is freed when `dangle` returns, so the reference would point at freed memory: a *dangling*
reference. The compiler refuses it. The fix is to return the `string` itself, moving it to the caller.

## You cannot move out of a borrow

A reference lends a value; it does not give it away. So you cannot take an owning value out of
something you only borrowed:

```sultan fail
def first(names: &vector string): string {
    return (*names)[0];
}

def main(): int {
    let names: vector string = ["Huda"];
    let f: string = first(&names);
    return 0;
}
```

```text
error[SULTANC-OWNERSHIP-MOVE-OUT-OF-REFERENCE]: cannot move an owned value out of borrowed storage — The value moved out of borrowed storage is `names`. An owned value is moved out of borrowed storage.
  --> main.sn:2:12..2:23
   |
 2 |     return (*names)[0];
   |            ^^^^^^^^^^^
   |
```

Returning `(*names)[0]` would move the first string out of the caller's vector, leaving a hole in it.
Return a copy instead:

```sultan
import std.io.stdio.println;

def first(names: &vector string): string {
    return clone(&(*names)[0]);
}

def main(): int {
    let names: vector string = ["Huda", "Sara"];
    let f: string = first(&names);
    println(f);
    println(names[1]);
    return 0;
}
```

```text
Huda
Sara
```

## Printing a value you still need

Now the `println` question from the last section has its answer. `println` only reads its text, so it
takes `&string`, like the text functions. You can lend it a string with `&`, as you would to any of
them. And because text is passed to be read so often, SultanC lends it for you: a `string` passed where
a function expects `&string` is borrowed for the call, as if you had written the `&`:

```sultan
import std.io.stdio.println;

def main(): int {
    let greeting: string = "hello";
    println(&greeting);
    println(greeting);
    println(greeting);
    return 0;
}
```

```text
hello
hello
hello
```

None of the three calls moves `greeting`; `main` still owns it after them. The same is why
`println(names[1])` above printed the element without taking it out of the vector.

This rule is for text only. A vector, a record or any other value passed to a `&` parameter still needs
its `&` written out.

## Summary

- `&T` borrows a value to read it; `&mutable T` borrows it to change it. `*` reaches the value.
- A mutable reference cannot exist alongside any other reference to the same value.
- A reference cannot outlive its value.
- Nothing can be moved out of a borrowed value; return or store a copy.
- A `string` passed where `&string` is expected is borrowed for the call; other values need `&`.
