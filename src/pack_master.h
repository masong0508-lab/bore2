/* The reward bit is historical; the badge also needs all current goal claims. */
#pragma once

#define PACK_MASTER_FLAG 0x80u
static inline unsigned pack_goal_mask(unsigned count) {
    return count >= 1u && count <= 5u ? (1u << count) - 1u : 0u;
}
static inline int pack_master_due(unsigned flags, unsigned count) {
    unsigned mask = pack_goal_mask(count);
    return mask && !(flags & PACK_MASTER_FLAG) && (flags & mask) == mask;
}
static inline int pack_master_complete(unsigned flags, unsigned count) {
    unsigned mask = pack_goal_mask(count);
    return mask && (flags & PACK_MASTER_FLAG) && (flags & mask) == mask;
}
