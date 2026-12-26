// The sections of this program, each in the spelling of the object format.
#if defined(__APPLE__)
#define TABLE "__DATA,table"
#define FIXED "__TEXT,fixed"
#define STEPS "__TEXT,steps,regular,pure_instructions"
#define STARTERS "__DATA,__mod_init_func,mod_init_funcs"
#elif defined(_WIN32)
#define TABLE "table$m"
#define FIXED "fixed"
#define STEPS "steps"
#define STARTERS ".CRT$XCU"
#else
#define TABLE "table"
#define FIXED "fixed"
#define STEPS "steps"
#define STARTERS ".init_array"
#endif

#if defined(__ELF__)
#define KEEP __attribute__((used, retain))
#else
#define KEEP __attribute__((used))
#endif

#define SECTION(name) __attribute__((section(name)))
