#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "roof_height_cache.h"

enum { LEVELS = 6, CORNERS = 81, ROWS = 81, STRIDE = BORE_ROOF_HEIGHT_BYTES(CORNERS) };
typedef struct {
    uint8_t before[17];
    uint8_t cache[LEVELS][ROWS][STRIDE];
    uint8_t after[19];
} Guarded;
static Guarded packed, original;
static uint8_t reference[LEVELS][ROWS][CORNERS];
_Static_assert(sizeof packed.cache == 10206, "all six full roof grids fit in 10,206 bytes");
_Static_assert(6 * 81 * 41 - sizeof packed.cache == 9720, "recover 9,720 resident bytes without removing corners");

static void seed(void) {
    memset(&packed, 0xa5, sizeof packed);
    uint32_t rng = 0x125a943bu;
    for (int l = 0; l < LEVELS; l++) for (int y = 0; y < ROWS; y++) for (int x = 0; x < CORNERS; x++) {
        rng = rng * 1664525u + 1013904223u;
        int value = (int)(rng >> 30);
        bore_roof_height_set(packed.cache[l][y], x, value);
        reference[l][y][x] = (uint8_t)value;
    }
    original = packed;
}
static void check_guards(void) {
    for (unsigned i = 0; i < sizeof packed.before; i++) assert(packed.before[i] == 0xa5);
    for (unsigned i = 0; i < sizeof packed.after; i++) assert(packed.after[i] == 0xa5);
    for (int l = 0; l < LEVELS; l++) for (int y = 0; y < ROWS; y++)
        assert((packed.cache[l][y][STRIDE - 1] & 0xfc) == (0xa5 & 0xfc));
}
static void check_shift(int width, int height, int dx, int dy) {
    packed = original;
    for (int l = 0; l < LEVELS; l++)
        bore_roof_height_shift(&packed.cache[l][0][0], STRIDE, width, height, dx, dy);
    for (int l = 0; l < LEVELS; l++) for (int y = 0; y < ROWS; y++) for (int x = 0; x < CORNERS; x++) {
        int expected = reference[l][y][x];
        if (x < width && y < height) {
            long sx = (long)x + dx, sy = (long)y + dy;
            expected = sx >= 0 && sx < width && sy >= 0 && sy < height ? reference[l][sy][sx] : 0;
        }
        if (bore_roof_height_get(packed.cache[l][y], x) != expected) {
            fprintf(stderr, "roof shift %dx%d (%d,%d), level %d corner (%d,%d)\n", width, height, dx, dy, l, x, y);
            assert(0);
        }
    }
    check_guards();
}
static void check_set(void) {
    for (int l = 0; l < LEVELS; l++) for (int y = 0; y < ROWS; y++) for (int x = 0; x < CORNERS; x++) {
        uint8_t prior[STRIDE]; memcpy(prior, packed.cache[l][y], sizeof prior);
        for (int value = 0; value < 4; value++) {
            bore_roof_height_set(packed.cache[l][y], x, value);
            for (int other = 0; other < CORNERS; other++) {
                int expected = other == x ? value : bore_roof_height_get(prior, other);
                assert(bore_roof_height_get(packed.cache[l][y], other) == expected);
            }
        }
        memcpy(packed.cache[l][y], prior, sizeof prior);
    }
    check_guards();
}
int main(void) {
    seed(); check_set();
    const int shifts[] = { INT_MIN, -100, -81, -80, -73, -72, -54, -36, -18, -4, -3, -2, -1,
                          0, 1, 2, 3, 4, 18, 36, 54, 72, 73, 80, 81, 100, INT_MAX };
    const int shapes[][2] = { {81,81}, {73,73}, {80,80}, {72,72}, {79,75}, {4,3}, {3,4}, {2,2}, {1,1} };
    unsigned count = 0;
    for (unsigned s = 0; s < sizeof shapes / sizeof shapes[0]; s++)
        for (unsigned x = 0; x < sizeof shifts / sizeof shifts[0]; x++)
            for (unsigned y = 0; y < sizeof shifts / sizeof shifts[0]; y++) {
                check_shift(shapes[s][0], shapes[s][1], shifts[x], shifts[y]); count++;
            }
    packed = original;
    bore_roof_height_shift(&packed.cache[0][0][0], STRIDE, 0, ROWS, 18, 0);
    bore_roof_height_shift(&packed.cache[0][0][0], STRIDE, CORNERS, 0, 0, 18);
    assert(!memcmp(&packed, &original, sizeof packed));
    printf("Roof height cache: all six layers, exact 0..3 values, %u shifts, padding and bounds PASS (9,720 bytes recovered)\n", count);
    return 0;
}
