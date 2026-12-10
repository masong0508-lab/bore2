// Apply the mix to complete BDM2 notes while ARM9 loads the song. The cursor
// points to the first unprocessed delta, including when a note spans two reads.
// ARM7 still handles all timing, looping, user volume and mono playback.
#pragma once
#include "score_mix.h"

static int ds_mix_slice(unsigned char *seq, unsigned *cursor, unsigned loaded,
                        unsigned bytes, unsigned instruments, int id, int count) {
    unsigned p = *cursor;
    unsigned end = loaded < bytes ? loaded : bytes;
    while (p < end) {
        if (seq[p] == 255) { ++p; continue; } // extended delta
        if (end - p < 2) break;
        unsigned event = seq[p + 1];
        if (event == 0xff) {
            if (p + 2 != bytes) return 0;
            *cursor = bytes;
            return 1;
        }
        if (event == 0xfe || (event >= 0x80 && event < 0x8a)) {
            p += 2; // loop marker or note off
            continue;
        }
        if (end - p < 7) break;
        unsigned instrument = seq[p + 2];
        if ((event & ~0x40u) >= 10 || instrument >= instruments) return 0;
        int volume = seq[p + 5], pan = seq[p + 6];
        score_mix_ds(id, count, instrument, &volume, &pan);
        seq[p + 5] = (unsigned char)volume;
        seq[p + 6] = (unsigned char)pan;
        p += 7;
    }
    *cursor = p;
    return end < bytes; // refuse a truncated list before handing it to ARM7
}
