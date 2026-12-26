/* <stdarg.h>: the arguments of a function of a variable number (C17 7.16).
 *
 * A C library asks for one part by defining __need_NAME first; with none
 * defined, the header gives all of them.
 *
 * Copyright (c) 2024-2026 Madyan Al-hajebi
 * SPDX-License-Identifier: MIT
 */

#if !defined(__need___va_list) && !defined(__need_va_list) && !defined(__need_va_arg) && \
    !defined(__need___va_copy) && !defined(__need_va_copy)
#define __need___va_list
#define __need_va_list
#define __need_va_arg
#define __need___va_copy
#if __STDC_VERSION__ >= 199901L || !defined(__STRICT_ANSI__)
#define __need_va_copy
#endif
#undef __STDARG_H
#define __STDARG_H
#endif

#ifdef __need___va_list
#undef __need___va_list
#ifndef __GNUC_VA_LIST
#define __GNUC_VA_LIST
typedef __builtin_va_list __gnuc_va_list;
#endif
#endif

#ifdef __need_va_list
#undef __need_va_list
#ifndef _VA_LIST
#define _VA_LIST
typedef __builtin_va_list va_list;
#endif
#endif

#ifdef __need_va_arg
#undef __need_va_arg
#ifndef va_arg
/* C23 no longer asks for the last named parameter. */
#if __STDC_VERSION__ >= 202311L
#define va_start(ap, ...) __builtin_va_start(ap, 0)
#else
#define va_start(ap, last) __builtin_va_start(ap, last)
#endif
#define va_arg(ap, type) __builtin_va_arg(ap, type)
#define va_end(ap) __builtin_va_end(ap)
#endif
#endif

#ifdef __need___va_copy
#undef __need___va_copy
#ifndef __va_copy
#define __va_copy(to, from) __builtin_va_copy(to, from)
#endif
#endif

#ifdef __need_va_copy
#undef __need_va_copy
#ifndef va_copy
#define va_copy(to, from) __builtin_va_copy(to, from)
#endif
#endif
