/* Batched actual generator routes for the host-side meetup control. */
#include <stdint.h>
#include <stdio.h>
#include "world_bridge.h"

int main(void) {
    unsigned seed, generation;
    int x, y, dest_x, dest_y;
    uint32_t route[BORE_ANDROID_ROUTE_MAX];
    if (scanf("%u%u%d%d", &seed, &generation, &x, &y) != 4) return 1;
    bore_android_init_gen(seed, generation);
    while (scanf("%d%d", &dest_x, &dest_y) == 2) {
        int n = bore_android_route(x, y, dest_x, dest_y, route, BORE_ANDROID_ROUTE_MAX);
        printf("%d", n);
        for (int i = 0; i < n; ++i) printf(" %u", route[i]);
        puts("");
        fflush(stdout);
    }
    return 0;
}
