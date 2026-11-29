#include "../src/pack_master.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    assert(pack_goal_mask(0) == 0 && pack_goal_mask(6) == 0);
    assert(pack_goal_mask(3) == 0x07 && pack_goal_mask(5) == 0x1f);
    assert(!pack_master_due(0x0f, 5));
    assert(pack_master_due(0x1f, 5));
    assert(!pack_master_complete(0x1f, 5));
    assert(pack_master_complete(0x9f, 5));
    assert(!pack_master_due(0x9f, 5));
    /* Preserve a legacy reward, withhold its new badge, never repay it. */
    assert(pack_master_complete(0x87, 3));
    assert(!pack_master_complete(0x87, 5));
    assert(!pack_master_due(0x87, 5));
    assert(!pack_master_due(0x9f, 5));
    assert(!pack_master_due(0x1f, 0));
    assert(!pack_master_complete(0x9f, 6));
    puts("Legacy mastery badge and one-time reward rules: PASS");
    return 0;
}
