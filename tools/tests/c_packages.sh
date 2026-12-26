#!/bin/sh
# Fetches the packages of C files the tests build C with for other systems
# (docs/en/internals/jisr.md, "The packages of C files") into build/c-packages,
# at the commits of c_packages.lock, and prints that folder: the value of
# SULTANC_C_PACKAGES. One that is already at its commit is left alone.
#
#   SULTANC_C_PACKAGES=$(tools/tests/c_packages.sh)
set -eu

root=$(cd "$(dirname "$0")/../.." && pwd)
folder=$root/build/c-packages
mkdir -p "$folder"
while read -r name commit; do
    case "$name" in ''|'#'*) continue ;; esac
    package=$folder/$name
    if [ "$(git -C "$package" rev-parse --verify --quiet HEAD 2> /dev/null || true)" = "$commit" ]; then
        continue
    fi
    git init --quiet "$package" >&2
    git -C "$package" fetch --quiet --depth 1 "https://github.com/supax0/$name" "$commit" >&2
    git -C "$package" checkout --quiet --force --detach FETCH_HEAD >&2
done < "$root/tools/tests/c_packages.lock"
# A program on Windows reads no path of its shell's own form.
if command -v cygpath > /dev/null 2>&1; then folder=$(cygpath -m "$folder"); fi
printf '%s\n' "$folder"
