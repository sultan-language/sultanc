/* <stdckdint.h>: checked integer arithmetic (C23 7.20).
 *
 * The C library's own comes first where it has one.
 *
 * Copyright (c) 2024-2026 Madyan Al-hajebi
 * SPDX-License-Identifier: MIT
 */

#ifndef __STDCKDINT_H
#define __STDCKDINT_H

#if __STDC_HOSTED__ && __has_include_next(<stdckdint.h>)
# include_next <stdckdint.h>
#else
#define __STDC_VERSION_STDCKDINT_H__ 202311L
#define ckd_add(result, a, b) __builtin_add_overflow((a), (b), (result))
#define ckd_sub(result, a, b) __builtin_sub_overflow((a), (b), (result))
#define ckd_mul(result, a, b) __builtin_mul_overflow((a), (b), (result))
#endif

#endif
