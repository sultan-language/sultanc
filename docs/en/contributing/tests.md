[العربية](../../ar/contributing/tests.md) | **English**

# Tests

SultanC's qualification harness is written in SultanC and lives in `tests/runner/`. It discovers test
programs under `tests/ar/` and `tests/en/`, runs them against a built compiler, and adds structural,
robustness, object-format and system checks of its own. This page explains how to run the suites, what
the runner's test directives mean, and how to add a test. Scripts in other languages and TSV manifests
are not part of the harness; the shell scripts in `tools/tests/` are entry points and
interpreter-specific checks.

## Running the tests

Build the compiler first (`./build.sh`, see the [contributor guide](README.md)), then run everything
from the repository root.

```sh
bash tools/tests/ci_run.sh              # runner + iSpeak suite, as CI runs them
```

`tools/tests/ci_run.sh` builds `tests/runner/main.sn` with the compiler under test, runs it, runs the
iSpeak suite (`tools/tests/ispeak_test.sh`), and writes `build/tests-result.json`:

```json
{"executed": 0, "passed": 0, "failed": 0, "skipped": 0, "compile_only": 0,
 "target": "x86_64-linux", "errors": [],
 "suites": {"runner": {}, "ispeak": {}}}
```

The counts mean:

| Field | Meaning |
|---|---|
| `executed` | tests that ran, everything except skipped; `passed + failed + compile_only` |
| `passed` | executed tests that passed and were checked at run time where they have a run step |
| `compile_only` | run tests that were only compiled because the target is not the host; neither passed nor failed |
| `skipped` | tests not executed at all (wrong target, opt-in tests) |
| `errors` | one entry for each suite that did not build, exited non-zero, or left a missing or malformed summary |

`ci_run.sh` exits non-zero when any test fails, when a suite does not build or exits non-zero, and when
a summary is missing or malformed. A suite that cannot report counts as one more executed, failed test.

Environment variables:

| Variable | Effect |
|---|---|
| `SC` | compiler for `ci_run.sh` and `ispeak_test.sh` (default `./build/sultanc`, `build/sultanc.exe` on Windows) |
| `TARGET` | target of the suite; defaults to the host's target |
| `SULTANC_BIN` | compiler the runner tests (default `./build/sultanc`); `ci_run.sh` sets it from `SC` |
| `SULTANC_STAGE0_BIN` | a C Stage0 binary; enables the `// مرحلة0: نعم` comparison |
| `SULTANC_TEST_TIMEOUT` | time limit of each command the runner starts, in seconds (default 300; 0: none). A command past it is killed, its check fails, and `TIMEOUT` with its name is printed at once; the convergence self-builds get six times the limit. Windows waits without a limit |
| `SULTANC_CACHE` | the compilation cache of the runner's builds ([The compilation cache](../internals/compile-cache.md)); `off` runs every build uncached. The fixpoint, the RSS measurements and the determinism check pass `--no-cache` themselves |
| `SULTANC_TEST_JOBS` | workers for the discovered tests (default: the available processors) |
| `SULTANC_TEST_PATHS` | test paths, separated by spaces: a folder under `tests/en/` and `tests/ar/`, or `library/std/fs` for `library/std/tests/<lang>/fs` (`*` at the end: every directory starting so), and `runner` for the runner's own suites: run only those ([Modules](#modules)) |
| `SULTANC_TEST_MODE` | `compiled` or `interp`: run the tests only built as executables, or only their run and differential tests under `sultanc run` ([Modules](#modules)); unset or empty runs both. Another value is an error |
| `SULTANC_TEST_PART` | `1`, `2` or `3`: run one part of the suite, split by area ([Modules](#modules)); unset or empty runs all of it. Another value is an error |
| `SULTANC_TEST_ISPEAK` | `skip` leaves the iSpeak suite out (`tools/tests/ci_run.sh`; a pull request whose changes reach no iSpeak area); unset or empty runs it. Another value is an error |
| `SULTANC_TEST_BACKEND` | `native` or `llvm`: build the discovered tests with that backend (`--backend=` on each of their builds and object builds); unset or empty leaves the compiler's choice for the target, the Native backend wherever it has one ([Modules](#modules)). Another value is an error |
| `SULTANC_TEST_STAGE2_BACKEND` | the backend that generated the compiler under test (`native` or `llvm`); the fixpoint check builds S3 with it (always at `-O2`, as every build of the compiler) |
| `SULTANC_C_PACKAGES` | the folder of the packages of C files ([Jisr](../internals/jisr.md#the-packages-of-c-files)): the processor headers, and the C library of every target other than the host's. `ci_run.sh` fetches them (`tools/tests/c_packages.sh`, at the commits of `c_packages.lock`) when it is unset. Without it and `SULTANC_C_SYSROOT`, the runner skips the tests that import C and are not for the host |

On Windows the runner starts each command itself, without a shell: std's `Command` sets its environment, folder and standard input and captures both outputs. A few system checks still use `SULTANC_TEST_SH`.

The discovered tests run on `SULTANC_TEST_JOBS` workers. An English test and its Arabic twin are one
unit of work, run by one worker, since the pair step reads the twin. A test that imports the network,
clocks, threads, processes, the file system, the environment or `std.os` runs alone after the others,
so no two of them share a port or a temporary path, and timing assertions run on an idle machine. Each
test's `PASS`/`FAIL` line is printed when it finishes, so the order of the log follows the schedule;
the summary is counted in discovery order.

The runner alone, and the iSpeak suite alone:

```sh
./build/sultanc tests/runner/main.sn -o build/sultan-tests && ./build/sultan-tests
bash tools/tests/ispeak_test.sh [path-filter]       # SC=, TARGET= to change compiler and target
```

The runner prints a summary as its last line. `ناجح` includes the compile-only tests, which
`ci_run.sh` reports separately.

```text
اختبارات SultanC: الكلي=N ناجح=P فاشل=F متجاوز=S تجميع-فقط=C
```

The runner writes its scratch files under `build/tests-sultanc/`. `tests/` may contain only the
directories `ar`, `en` and `runner`; the runner fails on anything else.

## Test layout

Test cases are discovered recursively from `tests/ar/**` and `tests/en/**`, and from the same two folders
of the library's test packages: `library/coretests/tests/`, `library/alloctests/tests/` and `library/std/tests/`
(what a test checks decides the package: `core`, `alloc` or `std`). The directories
`tests/ar/ispeak` and `tests/en/ispeak` belong to `tools/tests/ispeak_test.sh`, because their benchmark
loops are too long for the interpreter path; a directory named `ispeak` anywhere else is an ordinary
test directory. Categories sit below each language root (`language`, `runtime`, `frontend`,
`codegen`, `diagnostics`, `programs`, `torture` and others). Each `.sn` file describes itself in header
comments.

### Directives

A directive is a line `// <name>: <value>` and the runner finds it anywhere in the file, though by
convention the directives open the file. `// اختبار:` makes a file a test; files without it are helpers
or modules of other tests.

| Directive | Meaning |
|---|---|
| `// اختبار: قبول` | accept: `check` must succeed |
| `// اختبار: رفض` | reject: `check` must fail |
| `// اختبار: رفض-بناء` | reject the build: `check` must succeed, and the build for each target must fail with the code `تشخيص` names, at the line `سطر` names |
| `// اختبار: تشغيل` | run: build, run on the host, compare |
| `// اختبار: تفاضلي` | differential: a run test whose interpreted run must also agree with the native one |
| `// اختبار: تفاعلي` | interactive: the file is the standard input of an interactive session (`sultanc repl`) |
| `// اختبار: تنسيق` | format: the file is an input of `sultanc fmt` |
| `// أهداف: arm64-darwin,x86_64-linux` | targets the test is built for; the runner knows these two |
| `// خروج: N` | expected exit status (default 0; 1 for a reject test) |
| `// تشخيص: SULTANC-…` | expected diagnostic code of a reject test, or the warning an accept test must report; on a format test, the code with which the formatter must refuse the input |
| `// تنسيق-متوقع: <file>` | a format test's expected output, stored in that file beside the test; without it the input must already be formatted |
| `// خرج-تشخيص-عربي: <file>`, `// خرج-تشخيص-إنجليزي: <file>` | the exact human output of `check --lang ar\|en --color never`, stored in that file beside the test |
| `// خرج-قياسي: <text>`, `// خطأ-قياسي: <text>` | expected standard output or error of the run; `<فارغ>` means empty |
| `// خرج-قياسي-ملف: <file>`, `// خطأ-قياسي-ملف: <file>` | the exact standard output or error of the run, stored in a file beside the test |
| `// بيئة: NAME=value` | environment assignments for the test program's runs, native and interpreted, and for the compiler; several are separated by spaces (`NAME=value OTHER=value`) |
| `// ربط: c,m` | libraries the test's executable and its interpretation link (`-l c -l m`): SultanC links no C library on its own, so a test that calls one through a C import names it |
| `// تحسين: -O2` | the `-O` level of the test's builds and interpretations; without it they take the compiler's default, which optimizes nothing (`-O0`). A test of what the MSIR optimization pipeline rewrites names the level it needs |
| `// رسم-الحزم: <file>` | a package graph beside the test (`--package-graph`) given to every compiler command the test runs, so the test can import other packages; the pair step gives the Arabic twin the same file under `tests/ar/`. `tests/*/language/traits/packages` holds an example. A test that imports the compiler's modules (`compiler.…`) and names none has `build/packages/package-graph.toml`, the compiler's |
| `// تكوين: --cfg feature="x"` | configuration options (`--cfg`, `--check-cfg`), separated by spaces, given to every compiler command the test runs; the pair step builds the twin with the twin's own header, so each names its options in its own language. See the conditional compilation reference |
| `// مهلة: N` | the test's own limit in seconds for its program's run and its interpretations, when longer than `SULTANC_TEST_TIMEOUT` (300 by default): for a test slow by design, such as one that runs the compiler's analysis many times in the interpreter |
| `// تفاضلي: نعم` | on a differential test, also compare standard error between native and interpreted runs |
| `// نظير: tests/ar/…` | the Arabic or English counterpart of the test |
| `// مرحلة0: نعم` | the C Stage0 must agree with the compiler under test |

### What each kind checks

An accept test runs `check` on the file and expects the exit status to be `خروج`. It also looks for
the warning named by `تشخيص`, compares `خرج-قياسي` and `خطأ-قياسي` (so `// خطأ-قياسي: <فارغ>` states
that `check` reports nothing), and compares the per-language diagnostic files. When it lists targets,
it also compiles an object for each listed target.

A reject test expects `check` to fail with the status in `خروج` (1 by default), to print the code named
by `تشخيص`, and to match the per-language diagnostic files when it names them. The runner treats any
internal compiler failure code in the output as a failure of the test.

A run test compiles an object for each listed target, or for both known targets when it lists none. It
then builds an executable for the host and runs it, comparing the exit status and any expected output.
If the targets exclude the host, the test is only compiled, and the summary reports it as compile-only.

A differential test does everything a run test does and also runs the same source through the
interpreter (`sultanc interpret`). The status must equal the expected status and the native status, and
standard output must be identical. With `// تفاضلي: نعم`, standard error must be identical too. These
tests are the CI subset of the interpreter-versus-native comparison; the full sweep is
`tools/tests/interp_sweep.sh` ([Interpreter](../internals/interpreter.md)).

An interactive test gives the whole file, its header included, as standard input to
`sultanc --lang en|ar repl` (the language of its `tests/en/` or `tests/ar/` tree;
[Interactive sessions](../reference/command-line.md#interactive-sessions)). Standard input is a file, not a
terminal, so the session prints no prompts and shows only what its inputs print: the test compares the
exit status, the expected outputs, and the code named by `تشخيص`, which one of the session's diagnostics
must print on standard error. It does not compare the rest of standard error, which names the session's
temporary program. Prompts and line editing need a terminal and are not covered. An interactive pair is two
sessions, each checked on its own, and the interp mode leaves interactive tests out.

A format test gives the file, its header included, to `sultanc fmt` and compares the result with the
`تنسيق-متوقع` file byte for byte. It checks five things: standard input formatted to standard output gives
the expected text; the expected text formats to itself (idempotence); `fmt --check` exits with 1 and
`SULTANC-FMT-UNFORMATTED` for an input that differs from the expected text, with 0 for the expected text,
and writes nothing; `fmt <file>` rewrites a copy of the input to the expected text; and `check` reports the
same exit status and the same diagnostic codes for the input and for the formatted text, so formatting
changed no meaning. With `تشخيص`, the formatter must refuse the input instead: each route fails with that
code, prints nothing and leaves the file as it was. A format pair is two format tests, each checked on its
own, and the interp mode leaves format tests out. The cases are in `tests/{en,ar}/format/cases/`.

### Arabic and English pairs

SultanC has an Arabic and an English surface for the same language, so tests come in pairs: a file in
`tests/en/` and the same program in `tests/ar/`, each naming the other with `// نظير:`. The English
file of a passing pair is run by the runner together with its counterpart: both are built for the host
and run, and must produce the same status and output (the English file reuses its own run step's
executable). An accept pair is also compiled to objects for the known targets; a run or differential
twin already builds them in its own run step, and a differential twin is also interpreted there. A
pair of reject tests is two independent reject tests, each checked on its own. Keep both files in step
when one changes, and keep their relative paths the same. This is the English file of a pair; its
Arabic counterpart is `tests/ar/programs/sum.sn`:

```sultan
// اختبار: تشغيل
// خروج: 7
// خرج-قياسي: sum=7
// نظير: tests/ar/programs/sum.sn
import std.io.stdio.println;

def add(a: int, b: int): int {
    return a + b;
}

def main(): int {
    println("sum=7");
    return add(3, 4);
}
```

Tests that exist only in one language, such as ABI and layout checks, omit `نظير`.

### Stage0 agreement

The frozen C Stage0 compiles only the pinned commit's compiler ([Bootstrap](../internals/bootstrap.md)), so
compiler and std sources are no longer held to its language. A test that pins what Stage0 accepts or
rejects carries `// مرحلة0: نعم`. When `SULTANC_STAGE0_BIN` names a Stage0 binary, the runner also compiles the file
with it for the host target. An accept test must be accepted, and a reject test must be rejected with
the expected diagnostic code in the output. Without a Stage0 binary the check is skipped.

## Adding a test

1. Choose the category directory that owns the behavior and create the file under `tests/en/`. Give it
   a descriptive snake_case name.
2. Write the header. Use `رفض` with a `تشخيص` code for a diagnostic, `قبول` for a program that must
   type-check, and `تشغيل` or `تفاضلي` for behavior. List both targets (`arm64-darwin,x86_64-linux`) for
   portable behavior.
3. Create the Arabic counterpart under `tests/ar/` at the same relative path, and add the `نظير` line
   to both.
4. For a diagnostic test, add the `خرج-تشخيص-عربي` and `خرج-تشخيص-إنجليزي` files when the exact text
   matters. The `tests/*/diagnostics/e2e` directories hold examples.
5. Run the test with the runner (`bash tools/tests/ci_run.sh`), and check that it fails when the
   behavior it guards is broken.

A new directory under `tests/` is rejected; place new tests inside `ar` or `en`.

## Checks owned by the runner

Besides the discovered tests, the runner has its own suites (`tests/runner/suites/`):

- compiler architecture: source ownership, forbidden imports between compiler trees, and the layout of
  `tests/`;
- CLI behavior and diagnostic transport;
- malformed-source robustness, including structured mutations, deep nesting, and the allocator's traps
  on bad releases;
- ELF and Mach-O structural checks, relocations, determinism and Darwin code-signature verification;
- network qualification programs;
- resident-set-size regression checks and optional self-host convergence.

## Modules

After lint and the plan, CI splits into two roots: native (the compiler generated by SultanC's Native backend,
on every host) and llvm (the compiler generated through LLVM, on every host: linux-x86_64's built
by the llvm root, macos-arm64's on its own runner, the others cross-built by the root as a release builds
them). Each host is a job of its own (`.github/workflows/host.yml`): as soon as its compiler exists, it splits
into two roots, each of which first checks one program, then splits into the test modules:

- **Compiler** (`SULTANC_TEST_MODE=compiled`): the tests built as executables and run, with their checks,
  object builds and Arabic/English pairs; the runner's own suites (the `runner` module) and the iSpeak suite
  run here only;
- **Interpreter** (`SULTANC_TEST_MODE=interp`): the run and differential tests under `sultanc run`, with the status
  and outputs each expects.

The modules are the folders of `tests/` (`.github/ci/plan.py`, `TEST_MODULES`), `library` (the library's test
packages) and `runner` (compiled only): `codegen` (with `tests/ar/abi`),
`compiler`, `debugger`, `diagnostics`, `format`, `frontend`, `generated`, `ispeak`, `language`, `msir`,
`object`, `programs`, `runtime`, `stress`, `target` and `torture`. The
same folder in English and Arabic is one module, the same modules on every host and root; each module's
paths reach the runner through `SULTANC_TEST_PATHS`. A module is one CI job, with two exceptions: the
`compiler` module runs in shards of about equal time (`SHARDS`, measured per test in a nightly run), and on
macOS the small modules run a few to a job (`MACOS_GROUPS`), because GitHub runs at most five macOS jobs at
once. The plan fails when a test file is in no module or in two, or in no shard of a sharded module or in two.

On macOS a pull request and a push to `main` run only the selected modules that concern the platform
(`PLATFORM_MODULES`: codegen, object, target, runtime, debugger), in the Compiler root; the daily nightly
runs every module there in the Compiler root only; the weekly nightly and promotion (the full tier) run
every module in both roots on every host, and only the full tier qualifies a commit. The optional
expensive checks below run in CI on Linux hosts, and on macOS in the full tier only (the allocation reports need macOS).

A pull request and a push to `main` run only what their changes reach; the full tier (nightly, promotion) runs
the same pipelines and jobs, all of them. The pipelines: those of the components a changed path belongs to
(`COMPONENTS`: macOS, Windows, arm64, the LLVM provider, the build), and native linux-x86_64 for any other path.
The tests: the modules the paths reach, in the roots they reach (`TEST_TRIGGERS`): for example
`compiler/sultanc_const_eval/` reaches language, library, compiler and diagnostics in both roots,
`compiler/sultanc_interpreter/` every module in the Interpreter root only, `compiler/sultanc_codegen_native/` the
code-generation modules in the Compiler root only, and a test file its own module. An unknown change list, a
path no rule names, or shared infrastructure (the runner, the build driver, `bootstrap-wasm/`, MSIR lowering,
`library/core/`) runs every module in both roots; a change of CI definitions (`.github/`) builds without tests,
and documentation alone builds nothing.

Test programs are built by the backend the compiler picks for the target: the Native backend, on every CI
host, whichever backend generated the compiler under test. So the llvm root's own pipeline, on
linux-x86_64 where the compiler contains the LLVM backend, also builds tests through LLVM
(`SULTANC_TEST_BACKEND=llvm`), in its Compiler root, one job each: in the nightly and full tiers the
`language` module (`LLVM_TESTS`, the job `language-llvm`), and in a pull request or push to `main` that runs
that pipeline (an LLVM provider or build change) a smoke set of the features the provider lowers
(`LLVM_SMOKE`: `language/optimization`, `language/layout` and `library/std/thread_local`, the job
`llvm-smoke`). The other hosts and modules run no tests through LLVM; the iSpeak suite's LLVM columns and
a few runner suites build through LLVM wherever the compiler contains it, and the fixpoint builds the
compiler through it.

To run one module locally, give its paths and the branch:
`SULTANC_TEST_MODE=interp SULTANC_TEST_MODULE=library SULTANC_TEST_PATHS=library SULTANC_TEST_ISPEAK=skip bash tools/tests/ci_run.sh`.
Without `SULTANC_TEST_MODE` a test runs in both ways at once, as before. The module is in
`build/tests-result.json` (`module`), and the backend there as `backend`. `SULTANC_TEST_PART` (1, 2 or 3) still runs one of the three older parts
of the suite, split by area (`جزء_المسار`, `tests/runner/discovery.sn`); without it or test paths everything
runs.

## Timings

The runner measures the wall time of every discovered test, of each of its own suites and of its two
phases (the tests run among the workers, then those that share system resources, one at a time). It writes
them to `build/tests-sultanc/timings.tsv`, slowest first, one `ms<TAB>kind<TAB>name` a line, where kind is
`test-parallel`, `test-serial`, `suite` or `phase`, and prints the 20 slowest tests and every suite and phase
as `TIME` lines before its summary. `tools/tests/ci_run.sh` adds the wall time of its stages (`seconds` in
`build/tests-result.json`: the runner's build, the runner, the iSpeak suite), keeps the file as
`build/tests-ci/timings.tsv` (uploaded with the test logs) and puts the stages, suites, phases and the 25
slowest tests in the CI job summary. A test run in parallel overlaps others, so its time is its own, not
the time it adds to the run; the serial ones add theirs.

As it runs, the runner prints a progress line when each test starts and when it finishes: the time since
the run started, the count out of every test, the test, then its outcome and wall time
(`0:12:40 [558/923] library/coretests/tests/en/fmt/arabic.sn passed in 19.2 s`). `tools/tests/ci_run.sh` shows these
lines on the console as they come, so a long CI step shows which test is running; the whole output stays in
`build/tests-ci/runner.log`.

## Optional expensive checks

These are skipped unless the environment variable is set to `1`.

- `SULTANC_TEST_RSS`: peak resident set size of the same compiler source through `check` (frontend and
  MSIR verification), object emission and executable emission. The regression-gate samples are encoded
  in `tests/runner/suites/system.sn`.
- `SULTANC_TEST_ALLOCATIONS`: on macOS, exact high-water allocation reports through `malloc_history`
  and `vmmap`. Only system inspection tools are used; the orchestration, thresholds, parsing and
  reporting are SultanC code.
- `SULTANC_TEST_CONVERGENCE`: the self-host fixpoint: the compiler under test (S2) builds S3, S3 builds S4 when it differs from S2, and the last two must be equal byte for byte ([The fixpoint](../internals/bootstrap.md#the-fixpoint)).

## Other test tools

| Tool | Purpose |
|---|---|
| `tools/tests/ispeak_test.sh` | the iSpeak suite on one target; reads the same headers as the runner |
| `tools/tests/interp_sweep.sh` | builds and runs every example and run test natively and interpreted and compares them |
| `tools/tests/interp_ffi_check.sh` | the interpreter's dynamic C function bridge, natively, under wine and by import audit |
| `tools/tests/mac_interp_check.sh` | library tests that meet host memory, natively and interpreted, on macOS |
| `tools/tests/freebsd_examples.sh` | the x86_64 examples through a ptrace system-call translator on Linux |
| `tools/tests/wine_windows.sh` | cross-builds the Windows x86_64 compiler and runs it under Wine on Linux (`smoke`: `run`, the machine engine, runtime-check reports, `test` and `test --interpret`, iSpeak output; `tests`: the whole test runner, as the Windows CI runs it) |

## See also

- [Contributor guide](README.md)
- [Examples](examples.md)
- [Interpreter](../internals/interpreter.md)
- [iSpeak](../internals/ispeak/README.md)
- [Bootstrap](../internals/bootstrap.md)
