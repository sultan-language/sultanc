static int three = 3;
static int *address = &three;
static int started;
static __thread int seen = 7;

__attribute__((constructor)) static void start(int argc) { started = argc + *address; }

int started_ar(void) { return started; }
int next_seen_ar(void) { return ++seen; }

/* What the C program names directly. */
__attribute__((section("levels_ar"))) int level_ar = 6;
const int table_ar[3] = {1, 2, 3};
const char *title_ar = "title";
__thread int turn_ar = 3;
int *level_address_ar = &level_ar;
__attribute__((weak)) int option_ar(void) { return 1; }
__attribute__((visibility("hidden"))) int inner_ar = 4;
int sum_ar(void) { return level_ar + *level_address_ar + turn_ar + option_ar() + inner_ar; }
