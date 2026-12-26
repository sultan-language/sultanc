#!/usr/bin/env python3
"""The steps of a release (.github/workflows/release.yml; docs/en/contributing/releases.md).

  release.py version TAG
      The tag is X.Y.Z or X.Y.Z-rc.N (no v, as Rust's), and X.Y.Z is the
      version of every compiler package (compiler/*/Supax.toml).
      Outputs: version (the tag), base (X.Y.Z), prerelease (true for an -rc. tag).
  release.py components FILE
      The tools .github/ci/components.toml pins: a github.com repository and a
      full commit SHA each, never the placeholder. Outputs: supax_repo,
      supax_commit, analyzer_repo, analyzer_commit (repo as owner/name).
  release.py notes --version V --repo OWNER/NAME --tag TAG [--out FILE]
      The top of the release notes: how to install and check the archives.
      GitHub appends the notes it generates from the changes since the last
      release (release.yml asks for them); the owner edits the draft.
  release.py package --version V --target T --commit SHA --compiler PATH
                     --supax PATH --analyzer PATH --out DIR [--llvm]
      Lays out sultanc-V-T/ (bin/, library/, LICENSE, README.md,
      INSTALL.txt), packs it as DIR/sultanc-V-T.tar.gz (.zip for Windows)
      and writes DIR/<archive>.sha256 and DIR/<archive>.requires (what the
      archive needs from the system, read from its binaries: the newest glibc
      symbol version on Linux, or libc=none when its programs are static, the
      newest minos on macOS; never empty; on Windows the
      package fails if a program or DLL imports the MSVC C runtime, which a
      machine without the Visual C++ Redistributable lacks). With --llvm the compiler links libLLVM:
      the library is shipped with it (lib/ on Linux and macOS, bin/ on
      Windows) and the compiler's run path is set to find it there.
      Output: archive.
  release.py smoke ARCHIVE --stamp S --base B [--llvm]
      Unpacks ARCHIVE into a fresh directory and runs what it holds with no
      SultanC or LLVM variables set and from another directory: sultanc
      --version (the stamped version S and the backends), sultanc check, run
      and a native build of a program (then that program), supax --version
      (B), and the server's answer to an LSP initialize request
      (sultanc-analyzer, version B).
  release.py sums DIR --version V --targets T,T,...
      Every archive of V for those targets is in DIR, matches its .sha256 and
      has its .requires;
      writes DIR/SHA256SUMS.txt.

Run from the repository root. Outputs go to $GITHUB_OUTPUT (else stdout).
Standard library only (tomllib: Python 3.11 or newer).
"""

import argparse
import glob
import gzip
import hashlib
import json
import os
import re
import shutil
import stat
import subprocess
import sys
import tarfile
import tempfile
import threading
import time
import zipfile

PLACEHOLDER = "0" * 40
TAG = re.compile(r"^(\d+\.\d+\.\d+)(-rc\.\d+)?$")
SHA = re.compile(r"^[0-9a-f]{40}$")
REPO = re.compile(r"^https://github\.com/([A-Za-z0-9_.-]+)/([A-Za-z0-9_.-]+?)(?:\.git)?/?$")
COMPONENTS = (("supax", "supax"), ("sultanc-analyzer", "analyzer"))
# What the smoke check removes from the environment, so the unpacked tree has
# to stand on its own.
UNSET = ("SULTANC_STD", "SULTANC", "SULTANC_LINKER", "LLVM_CONFIG", "SULTANC_LLVM_LIBRARY",
         "LD_LIBRARY_PATH", "DYLD_LIBRARY_PATH", "DYLD_FALLBACK_LIBRARY_PATH")


class Failure(Exception):
    pass


def output(**values):
    text = "".join(f"{k}={v}\n" for k, v in values.items())
    path = os.environ.get("GITHUB_OUTPUT")
    if path:
        with open(path, "a", encoding="utf-8") as f:
            f.write(text)
    sys.stdout.write(text)


def summary(text):
    path = os.environ.get("GITHUB_STEP_SUMMARY")
    if path:
        with open(path, "a", encoding="utf-8") as f:
            f.write(text + "\n")


def load_toml(path):
    import tomllib
    try:
        with open(path, "rb") as f:
            return tomllib.load(f)
    except FileNotFoundError:
        raise Failure(f"{path} does not exist")
    except tomllib.TOMLDecodeError as e:
        raise Failure(f"{path} is not valid TOML: {e}")


def package_version(path):
    version = load_toml(path).get("package", {}).get("version")
    if not isinstance(version, str) or not version:
        raise Failure(f"{path} has no [package] version")
    return version


# --- version ------------------------------------------------------------------------


def cmd_version(args):
    match = TAG.match(args.tag)
    if not match:
        raise Failure(f"tag {args.tag!r} is not a release tag: X.Y.Z or X.Y.Z-rc.N (no v)")
    base = match.group(1)
    paths = sorted(glob.glob("compiler/*/Supax.toml"))
    if "compiler/sultanc/Supax.toml" not in paths:
        raise Failure("compiler/sultanc/Supax.toml does not exist")
    for path in paths:
        version = package_version(path)
        if version != base:
            raise Failure(f"{path} says version {version!r}, the tag {args.tag} needs {base!r}: "
                          f"set version = \"{base}\" in it")
    prerelease = match.group(2) is not None
    output(version=args.tag, base=base, prerelease=json.dumps(prerelease))


# --- components ---------------------------------------------------------------------


def cmd_components(args):
    data = load_toml(args.file)
    names = [name for name, _ in COMPONENTS]
    extra = sorted(set(data) - set(names))
    if extra:
        raise Failure(f"{args.file}: unexpected tables {extra} (only {names})")
    values = {}
    for name, key in COMPONENTS:
        table = data.get(name)
        if not isinstance(table, dict):
            raise Failure(f"{args.file}: no [{name}] table")
        repo = table.get("repo", "")
        commit = table.get("commit", "")
        match = REPO.match(repo) if isinstance(repo, str) else None
        if not match:
            raise Failure(f"{args.file}: {name}.repo must be https://github.com/OWNER/NAME, not {repo!r}")
        if commit == PLACEHOLDER:
            raise Failure(f"{args.file}: {name}.commit is still the placeholder: fill in the full SHA of the "
                          f"{name} commit this release ships (docs/en/contributing/releases.md)")
        if not isinstance(commit, str) or not SHA.match(commit):
            raise Failure(f"{args.file}: {name}.commit must be a full 40-character lowercase SHA, not {commit!r}")
        values[f"{key}_repo"] = f"{match.group(1)}/{match.group(2)}"
        values[f"{key}_url"] = f"https://github.com/{match.group(1)}/{match.group(2)}"
        values[f"{key}_commit"] = commit
    output(**values)


# --- notes --------------------------------------------------------------------------


def cmd_notes(args):
    match = TAG.match(args.version)
    if not match:
        raise Failure(f"{args.version!r} is not a release version")
    text = (
        "### Install\n\n"
        "Download the archive for your platform, check it against `SHA256SUMS.txt` "
        "(`sha256sum -c SHA256SUMS.txt --ignore-missing`), unpack it and add its `bin/` to `PATH`. "
        f"`INSTALL.txt` in the archive has the steps. Each archive carries a build-provenance attestation: "
        f"`gh attestation verify <archive> --repo {args.repo}`.\n"
    )
    if args.out:
        with open(args.out, "w", encoding="utf-8") as f:
            f.write(text)
    else:
        sys.stdout.write(text)


# --- package ------------------------------------------------------------------------


def run(command, **kwargs):
    print("+ " + " ".join(command), flush=True)
    return subprocess.run(command, check=True, **kwargs)


def capture(command):
    return subprocess.run(command, check=True, capture_output=True, text=True).stdout


def tracked(root, paths):
    """The files git tracks under paths (the checkout of the tagged commit)."""
    out = subprocess.run(["git", "-C", root, "ls-files", "-z", "--", *paths],
                         check=True, capture_output=True).stdout
    files = [p for p in out.decode("utf-8").split("\0") if p]
    if not files:
        raise Failure(f"git tracks none of {paths}")
    return files


def ship_library(root, directory):
    """library/ with the packages it takes from the registry in library/vendor/,
    and a package graph that names them there."""
    for path in tracked(root, ["library"]):
        install(os.path.join(root, path), os.path.join(directory, path), 0o644)
    import tomllib
    source = os.path.join(root, "library")
    with open(os.path.join(source, "package-graph.toml"), encoding="utf-8") as f:
        graph = f.read()
    for package in tomllib.loads(graph)["package"]:
        sources = package["source_root"]
        if not sources.startswith("../"):
            continue
        fetched, vendored = os.path.dirname(sources), "vendor/" + package["id"]
        for folder, folders, names in os.walk(os.path.join(source, fetched)):
            folders[:] = [n for n in folders if n not in (".git", ".github", "tests", "build")]
            for name in names:
                path = os.path.join(folder, name)
                install(path, os.path.join(directory, "library", vendored,
                                           os.path.relpath(path, os.path.join(source, fetched))), 0o644)
        graph = graph.replace(f'"{sources}"', f'"{vendored}/{os.path.basename(sources)}"')
    with open(os.path.join(directory, "library", "package-graph.toml"), "w", encoding="utf-8", newline="\n") as f:
        f.write(graph)


def install(source, destination, mode):
    os.makedirs(os.path.dirname(destination), exist_ok=True)
    shutil.copyfile(source, destination)
    os.chmod(destination, mode)


def llvm_library(root, windows):
    """The libLLVM the compiler build/sultanc links: Windows' LLVM-C.dll
    beside it (windows.ps1 chain), else the library the build driver recorded
    in build/sultanc.stamp ("llvm yes PATH")."""
    if windows:
        path = os.path.join(root, "build", "LLVM-C.dll")
        if not os.path.isfile(path):
            raise Failure(f"no {path}: the Windows compiler imports LLVM-C.dll (windows.ps1 chain copies it)")
        return path
    stamp = os.path.join(root, "build", "sultanc.stamp")
    try:
        with open(stamp, encoding="utf-8") as f:
            for line in f:
                if line.startswith("llvm yes "):
                    path = line[len("llvm yes "):].strip()
                    if os.path.isfile(path):
                        return os.path.realpath(path)
                    raise Failure(f"{stamp} names {path}, which does not exist")
    except FileNotFoundError:
        pass
    raise Failure(f"{stamp} records no libLLVM: build/sultanc was not built --enable-llvm")


def ship_llvm(root, directory, windows):
    """Ships the compiler's libLLVM in the archive and points the compiler's
    run path at it. The compiler records the directory of the libLLVM it was
    linked with as its run path (compiler/sultanc_link/src/dependency/llvm.sn), which is
    the SDK on the build machine."""
    library = llvm_library(root, windows)
    compiler = os.path.join(directory, "bin", "sultanc.exe" if windows else "sultanc")
    if windows:
        # The loader looks in the executable's directory first.
        install(library, os.path.join(directory, "bin", "LLVM-C.dll"), 0o755)
        return "bin/LLVM-C.dll"
    if sys.platform == "darwin":
        # The name the compiler loads it by (its LC_ID_DYLIB, @rpath/...).
        ident = capture(["otool", "-D", library]).splitlines()[-1].strip()
        name = os.path.basename(ident)
        install(library, os.path.join(directory, "lib", name), 0o755)
        rpaths = re.findall(r"cmd LC_RPATH\n\s+cmdsize \d+\n\s+path (.+?) \(offset", capture(["otool", "-l", compiler]))
        new = "@executable_path/../lib"
        if rpaths:
            # Replace the build machine's path in place (the new one is shorter).
            run(["install_name_tool", "-rpath", rpaths[0], new, compiler])
            for old in rpaths[1:]:
                run(["install_name_tool", "-delete_rpath", old, compiler])
        else:
            run(["install_name_tool", "-add_rpath", new, compiler])
        return f"lib/{name}"
    # Linux: the name it is loaded by is its DT_SONAME.
    name = capture(["patchelf", "--print-soname", library]).strip() or os.path.basename(library)
    install(library, os.path.join(directory, "lib", name), 0o755)
    run(["patchelf", "--set-rpath", "$ORIGIN/../lib", compiler])
    return f"lib/{name}"


# --- what an archive needs from the system ------------------------------------------

# The MSVC C runtime's DLLs: a program importing one fails to start on a
# machine without the Visual C++ Redistributable (or the Universal CRT).
MSVC_RUNTIME = re.compile(r"^(vcruntime|msvcp|msvcr|concrt|vccorlib|ucrtbase|api-ms-win-crt-)", re.IGNORECASE)


def files_under(directory):
    for base, _, names in os.walk(directory):
        for name in sorted(names):
            yield os.path.join(base, name)


def version_text(version):
    return ".".join(str(part) for part in version)


def elf_needs(paths):
    """The newest GLIBC_ and GLIBCXX_ symbol versions the ELF files name: the
    version needs of their dynamic sections (their names are in .dynstr)."""
    newest = {}
    for path in paths:
        with open(path, "rb") as f:
            data = f.read()
        if data[:4] != b"\x7fELF":
            continue
        for match in re.finditer(rb"(?<=\x00)(GLIBC|GLIBCXX)_(\d+(?:\.\d+)+)(?=\x00)", data):
            name = match.group(1).decode()
            version = tuple(int(part) for part in match.group(2).split(b"."))
            newest[name] = max(newest.get(name, (0,)), version)
    return {name.lower(): version_text(version) for name, version in sorted(newest.items())}


def macho_minos(paths):
    """The newest minimum macOS version of the 64-bit Mach-O files: their
    LC_BUILD_VERSION minos, or LC_VERSION_MIN_MACOSX."""
    newest = None
    for path in paths:
        with open(path, "rb") as f:
            data = f.read()
        if data[:4] != b"\xcf\xfa\xed\xfe":
            continue
        ncmds = int.from_bytes(data[16:20], "little")
        offset = 32
        for _ in range(ncmds):
            cmd = int.from_bytes(data[offset:offset + 4], "little")
            size = int.from_bytes(data[offset + 4:offset + 8], "little")
            encoded = None
            if cmd == 0x32:  # LC_BUILD_VERSION: platform, minos
                encoded = int.from_bytes(data[offset + 12:offset + 16], "little")
            elif cmd == 0x24:  # LC_VERSION_MIN_MACOSX: version
                encoded = int.from_bytes(data[offset + 8:offset + 12], "little")
            if encoded is not None:
                version = (encoded >> 16, (encoded >> 8) & 0xFF, encoded & 0xFF)
                newest = max(newest or version, version)
            if size == 0:
                break
            offset += size
    if newest is None:
        return {}
    major, minor, patch = newest
    return {"macos": f"{major}.{minor}" + (f".{patch}" if patch else "")}


def pe_imports(path):
    """The DLLs a PE file imports, through its import and delay-import
    directories."""
    with open(path, "rb") as f:
        data = f.read()
    if data[:2] != b"MZ":
        return []
    pe = int.from_bytes(data[0x3C:0x40], "little")
    if data[pe:pe + 4] != b"PE\x00\x00":
        return []
    coff = pe + 4
    sections = int.from_bytes(data[coff + 2:coff + 4], "little")
    optional_size = int.from_bytes(data[coff + 16:coff + 18], "little")
    optional = coff + 20
    directories = optional + (112 if int.from_bytes(data[optional:optional + 2], "little") == 0x20B else 96)
    table = optional + optional_size
    spans = []
    for i in range(sections):
        entry = table + 40 * i
        virtual_size = int.from_bytes(data[entry + 8:entry + 12], "little")
        address = int.from_bytes(data[entry + 12:entry + 16], "little")
        raw_size = int.from_bytes(data[entry + 16:entry + 20], "little")
        raw = int.from_bytes(data[entry + 20:entry + 24], "little")
        spans.append((address, max(virtual_size, raw_size), raw))

    def at(rva):
        for address, size, raw in spans:
            if address <= rva < address + size:
                return raw + rva - address
        return None

    def name_at(rva):
        start = at(rva)
        if start is None:
            return None
        end = data.index(b"\x00", start)
        return data[start:end].decode("ascii", "replace")

    names = []
    for index, entry_size, name_field in ((1, 20, 12), (13, 32, 4)):
        rva = int.from_bytes(data[directories + 8 * index:directories + 8 * index + 4], "little")
        start = at(rva) if rva else None
        while start is not None and any(data[start:start + entry_size]):
            name = name_at(int.from_bytes(data[start + name_field:start + name_field + 4], "little"))
            if name:
                names.append(name)
            start += entry_size
    return names


def requirements(directory, windows):
    """What the unpacked archive needs from the system, as key=value lines."""
    paths = list(files_under(directory))
    if windows:
        runtime = sorted({dll for path in paths for dll in pe_imports(path) if MSVC_RUNTIME.match(dll)})
        if runtime:
            raise Failure("the Windows archive imports the MSVC C runtime ("
                          + ", ".join(runtime) + "), which a machine without the Visual C++ "
                          "Redistributable lacks: link it statically (/MT)")
        return {"msvc-runtime": "none"}
    needs = {**elf_needs(paths), **macho_minos(paths)}
    if "glibc" not in needs and any(is_elf(path) for path in paths):
        # Static programs (SultanC's own ELF linker) name no glibc version:
        # any Linux of the architecture runs them. A key of its own, so a
        # script that compares glibc versions still finds none to compare.
        needs["libc"] = "none"
    return needs


def is_elf(path):
    with open(path, "rb") as f:
        return f.read(4) == b"\x7fELF"


def requirements_text(needs):
    """The archive's needs, as INSTALL.txt states them."""
    lines = []
    if "glibc" in needs:
        lines.append(f"Linux with glibc {needs['glibc']} or newer")
    if "glibcxx" in needs:
        lines.append(f"libstdc++ with GLIBCXX {needs['glibcxx']} or newer")
    if needs.get("libc") == "none":
        lines.append("any Linux of this architecture (the programs are static: no glibc)")
    if "macos" in needs:
        lines.append(f"macOS {needs['macos']} or newer")
    if needs.get("msvc-runtime") == "none":
        lines.append("no Visual C++ Redistributable (the programs link no MSVC C runtime)")
    return lines


def install_text(version, target, commit, archive, llvm, needs):
    """INSTALL.txt: what the archive holds, what it needs from the system and
    how to install it, for its platform, in English and Arabic."""
    windows = "windows" in target
    exe = ".exe" if windows else ""
    rows = [
        (f"bin/sultanc{exe}", "the compiler"),
        (f"bin/supax{exe}", "the package manager"),
        (f"bin/sultanc-analyzer{exe}", "the language server (LSP) for editors"),
        ("library/", "the standard library: the compiler finds it next to bin/"),
    ]
    if llvm:
        rows.append((llvm, "the LLVM library of the compiler's LLVM backend"
                     + ("" if windows or "darwin" in target else " (it needs zlib, zstd and libxml2)")))
    rows.append(("LICENSE, README.md", ""))
    width = max(len(path) for path, _ in rows) + 3
    contents = "".join(f"  {path.ljust(width)}{what}".rstrip() + "\n" for path, what in rows)
    if windows:
        check = (f"     Get-FileHash {archive}\n"
                 "     (in PowerShell; the hash must be the one SHA256SUMS.txt gives for it)\n")
        path = ("     Settings > System > About > Advanced system settings > Environment Variables:\n"
                f"     add the full path of sultanc-{version}-{target}\\bin to your user Path\n")
    else:
        tool = "shasum -a 256" if "darwin" in target else "sha256sum"
        check = f"     {tool} -c SHA256SUMS.txt --ignore-missing\n"
        path = (f'     export PATH="$HOME/sultanc-{version}-{target}/bin:$PATH"\n'
                "     (in ~/.profile or ~/.zshrc, so that new terminals have it)\n")
    needed = requirements_text(needs)
    requires = ("Requires\n" + "".join(f"  {line}\n" for line in needed) + "\n") if needed else ""
    return (
        f"SultanC {version} ({target})\n"
        f"commit {commit}\n\n"
        f"{contents}\n"
        f"{requires}"
        "Install\n"
        "  1. Check the archive against SHA256SUMS.txt from the same release:\n"
        f"{check}"
        "  2. Unpack it anywhere, for example in your home directory, and keep\n"
        "     library/ next to bin/.\n"
        "  3. Add its bin/ directory to PATH:\n"
        f"{path}"
        "  4. Open a new terminal and run: sultanc --version\n\n"
        "The build provenance of the archive can be checked with the GitHub CLI:\n"
        f"  gh attestation verify {archive} --repo sultan-language/sultanc\n\n"
        "To build from source instead, see README.md (\"Install\").\n\n"
        "التثبيت\n"
        "  1. تحقق من الأرشيف بالملف SHA256SUMS.txt من الإصدار نفسه (الأمر أعلاه).\n"
        "  2. فك الأرشيف في أي مكان، واترك library/ بجوار bin/: منه يقرأ المترجم مكتبته القياسية.\n"
        "  3. أضف المجلد bin/ إلى PATH، ثم افتح نافذة طرفية جديدة وشغّل: sultanc --version\n"
    )


def add_tar(tar, path, arcname, mtime):
    info = tar.gettarinfo(path, arcname)
    info.uid = info.gid = 0
    info.uname = info.gname = ""
    info.mtime = mtime
    if info.isfile():
        with open(path, "rb") as f:
            tar.addfile(info, f)
    else:
        tar.addfile(info)


def pack(directory, archive, windows, mtime):
    parent = os.path.dirname(directory)
    entries = []
    for current, subdirectories, files in os.walk(directory):
        subdirectories.sort()
        entries.append(current)
        entries += [os.path.join(current, name) for name in sorted(files)]
    if windows:
        stamp = tuple(time.gmtime(max(mtime, 315532800))[:6])
        with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
            for path in entries:
                name = os.path.relpath(path, parent).replace(os.sep, "/")
                if os.path.isdir(path):
                    info = zipfile.ZipInfo(name + "/", stamp)
                    info.external_attr = (0o40755 << 16) | 0x10
                    z.writestr(info, b"")
                else:
                    info = zipfile.ZipInfo(name, stamp)
                    info.external_attr = (stat.S_IMODE(os.stat(path).st_mode) | stat.S_IFREG) << 16
                    info.compress_type = zipfile.ZIP_DEFLATED
                    with open(path, "rb") as f:
                        z.writestr(info, f.read())
        return
    with open(archive, "wb") as raw:
        with gzip.GzipFile(filename="", mode="wb", fileobj=raw, mtime=mtime, compresslevel=9) as gz:
            with tarfile.open(fileobj=gz, mode="w", format=tarfile.PAX_FORMAT) as tar:
                for path in entries:
                    add_tar(tar, path, os.path.relpath(path, parent), mtime)


def sha256(path):
    digest = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            digest.update(block)
    return digest.hexdigest()


def cmd_package(args):
    root = os.getcwd()
    windows = "windows" in args.target
    exe = ".exe" if windows else ""
    name = f"sultanc-{args.version}-{args.target}"
    os.makedirs(args.out, exist_ok=True)
    directory = os.path.join(args.out, name)
    shutil.rmtree(directory, ignore_errors=True)
    os.makedirs(os.path.join(directory, "bin"))
    for source, binary in ((args.compiler, "sultanc"), (args.supax, "supax"), (args.analyzer, "sultanc-analyzer")):
        # A program built with -o NAME on Windows may or may not carry .exe.
        candidates = [source, source + ".exe"] if windows and not source.endswith(".exe") else [source]
        found = next((c for c in candidates if os.path.isfile(c)), None)
        if not found:
            raise Failure(f"no {source}: {binary} was not built")
        install(found, os.path.join(directory, "bin", binary + exe), 0o755)
    shipped = ship_llvm(root, directory, windows) if args.llvm else ""
    ship_library(root, directory)
    for path in ("LICENSE", "README.md"):
        install(os.path.join(root, path), os.path.join(directory, path), 0o644)
    archive_name = name + (".zip" if windows else ".tar.gz")
    needs = requirements(directory, windows)
    with open(os.path.join(directory, "INSTALL.txt"), "w", encoding="utf-8", newline="\n") as f:
        f.write(install_text(args.version, args.target, args.commit, archive_name, shipped, needs))
    mtime = int(os.environ.get("SOURCE_DATE_EPOCH") or 0) or int(time.time())
    archive = os.path.join(args.out, archive_name)
    pack(directory, archive, windows, mtime)
    shutil.rmtree(directory)
    with open(archive + ".sha256", "w", encoding="utf-8", newline="\n") as f:
        f.write(f"{sha256(archive)}  {archive_name}\n")
    # Beside the archive, for the install scripts to check before they
    # download it (docs/en/contributing/releases.md, "What an archive needs").
    # Never empty: GitHub refuses to upload an empty asset (HTTP 400, Bad
    # Content-Length), so the release would fail at its last step.
    if not needs:
        raise Failure(f"nothing found that {archive_name} needs from the system: its .requires would be empty")
    with open(archive + ".requires", "w", encoding="utf-8", newline="\n") as f:
        f.writelines(f"{key}={value}\n" for key, value in needs.items())
    summary(f"- `{archive_name}` needs: " + (", ".join(requirements_text(needs)) or "nothing listed"))
    summary(f"- `{archive_name}`: {os.path.getsize(archive) // 1024} KiB, sha256 `{sha256(archive)}`")
    output(archive=archive.replace(os.sep, "/"))


# --- smoke --------------------------------------------------------------------------


def unpack(archive, into):
    if archive.endswith(".zip"):
        with zipfile.ZipFile(archive) as z:
            z.extractall(into)
            for info in z.infolist():
                mode = info.external_attr >> 16
                if mode and not info.is_dir():
                    os.chmod(os.path.join(into, info.filename), stat.S_IMODE(mode))
    else:
        with tarfile.open(archive) as tar:
            if hasattr(tarfile, "data_filter"):
                tar.extractall(into, filter="data")
            else:
                tar.extractall(into)
    roots = os.listdir(into)
    if len(roots) != 1:
        raise Failure(f"{archive} must hold one directory, not {roots}")
    return os.path.join(into, roots[0])


def clean_environment():
    env = {k: v for k, v in os.environ.items() if k not in UNSET}
    env["PATH"] = os.pathsep.join(p for p in env.get("PATH", "").split(os.pathsep) if "llvm-sdk" not in p)
    env["SULTANC_CACHE"] = "off"
    return env


def check_run(command, cwd, env, expect=(), timeout=600):
    print("+ " + " ".join(command), flush=True)
    try:
        result = subprocess.run(command, cwd=cwd, env=env, capture_output=True, timeout=timeout)
    except subprocess.TimeoutExpired:
        raise Failure(f"{command[0]} did not finish in {timeout} s")
    text = result.stdout.decode("utf-8", "replace") + result.stderr.decode("utf-8", "replace")
    print(text, end="" if text.endswith("\n") else "\n")
    if result.returncode != 0:
        raise Failure(f"{' '.join(command)} exited with {result.returncode}")
    for needle in expect:
        if needle not in text:
            raise Failure(f"{' '.join(command)} does not say {needle!r}")
    return text


def lsp_initialize(server, cwd, env, timeout=180):
    """Sends an LSP initialize request, waits for its answer, then shuts the
    server down. Returns the serverInfo of the answer."""
    # Its log goes to a file, so a talkative server never blocks on a full pipe.
    log = tempfile.TemporaryFile()
    process = subprocess.Popen([server], cwd=cwd, env=env, stdin=subprocess.PIPE,
                               stdout=subprocess.PIPE, stderr=log)

    def send(message):
        body = json.dumps(message).encode("utf-8")
        process.stdin.write(b"Content-Length: %d\r\n\r\n" % len(body) + body)
        process.stdin.flush()

    answer = {}

    def read():
        while True:
            headers = {}
            while True:
                line = process.stdout.readline()
                if not line:
                    return
                line = line.strip()
                if not line:
                    break
                key, _, value = line.decode("ascii", "replace").partition(":")
                headers[key.strip().lower()] = value.strip()
            length = int(headers.get("content-length", "0"))
            message = json.loads(process.stdout.read(length).decode("utf-8"))
            if message.get("id") == 1 and ("result" in message or "error" in message):
                answer.update(message)
                return

    reader = threading.Thread(target=read, daemon=True)
    reader.start()
    try:
        send({"jsonrpc": "2.0", "id": 1, "method": "initialize",
              "params": {"processId": None, "rootUri": None, "capabilities": {}}})
        reader.join(timeout)
        if not answer:
            raise Failure(f"{server} did not answer initialize within {timeout} s")
        if "error" in answer:
            raise Failure(f"{server} answered initialize with an error: {answer['error']}")
        send({"jsonrpc": "2.0", "method": "initialized", "params": {}})
        send({"jsonrpc": "2.0", "id": 2, "method": "shutdown"})
        send({"jsonrpc": "2.0", "method": "exit"})
        try:
            process.wait(30)
        except subprocess.TimeoutExpired:
            raise Failure(f"{server} did not exit after shutdown and exit")
    finally:
        if process.poll() is None:
            process.kill()
            process.wait()
        log.seek(0)
        stderr = log.read().decode("utf-8", "replace")
        log.close()
        if stderr:
            print(stderr)
    return answer.get("result", {}).get("serverInfo", {})


def cmd_smoke(args):
    work = tempfile.mkdtemp(prefix="sultanc-release-", dir=os.environ.get("RUNNER_TEMP"))
    tree = unpack(args.archive, os.path.join(work, "unpacked"))
    exe = ".exe" if args.archive.endswith(".zip") else ""
    binary = os.path.join(tree, "bin", "sultanc" + exe)
    env = clean_environment()
    elsewhere = os.path.join(work, "project")
    os.makedirs(elsewhere)
    backends = ["native"] + (["llvm"] if args.llvm else [])
    text = check_run([binary, "--version"], elsewhere, env, [args.stamp, *backends])
    shutil.copyfile(os.path.join("examples", "en", "basics", "hello.sn"), os.path.join(elsewhere, "hello.sn"))
    check_run([binary, "check", "hello.sn"], elsewhere, env)
    check_run([binary, "run", "hello.sn"], elsewhere, env)
    program = os.path.join(elsewhere, "hello" + exe)
    check_run([binary, "hello.sn", "-o", program], elsewhere, env)
    check_run([program], elsewhere, env)
    supax = check_run([os.path.join(tree, "bin", "supax" + exe), "--version"], elsewhere, env, [args.base])
    info = lsp_initialize(os.path.join(tree, "bin", "sultanc-analyzer" + exe), elsewhere, env)
    print(f"sultanc-analyzer serverInfo: {info}")
    if info.get("name") != "sultanc-analyzer" or info.get("version") != args.base:
        raise Failure(f"sultanc-analyzer reports {info}, not sultanc-analyzer {args.base}: "
                      f".github/ci/components.toml must pin its {args.base} commit")
    summary(f"- `{os.path.basename(args.archive)}`: `{text.splitlines()[0].strip()}`, "
            f"supax `{supax.strip().splitlines()[0]}`, sultanc-analyzer `{info['version']}`")
    shutil.rmtree(work, ignore_errors=True)


# --- sums ---------------------------------------------------------------------------


def cmd_sums(args):
    lines = []
    for target in [t for t in args.targets.split(",") if t]:
        name = f"sultanc-{args.version}-{target}" + (".zip" if "windows" in target else ".tar.gz")
        path = os.path.join(args.dir, name)
        if not os.path.isfile(path):
            raise Failure(f"no {name} in {args.dir}")
        digest = sha256(path)
        try:
            with open(path + ".sha256", encoding="utf-8") as f:
                recorded = f.read().split()
        except FileNotFoundError:
            raise Failure(f"no {name}.sha256 in {args.dir}")
        if recorded != [digest, name]:
            raise Failure(f"{name}.sha256 says {recorded}, the file's SHA-256 is {digest}")
        if not os.path.isfile(path + ".requires"):
            raise Failure(f"no {name}.requires in {args.dir}")
        lines.append(f"{digest}  {name}\n")
    if not lines:
        raise Failure("no targets")
    with open(os.path.join(args.dir, "SHA256SUMS.txt"), "w", encoding="utf-8", newline="\n") as f:
        f.writelines(sorted(lines, key=lambda line: line.split()[1]))
    sys.stdout.writelines(lines)


def main():
    # What the tools print (the compiler's Arabic --version, the language
    # server's log) is UTF-8, and so is a job log; a Windows runner's console
    # code page (cp1252) cannot encode Arabic, so print failed after the
    # compiler had run correctly.
    for stream in (sys.stdout, sys.stderr):
        stream.reconfigure(encoding="utf-8", errors="replace")
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    p = commands.add_parser("version")
    p.add_argument("tag")
    p.set_defaults(run=cmd_version)
    p = commands.add_parser("components")
    p.add_argument("file")
    p.set_defaults(run=cmd_components)
    p = commands.add_parser("notes")
    p.add_argument("--version", required=True)
    p.add_argument("--repo", required=True)
    p.add_argument("--tag", required=True)
    p.add_argument("--out")
    p.set_defaults(run=cmd_notes)
    p = commands.add_parser("package")
    for option in ("--version", "--target", "--commit", "--compiler", "--supax", "--analyzer", "--out"):
        p.add_argument(option, required=True)
    p.add_argument("--llvm", action="store_true")
    p.set_defaults(run=cmd_package)
    p = commands.add_parser("smoke")
    p.add_argument("archive")
    p.add_argument("--stamp", required=True)
    p.add_argument("--base", required=True)
    p.add_argument("--llvm", action="store_true")
    p.set_defaults(run=cmd_smoke)
    p = commands.add_parser("sums")
    p.add_argument("dir")
    p.add_argument("--version", required=True)
    p.add_argument("--targets", required=True)
    p.set_defaults(run=cmd_sums)
    args = parser.parse_args()
    try:
        args.run(args)
    except (Failure, subprocess.CalledProcessError, OSError) as e:
        print(f"::error title=release::{e}")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
