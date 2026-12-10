// Optional BDM2 lead instruments. Two pages stay inside the existing song
// buffer. ARM7 plays normal one-shot notes on the exact sequence clock.
// ARM9 refills only the idle page and never changes the command generation.
#pragma once

#define MUS_PAGE_BYTES 40960u
#define MUS_PAGE_COUNT 96u
#define MUS_PAGE_TICKS 390534u
static u32 mus_pages_base, mus_pages_off, mus_page_next, mus_page_progress;

static int mus_pages_start(const u8 *e) {
    u32 len = rd32(e + 4), pos = rd32(e);
    mus_pages_base = 0;
    if (!e[31]) return 1;  // All previous BDM2 entries.
    if (e[31] != MUS_PAGE_COUNT || e[28] != 26 || e[29] || rd32(e + 32) ||
        rd32(e + 36) != MUS_PAGE_TICKS || (len & 511) || len < 2 * MUS_PAGE_BYTES ||
        rd32(e + 12) > len - 2 * MUS_PAGE_BYTES || pos > mus_size ||
        len > mus_size - pos || (MUS_PAGE_COUNT - 2) * MUS_PAGE_BYTES > mus_size - pos - len)
        return 0;
    mus_pages_off = len - 2 * MUS_PAGE_BYTES;
    mus_pages_base = mus_base + pos + mus_pages_off;
    mus_page_next = 1;  // Pages zero and one arrive with the resident samples.
    mus_page_progress = MUS_PAGE_BYTES;
    return 1;
}

static void mus_pages_tick(void) {
    if (!mus_pages_base || mus_ctl.gen != mus_ctl.ack || !mus_armed) return;
    // Unsigned subtraction also works across the ARM7 tick counter wrap.
    // Four seconds = 4091.062... ticks. Keep clear of both page boundaries
    // (the outgoing instrument has a short fade) and of the loop point.
    u32 phase = mus_ctl.ticks - mus_ctl.laps * MUS_PAGE_TICKS;
    if (phase >= MUS_PAGE_TICKS - 100) return;
    u32 current = phase * 100 / 409106;
    u32 inside = phase - (current * 409106 + 50) / 100;
    if (inside < 80 || inside > 3990) return;
    u32 next = current + 1 == MUS_PAGE_COUNT ? 0 : current + 1;
    if (next != mus_page_next) {
        mus_page_next = next;
        mus_page_progress = 0;
    }
    if (mus_page_progress >= MUS_PAGE_BYTES) return;
    u32 dst = mus_pages_off + (next & 1) * MUS_PAGE_BYTES;
    const u32 slice = 8192;
    cart_read(mus_pages_base + next * MUS_PAGE_BYTES + mus_page_progress,
              mus_buf + dst + mus_page_progress, slice);
    DC_FlushRange(mus_buf + dst + mus_page_progress, slice);
    mus_page_progress += slice;
}
