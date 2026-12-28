#!/usr/bin/env python3
"""Generate Stage-0 and Stage-1 identifier policy consumers."""

from __future__ import annotations

import argparse
from dataclasses import dataclass
from pathlib import Path
import re
import sys


ROOT = Path(__file__).resolve().parents[2]
REGISTRY = Path(__file__).resolve().parent / "registry/identifier_policy_registry.def"

IGNORED_RE = re.compile(r"^SULTANC__IDENTIFIER_IGNORED_SCALAR__\((0x[0-9A-F]+)\)$")
NORMALIZED_RE = re.compile(
    r"^SULTANC__IDENTIFIER_NORMALIZED_SCALAR__\((0x[0-9A-F]+),\s*(0x[0-9A-F]+)\)$"
)
START_RANGE_RE = re.compile(
    r"^SULTANC__IDENTIFIER_START_RANGE__\((0x[0-9A-F]+),\s*(0x[0-9A-F]+)\)$"
)
START_SCALAR_RE = re.compile(r"^SULTANC__IDENTIFIER_START_SCALAR__\((0x[0-9A-F]+)\)$")
REST_RANGE_RE = re.compile(
    r"^SULTANC__IDENTIFIER_REST_RANGE__\((0x[0-9A-F]+),\s*(0x[0-9A-F]+)\)$"
)
REST_SCALAR_RE = re.compile(r"^SULTANC__IDENTIFIER_REST_SCALAR__\((0x[0-9A-F]+)\)$")


@dataclass(frozen=True)
class ScalarSet:
    ranges: tuple[tuple[str, str], ...]
    scalars: tuple[str, ...]


@dataclass(frozen=True)
class IdentifierPolicy:
    ignored: tuple[str, ...]
    normalized: tuple[tuple[str, str], ...]
    start: ScalarSet
    rest: ScalarSet


def parse_registry() -> IdentifierPolicy:
    ignored: list[str] = []
    normalized: list[tuple[str, str]] = []
    start_ranges: list[tuple[str, str]] = []
    start_scalars: list[str] = []
    rest_ranges: list[tuple[str, str]] = []
    rest_scalars: list[str] = []
    in_comment = False

    for raw in REGISTRY.read_text(encoding="utf-8").splitlines():
        line = raw.strip()
        if in_comment:
            if line.endswith("*/"):
                in_comment = False
            continue
        if line.startswith("/*"):
            in_comment = not line.endswith("*/")
            continue
        if not line:
            continue
        if match := IGNORED_RE.fullmatch(line):
            ignored.append(match.group(1))
        elif match := NORMALIZED_RE.fullmatch(line):
            normalized.append(match.groups())
        elif match := START_RANGE_RE.fullmatch(line):
            start_ranges.append(match.groups())
        elif match := START_SCALAR_RE.fullmatch(line):
            start_scalars.append(match.group(1))
        elif match := REST_RANGE_RE.fullmatch(line):
            rest_ranges.append(match.groups())
        elif match := REST_SCALAR_RE.fullmatch(line):
            rest_scalars.append(match.group(1))
        else:
            raise SystemExit(f"unrecognized identifier-policy registry line: {raw}")

    if not ignored or not start_ranges:
        raise SystemExit("identifier-policy registry is incomplete")

    normalized_sources = [source for source, _ in normalized]
    all_scalars = ignored + normalized_sources + start_scalars + rest_scalars
    if len(all_scalars) != len(set(all_scalars)):
        raise SystemExit("duplicate scalar in identifier-policy registry")
    for lower, upper in [*start_ranges, *rest_ranges]:
        if int(lower, 16) > int(upper, 16):
            raise SystemExit(f"reversed identifier-policy range: {lower}..{upper}")
    # The generated hash and comparison take ASCII bytes as they are.
    for scalar in [*ignored, *normalized_sources, *(target for _, target in normalized)]:
        if int(scalar, 16) < 0x80:
            raise SystemExit(f"identifier policy may not ignore or normalize an ASCII scalar: {scalar}")
    for source, target in normalized:
        source_bytes = chr(int(source, 16)).encode("utf-8")
        target_bytes = chr(int(target, 16)).encode("utf-8")
        if len(source_bytes) != len(target_bytes) or source_bytes[0] != target_bytes[0]:
            raise SystemExit(
                "normalized identifier scalars must preserve UTF-8 width and leading byte "
                f"for keyword dispatch: {source}->{target}"
            )

    return IdentifierPolicy(
        ignored=tuple(ignored),
        normalized=tuple(normalized),
        start=ScalarSet(tuple(start_ranges), tuple(start_scalars)),
        rest=ScalarSet(tuple(rest_ranges), tuple(rest_scalars)),
    )


def c_conditions(scalars: ScalarSet) -> list[str]:
    conditions = [
        f"(__Scalar__ >= UINT32_C({lower}) && __Scalar__ <= UINT32_C({upper}))"
        for lower, upper in scalars.ranges
    ]
    conditions.extend(f"__Scalar__ == UINT32_C({scalar})" for scalar in scalars.scalars)
    return conditions


def c_return_expression(conditions: list[str]) -> str:
    lines = ["    return"]
    for index, condition in enumerate(conditions):
        suffix = " ||" if index + 1 < len(conditions) else ";"
        lines.append(f"        {condition}{suffix}")
    return "\n".join(lines)


def stage0_identity_source(policy: IdentifierPolicy) -> str:
    ignored = c_return_expression(
        [f"__Scalar__ == UINT32_C({scalar})" for scalar in policy.ignored]
    )
    normalized = "\n".join(
        f"    if (__Scalar__ == UINT32_C({source})) return UINT32_C({target});"
        for source, target in policy.normalized
    )
    return f'''/* GENERATED by tools/generate/generate_identifier_policy.py from identifier_policy_registry.def.
 * Do not edit identifier policy here; edit the canonical registry and regenerate.
 */
#include "frontend/identifier_identity.h"
#include "support/text/utf8.h"

#include <string.h>

/* Returns the identifier identity ignores scalar. */
int __Identifier_Identity_Ignores_Scalar__(uint32_t __Scalar__)
{{
{ignored}
}}

/* Returns the identifier identity normalize scalar. */
static uint32_t __Identifier_Identity_Normalize_Scalar__(uint32_t __Scalar__)
{{
{normalized}
    return __Scalar__;
}}

/* Returns the identifier semantic scalar. */
static int __Identifier_Next_Semantic_Scalar__(const unsigned char *__Bytes__,
                                                size_t __Length__,
                                                size_t *__Offset__,
                                                uint32_t *__Out_Scalar__)
{{
    while (*__Offset__ < __Length__)
    {{
        /* Stores the decoded. */
        __Utf8_Decode_Result__ __Decoded__ =
            __Utf8_Decode__(__Bytes__ + *__Offset__, __Length__ - *__Offset__);
        if (!__Decoded__.__Valid__)
        {{
            return -1;
        }}
        *__Offset__ += __Decoded__.__Width__;
        if (!__Identifier_Identity_Ignores_Scalar__(__Decoded__.__Codepoint__))
        {{
            *__Out_Scalar__ = __Identifier_Identity_Normalize_Scalar__(__Decoded__.__Codepoint__);
            return 1;
        }}
    }}
    return 0;
}}

/* Checks whether the identifier identity has content. */
int __Identifier_Identity_Has_Content__(__Text_Slice__ __Text__)
{{
    /* References the bytes. */
    const unsigned char *__Bytes__ = (const unsigned char *)__Text__.__Data__;
    /* Stores the offset. */
    size_t __Offset__ = 0U;
    /* Stores the scalar. */
    uint32_t __Scalar__ = 0U;
    /* Stores the operation result. */
    int __Result__;

    if (__Bytes__ == NULL && __Text__.__Length__ != 0U)
    {{
        return 0;
    }}
    __Result__ = __Identifier_Next_Semantic_Scalar__(
        __Bytes__, __Text__.__Length__, &__Offset__, &__Scalar__);
    return __Result__ == 1;
}}

/* Compares the identifier identity. */
int __Identifier_Identity_Equals__(__Text_Slice__ __Left__, __Text_Slice__ __Right__)
{{
    /* References the left bytes. */
    const unsigned char *__Left_Bytes__ = (const unsigned char *)__Left__.__Data__;
    /* References the right bytes. */
    const unsigned char *__Right_Bytes__ = (const unsigned char *)__Right__.__Data__;
    /* Stores the left offset. */
    size_t __Left_Offset__ = 0U;
    /* Stores the right offset. */
    size_t __Right_Offset__ = 0U;

    if ((__Left_Bytes__ == NULL && __Left__.__Length__ != 0U) ||
        (__Right_Bytes__ == NULL && __Right__.__Length__ != 0U))
    {{
        return 0;
    }}
    for (;;)
    {{
        /* Stores the left scalar. */
        uint32_t __Left_Scalar__ = 0U;
        /* Stores the right scalar. */
        uint32_t __Right_Scalar__ = 0U;
        /* Stores the left result. */
        int __Left_Result__ = __Identifier_Next_Semantic_Scalar__(
            __Left_Bytes__, __Left__.__Length__, &__Left_Offset__, &__Left_Scalar__);
        /* Stores the right result. */
        int __Right_Result__ = __Identifier_Next_Semantic_Scalar__(
            __Right_Bytes__, __Right__.__Length__, &__Right_Offset__, &__Right_Scalar__);
        if (__Left_Result__ < 0 || __Right_Result__ < 0)
        {{
            return 0;
        }}
        if (__Left_Result__ == 0 || __Right_Result__ == 0)
        {{
            return __Left_Result__ == 0 && __Right_Result__ == 0;
        }}
        if (__Left_Scalar__ != __Right_Scalar__)
        {{
            return 0;
        }}
    }}
}}

/* Compares the identifier identity C string. */
int __Identifier_Identity_Equals_Cstr__(__Text_Slice__ __Left__, const char *__Right__)
{{
    /* Stores the right slice. */
    __Text_Slice__ __Right_Slice__;
    if (__Right__ == NULL)
    {{
        return 0;
    }}
    __Right_Slice__.__Data__ = __Right__;
    __Right_Slice__.__Length__ = strlen(__Right__);
    return __Identifier_Identity_Equals__(__Left__, __Right_Slice__);
}}
'''


def stage0_start_source(policy: IdentifierPolicy) -> str:
    conditions = c_conditions(policy.start)
    conditions.append("__Identifier_Identity_Ignores_Scalar__(__Scalar__)")
    expression = c_return_expression(conditions)
    return f'''/* GENERATED by tools/generate/generate_identifier_policy.py from identifier_policy_registry.def.
 * Do not edit identifier policy here; edit the canonical registry and regenerate.
 */
#include "frontend/lexer/character.h"
#include "frontend/identifier_identity.h"

/* Checks whether the lexer is ID start. */
int __Lexer_Is_Id_Start__(uint32_t __Scalar__)
{{
{expression}
}}
'''


def stage0_rest_source(policy: IdentifierPolicy) -> str:
    conditions = ["__Lexer_Is_Id_Start__(__Scalar__)", *c_conditions(policy.rest)]
    expression = c_return_expression(conditions)
    return f'''/* GENERATED by tools/generate/generate_identifier_policy.py from identifier_policy_registry.def.
 * Do not edit identifier policy here; edit the canonical registry and regenerate.
 */
#include "frontend/lexer/character.h"

/* Checks whether the lexer is ID rest. */
int __Lexer_Is_Id_Rest__(uint32_t __Scalar__)
{{
{expression}
}}
'''


def stage1_scalar_checks(scalars: ScalarSet) -> list[str]:
    checks = [
        f"((القيمة >= {lower}) && (القيمة <= {upper}))"
        for lower, upper in scalars.ranges
    ]
    checks.extend(f"(القيمة == {scalar})" for scalar in scalars.scalars)
    return checks


def stage1_if_chain(checks: list[str]) -> str:
    lines: list[str] = []
    for check in checks:
        lines.extend([
            f"    إذا ({check}) {{",
            "        أرجع صواب;",
            "    };",
        ])
    return "\n".join(lines)


def stage1_identity_source(policy: IdentifierPolicy) -> str:
    ignored_checks = stage1_if_chain([f"(القيمة == {scalar})" for scalar in policy.ignored])
    normalized_checks = "\n".join(
        f"    إذا (القيمة == {source}) {{ أرجع {target}; }};"
        for source, target in policy.normalized
    )
    return f'''// GENERATED by tools/generate/generate_identifier_policy.py from identifier_policy_registry.def.
// Do not edit identifier policy here; edit the canonical registry and regenerate.

import std.str.validations;
import std.string.utf8;
import std.slice.cmp;

// الهوية الدلالية لمعرف SultanC تزيل محارف التهجئة المسجلة وتطبع المحارف المسجلة فقط.
// لا تطبق هذه الطبقة ترجمة بين العربية والإنجليزية.
عام عرف محرف_تهجئة_معرف(القيمة: ط32): منطقي {{
{ignored_checks}
    أرجع خطأ;
}}

عام عرف طبع_محرف_هوية_معرف(القيمة: ط32): ط32 {{
{normalized_checks}
    أرجع القيمة;
}}

// One scalar of النص at الموضع (before النهاية), packed as width << 32 |
// value; 0 when invalid. ASCII and two-byte sequences (Arabic letters) are
// decoded here, in the caller; longer ones by std's decoder, in a call.
@@تضمين(دائما)
عرف فك_هوية_معرف_سريع(النص: &نص, الموضع: طبيعي, النهاية: طبيعي): ط64 {{
    إذا (الموضع >= النهاية) {{ أرجع 0; }};
    ليكن الأول: ط8 = (*النص)[الموضع];
    إذا (الأول < 0x80) {{ أرجع (1 مثل ط64) << 32 | (الأول مثل ط64); }};
    إذا (الأول >= 0xC2 && الأول <= 0xDF && الموضع + 1 < النهاية) {{
        ليكن الثاني: ط8 = (*النص)[الموضع + 1];
        إذا ((الثاني & 0xC0) == 0x80) {{
            أرجع (2 مثل ط64) << 32 | ((((الأول & 0x1F) مثل ط64) << 6) | ((الثاني & 0x3F) مثل ط64));
        }};
        أرجع 0;
    }};
    أرجع فك_هوية_معرف_طويل(النص, الموضع, النهاية);
}}

@@تضمين(أبدا)
عرف فك_هوية_معرف_طويل(النص: &نص, الموضع: طبيعي, النهاية: طبيعي): ط64 {{
    ليكن المفكوك: فك_يوتيف8 = فك_محرف_يوتيف8(النص, الموضع);
    إذا (!المفكوك.صالح || الموضع + (المفكوك.العرض مثل طبيعي) > النهاية) {{ أرجع 0; }};
    أرجع (المفكوك.العرض مثل ط64) << 32 | (المفكوك.القيمة مثل ط64);
}}

// The same over a byte vector.
@@تضمين(دائما)
عرف فك_هوية_بايتات_سريع(البايتات: &متجه ط8, الموضع: طبيعي, النهاية: طبيعي): ط64 {{
    إذا (الموضع >= النهاية) {{ أرجع 0; }};
    ليكن الأول: ط8 = (*البايتات)[الموضع];
    إذا (الأول < 0x80) {{ أرجع (1 مثل ط64) << 32 | (الأول مثل ط64); }};
    إذا (الأول >= 0xC2 && الأول <= 0xDF && الموضع + 1 < النهاية) {{
        ليكن الثاني: ط8 = (*البايتات)[الموضع + 1];
        إذا ((الثاني & 0xC0) == 0x80) {{
            أرجع (2 مثل ط64) << 32 | ((((الأول & 0x1F) مثل ط64) << 6) | ((الثاني & 0x3F) مثل ط64));
        }};
        أرجع 0;
    }};
    أرجع فك_هوية_بايتات_طويلة(البايتات, الموضع, النهاية);
}}

@@تضمين(أبدا)
عرف فك_هوية_بايتات_طويلة(البايتات: &متجه ط8, الموضع: طبيعي, النهاية: طبيعي): ط64 {{
    ليكن المفكوك: فك_يوتيف8 = فك_محرف_يوتيف8_من_بايتات(البايتات, الموضع);
    إذا (!المفكوك.صالح || الموضع + (المفكوك.العرض مثل طبيعي) > النهاية) {{ أرجع 0; }};
    أرجع (المفكوك.العرض مثل ط64) << 32 | (المفكوك.القيمة مثل ط64);
}}

@@اشتق(نسخ، استنساخ)
عام بنية وصف_هوية_معرف {{
    صالح: منطقي,
    لها_محتوى: منطقي,
    الطول: طبيعي,
    البايت_الأول: ط8,
    // The first scalar of the identity (normalized).
    المحرف_الأول: ط32,
    // The sum of the identity's (normalized) scalars: with the first scalar
    // and the length, a cheap key that rules out most keyword comparisons.
    مجموع_المحارف: طبيعي
}}

عام عرف صف_هوية_معرف_في_شريحة(
    النص: &نص,
    البداية: طبيعي,
    النهاية: طبيعي
): وصف_هوية_معرف {{
    ليكن غير_صالح: وصف_هوية_معرف = {{
        صالح: خطأ,
        لها_محتوى: خطأ,
        الطول: 0,
        البايت_الأول: 0,
        المحرف_الأول: 0,
        مجموع_المحارف: 0
    }};
    إذا (النهاية < البداية) {{
        أرجع غير_صالح;
    }};
    ليكن الموضع: متغير طبيعي = البداية;
    ليكن العدد: متغير طبيعي = 0;
    ليكن الأول: متغير ط8 = 0;
    ليكن المحرف_الأول: متغير ط32 = 0;
    ليكن المجموع: متغير طبيعي = 0;
    ليكن له_محتوى: متغير منطقي = خطأ;
    طالما (الموضع < النهاية) {{
        // An ASCII byte is its own scalar, neither ignored nor normalized.
        ليكن البايت: ط8 = (*النص)[الموضع];
        إذا (البايت < 0x80) {{
            إذا (!له_محتوى) {{
                الأول := البايت;
                المحرف_الأول := البايت مثل ط32;
                له_محتوى := صواب;
            }};
            المجموع := المجموع + (البايت مثل طبيعي);
            العدد := العدد + 1;
            الموضع := الموضع + 1;
            استمر;
        }};
        ليكن المفكوك: ط64 = فك_هوية_معرف_سريع(النص, الموضع, النهاية);
        إذا (المفكوك == 0) {{
            أرجع غير_صالح;
        }};
        ليكن العرض: طبيعي = (المفكوك >> 32) مثل طبيعي;
        إذا (!محرف_تهجئة_معرف((المفكوك & 0xFFFFFFFF) مثل ط32)) {{
            ليكن المطبع: ط32 = طبع_محرف_هوية_معرف((المفكوك & 0xFFFFFFFF) مثل ط32);
            إذا (!له_محتوى) {{
                الأول := (*النص)[الموضع];
                المحرف_الأول := المطبع;
                له_محتوى := صواب;
            }};
            المجموع := المجموع + (المطبع مثل طبيعي);
            العدد := العدد + العرض;
        }};
        الموضع := الموضع + العرض;
    }}
    ليكن الناتج: وصف_هوية_معرف = {{
        صالح: صواب,
        لها_محتوى: له_محتوى,
        الطول: العدد,
        البايت_الأول: الأول,
        المحرف_الأول: المحرف_الأول,
        مجموع_المحارف: المجموع
    }};
    أرجع الناتج;
}}

عام عرف طول_هوية_معرف_في_شريحة(
    النص: &نص,
    البداية: طبيعي,
    النهاية: طبيعي
): طبيعي {{
    ليكن الوصف: وصف_هوية_معرف = صف_هوية_معرف_في_شريحة(النص, البداية, النهاية);
    إذا (!الوصف.صالح) {{
        أرجع 0;
    }};
    أرجع الوصف.الطول;
}}

عام عرف هوية_معرف_لها_محتوى_في_شريحة(
    النص: &نص,
    البداية: طبيعي,
    النهاية: طبيعي
): منطقي {{
    ليكن الوصف: وصف_هوية_معرف = صف_هوية_معرف_في_شريحة(النص, البداية, النهاية);
    أرجع الوصف.صالح && الوصف.لها_محتوى;
}}

عام عرف تطابق_هوية_معرف_وشريحة(
    النص: &نص,
    البداية: طبيعي,
    النهاية: طبيعي,
    المطلوب: نص
): منطقي {{
    إذا (النهاية < البداية) {{
        أرجع خطأ;
    }};
    ليكن الأصل_المطلوب: نص = المطلوب;
    ليكن حد_المطلوب: طبيعي = الطول(الأصل_المطلوب) مثل طبيعي;
    ليكن أ: متغير طبيعي = البداية;
    ليكن ب: متغير طبيعي = 0;
    طالما (صواب) {{
        // Two ASCII bytes are two scalars, equal only when the bytes are.
        إذا (أ < النهاية && ب < حد_المطلوب && (*النص)[أ] < 0x80 && الأصل_المطلوب[ب] < 0x80) {{
            إذا ((*النص)[أ] != الأصل_المطلوب[ب]) {{ أرجع خطأ; }};
            أ := أ + 1;
            ب := ب + 1;
            استمر;
        }};
        // The next identity scalar on each side (spelling-only ones skipped).
        ليكن قيمة_أ: متغير ط64 = 0;
        ليكن وجد_أ: متغير منطقي = خطأ;
        طالما (!وجد_أ && (أ < النهاية)) {{
            قيمة_أ := فك_هوية_معرف_سريع(النص, أ, النهاية);
            إذا (قيمة_أ == 0) {{ أرجع خطأ; }};
            إذا (محرف_تهجئة_معرف((قيمة_أ & 0xFFFFFFFF) مثل ط32)) {{
                أ := أ + ((قيمة_أ >> 32) مثل طبيعي);
            }} وإلا {{
                وجد_أ := صواب;
            }};
        }}
        ليكن قيمة_ب: متغير ط64 = 0;
        ليكن وجد_ب: متغير منطقي = خطأ;
        طالما (!وجد_ب && (ب < حد_المطلوب)) {{
            قيمة_ب := فك_هوية_معرف_سريع(&الأصل_المطلوب, ب, حد_المطلوب);
            إذا (قيمة_ب == 0) {{ أرجع خطأ; }};
            إذا (محرف_تهجئة_معرف((قيمة_ب & 0xFFFFFFFF) مثل ط32)) {{
                ب := ب + ((قيمة_ب >> 32) مثل طبيعي);
            }} وإلا {{
                وجد_ب := صواب;
            }};
        }}
        إذا (!وجد_أ || !وجد_ب) {{
            أرجع !وجد_أ && !وجد_ب;
        }};
        إذا (طبع_محرف_هوية_معرف((قيمة_أ & 0xFFFFFFFF) مثل ط32)
            != طبع_محرف_هوية_معرف((قيمة_ب & 0xFFFFFFFF) مثل ط32)) {{
            أرجع خطأ;
        }};
        أ := أ + ((قيمة_أ >> 32) مثل طبيعي);
        ب := ب + ((قيمة_ب >> 32) مثل طبيعي);
    }}
    أرجع صواب;
}}

عام عرف انسخ_هوية_معرف_من_شريحة(
    النص: &نص,
    البداية: طبيعي,
    النهاية: طبيعي
): متجه ط8 {{
    ليكن الناتج: متغير متجه ط8 = [];
    // The identity is at most as long as the slice.
    إذا (النهاية > البداية) {{ احجز_سعة(الناتج, النهاية - البداية); }};
    ليكن الموضع: متغير طبيعي = البداية;
    طالما (الموضع < النهاية) {{
        // An ASCII byte is copied as it is.
        ليكن البايت: ط8 = (*النص)[الموضع];
        إذا (البايت < 0x80) {{
            ألحق(الناتج, البايت);
            الموضع := الموضع + 1;
            استمر;
        }};
        ليكن المفكوك: ط64 = فك_هوية_معرف_سريع(النص, الموضع, النهاية);
        إذا (المفكوك == 0) {{
            أرجع الناتج;
        }};
        ليكن القيمة: ط32 = (المفكوك & 0xFFFFFFFF) مثل ط32;
        إذا (!محرف_تهجئة_معرف(القيمة)) {{
            ليكن المطبّع: ط32 = طبع_محرف_هوية_معرف(القيمة);
            إذا (المطبّع < 0x80) {{
                ألحق(الناتج, المطبّع مثل ط8);
            }} وإلا إذا (المطبّع < 0x800) {{
                ألحق(الناتج, (0xC0 | (المطبّع >> 6)) مثل ط8);
                ألحق(الناتج, (0x80 | (المطبّع & 0x3F)) مثل ط8);
            }} وإلا {{
                طابق ألحق_محرف_يوتيف8(الناتج, المطبّع) مع
                | نتيجة_ترميز_يوتيف8.مشفر(الجديدة) -> {{
                    الناتج := الجديدة;
                }}
                | نتيجة_ترميز_يوتيف8.قيمة_غير_صالحة -> {{
                    ليكن الفارغ: متجه ط8 = [];
                    أرجع الفارغ;
                }};
            }};
        }};
        الموضع := الموضع + ((المفكوك >> 32) مثل طبيعي);
    }}
    أرجع الناتج;
}}

عام عرف انسخ_تهجئة_معرف_من_شريحة(
    النص: &نص,
    البداية: طبيعي,
    النهاية: طبيعي
): متجه ط8 {{
    ليكن الناتج: متغير متجه ط8 = [];
    ليكن الموضع: متغير طبيعي = البداية;
    طالما (الموضع < النهاية && الموضع < (الطول(*النص) مثل طبيعي)) {{
        ألحق(الناتج, (*النص)[الموضع]);
        الموضع := الموضع + 1;
    }}
    أرجع الناتج;
}}

عام عرف انسخ_هوية_معرف_من_نص(النص: &نص): متجه ط8 {{
    ليكن الأصل: نص = *النص;
    ليكن النهاية: طبيعي = الطول(الأصل) مثل طبيعي;
    أرجع انسخ_هوية_معرف_من_شريحة(&الأصل, 0, النهاية);
}}

عام عرف هويتان_معرفيتان_متساويتان(
    الأولى: &متجه ط8,
    الثانية: &متجه ط8
): منطقي {{
    أرجع متجها_بايتات_متساويان(الأولى, الثانية);
}}

// Stable bounded hash for canonical identifier identity. Hashing operates on
// canonical Unicode scalars so normalized source spellings share the same bucket.
عام عرف هاش_هوية_معرف_بايتات(الهوية: &متجه ط8): طبيعي {{
    ليكن النهاية: طبيعي = الطول(*الهوية) مثل طبيعي;
    ليكن الهاش: متغير طبيعي = 0;
    ليكن الموضع: متغير طبيعي = 0;
    طالما (الموضع < النهاية) {{
        // An ASCII byte is its own scalar, and no ASCII scalar is ignored or
        // normalized (the generator checks it).
        ليكن البايت: ط8 = (*الهوية)[الموضع];
        إذا (البايت < 0x80) {{
            الهاش := ((الهاش * 257) + (البايت مثل طبيعي)) % 1048573;
            الموضع := الموضع + 1;
            استمر;
        }};
        ليكن المفكوك: ط64 = فك_هوية_بايتات_سريع(الهوية, الموضع, النهاية);
        إذا (المفكوك == 0) {{ أرجع 0; }};
        ليكن القيمة: طبيعي = طبع_محرف_هوية_معرف((المفكوك & 0xFFFFFFFF) مثل ط32) مثل طبيعي;
        الهاش := ((الهاش * 257) + القيمة) % 1048573;
        الموضع := الموضع + ((المفكوك >> 32) مثل طبيعي);
    }}
    أرجع الهاش;
}}

// Hash source identity without allocating its canonical byte vector. Spelling
// characters are skipped and registered scalar variants are normalized.
عام عرف هاش_هوية_معرف_في_شريحة(
    النص: &نص,
    البداية: طبيعي,
    النهاية: طبيعي
): طبيعي {{
    ليكن الموضع: متغير طبيعي = البداية;
    ليكن الهاش: متغير طبيعي = 0;
    طالما (الموضع < النهاية) {{
        // ASCII as in هاش_هوية_معرف_بايتات.
        ليكن البايت: ط8 = (*النص)[الموضع];
        إذا (البايت < 0x80) {{
            الهاش := ((الهاش * 257) + (البايت مثل طبيعي)) % 1048573;
            الموضع := الموضع + 1;
            استمر;
        }};
        ليكن المفكوك: ط64 = فك_هوية_معرف_سريع(النص, الموضع, النهاية);
        إذا (المفكوك == 0) {{
            أرجع 0;
        }};
        ليكن القيمة: ط32 = (المفكوك & 0xFFFFFFFF) مثل ط32;
        إذا (!محرف_تهجئة_معرف(القيمة)) {{
            الهاش := ((الهاش * 257) + (طبع_محرف_هوية_معرف(القيمة) مثل طبيعي)) % 1048573;
        }};
        الموضع := الموضع + ((المفكوك >> 32) مثل طبيعي);
    }}
    أرجع الهاش;
}}

عام عرف هاش_هوية_معرف_في_نص(النص: &نص): طبيعي {{
    ليكن الأصل: نص = *النص;
    ليكن النهاية: طبيعي = الطول(الأصل) مثل طبيعي;
    أرجع هاش_هوية_معرف_في_شريحة(&الأصل, 0, النهاية);
}}

// Compare a canonical identity vector directly with a source slice. Both sides
// are decoded as scalars so registered normalization remains allocation-free.
عام عرف تطابق_هوية_بايتات_وشريحة(
    الهوية: &متجه ط8,
    النص: &نص,
    البداية: طبيعي,
    النهاية: طبيعي
): منطقي {{
    ليكن حد_الهوية: طبيعي = الطول(*الهوية) مثل طبيعي;
    ليكن موضع_المصدر: متغير طبيعي = البداية;
    ليكن موضع_الهوية: متغير طبيعي = 0;
    طالما (موضع_المصدر < النهاية) {{
        // An ASCII source byte matches only the same identity byte: any other
        // identity scalar, normalized, is not ASCII.
        ليكن بايت_المصدر: ط8 = (*النص)[موضع_المصدر];
        إذا (بايت_المصدر < 0x80) {{
            إذا (موضع_الهوية >= حد_الهوية || (*الهوية)[موضع_الهوية] != بايت_المصدر) {{ أرجع خطأ; }};
            موضع_المصدر := موضع_المصدر + 1;
            موضع_الهوية := موضع_الهوية + 1;
            استمر;
        }};
        ليكن مفكوك_المصدر: ط64 = فك_هوية_معرف_سريع(النص, موضع_المصدر, النهاية);
        إذا (مفكوك_المصدر == 0) {{
            أرجع خطأ;
        }};
        موضع_المصدر := موضع_المصدر + ((مفكوك_المصدر >> 32) مثل طبيعي);
        ليكن قيمة_المصدر: ط32 = (مفكوك_المصدر & 0xFFFFFFFF) مثل ط32;
        إذا (!محرف_تهجئة_معرف(قيمة_المصدر)) {{
            إذا (موضع_الهوية >= حد_الهوية) {{ أرجع خطأ; }};
            ليكن مفكوك_الهوية: ط64 = فك_هوية_بايتات_سريع(الهوية, موضع_الهوية, حد_الهوية);
            إذا (مفكوك_الهوية == 0) {{ أرجع خطأ; }};
            إذا (
                طبع_محرف_هوية_معرف(قيمة_المصدر)
                != طبع_محرف_هوية_معرف((مفكوك_الهوية & 0xFFFFFFFF) مثل ط32)
            ) {{
                أرجع خطأ;
            }};
            موضع_الهوية := موضع_الهوية + ((مفكوك_الهوية >> 32) مثل طبيعي);
        }};
    }}
    أرجع موضع_الهوية == حد_الهوية;
}}

عام عرف تطابق_هوية_بايتات_ونص(الهوية: &متجه ط8, النص: &نص): منطقي {{
    ليكن الأصل: نص = *النص;
    ليكن النهاية: طبيعي = الطول(الأصل) مثل طبيعي;
    أرجع تطابق_هوية_بايتات_وشريحة(الهوية, &الأصل, 0, النهاية);
}}
'''


def stage1_identifiers_source(policy: IdentifierPolicy) -> str:
    start_checks = stage1_if_chain(stage1_scalar_checks(policy.start))
    rest_checks = stage1_if_chain(stage1_scalar_checks(policy.rest))
    return f'''// GENERATED by tools/generate/generate_identifier_policy.py from identifier_policy_registry.def.
// Do not edit identifier policy here; edit the canonical registry and regenerate.

استورد sultanc_span.names.identifier_identity;

// سياسة معرفات SultanC صريحة: ASCII اللاتيني + العربية، لا "أي Unicode صالح".
عام عرف بداية_معرف(القيمة: ط32): منطقي {{
{start_checks}
    أرجع محرف_تهجئة_معرف(القيمة);
}}

عام عرف تتمة_معرف(القيمة: ط32): منطقي {{
    إذا (بداية_معرف(القيمة)) {{
        أرجع صواب;
    }};
{rest_checks}
    أرجع خطأ;
}}
'''


def outputs(policy: IdentifierPolicy) -> dict[Path, str]:
    return {
        ROOT / "bootstrap/src/frontend/identifier_identity.c": stage0_identity_source(policy),
        ROOT / "bootstrap/src/frontend/lexer/lexer_character_is_id_start.c": stage0_start_source(policy),
        ROOT / "bootstrap/src/frontend/lexer/lexer_character_is_id_rest.c": stage0_rest_source(policy),
        ROOT / "compiler/sultanc_span/src/names/identifier_identity.sn": stage1_identity_source(policy),
        ROOT / "compiler/sultanc_lexer/src/scan/identifiers.sn": stage1_identifiers_source(policy),
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    mismatches: list[str] = []

    for path, content in outputs(parse_registry()).items():
        if args.check:
            if not path.is_file() or path.read_text(encoding="utf-8") != content:
                mismatches.append(str(path.relative_to(ROOT)))
        else:
            path.write_text(content, encoding="utf-8")

    if mismatches:
        print("identifier policy generation: FAIL", file=sys.stderr)
        for mismatch in mismatches:
            print(f"- generated file is stale: {mismatch}", file=sys.stderr)
        return 1
    if args.check:
        print("identifier policy generation: PASS")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
