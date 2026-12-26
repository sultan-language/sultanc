#!/usr/bin/env python3
"""Generate SultanC Unicode 18.0.0 data from the Unicode Consortium UCD.

The generator consumes *only* the pinned UCD and never Python's unicodedata,
ICU, or the host OS Unicode database. Numeric vectors are initialized once at
module scope.

Usage:
    python3 tools/generate/generate_unicode.py --ucd /path/to/18.0.0/ucd

Normative source: https://www.unicode.org/Public/18.0.0/ucd/
UAX #15: https://www.unicode.org/reports/tr15/
UAX #44: https://www.unicode.org/reports/tr44/
"""
from __future__ import annotations

import argparse
from collections import defaultdict
from hashlib import sha256
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "library/core/src/unicode/unicode_data"
VERSION = "18.0.0"

PROPERTIES = ("Alphabetic", "Numeric", "Uppercase", "Lowercase", "White_Space", "Cased", "Case_Ignorable", "Grapheme_Extend", "Default_Ignorable_Code_Point", "Format_Control", "Unassigned")


def require(ucd: Path, filename: str) -> tuple[str, bytes]:
    path = ucd / filename
    if not path.is_file():
        raise FileNotFoundError(f"Unicode {VERSION} input missing: {path}")
    raw = path.read_bytes()
    if not raw or b"\0" in raw:
        raise ValueError(f"invalid empty/binary UCD input: {filename}")
    text = raw.decode("utf-8-sig")
    header = re.search(r"^#\s*\S+?-(\d+\.\d+\.\d+)\.txt", text[:1000], re.M)
    if header and header.group(1) != VERSION:
        raise ValueError(f"{filename}: mixed UCD version {header.group(1)}")
    return text, raw


def intervals(text: str, name: str) -> list[tuple[int, int]]:
    result = []
    for lineno, line in enumerate(text.splitlines(), 1):
        body = line.partition("#")[0].strip()
        if not body:
            continue
        fields = [x.strip() for x in body.split(";")]
        if len(fields) < 2:
            raise ValueError(f"{name}:{lineno}: missing property")
        cp = fields[0].split("..")
        if len(cp) not in (1, 2):
            raise ValueError(f"{name}:{lineno}: malformed range")
        try:
            start, end = int(cp[0], 16), int(cp[-1], 16)
        except ValueError as exc:
            raise ValueError(f"{name}:{lineno}: nonhex code point") from exc
        if start > end or end > 0x10FFFF:
            raise ValueError(f"{name}:{lineno}: invalid range")
        result.append((start, end, fields[1]))
    return result


HEADER = (f"// Written by tools/generate/generate_unicode.py from Unicode {VERSION}; see SOURCE_SHA256.txt.\n")


def numeric_vector(name: str, numbers, width=32):
    # Top-level vectors are static *source declarations*, not runtime strings.
    rows = []
    values = [str(x) for x in numbers]
    for i in range(0, len(values), 16):
        rows.append("    " + ", ".join(values[i:i + 16]) + ("," if i + 16 < len(values) else ""))
    return (f"عام ليكن {name}: متجه ط{width} = [\n" + "\n".join(rows) + "\n];\n")


def emit(name, *chunks):
    (OUT / name).write_text(HEADER + "\n".join(chunks), encoding="utf-8")


def parse_unicode_data(text):
    data = {}
    opened = None
    for lineno, line in enumerate(text.splitlines(), 1):
        fields = line.split(";")
        if len(fields) != 15:
            raise ValueError(f"UnicodeData.txt:{lineno}: expected 15 columns")
        cp = int(fields[0], 16)
        if cp > 0x10FFFF or cp in data:
            raise ValueError(f"UnicodeData.txt:{lineno}: invalid or repeated scalar")
        if fields[1].endswith(", First>"):
            if opened is not None:
                raise ValueError("nested UnicodeData range")
            opened = (cp, fields)
            continue
        if fields[1].endswith(", Last>"):
            if opened is None or cp <= opened[0]:
                raise ValueError("unmatched UnicodeData range")
            for v in range(opened[0], cp + 1):
                data[v] = opened[1]
            opened = None
            continue
        if opened is not None:
            raise ValueError("unterminated UnicodeData range")
        data[cp] = fields
    if opened is not None:
        raise ValueError("unterminated UnicodeData range")
    return data


def parse_mappings(text, kind):
    result = {}
    for lineno, raw in enumerate(text.splitlines(), 1):
        part = raw.partition("#")[0].strip()
        if not part:
            continue
        fields = [x.strip() for x in part.split(";")]
        if kind == "fold":
            if len(fields) != 4 or fields[1] not in ("C", "F", "S", "T"):
                raise ValueError(f"CaseFolding.txt:{lineno}: invalid entry")
            if fields[1] == "T":
                continue  # Turkic locale fold is NOT the default fold.
            cp = int(fields[0], 16)
            result.setdefault(cp, {})[fields[1]] = tuple(int(x, 16) for x in fields[2].split())
        else:
            if len(fields) not in (5, 6):  # a condition adds a field
                raise ValueError(f"SpecialCasing.txt:{lineno}: invalid entry")
            cp = int(fields[0], 16)
            # Locale-sensitive mappings are intentionally not added to default tables.
            # Final_Sigma is handled by Unicode's text casing algorithm.
            if fields[4] and fields[4] != "Final_Sigma":
                continue
            result.setdefault(cp, {})["conditional" if fields[4] else "default"] = (
                tuple(int(x, 16) for x in fields[1].split()),
                tuple(int(x, 16) for x in fields[2].split()),
                tuple(int(x, 16) for x in fields[3].split()),
            )
    return result


def mapping_tables(name, mapping):
    """Key-indexed variable-length scalar sequences; identity omitted."""
    keys, offsets, lengths, scalars = [], [], [], []
    for key, seq in sorted(mapping.items()):
        seq = tuple(seq)
        if seq == (key,):
            continue
        if not seq:
            raise ValueError(f"empty mapping for U+{key:04X}")
        keys.append(key)
        offsets.append(len(scalars))
        lengths.append(len(seq))
        scalars.extend(seq)
    return [numeric_vector(f"{name}_مفاتيح", keys),
            numeric_vector(f"{name}_بدايات", offsets),
            numeric_vector(f"{name}_أطوال", lengths),
            numeric_vector(f"{name}_قيم", scalars)]


def main(ucd: Path):
    manifest = []
    names = [
        "ReadMe.txt", "UnicodeData.txt", "DerivedCoreProperties.txt", "PropList.txt",
        "SpecialCasing.txt", "CaseFolding.txt",
    ]
    inputs = {}
    for name in names:
        body, raw = require(ucd, name)
        inputs[name] = body
        manifest.append((name, sha256(raw).hexdigest()))
    if VERSION not in inputs["ReadMe.txt"]:
        raise ValueError("ReadMe.txt: Unicode 18.0.0 version not confirmed")
    ud = parse_unicode_data(inputs["UnicodeData.txt"])
    # Numeric is the general category N: ideographs with a numeric value are letters.
    props = defaultdict(list)
    for key in ("DerivedCoreProperties.txt", "PropList.txt"):
        for start,end,prop in intervals(inputs[key],key):
            if prop in PROPERTIES:
                props[prop].append((start,end,prop))
    for cp, f in ud.items():
        if f[2] in ("Nd", "Nl", "No"):
            props["Numeric"].append((cp,cp,"Numeric"))
        if f[2] == "Cf":
            props["Format_Control"].append((cp,cp,"Format_Control"))
    unassigned = 0
    for cp in [*sorted(ud), 0x110000]:
        if cp > unassigned:
            props["Unassigned"].append((unassigned,cp - 1,"Unassigned"))
        unassigned = cp + 1
    encoded = []
    for idx,prop in enumerate(PROPERTIES):
        merged = []
        for a,b,_ in sorted(props[prop]):
            if merged and a <= merged[-1][1] + 1:
                merged[-1] = (merged[-1][0],max(b, merged[-1][1]))
            else:
                merged.append((a,b))
        encoded.extend((idx,a,b) for a,b in merged)
    emit("properties.sn", "// (property, first, last): " + ", ".join(f"{i} {p}" for i, p in enumerate(PROPERTIES)) + ".\n" + numeric_vector("نطاقات_خواص_يونيكود", [n for row in encoded for n in row]))
    sp = parse_mappings(inputs["SpecialCasing.txt"], "special")
    fold = parse_mappings(inputs["CaseFolding.txt"], "fold")
    upper, lower, title, simple_upper, simple_lower, simple_title, full_fold = {}, {}, {}, {}, {}, {}, {}
    for cp,fields in ud.items():
        if fields[12]: simple_upper[cp] = (int(fields[12],16),)
        if fields[14] or fields[12]: simple_title[cp] = (int(fields[14] or fields[12],16),)
        if fields[13]: simple_lower[cp] = (int(fields[13],16),)
        if cp in simple_upper: upper[cp] = simple_upper[cp]
        if cp in simple_lower: lower[cp] = simple_lower[cp]
        if cp in simple_title: title[cp] = simple_title[cp]
    for cp,mapping in sp.items():
        if "default" in mapping:
            lower[cp], title[cp], upper[cp] = mapping["default"]
    for cp,mapping in fold.items():
        simple = mapping.get("S", mapping.get("C"))
        full = mapping.get("F", mapping.get("C", simple))
        if full is not None: full_fold[cp] = full
    emit("case_mapping.sn", *(mapping_tables("تحويل_أحرف_كبيرة", upper)
                                + mapping_tables("تحويل_أحرف_صغيرة", lower)
                                + mapping_tables("تحويل_أحرف_عنوان", title)
                                + mapping_tables("تحويل_كبير_بسيط", simple_upper)
                                + mapping_tables("تحويل_صغير_بسيط", simple_lower)
                                + mapping_tables("تحويل_عنوان_بسيط", simple_title)))
    emit("case_folding.sn", *mapping_tables("طي_حالة_كامل", full_fold))
    emit("version.sn", 'عام عرف إصدار_بيانات_يونيكود_داخلية(): نص { أرجع «18.0.0»; }\n')
    OUT.joinpath("SOURCE_SHA256.txt").write_text(
        f"# Unicode {VERSION}, https://www.unicode.org/Public/{VERSION}/ucd/\n"
        "# Terms: https://www.unicode.org/terms_of_use.html\n\n"
        + "".join(f"{digest}  {name}\n" for name,digest in manifest), encoding="utf-8")
    print(f"Generated {len(list(OUT.glob('*.sn')))} Unicode {VERSION} data modules from {len(manifest)} verified inputs")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--ucd", type=Path, required=True, help="Unicode 18.0.0 UCD root")
    args = cli.parse_args()
    main(args.ucd)
