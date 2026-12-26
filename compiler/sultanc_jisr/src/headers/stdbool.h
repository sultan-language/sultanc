/* <stdbool.h>: the Boolean type (C17 7.18).
 *
 * bool, true and false are keywords of C23.
 *
 * Copyright (c) 2024-2026 Madyan Al-hajebi
 * SPDX-License-Identifier: MIT
 */

#ifndef __STDBOOL_H
#define __STDBOOL_H

#define __bool_true_false_are_defined 1
#if __STDC_VERSION__ <= 201710L
#define bool _Bool
#define true 1
#define false 0
#endif

#endif
