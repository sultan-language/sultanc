[العربية](../../ar/contributing/releases.md) | **English**

# Releases

A SultanC release is a set of prebuilt archives, one per host, built by CI from one tagged commit of
`master`. This page says what a release holds, how its version is set and how it is made.

## What a release holds

| Archive | Host |
| --- | --- |
| `sultanc-VERSION-x86_64-linux.tar.gz` | Linux x86_64 |
| `sultanc-VERSION-aarch64-linux-gnu.tar.gz` | Linux arm64 |
| `sultanc-VERSION-arm64-darwin.tar.gz` | macOS on Apple silicon |
| `sultanc-VERSION-x86_64-darwin.tar.gz` | macOS on Intel |
| `sultanc-VERSION-x86_64-windows-msvc.zip` | Windows x64 |

Each archive unpacks to one directory, `sultanc-VERSION-TARGET/`:

```text
bin/sultanc            the compiler
bin/supax              the package manager
bin/sultanc-analyzer   the language server (LSP)
library/               the standard library, found by the compiler next to bin/
library/vendor/        the packages it takes from the registry
LICENSE  README.md  INSTALL.txt
```

On Windows the programs end in `.exe`. Every host builds its own compiler on its own runner: the seed's
Stage1 builds the current sources once with the Native backend (`./build.sh --bootstrap=wasm` on Linux
and macOS, `.github/ci/windows.ps1 release` on Windows), so the archive carries no LLVM library; that
compiler then builds Supax and sultanc-analyzer. The release compilers of macOS on Intel and Windows have
not been run on those systems before their first CI run there. Beside the archives the release has one
`.sha256` per archive, `SHA256SUMS.txt` with all of them, and a build-provenance attestation of each
archive.

To install one: check it against `SHA256SUMS.txt`, unpack it and add its `bin/` to `PATH`
([README](../README.md#install)). `gh attestation verify ARCHIVE --repo sultan-language/sultanc` checks
that CI built it from the tagged commit.

### Names the install scripts rely on

The install scripts and package manifests build the download link
`https://github.com/sultan-language/sultanc/releases/latest/download/sultanc-VERSION-TARGET.tar.gz` (`.zip` on
Windows) from the system and architecture, so these stay fixed, and changing one needs the same change in
them:

- the five `TARGET` names of the table above: `x86_64-linux`, `aarch64-linux-gnu`, `arm64-darwin`,
  `x86_64-darwin`, `x86_64-windows-msvc`;
- the `.sha256` and `.requires` beside each archive;
- the top directory `sultanc-VERSION-TARGET/`.

`/releases/latest` never names a draft or a pre-release, so a `-rc.` tag does not reach the scripts.

### What an archive needs

`release.py package` reads it from the archive's own binaries and writes it to `INSTALL.txt` ("Requires")
and to `ARCHIVE.requires` beside the archive (`sultanc-VERSION-TARGET.tar.gz.requires`), one `key=value` a
line, for a script to check before it downloads:

| Key | Archive | Meaning |
| --- | --- | --- |
| `glibc` | Linux | the newest `GLIBC_` symbol version a program or library in it needs: the oldest glibc it runs on |
| `glibcxx` | Linux with libLLVM | the newest `GLIBCXX_` version the shipped libLLVM needs from libstdc++ |
| `libc` | Linux, static | `none`: no program in it needs glibc (SultanC's own linker builds them static), so any Linux of the architecture runs it; a key of its own, so a script that compares `glibc` versions finds none |
| `macos` | macOS | the newest `minos` of its Mach-O files: the oldest macOS it runs on |
| `msvc-runtime` | Windows | always `none`: the package step fails if a program or DLL imports the MSVC C runtime |

The file is never empty: GitHub refuses to upload an empty asset, so the package step fails instead when it finds
nothing an archive needs.

SultanC links no C runtime of its own on Windows, so the archive needs no Visual C++ Redistributable: its
programs import only Windows' own DLLs. (An archive that ships `LLVM-C.dll` builds it with the static runtime,
`CMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded`, `/MT`, for the same reason.)

### Finding the standard library after an install

The compiler finds `library/` beside its own file, with every link resolved: `<bin>/library`,
`<bin>/../library` or `<bin>/../lib/sultanc/library` ([Command line](../reference/command-line.md)). A
program reached through a link (Homebrew's `/opt/homebrew/bin/sultanc` →
`../Cellar/sultanc/VERSION/bin/sultanc`) therefore finds the library of the archive it came from, and a
project's own `library/` folder is never taken for std. Supax and sultanc-analyzer find the compiler and std
the same way (`std.env.executable`).

## Versions

One number covers the toolchain: `sultanc`, Supax and sultanc-analyzer of a release all have it. The
compiler's version is the `version` of each of its packages (`compiler/*/Supax.toml`), and every one must equal
the tag: `0.1.2` and the candidate `0.1.2-rc.1` both need `0.1.2`. Tags carry no `v` (as Rust's), and the release is named
`SultanC 0.1.2`. A release build stamps the version through the build driver's
`--release-version` ([Bootstrap](../internals/bootstrap.md#buildsh)); `sultanc --version` then prints the
tag's version, the first 12 hex digits of the commit and the backends:

```text
$ sultanc --lang=en --version
SultanC 0.1.2+<the first 12 hex digits of the commit>
backends: native
```

A development build says `development` instead of a number. Supax and sultanc-analyzer are built from
the commits that `.github/ci/components.toml` pins, one per repository, which the owner fills in for each
release.

## How a release is made

1. The release commit sets the version and the pinned components, and is promoted to `master` like
   every commit, so it is qualified.
2. The owner tags it `X.Y.Z-rc.N`, then `X.Y.Z` (no `v`). The tag starts `.github/workflows/release.yml`: it checks
   the tag, builds every archive from the tagged commit, installs each archive on a fresh runner of its system
   and runs the compiler, Supax and sultanc-analyzer from a new shell (`install-check`: the exact archives,
   never `/releases/latest`), waits for the owner's approval, and creates a
   **draft** release (a draft pre-release for `-rc.` tags). Its notes are the install steps followed by the
   notes GitHub generates from the changes since the last release; the owner edits them in the draft.
3. The owner checks the draft and publishes it. CI never publishes a release, pushes or moves a tag.

### A commit the full tier would not test again

A qualification tests one tree. A commit that changes nothing a qualification tests inherits the qualification of
the commit before it instead of running the full tier again (`.github/ci/evidence.sh`), so pinning a fixed Supax or
sultanc-analyzer commit, or changing how a release is gated, needs no new matrix before it is promoted and tagged.
The files it may change are `.github/ci/components.toml`, `docs/`, the top-level Markdown files, `LICENSE`,
`.gitignore`, and the files that only gate or package a release, which the full tier never runs:
`.github/ci/evidence.sh`, `.github/ci/release.py` and the workflows `release`, `promote`, `beta`, `stable` and
`security` (every run, a push to `main` included, lints them). The compiler, the standard library, the tests, both
bootstraps, `tools/`, `examples/`, `build.sh`, `Supax.toml`, `Supax.lock` and the CI that builds and tests them (`ci.yml`,
`plan.py`, the host scripts, `llvm.lock`, the `nightly` and `verify` schedules) are then the earlier commit's own,
which its full tier tested.

Changed files are followed only to the first parent, the branch's own previous commit: a merge into `stable` (by
`promote.yml` or a pull request) has the previous `stable` commit first, so a release commit inherits along
`stable`'s own line and never from a `beta` or `main` commit that differs from it. A parent with exactly the same
files passes its qualification on from either side, as a promotion merge does. The walk never reads a branch head;
it goes up to eight commits back to the nearest qualified one, and any other changed file, including a rename out
of one of those paths, needs the full tier as before. Only the qualification is inherited: the release still builds
Supax and sultanc-analyzer at the commits the tag pins, and `install-check` installs and runs every archive.

## See also

- [Bootstrap](../internals/bootstrap.md): how each host's compiler is built
- [Contributor guide](README.md)
