#!/bin/sh
# `sultanc check` of several sources (docs/en/reference/command-line.md), in
# both surface languages: every module named is checked in one compilation.
#
#   SC=<sultanc> tools/tests/check_test.sh
set -eu
root=$(cd "$(dirname "$0")/../.." && pwd)
SC=${SC:-$root/build/sultanc}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
failures=0
fail() { echo "FAIL: $*" >&2; failures=$((failures + 1)); }

mkdir -p "$work/en/shapes" "$work/ar/shapes"
printf 'module first { ar: أولى };\nmodule second { ar: ثانية };\n' > "$work/en/shapes/shapes.sn"
printf 'def unused(): int { return 1; }\n' > "$work/en/shapes/first.sn"
printf 'public def second(): int { return 2; }\n' > "$work/en/shapes/second.sn"
printf 'public def second(): int { return "2"; }\n' > "$work/en/shapes/wrong.sn"
printf 'module first { ar: أولى };\nmodule second { ar: ثانية };\n' > "$work/ar/shapes/shapes.sn"
printf 'عرف مهملة(): عدد { أرجع 1; }\n' > "$work/ar/shapes/first.sn"
printf 'عام عرف ثانية(): عدد { أرجع 2; }\n' > "$work/ar/shapes/second.sn"
printf 'عام عرف ثانية(): عدد { أرجع «2»; }\n' > "$work/ar/shapes/wrong.sn"

# check STATUS LANGUAGE SOURCE...: runs the check; its output is $work/out.
check() {
    expected=$1 language=$2
    shift 2
    status=0
    (cd "$work/$language" && "$SC" check --lang=en "$@") > "$work/out" 2>&1 || status=$?
    [ "$status" = "$expected" ] || { fail "$language: check $* exited with $status, not $expected"; cat "$work/out" >&2; }
}
count() { grep -c "$1" "$work/out" || true; }

for language in en ar; do
    # The root file alone names its modules and loads none of them.
    check 0 "$language" shapes/shapes.sn
    [ "$(count .)" = 0 ] || fail "$language: the root file alone gave a message"
    # A warning of a module nothing imports.
    check 0 "$language" shapes/shapes.sn shapes/first.sn shapes/second.sn
    [ "$(count '^warning\[SULTANC-DEAD-CODE\]')" = 1 ] || fail "$language: the unused function was not reported once"
    # A source named twice is checked once.
    check 0 "$language" shapes/first.sn shapes/first.sn
    [ "$(count '^warning\[SULTANC-DEAD-CODE\]')" = 1 ] || fail "$language: a source named twice was not checked once"
    # An error of a module other than the first.
    check 1 "$language" shapes/shapes.sn shapes/first.sn shapes/wrong.sn
    [ "$(count '^error\[SULTANC-TYPE-RETURN-MISMATCH\]')" = 1 ] || fail "$language: the error of the last source was not reported"
    check 3 "$language" shapes/shapes.sn shapes/missing.sn
done

[ "$failures" -eq 0 ] || exit 1
echo "check test: passed"
