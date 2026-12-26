/* The section of the first declaration stays. */
#if defined(__APPLE__)
#define SEGMENT "__DATA,"
#else
#define SEGMENT ""
#endif
extern int number __attribute__((section(SEGMENT "first")));
int number __attribute__((section(SEGMENT "second"))) = 1;
