// The map already knows the terrain. Markers should still notice a move or
// sale, and purchases must validate terrain even if the old listing was valid.
#include <assert.h>
#include <stdio.h>
#include "home.h"
#include "bigmap.h"
#include "pop.h"

static int occupied, terrain, lot, blocks;
void bm_block(int x, int y, BInfo *b) {
    assert(x == 100 && y == 99);
    blocks++;
    b->lot = lot;
    b->terrain = terrain;
}
int pop_family_at(int x, int y, int unit) {
    assert(x == 100 && y == 99 && unit == 0);
    return occupied ? 0 : -1;
}

int main(void) {
    int checks = 0;
    for (lot = 0; lot < LOT_N; lot++) for (int i = 0; i < 16; i++) {
        home_reset();
        terrain = i & 1 ? BT_SEA : BT_GRASS;
        occupied = i & 2;
        nprops = !!(i & 4); props[0].bx = 100; props[0].by = 99;
        home_city = !!(i & 8); home_bx = 100; home_by = 99;
        blocks = 0;
        int house = lot == LOT_HOUSE || lot == LOT_TWO || lot == LOT_COTTAGE;
        int vacant = !nprops && !home_city && (lot == LOT_EMPTY || (house && !occupied));
        if (terrain != BT_SEA) assert(home_listing_available(100, 99, lot) == vacant);
        assert(blocks == 0);
        assert(home_for_sale(100, 99) == (terrain != BT_SEA && vacant));
        assert(!home_for_sale(-1, 1) && !home_for_sale(0, BM_N));
        assert(blocks <= 1);
        checks++;
    }
    printf("%d listing and purchase checks passed\n", checks);
}
