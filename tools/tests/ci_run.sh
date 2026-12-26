#!/usr/bin/env bash
# CI entry for the SultanC test suites (run by .github/ci/linux.sh, macos.sh and windows.ps1).
# Builds and runs the SultanC-native runner (tests/runner) and the iSpeak suite
# (tools/tests/ispeak_test.sh), then writes build/tests-result.json:
#   {"executed": N, "passed": P, "failed": F, "skipped": S, "compile_only": C,
#    "target": T, "errors": [...], "suites": {"runner": {...}, "ispeak": {...}}}
#   executed      tests that ran (everything except skipped)
#   passed        executed tests that passed and were checked at run time where
#                 they have a run step (compile-only passes are not counted here)
#   compile_only  executed run tests that were only compiled, because the target
#                 is not the host; they are neither passed nor failed
#   skipped       tests not executed at all (wrong target, opt-in tests)
#   executed = passed + failed + compile_only
#   backend       SULTANC_TEST_BACKEND: the backend the discovered tests
#                 were built with ("" for the compiler's choice)
#   seconds       wall time of each stage: runner_build, runner, ispeak
#   part          SULTANC_TEST_PART: 1, 2 or 3, the part of the suite this run
#                 covers ("" for all of it); iSpeak is in part 2. CI runs the
#                 three parts as parallel jobs on one compiler
#                 (docs/en/contributing/tests.md, "Parts").
# SULTANC_TEST_ISPEAK=skip leaves the iSpeak suite out of part 2 (or of a run
# of every part): a pull request whose changes reach no iSpeak area
# (.github/ci/plan.py); unset or empty runs it as usual.
# The runner's timings (build/tests-sultanc/timings.tsv: every test, suite
# and phase, slowest first) are kept as $OUT/timings.tsv, and the slowest
# are added to the job summary ($GITHUB_STEP_SUMMARY) when CI sets it.
# A suite that does not build, exits non-zero, or leaves a missing or
# malformed summary counts as one more executed, failed test and is named in
# "errors" (a malformed summary contributes no other counts).
# Exit status: 0 only when failed == 0.
#
# Run from the repository root after the compiler is built (./build/sultanc,
# build/sultanc.exe on Windows). SC and TARGET override the compiler and the
# target; TARGET defaults to the host's target.
set -u -o pipefail

case "$(uname -s 2>/dev/null)" in
  MINGW*|MSYS*|CYGWIN*|Windows_NT) exe_suffix=.exe ;;
  *) exe_suffix= ;;
esac
SC=${SC:-./build/sultanc$exe_suffix}

# The runner is a native program and starts a shell for command lines and env
# for test environments. On Windows it cannot see this shell's /bin, so it
# gets Git for Windows' sh and env as Windows paths.
if [ -n "$exe_suffix" ]; then
  SULTANC_TEST_SH=$(cygpath -w "$(command -v sh)")
  SULTANC_TEST_ENV=$(cygpath -w "$(command -v env)")
  export SULTANC_TEST_SH SULTANC_TEST_ENV
fi

host_target() {
  # Git for Windows' bash is an x64 program; on Windows on ARM it runs
  # emulated: uname -m says x86_64 and the process sees
  # PROCESSOR_ARCHITECTURE=AMD64 (PROCESSOR_ARCHITEW6432 is set only for
  # 32-bit programs on x64 Windows). The system environment in the registry
  # names the real machine, which is what the compiler's host target follows
  # (CMAKE_HOST_SYSTEM_PROCESSOR). Previously only the two variables were
  # read, so an ARM64 host tested x86_64 code under emulation.
  case "$(uname -s 2>/dev/null)" in
    MINGW*|MSYS*|CYGWIN*)
      machine=${PROCESSOR_ARCHITEW6432:-}
      if [ -z "$machine" ]; then
        machine=$(MSYS_NO_PATHCONV=1 MSYS2_ARG_CONV_EXCL='*' reg query \
          'HKLM\SYSTEM\CurrentControlSet\Control\Session Manager\Environment' \
          /v PROCESSOR_ARCHITECTURE 2>/dev/null | tr -d '\r' |
          awk '$1 == "PROCESSOR_ARCHITECTURE" { print $3 }')
      fi
      case "${machine:-${PROCESSOR_ARCHITECTURE:-}}" in
        ARM64) echo aarch64-windows-msvc; return 0 ;;
        AMD64) echo x86_64-windows-msvc; return 0 ;;
      esac ;;
  esac
  case "$(uname -s 2>/dev/null)-$(uname -m 2>/dev/null)" in
    Linux-x86_64|Linux-amd64) echo x86_64-linux ;;
    Linux-aarch64|Linux-arm64) echo aarch64-linux-gnu ;;
    Darwin-arm64|Darwin-aarch64) echo arm64-darwin ;;
    Darwin-x86_64) echo x86_64-darwin ;;
    MINGW*-x86_64|MSYS*-x86_64|CYGWIN*-x86_64) echo x86_64-windows-msvc ;;
    MINGW*-aarch64|MSYS*-aarch64|MINGW*-arm64|MSYS*-arm64) echo aarch64-windows-msvc ;;
    *) return 1 ;;
  esac
}
if [ -z "${TARGET:-}" ]; then
  TARGET=$(host_target) || {
    echo "ci_run.sh: no default target for $(uname -s)-$(uname -m); set TARGET" >&2
    exit 2
  }
fi
export TARGET

# C for other systems than the host's.
SULTANC_C_PACKAGES=${SULTANC_C_PACKAGES:-$(sh tools/tests/c_packages.sh)} || exit 2
export SULTANC_C_PACKAGES

PART=${SULTANC_TEST_PART:-}
case "$PART" in
  ''|1|2|3) export SULTANC_TEST_PART="$PART" ;;
  *) echo "ci_run.sh: SULTANC_TEST_PART must be 1, 2 or 3, or empty for every part" >&2; exit 2 ;;
esac
# CI's test modules (.github/ci/plan.py, TEST_MODULES): SULTANC_TEST_MODULE
# names the module (in the result and the job summary), the runner runs the
# tests under SULTANC_TEST_PATHS (tests/runner/common.sn, مسارات_التشغيل),
# compiled or interpreted as SULTANC_TEST_MODE says (وضع_التشغيل); and
# SULTANC_TEST_ISPEAK=skip leaves iSpeak out of every module but its own.
MODULE=${SULTANC_TEST_MODULE:-}
MODE=${SULTANC_TEST_MODE:-}
# SULTANC_TEST_BACKEND=native|llvm builds the discovered tests with that
# backend (tests/runner/common.sn, خلفية_الاختبارات); unset or empty leaves
# the compiler's choice for the target. CI's language-through-LLVM job sets
# llvm (.github/ci/plan.py, LLVM_TESTS).
BACKEND=${SULTANC_TEST_BACKEND:-}
case "$BACKEND" in
  ''|native|llvm) ;;
  *) echo "ci_run.sh: SULTANC_TEST_BACKEND must be native, llvm or empty" >&2; exit 2 ;;
esac

OUT=build/tests-ci
RESULT=build/tests-result.json
mkdir -p "$OUT"
rm -f "$RESULT"
[ -x "$SC" ] || { echo "ci_run.sh: missing compiler $SC (set SC)" >&2; exit 2; }

errors=()
error() { errors+=("$1"); echo "ci_run.sh: $1" >&2; }
is_count() { [[ "$1" =~ ^[0-9]+$ ]]; }

# 1. SultanC-native runner. Its last line is the Arabic summary:
#    اختبارات SultanC: الكلي=N ناجح=P فاشل=F متجاوز=S تجميع-فقط=C
#    ناجح includes the compile-only passes (C <= P).
runner_built=0
runner_rc=-1
r_total=0; r_pass=0; r_fail=0; r_skip=0; r_compile=0; r_error=0
# The runner is a tool, not under test: built optimized (without -O the
# compiler optimizes nothing).
t_runner_build=0; t_runner=0; t_ispeak=0
stage_start=$SECONDS
if "$SC" -O2 tests/runner/main.sn -o "$OUT/runner$exe_suffix" > "$OUT/runner-build.log" 2>&1; then
  runner_built=1
  t_runner_build=$((SECONDS - stage_start))
  stage_start=$SECONDS
  rm -f build/tests-sultanc/timings.tsv
  # The whole output goes to runner.log; the console (the CI step's log)
  # shows the runner's progress lines as they come ("H:MM:SS [n/N] test",
  # then "... passed in 1.2 s"), so a long step shows which test runs.
  SULTANC_BIN="$SC" "$OUT/runner$exe_suffix" 2>&1 | tee "$OUT/runner.log" |
    grep --line-buffered -E '^[0-9]+:[0-9]{2}:[0-9]{2} \[[0-9]+/[0-9]+\] '
  runner_rc=${PIPESTATUS[0]}
  t_runner=$((SECONDS - stage_start))
  if [ -f build/tests-sultanc/timings.tsv ]; then cp build/tests-sultanc/timings.tsv "$OUT/timings.tsv"; fi
  line=$(grep 'الكلي=' "$OUT/runner.log" | tail -1)
  num() { printf '%s\n' "$line" | sed -n "s/.*$1=\([0-9][0-9]*\).*/\1/p"; }
  t=$(num 'الكلي'); p=$(num 'ناجح'); f=$(num 'فاشل'); s=$(num 'متجاوز'); c=$(num 'تجميع-فقط')
  if [ -z "$line" ]; then
    error "runner: no summary line in $OUT/runner.log (exit $runner_rc)"
    r_error=1
  elif ! { is_count "$t" && is_count "$p" && is_count "$f" && is_count "$s" && is_count "$c"; }; then
    error "runner: malformed summary: $line"
    r_error=1
  elif [ $((p + f + s)) -ne "$t" ] || [ "$c" -gt "$p" ]; then
    error "runner: inconsistent summary (total=$t passed=$p failed=$f skipped=$s compile-only=$c)"
    r_error=1
  else
    r_total=$t; r_pass=$((p - c)); r_fail=$f; r_skip=$s; r_compile=$c
  fi
  if [ "$r_error" -eq 0 ] && [ "$runner_rc" -ne 0 ] && [ "$r_fail" -eq 0 ]; then
    error "runner: exited with $runner_rc but reported no failures"
    r_error=1
  fi
else
  error "runner: tests/runner/main.sn did not build (see $OUT/runner-build.log)"
  r_error=1
fi
r_fail=$((r_fail + r_error))

# 2. iSpeak suite (tests/ar/ispeak, tests/en/ispeak). summary.txt has a header
#    row, then one row per test: NAME KIND CHECK NAT_BLD NAT_RUN LLVM_BLD LLVM_RUN.
#    A row fails when it contains FAIL or rc=; it is skipped when every column
#    after KIND is "skip", and compile-only when it built but nothing ran ("-").
ispeak_rc=-1
i_total=0; i_pass=0; i_fail=0; i_skip=0; i_compile=0; i_error=0
summary="build/ispeak-tests-$TARGET/summary.txt"
rm -f "$summary"
ISPEAK=${SULTANC_TEST_ISPEAK:-}
case "$ISPEAK" in
  ''|skip) ;;
  *) echo "ci_run.sh: SULTANC_TEST_ISPEAK must be skip or empty" >&2; exit 2 ;;
esac
if [ -n "$PART" ] && [ "$PART" != 2 ]; then
  : # iSpeak runs in part 2
elif [ "$ISPEAK" = skip ]; then
  echo "ci_run.sh: iSpeak skipped (SULTANC_TEST_ISPEAK=skip)"
else
  stage_start=$SECONDS
  SC="$SC" TARGET="$TARGET" bash tools/tests/ispeak_test.sh > "$OUT/ispeak.log" 2>&1
  ispeak_rc=$?
  t_ispeak=$((SECONDS - stage_start))
  if [ ! -s "$summary" ]; then
    error "ispeak: summary $summary was not produced (exit $ispeak_rc)"
    i_error=1
  elif ! head -1 "$summary" | grep -Eq '^TEST +KIND +CHECK +NAT_BLD +NAT_RUN +LLVM_BLD +LLVM_RUN *$'; then
    error "ispeak: $summary has no header row"
    i_error=1
  else
    rows=$(tail -n +2 "$summary")
    i_total=$(printf '%s\n' "$rows" | grep -c .)
    bad_rows=$(printf '%s\n' "$rows" | grep . | grep -Evc '^[^ ]+ +(run|reject) +[^ ]+ +[^ ]+ +[^ ]+ +[^ ]+ +[^ ]+ *$')
    if [ "$i_total" -eq 0 ]; then
      error "ispeak: $summary lists no tests"
      i_error=1
    elif [ "$bad_rows" -ne 0 ]; then
      error "ispeak: $summary has $bad_rows malformed rows"
      i_error=1
      i_total=0
    else
      i_fail=$(printf '%s\n' "$rows" | grep -Ec 'FAIL|rc=')
      i_skip=$(printf '%s\n' "$rows" | grep -Ec '^[^ ]+ +run +skip +skip +skip +skip +skip *$')
      i_compile=$(printf '%s\n' "$rows" | grep -Ev 'FAIL|rc=' |
        grep -Ec '^[^ ]+ +run +PASS +PASS +- +[^ ]+ +[^ ]+ *$')
      i_pass=$((i_total - i_fail - i_skip - i_compile))
      if [ "$ispeak_rc" -ne 0 ] && [ "$i_fail" -eq 0 ]; then
        error "ispeak: ispeak_test.sh exited with $ispeak_rc but reported no failures"
        i_error=1
      fi
    fi
  fi
fi
i_fail=$((i_fail + i_error))

r_exec=$((r_total - r_skip + r_error))
i_exec=$((i_total - i_skip + i_error))
executed=$((r_exec + i_exec))
passed=$((r_pass + i_pass))
failed=$((r_fail + i_fail))
skipped=$((r_skip + i_skip))
compile_only=$((r_compile + i_compile))

json_string() { printf '"%s"' "$(printf '%s' "$1" | sed 's/\\/\\\\/g; s/"/\\"/g')"; }
errors_json=
for e in ${errors[@]+"${errors[@]}"}; do
  errors_json="${errors_json:+$errors_json, }$(json_string "$e")"
done
cat > "$RESULT" <<EOF
{"executed": $executed, "passed": $passed, "failed": $failed,
 "skipped": $skipped, "compile_only": $compile_only,
 "target": $(json_string "$TARGET"), "part": $(json_string "$PART"), "module": $(json_string "$MODULE"), "mode": $(json_string "$MODE"), "backend": $(json_string "$BACKEND"), "errors": [$errors_json],
 "seconds": {"runner_build": $t_runner_build, "runner": $t_runner, "ispeak": $t_ispeak},
 "suites": {"runner": {"built": $runner_built, "exit": $runner_rc, "executed": $r_exec, "passed": $r_pass, "failed": $r_fail, "skipped": $r_skip, "compile_only": $r_compile},
            "ispeak": {"exit": $ispeak_rc, "executed": $i_exec, "passed": $i_pass, "failed": $i_fail, "skipped": $i_skip, "compile_only": $i_compile}}}
EOF
cat "$RESULT"

# Where the time went, for choosing what a fast tier runs
# (docs/en/contributing/tests.md, "Timings").
if [ -n "${GITHUB_STEP_SUMMARY:-}" ]; then
  {
    echo "#### Test time ($TARGET${PART:+, part $PART}${MODULE:+, $MODULE}${MODE:+ ($MODE)}${BACKEND:+, backend $BACKEND})"
    echo
    echo "runner build ${t_runner_build}s, runner ${t_runner}s, iSpeak ${t_ispeak}s"
    if [ -f "$OUT/timings.tsv" ]; then
      echo
      echo "| ms | kind | name |"
      echo "| ---: | --- | --- |"
      awk -F'\t' 'NR > 1 && ($2 == "suite" || $2 == "phase") { print "| " $1 " | " $2 " | " $3 " |" }' "$OUT/timings.tsv"
      awk -F'\t' 'NR > 1 && $2 ~ /^test/ && n < 25 { print "| " $1 " | " $2 " | `" $3 "` |"; n++ }' "$OUT/timings.tsv"
    fi
  } >> "$GITHUB_STEP_SUMMARY"
fi
[ "$failed" -eq 0 ]
