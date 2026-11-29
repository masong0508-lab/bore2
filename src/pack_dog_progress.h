/* Pure rules for progress stored in the existing pack save extension. */
#pragma once

static inline unsigned pack_dog_play_next(unsigned count, int pet_kind) {
    return pet_kind == 1 && count < 255u ? count + 1u : count;
}
static inline int pack_dog_play_goal(unsigned count) { return count >= 5u; }
static inline int pack_dog_styled(int pet_kind, unsigned collar, unsigned hat, unsigned outfit) {
    return pet_kind == 1 && (collar != 0 || hat != 0 || outfit != 0);
}
