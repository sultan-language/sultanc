#include <emmintrin.h>

#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)

/* The control and status register of SSE: rounding, exception flags, tiny
   values taken as zero. */
int sse_control(void) {
    unsigned int before = _mm_getcsr();
    volatile float one = 1.0f, three = 3.0f, tiny = 1e-40f;

    _MM_SET_ROUNDING_MODE(_MM_ROUND_UP);
    CHECK(_MM_GET_ROUNDING_MODE() == _MM_ROUND_UP);
    volatile float up = one / three;
    _MM_SET_ROUNDING_MODE(_MM_ROUND_DOWN);
    volatile float down = one / three;
    CHECK(up > down);

    _MM_SET_EXCEPTION_STATE(0);
    volatile float inexact = one / three;
    (void)inexact;
    CHECK((_MM_GET_EXCEPTION_STATE() & _MM_EXCEPT_INEXACT) != 0);

    _MM_SET_FLUSH_ZERO_MODE(_MM_FLUSH_ZERO_ON);
    volatile float flushed = tiny * 0.5f;
    CHECK(flushed == 0);

    _mm_setcsr(before);
    CHECK(_mm_getcsr() == before);
    volatile float kept = tiny * 0.5f;
    CHECK(kept != 0);

    /* The others the headers only declare. */
    int word = 5;
    _mm_clflush(&word);
    _mm_sfence();
    _mm_lfence();
    _mm_mfence();
    _mm_pause();
    CHECK(word == 5);
    return 0;
}
