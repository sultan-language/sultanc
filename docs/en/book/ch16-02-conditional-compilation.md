[العربية](../../ar/book/ch16-02-conditional-compilation.md) | **English**

# Conditional Compilation

A program sometimes needs different code on different systems: another system call on Windows, a wider
buffer on a 64-bit machine, a check that only a debug build should pay for. *Conditional compilation* keeps
all of that in one source and lets the compiler keep only the parts that apply to the build at hand.

## `@@cfg`

```sultan
@@cfg(target_os = "linux")
def system_name(): string { return "Linux"; }

@@cfg(not(target_os = "linux"))
def system_name(): string { return "another system"; }
```

`@@cfg(...)` takes a *predicate*, a question about the build. When the answer is no, the declaration is
removed before the compiler looks at its names, so the two `system_name` functions never meet: each build
keeps one. The removed code still has to be well-formed syntax, but its names and types are never checked.

A predicate is an *option* such as `unix` or `target_os = "linux"`, or a combination with `all(...)`,
`any(...)` and `not(...)`. In Arabic they are `كل`, `أي` and `ليس`:

```sultan
@@cfg(all(unix, target_pointer_width = "64"))
def big_pages(): bool { return true; }
```

The target sets most options (`target_os`, `target_arch`, `target_pointer_width` and others); the
[reference](../reference/conditional-compilation.md) lists them all. Two more come from the build:
`debug_assertions` is set when the build is not optimized, and `test` in a `sultanc test` build.

## Smaller than a declaration

`@@cfg` also goes on a field, an enum constructor, a method, a statement, an element of a vector or a call,
and a match arm:

```sultan
import std.io.stdio.println;

struct stats {
    count: int,
    @@cfg(debug_assertions)
    checks: int
}

def main(): int {
    let parts: vector int = [1, @@cfg(unix) 2, 3];
    @@cfg(test)
    println("test build");
    return length(parts) as int;
}
```

## `cfg!`

When both versions should type-check, `cfg!(...)` gives the predicate's value as a `bool` instead of
removing code:

```sultan
import std.io.stdio.println;

def main(): int {
    if (cfg!(debug_assertions)) { println("debug build"); };
    return 0;
}
```

## `cfg_select!`

To pick one of several versions, `cfg_select!` takes the first arm whose predicate holds, and `_` takes
the rest:

```sultan
cfg_select! {
    target_os = "linux" -> { def page_size(): int { return 4096; } }
    _ -> { def page_size(): int { return 16384; } }
}

def main(): int { return page_size() / 4096; }
```

If no arm holds and there is no `_`, the compiler says so.

## Your own options

`--cfg` sets an option from the command line, and `--check-cfg` declares the names your code may use:

```sh
sultanc run --cfg 'feature="fast"' --check-cfg 'cfg(feature, values("fast"))' main.sn
```

```sultan
@@cfg(feature = "fast")
def speed(): int { return 2; }

@@cfg(not(feature = "fast"))
def speed(): int { return 1; }
```

A name the compilation does not expect, such as a misspelled `target_os = "linx"` or a feature nobody
declared, is warned of: its predicate is simply false, which is easy to miss otherwise. Supax passes a
package's enabled features with `--cfg 'feature="..."'` and declares the rest with `--check-cfg`.

`@@cfg_attr(predicate, attributes...)` adds attributes only when the predicate holds, for example
`@@cfg_attr(not(debug_assertions), inline(always))`.

## Summary

- `@@cfg(predicate)` removes what it is written on when the predicate is false, before names are resolved.
- Predicates are options combined with `all`, `any` and `not`.
- `cfg!(predicate)` is the predicate's value; `@@cfg_attr` adds attributes conditionally.
- `cfg_select!` keeps the first arm whose predicate holds.
- `--cfg` and `--check-cfg` set and declare your own options; unexpected ones are warned of.

The [conditional compilation reference](../reference/conditional-compilation.md) has the full rules.
