#!/usr/bin/env python3
"""Plans one CI run: which routes, hosts and test modules run for this trigger.

The tiers (.github/workflows/ci.yml):

  docs     only documentation changed: the docs check, no compiler build
  pr       pull request: the native route on linux-x86_64 (one build with
           the previous compiler: the cached compiler of the base commit,
           else Stage1 from the seed), plus the hosts and the LLVM route of
           the components the change touches (COMPONENTS); only the test
           modules the changes reach (TEST_TRIGGERS; every module when
           unsure); no fixpoint
  main     push to main: planned as a pull request; the compiler is cached
           for the next push and the pull requests based on this commit
  full     nightly, qualification (promote.yml, beta.yml), manual dispatch
           with scope=full: both routes from the seed on every host each
           supports, every test module, the fixpoints, the seed check, the
           cross-target compilers and their runs

Two routes build the compiler from the seed:

  native   the compiler with the Native backend. A host with a Native
           backend builds it and runs the tests; any other host builds
           Stage1, which only builds
  llvm     the LLVM-enabled compiler, on every host whose CI script builds
           one (HOSTS, "llvm"); it runs the tests there. linux-x86_64's
           also builds the cross-target compilers, which run on their hosts

Each host of a route is its own pipeline (.github/workflows/host.yml, called
once per host): its build, then at once its test modules, its fixpoint and
its cross-target compilers, so no host waits for another.

The tests are split by the module of the compiler they test (TEST_MODULES),
the same split on every host and route: each module is one job running the
tests under its paths (SULTANC_TEST_PATHS, tests/runner/common.sn). A pull
request and a push to main run only the modules its changes reach. Every test
file belongs to exactly one module: the plan fails on one that belongs to
none or to two, so a new test area is never left out unnoticed.

Every host is defined once (HOSTS); a tier only selects from them, so a tier
never changes what a selected job does.

Environment:
  EVENT          github.event_name of the run that started CI
  SCOPE          the scope input: main | full (empty: from EVENT)
  CHANGED_FILES  a file holding the changed paths, one per line, or empty when
                 they are unknown (the run is then planned as if every
                 component changed, never as documentation-only)
  TESTS_ROOT     the checkout holding tests/ (default: the working directory)
  GITHUB_OUTPUT  where the outputs go (else stdout)
  GITHUB_STEP_SUMMARY  where the plan is described (else stdout)

Outputs (strings; matrices are JSON {"include": [...]}):
  tier, docs, native, native_matrix, llvm, llvm_matrix,
  expected (JSON list of the jobs that must succeed),
  expected_tests (JSON list of the test results the test jobs must upload)

Each matrix entry is one host's pipeline: the host's fields, the build mode
(build: from the previous compiler; seed: from the seed), its test modules
(`tests`, a JSON list of {module, paths, ispeak}), and whether it runs the
fixpoint, the seed check and the cross-target compilers (`cross_run`, a JSON
matrix of the hosts they run on).

Standard library only.
"""

import json
import os
import re
import sys

# Every CI host, once. native: the host has the SultanC Native backend, so the
# native route's compiler is built there and its tests run there. llvm: the
# host's CI script builds the LLVM-enabled compiler (linux.sh, macos.sh
# llvm-sdk and llvm-build). cross: the target of the compiler cross-built for
# a host without a Native backend (linux.sh cross).
HOSTS = {
    "linux-x86_64": {"runner": "ubuntu-24.04", "script": "linux", "native": True, "llvm": True,
                     "exe": "sultanc"},
    "linux-arm64": {"runner": "ubuntu-24.04-arm", "script": "linux", "native": False, "llvm": False,
                    "exe": "sultanc", "cross": "aarch64-linux-gnu"},
    "macos-arm64": {"runner": "macos-15", "script": "macos", "native": True, "llvm": True,
                    "exe": "sultanc"},
    "macos-x86_64": {"runner": "macos-15-intel", "script": "macos", "native": False, "llvm": False,
                     "exe": "sultanc", "cross": "x86_64-darwin"},
    "windows-x86_64": {"runner": "windows-2025", "script": "windows", "native": False, "llvm": False,
                       "exe": "sultanc.exe", "cross": "x86_64-windows-msvc"},
    "windows-arm64": {"runner": "windows-11-arm", "script": "windows", "native": False, "llvm": False,
                      "exe": "sultanc.exe", "cross": "aarch64-windows-msvc"},
}

# The LLVM-enabled compiler that builds the cross-target compilers.
CROSS_PRODUCER = "linux-x86_64"
# The LLVM-enabled compiler whose fixpoint also runs the seed check.
SEED_CHECK_HOST = "linux-x86_64"

# Paths that are documentation only.
DOCS = re.compile(r"^(docs/|LICENSE$)|\.md$")

# Components a pull request can touch, and the native-route hosts (native)
# or the LLVM-route hosts (llvm) each adds.
COMPONENTS = [
    ("macOS / Darwin / Mach-O",
     re.compile(r"(^|/)(macos|darwin|macho|mach_o|apple)([/_.]|$)|^\.github/ci/macos\.sh$"),
     {"native": ["macos-arm64", "macos-x86_64"]}),
    ("Windows / COFF / PE",
     re.compile(r"(^|/)(windows|win32|coff|pe|msvc)([/_.]|$)|^\.github/ci/windows\.ps1$"),
     {"native": ["windows-x86_64"]}),
    ("arm64 Linux / Windows",
     re.compile(r"(^|/)(aarch64|arm64)([/_.]|$)"),
     {"native": ["linux-arm64", "windows-arm64"]}),
    ("LLVM provider / build",
     re.compile(r"^compiler/backend/provider/llvm/|^build\.sh$|^tools/build/|^bootstrap-wasm/"
                r"|^\.github/ci/llvm\.lock$|^\.github/ci/linux\.sh$"),
     {"llvm": ["linux-x86_64"]}),
]

PR_NATIVE = ["linux-x86_64"]

# --- Test modules ------------------------------------------------------------
# One CI job per module, on every host that runs tests, the same on each: the
# tests under its paths, relative to tests/en/ and tests/ar/ (a directory and
# everything in it; `*` at the end: every directory starting so). `runner` is
# the runner's own suites. The iSpeak suite (tools/tests/ispeak_test.sh) runs
# in the ispeak module. Twins share a path, so they are always in one module.
TEST_MODULES = [
    ("language-core", ["language/calls", "language/closures", "language/methods", "language/patterns",
                       "language/propagation", "language/for_in", "language/numeric", "language/surface",
                       "language/stage0", "language/track_caller", "language/simd"]),
    ("language-types", ["language/traits", "language/generics", "language/dyn", "language/derive",
                        "language/opaque"]),
    ("comptime", ["language/comptime"]),
    ("ownership", ["language/ownership", "language/safety", "diagnostics/safety"]),
    ("threads", ["language/threads", "stdlib/thread"]),
    ("msir", ["msir", "language/optimization"]),
    ("codegen", ["codegen", "abi", "object", "target", "generated"]),
    ("frontend", ["frontend", "format"]),
    ("semantic", ["compiler/semantic", "diagnostics/semantic"]),
    ("diagnostics", ["diagnostics/e2e", "diagnostics/entry", "diagnostics/renamed", "diagnostics/surface",
                     "diagnostics/syntax",
                     "diagnostics/c_abi"]),
    ("tooling", ["compiler/tooling"]),
    ("c-interop", ["compiler/c_import*", "compiler/c_abi_callbacks", "compiler/link", "compiler/target"]),
    ("stdlib", ["stdlib/behavior", "stdlib/error", "stdlib/fmt", "stdlib/intrinsics"]),
    ("runtime", ["runtime", "programs", "debugger"]),
    ("torture", ["torture", "stress"]),
    ("ispeak", ["ispeak"]),
    ("runner", ["runner"]),
]
MODULE_NAMES = [name for name, _ in TEST_MODULES]
ALL = "all"

# Which modules a changed path reaches; the first rule that matches decides.
# A changed test reaches its own module. A path no rule names, an unknown or
# truncated change list, or shared infrastructure (ALL) runs every module; a
# change of CI definitions or documentation alone runs none (the build and
# its smoke run only). Every module runs in every full-tier run.
TEST_TRIGGERS = [
    # CI definitions change no compiler behaviour: the build and smoke run of
    # the change check them; the tests run in the next full run.
    (re.compile(r"^\.github/"), []),
    (re.compile(r"^(tests/runner|tools/tests|tools/build|bootstrap-wasm|bootstrap)/|^build\.sh$"
                r"|^compiler/main\.sn$|^compiler/(source|interpreter)/|^library/core/"), ALL),
    (re.compile(r"^compiler/frontend/types/compile_time/"), ["comptime", "stdlib", "semantic", "diagnostics"]),
    (re.compile(r"^compiler/frontend/(tooling_|incremental_analysis|cancellation|suggestion_edits"
                r"|later_phase_facts)"), ["tooling"]),
    (re.compile(r"^compiler/frontend/(lexer|parser|ast|former_syntax|identifier_identity)"),
     ["frontend", "language-core", "language-types", "diagnostics", "tooling"]),
    (re.compile(r"^compiler/frontend/(memory/|ownership_errors)"), ["ownership", "diagnostics"]),
    (re.compile(r"^compiler/frontend/"),
     ["frontend", "language-core", "language-types", "comptime", "ownership", "threads", "semantic",
      "diagnostics", "tooling", "stdlib"]),
    (re.compile(r"^compiler/format/"), ["frontend", "tooling"]),
    (re.compile(r"^compiler/(diagnostics|ispeak)/"), ["diagnostics", "semantic", "ispeak"]),
    (re.compile(r"^compiler/ssf/"), ["ownership", "msir", "runtime"]),
    (re.compile(r"^compiler/msir/(transformations|passes|analysis)/"),
     ["msir", "codegen", "language-core", "runtime", "torture"]),
    (re.compile(r"^compiler/msir/"), ALL),
    (re.compile(r"^compiler/backend/(architectures|codegen|abi|layout)/"),
     ["codegen", "msir", "language-core", "c-interop", "runtime", "torture"]),
    (re.compile(r"^compiler/backend/|^compiler/link/|^compiler/debuginfo/"),
     ["codegen", "c-interop", "runtime"]),
    (re.compile(r"^compiler/jisr/"), ["c-interop", "runtime"]),
    (re.compile(r"^compiler/runtime/"), ["runtime", "stdlib", "threads"]),
    (re.compile(r"^compiler/driver/"), ["runtime", "c-interop", "diagnostics", "tooling", "runner"]),
    (re.compile(r"^compiler/test_mode/|^compiler/version\.sn$|^compiler/Supax\.toml$"), ["runner"]),
    (re.compile(r"^library/std/os/"), ["stdlib", "runtime", "threads", "c-interop"]),
    (re.compile(r"^library/std/(thread|sync|async)/"), ["threads", "stdlib"]),
    (re.compile(r"^library/(std|alloc)/fmt/"), ["stdlib", "comptime"]),
    (re.compile(r"^library/"), ["stdlib", "runtime", "threads"]),
    (re.compile(r"^examples/"), ["runner", "runtime"]),
]


def path_matches(rel, prefix):
    """Whether a path relative to tests/<lang>/ is under a module path."""
    if prefix.endswith("*"):
        return rel.startswith(prefix[:-1])
    return rel.startswith(prefix + "/")


def modules_of_test(rel):
    return [name for name, paths in TEST_MODULES if any(path_matches(rel, p) for p in paths)]


def check_modules(root):
    """Every test file under tests/en and tests/ar in exactly one module:
    the problems, or an empty list."""
    problems = []
    for lang in ("en", "ar"):
        base = os.path.join(root, "tests", lang)
        if not os.path.isdir(base):
            problems.append(f"tests/{lang} is missing")
            continue
        for dirpath, _, files in os.walk(base):
            for f in files:
                if not f.endswith(".sn"):
                    continue
                rel = os.path.relpath(os.path.join(dirpath, f), base).replace(os.sep, "/")
                owners = modules_of_test(rel)
                if len(owners) != 1:
                    where = "no module" if not owners else "modules " + ", ".join(owners)
                    problems.append(f"tests/{lang}/{rel}: {where} (plan.py, TEST_MODULES)")
    return problems


def test_selection(changed):
    """The modules a change reaches: (modules, reason). Unknown changes run
    every module."""
    if changed is None:
        return list(MODULE_NAMES), "change list unknown: every module"
    selected = set()
    for path in changed:
        if DOCS.search(path):
            continue
        rule = None
        m = re.match(r"^tests/(en|ar)/(.+)$", path)
        if m:
            rule = modules_of_test(m.group(2)) or None
        else:
            for pattern, modules in TEST_TRIGGERS:
                if pattern.search(path):
                    rule = modules
                    break
        if rule is None or rule == ALL:
            why = "shared infrastructure" if rule == ALL else "no rule names it"
            return list(MODULE_NAMES), f"`{path}`: {why}: every module"
        selected.update(rule)
    if not selected:
        return [], "only CI definitions or documentation changed: no test module (the build and smoke run only)"
    return [n for n in MODULE_NAMES if n in selected], "selected by the changed paths"


def module_jobs(modules):
    """The test jobs of a host: one per module, as JSON."""
    paths = dict(TEST_MODULES)
    return json.dumps([{"module": name, "paths": " ".join(paths[name]),
                        "ispeak": "" if name == "ispeak" else "skip"} for name in modules])


def write(path_variable, text):
    path = os.environ.get(path_variable)
    if path:
        with open(path, "a", encoding="utf-8") as f:
            f.write(text)
    else:
        sys.stdout.write(text)


def read_changed():
    path = os.environ.get("CHANGED_FILES", "")
    if not path or not os.path.isfile(path):
        return None
    with open(path, encoding="utf-8") as f:
        files = [line.strip() for line in f if line.strip()]
    return files or None


def pipeline(route, name, mode, modules, full):
    """One host's pipeline in a route: its build, then its tests, fixpoint and
    cross-target compilers."""
    host = HOSTS[name]
    tests_here = host["native"] or route == "llvm"
    cross = full and route == "llvm" and name == CROSS_PRODUCER
    cross_run = [{"host": h, **HOSTS[h]} for h in HOSTS if HOSTS[h].get("cross")] if cross else []
    return {
        "host": name, "runner": host["runner"], "script": host["script"], "native": host["native"],
        "exe": host["exe"], "route": route, "mode": mode,
        "tests": module_jobs(modules if tests_here else []),
        "fixpoint": full and tests_here,
        "seed_check": full and route == "llvm" and name == SEED_CHECK_HOST,
        "cross": cross,
        "cross_run": json.dumps({"include": cross_run}),
        # The artifact this pipeline's later jobs take its compiler from.
        "upload": tests_here or cross,
    }


def main():
    event = os.environ.get("EVENT", "")
    scope = os.environ.get("SCOPE", "").strip()
    changed = read_changed()
    notes = []

    problems = check_modules(os.environ.get("TESTS_ROOT", "."))
    if problems:
        for p in problems:
            print(f"::error::{p}")
        print("plan.py: every test file must be in exactly one test module", file=sys.stderr)
        return 1

    if scope == "full" or event == "schedule":
        tier = "full"
    elif scope in ("main", "quick"):
        tier = "main"
    elif event == "pull_request":
        tier = "pr"
    else:
        tier = "main"

    docs_changed = True
    if tier != "full":
        if changed is None:
            notes.append("changed files unknown: planned as if every component changed")
        else:
            docs_changed = any(DOCS.search(f) for f in changed)
            if not any(not DOCS.search(f) for f in changed):
                tier = "docs"

    native_hosts, llvm_hosts = set(), set()
    touched = []
    full = tier == "full"
    if full:
        native_hosts = set(HOSTS)
        llvm_hosts = {h for h in HOSTS if HOSTS[h]["llvm"]}
        modules, selection_note = list(MODULE_NAMES), "every module"
    elif tier in ("main", "pr"):
        native_hosts = set(PR_NATIVE)
        for label, pattern, adds in COMPONENTS:
            if changed is None or any(pattern.search(f) for f in changed):
                touched.append(label)
                native_hosts.update(adds.get("native", []))
                llvm_hosts.update(adds.get("llvm", []))
        modules, selection_note = test_selection(changed)
    else:
        modules, selection_note = [], "documentation only"

    mode = "seed" if full else "build"
    native = {"include": [pipeline("native", h, mode, modules, full) for h in HOSTS if h in native_hosts]}
    llvm = {"include": [pipeline("llvm", h, mode, modules, full) for h in HOSTS if h in llvm_hosts]}

    # The result every planned test job uploads (host.yml): the gate fails
    # when one is missing, so a test job that did not run never reads as a
    # pass.
    expected_tests = [f"tests-{e['route']}-{e['host']}-{t['module']}"
                      for m in (native, llvm) for e in m["include"] for t in json.loads(e["tests"])]

    run_docs = tier in ("docs", "full") or docs_changed
    expected = ["plan", "lint"]
    if run_docs:
        expected.append("docs")
    if native["include"]:
        expected.append("native")
    if llvm["include"]:
        expected.append("llvm")

    outputs = {
        "tier": tier,
        "docs": json.dumps(run_docs),
        "native": json.dumps(bool(native["include"])),
        "native_matrix": json.dumps(native),
        "llvm": json.dumps(bool(llvm["include"])),
        "llvm_matrix": json.dumps(llvm),
        "expected": json.dumps(expected),
        "expected_tests": json.dumps(expected_tests),
    }
    write("GITHUB_OUTPUT", "".join(f"{k}={v}\n" for k, v in outputs.items()))

    def hosts(m):
        if not m["include"]:
            return "not run"
        out = []
        for e in m["include"]:
            what = "build, tests" if json.loads(e["tests"]) else "build (Stage1 only)" if not e["native"] and e["route"] == "native" else "build"
            extra = [x for x, on in (("fixpoint", e["fixpoint"]), ("seed check", e["seed_check"]),
                                      ("cross-target compilers", e["cross"])) if on]
            out.append(f"{e['host']} ({', '.join([what] + extra)})")
        return "; ".join(out)

    labels = {
        "pr": "PR check: selected test modules, not the full suite; not a qualification",
        "main": "Main check: selected test modules, not the full suite; not a qualification",
        "full": "Qualification run: every route, host and test module",
        "docs": "Documentation check only",
    }
    lines = [
        f"## CI plan: {tier}",
        "",
        f"**{labels.get(tier, tier)}**",
        "",
        f"- trigger: `{event or 'local'}`" + (f", scope `{scope}`" if scope else ""),
        f"- changed files: {'unknown' if changed is None else len(changed)}",
        f"- docs check: {'run' if run_docs else 'not run'}",
        f"- native route ({'from the seed' if full else 'from the previous compiler'}): {hosts(native)}",
        f"- LLVM route ({'from the seed' if full else 'from the previous compiler'}): {hosts(llvm)}",
        f"- test modules ({selection_note}): {', '.join(modules) or 'none'}",
    ]
    if touched:
        lines.append(f"- components changed: {', '.join(touched)}")
    for note in notes:
        lines.append(f"- note: {note}")
    if tier != "full":
        lines.append("- every route, host and module runs nightly, on manual dispatch with scope `full`, "
                     "and when a commit is qualified for beta (promote.yml)")
    write("GITHUB_STEP_SUMMARY", "\n".join(lines) + "\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
