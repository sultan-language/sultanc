[العربية](../../ar/book/ch18-00-calling-c.md) | **English**

# Calling C

A great deal of useful code is written in C: operating system interfaces, compression, databases,
graphics. SultanC can call it directly, in two ways:

- declare a C function yourself, with `extern`, and link the library that defines it;
- import a C header, or a whole C source file, and let the compiler read the declarations from it.

## Declaring a C function

An `extern def` declares a function that is defined outside SultanC: its name, its parameters and its
return type, with no body. Here is `labs`, from the C standard library, which returns the absolute value
of a `long`:

```sultan ignore
import std.io.stdio.println;
import std.string.number;

extern def labs(value: i64): i64;

def main(): int {
    let distance: i64 = labs(-1234);
    println(int_to_text(distance as int));
    return 0;
}
```

The declaration must match the C function exactly: a C `long` is 64 bits on 64-bit Linux and macOS, so
it is an `i64` here. The compiler cannot check this against the C library; a wrong declaration is a bug
that only shows when the program runs.

The C library has to be linked into the program. `-l c` links `libc`; `-l NAME` links `libNAME`, and
`-L FOLDER` adds a folder to search for it:

```console
$ sultanc main.sn -o distance -l c
$ ./distance
1234
```

Without `-l c`, the link fails, because nothing defines `labs`:

```text
error[SULTANC-LINK-UNDEFINED-SYMBOL]: a symbol used by the program is not defined in any linked input — The undefined symbol is `labs`. The ELF link refers to an external symbol that no input defines.
```

`sultanc run` needs no `-l`: the interpreter finds C library functions while the program runs.

## Importing C code

Writing every declaration by hand is slow, and each one can be wrong. Instead, SultanC can import C
directly. `import "file.h";` reads a C header and turns its declarations into a SultanC module.
`import "file.c";` does more: it also compiles the C code, as part of the program, with SultanC's own C
frontend. No C compiler is needed, on any target.

Here is a small C file beside the program:

<sub>Filename: geometry.c</sub>

```c file=geometry.c
#include <stdint.h>

int64_t rectangle_area(int64_t width, int64_t height) {
    return width * height;
}

int count_vowels(const char *text) {
    int count = 0;
    for (; *text; text++) {
        switch (*text) {
        case 'a': case 'e': case 'i': case 'o': case 'u':
            count++;
        }
    }
    return count;
}
```

And the program that uses it:

<sub>Filename: main.sn</sub>

```sultan
import "geometry.c";
import std.io.stdio.println;
import std.string.number;
import std.ffi.c_str;

def main(): int {
    println(int_to_text(rectangle_area(6, 7) as int));
    let word: vector u8 = nul_terminated_bytes_from_text("banana");
    println(int_to_text(count_vowels(&word[0]) as int));
    return 0;
}
```

```text
42
3
```

Compile it as any other program; the compiler finds `geometry.c` beside `main.sn`:

```console
$ sultanc main.sn -o shapes
```

A program that compiles C is linked with the C library, and with the parts of it kept in libraries of their own
that the program uses, such as the math library, so C code that calls `sqrt` or starts a thread needs no `-l`.

## Bringing a whole C library

A larger C library expects some macros to be defined and some folders to be searched for its headers. Put them in a C
file named `jisr.h` in the library's folder; the compiler reads it before each of the library's files:

<sub>Filename: shapes/jisr.h</sub>

```c
#define SHAPES_USE_FLOAT 1
#pragma jisr include "include"
```

Nothing else changes: the program still says `import "shapes/source/area.c";`. Another C library beside it has its own
`jisr.h`, or none, and never sees this one.

## Naming the library with the import

A header declares a library's functions; the library itself still has to be linked. Instead of adding
`-l z` to every command that builds the program, the import can say which libraries it needs, with a
*link clause*:

```sultan ignore
import "zlib.h" link "z";

def main(): int {
    let version: *u8 = zlibVersion();
    return 0;
}
```

`link "z"` links `libz`, exactly as `-l z` would, into every program that imports `zlib.h` this way, and
`sultanc run` loads it. A clause can name several libraries, `link "z", "m"`, and each is linked once even
when several imports name it. In Arabic the clause is `اربط`: `استورد "zlib.h" اربط "z";`.

## How C types arrive

Each C type becomes the SultanC type of the same size: `int` is `i32`, `int64_t` is `i64`, `double` is
`f64`. A pointer to `const char` is `*u8`, a pointer to a byte that the function only reads; without
`const` it is `*mutable u8`. A C struct whose layout SultanC can express becomes a record; others, and
structs that are only declared, become *opaque* types, used only through pointers.

A C string is a pointer to bytes ending in a zero byte. `nul_terminated_bytes_from_text`, from
`std.string.from_bytes`, makes such bytes from a `string`, and `&word[0]` points at the first of them.

Some C declarations have no SultanC form: those that use `long double`, and function-like macros other than those
that only call a C function. They are left out of the module, and the compiler says so with a warning
that names each one. A macro whose body is one call of a C function, with each of its parameters passed
as a whole argument, becomes a function with the callee's parameter types: zlib's
`deflateInit(strm, level)` is called like any other function. The `static inline` functions a header
defines are compiled with the import and called the same way. Importing a large system header,
such as `stdlib.h`, shows several of these warnings; the declarations you use are still there.

## Raw pointers and `unsafe`

A C function can return a raw pointer, `*T`. Reading the memory a raw pointer points at is something the
compiler cannot check, so it must be written inside an `unsafe` block:

```sultan fail
def main(): int {
    let values: vector u8 = [1 as u8, 2 as u8];
    let pointer: *u8 = &values[0];
    let first: u8 = *pointer;
    return first as int;
}
```

```text
error[SULTANC-SAFETY-UNSAFE-OPERATION]: operation requires an explicit unsafe scope
  --> main.sn:4:21..4:29
   |
 4 |     let first: u8 = *pointer;
   |                     ^^^^^^^^
   |
```

```sultan
def main(): int {
    let values: vector u8 = [1 as u8, 2 as u8];
    let pointer: *u8 = &values[0];
    let first: mutable u8 = 0;
    unsafe {
        first := *pointer;
    }
    return first as int;
}
```

`unsafe` does not turn the checks off for the rest of the program. It marks the few lines where you, not
the compiler, are responsible for the memory being valid, so that a reader, or a reviewer, knows where to
look. Keep `unsafe` blocks small, and wrap them in functions with safe parameters, as the standard
library does for its own system calls.

[Jisr](../internals/jisr.md), in the internals documentation, describes how C declarations are
translated, and everything compiled C code may contain.
