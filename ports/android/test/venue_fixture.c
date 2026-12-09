/* Emit the real tile windows, public footprints and activity rows for Android UI QA. */
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include "world_bridge.h"

enum { RADIUS = 10, WINDOW = (2 * RADIUS + 1) * (2 * RADIUS + 1) };

static void write_row(const int *row, int fields) {
    for (int i = 0; i < fields; ++i) printf("%d%c", row[i], i + 1 == fields ? '\n' : ' ');
}

static int write_venue(int x, int y) {
    uint32_t tiles[WINDOW];
    int room[BORE_ANDROID_INTERIOR_FIELDS];
    if (!bore_android_place_interior(x, y, room, BORE_ANDROID_INTERIOR_FIELDS) ||
        bore_android_window(x, y, RADIUS, tiles, WINDOW) != WINDOW) {
        fprintf(stderr, "Could not generate the venue at (%d, %d)\n", x, y);
        return 0;
    }
    printf("%d %d %d\n", x, y, bore_android_storeys(x, y));
    for (int i = 0; i < WINDOW; ++i) printf("%" PRIu32 "%c", tiles[i], i + 1 == WINDOW ? '\n' : ' ');
    write_row(room, BORE_ANDROID_INTERIOR_FIELDS);
    return 1;
}

int main(void) {
    const unsigned seed = 1234, generation = 9;
    const int hotel_x = 498, hotel_y = 432;
    const uint32_t capital = bore_android_init_gen(seed, generation);
    printf("%u %u %u %u\n", seed, generation, (unsigned)(capital & 65535), (unsigned)(capital >> 16));
    if (!write_venue(hotel_x, hotel_y) || !write_venue(497, 418) || !write_venue(505, 434)) return EXIT_FAILURE;
    const int starts[] = {732, 735};
    for (unsigned i = 0; i < sizeof starts / sizeof starts[0]; ++i) {
        int row[BORE_ANDROID_ACTIVITY_FIELDS];
        if (!bore_android_activity(hotel_x, hotel_y, 2, 1, starts[i], 100, 80, row)) {
            fprintf(stderr, "Could not generate Wednesday hotel activity at %d\n", starts[i]);
            return EXIT_FAILURE;
        }
        write_row(row, BORE_ANDROID_ACTIVITY_FIELDS);
    }
    return ferror(stdout) ? EXIT_FAILURE : EXIT_SUCCESS;
}
