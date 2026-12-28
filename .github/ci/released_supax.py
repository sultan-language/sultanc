#!/usr/bin/env python3
"""The released Supax that builds the Supax of a release.

    released_supax.py HOST DIR

Downloads the archive that .github/ci/supax-release pins for HOST into DIR,
checks its SHA-256, unpacks it and prints the path of the package manager.
"""

import hashlib
import os
import shutil
import sys
import urllib.request


def main():
    host, out = sys.argv[1:]
    url, archives = None, {}
    with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "supax-release"), encoding="utf-8") as pins:
        for line in pins:
            fields = line.split()
            if not fields or fields[0].startswith("#"):
                continue
            if fields[0] == "url":
                url = fields[1]
            else:
                archives[fields[0]] = fields[1:]
    if host not in archives:
        sys.exit(f"supax-release names no Supax for {host}")
    name, sha256 = archives[host]
    os.makedirs(out, exist_ok=True)
    archive = os.path.join(out, name)
    with urllib.request.urlopen(f"{url}/{name}", timeout=60) as response, open(archive, "wb") as file:
        shutil.copyfileobj(response, file)
    with open(archive, "rb") as file:
        have = hashlib.sha256(file.read()).hexdigest()
    if have != sha256:
        sys.exit(f"{name}: the SHA-256 is {have}, not {sha256}")
    shutil.unpack_archive(archive, out)
    top = name.removesuffix(".zip").removesuffix(".tar.gz")
    print("/".join((out, top, "bin", "supax.exe" if "windows" in host else "supax")))


if __name__ == "__main__":
    main()
