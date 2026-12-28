/* A shift by what a call returned, past another call. */
static unsigned notes = 0;

__attribute__((noinline)) unsigned lowest_set(unsigned value) {
    unsigned index = 0;
    if (value == 0) return 32;
    while ((value & 1) == 0) { value >>= 1; index++; }
    return index;
}

__attribute__((noinline)) void note(unsigned value) { notes += value + 1; }

unsigned take_lowest(unsigned value) {
    unsigned index = lowest_set(value);
    if (index > 31) note(index);
    return value ^ (1u << index);
}

unsigned note_count(void) { return notes; }
