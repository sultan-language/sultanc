[العربية](../../ar/book/ch03-04-comments.md) | **English**

# Comments

A comment is a note for the people who read the code. The compiler ignores it.

A comment starts with `//` and runs to the end of the line:

```sultan
import std.io.stdio.println;

// Prints the opening hours of the shop.
def main(): int {
    println("Open from 9 to 5"); // weekdays only
    return 0;
}
```

```text
Open from 9 to 5
```

A comment can stand on its own line, usually above the code it explains, or after code on the same
line. A comment longer than one line is several lines that each start with `//`:

```sultan ignore
// The tax is computed on the price after the discount,
// as the law of the country of sale requires.
```

A good comment says *why* the code is written as it is: the reason for a choice, the rule it follows,
the case it guards against. What the code does, the code itself should say, through clear names.

## Documentation comments

A comment that starts with `///` is written for the people who *use* a declaration, not for those who read its
code. It stands above the declaration, and `//!` at the top of a file does the same for the whole module:

```sultan
//! Prices in the shop.

/// The price after a discount of `percent`.
///
/// `discounted(200, 25)` is 150.
def discounted(price: int, percent: int): int {
    return price - price * percent / 100;
}

def main(): int { return discounted(200, 25) - 150; }
```

`sultanc doc src/` writes them as pages you read in a browser, one for each declaration. The reference describes
[the marks they may contain and the command](../reference/documentation.md).

SultanC has only line comments. There is no form that starts and ends inside a line.
