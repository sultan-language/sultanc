[العربية](../../ar/book/ch09-01-unrecoverable-errors.md) | **English**

# Unrecoverable Errors with `panic`

Sometimes a program reaches a state that should be impossible. When that happens, the honest thing is to
stop, and say where and why.

## `panic`

`panic(message)`, from `std.panic.panic_info`, stops the program with a message:

```sultan exit=1
import std.io.stdio.println;
import std.panicking;

def main(): int {
    println("starting");
    panic("the configuration is missing");
    println("this line never runs");
    return 0;
}
```

The program prints what it printed before the panic on standard output:

```text
starting
```

and the reason on *standard error*, the separate output for problems, then exits with status 1:

```text stderr
error[SULTANC-RUNTIME-PROGRAM-STOPPED]: the program stopped
the configuration is missing
note: run with `SULTANC_BACKTRACE=1` environment variable to display a backtrace
```

The first line is written by the standard library, in the language of the environment the program runs
in. The second is your message. The third tells you how to see where the program was; the section on
backtraces below shows it. Because it goes to standard error, a user who redirects the program's
output to a file still sees it.

## Assertions

`assert(condition)`, from `std.panicking`, stops the program when a condition is false.
`assert_with_message(condition, &message)` does the same with your explanation. An assertion states
something that must be true, and checks it every time the program runs:

```sultan
import std.io.stdio.println;
import std.panicking;

def factorial(n: int): int {
    if (n <= 1) {
        return 1;
    };
    return n * factorial(n - 1);
}

def main(): int {
    assert(factorial(5) == 120);
    let message: string = "factorial(6) must be 720";
    assert_with_message(factorial(6) == 720, &message);
    println("all checks passed");
    return 0;
}
```

```text
all checks passed
```

When one fails, the program stops and says where:

```sultan exit=1
import std.panicking;

def main(): int {
    let balance: int = -5;
    assert(balance >= 0);
    return 0;
}
```

```text stderr
error[SULTANC-RUNTIME-PROGRAM-STOPPED]: the program stopped — An assertion failed.
  --> main.sn:5:5
note: run with `SULTANC_BACKTRACE=1` environment variable to display a backtrace
```

`main.sn:5:5` is the file, line and column of the failed assertion.

## Stops you did not write

You met a third kind in chapter 3: integer overflow, division by zero, and a position past the end of a
vector stop the program too. These are checks the language makes on every such operation, because
continuing with a wrong number or with memory that is not yours is never right. They stop the program
the way `panic` does, with a message that says what went wrong and where:

```sultan exit=1
import std.io.stdio.println;
import std.string.number;

def average(total: int, count: int): int {
    return total / count;
}

def main(): int {
    println(int_to_text(average(10, 0)));
    return 0;
}
```

```text stderr
error[SULTANC-RUNTIME-PROGRAM-STOPPED]: the program stopped
division by zero at main.sn:5:12
note: run with `SULTANC_BACKTRACE=1` environment variable to display a backtrace
```

`main.sn:5:12` is where `total / count` starts. An overflow reads `integer overflow at …`, and a
position past the end `index 5 out of range for length 3 at …`.

## Backtraces

A message and a place say what went wrong. When the place is deep inside a helper, you also want to know
how the program got there. Run it again with the environment variable `SULTANC_BACKTRACE` set to `1`:

```sultan exit=1
import std.panicking;

def check_port(port: int): int {
    if (port > 65535) {
        panic("the port does not fit in 16 bits");
    };
    return port;
}

def main(): int {
    return check_port(70000) - 70000;
}
```

```console
$ SULTANC_BACKTRACE=1 ./server
error[SULTANC-RUNTIME-PROGRAM-STOPPED]: the program stopped
the port does not fit in 16 bits
stack backtrace:
   0: check_port
              at main.sn:5:9
   1: main
              at main.sn:11:5
```

This is a *backtrace*: the functions that were running, the innermost first, each with the place it had
reached. Frame 0 is where the program stopped; frame 1 is the call that led to it. Read it from the top
until you reach code you wrote. With `SULTANC_BACKTRACE=full` the list also shows the standard library's
own frames, the ones that print the report.

The backtrace comes from the debug information the compiler writes into the program, so it names your
functions even in an optimized build: a function the optimizer copied into its caller still has its own
frame. [Errors](../reference/errors.md#backtraces) lists where backtraces are available.

