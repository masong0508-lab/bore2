#include "../src/pack_dog_progress.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    unsigned count = 0;
    for (int i = 0; i < 5; ++i) {
        assert(!pack_dog_play_goal(count));
        assert(pack_dog_play_next(count, 0) == count);
        assert(pack_dog_play_next(count, 2) == count);
        count = pack_dog_play_next(count, 1);
    }
    assert(count == 5 && pack_dog_play_goal(count));
    assert(pack_dog_play_next(254, 1) == 255);
    assert(pack_dog_play_next(255, 1) == 255);
    assert(pack_dog_play_goal(255));
    assert(!pack_dog_styled(1, 0, 0, 0));
    assert(!pack_dog_styled(0, 1, 1, 1));
    assert(!pack_dog_styled(2, 1, 1, 1));
    assert(pack_dog_styled(1, 1, 0, 0));
    assert(pack_dog_styled(1, 0, 1, 0));
    assert(pack_dog_styled(1, 0, 0, 1));
    puts("Dog-only play count, saturation and worn accessories: PASS");
    return 0;
}
