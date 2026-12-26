[العربية](../../ar/book/ch15-05-thread-locals.md) | **English**

# Thread-Local Values

Sometimes each thread needs its own copy of a value: a counter of the work it did, a buffer it reuses,
a random-number state. Passing such a value through every function is tedious, and a shared module
variable would need a lock. A *thread-local value* is a module-level value that every thread has its
own copy of.

Mark a module-level `let` with `@@thread_local`:

```sultan
import std.io.stdio.print;
import std.string.number;
import std.thread.join_handle;
import std.thread.functions;
import std.thread.local;

@@thread_local
let counter: int = 0;

def bump(value: &mutable int): unit {
    *value := *value + 1;
}

def count_to(rounds: int): int {
    let i: mutable int = 0;
    while (i < rounds) {
        counter.with_borrow_mut(bump);
        i := i + 1;
    }
    return counter.get();
}

def wait(handle: &mutable value_join_handle<int>): int {
    match join_value(handle) with
    | option.some(total) -> { return total; }
    | option.none -> { return -1; };
}

def main(): int {
    match spawn_value(fn(): int -> count_to(1000)) with
    | result.ok(handle) -> {
        let h: mutable value_join_handle<int> = handle;
        let written: result int, int = print(&int_to_text(wait(&mutable h)));
    }
    | result.err(_) -> { };
    return counter.get();
}
```

The thread counts to 1000 on its own `counter`; the main thread's `counter` is still 0, so the program
prints `1000` and exits with 0.

## The name is a key

`counter` is not an `int`. It is a *key*: a value through which each thread reaches its own `int`. The
key's methods come from the trait `local_key<T>` in `std.thread.local`, so the program imports that
module.

The initializer runs the first time a thread reaches the key, once per thread. A thread that never
reaches the key never runs it.

| Method | What it does |
| --- | --- |
| `k.with_value(f)` | calls `f` with a `&T` to this thread's value and answers `f`'s result |
| `k.with_borrow(f)` | the same |
| `k.with_borrow_mut(f)` | calls `f` with a `&mutable T` |
| `k.get()` | a copy of the value (for a `T` that is `Copy`) |
| `k.set(v)` | puts `v` in place of the value; before the first access the initializer does not run |
| `k.replace(v)` | puts `v` in place of the value and answers the old one |
| `k.take()` | answers the value and leaves the type's default (`T.default()`) in its place |
| `k.try_with_value(f)` | as `with_value`, but answers `access_error.destroyed` when the thread is ending |

The reference to the value exists only inside `f`. The result of `f` may not hold a borrow (it is
`Detached`), so the reference cannot escape the call.

## Borrowing at run time

The compiler cannot see which function holds the value at a given moment, so the key checks it while
the program runs: any number of `with_value` calls may be active at once, or one `with_borrow_mut`. A
function that reaches the key writably while it is already borrowed stops the program:

```text
thread_local: the value is already borrowed writably
```

An initializer that reaches its own key stops the program as well.

## When a value is destroyed

A spawned thread's values are dropped when the thread ends, after its closure returned, the last one
made first. A destructor may still reach another key: `try_with_value` tells it whether that key's value
is gone. The main thread's values are not dropped: the process ends when `main` returns.

## Thread-local variables

When a thread only needs a plain number of its own, a `mutable` declaration skips the key:

```sultan
@@thread_local
let hits: mutable int = 5;
```

Every thread starts with its own `hits` equal to 5. It is a raw variable, so code reads and writes it
inside `unsafe`, and it has no borrow checks and no destructor. Its initializer must be a constant.

## Where it works

Thread-local values work on Linux and Android (every architecture std starts threads on), on FreeBSD,
macOS and Windows, and in the interpreter. On wasm32,
which runs one thread, the value is an ordinary module value. Other targets reject `@@thread_local` with
`SULTANC-TARGET-FEATURE-UNSUPPORTED`.

## Summary

- `@@thread_local` on a module-level `let` gives every thread its own copy, made on first use.
- The name is a key; reach the value with `with_value`, `with_borrow_mut`, `get`, `set`, `replace` and `take`.
- A `mutable` declaration is a raw per-thread variable, reached inside `unsafe`.
- The key checks borrows at run time; a conflict stops the program.
- A thread's values are dropped when it ends; the main thread's are not.
