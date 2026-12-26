static int three = 3;
static int *address = &three;
static int started;
static __thread int seen = 7;

__attribute__((constructor)) static void start(int argc) { started = argc + *address; }

int started_en(void) { return started; }
int next_seen_en(void) { return ++seen; }

/* What the C program names directly. */
__attribute__((section("levels_en"))) int level_en = 6;
const int table_en[3] = {1, 2, 3};
const char *title_en = "title";
__thread int turn_en = 3;
int *level_address_en = &level_en;
__attribute__((weak)) int option_en(void) { return 1; }
__attribute__((visibility("hidden"))) int inner_en = 4;
int sum_en(void) { return level_en + *level_address_en + turn_en + option_en() + inner_en; }
