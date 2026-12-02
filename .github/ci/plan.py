#!/usr/bin/env python3
"""Plans one CI run: which jobs and hosts run for this trigger.

The tiers (.github/workflows/ci.yml).
The compiler is built the way mature toolchains build theirs: each build is
one compile of the sources by the previous compiler (N-1). Pull requests and
pushes to main build once; the self-host fixpoint, the seed check and every
build route on every host run apart, once a day (verify.yml), and in the
full tier, which runs nightly and qualifies a commit.

  docs     only documentation changed: the docs check, no compiler build
  pr       PR check: one build of the compiler with the previous compiler
           (the cached compiler of the base commit, else Stage1 from the
           seed), a smoke run, and only the test parts the changes reach
           (TEST_RULES; the whole suite when unsure), on linux-x86_64 plus
           the hosts of the components the pull request changes
           (COMPONENTS); no second compile, no fixpoint
  main     push to main: planned as a pull request (one build, a smoke
           run, the test parts its changes reach, the hosts of the components
           it changes); the compiler is cached for the next push and the pull
           requests based on this commit. The whole suite runs in the full
           tier (nightly, promotion)
  full     nightly, qualification (promote.yml, beta.yml), manual dispatch
           with scope=full: the seed route on every host (Stage1 on the
           hosts without a Native backend), the seed update, the LLVM
           fixpoint and cross-backend equality, the cross-target compilers
           and their runs on the hosts without a Native backend

No tier runs a bootstrap chain: the wasm chain (.github/workflows/chain.yml,
.github/ci/wasm_chain.sh) runs only by hand, and the frozen C Stage0 not at all.

Tests run apart from the builds, split by test area: each job that builds a
compiler uploads it, and its tests job runs
the suite on it in PARTS parallel jobs per host (tools/tests/ci_run.sh,
SULTANC_TEST_PART; docs/en/contributing/tests.md, "Parts"). Tests run on the
hosts with a Native backend: a build or seed job's compiler on the other hosts
is Stage1, which only builds.

Every host is defined once (HOSTS); a tier only selects from them, so a tier
never changes what a selected job does. The jobs are the same steps, the same
scripts (linux.sh, macos.sh, windows.ps1) and the same build commands in
every tier.

Environment:
  EVENT          github.event_name of the run that started CI
  SCOPE          the scope input: main | full (empty: from EVENT)
  CHANGED_FILES  a file holding the changed paths, one per line, or empty when
                 they are unknown (the run is then planned as if every
                 component changed, never as documentation-only)
  GITHUB_OUTPUT  where the outputs go (else stdout)
  GITHUB_STEP_SUMMARY  where the plan is described (else stdout)

Outputs (strings; matrices are JSON {"include": [...]}):
  tier, docs, build, build_matrix, seed, seed_matrix, llvm, llvm_matrix,
  fixpoint, fixpoint_matrix, cross, cross_run_matrix, build_tests,
  build_tests_matrix, seed_tests, seed_tests_matrix, llvm_tests,
  llvm_tests_matrix, expected (JSON list of the jobs that must succeed)

The full tier builds each tested compiler once, then runs in parallel: its
test parts, its fixpoint (the fixpoint job: S2 builds S3, S3 == S2, and on
linux-x86_64 the LLVM fixpoint, the cross-backend equality and the seed
check) and, from linux-x86_64's compiler, the cross-target compilers (the
cross job), which cross-run runs on their hosts.

Standard library only.
"""

import json
import os
import re
import sys

# Every CI host, once. native: the host has the SultanC Native backend, so a
# compiler for it is built there and the test suite runs there. cross: the
# target of the compiler cross-built for a host without one (linux.sh cross).
HOSTS = {
    "linux-x86_64": {"runner": "ubuntu-24.04", "script": "linux", "native": True, "exe": "sultanc"},
    "linux-arm64": {"runner": "ubuntu-24.04-arm", "script": "linux", "native": False, "exe": "sultanc",
                    "cross": "aarch64-linux-gnu"},
    "macos-arm64": {"runner": "macos-15", "script": "macos", "native": True, "exe": "sultanc"},
    "macos-x86_64": {"runner": "macos-15-intel", "script": "macos", "native": False, "exe": "sultanc",
                     "cross": "x86_64-darwin"},
    "windows-x86_64": {"runner": "windows-2025", "script": "windows", "native": False, "exe": "sultanc.exe",
                       "cross": "x86_64-windows-msvc"},
    "windows-arm64": {"runner": "windows-11-arm", "script": "windows", "native": False, "exe": "sultanc.exe",
                      "cross": "aarch64-windows-msvc"},
}

# Paths that are documentation only.
DOCS = re.compile(r"^(docs/|LICENSE$)|\.md$")

# Components a pull request can touch, and the hosts each adds to its build
# job (build) or the LLVM-enabled build it adds (llvm).
COMPONENTS = [
    ("macOS / Darwin / Mach-O",
     re.compile(r"(^|/)(macos|darwin|macho|mach_o|apple)([/_.]|$)|^\.github/ci/macos\.sh$"),
     {"build": ["macos-arm64", "macos-x86_64"]}),
    ("Windows / COFF / PE",
     re.compile(r"(^|/)(windows|win32|coff|pe|msvc)([/_.]|$)|^\.github/ci/windows\.ps1$"),
     {"build": ["windows-x86_64"]}),
    ("arm64 Linux / Windows",
     re.compile(r"(^|/)(aarch64|arm64)([/_.]|$)"),
     {"build": ["linux-arm64", "windows-arm64"]}),
    ("LLVM provider / build",
     re.compile(r"^compiler/backend/provider/llvm/|^build\.sh$|^tools/build/|^bootstrap-wasm/"
                r"|^\.github/ci/llvm\.lock$|^\.github/ci/linux\.sh$"),
     {"llvm": ["linux-x86_64"]}),
]

PR_BUILD = ["linux-x86_64"]
# A push to main: as a pull request (development is pushed to main directly).
# The whole suite, the fixpoint and the seed check run in the full tier.
MAIN_BUILD = ["linux-x86_64"]
# The full tier's LLVM-enabled compiler, built once from the seed: its test
# parts run there (the checks that need LLVM included), its fixpoint covers
# the LLVM fixpoint and the cross-backend equality, and it builds the
# cross-target compilers. One host is enough for each of these.
FULL_LLVM = ["linux-x86_64"]

# The parts of the test suite, run as parallel jobs on one compiler.
PARTS = [1, 2, 3]

# --- Pull-request test selection --------------------------------------------
# A pull request, and a push to main, runs only the parts of the suite its
# changes reach. A part is
# a fixed set of test areas (tests/runner/discovery.sn, جزء_المسار; the
# Arabic and English twins of a test are always in one part):
#   1  language, codegen, msir, frontend, format, generated, abi
#   2  diagnostics, compiler, stdlib, debugger, and the iSpeak suite
#   3  runtime, torture, stress, programs, target, object, every other area,
#      and the runner's own suites
# Each rule maps a path to parts; "ispeak" also runs the iSpeak suite in part 2
# (otherwise a pull request skips it there). The rules are conservative: a
# changed file no rule names, an unknown or truncated change list, or a change
# to shared infrastructure (FULL) runs the whole suite; a change of CI
# definitions or documentation alone runs no part (the build and its smoke run
# only). The whole suite runs in every full-tier run (nightly, promotion).
FULL = "full"
TEST_AREA_PARTS = {
    1: ["language", "codegen", "msir", "frontend", "format", "generated", "abi"],
    2: ["diagnostics", "compiler", "stdlib", "debugger", "ispeak"],
    3: ["runtime", "torture", "stress", "programs", "target", "object"],
}
TEST_RULES = [
    # Shared infrastructure: everything depends on it.
    # CI definitions (workflows, plan, release and CI scripts) change no
    # compiler behaviour: the build and smoke run of the change check them;
    # the tests run in the next full run.
    (re.compile(r"^\.github/"), []),
    # Shared infrastructure: everything depends on it.
    (re.compile(r"^(tests/runner|tools/tests|tools/build|bootstrap-wasm|bootstrap)/|^build\.sh$"
                r"|^compiler/main\.sn$|^compiler/(msir|interpreter|semantic|types|ownership)/"
                r"|^library/core/"), FULL),
    (re.compile(r"^compiler/frontend/"), [1, 2]),
    (re.compile(r"^compiler/(diagnostics|ispeak)/"), [2, "ispeak"]),
    (re.compile(r"^compiler/backend/(architectures|codegen)/"), [1, 3]),
    (re.compile(r"^compiler/backend/(object|provider)/|^compiler/link/"), [3]),
    (re.compile(r"^compiler/driver/"), [2, 3]),
    (re.compile(r"^compiler/(tooling|lsp|format)/"), [2]),
    (re.compile(r"^library/std/os/"), [2, 3]),
    (re.compile(r"^library/"), [2]),
    (re.compile(r"^examples/"), [3]),
]


def test_selection(changed):
    """The parts a pull request's changes reach and whether it runs the
    iSpeak suite: (parts, ispeak, reason). Unknown changes run everything."""
    if changed is None:
        return list(PARTS), True, "change list unknown: the whole suite"
    parts, ispeak = set(), False
    for path in changed:
        if DOCS.search(path):
            continue
        selected = None
        m = re.match(r"^tests/(en|ar)/([^/]+)/", path)
        if m:
            area = m.group(2)
            selected = [part for part, areas in TEST_AREA_PARTS.items() if area in areas] or [3]
            if area in ("ispeak", "diagnostics"):
                selected.append("ispeak")
        else:
            for pattern, rule in TEST_RULES:
                if pattern.search(path):
                    selected = rule
                    break
        if selected is None or selected == FULL:
            why = "shared infrastructure" if selected == FULL else "no rule names it"
            return list(PARTS), True, f"`{path}`: {why}: the whole suite"
        for item in selected:
            if item == "ispeak":
                ispeak = True
            else:
                parts.add(item)
    if ispeak:
        parts.add(2)
    if not parts:
        return [], False, "only CI definitions or documentation changed: no test part (the build and smoke run only)"
    return sorted(parts), ispeak, "selected by the changed paths"


def write(path_variable, text):
    path = os.environ.get(path_variable)
    if path:
        with open(path, "a", encoding="utf-8") as f:
            f.write(text)
    else:
        sys.stdout.write(text)


def matrix(names, **extra):
    include = []
    for name in HOSTS:  # host order is the table's
        if name in names:
            entry = {"host": name, **HOSTS[name]}
            entry.setdefault("cross", "")
            for key, value in extra.items():
                entry[key] = value(name) if callable(value) else value
            include.append(entry)
    return {"include": include}


def tests_matrix(built, native_only=True):
    """The test parts of the hosts of a build matrix: the Native hosts (the
    others' compiler from a build or seed job is Stage1, which only builds),
    or every host of an LLVM matrix."""
    return {"include": [{**entry, "part": part}
                        for entry in built["include"] if entry["native"] or not native_only
                        for part in PARTS]}


def read_changed():
    path = os.environ.get("CHANGED_FILES", "")
    if not path or not os.path.isfile(path):
        return None
    with open(path, encoding="utf-8") as f:
        files = [line.strip() for line in f if line.strip()]
    return files or None


def main():
    event = os.environ.get("EVENT", "")
    scope = os.environ.get("SCOPE", "").strip()
    changed = read_changed()
    notes = []

    if scope == "full" or event == "schedule":
        tier = "full"
    elif scope in ("main", "quick"):
        tier = "main"
    elif event == "pull_request":
        tier = "pr"
    else:
        tier = "main"

    docs_changed = True
    code_changed = True
    if tier != "full":
        if changed is None:
            notes.append("changed files unknown: planned as if every component changed")
        else:
            docs_changed = any(DOCS.search(f) for f in changed)
            code_changed = any(not DOCS.search(f) for f in changed)
            if not code_changed:
                tier = "docs"

    build_hosts, seed_hosts, llvm_hosts = set(), set(), set()
    llvm_mode = "build"
    cross = False
    touched = []
    if tier == "full":
        # One compiler per tested host, built once from the seed: the
        # LLVM-enabled one on linux-x86_64 (llvm job), the Native one on
        # macos-arm64 (seed job); Stage1 on the hosts without a Native backend.
        seed_hosts = set(HOSTS) - set(FULL_LLVM)
        llvm_hosts = set(FULL_LLVM)
        llvm_mode = "seed"
        cross = True
    elif tier in ("main", "pr"):
        # A push to main is planned as a pull request is (development is
        # pushed to main directly): one build on linux-x86_64, the hosts of
        # the components it changes, and the test parts its changes reach.
        build_hosts = set(PR_BUILD if tier == "pr" else MAIN_BUILD)
        for label, pattern, adds in COMPONENTS:
            if changed is None or any(pattern.search(f) for f in changed):
                touched.append(label)
                build_hosts.update(adds.get("build", []))
                llvm_hosts.update(adds.get("llvm", []))

    run_docs = tier in ("docs", "full") or docs_changed
    build = matrix(build_hosts)
    seed = matrix(seed_hosts)
    # The LLVM-enabled compiler of linux-x86_64 also builds the cross-target
    # compilers (linux.sh cross), which cross-run runs on their hosts.
    llvm = matrix(llvm_hosts, mode=llvm_mode)
    cross_run = matrix([h for h in HOSTS if HOSTS[h].get("cross")] if cross else [])
    # The fixpoint of each compiler the full tier tests, from that compiler's
    # artifact (no rebuild of it).
    fixpoint = {"include": []}
    if tier == "full":
        fixpoint = {"include": (
            [dict(e, artifact=f"sultanc-llvm-{e['host']}", llvm=True, seed_check=True)
             for e in llvm["include"]]
            + [dict(e, artifact=f"sultanc-seed-{e['host']}", llvm=False, seed_check=False)
               for e in seed["include"] if e["native"]])}

    tests = {
        "build": tests_matrix(build),
        "seed": tests_matrix(seed),
        "llvm": tests_matrix(llvm, native_only=False),
    }
    # A pull request runs only the parts its changes reach (TEST_RULES); the
    # other tiers run the whole suite with iSpeak. ispeak: "skip" or "".
    selection_note = "the whole suite"
    if tier in ("main", "pr"):
        parts, run_ispeak, selection_note = test_selection(changed)
        for route in tests:
            tests[route]["include"] = [dict(e, ispeak="" if run_ispeak else "skip")
                                       for e in tests[route]["include"] if e["part"] in parts]
        if parts:
            selection_note = (f"parts {', '.join(map(str, parts))}"
                              f"{'' if run_ispeak else ' (iSpeak skipped)'}: {selection_note}")
    else:
        for route in tests:
            tests[route]["include"] = [dict(e, ispeak="") for e in tests[route]["include"]]

    expected = ["plan", "lint"]
    if run_docs:
        expected.append("docs")
    if build["include"]:
        expected.append("build")
    if seed["include"]:
        expected.append("seed")
    if fixpoint["include"]:
        expected.append("fixpoint")
    if llvm["include"]:
        expected += ["llvm-sdk", "llvm"]
    if cross:
        expected += ["cross", "cross-run"]
    for route, m in tests.items():
        if m["include"]:
            expected.append(f"{route}-tests")

    outputs = {
        "tier": tier,
        "docs": json.dumps(run_docs),
        "build": json.dumps(bool(build["include"])),
        "build_matrix": json.dumps(build),
        "seed": json.dumps(bool(seed["include"])),
        "seed_matrix": json.dumps(seed),
        "fixpoint": json.dumps(bool(fixpoint["include"])),
        "fixpoint_matrix": json.dumps(fixpoint),
        "llvm": json.dumps(bool(llvm["include"])),
        "llvm_matrix": json.dumps(llvm),
        "cross": json.dumps(cross),
        "cross_run_matrix": json.dumps(cross_run),
        "expected": json.dumps(expected),
    }
    for route, m in tests.items():
        outputs[f"{route}_tests"] = json.dumps(bool(m["include"]))
        outputs[f"{route}_tests_matrix"] = json.dumps(m)
    write("GITHUB_OUTPUT", "".join(f"{k}={v}\n" for k, v in outputs.items()))

    def hosts(m, native_note):
        if not m["include"]:
            return "not run"
        return ", ".join(e["host"] + ("" if e["native"] else f" ({native_note})") for e in m["include"])

    labels = {
        "pr": "PR check: selected tests, not the full suite; not a qualification",
        "main": "Main check: selected tests, not the full suite; not a qualification",
        "full": "Qualification run: every host, backend and test",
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
        f"- build from the previous compiler: {hosts(build, 'Stage1 only')}",
        f"- compiler from the seed: {hosts(seed, 'Stage1 only')}",
        f"- LLVM-enabled compiler ({llvm_mode}): {hosts(llvm, '')}",
        f"- fixpoint (S2 == S3; LLVM fixpoint, cross-backend and seed check with LLVM): {hosts(fixpoint, '')}",
        f"- cross-target compilers: {hosts(cross_run, 'runs there')}",
        f"- test selection: {selection_note}",
        f"- tests, parallel parts per compiler: "
        + ("; ".join(f"{route} on {', '.join(e['host'] for e in m['include'] if e['part'] == PARTS[0])}"
                     for route, m in tests.items() if m["include"]) or "not run"),
    ]
    if touched:
        lines.append(f"- components changed: {', '.join(touched)}")
    for note in notes:
        lines.append(f"- note: {note}")
    if tier != "full":
        lines.append("- the full matrix runs nightly, on manual dispatch with scope `full`, "
                     "and when a commit is qualified for beta (promote.yml); every build route "
                     "on every host is rebuilt once a day (verify.yml)")
    write("GITHUB_STEP_SUMMARY", "\n".join(lines) + "\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
