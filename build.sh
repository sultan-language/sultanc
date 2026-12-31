#!/bin/sh
# Builds the SultanC compiler (docs/en/internals/bootstrap.md, "build.sh").
#
# This script only gets a first compiler from the committed seed when there is
# none (bootstrap-wasm/bootstrap.c: the seed translated to C and compiled with
# $CC, else cc), builds the build driver with it (tools/build/, written in
# SultanC) and runs the driver with the same arguments:
#
#   ./build.sh [build|verify|bootstrap|packages|seed-check|seed-update|chain] [options]
#
# ./build.sh with no command builds the compiler: build/sultanc, the last line
# printed (`build: compiler: build/sultanc`). ./build.sh --help lists the
# commands and options; --verbose shows each command as it runs. A host
# without a Native backend (Linux riscv64, FreeBSD, ...) builds the driver only
# with a compiler that has LLVM (build/sultanc, or --with=PATH); with the seed
# compiler (Stage1) alone this script still gives `build` (build/sultanc is
# then Stage1), `bootstrap` and `seed-check` itself.
set -eu

root=$(cd "$(dirname "$0")" && pwd)
cd "$root"

say() { printf 'build: %s\n' "$*"; }
fail() { printf 'build: error: %s\n' "$*" >&2; exit 1; }

seed_dir=build/bootstrap/seed
stage1=$seed_dir/sultanc-stage1
jobs=$(getconf _NPROCESSORS_ONLN 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 2)
verbose=
for argument in "$@"; do
    case "$argument" in --verbose) verbose=--verbose ;; esac
done

sha256() { # file... -> one line per file: hash  path
    if command -v sha256sum > /dev/null 2>&1; then sha256sum "$@"
    elif command -v shasum > /dev/null 2>&1; then shasum -a 256 "$@"
    else cksum "$@"
    fi
}
digest() { sha256 - | cut -d' ' -f1; } # standard input -> one hash

# Stage1 from the committed seed, translated again only when the seed or
# bootstrap.c changed. The stamp is the driver's (tools/build/steps.sn,
# بصمة_ملفات): the hash of the lines "<hash>  <path>\n". bootstrap.c writes
# the same stamp, so a Stage1 ./build-bootstrap left here is reused.
seed_stage1() {
    mkdir -p "$seed_dir"
    stamp=$(sha256 bootstrap-wasm/seed/sultanc.wasm.zst bootstrap-wasm/bootstrap.c | digest)
    if [ -x "$stage1" ] && [ -f "$seed_dir/seed.stamp" ] && [ "$(cat "$seed_dir/seed.stamp")" = "$stamp" ]; then
        return
    fi
    # shellcheck disable=SC2086 # CC may hold a command and its flags
    ${CC:-cc} -O2 -o "$seed_dir/build-bootstrap" bootstrap-wasm/bootstrap.c
    "$seed_dir/build-bootstrap" "--out=$seed_dir" "--jobs=$jobs" --stage1-only $verbose
    printf '%s' "$stamp" > "$seed_dir/seed.stamp"
}

# The Supax that gets the packages: the one $SUPAX names, else the installed
# one. None for the seed, which holds the places bootstrap.c gives its packages.
find_supax() {
    supax=
    case "$command" in seed-check|seed-update) return ;; esac
    if [ -n "${SUPAX:-}" ]; then
        supax=$(command -v "$SUPAX") || fail "SUPAX: no program $SUPAX"
        case "$supax" in /*) ;; *) supax=$root/$supax ;; esac
        return
    fi
    installed=${SUPAX_HOME:-${HOME:-}/.supax}/bin/supax
    if [ ! -x "$installed" ]; then return; fi
    if "$installed" vendor --help > /dev/null 2>&1; then supax=$installed
    else say "$installed is older than this checkout needs; the packages are fetched with git"
    fi
}

# Supax fetches the packages of the lock files that its store does not have, and
# writes the graph of each program, which names their sources in the store. The
# library's are copied, since the compiler reads them wherever it is used. It
# runs in each build, as the store may have been cleaned.
supax_packages() {
    mkdir -p build/packages
    rm -f build/packages/packages.stamp
    for program in sultanc:package sultanc_build:build tests:tests format_corpus:format; do
        "$supax" metadata --locked --relative "--package=${program%:*}" "--output=build/packages/${program#*:}-graph.toml" ||
            fail "$supax cannot give the packages of Supax.lock"
    done
    printf '[source.index]\nreplace-with = "copied"\n\n[source.copied]\ndirectory = "../build/packages/library"\n' > build/packages/library-source.toml
    # Its advice on settings is for a project; what it says is shown when it fails.
    if ! said=$(cd library && "$supax" vendor --locked ../build/packages/library 2>&1); then
        printf '%s\n' "$said" >&2
        fail "$supax cannot copy the packages of library/Supax.lock (a Supax older than this checkout cannot)"
    fi
    (
        cd library
        "$supax" metadata --locked --relative --package=sysroot --config ../build/packages/library-source.toml --output=package-graph.toml
    ) || fail "$supax cannot give the packages of library/Supax.lock"
}

# The packages the compiler, the driver and the library import, and their
# graphs in build/packages/. Without Supax, bootstrap.c fetches them, when the
# ones there are not those of the lock files, and writes the stamp (stamp_of).
fetch_packages() {
    find_supax
    if [ -n "$supax" ]; then
        supax_packages
        return
    fi
    stamp=$(sha256 Supax.toml Supax.lock library/Supax.toml library/Supax.lock bootstrap-wasm/bootstrap.c | digest)
    if [ -f build/packages/package-graph.toml ] && [ -f library/package-graph.toml ] \
        && [ "$(cat build/packages/packages.stamp 2>/dev/null)" = "$stamp" ]; then
        return
    fi
    mkdir -p "$seed_dir"
    # shellcheck disable=SC2086 # CC may hold a command and its flags
    ${CC:-cc} -O2 -o "$seed_dir/build-bootstrap" bootstrap-wasm/bootstrap.c
    "$seed_dir/build-bootstrap" --packages-only $verbose
}

command=${1:-build}
# The host's target: a compiler that is itself a translated WASI module (the
# seed's Stage1) would otherwise build for wasm32-wasi.
case "$(uname -s)/$(uname -m)" in
    Linux/x86_64|Linux/amd64) native_host=yes; host_target=x86_64-linux ;;
    Linux/aarch64|Linux/arm64) native_host=yes; host_target=aarch64-linux-gnu ;;
    Darwin/arm64|Darwin/aarch64) native_host=yes; host_target=arm64-darwin ;;
    Darwin/x86_64) native_host=yes; host_target=x86_64-darwin ;;
    *) native_host=no; host_target= ;;
esac

# The commands, without building anything first (the driver's --help has the
# options in full).
case "$command" in
    -h|--help|help)
        if [ ! -x build/bootstrap/sultanc-build ]; then
            sed -n '/^\/\/ The SultanC build driver/,/^\/\/ Run from/p' tools/build/main.sn | sed 's|^// \{0,1\}||'
            exit 0
        fi ;;
esac

# `bootstrap` is the first compiler itself.
if [ "$command" = bootstrap ] || [ "$command" = stage1 ]; then
    seed_stage1
    cp "$stage1" build/bootstrap/sultanc-stage1
    if [ "$#" -ge 2 ]; then
        case "$2" in -*) ;; *) mkdir -p "$(dirname "$2")"; cp "$stage1" "$2" ;; esac
    fi
    say "seed compiler (Stage1): build/bootstrap/sultanc-stage1"
    exit 0
fi

# `packages` only fetches the packages.
if [ "$command" = packages ]; then
    fetch_packages
    say "packages: build/packages/package-graph.toml"
    exit 0
fi

# The compiler that builds the driver: build/sultanc, --with, or Stage1.
with=
for argument in "$@"; do
    case "$argument" in --with=*) with=${argument#--with=} ;; esac
done
# A compiler given by --with finds the std installed beside it before the
# folder it runs in (compiler/sultanc_interface/src/packages/std_location.sn). An installed compiler
# would then build this checkout against its own std, so the checkout's
# library is named for it, unless SULTANC_STD is already set. A compiler with
# no library beside it, or beside this checkout's own, uses ./library anyway.
if [ -n "$with" ] && [ -z "${SULTANC_STD:-}" ] && [ -x "$with" ]; then
    with_dir=$(cd "$(dirname "$with")" && pwd -P)
    for candidate in "$with_dir/library" "$with_dir/../library" "$with_dir/../lib/sultanc/library"; do
        if [ -d "$candidate/std" ]; then
            if [ "$(cd "$candidate" && pwd -P)" != "$(cd library && pwd -P)" ]; then
                SULTANC_STD="$root/library"; export SULTANC_STD
                say "std: $SULTANC_STD (the compiler given has its own beside it)"
            fi
            break
        fi
    done
fi

driver=build/bootstrap/sultanc-build
packages=--package-graph=build/packages/package-graph.toml
driver_graph=build/packages/build-graph.toml
# A host with no native backend and no released Supax still has the commands
# Stage1 alone gives, which compile nothing.
if [ "$native_host" = yes ]; then fetch_packages; else (fetch_packages) || true; fi
driver_compiler=
for candidate in build/sultanc "$with"; do
    if [ -n "$candidate" ] && [ -x "$candidate" ]; then driver_compiler=$candidate; break; fi
done
if [ -z "$driver_compiler" ]; then
    seed_stage1
    driver_compiler=$stage1
fi

# Builds the driver with $1; the stamp is the hash of its sources and of $1.
build_driver() {
    mkdir -p build/bootstrap
    rm -f "$driver" "$driver.new"
    "$1" -O1 ${host_target:+--target="$host_target"} --package-graph="$driver_graph" tools/build/main.sn -o "$driver.new" > build/bootstrap/sultanc-build.log 2>&1 || return 1
    chmod 0755 "$driver.new"
    mv -f "$driver.new" "$driver"
    { sha256 tools/build/*.sn "$driver_graph"; sha256 "$1" | cut -d' ' -f1; } | digest > "$driver.stamp"
}
driver_stamp=$( { sha256 tools/build/*.sn "$driver_graph"; sha256 "$driver_compiler" | cut -d' ' -f1; } | digest)
if [ ! -x "$driver" ] || [ ! -f "$driver.stamp" ] || [ "$(cat "$driver.stamp")" != "$driver_stamp" ]; then
    say "building the build driver (tools/build)"
    if build_driver "$driver_compiler"; then
        :
    elif [ "$native_host" = yes ] && [ "$driver_compiler" != "$stage1" ]; then
        # The compiler there may be too old or broken for the driver: Stage1.
        seed_stage1
        build_driver "$stage1" ||
            { cat build/bootstrap/sultanc-build.log >&2; fail "the build driver (tools/build) does not build"; }
    elif [ "$native_host" = yes ]; then
        cat build/bootstrap/sultanc-build.log >&2
        fail "the build driver (tools/build) does not build"
    else
        driver=
    fi
fi

if [ -n "$driver" ]; then
    exec "$driver" "$@"
fi

# No driver: a host without a Native backend and no compiler that has LLVM.
# The compiler here is Stage1, the seed compiler (as bootstrap.c leaves it),
# and Stage1 still checks the seed (it rebuilds the seed module itself).
# build/sultanc.stamp "seed compiler" marks a build/sultanc that is Stage1
# (bootstrap.c writes it too); the driver's stamps never read so.
plain=yes
for argument in "$@"; do
    case "$argument" in build|--verbose) ;; *) plain=no ;; esac
done
if [ "$plain" = yes ] && { [ ! -e build/sultanc ] || [ "$(cat build/sultanc.stamp 2>/dev/null)" = "seed compiler" ]; }; then
    seed_stage1
    if ! cmp -s "$stage1" build/sultanc; then
        rm -f build/sultanc.new
        cp "$stage1" build/sultanc.new
        chmod 0755 build/sultanc.new
        mv -f build/sultanc.new build/sultanc
    fi
    printf '%s\n' "seed compiler" > build/sultanc.stamp
    say "no native backend for this host; build/sultanc is the seed compiler (targets x86_64-linux, aarch64-linux-gnu, arm64-darwin, x86_64-darwin, x86_64-windows-msvc, aarch64-windows-msvc, wasm32-wasi)"
    say "compiler: build/sultanc"
    exit 0
fi
if [ "$command" = seed-check ]; then
    seed_stage1
    "$stage1" compiler/sultanc/src/main.sn -O2 --backend=native --target=wasm32-wasi "$packages" \
        --module-source=sultanc_codegen_llvm.llvm_codegen=compiler/sultanc_codegen_llvm/src/unavailable.sn \
        -o "$seed_dir/sultanc.wasm"
    "$seed_dir/sultanc-wasm2c" --decompress bootstrap-wasm/seed/sultanc.wasm.zst "$seed_dir/sultanc.committed.wasm"
    if cmp -s "$seed_dir/sultanc.wasm" "$seed_dir/sultanc.committed.wasm"; then
        say "seed check: the committed seed is reproduced exactly (by Stage1)"
        exit 0
    fi
    printf '%s\n' "build: seed check: the current sources give a different seed (a seed bump: ./build.sh seed-update)" >&2
    exit 3
fi
cat build/bootstrap/sultanc-build.log >&2 2> /dev/null || true
fail "this host has no Native backend, and $driver_compiler cannot build the build driver for it:
  ./build.sh, ./build.sh bootstrap and ./build.sh seed-check work here with Stage1; everything else needs a compiler
  that has LLVM (--with=PATH, or build/sultanc: a cross-built or bootstrap/chain.sh compiler)"
