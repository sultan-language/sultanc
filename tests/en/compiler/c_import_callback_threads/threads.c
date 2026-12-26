/* Threads the C library starts, which call a function of the program. */
#include <pthread.h>

typedef void (*callback)(int);
static callback called;
static pthread_t threads[4];

static void *run(void *argument) {
    int from = *(int *)argument;
    for (int i = 0; i < 20000; i++) called(from + i % 100);
    return 0;
}

int start(callback f) {
    static int starts[4] = {0, 100, 200, 300};
    called = f;
    for (int i = 0; i < 4; i++)
        if (pthread_create(&threads[i], 0, run, &starts[i])) return 1;
    return 0;
}

void finish(void) { for (int i = 0; i < 4; i++) pthread_join(threads[i], 0); }

static _Atomic int count;
void count_one(void) { count++; }
int counted(void) { return count; }
