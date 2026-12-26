/* `volatile`, `_Atomic` and <stdatomic.h> (C17 6.7.3, 7.17). Each function
   returns 0, or the line that failed. */
#include <stdatomic.h>
#include <pthread.h>
#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)

static atomic_int counter;
static _Atomic long total = 5;
static atomic_flag guard = ATOMIC_FLAG_INIT;
static int guarded;

static void *worker(void *unused) {
    int i;
    for (i = 0; i < 20000; i++) {
        counter++;
        atomic_fetch_add_explicit(&total, 2, memory_order_relaxed);
        while (atomic_flag_test_and_set_explicit(&guard, memory_order_acquire)) { }
        guarded++;
        atomic_flag_clear_explicit(&guard, memory_order_release);
    }
    return unused;
}

int atomic_threads(void) {
    pthread_t t[3];
    int i;
    for (i = 0; i < 3; i++) CHECK(pthread_create(&t[i], 0, worker, 0) == 0);
    for (i = 0; i < 3; i++) CHECK(pthread_join(t[i], 0) == 0);
    CHECK(counter == 60000 && atomic_load(&total) == 120005 && guarded == 60000);
    return 0;
}

int atomic_operations(void) {
    _Atomic unsigned char small = 250;
    small += 10;
    CHECK(small == 4);
    _Atomic(int) v = 7;
    CHECK(v++ == 7 && --v == 7 && (v |= 8) == 15);
    int expected = 3;
    CHECK(!atomic_compare_exchange_strong(&v, &expected, 9) && expected == 15);
    CHECK(atomic_compare_exchange_strong(&v, &expected, 9) && v == 9);
    CHECK(atomic_exchange(&v, 1) == 9 && atomic_fetch_xor(&v, 3) == 1 && v == 2);
    _Atomic double d = 1.5;
    d *= 2;
    CHECK(d == 3.0);
    int cells[3] = { 1, 2, 3 };
    _Atomic(int *) p = cells;
    p++;
    CHECK(*p == 2 && atomic_fetch_add(&p, 1) == cells + 1 && *p == 3);
    atomic_thread_fence(memory_order_seq_cst);
    CHECK(atomic_is_lock_free(&v));
    volatile int w = 4;
    w = w + w;
    CHECK(w == 8);
    return 0;
}
