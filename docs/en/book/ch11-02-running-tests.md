[العربية](../../ar/book/ch11-02-running-tests.md) | **English**

# Controlling How Tests Are Run

## Each test runs alone

`sultanc test` runs every test in a process of its own. A test that crashes, loops forever or ends the
program early cannot affect the others, and the order in which tests run does not change their results.

## Limiting the time of a test

A test may run for 300 seconds. One that is still running then is ended and fails, what it printed so far
is shown, and the tests after it run as usual. `--timeout=SECONDS` sets another limit, and `--timeout=0`
sets none:

```console
$ sultanc test server.sn --timeout=20
```

```text
FAIL waits_for_an_answer: ran longer than 20 seconds
```

A test that runs for 60 seconds is announced with `SLOW` and its name, so you know which one the run is
waiting for. In a package, pass the option after `--`: `supax test -- --timeout=20`.

## Running some of the tests

When you work on one part of a program, you may want to run only its tests. `--filter=TEXT` runs only
the tests whose names contain `TEXT`; the report counts the others as *filtered out*:

```console
$ sultanc test calc.sn --filter=zero
```

```text
PASS adding_zero_changes_nothing

test result: ok. passed: 1; failed: 0; filtered out: 1
```

`--list` prints the names of the tests without running them:

```console
$ sultanc test --list calc.sn
adding_works
adding_zero_changes_nothing
```

## Debugging one test

To step through one test in a debugger, build the test program without running it. `--no-run` with
`-o PATH` writes the program to `PATH`, runs nothing, and prints one line per test it kept: the test's
index, a space and its name. `PATH INDEX` then runs that test alone and exits with its status (0 when it
passes), so the debugger starts the program with the index as its only argument. `--test=NAME` keeps
exactly one test, and `-O0` builds unoptimized code whose variables the debugger can read, as an
ordinary `-O0` build does:

```console
$ sultanc test calc.sn --test=adding_works -O0 -o build/calc-test --no-run
0 adding_works
$ build/calc-test 0; echo $?
0
```

The lines are the same in every language, for editors and tools to read; the index is the test's
position in the order `--list` prints the kept tests, counted from 0. `-o` without `--no-run`, and
`--no-run` without `-o`, are `SULTANC-CLI-CONFLICTING-MODES`, as is `--no-run` with `--list`,
`--interpret` or `--test-index`. With `--target` for another platform the program is written as well,
for a debugger on that platform.

## Tests in a package

In a package, `supax test` runs all the package's tests: those of the library, of every program, and of
every file in the `tests` folder. It accepts the same choices:

| Command | Runs |
| --- | --- |
| `supax test` | every test of the package |
| `supax test TEXT` | the tests whose names contain `TEXT` |
| `supax test --lib` | only the library's tests |
| `supax test --bin NAME` | only the tests of the program `NAME` |
| `supax test --test NAME` | only the tests in `tests/NAME.sn` |
| `supax test --list` | lists the tests without running them |
| `supax test --no-fail-fast` | goes on after a file whose tests failed |

The next section shows a package with tests in all these places.
