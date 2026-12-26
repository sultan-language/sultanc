/* One section for an object and for code. */
#if defined(__APPLE__)
#define SEGMENT "__DATA,"
#else
#define SEGMENT ""
#endif
__attribute__((section(SEGMENT "mine"))) int number = 1;
__attribute__((section(SEGMENT "mine"))) int answer(void) { return number; }
