/* Real native windows for Activity resident-grid reuse and invalidation checks. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "world_bridge.h"
int main(void) {
    const unsigned seeds[] = {1234, 5678, 1234};
    const int generations[] = {9, 9, 8};
    const int centers[][2] = {{491,424},{506,424},{521,424},{10,10},{1013,1013}};
    uint32_t cells[441];
    for (unsigned world=0; world<3; world++) {
        uint32_t capital=bore_android_init_gen(seeds[world],generations[world]);
        for (unsigned i=0;i<5;i++) {
            int x=centers[i][0],y=centers[i][1];
            assert(bore_android_window(x,y,10,cells,441)==441);
            printf("%u %d %u %d %d\n",seeds[world],generations[world],capital,x,y);
            for (unsigned k=0;k<441;k++) printf("%u ",cells[k]);
            putchar('\n');
        }
    }
    return 0;
}
