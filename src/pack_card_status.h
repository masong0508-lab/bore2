/* Base/future cards have no entry in the installed-pack or PPF-name arrays. */
#pragma once

enum { K_BASE, K_PACK, K_SOON };
enum { CARD_BASE, CARD_INSTALLED, CARD_COMING, CARD_CHECKING, CARD_MISSING };
static inline int pack_card_status(unsigned kind, unsigned pack, const int have[12]) {
    if (kind == K_BASE) return CARD_BASE;
    if (kind != K_PACK || pack >= 12u) return CARD_COMING;
    if (have[pack] < 0) return CARD_CHECKING;
    return have[pack] ? CARD_INSTALLED : CARD_MISSING;
}
