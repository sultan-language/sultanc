#include <stdlib.h>
#include <Tone/Tone.h>
#include <Tone/ToneDefaults.h>

#if !__has_include(<Tone/ToneBase.h>) || __has_include(<Tone/Missing.h>) || __has_include(<Missing/Tone.h>)
#error "__has_include and #include find the same headers"
#endif
/* The framework inside Tone is no framework of the SDK. */
#if __has_include(<Pitch/Pitch.h>)
#error "a framework inside another is found from that one's headers alone"
#endif

int tone_sum(void)
{
    struct tone made = { TONE_DEFAULT_LEVEL, PITCH_CONCERT };
    return made.level + made.pitch + EXIT_SUCCESS;
}
