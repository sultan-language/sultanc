#!/usr/bin/env python3
"""Lexer-based rewrite of renamed SultanC spellings (docs/en/reference/arabic-terminology.md).

    python3 tools/rename/rename_tokens.py --wave N [--check] [--segments] PATH...

Each PATH is a file or a directory (searched recursively, in sorted order) for
`.sn` sources and for Markdown files, whose ```sultanc / ```sultan / ```sn and
untagged code blocks are rewritten the same way. The tokens come from
sn_tokens.py, a faithful copy of the compiler's lexer driven by
tools/generate/registry/token_registry.def, so string literals («…», "…"),
character literals and comments are never touched, and a spelling inside a
longer identifier is a different token.

Waves (naming spec, Part A):
  1  keyword بينما -> طالما
  2  contextual Option type اختيار -> اختياري (in type position and as the
     constructor qualifier), constructor اختيار.بعض -> اختياري.موجود;
     اختيار.لا_شيء keeps its constructor
  3  keywords غير_موقع -> طبيعي and غ8/غ16/غ32/غ64 -> ط8/ط16/ط32/ط64;
     with --segments, instead: identifier segments that name these types:
     غير_موقع -> طبيعي (أصغر_غير_موقع -> أصغر_طبيعي), غير_موقعة -> طبيعية,
     لغير_موقع -> لطبيعي, and the widths غ8..غ64 -> ط8..ط64 (ألحق_غ32_كوف ->
     ألحق_ط32_كوف)
  7  (A7) the entry function "the castle" (ال+قلعة) -> الرئيسية: the identifier itself, not a
     field or constructor named so and not a longer identifier. It has no
     deprecated alias; comments and docs that name it are edited by hand.
  8  keyword دع -> ليكن (the binding keyword). It has no deprecated alias.
  9  the syntax wave (docs/en/reference/arabic-terminology.md, "Renamed
     spellings"), in three steps run in this order:
       --collisions    identifiers spelled as one of the wave's new keywords
                       (عائم, اخرج, استمر, ...) take another name
                       (COLLISIONS); run against the registry before the
                       wave, once
       --constructors  a constructor or member named by a renamed keyword
                       spelling (`رمز.وقت_الترجمة`, `| غير_معرف`) takes the
                       new spelling
       (no option)     the keyword renames (void -> unit, وحدة ->
                       وحدة_نمطية, اخرج_من_حلقة -> اخرج, تابع_حلقة -> استمر,
                       وقت_الترجمة -> ترجمة, غير_آمن -> خطر, غير_معرف ->
                       مجهول, عدد_عائم -> عائم, and the formerly deprecated
                       بينما, غير_موقع, غ8..غ64), the Option spellings of
                       wave 2, result's error constructor نتيجة.خطأ ->
                       نتيجة.فشل (and a bare `خطأ(` -> `فشل(`), and the
                       declaration forms: `type T = { ... };` -> `struct T {
                       ... }` and `type T = | A | B;` -> `enum T { A, B }`;
                       and the ranges, whose `a..b` included b and now
                       stops before it: a closed `a..b` / `..b` -> `a..=b` /
                       `..=b` (`a..` and `..` stay), and a range pattern
                       loses its word: `range 1..9` -> `1..=9`

--check rewrites nothing: it counts the old-spelling tokens that remain and
exits 1 when there is any. A file holding the marker `rename_tokens:
keep-deprecated` (a deprecation fixture) is skipped and listed; with
`keep-deprecated wave N[,M]` only for those waves.
The rewrite is deterministic and idempotent: a second run changes nothing.
"""

from __future__ import annotations

import argparse
from collections import Counter
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from sn_tokens import ROOT, Token, identity, keyword_identity, significant, tokenize  # noqa: E402

KEEP_MARKER = "rename_tokens: keep-deprecated"
SKIP_DIRS = {".git", "build"}
# The tag is the info string's first word: the book's `sultan ignore`,
# `sultan fail` and `sultan stdin=…` blocks are SultanC too.
MARKDOWN_FENCE = re.compile(r"^(\s*)```(\S*)(?:\s+\S.*)?\s*$")
MARKDOWN_CODE_TAGS = {"", "sultanc", "sultan", "sn"}

# Keyword renames by wave: old spelling -> new spelling (both are keyword tokens).
KEYWORD_RENAMES: dict[int, dict[str, str]] = {
    1: {"بينما": "طالما"},
    2: {},
    3: {"غير_موقع": "طبيعي", "غ8": "ط8", "غ16": "ط16", "غ32": "ط32", "غ64": "ط64"},
    7: {},
    8: {"دع": "ليكن"},
    9: {
        "void": "unit", "وحدة": "وحدة_نمطية", "اخرج_من_حلقة": "اخرج", "تابع_حلقة": "استمر",
        "وقت_الترجمة": "ترجمة", "غير_آمن": "خطر", "غير_معرف": "مجهول", "عدد_عائم": "عائم",
        "بينما": "طالما", "غير_موقع": "طبيعي", "غ8": "ط8", "غ16": "ط16", "غ32": "ط32", "غ64": "ط64",
    },
}

# Wave 9 --collisions: identifiers spelled as a new keyword of the wave. An
# import path or a module declaration names a module spelling: std's exit
# module (`عمليات.اخرج`) becomes خروج there, its function اخرج_من_البرنامج.
COLLISIONS = {
    "عائم": "عائمي", "اخرج": "اخرج_من_البرنامج", "استمر": "يواصل", "ترجمة": "ترجمة_وحدة",
    "خطر": "خطير", "مجهول": "غير_معلوم", "بنية": "بنية_مركبة", "تعداد": "تعدادي",
    "سمة": "سمة_مميزة", "نفذ": "نفذ_الأمر", "ديناميكي": "حركي",
    "unit": "unit_value", "struct": "struct_value", "enum": "enum_value",
    "trait": "trait_value", "impl": "impl_value", "dyn": "dyn_value",
    "ص128": "قيمة_ص128", "ط128": "قيمة_ط128", "i128": "i128_value", "u128": "u128_value",
}
MODULE_COLLISIONS = {"اخرج": "خروج"}

# Wave 9: result's error constructor, Arabic `خطأ` -> `فشل` (`false` stays خطأ).
RESULT_QUALIFIERS = {identity("نتيجة"), "result"}
ERR_OLD, ERR_NEW = "خطأ", "فشل"
# The new declaration keywords, by the language of the `type` token.
STRUCT_WORD = {"type": "struct", "نوع": "بنية"}
ENUM_WORD = {"type": "enum", "نوع": "تعداد"}

# Wave 7 (A7): the program entry function.
# The old name is spelled by code point, so the tree holds no copy of it.
ENTRY_OLD, ENTRY_NEW = "\u0627\u0644\u0642\u0644\u0639\u0629", "الرئيسية"

# Wave 2: the contextual Option type and its "has a value" constructor.
OPTION_OLD, OPTION_NEW = "اختيار", "اختياري"
OPTION_QUALIFIERS = {identity(OPTION_OLD), identity(OPTION_NEW), "option"}
SOME_OLD, SOME_NEW = "بعض", "موجود"

# Wave 3 --segments: the identifier segment pair that names the unsigned type.
# Wave 3 --segments: identifier segments that name the unsigned types.
# Two-segment forms (old pair -> new segment): the type, its feminine
# adjective form, and the form with the preposition ل.
SEGMENT_PAIRS = {
    ("غير", "موقع"): "طبيعي",
    ("غير", "موقعة"): "طبيعية",
    ("لغير", "موقع"): "لطبيعي",
}
# One-segment forms: the machine widths.
SEGMENT_SINGLES = {"غ8": "ط8", "غ16": "ط16", "غ32": "ط32", "غ64": "ط64"}


def keyword_edits(tokens: list[Token], renames: dict[str, str]) -> list[tuple[Token, str]]:
    """A wave without a deprecated alias (8) removes the old spelling from
    the registry, so it now lexes as an identifier. Under the old registry
    it could only have been the keyword, so an identifier token spelled
    exactly so is the old keyword too (sources not yet migrated)."""
    table = {identity(old): new for old, new in renames.items()}
    edits = []
    for token in tokens:
        if token.kind in ("keyword", "ident") and identity(token.text) in table:
            edits.append((token, table[identity(token.text)]))
    return edits


# Keywords that can begin a type (token_registry.def identities).
TYPE_START_KEYWORDS = {
    "ANY", "BOOL", "STRING", "CHAR", "INT", "UINT", "FLOAT", "VOID",
    "I8", "I16", "I32", "I64", "U8", "U16", "U32", "U64", "F32", "F64",
    "MUTABLE", "BOX_OPERATOR", "SLICE_OPERATOR", "FUNCTION_TYPE",
}


def _type_start(token: Token) -> bool:
    """Whether a token can begin the type after a contextual `اختيار`. A
    variant declared as `| اختيار بنوع T` or a value in `طابق اختيار مع` is
    followed by a keyword that cannot."""
    if token.kind == "ident":
        return True
    if token.kind == "keyword":
        return keyword_identity(token.text) in TYPE_START_KEYWORDS
    return token.kind == "operator" and token.text in ("&", "*", "(", "[")


def option_edits(tokens: list[Token]) -> list[tuple[Token, str]]:
    """Wave 2. `اختيار` is an ordinary identifier lexically; it is the Option
    type only in a type position or as a constructor qualifier, so only those
    tokens change. A field or constructor of another type named اختيار
    (`نوع_مقنن.اختيار`) and identifiers that merely contain the word
    (`سياق_استعلام_اختيار_خلفية`) are other tokens."""
    sig = significant(tokens)
    edits: list[tuple[Token, str]] = []

    def at(j: int) -> Token | None:
        return tokens[sig[j]] if 0 <= j < len(sig) else None

    for j, index in enumerate(sig):
        token = tokens[index]
        if token.kind != "ident":
            continue
        previous = at(j - 1)
        following = at(j + 1)
        after_dot = previous is not None and previous.kind == "operator" and previous.text == "."
        word = identity(token.text)
        if word == identity(OPTION_OLD) and not after_dot and following is not None:
            if following.kind == "operator" and following.text == ".":
                constructor = at(j + 2)
                if constructor is not None and constructor.kind in ("ident", "keyword"):
                    edits.append((token, OPTION_NEW))
            elif _type_start(following):
                edits.append((token, OPTION_NEW))
        elif word == identity(SOME_OLD) and after_dot:
            qualifier = at(j - 2)
            before = at(j - 3)
            qualifier_after_dot = before is not None and before.kind == "operator" and before.text == "."
            if qualifier is not None and qualifier.kind == "ident" and not qualifier_after_dot \
                    and identity(qualifier.text) in OPTION_QUALIFIERS:
                edits.append((token, SOME_NEW))
    return edits


_PAIRS = {(identity(a), identity(b)): new for (a, b), new in SEGMENT_PAIRS.items()}
_SINGLES = {identity(old): new for old, new in SEGMENT_SINGLES.items()}


def _segment_rename(text: str) -> str | None:
    parts = text.split("_")
    out: list[str] = []
    k = 0
    changed = False
    while k < len(parts):
        pair = (identity(parts[k]), identity(parts[k + 1])) if k + 1 < len(parts) else None
        if pair in _PAIRS:
            out.append(_PAIRS[pair])
            k += 2
            changed = True
        elif identity(parts[k]) in _SINGLES and len(parts) > 1:
            out.append(_SINGLES[identity(parts[k])])
            k += 1
            changed = True
        else:
            out.append(parts[k])
            k += 1
    return "_".join(out) if changed else None


def segment_edits(tokens: list[Token]) -> list[tuple[Token, str]]:
    """Wave 3 --segments: `_`-separated segments that name the unsigned
    types become طبيعي forms (SEGMENT_PAIRS, SEGMENT_SINGLES). The keywords
    themselves are wave 3 proper.
    The old-name alias table is kept: in `مرادف OLD = NEW;`, where NEW is
    OLD renamed, OLD stays (a public std name keeps it for one release)."""
    sig = significant(tokens)
    keep: set[int] = set()
    for j in range(len(sig) - 3):
        alias, name, equals, target = (tokens[sig[j + n]] for n in range(4))
        if alias.kind == "keyword" and keyword_identity(alias.text) == "ALIAS" and name.kind == "ident" \
                and equals.text == "=" and target.kind == "ident" \
                and _segment_rename(name.text) == target.text:
            keep.add(name.start)
    # The qualified form for a constructor: `مرادف T.OLD = T.NEW;`.
    for j in range(len(sig) - 7):
        a, t1, d1, name, equals, t2, d2, target = (tokens[sig[j + n]] for n in range(8))
        if a.kind == "keyword" and keyword_identity(a.text) == "ALIAS" and d1.text == "." and d2.text == "." \
                and equals.text == "=" and name.kind == "ident" and target.kind == "ident" \
                and identity(t1.text) == identity(t2.text) and _segment_rename(name.text) == target.text:
            keep.add(name.start)
    edits = []
    for token in tokens:
        if token.kind != "ident" or token.start in keep:
            continue
        renamed = _segment_rename(token.text)
        if renamed is not None:
            edits.append((token, renamed))
    return edits


def entry_edits(tokens: list[Token]) -> list[tuple[Token, str]]:
    sig = significant(tokens)
    edits = []
    for j, index in enumerate(sig):
        token = tokens[index]
        if token.kind == "ident" and identity(token.text) == identity(ENTRY_OLD):
            previous = tokens[sig[j - 1]] if j else None
            if previous is None or not (previous.kind == "operator" and previous.text == "."):
                edits.append((token, ENTRY_NEW))
    return edits


def _statement_keyword(tokens: list[Token], sig: list[int], j: int) -> str | None:
    """The keyword identity that begins the top-level statement holding
    sig[j] (a module declaration's braces are inside it)."""
    k = j
    while k > 0 and tokens[sig[k - 1]].text not in (";", "}"):
        k -= 1
    first = tokens[sig[k]]
    return keyword_identity(first.text) if first.kind == "keyword" else None


def collision_edits(tokens: list[Token]) -> list[tuple[Token, str]]:
    """Wave 9 --collisions: an identifier spelled as a new keyword. In an
    import path or a module declaration the token is a module spelling.
    The sources are the wave's input, written before these words were
    keywords, so a token spelled as one is a name even though the lexer,
    driven by today's registry, reads it as a keyword."""
    table = {identity(old): new for old, new in COLLISIONS.items()}
    modules = {identity(old): new for old, new in MODULE_COLLISIONS.items()}
    sig = significant(tokens)
    edits = []
    for j, index in enumerate(sig):
        token = tokens[index]
        if token.kind not in ("ident", "keyword") or identity(token.text) not in table:
            continue
        word = identity(token.text)
        if _statement_keyword(tokens, sig, j) in ("IMPORT", "FROM", "MODULE"):
            if word in modules:
                edits.append((token, modules[word]))
            continue
        edits.append((token, table[word]))
    return edits


def constructor_edits(tokens: list[Token]) -> list[tuple[Token, str]]:
    """Wave 9 --constructors: a renamed keyword spelling written as a name,
    right after `.` (`رمز.وقت_الترجمة`) or `|` (the constructor's
    declaration), takes the new spelling."""
    table = {identity(old): new for old, new in KEYWORD_RENAMES[9].items()}
    sig = significant(tokens)
    edits = []
    for j, index in enumerate(sig):
        token = tokens[index]
        if token.kind not in ("keyword", "ident") or identity(token.text) not in table or j == 0:
            continue
        if tokens[sig[j - 1]].text in (".", "|"):
            edits.append((token, table[identity(token.text)]))
    return edits


def err_edits(tokens: list[Token]) -> list[tuple[Token, str]]:
    """Wave 9: `نتيجة.خطأ` / `result.خطأ` and a bare `خطأ(` (the prelude
    constructor in a pattern or a value) are result's error constructor."""
    sig = significant(tokens)
    edits = []

    def at(j: int) -> Token | None:
        return tokens[sig[j]] if 0 <= j < len(sig) else None

    for j, index in enumerate(sig):
        token = tokens[index]
        if identity(token.text) != identity(ERR_OLD):
            continue
        previous, following = at(j - 1), at(j + 1)
        if previous is not None and previous.text == ".":
            qualifier, before = at(j - 2), at(j - 3)
            if qualifier is not None and qualifier.kind == "ident" \
                    and identity(qualifier.text) in RESULT_QUALIFIERS \
                    and not (before is not None and before.text == "."):
                edits.append((token, ERR_NEW))
        elif following is not None and following.text == "(":
            edits.append((token, ERR_NEW))
    return edits


_OPEN = {"(": ")", "[": "]", "{": "}"}


def _type_declaration_at(tokens: list[Token], sig: list[int], j: int) -> tuple[str, int] | None:
    """At sig[j] a `type` token: ("struct", k) or ("enum", k) when it starts
    a former record or enum declaration, k the sig index of its `=`."""
    if keyword_identity(tokens[sig[j]].text) != "TYPE" or j + 2 >= len(sig):
        return None
    if j > 0 and tokens[sig[j - 1]].text == ".":
        return None
    if tokens[sig[j + 1]].kind != "ident":
        return None
    k = j + 2
    if tokens[sig[k]].text == "<":
        depth = 0
        while k < len(sig):
            text = tokens[sig[k]].text
            depth += 1 if text == "<" else -1 if text == ">" else 0
            k += 1
            if depth == 0:
                break
    if k + 1 >= len(sig) or tokens[sig[k]].text != "=":
        return None
    after = tokens[sig[k + 1]].text
    if after == "{":
        return "struct", k
    if after == "|":
        return "enum", k
    return None


def _line_break_between(source: str, start: int, end: int) -> bool:
    return "\n" in source[start:end]


def declaration_edits(source: str, tokens: list[Token]) -> list[tuple[int, int, str]]:
    """Wave 9: the former declaration forms as (start, end, replacement)
    edits. `type T<A> = { f: A, ... };` becomes `struct T<A> { f: A, ... }`;
    `type T = | A of X | B ;` becomes `enum T { A of X, B }`, one constructor a
    line with a trailing comma when the `;` had a line of its own."""
    sig = significant(tokens)
    edits: list[tuple[int, int, str]] = []
    j = 0
    while j < len(sig):
        found = _type_declaration_at(tokens, sig, j)
        if found is None:
            j += 1
            continue
        form, k = found
        keyword = tokens[sig[j]]
        language = "type" if keyword.text == "type" else "نوع"
        equals = tokens[sig[k]]
        previous_end = tokens[sig[k - 1]].end
        if form == "struct":
            edits.append((keyword.start, keyword.end, STRUCT_WORD[language]))
            # `T<A> = {` -> `T<A> {`
            edits.append((previous_end, equals.end, ""))
            depth = 0
            m = k + 1
            while m < len(sig):
                text = tokens[sig[m]].text
                if text in _OPEN:
                    depth += 1
                elif text in _OPEN.values():
                    depth -= 1
                    if depth == 0:
                        break
                m += 1
            if m + 1 < len(sig) and tokens[sig[m + 1]].text == ";":
                semi = tokens[sig[m + 1]]
                edits.append((tokens[sig[m]].end, semi.end, ""))
            j = m + 1
            continue
        edits.append((keyword.start, keyword.end, ENUM_WORD[language]))
        edits.append((equals.start, equals.end, "{"))
        depth = 0
        m = k + 1
        last = None  # the last token of the constructor being read
        while m < len(sig):
            token = tokens[sig[m]]
            text = token.text
            if depth == 0 and text == ";":
                break
            if text in _OPEN:
                depth += 1
            elif text in _OPEN.values():
                depth -= 1
            if depth == 0 and text == "|":
                # Delete the bar and the spaces after it on its line; a
                # constructor before it ends with a comma.
                stop = token.end
                while stop < len(source) and source[stop] in " \t":
                    stop += 1
                if last is not None:
                    edits.append((last.end, last.end, ","))
                edits.append((token.start, stop, ""))
            else:
                last = token
            m += 1
        if m < len(sig):
            semi = tokens[sig[m]]
            if last is not None and _line_break_between(source, equals.end, semi.start):
                # Over several lines: a trailing comma, and `}` on a line of
                # its own at the declaration's indentation.
                edits.append((last.end, last.end, ","))
                if _line_break_between(source, last.end, semi.start):
                    edits.append((semi.start, semi.end, "}"))
                else:
                    line_start = source.rfind("\n", 0, keyword.start) + 1
                    indent = source[line_start:keyword.start]
                    indent = indent[:len(indent) - len(indent.lstrip(" \t"))]
                    edits.append((last.end, semi.end, "\n" + indent + "}"))
            else:
                edits.append((semi.start, semi.end, "}" if source[semi.start - 1:semi.start] in (" ", "\n") else " }"))
        j = m + 1
    return edits


RANGE_WORDS = {"range", identity("مدى")}
# What may follow an open end `a..`: nothing of the range itself.
RANGE_OPEN_FOLLOW = {"]", ")", ",", "->", "|", "}", ";", "=", ":="}


def range_edits(tokens: list[Token]) -> list[tuple[int, int, str]]:
    """Wave 9: `..` with an end after it included that end; it is written
    `..=` now (`v[a..b]` -> `v[a..=b]`, `v[..b]` -> `v[..=b]`, a pattern's
    `1..9` -> `1..=9`). An open end (`v[a..]`, `{ x, .. }`, `100.. ->`) stays.
    The former word of a range pattern goes: `range 1..9` -> `1..=9`."""
    sig = significant(tokens)
    edits: list[tuple[int, int, str]] = []

    def at(j: int) -> Token | None:
        return tokens[sig[j]] if 0 <= j < len(sig) else None

    for j in range(len(sig) - 1):
        first, second = at(j), at(j + 1)
        if first.text != "." or second.text != "." or second.start != first.end:
            continue
        before = at(j - 1)
        if before is not None and before.text == "." and before.end == first.start:
            continue
        following = at(j + 2)
        if following is None or following.text in RANGE_OPEN_FOLLOW:
            continue
        if following.text == "." and following.start == second.end:
            continue
        if following.kind == "keyword" and keyword_identity(following.text) in ("IF", "AS"):
            continue
        edits.append((second.end, second.end, "="))
    for j, index in enumerate(sig):
        word = tokens[index]
        if word.kind != "ident" or identity(word.text) not in RANGE_WORDS:
            continue
        previous = at(j - 1)
        if previous is not None and previous.text == ".":
            continue
        k = j + 1
        bound = at(k)
        if bound is not None and bound.text == "-":
            k += 1
            bound = at(k)
        if bound is not None and bound.kind in ("number", "char"):
            k += 1
        dot1, dot2 = at(k), at(k + 1)
        if dot1 is None or dot2 is None or dot1.text != "." or dot2.text != ".":
            continue
        if k == j + 1:
            if word.end == dot1.start:
                continue
            following = at(k + 2)
            if following is None or following.kind not in ("number", "char") and following.text not in ("-", "="):
                continue
        edits.append((word.start, at(j + 1).start, ""))
    return edits


def edits_for(source: str, wave: int, segments: bool, step: str = "") -> list[tuple[int, int, str]]:
    tokens = tokenize(source)
    if segments:
        edits = segment_edits(tokens)
    elif step == "collisions":
        edits = collision_edits(tokens)
    elif step == "constructors":
        edits = constructor_edits(tokens)
    else:
        edits = keyword_edits(tokens, KEYWORD_RENAMES[wave])
        if wave in (2, 9):
            edits += option_edits(tokens)
        if wave == 7:
            edits += entry_edits(tokens)
        if wave == 9:
            edits += err_edits(tokens)
    spans = [(token.start, token.end, new) for token, new in edits]
    if wave == 9 and not step and not segments:
        spans += declaration_edits(source, tokens)
        spans += range_edits(tokens)
    return sorted(spans, key=lambda edit: (edit[0], edit[1]))


def apply(source: str, edits: list[tuple[int, int, str]]) -> str:
    pieces = []
    cursor = 0
    for start, end, new in edits:
        if start < cursor:
            raise SystemExit("rename_tokens: overlapping edits")
        pieces.append(source[cursor:start])
        pieces.append(new)
        cursor = end
    pieces.append(source[cursor:])
    return "".join(pieces)


def rewrite_markdown(text: str, wave: int, segments: bool, step: str = "") -> tuple[str, int]:
    """Rewrite only the SultanC code blocks of a Markdown file."""
    lines = text.splitlines(keepends=True)
    out: list[str] = []
    count = 0
    k = 0
    while k < len(lines):
        match = MARKDOWN_FENCE.match(lines[k].rstrip("\n"))
        if not match:
            out.append(lines[k])
            k += 1
            continue
        indent, tag = match.groups()
        close = k + 1
        while close < len(lines) and not re.match(rf"^{re.escape(indent)}```\s*$", lines[close].rstrip("\n")):
            close += 1
        block = "".join(lines[k + 1:close])
        if tag in MARKDOWN_CODE_TAGS:
            edits = edits_for(block, wave, segments, step)
            block = apply(block, edits)
            count += len(edits)
        out.append(lines[k])
        out.append(block)
        if close < len(lines):
            out.append(lines[close])
        k = close + 1
    return "".join(out), count


def keeps_wave(text: str, wave: int) -> bool:
    """Whether a deprecation fixture keeps this wave's old spellings."""
    at = text.find(KEEP_MARKER)
    if at < 0:
        return False
    rest = text[at + len(KEEP_MARKER):].split("\n", 1)[0]
    match = re.match(r"\s*wave\s+([0-9,\s]+)", rest)
    if not match:
        return True
    return str(wave) in re.split(r"[,\s]+", match.group(1).strip())


def files_under(paths: list[str]) -> list[Path]:
    found: set[Path] = set()
    for raw in paths:
        path = Path(raw)
        if path.is_file():
            found.add(path)
        elif path.is_dir():
            for candidate in path.rglob("*"):
                if candidate.suffix in (".sn", ".md") and candidate.is_file() \
                        and not SKIP_DIRS.intersection(candidate.parts):
                    found.add(candidate)
        else:
            raise SystemExit(f"rename_tokens: no such file or directory: {raw}")
    return sorted(found, key=lambda p: p.as_posix())


def area(path: Path) -> str:
    try:
        relative = path.resolve().relative_to(ROOT)
    except ValueError:
        relative = path
    parts = relative.parts
    if len(parts) >= 2 and parts[0] in ("tests", "examples", "docs", "library"):
        return "/".join(parts[:2])
    return parts[0]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--wave", type=int, required=True, choices=sorted(KEYWORD_RENAMES))
    parser.add_argument("--check", action="store_true", help="count remaining old spellings; rewrite nothing")
    parser.add_argument("--segments", action="store_true", help="wave 3 only: rename identifier segments")
    parser.add_argument("--quiet", action="store_true", help="print only the per-directory summary")
    parser.add_argument("--collisions", action="store_true", help="wave 9 only: rename identifiers spelled as new keywords")
    parser.add_argument("--constructors", action="store_true", help="wave 9 only: rename names spelled as renamed keywords")
    parser.add_argument("paths", nargs="+")
    args = parser.parse_args()
    if args.segments and args.wave != 3:
        parser.error("--segments belongs to wave 3")
    if (args.collisions or args.constructors) and args.wave != 9:
        parser.error("--collisions and --constructors belong to wave 9")
    step = "collisions" if args.collisions else "constructors" if args.constructors else ""

    per_area: Counter[str] = Counter()
    skipped: list[Path] = []
    undecodable: list[Path] = []
    total = 0
    for path in files_under(args.paths):
        try:
            text = path.read_text(encoding="utf-8")
        except UnicodeDecodeError:
            # An invalid-encoding fixture: the lexer rejects it, so it is
            # edited by hand.
            undecodable.append(path)
            continue
        if keeps_wave(text, args.wave):
            skipped.append(path)
            continue
        if path.suffix == ".md":
            new_text, count = rewrite_markdown(text, args.wave, args.segments, step)
        else:
            edits = edits_for(text, args.wave, args.segments, step)
            count = len(edits)
            new_text = apply(text, edits)
        if count == 0:
            continue
        total += count
        per_area[area(path)] += count
        if not args.quiet:
            print(f"{count:6d}  {path.as_posix()}")
        if not args.check and new_text != text:
            path.write_text(new_text, encoding="utf-8")

    label = "remaining" if args.check else "rewritten"
    kind = f"wave {args.wave}{' segments' if args.segments else ''}{' ' + step if step else ''}"
    print(f"rename_tokens: {kind}: {total} token(s) {label}")
    for name in sorted(per_area):
        print(f"{per_area[name]:8d}  {name}")
    for path in skipped:
        print(f"  skipped (keeps deprecated spellings): {path.as_posix()}")
    for path in undecodable:
        print(f"  skipped (not UTF-8; edit by hand): {path.as_posix()}")
    return 1 if args.check and total else 0


if __name__ == "__main__":
    raise SystemExit(main())
