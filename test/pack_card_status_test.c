#include "../src/pack_card_status.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    int have[12] = {0};
    assert(pack_card_status(K_BASE, 255, 0) == CARD_BASE);
    assert(pack_card_status(K_SOON, 18, 0) == CARD_COMING);
    assert(pack_card_status(K_PACK, 255, 0) == CARD_COMING);
    assert(pack_card_status(K_PACK, 12, 0) == CARD_COMING);
    assert(pack_card_status(99, 0, 0) == CARD_COMING);
    for (unsigned i = 0; i < 12; ++i) {
        have[i] = -1;
        assert(pack_card_status(K_PACK, i, have) == CARD_CHECKING);
        have[i] = 0;
        assert(pack_card_status(K_PACK, i, have) == CARD_MISSING);
        have[i] = 1;
        assert(pack_card_status(K_PACK, i, have) == CARD_INSTALLED);
    }
    puts("Base, future and installed pack card bounds: PASS");
    return 0;
}
