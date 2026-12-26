/* What the C library keeps for each thread: errno, the state of the number
   conversions (the locale), the streams and a heap of its own. */
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static _Thread_local int own = 7;
static pthread_t first;

void remember_thread(void) { first = pthread_self(); errno = 33; }

/* 0 when the calling thread is a thread of the C library in every respect. */
int check_thread(void) {
    char text[64];
    if (pthread_equal(pthread_self(), first)) return 1;
    if (errno == 33) return 2;
    if (strtod("1.5e3", 0) != 1500.0) return 3;
    snprintf(text, sizeof text, "%.3f|%d|%s", 2.25, own, "x");
    if (strcmp(text, "2.250|7|x") != 0) return 4;
    own = 9;
    errno = 0;
    strtol("99999999999999999999999", 0, 10);
    if (errno != ERANGE) return 5;
    char *block = malloc(100000);
    if (!block) return 6;
    memset(block, 1, 100000);
    free(block);
    return 0;
}

/* 0 when the first thread's state is as it left it. */
int check_first_thread(void) { return errno == 33 && own == 7 ? 0 : 1; }
