static int three = 3;
static int *address = &three;
static int started;
static __thread int seen = 7;

__attribute__((constructor)) static void start(int argc) { started = argc + *address; }

int started_ar(void) { return started; }
int next_seen_ar(void) { return ++seen; }
