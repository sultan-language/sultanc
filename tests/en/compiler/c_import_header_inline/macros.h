/* Function-like macros that only call a C function: each becomes a function
   typed by the callee's prototype. NOT_A_CALL is not one (its parameter is
   not a whole argument) and stays out of the module. */
#ifndef MACROS_H
#define MACROS_H
#include <stdlib.h>

static inline int add3(int a, int b, int c) { return a + b + c; }
static inline void store(int *p, int v) { *p = v; }

#define ADD_TEN(x, y) add3((x), (y), 10)
#define FORTY() (add3(20, 18, 2))
#define STORE(ptr, value) store(ptr, (value))
#define ABS_OF(v) abs((v))
#define NOT_A_CALL(x) add3((x) + 1, 0, 0)

#endif
