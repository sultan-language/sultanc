/* A program that starts through the C library. Each function returns 0, or
   the line that failed; leave_main ends the program with 42. */
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)

extern char **environ;
static int count = -1, ended, same_environment;
static int ready[] = { 1, 2, 3 };
static const int *const third[] = { &ready[2] };

__attribute__((constructor)) static void first(int argc, char **argv, char **envp) {
    count = argc;
    ended = argv != 0 && argv[argc] == 0;
    same_environment = envp != 0;
}

/* What the C library gives a constructor, and what it sets up for the program. */
int program_begins(void) {
    char *end;
    CHECK(count >= 1 && ended && same_environment);
    CHECK(*third[0] == 3);
    CHECK(setenv("SULTANC_START", "7", 1) == 0);
    CHECK(strtol(getenv("SULTANC_START"), &end, 10) == 7 && *end == 0);
    CHECK(environ != 0);
    return 0;
}

/* Functions a C library may keep in each program instead of its shared part. */
int program_parts(void) {
    struct stat a, b;
    CHECK(stat("/", &a) == 0 && S_ISDIR(a.st_mode));
    CHECK(lstat("/", &b) == 0 && a.st_ino == b.st_ino);
    CHECK(pthread_atfork(0, 0, 0) == 0);
    return 0;
}

static int left;
static void at_end(void) { _exit(left == 1 ? 42 : 3); }
static void *last(void *p) { usleep(20000); left = 1; return p; }

/* The program lives until its last thread ends, then runs what atexit took. */
void leave_main(void) {
    pthread_t thread;
    if (atexit(at_end) != 0 || pthread_create(&thread, 0, last, 0) != 0) _exit(2);
    pthread_exit(0);
}
