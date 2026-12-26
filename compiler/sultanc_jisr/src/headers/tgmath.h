/* <tgmath.h>: one name for a function of <math.h> and <complex.h> and every
 * type (C17 7.25).
 *
 * A name is a macro over functions overloaded by type. Its arguments are
 * converted to the type they share. Apple's own comes first.
 *
 * Copyright (c) 2024-2026 Madyan Al-hajebi
 * SPDX-License-Identifier: MIT
 */

#ifndef __CLANG_TGMATH_H
#define __CLANG_TGMATH_H

#include <math.h>
#if defined(__APPLE__) && __STDC_HOSTED__ && __has_include_next(<tgmath.h>)
#include_next <tgmath.h>
#else
#include <complex.h>

#define __TG_FUNCTION __attribute__((__overloadable__, __always_inline__))
#define __TG_OVERLOAD __attribute__((__overloadable__))

/* DEFINE for each real type, with what ends the name of its function. */
#define __TG_EACH(DEFINE, name) DEFINE(float, name, f) DEFINE(double, name, ) DEFINE(long double, name, l)

/* The type an argument counts as: an integer counts as double, and nothing
   else that is not a number is accepted. */
typedef void __tg_not_a_number;
static __tg_not_a_number __tg_counts_as(...) __attribute__((__unavailable__, __overloadable__));
static double __TG_OVERLOAD __tg_counts_as(int);
static double __TG_OVERLOAD __tg_counts_as(unsigned int);
static double __TG_OVERLOAD __tg_counts_as(long);
static double __TG_OVERLOAD __tg_counts_as(unsigned long);
static double __TG_OVERLOAD __tg_counts_as(long long);
static double __TG_OVERLOAD __tg_counts_as(unsigned long long);
#define __TG_SAME(T, name, s) \
  static T __TG_OVERLOAD name(T); \
  static T _Complex __TG_OVERLOAD name(T _Complex);
__TG_EACH(__TG_SAME, __tg_counts_as)
#undef __TG_SAME

/* A cast to the type that one, two or three arguments share. */
#define __tg_as1(x) (__typeof__(__tg_counts_as(x)))
#define __tg_as2(x, y) (__typeof__(__tg_counts_as(x) + __tg_counts_as(y)))
#define __tg_as3(x, y, z) (__typeof__(__tg_counts_as(x) + __tg_counts_as(y) + __tg_counts_as(z)))

/* One argument, real or complex */
#define __TG_DEFINE(T, name, s) \
  static T __TG_FUNCTION __tg_##name(T __x) { return name##s(__x); } \
  static T _Complex __TG_FUNCTION __tg_##name(T _Complex __x) { return c##name##s(__x); }
__TG_EACH(__TG_DEFINE, acos)
__TG_EACH(__TG_DEFINE, asin)
__TG_EACH(__TG_DEFINE, atan)
__TG_EACH(__TG_DEFINE, acosh)
__TG_EACH(__TG_DEFINE, asinh)
__TG_EACH(__TG_DEFINE, atanh)
__TG_EACH(__TG_DEFINE, cos)
__TG_EACH(__TG_DEFINE, sin)
__TG_EACH(__TG_DEFINE, tan)
__TG_EACH(__TG_DEFINE, cosh)
__TG_EACH(__TG_DEFINE, sinh)
__TG_EACH(__TG_DEFINE, tanh)
__TG_EACH(__TG_DEFINE, exp)
__TG_EACH(__TG_DEFINE, log)
__TG_EACH(__TG_DEFINE, sqrt)
#undef __TG_DEFINE
#undef acos
#define acos(x) __tg_acos(__tg_as1(x)(x))
#undef asin
#define asin(x) __tg_asin(__tg_as1(x)(x))
#undef atan
#define atan(x) __tg_atan(__tg_as1(x)(x))
#undef acosh
#define acosh(x) __tg_acosh(__tg_as1(x)(x))
#undef asinh
#define asinh(x) __tg_asinh(__tg_as1(x)(x))
#undef atanh
#define atanh(x) __tg_atanh(__tg_as1(x)(x))
#undef cos
#define cos(x) __tg_cos(__tg_as1(x)(x))
#undef sin
#define sin(x) __tg_sin(__tg_as1(x)(x))
#undef tan
#define tan(x) __tg_tan(__tg_as1(x)(x))
#undef cosh
#define cosh(x) __tg_cosh(__tg_as1(x)(x))
#undef sinh
#define sinh(x) __tg_sinh(__tg_as1(x)(x))
#undef tanh
#define tanh(x) __tg_tanh(__tg_as1(x)(x))
#undef exp
#define exp(x) __tg_exp(__tg_as1(x)(x))
#undef log
#define log(x) __tg_log(__tg_as1(x)(x))
#undef sqrt
#define sqrt(x) __tg_sqrt(__tg_as1(x)(x))

/* Two arguments, real or complex */
#define __TG_DEFINE(T, name, s) \
  static T __TG_FUNCTION __tg_##name(T __x, T __y) { return name##s(__x, __y); } \
  static T _Complex __TG_FUNCTION __tg_##name(T _Complex __x, T _Complex __y) { return c##name##s(__x, __y); }
__TG_EACH(__TG_DEFINE, pow)
#undef __TG_DEFINE
#undef pow
#define pow(x, y) __tg_pow(__tg_as2(x, y)(x), __tg_as2(x, y)(y))

/* One argument, real */
#define __TG_DEFINE(T, name, s) \
  static T __TG_FUNCTION __tg_##name(T __x) { return name##s(__x); }
__TG_EACH(__TG_DEFINE, cbrt)
__TG_EACH(__TG_DEFINE, ceil)
__TG_EACH(__TG_DEFINE, erf)
__TG_EACH(__TG_DEFINE, erfc)
__TG_EACH(__TG_DEFINE, exp2)
__TG_EACH(__TG_DEFINE, expm1)
__TG_EACH(__TG_DEFINE, floor)
__TG_EACH(__TG_DEFINE, lgamma)
__TG_EACH(__TG_DEFINE, log10)
__TG_EACH(__TG_DEFINE, log1p)
__TG_EACH(__TG_DEFINE, log2)
__TG_EACH(__TG_DEFINE, logb)
__TG_EACH(__TG_DEFINE, nearbyint)
__TG_EACH(__TG_DEFINE, rint)
__TG_EACH(__TG_DEFINE, round)
__TG_EACH(__TG_DEFINE, tgamma)
__TG_EACH(__TG_DEFINE, trunc)
#undef __TG_DEFINE
#undef cbrt
#define cbrt(x) __tg_cbrt(__tg_as1(x)(x))
#undef ceil
#define ceil(x) __tg_ceil(__tg_as1(x)(x))
#undef erf
#define erf(x) __tg_erf(__tg_as1(x)(x))
#undef erfc
#define erfc(x) __tg_erfc(__tg_as1(x)(x))
#undef exp2
#define exp2(x) __tg_exp2(__tg_as1(x)(x))
#undef expm1
#define expm1(x) __tg_expm1(__tg_as1(x)(x))
#undef floor
#define floor(x) __tg_floor(__tg_as1(x)(x))
#undef lgamma
#define lgamma(x) __tg_lgamma(__tg_as1(x)(x))
#undef log10
#define log10(x) __tg_log10(__tg_as1(x)(x))
#undef log1p
#define log1p(x) __tg_log1p(__tg_as1(x)(x))
#undef log2
#define log2(x) __tg_log2(__tg_as1(x)(x))
#undef logb
#define logb(x) __tg_logb(__tg_as1(x)(x))
#undef nearbyint
#define nearbyint(x) __tg_nearbyint(__tg_as1(x)(x))
#undef rint
#define rint(x) __tg_rint(__tg_as1(x)(x))
#undef round
#define round(x) __tg_round(__tg_as1(x)(x))
#undef tgamma
#define tgamma(x) __tg_tgamma(__tg_as1(x)(x))
#undef trunc
#define trunc(x) __tg_trunc(__tg_as1(x)(x))

/* Two arguments, real */
#define __TG_DEFINE(T, name, s) \
  static T __TG_FUNCTION __tg_##name(T __x, T __y) { return name##s(__x, __y); }
__TG_EACH(__TG_DEFINE, atan2)
__TG_EACH(__TG_DEFINE, copysign)
__TG_EACH(__TG_DEFINE, fdim)
__TG_EACH(__TG_DEFINE, fmax)
__TG_EACH(__TG_DEFINE, fmin)
__TG_EACH(__TG_DEFINE, fmod)
__TG_EACH(__TG_DEFINE, hypot)
__TG_EACH(__TG_DEFINE, nextafter)
__TG_EACH(__TG_DEFINE, remainder)
#undef __TG_DEFINE
#undef atan2
#define atan2(x, y) __tg_atan2(__tg_as2(x, y)(x), __tg_as2(x, y)(y))
#undef copysign
#define copysign(x, y) __tg_copysign(__tg_as2(x, y)(x), __tg_as2(x, y)(y))
#undef fdim
#define fdim(x, y) __tg_fdim(__tg_as2(x, y)(x), __tg_as2(x, y)(y))
#undef fmax
#define fmax(x, y) __tg_fmax(__tg_as2(x, y)(x), __tg_as2(x, y)(y))
#undef fmin
#define fmin(x, y) __tg_fmin(__tg_as2(x, y)(x), __tg_as2(x, y)(y))
#undef fmod
#define fmod(x, y) __tg_fmod(__tg_as2(x, y)(x), __tg_as2(x, y)(y))
#undef hypot
#define hypot(x, y) __tg_hypot(__tg_as2(x, y)(x), __tg_as2(x, y)(y))
#undef nextafter
#define nextafter(x, y) __tg_nextafter(__tg_as2(x, y)(x), __tg_as2(x, y)(y))
#undef remainder
#define remainder(x, y) __tg_remainder(__tg_as2(x, y)(x), __tg_as2(x, y)(y))

/* Those with parameters of their own */
#define __TG_DEFINE(T, name, s) \
  static T __TG_FUNCTION __tg_##name(T __x, T __y, T __z) { return name##s(__x, __y, __z); }
__TG_EACH(__TG_DEFINE, fma)
#undef __TG_DEFINE
#undef fma
#define fma(x, y, z) __tg_fma(__tg_as3(x, y, z)(x), __tg_as3(x, y, z)(y), __tg_as3(x, y, z)(z))

#define __TG_DEFINE(T, name, s) \
  static T __TG_FUNCTION __tg_##name(T __x, int *__exponent) { return name##s(__x, __exponent); }
__TG_EACH(__TG_DEFINE, frexp)
#undef __TG_DEFINE
#undef frexp
#define frexp(x, y) __tg_frexp(__tg_as1(x)(x), y)

#define __TG_DEFINE(T, name, s) \
  static T __TG_FUNCTION __tg_##name(T __x, T __y, int *__quotient) { return name##s(__x, __y, __quotient); }
__TG_EACH(__TG_DEFINE, remquo)
#undef __TG_DEFINE
#undef remquo
#define remquo(x, y, z) __tg_remquo(__tg_as2(x, y)(x), __tg_as2(x, y)(y), z)

#define __TG_DEFINE(T, name, s) \
  static T __TG_FUNCTION __tg_##name(T __x, long double __y) { return name##s(__x, __y); }
__TG_EACH(__TG_DEFINE, nexttoward)
#undef __TG_DEFINE
#undef nexttoward
#define nexttoward(x, y) __tg_nexttoward(__tg_as1(x)(x), y)

#define __TG_DEFINE(T, name, s) \
  static T __TG_FUNCTION __tg_##name(T __x, long __n) { return name##s(__x, __n); }
__TG_EACH(__TG_DEFINE, scalbln)
#undef __TG_DEFINE
#undef scalbln
#define scalbln(x, y) __tg_scalbln(__tg_as1(x)(x), y)

#define __TG_DEFINE(T, name, s) \
  static T __TG_FUNCTION __tg_##name(T __x, int __n) { return name##s(__x, __n); }
__TG_EACH(__TG_DEFINE, ldexp)
__TG_EACH(__TG_DEFINE, scalbn)
#undef __TG_DEFINE
#undef ldexp
#define ldexp(x, y) __tg_ldexp(__tg_as1(x)(x), y)
#undef scalbn
#define scalbn(x, y) __tg_scalbn(__tg_as1(x)(x), y)

/* Those that give an integer */
#define __TG_DEFINE(T, name, s) \
  static int __TG_FUNCTION __tg_##name(T __x) { return name##s(__x); }
__TG_EACH(__TG_DEFINE, ilogb)
#undef __TG_DEFINE
#undef ilogb
#define ilogb(x) __tg_ilogb(__tg_as1(x)(x))

#define __TG_DEFINE(T, name, s) \
  static long __TG_FUNCTION __tg_##name(T __x) { return name##s(__x); }
__TG_EACH(__TG_DEFINE, lrint)
__TG_EACH(__TG_DEFINE, lround)
#undef __TG_DEFINE
#undef lrint
#define lrint(x) __tg_lrint(__tg_as1(x)(x))
#undef lround
#define lround(x) __tg_lround(__tg_as1(x)(x))

#define __TG_DEFINE(T, name, s) \
  static long long __TG_FUNCTION __tg_##name(T __x) { return name##s(__x); }
__TG_EACH(__TG_DEFINE, llrint)
__TG_EACH(__TG_DEFINE, llround)
#undef __TG_DEFINE
#undef llrint
#define llrint(x) __tg_llrint(__tg_as1(x)(x))
#undef llround
#define llround(x) __tg_llround(__tg_as1(x)(x))

/* The parts of a complex number; a real one is its own real part. */
#define __TG_DEFINE(T, name, s) \
  static T __TG_FUNCTION __tg_##name(T __x) { return name##s(__x); } \
  static T __TG_FUNCTION __tg_##name(T _Complex __x) { return cabs##s(__x); }
__TG_EACH(__TG_DEFINE, fabs)
#undef __TG_DEFINE
#undef fabs
#define fabs(x) __tg_fabs(__tg_as1(x)(x))

#define __TG_DEFINE(T, name, s) \
  static T __TG_FUNCTION __tg_##name(T __x) { return (atan2##s)(0, __x); } \
  static T __TG_FUNCTION __tg_##name(T _Complex __x) { return name##s(__x); }
__TG_EACH(__TG_DEFINE, carg)
#undef __TG_DEFINE
#undef carg
#define carg(x) __tg_carg(__tg_as1(x)(x))

#define __TG_DEFINE(T, name, s) \
  static T __TG_FUNCTION __tg_##name(T __x) { return __x; } \
  static T __TG_FUNCTION __tg_##name(T _Complex __x) { return name##s(__x); }
__TG_EACH(__TG_DEFINE, creal)
#undef __TG_DEFINE
#undef creal
#define creal(x) __tg_creal(__tg_as1(x)(x))

#define __TG_DEFINE(T, name, s) \
  static T __TG_FUNCTION __tg_##name(T __x) { return 0; } \
  static T __TG_FUNCTION __tg_##name(T _Complex __x) { return name##s(__x); }
__TG_EACH(__TG_DEFINE, cimag)
#undef __TG_DEFINE
#undef cimag
#define cimag(x) __tg_cimag(__tg_as1(x)(x))

#define __TG_DEFINE(T, name, s) \
  static T _Complex __TG_FUNCTION __tg_##name(T __x) { return __x; } \
  static T _Complex __TG_FUNCTION __tg_##name(T _Complex __x) { return name##s(__x); }
__TG_EACH(__TG_DEFINE, conj)
#undef __TG_DEFINE
#undef conj
#define conj(x) __tg_conj(__tg_as1(x)(x))

#define __TG_DEFINE(T, name, s) \
  static T _Complex __TG_FUNCTION __tg_##name(T __x) { return name##s(__x); } \
  static T _Complex __TG_FUNCTION __tg_##name(T _Complex __x) { return name##s(__x); }
__TG_EACH(__TG_DEFINE, cproj)
#undef __TG_DEFINE
#undef cproj
#define cproj(x) __tg_cproj(__tg_as1(x)(x))

#undef __TG_EACH
#undef __TG_OVERLOAD
#undef __TG_FUNCTION
#endif

#endif
