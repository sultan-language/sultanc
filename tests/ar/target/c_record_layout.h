/* The layout rules C leaves to the platform: bit-fields that share or start a
   unit, unnamed and zero-width ones, packed and aligned members and records.
   The numbers are the ones the platform's own C compiler gives; Jisr checks
   them with its layout. */
#ifndef C_RECORD_LAYOUT_H
#define C_RECORD_LAYOUT_H

struct shared_unit { char a; int b : 20; short c : 5; };
struct zero_width { char x; char : 0; int y : 9; _Bool z : 1; };
struct unnamed { char a; int : 5; char b; };
struct wide { int a : 3; unsigned b : 7; long long c : 33; char d; };
struct mixed_units { char a : 4; short b : 4; int c : 4; };
struct ends_unit { short a : 9; char b : 6; char c; };
struct packed_bits { char a; int b : 30; int c : 10; } __attribute__((packed));
struct packed_member { char a; int b __attribute__((packed)); short c; };
struct aligned_member { char a; int b __attribute__((aligned(16))); };
struct aligned_record { char a; short b; } __attribute__((aligned(16)));
struct holds_aligned { char a; struct aligned_record b; char c; };
union bits_and_bytes { int a : 9; char b[3]; };
#pragma pack(push, 2)
struct pack_two { char a; long long b; int c : 5; char d; };
#pragma pack(pop)

#define LAYOUT(TYPE, SIZE, ALIGN) _Static_assert(sizeof(TYPE) == SIZE && _Alignof(TYPE) == ALIGN, #TYPE)
#if defined(_WIN32)
LAYOUT(struct shared_unit, 12, 4);
LAYOUT(struct zero_width, 12, 4);
LAYOUT(struct unnamed, 12, 4);
LAYOUT(struct wide, 24, 8);
LAYOUT(struct mixed_units, 8, 4);
LAYOUT(struct ends_unit, 4, 2);
LAYOUT(struct packed_bits, 9, 1);
LAYOUT(struct packed_member, 8, 2);
LAYOUT(struct aligned_member, 32, 16);
LAYOUT(struct aligned_record, 16, 16);
LAYOUT(struct holds_aligned, 48, 16);
LAYOUT(union bits_and_bytes, 4, 1);
LAYOUT(struct pack_two, 16, 2);
#else
LAYOUT(struct shared_unit, 8, 4);
LAYOUT(struct zero_width, 4, 4);
/* AArch64 lets an unnamed bit-field align the record, except Apple. */
#if defined(__aarch64__) && !defined(__APPLE__)
LAYOUT(struct unnamed, 4, 4);
#else
LAYOUT(struct unnamed, 3, 1);
#endif
LAYOUT(struct wide, 8, 8);
LAYOUT(struct mixed_units, 4, 4);
LAYOUT(struct ends_unit, 4, 2);
LAYOUT(struct packed_bits, 6, 1);
LAYOUT(struct packed_member, 8, 2);
LAYOUT(struct aligned_member, 32, 16);
LAYOUT(struct aligned_record, 16, 16);
LAYOUT(struct holds_aligned, 48, 16);
LAYOUT(union bits_and_bytes, 4, 4);
LAYOUT(struct pack_two, 12, 2);
#endif

#undef LAYOUT

/* Jisr's offsets, as constants. */
enum layout_offsets {
    TAIL_OF_WIDE = __builtin_offsetof(struct wide, d),
    TAIL_OF_ENDS_UNIT = __builtin_offsetof(struct ends_unit, c),
    WORD_OF_PACK_TWO = __builtin_offsetof(struct pack_two, b)
};
#endif
