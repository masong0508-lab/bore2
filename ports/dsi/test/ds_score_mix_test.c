/* cc -std=c99 -Wall -Wextra -Werror -Isrc ports/dsi/test/ds_score_mix_test.c -o /tmp/ds_mix
 * /tmp/ds_mix assets/dsmusic.bin .bore2-generated/handheld/dsmusic.bin */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../source/ds_score_mix.h"

static unsigned read32(const unsigned char *p) {
    return p[0] | p[1] << 8 | p[2] << 16 | (unsigned)p[3] << 24;
}

static void check_bank(const char *path) {
    static unsigned char original[0x4a000], loaded[0x4a000];
    unsigned char h[16], e[96];
    FILE *f = fopen(path, "rb");
    assert(f && fread(h, 1, sizeof h, f) == sizeof h && !memcmp(h, "BDM2", 4));
    int count = (int)read32(h + 4);
    unsigned notes = 0, gains = 0, pans = 0;
    for (int i = 0; i < count; ++i) {
        assert(fseek(f, 16 + i * 96, SEEK_SET) == 0 && fread(e, 1, 96, f) == 96);
        unsigned len = read32(e + 4), bytes = read32(e + 24);
        assert(len <= sizeof original && bytes <= len);
        assert(fseek(f, read32(e), SEEK_SET) == 0 && fread(original, 1, len, f) == len);
        unsigned cursor = 0;
        for (unsigned start = 0; start < len; start += 8192) {
            unsigned end = len - start > 8192 ? start + 8192 : len;
            memcpy(loaded + start, original + start, end - start);
            if (cursor < bytes)
                assert(ds_mix_slice(loaded, &cursor, end, bytes, e[28], i, count));
            assert(cursor <= end);
        }
        assert(cursor == bytes);
        // Independently walk the unsliced ARM7 stream and compute exactly one
        // mix per note. Compare everything including the sample table and data.
        unsigned p = 0;
        for (;;) {
            while (p < bytes && original[p] == 255) ++p;
            assert(p + 2 <= bytes);
            p += 2;
            if (original[p-1] == 0xff) break;
            if (original[p-1] & 0x80) continue;
            assert(p + 5 <= bytes);
            int v = original[p+3], pan = original[p+4];
            score_mix_ds(i, count, original[p], &v, &pan);
            assert(v >= 0 && v <= 127 && pan >= 0 && pan <= 127);
            ++notes;
            gains += original[p+3] != v;
            pans += original[p+4] != pan;
            original[p+3] = (unsigned char)v;
            original[p+4] = (unsigned char)pan;
            p += 5;
        }
        assert(p == bytes && !memcmp(original, loaded, len));
    }
    assert(notes);
    if (count != 52 && count < 126) assert(!gains && !pans);  // unknown/legacy bank
    else assert(gains && pans);
    fclose(f);
    printf("%d tracks, %u notes, %u gain and %u pan changes\n", count, notes, gains, pans);
}

int main(int argc, char **argv) {
    unsigned char seq[] = {255, 0, 0xfe, 0, 0x49, 2, 0, 64, 90, 40, 10, 0x89, 2, 0xff};
    unsigned cur;
    // Neither a partial final note nor an invalid instrument may reach ARM7.
    for (unsigned n = 1; n < sizeof seq; ++n) {
        cur = 0;
        unsigned char tmp[sizeof seq];
        memcpy(tmp, seq, n);
        assert(!ds_mix_slice(tmp, &cur, n, n, 3, 0, 127));
    }
    cur = 0;
    assert(!ds_mix_slice(seq, &cur, sizeof seq, sizeof seq, 2, 0, 127));
    for (unsigned n = 1; n <= sizeof seq; ++n)
        assert(ds_mix_slice(seq, &cur, n, sizeof seq, 3, 0, 127));
    assert(cur == sizeof seq);
    assert(argc > 1);
    for (int i = 1; i < argc; ++i) check_bank(argv[i]);
    return 0;
}
