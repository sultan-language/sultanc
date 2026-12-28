/* Members and objects off their type's alignment, and records whose
   alignment is not their members'. Each function returns 0, or the line that
   failed. */
#include <stdint.h>
#include <string.h>
#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)

struct __attribute__((packed)) wire { uint8_t tag; uint32_t length; double weight; uint16_t parts[3]; };
typedef uint64_t __attribute__((aligned(1))) loose_u64;
struct __attribute__((aligned(16))) wide_double { double value; };
#define TWO_BYTES 2
#pragma pack(push, TWO_BYTES)
struct pair { char kind; int32_t value; };
#pragma pack(pop)

int packed_members(void) {
    struct wire w = { 1, 0x01020304, 2.5, { 7, 8, 9 } };
    unsigned char raw[sizeof(struct wire)];
    CHECK(sizeof(struct wire) == 19);
    w.length += 1;
    w.weight *= 2;
    w.parts[1]--;
    memcpy(raw, &w, sizeof raw);
    CHECK(raw[1] + raw[2] + raw[3] + raw[4] == 11);
    CHECK(w.weight == 5 && w.parts[1] == 7 && w.parts[2] == 9);
    return 0;
}

int packed_pointers(void) {
    unsigned char raw[24];
    for (int i = 0; i < 24; i++) raw[i] = (unsigned char)i;
    loose_u64 *at = (loose_u64 *)(raw + 3);
    uint64_t copy;
    memcpy(&copy, raw + 3, 8);
    CHECK(*at == copy);
    *at = 0;
    CHECK(raw[2] == 2 && raw[3] == 0 && raw[10] == 0 && raw[11] == 11);
    return 0;
}

static double add(struct wide_double a, int n, struct wide_double b, struct pair c) { return a.value + n + b.value + c.value; }

int packed_calls(void) {
    double (*volatile call)(struct wide_double, int, struct wide_double, struct pair) = add;
    struct wide_double a = { 1.5 }, b = { 2.25 };
    struct pair c = { 'k', 100 };
    CHECK(sizeof(struct pair) == 6 && sizeof(struct wide_double) == 16);
    CHECK(call(a, 3, b, c) == 106.75);
    return 0;
}

/* A 128-bit integer is in memory as two words in the target's byte order. */
int packed_words(void) {
    union { unsigned __int128 whole; uint64_t words[2]; } u;
    u.whole = ((unsigned __int128)5 << 64) | 9;
    CHECK(u.words[__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__] == 5);
    CHECK(u.words[__BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__] == 9);
    return 0;
}
