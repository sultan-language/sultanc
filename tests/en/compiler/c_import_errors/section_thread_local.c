/* Each thread has its own copy, outside any section. */
#if defined(__APPLE__)
#define SEGMENT "__DATA,"
#else
#define SEGMENT ""
#endif
__attribute__((section(SEGMENT "mine"))) _Thread_local int number = 1;
