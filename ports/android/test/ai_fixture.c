/* Produce bounded real-world candidates for the installed-APK AI regression.
 * The Java half validates the actual household, interior and resident schedule.
 * No application behavior or debug-only gameplay API is introduced. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "world_bridge.h"

static uint32_t mixed(uint32_t v) {
    v ^= v >> 16; v *= 0x7feb352dU;
    v ^= v >> 15; v *= 0x846ca68bU;
    return v ^ (v >> 16);
}

int main(void) {
    const unsigned seed = 1234, generation = 9;
    uint32_t capital = bore_android_init_gen(seed, generation);
    int cx = capital & 65535, cy = capital >> 16, count = 0;
    uint32_t grid[21 * 21], route[BORE_ANDROID_ROUTE_MAX];
    int room[BORE_ANDROID_INTERIOR_FIELDS];
    for (int y = cy - 12; y <= cy + 12 && count < 32; y++) {
        for (int x = cx - 12; x <= cx + 12 && count < 32; x++) {
            if (x < 10 || y < 10 || x >= 1014 || y >= 1014) continue;
            int storeys = bore_android_storeys(x, y);
            if (storeys < 2 || !bore_android_interior(x, y, room, BORE_ANDROID_INTERIOR_FIELDS)) continue;
            assert(room[0] >= 1 && room[0] <= 5);
            for (int Y = y - 3; Y <= y + 3 && count < 32; Y++) {
                for (int X = x - 3; X <= x + 3 && count < 32; X++) {
                    int distance = abs(X - x) + abs(Y - y);
                    if (!distance || distance > 3) continue;
                    uint32_t member = (unsigned)X | ((unsigned)Y << 16);
                    if ((mixed(seed ^ member) & 15) != 10) continue; /* Neat; Java rechecks identity. */
                    int original[BORE_ANDROID_INTERIOR_FIELDS];
                    if (!bore_android_interior(X, Y, original, BORE_ANDROID_INTERIOR_FIELDS)) continue;
                    int steps = bore_android_route(x, y, X, Y, route, BORE_ANDROID_ROUTE_MAX);
                    if (steps <= 0) continue;
                    assert(bore_android_window(x, y, 10, grid, 21 * 21) == 21 * 21);
                    printf("%u %u %d %d %u %d %d\n", seed, generation, x, y, member, storeys, steps);
                    for (int i = 0; i < steps; i++) printf("%u ", route[i]);
                    putchar('\n');
                    for (int i = 0; i < 21 * 21; i++) printf("%u ", grid[i]);
                    putchar('\n');
                    for (int i = 0; i < BORE_ANDROID_INTERIOR_FIELDS; i++) printf("%d ", room[i]);
                    putchar('\n');
                    count++;
                }
            }
        }
    }
    if (!count) { fputs("No generated household candidate\n", stderr); return 1; }
    return 0;
}
