/* <stdint.h>: integer types of a given width (C17 7.20).
 *
 * The C library's own comes first where it has one. __int8_t_defined and
 * __uint32_t_defined say that its <sys/types.h> defined the types.
 *
 * Copyright (c) 2024-2026 Madyan Al-hajebi
 * SPDX-License-Identifier: MIT
 */

#ifndef __CLANG_STDINT_H
#define __CLANG_STDINT_H

#if __STDC_HOSTED__ && __has_include_next(<stdint.h>)
#include_next <stdint.h>
#else

/* A macro is not expanded again in what it gives (C17 6.10.3.4p2), so the
   names of the limits are joined by a macro of their own. */
#define __stdint_join(a, b, c) a##b##c
#define __stdint_name(a, b, c) a##b##c
#define __stdint_c(value, suffix) __stdint_join(value, suffix, )
#define __stdint_uc(value, suffix) __stdint_join(value, U, suffix)

/* 64 bits */
#ifndef __int8_t_defined
typedef __INT64_TYPE__ int64_t;
#endif
typedef __UINT64_TYPE__ uint64_t;
typedef int64_t int_least64_t;
typedef uint64_t uint_least64_t;
typedef int64_t int_fast64_t;
typedef uint64_t uint_fast64_t;
#define INT64_C(value) __stdint_c(value, __INT64_C_SUFFIX__)
#define UINT64_C(value) __stdint_uc(value, __INT64_C_SUFFIX__)
#define INT64_MAX INT64_C(9223372036854775807)
#define INT64_MIN (-INT64_C(9223372036854775807)-1)
#define UINT64_MAX UINT64_C(18446744073709551615)
#define INT_LEAST64_MIN INT64_MIN
#define INT_LEAST64_MAX INT64_MAX
#define UINT_LEAST64_MAX UINT64_MAX
#define INT_FAST64_MIN INT64_MIN
#define INT_FAST64_MAX INT64_MAX
#define UINT_FAST64_MAX UINT64_MAX
#if __STDC_VERSION__ >= 202311L
#define INT64_WIDTH 64
#define UINT64_WIDTH 64
#define INT_LEAST64_WIDTH 64
#define UINT_LEAST64_WIDTH 64
#define INT_FAST64_WIDTH 64
#define UINT_FAST64_WIDTH 64
#endif

/* 32 bits */
#ifndef __int8_t_defined
typedef __INT32_TYPE__ int32_t;
#endif
#ifndef __uint32_t_defined
typedef __UINT32_TYPE__ uint32_t;
#endif
typedef int32_t int_least32_t;
typedef uint32_t uint_least32_t;
typedef int32_t int_fast32_t;
typedef uint32_t uint_fast32_t;
#define INT32_C(value) __stdint_c(value, __INT32_C_SUFFIX__)
#define UINT32_C(value) __stdint_uc(value, __INT32_C_SUFFIX__)
#define INT32_MAX INT32_C(2147483647)
#define INT32_MIN (-INT32_C(2147483647)-1)
#define UINT32_MAX UINT32_C(4294967295)
#define INT_LEAST32_MIN INT32_MIN
#define INT_LEAST32_MAX INT32_MAX
#define UINT_LEAST32_MAX UINT32_MAX
#define INT_FAST32_MIN INT32_MIN
#define INT_FAST32_MAX INT32_MAX
#define UINT_FAST32_MAX UINT32_MAX
#if __STDC_VERSION__ >= 202311L
#define INT32_WIDTH 32
#define UINT32_WIDTH 32
#define INT_LEAST32_WIDTH 32
#define UINT_LEAST32_WIDTH 32
#define INT_FAST32_WIDTH 32
#define UINT_FAST32_WIDTH 32
#endif

/* 16 bits */
#ifndef __int8_t_defined
typedef __INT16_TYPE__ int16_t;
#endif
typedef __UINT16_TYPE__ uint16_t;
typedef int16_t int_least16_t;
typedef uint16_t uint_least16_t;
typedef int16_t int_fast16_t;
typedef uint16_t uint_fast16_t;
#define INT16_C(value) __stdint_c(value, __INT16_C_SUFFIX__)
#define UINT16_C(value) __stdint_uc(value, __INT16_C_SUFFIX__)
#define INT16_MAX INT16_C(32767)
#define INT16_MIN (-INT16_C(32767)-1)
#define UINT16_MAX UINT16_C(65535)
#define INT_LEAST16_MIN INT16_MIN
#define INT_LEAST16_MAX INT16_MAX
#define UINT_LEAST16_MAX UINT16_MAX
#define INT_FAST16_MIN INT16_MIN
#define INT_FAST16_MAX INT16_MAX
#define UINT_FAST16_MAX UINT16_MAX
#if __STDC_VERSION__ >= 202311L
#define INT16_WIDTH 16
#define UINT16_WIDTH 16
#define INT_LEAST16_WIDTH 16
#define UINT_LEAST16_WIDTH 16
#define INT_FAST16_WIDTH 16
#define UINT_FAST16_WIDTH 16
#endif

/* 8 bits */
#ifndef __int8_t_defined
typedef __INT8_TYPE__ int8_t;
#endif
typedef __UINT8_TYPE__ uint8_t;
typedef int8_t int_least8_t;
typedef uint8_t uint_least8_t;
typedef int8_t int_fast8_t;
typedef uint8_t uint_fast8_t;
#define INT8_C(value) __stdint_c(value, __INT8_C_SUFFIX__)
#define UINT8_C(value) __stdint_uc(value, __INT8_C_SUFFIX__)
#define INT8_MAX INT8_C(127)
#define INT8_MIN (-INT8_C(127)-1)
#define UINT8_MAX UINT8_C(255)
#define INT_LEAST8_MIN INT8_MIN
#define INT_LEAST8_MAX INT8_MAX
#define UINT_LEAST8_MAX UINT8_MAX
#define INT_FAST8_MIN INT8_MIN
#define INT_FAST8_MAX INT8_MAX
#define UINT_FAST8_MAX UINT8_MAX
#if __STDC_VERSION__ >= 202311L
#define INT8_WIDTH 8
#define UINT8_WIDTH 8
#define INT_LEAST8_WIDTH 8
#define UINT_LEAST8_WIDTH 8
#define INT_FAST8_WIDTH 8
#define UINT_FAST8_WIDTH 8
#endif

#ifndef __int8_t_defined
#define __int8_t_defined
#endif
#ifndef __uint32_t_defined
#define __uint32_t_defined
#endif

/* The types with the width of a pointer, and the widest */
#ifndef _INTPTR_T
#ifndef __intptr_t_defined
typedef __INTPTR_TYPE__ intptr_t;
#define __intptr_t_defined
#define _INTPTR_T
#endif
#endif
#ifndef _UINTPTR_T
typedef __UINTPTR_TYPE__ uintptr_t;
#define _UINTPTR_T
#endif
typedef __INTMAX_TYPE__ intmax_t;
typedef __UINTMAX_TYPE__ uintmax_t;
#define INTMAX_C(value) __stdint_c(value, __INTMAX_C_SUFFIX__)
#define UINTMAX_C(value) __stdint_c(value, __UINTMAX_C_SUFFIX__)

#define INTPTR_MIN (-__INTPTR_MAX__-1)
#define INTPTR_MAX __INTPTR_MAX__
#define PTRDIFF_MIN (-__PTRDIFF_MAX__-1)
#define PTRDIFF_MAX __PTRDIFF_MAX__
#define INTMAX_MIN (-__INTMAX_MAX__-1)
#define INTMAX_MAX __INTMAX_MAX__
#define UINTPTR_MAX __UINTPTR_MAX__
#define UINTMAX_MAX __UINTMAX_MAX__
#define SIZE_MAX __SIZE_MAX__

#if __STDC_WANT_LIB_EXT1__ >= 1
#define RSIZE_MAX (SIZE_MAX >> 1)
#endif

/* The limits of a type, from its width */
#define __INTN_MIN(n) __stdint_name(INT, n, _MIN)
#define __INTN_MAX(n) __stdint_name(INT, n, _MAX)
#define __UINTN_MAX(n) __stdint_name(UINT, n, _MAX)
#define __INTN_C(n, value) __stdint_name(INT, n, _C(value))
#define __UINTN_C(n, value) __stdint_name(UINT, n, _C(value))

#define SIG_ATOMIC_MIN __INTN_MIN(__SIG_ATOMIC_WIDTH__)
#define SIG_ATOMIC_MAX __INTN_MAX(__SIG_ATOMIC_WIDTH__)
#ifdef __WINT_UNSIGNED__
#define WINT_MIN __UINTN_C(__WINT_WIDTH__, 0)
#define WINT_MAX __UINTN_MAX(__WINT_WIDTH__)
#else
#define WINT_MIN __INTN_MIN(__WINT_WIDTH__)
#define WINT_MAX __INTN_MAX(__WINT_WIDTH__)
#endif

#ifndef WCHAR_MAX
#define WCHAR_MAX __WCHAR_MAX__
#endif
#ifndef WCHAR_MIN
#if __WCHAR_MAX__ == __INTN_MAX(__WCHAR_WIDTH__)
#define WCHAR_MIN __INTN_MIN(__WCHAR_WIDTH__)
#else
#define WCHAR_MIN __UINTN_C(__WCHAR_WIDTH__, 0)
#endif
#endif

#if __STDC_VERSION__ >= 202311L
#define INTPTR_WIDTH __INTPTR_WIDTH__
#define UINTPTR_WIDTH __UINTPTR_WIDTH__
#define INTMAX_WIDTH __INTMAX_WIDTH__
#define UINTMAX_WIDTH __UINTMAX_WIDTH__
#define PTRDIFF_WIDTH __PTRDIFF_WIDTH__
#define SIG_ATOMIC_WIDTH __SIG_ATOMIC_WIDTH__
#define SIZE_WIDTH __SIZE_WIDTH__
#define WCHAR_WIDTH __WCHAR_WIDTH__
#define WINT_WIDTH __WINT_WIDTH__
#endif

#endif

#endif
