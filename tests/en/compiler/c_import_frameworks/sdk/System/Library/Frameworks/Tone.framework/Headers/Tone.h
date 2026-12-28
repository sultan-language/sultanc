/* A framework's own headers are included by its name, and so are those of the
   framework inside it. */
#ifndef TONE_TONE_H
#define TONE_TONE_H
#include <Tone/ToneBase.h>
#include <Pitch/Pitch.h>

struct tone {
    ToneLevel level;
    PitchHertz pitch;
};
#endif
