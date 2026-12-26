static int three = 3;
static int *address = &three;
static int started;

__attribute__((constructor)) static void start(int argc) { started = argc + *address; }

int started_en(void) { return started; }
