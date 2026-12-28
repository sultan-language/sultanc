#ifndef SHAPES_AR_H
#define SHAPES_AR_H

#include <stdbool.h>
#include <stdint.h>
#include "lib.h"
#include <stdio.h>

#ifndef SULTANC_ALIGNED
#if defined(_MSC_VER) && !defined(__clang__)
#define SULTANC_ALIGNED(n) __declspec(align(n))
#else
#define SULTANC_ALIGNED(n) __attribute__((aligned(n)))
#endif
#endif

typedef struct نقطة نقطة;
typedef struct عقدة عقدة;
typedef struct tuple_int32_t_double tuple_int32_t_double;
typedef struct رسالة رسالة;
typedef struct سطر سطر;
typedef struct زوج_int32_t زوج_int32_t;
typedef struct عبارة عبارة;

typedef enum حال {
    حال_مفتوح,
    حال_مغلق,
} حال;

typedef uint8_t لون;
enum {
    لون_أحمر,
    لون_أخضر,
    لون_أزرق,
};

/**
 * نقطة في المستوى.
 */
struct نقطة {
    /**
     * إلى اليمين.
     */
    double س;
    double ص;
};

struct tuple_int32_t_double {
    int32_t _0;
    double _1;
};

#pragma pack(push, 1)
struct رسالة {
    uint8_t الوسم;
    uint32_t الطول_ن;
};
#pragma pack(pop)

struct زوج_int32_t {
    int32_t الأول;
    int32_t الثاني;
};

struct عقدة {
    عقدة *التالية;
    نقطة القيمة;
    int32_t الرتبة;
};

struct SULTANC_ALIGNED(64) سطر {
    int64_t الكلمات[4];
    const لون *اللون;
};

#ifdef __cplusplus
extern "C" {
#endif

/**
 * تزيد الإحداثيين واحدا.
 *
 * نهاية التعليق * / لا تضر فيه.
 */
نقطة النقطة_التالية(نقطة ن);

double مجموع_العقد(const عقدة *الأولى);

tuple_int32_t_double خليط(
    رسالة و,
    const سطر *ل,
    double م,
    const حال *ح,
    const لون *ك,
    زوج_int32_t ز);

int32_t مساحة(size ح, const struct edge *ض, union word *ك, visitor ز, FILE *م);

int64_t طول_العبارة(const عبارة *ع, int64_t register_);

int64_t الجواب(void);

/* Not declared, C has no form for it: ليس اسما */

#ifdef __cplusplus
}
#endif

#endif /* SHAPES_AR_H */
