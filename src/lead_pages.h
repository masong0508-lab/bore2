#pragma once
// BSQ2 lead paging. The normal SPU allocation holds the whole band and two
// alternating 4 s one-shots. The second deck's decode window is free outside
// DJ mode. Do not allocate a second song buffer or read from the timer IRQ.
#define LEAD_COUNT 96u
#define LEAD_SECTORS 25u
typedef struct {
    unsigned source, destination;
    volatile unsigned triggered, ready[2]; // one-based page numbers, zero means unavailable
    unsigned loading, offset;
} LeadPages;

static inline int lead_setup(LeadPages *p, unsigned first, unsigned total, unsigned resident) {
    if (resident < 2 * LEAD_SECTORS || resident > 140 ||
        total != resident + (LEAD_COUNT - 2) * LEAD_SECTORS) return 0;
    p->destination = resident - 2 * LEAD_SECTORS;
    p->source = first + p->destination;
    p->ready[0] = 1; p->ready[1] = 2;
    p->triggered = p->offset = p->loading = 0;
    return 1;
}

static inline int lead_trigger(LeadPages *p, unsigned instrument) {
    unsigned page = p->triggered + 1;
    if (page > LEAD_COUNT) page = 1;
    p->triggered = page;
    return instrument == 24 + ((page-1) & 1) && p->ready[(page-1) & 1] == page;
}

static inline unsigned lead_next(LeadPages *p, unsigned *src, unsigned *dst) {
    unsigned played = p->triggered;
    if (!played) return 0;
    unsigned page = played == LEAD_COUNT ? 1 : played + 1;
    unsigned slot = (page - 1) & 1;
    if (p->ready[slot] == page) return 0;
    if (p->loading != page) {
        p->loading = page;
        p->ready[slot] = p->offset = 0;
        return 0;  // let the previous page's short crossfade finish
    }
    *src = p->source + (page-1) * LEAD_SECTORS + p->offset;
    *dst = p->destination + slot * LEAD_SECTORS + p->offset;
    return LEAD_SECTORS - p->offset < 2 ? 1 : 2;
}

static inline void lead_advance(LeadPages *p, unsigned sectors) {
    p->offset += sectors;
    if (p->offset == LEAD_SECTORS)
        p->ready[(p->loading - 1) & 1] = p->loading;
}
