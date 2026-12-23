#!/usr/bin/env python3
"""Generate Stage-0, Stage-1, and qualification token mirrors from the canonical registry."""

from __future__ import annotations

import argparse
from dataclasses import dataclass
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
REGISTRY = Path(__file__).resolve().parent / "registry/token_registry.def"

# The declaration forms the generated sources are written in: `struct` /
# `enum` (`بنية` / `تعداد`), not the former `type T = { ... };` and
# `type T = | A | B;`.
NEW_DECLARATION_FORMS = True


@dataclass(frozen=True)
class Token:
    identity: str
    constructor: str
    category: str
    lifecycle: str
    payload: str


@dataclass(frozen=True)
class Keyword:
    identity: str
    english: str
    arabic: str


@dataclass(frozen=True)
class RenamedKeyword:
    identity: str
    old: str
    new: str


@dataclass(frozen=True)
class ContextualReserved:
    english: str
    arabic: str


@dataclass(frozen=True)
class BoolKeyword:
    english: str
    arabic: str
    value: int


@dataclass(frozen=True)
class Operator:
    identity: str
    spelling: str


TOKEN_RE = re.compile(
    r'^SULTANC__TOKEN__\(([A-Z0-9_]+),\s*"([^"]+)",\s*([A-Za-z_]+),\s*([A-Za-z_]+),\s*([A-Za-z_]+)\)$'
)
KEYWORD_RE = re.compile(
    r'^SULTANC__KEYWORD__\(([A-Z0-9_]+),\s*"([^"]+)",\s*"([^"]+)"\)$'
)
RENAMED_RE = re.compile(
    r'^SULTANC__KEYWORD_RENAMED__\(([A-Z0-9_]+),\s*"([^"]+)",\s*"([^"]+)"\)$'
)
CONTEXTUAL_RE = re.compile(r'^SULTANC__CONTEXTUAL_RESERVED__\("([^"]+)",\s*"([^"]+)"\)$')
BOOL_RE = re.compile(
    r'^SULTANC__BOOL_KEYWORD__\("([^"]+)",\s*"([^"]+)",\s*([01])\)$'
)
OP_RE = re.compile(r'^SULTANC__OPERATOR__\(([A-Z0-9_]+),\s*"([^"]+)"\)$')


# The traits each generated enum derives: a read copies only a Copy type, so
# the generated enums state theirs (docs/en/reference/traits.md).
ENUM_DERIVES = {
    "رمز": "نسخ، استنساخ، تساوي",
    "فئة_حمولة_رمز": "تساوي",
    "صنف_اسم_نوع_سياقي": "نسخ، استنساخ",
    "نوع_بدائي_مقنن": "تساوي، نسخ، استنساخ",
    "صنف_نوع_بدائي": "تساوي",
}


def enum_declaration(name: str, constructors: list[str], public: bool = True) -> list[str]:
    """An enum declaration in the generated sources' declaration form."""
    head = ("عام " if public else "") + ("تعداد " if NEW_DECLARATION_FORMS else "نوع ")
    if NEW_DECLARATION_FORMS:
        derive = [f"@@اشتق({ENUM_DERIVES[name]})"] if name in ENUM_DERIVES else []
        return [*derive, f"{head}{name} {{", *[f"    {ctor}," for ctor in constructors], "}"]
    return [f"{head}{name} =", *[f"    | {ctor}" for ctor in constructors], ";"]


def struct_declaration(name: str, fields: list[str], public: bool = True) -> list[str]:
    """A struct (record) declaration in the generated sources' declaration form."""
    head = ("عام " if public else "") + ("بنية " if NEW_DECLARATION_FORMS else "نوع ")
    body = [f"    {field}," for field in fields[:-1]] + [f"    {fields[-1]}"]
    if NEW_DECLARATION_FORMS:
        return [f"{head}{name} {{", *body, "}"]
    return [f"{head}{name} = {{", *body, "};"]


def parse_registry() -> tuple[
    list[Token], list[Keyword], list[BoolKeyword], list[Operator], list[RenamedKeyword]
]:
    tokens, keywords, bools, operators, renamed, _ = parse_registry_full()
    return tokens, keywords, bools, operators, renamed


def parse_registry_full() -> tuple[
    list[Token], list[Keyword], list[BoolKeyword], list[Operator], list[RenamedKeyword],
    list[ContextualReserved]
]:
    tokens: list[Token] = []
    keywords: list[Keyword] = []
    deprecated: list[RenamedKeyword] = []
    contextual: list[ContextualReserved] = []
    bools: list[BoolKeyword] = []
    operators: list[Operator] = []
    for raw in REGISTRY.read_text(encoding="utf-8").splitlines():
        line = raw.strip()
        if not line or line.startswith("/*") or line.startswith("*") or line.startswith("*/"):
            continue
        if match := TOKEN_RE.fullmatch(line):
            tokens.append(Token(*match.groups()))
        elif match := KEYWORD_RE.fullmatch(line):
            keywords.append(Keyword(*match.groups()))
        elif match := RENAMED_RE.fullmatch(line):
            deprecated.append(RenamedKeyword(*match.groups()))
        elif match := CONTEXTUAL_RE.fullmatch(line):
            contextual.append(ContextualReserved(*match.groups()))
        elif match := BOOL_RE.fullmatch(line):
            english, arabic, value = match.groups()
            bools.append(BoolKeyword(english, arabic, int(value)))
        elif match := OP_RE.fullmatch(line):
            operators.append(Operator(*match.groups()))
        else:
            raise SystemExit(f"unrecognized token registry line: {raw}")
    identities = [token.identity for token in tokens]
    if len(identities) != len(set(identities)):
        raise SystemExit("duplicate token identity in canonical registry")
    known = set(identities)
    for entry in [*keywords, *operators]:
        if entry.identity not in known:
            raise SystemExit(f"surface entry targets unknown token: {entry.identity}")
    aliases = [item for keyword in keywords for item in (keyword.english, keyword.arabic)]
    aliases += [item for keyword in bools for item in (keyword.english, keyword.arabic)]
    aliases += [entry.old for entry in deprecated]
    aliases += [item for entry in contextual for item in (entry.english, entry.arabic)]
    if len(aliases) != len(set(aliases)):
        raise SystemExit("duplicate keyword spelling in canonical registry")
    keyword_by_id = {keyword.identity: keyword for keyword in keywords}
    for entry in deprecated:
        keyword = keyword_by_id.get(entry.identity)
        if keyword is None:
            raise SystemExit(f"renamed spelling targets a token without keyword spellings: {entry.identity}")
        if entry.new not in (keyword.english, keyword.arabic):
            raise SystemExit(f"renamed spelling {entry.old!r} must name its canonical spelling, not {entry.new!r}")
    spellings = [operator.spelling for operator in operators]
    if len(spellings) != len(set(spellings)):
        raise SystemExit("duplicate operator spelling in canonical registry")
    return tokens, keywords, bools, operators, deprecated, contextual


def token_source(tokens: list[Token]) -> str:
    lines = [
        "// GENERATED by tools/generate/generate_token_surface.py from token_registry.def.",
        "// Do not edit token identities here; edit the canonical registry and regenerate.",
        "",
        *enum_declaration("رمز", [token.constructor for token in tokens]),
        "",
    ]
    return "\n".join(lines)



def token_identity_source(
    tokens: list[Token], keywords: list[Keyword], operators: list[Operator]
) -> str:
    keyword_by_id = {keyword.identity: keyword for keyword in keywords}
    # A token with two operator spellings (`؟` and `?`) shows the Arabic-script
    # one in Arabic text and the ASCII one in English text.
    operator_by_id = {operator.identity: operator for operator in operators}
    arabic_operator_by_id = {
        operator.identity: operator
        for operator in operators
        if not operator.spelling.isascii()
    }
    fallback_en = {
        "IDENTIFIER": "identifier",
        "LIT_INT": "integer literal",
        "LIT_FLO": "floating-point literal",
        "LIT_STR": "string literal",
        "LIT_CHAR": "character literal",
        "LIT_BOOL": "boolean literal",
        "EOF": "end of file",
        "UNDERSCORE_WITH_INDEX": "indexed placeholder",
    }
    fallback_ar = {
        "IDENTIFIER": "معرف",
        "LIT_INT": "حرفي عدد صحيح",
        "LIT_FLO": "حرفي عدد عشري",
        "LIT_STR": "حرفي نص",
        "LIT_CHAR": "حرفي حرف",
        "LIT_BOOL": "حرفي منطقي",
        "EOF": "نهاية الملف",
        "UNDERSCORE_WITH_INDEX": "موضع مرقم",
    }

    def display(token: Token, language: str) -> str:
        if token.identity in keyword_by_id:
            keyword = keyword_by_id[token.identity]
            return keyword.english if language == "en" else keyword.arabic
        if language == "ar" and token.identity in arabic_operator_by_id:
            return arabic_operator_by_id[token.identity].spelling
        if token.identity in operator_by_id:
            ascii_spellings = [
                operator.spelling
                for operator in operators
                if operator.identity == token.identity and operator.spelling.isascii()
            ]
            if ascii_spellings:
                return ascii_spellings[0]
            return operator_by_id[token.identity].spelling
        mapping = fallback_en if language == "en" else fallback_ar
        if token.identity in mapping:
            return mapping[token.identity]
        return token.identity.lower().replace("_", "-") if language == "en" else token.constructor

    lines = [
        "// GENERATED by tools/generate/generate_token_surface.py from token_registry.def.",
        "// Stable token identity and bilingual display spellings derived from the canonical registry.",
        "",
        'استورد sultanc_lexer.tokens.token;',
        'استورد sultanc_error_codes.schema;',
        'استورد sultanc_error_messages.ispeak;',
        'استورد sultanc_error_messages.keys.surface;',
        "",
        "عام عرف اسم_هوية_رمز(القيمة: رمز): نص {",
        "    طابق القيمة مع",
    ]
    for token in tokens:
        lines += [
            f"    | رمز.{token.constructor} -> {{",
            f"        أرجع «{token.constructor}»;",
            "    }",
        ]
    lines += ["    ;", "}", ""]
    # Tokens without a spelling are described in words; iSpeak owns those words.
    described = {
        "IDENTIFIER": "وصف_معرف",
        "LIT_INT": "وصف_عدد_صحيح",
        "LIT_FLO": "وصف_عدد_عشري",
        "LIT_STR": "وصف_نص",
        "LIT_CHAR": "وصف_حرف",
        "LIT_BOOL": "وصف_منطقي",
        "EOF": "وصف_نهاية_الملف",
        "UNDERSCORE_WITH_INDEX": "وصف_عنصر_نائب_مرقم",
    }
    for fn_name, language in (("تهجئة_عرض_رمز_إنجليزية", "en"), ("تهجئة_عرض_رمز_عربية", "ar")):
        lines += [f"عام عرف {fn_name}(القيمة: رمز): نص {{", "    طابق القيمة مع"]
        lang_ctor = "الإنجليزية" if language == "en" else "العربية"
        for token in tokens:
            if token.identity in described:
                body = f"        أرجع نص_المترجم(لغة_تشخيص.{lang_ctor}(), مفتاح_نص_مترجم.{described[token.identity]}());"
            elif token.identity == "UNDERSCORE_OPERATOR" and language == "en":
                body = "        // As written, like every other operator token.\n        أرجع «_»;"
            else:
                body = f"        أرجع «{display(token, language)}»;"
            lines += [
                f"    | رمز.{token.constructor} -> {{",
                body,
                "    }",
            ]
        lines += ["    ;", "}", ""]
    return "\n".join(lines)


def payload_registry_source(tokens: list[Token]) -> str:
    mapping = {
        "None": "بلا",
        "Index": "فهرس",
        "Integer": "عدد_صحيح",
        "Text": "بايتات_نص",
        "Character": "محرف",
        "Boolean": "منطق",
    }
    lines = [
        "// GENERATED by tools/generate/generate_token_surface.py from token_registry.def.",
        "// Canonical token-to-payload contract. Constructors and accessors must obey this mapping.",
        "",
        'استورد sultanc_lexer.tokens.token;',
        "",
        *enum_declaration("فئة_حمولة_رمز", ["بلا", "فهرس", "عدد_صحيح", "بايتات_نص", "محرف", "منطق"]),
        "",
        "عام عرف فئة_حمولة_الرمز(القيمة: رمز): فئة_حمولة_رمز {",
        "    طابق القيمة مع",
    ]
    for token in tokens:
        lines += [
            f"    | رمز.{token.constructor} -> {{",
            f"        أرجع فئة_حمولة_رمز.{mapping[token.payload]}();",
            "    }",
        ]
    lines += ["    ;", "}", ""]
    return "\n".join(lines)

def keyword_registry_source(
    tokens: list[Token], keywords: list[Keyword], bools: list[BoolKeyword],
    deprecated: list[RenamedKeyword]
) -> str:
    by_id = {token.identity: token for token in tokens}
    # Keywords are grouped by their identity's first scalar and byte length
    # (the identifier policy's spelling-only scalars removed and its
    # normalized scalars applied), which is what the descriptor reports.
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from generate_identifier_policy import parse_registry as parse_identifier_policy
    policy = parse_identifier_policy()
    ignored = {int(scalar, 16) for scalar in policy.ignored}
    normalized = {int(source, 16): int(target, 16) for source, target in policy.normalized}

    def identity_key(spelling: str) -> tuple[int, int]:
        kept = [ch for ch in spelling if ord(ch) not in ignored]
        length = sum(len(ch.encode("utf-8")) for ch in kept)
        first = ord(kept[0])
        return (normalized.get(first, first), length)

    # The descriptor's sum of normalized scalars (مجموع_المحارف).
    def identity_sum(spelling: str) -> int:
        kept = [ord(ch) for ch in spelling if ord(ch) not in ignored]
        return sum(normalized.get(value, value) for value in kept)

    grouped: dict[tuple[int, int], list[tuple[str, str]]] = {}
    for keyword in keywords:
        ctor = by_id[keyword.identity].constructor
        result = f"مطابقة_كلمة.محجوزة(رمز.{ctor}())"
        for spelling in (keyword.english, keyword.arabic):
            grouped.setdefault(identity_key(spelling), []).append((spelling, result))
    # A renamed spelling is no keyword: renamed_registry.sn names it.
    for keyword in bools:
        value = "صواب" if keyword.value else "خطأ"
        result = f"مطابقة_كلمة.منطقية({value})"
        for spelling in (keyword.english, keyword.arabic):
            grouped.setdefault(identity_key(spelling), []).append((spelling, result))

    lines = [
        "// GENERATED by tools/generate/generate_token_surface.py from token_registry.def.",
        "// Spelling comes only from the token registry; semantic identity description is frontend-owned.",
        "",
        'استورد sultanc_lexer.tokens.token;',
        'استورد sultanc_span.names.identifier_identity;',
        'استورد sultanc_lexer.keywords.matching;',
        "",
        "عام عرف كلمة_مسجلة(",
        "    النص: &نص,",
        "    البداية: طبيعي,",
        "    النهاية: طبيعي",
        "): مطابقة_كلمة {",
        "    ليكن الوصف: وصف_هوية_معرف = صف_هوية_معرف_في_شريحة(النص, البداية, النهاية);",
        "    أرجع كلمة_مسجلة_بوصف(النص, البداية, النهاية, &الوصف);",
        "}",
        "",
        "// The same with the slice's identity descriptor already computed (the",
        "// lexer computes it once per identifier).",
        "عام عرف كلمة_مسجلة_بوصف(",
        "    النص: &نص,",
        "    البداية: طبيعي,",
        "    النهاية: طبيعي,",
        "    الوصف: &وصف_هوية_معرف",
        "): مطابقة_كلمة {",
        "    إذا (!(*الوصف).صالح || !(*الوصف).لها_محتوى) {",
        "        أرجع مطابقة_كلمة.غير_محجوزة();",
        "    };",
        "    ليكن المجموع: طبيعي = (*الوصف).مجموع_المحارف;",
    ]
    firsts = sorted({key[0] for key in grouped})
    for first in firsts:
        lines += [f"    إذا ((*الوصف).المحرف_الأول == 0x{first:04X}) {{"]
        widths = sorted(width for scalar, width in grouped if scalar == first)
        for width in widths:
            lines += [f"        إذا ((*الوصف).الطول == {width}) {{"]
            for spelling, result in grouped[(first, width)]:
                # The spelling's exact bytes first (no text value is built);
                # another spelling of the same identity takes the full check.
                raw = spelling.encode("utf-8")
                checks = [f"(*النص)[البداية + {i}] == 0x{b:02X}" for i, b in enumerate(raw)]
                lines += [f"            إذا (المجموع == {identity_sum(spelling)}) {{",
                          f"                إذا (النهاية - البداية == {len(raw)}"]
                for check in checks:
                    lines += [f"                    && {check}"]
                lines += ["                ) {", f"                    أرجع {result};", "                };", "            };"]
                lines += [
                    f"            إذا (المجموع == {identity_sum(spelling)}",
                    f"                && تطابق_هوية_معرف_وشريحة(النص, البداية, النهاية, «{spelling}»)) {{",
                    f"                أرجع {result};",
                    "            };",
                ]
            lines += ["        };"]
        lines += ["    };"]
    lines += ["    أرجع مطابقة_كلمة.غير_محجوزة();", "}", ""]
    return "\n".join(lines)


def renamed_registry_source(tokens: list[Token], renamed: list[RenamedKeyword]) -> str:
    by_id = {token.identity: token for token in tokens}
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from generate_identifier_policy import parse_registry as parse_identifier_policy
    policy = parse_identifier_policy()
    ignored = {int(scalar, 16) for scalar in policy.ignored}
    normalized = {int(source, 16): int(target, 16) for source, target in policy.normalized}

    def width(spelling: str) -> int:
        return sum(len(ch.encode("utf-8")) for ch in spelling if ord(ch) not in ignored)

    def total(spelling: str) -> int:
        return sum(normalized.get(ord(ch), ord(ch)) for ch in spelling if ord(ch) not in ignored)

    lines = [
        "// GENERATED by tools/generate/generate_token_surface.py from token_registry.def.",
        "// Renamed keyword spellings (SULTANC__KEYWORD_RENAMED__). The old spelling is",
        "// no keyword: an identifier spelled so is rejected where the keyword was",
        "// written (SULTANC-SYNTAX-RENAMED-SPELLING, compiler/sultanc_lexer/src/names/former_syntax.sn).",
        "",
        'استورد sultanc_lexer.tokens.token;',
        'استورد sultanc_span.names.identifier_identity;',
        "",
        *struct_declaration("تهجئة_كلمة_سابقة", ["القديمة: نص", "الجديدة: نص", "الرمز: رمز"]),
        "",
        "// The renamed spelling the identifier slice spells, with the slice's",
        "// identity descriptor already computed (the lexer computes it once).",
        "عام عرف تهجئة_كلمة_سابقة_بوصف(",
        "    النص: &نص,",
        "    البداية: طبيعي,",
        "    النهاية: طبيعي,",
        "    الوصف: &وصف_هوية_معرف",
        "): اختياري تهجئة_كلمة_سابقة {",
        "    إذا (!(*الوصف).صالح || !(*الوصف).لها_محتوى) {",
        "        أرجع اختياري.لا_شيء();",
        "    };",
    ]
    for entry in renamed:
        ctor = by_id[entry.identity].constructor
        lines += [
            f"    إذا ((*الوصف).الطول == {width(entry.old)} && (*الوصف).مجموع_المحارف == {total(entry.old)}",
            f"        && تطابق_هوية_معرف_وشريحة(النص, البداية, النهاية, «{entry.old}»)) {{",
            f"        ليكن التهجئة: تهجئة_كلمة_سابقة = {{ القديمة: «{entry.old}», الجديدة: «{entry.new}», الرمز: رمز.{ctor}() }};",
            "        أرجع اختياري.موجود(التهجئة);",
            "    };",
        ]
    lines += [
        "    أرجع اختياري.لا_شيء();",
        "}",
        "",
        "// The same for a slice of any text.",
        "عام عرف تهجئة_كلمة_سابقة_في_شريحة(",
        "    النص: &نص,",
        "    البداية: طبيعي,",
        "    النهاية: طبيعي",
        "): اختياري تهجئة_كلمة_سابقة {",
        "    ليكن الوصف: وصف_هوية_معرف = صف_هوية_معرف_في_شريحة(النص, البداية, النهاية);",
        "    أرجع تهجئة_كلمة_سابقة_بوصف(النص, البداية, النهاية, &الوصف);",
        "}",
        "",
    ]
    return "\n".join(lines)


def semantic_registry_source(tokens: list[Token]) -> str:
    keyword_ctors = [token.constructor for token in tokens if token.category == "Keyword"]
    future_ctors = [token.constructor for token in tokens if token.lifecycle == "Future_Reserved"]
    lines = [
        "// GENERATED by tools/generate/generate_token_surface.py from token_registry.def.",
        "// Semantic classification is derived; consumers must not repeat token sets.",
        "",
        'استورد sultanc_lexer.tokens.token;',
        "",
        "عام عرف هل_كلمة_محجوزة(القيمة: رمز): منطقي {",
        "    طابق القيمة مع",
    ]
    for ctor in keyword_ctors:
        lines += [f"    | رمز.{ctor} -> {{", "        أرجع صواب;", "    }"]
    lines += ["    | _ -> {", "        أرجع خطأ;", "    };", "}", ""]
    lines += ["عام عرف هل_رمز_مستقبلي(القيمة: رمز): منطقي {", "    طابق القيمة مع"]
    for ctor in future_ctors:
        lines += [f"    | رمز.{ctor} -> {{", "        أرجع صواب;", "    }"]
    lines += ["    | _ -> {", "        أرجع خطأ;", "    };", "}", ""]
    return "\n".join(lines)


def operator_source(tokens: list[Token], operators: list[Operator]) -> str:
    by_id = {token.identity: token for token in tokens}
    # Registry order is canonical maximal-munch order; verify it rather than silently sorting.
    lengths = [len(item.spelling.encode("utf-8")) for item in operators]
    for index in range(1, len(lengths)):
        if lengths[index] > lengths[index - 1]:
            raise SystemExit("operator registry must be ordered longest-first")
    lines = [
        "// GENERATED by tools/generate/generate_token_surface.py from token_registry.def.",
        "",
        'استورد sultanc_lexer.tokens.token;',
        "",
        *enum_declaration("مطابقة_عامل", ["ليس_عاملا", "عامل بنوع (رمز, عدد)"]),
        "",
        "// The operator at الموضع: dispatched on its first byte, then the",
        "// longest spelling whose remaining bytes follow (maximal munch).",
        "عام عرف العامل_عند(النص: &نص, الموضع: طبيعي): مطابقة_عامل {",
        "    ليكن الطول_الكلي: طبيعي = الطول(*النص) مثل طبيعي;",
        "    إذا (الموضع >= الطول_الكلي) {",
        "        أرجع مطابقة_عامل.ليس_عاملا();",
        "    };",
        "    ليكن الأول: ط8 = (*النص)[الموضع];",
    ]
    groups: dict[int, list[Operator]] = {}
    for operator in operators:
        groups.setdefault(operator.spelling.encode("utf-8")[0], []).append(operator)
    for first, group in groups.items():
        lines.append(f"    إذا (الأول == 0x{first:02X}) {{")
        for operator in group:
            ctor = by_id[operator.identity].constructor
            encoded = operator.spelling.encode("utf-8")
            width = len(encoded)
            if width == 1:
                lines.append(f"        أرجع مطابقة_عامل.عامل(رمز.{ctor}(), 1);")
                break
            conditions = [f"الموضع + {width - 1} < الطول_الكلي"] + [
                f"(*النص)[الموضع + {index}] == 0x{byte:02X}"
                for index, byte in enumerate(encoded) if index > 0
            ]
            lines += [
                f"        إذا ({' && '.join(conditions)}) {{",
                f"            أرجع مطابقة_عامل.عامل(رمز.{ctor}(), {width});",
                "        };",
            ]
        lines.append("    };")
    lines += ["    أرجع مطابقة_عامل.ليس_عاملا();", "}", ""]
    return "\n".join(lines)


def outputs() -> dict[Path, str]:
    tokens, keywords, bools, operators, deprecated = parse_registry()
    return {
        # The C Stage0's copy, bootstrap/include/private/frontend/lexer/token_registry.def,
        # is frozen with Stage0 (bootstrap/FROZEN): it keeps the vocabulary of the
        # commit Stage0 compiles, so it is no output of this generator.
        ROOT / "compiler/sultanc_lexer/src/tokens/token.sn": token_source(tokens),
        ROOT / "compiler/sultanc_lexer/src/tokens/token_identity.sn": token_identity_source(tokens, keywords, operators),
        ROOT / "compiler/sultanc_lexer/src/tokens/payload_registry.sn": payload_registry_source(tokens),
        ROOT / "compiler/sultanc_lexer/src/keywords/keyword_registry.sn": keyword_registry_source(
            tokens, keywords, bools, deprecated
        ),
        ROOT / "compiler/sultanc_lexer/src/keywords/renamed_registry.sn": renamed_registry_source(
            tokens, deprecated
        ),
        ROOT / "compiler/sultanc_lexer/src/tokens/token_registry.sn": semantic_registry_source(tokens),
        ROOT / "compiler/sultanc_lexer/src/scan/operators.sn": operator_source(tokens, operators),
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    mismatches: list[str] = []
    for path, content in outputs().items():
        if args.check:
            if not path.is_file() or path.read_text(encoding="utf-8") != content:
                mismatches.append(str(path.relative_to(ROOT)))
        else:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(content, encoding="utf-8")
    if mismatches:
        print("token surface generation: FAIL", file=sys.stderr)
        for mismatch in mismatches:
            print(f"- generated file is stale: {mismatch}", file=sys.stderr)
        return 1
    if args.check:
        print("token surface generation: PASS")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
