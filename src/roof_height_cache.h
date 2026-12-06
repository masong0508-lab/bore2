#ifndef BORE_ROOF_HEIGHT_CACHE_H
#define BORE_ROOF_HEIGHT_CACHE_H
#include <stdint.h>
#include <string.h>

/* Roof corners are capped at three pitch steps when generated. Four
 * exact heights fit in a byte without changing the cache's dimensions. */
#define BORE_ROOF_HEIGHT_BYTES(corners) (((corners) + 3) / 4)
static inline int bore_roof_height_get(const uint8_t *row, int x) {
    return (row[x >> 2] >> ((x & 3) << 1)) & 3;
}
static inline void bore_roof_height_set(uint8_t *row, int x, int height) {
    int shift = (x & 3) << 1;
    row[x >> 2] = (uint8_t)((row[x >> 2] & ~(3u << shift)) |
                           ((unsigned)height & 3u) << shift);
}
static inline unsigned bore_roof_height_byte(const uint8_t *row, int x,
                                             int bytes, unsigned tail_mask) {
    if ((unsigned)x >= (unsigned)bytes) return 0;
    return row[x] & (x == bytes - 1 ? tail_mask : 255u);
}

/* New corner (x,y) receives old (x+dx,y+dy), or zero beyond the rectangle.
 * Work a byte at a time, carrying across bytes for 18-tile block shifts.
 * Row/column traversal protects overlapping sources in both directions.
 * Bits outside the rectangle, including a partial last byte, stay intact
 * and can never leak into valid corners when the rectangle moves. */
static inline void bore_roof_height_shift(uint8_t *data, int stride,
                                          int corners, int rows,
                                          int dx, int dy) {
    if (corners <= 0 || rows <= 0) return;
    int bytes = BORE_ROOF_HEIGHT_BYTES(corners);
    unsigned tail_mask = corners & 3 ? (1u << ((corners & 3) << 1)) - 1u : 255u;
    int all_clear = dx >= corners || dx <= -corners || dy >= rows || dy <= -rows;
    int byte_dx = 0, shift = 0;
    if (!all_clear) {
        byte_dx = dx / 4;
        int cells = dx % 4;
        if (cells < 0) { byte_dx--; cells += 4; }
        shift = cells << 1;
    }
    int y = dy >= 0 ? 0 : rows - 1, end = dy >= 0 ? rows : -1;
    int step = dy >= 0 ? 1 : -1;
    for (; y != end; y += step) {
        uint8_t *dst = data + y * stride;
        unsigned tail = dst[bytes - 1] & ~tail_mask;
        int sy = all_clear ? -1 : y + dy;
        if ((unsigned)sy >= (unsigned)rows) memset(dst, 0, (unsigned)bytes);
        else {
            const uint8_t *src = data + sy * stride;
            int x = dx >= 0 ? 0 : bytes - 1, stop = dx >= 0 ? bytes : -1;
            int xstep = dx >= 0 ? 1 : -1;
            for (; x != stop; x += xstep) {
                int sx = x + byte_dx;
                unsigned v = bore_roof_height_byte(src, sx, bytes, tail_mask) >> shift;
                if (shift) v |= bore_roof_height_byte(src, sx + 1, bytes, tail_mask) << (8 - shift);
                dst[x] = (uint8_t)v;
            }
        }
        dst[bytes - 1] = (uint8_t)((dst[bytes - 1] & tail_mask) | tail);
    }
}
#endif
