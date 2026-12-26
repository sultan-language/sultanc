#include <counter_types.h>

static counter shared = { COUNTER_START };

int count(int n) {
    shared.value += COUNTER_STEP(n);
    return shared.value;
}
