[العربية](../../ar/reference/std-layers.md) | **English**

# The Layers of the Standard Library

The standard library is several packages. Each has its own `Supax.toml`, and its modules can import only the
packages that the file names, so a layer cannot reach what lies above it.

| Package | Arabic | Needs | Holds |
|---|---|---|---|
| `core` | `الأساس` | nothing | traits, numbers, characters, text and slice operations, formatting, atomics, address types |
| `alloc` | `التخصيص` | `core`, a heap | what allocates: owned text, vectors' operations, collections, shared ownership |
| `std` | `المكتبة` | `core`, `alloc`, an operating system | files, sockets, processes, threads, time, the allocator, the panic handler |
| `proc_macro` | `المولدات` | `std` | the syntax interface of generators |
| `test` | `الاختبار` | `std` | the test harness |
| `backtrace` | `أثر_المكدس` | `core`, `alloc` | the call stack of a panic |

A program can import `std`, `alloc`, `core`, `proc_macro` and `test`. The others serve `std`: a program reaches
what they do through `std` (`std.backtrace`, `std.simd`, `std.num.f64`).

## Which layer to import

`std` passes on what `alloc` and `core` declare, at the same path: `std.fmt` is `alloc.fmt`, which passes on
`core.fmt`. A program for an operating system imports `std` alone. A program with no operating system
(`--target=thumbv7m-none-eabi`, for example) imports `core`, and `alloc` when it has a heap.

## Operating systems

What differs between operating systems is under `library/std/src/sys`, in a folder for each area (`sys/fs`,
`sys/net`, `sys/thread`), with a file for each system in it. The other modules of `std` call `sys` and are the same
on every system. `sys` is not an interface for programs: its names can change in any version.

## The panic handler

`core` can panic and cannot print. `panic` and `assert` make a `PanicInfo` and hand it to the program's panic
handler. `std` has one: it reports the message to standard error and ends the process with status 1. A program
replaces it by marking a function of its own:

```sultan
import std.panic;
import std.panicking;
import std.io.stdio.println;
import std.process.exit;

@@panic_handler
def stop(info: &PanicInfo): unit {
    println(panic_message(info));
    exit(70);
}

def main(): int {
    panic("no space left");
    return 0;
}
```

The handler never returns. `panic_message` gives the message, `panic_location` the place when the caller recorded
one, and `panic_is_assertion` tells a failed assertion from a panic. A program with neither `std` nor a handler
waits forever.

## Packages from the registry

The library's own workspace is `library/Supax.toml`, with its lock file `library/Supax.lock`. `std` takes its hash
tables from the package `hashbrown` in the registry, as any program takes a package. Released archives hold the
library's packages, so building a program needs no network for them.

## See also

- [Modules and imports](modules-and-imports.md)
- [Standard library coverage](std-coverage.md)
- [The standard library by module](../book/appendix-04-standard-library.md)
