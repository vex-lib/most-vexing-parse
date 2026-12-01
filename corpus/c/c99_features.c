#include <stdint.h>

typedef struct Vec2 {
    int32_t x;
    int32_t y;
} Vec2;

#define DO_STEP(acc, delta) \
    do { \
        (acc) += (delta); \
    } while (0)

static int32_t g_total = 0;

static inline void accumulate(Vec2 *restrict out, int32_t dx) {
    DO_STEP(g_total, dx);
    if (out) {
        (*out).x = g_total;
    }
}

int main(void) {
    Vec2 v = { 0, 0 };
    accumulate(&v, 7);
    return v.x == 7 ? 0 : 1;
}
