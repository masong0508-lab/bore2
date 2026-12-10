// Host test of the actual PS1 / Dreamcast sequencer and its SPU writes.
// cc -std=gnu99 -O2 -ffunction-sections -fdata-sections -Wl,--gc-sections -Iports/dreamcast/psx -Isrc -Iassets test/native_audio_mix_test.c -o /tmp/native_mix
// /tmp/native_mix assets/SONGS.BIN  (keep songs.inc and SONGS.BIN paired)
#include <assert.h>
#include "../src/audio.c"

// The Dreamcast hardware shim addresses each register by OR-ing its offset.
unsigned char dc_iobase[8192] __attribute__((aligned(8192)));
#ifdef DC_SPU_EVENTS
volatile uint16_t *dc_spu_kreg(int r) {
    static volatile uint16_t keys[4];
    return &keys[r];
}
#endif

static u32 block[2][SEQ_MAX / 4];

static void load_deck(FILE *bank, int id, int di, int dj) {
    u32 entry[4];
    assert(!fseek(bank, 8 + 16 * id, SEEK_SET));
    assert(fread(entry, sizeof(entry), 1, bank) == 1);
    assert(entry[1] && entry[1] <= SEQ_MAX / 2048);
    assert(!fseek(bank, 2048L * entry[0], SEEK_SET));
    assert(fread(block[di], 2048, entry[1], bank) == entry[1]);
    sidx[id].seq_sectors = entry[1];
    Deck *d = &dk[di];
    const u8 *data = (const u8 *)block[di];
    assert(deck_setup(d, data, ALLOC_START + di * DJ_SLOT, dj, id));
    const SeqHeader *sq = d->sq;
    assert(d->rowlen == (sq->rowN * 256 + sq->rfr) * TICK_HZ);
    assert(d->acc + MIXR * 256 == d->rowlen);
    assert(d->ord == (dj ? (int)sq->loop : 0));
    const u8 *pan = data + sq->o_bus;
    for (int b = 0; b < 7; ++b) {
        int l = pan[b], r = pan[b+7];
        score_mix_bus(id, NSONGS, b, &l, &r);
        assert(l == d->bus[b] && r == d->bus[b+7]);
    }
    for (int in = 0; in < 32; ++in)
        assert(d->trim[in] == score_mix_trim(id, NSONGS, in));
}

// Inject one literal tracker row into a prepared deck to probe the full
// range of pans, option levels and instrument trims, including silent parts.
static void note(int di, int in, int bus, int level) {
    Deck *d = &dk[di];
    static u16 pitch[32 * 96], vt;
    static const u32 offsets[32] = {0};
    static const u8 row[] = {15, 1, 0, 0x80 | 40, 63}; // note 40, volume 127
    vt = (u16)((in << 4) | (bus << 9));
    d->vt = &vt;
    d->pitch = pitch;
    d->smpoff = offsets;
    pitch[in * 96 + 40] = 2700;
    seqdec_start(&d->dec, row, 4);
    audio_volumes(10, level, 10);
    SPU_KEY_ON1 = 0;
    deck_row(di);
    if (d->mute & 1) {
        assert(!SPU_KEY_ON1);
        return;
    }
    int ch = dj_mode ? di : 0;
    assert(SPU_KEY_ON1 == (1u << ch) && SPU_CH_FREQ(ch) == 2700);
    int vol = (127 * d->trim[in] + 64) >> 7;
    int gain = 320 * volTab[level] >> 8;
    int b = bus == 7 ? 3 : bus;
    int l = vol * d->bus[b] * gain >> 9, r = vol * d->bus[b+7] * gain >> 9;
    if (l > 0x3fff) l = 0x3fff;
    if (r > 0x3fff) r = 0x3fff;
    assert(SPU_CH_VOL_L(ch) == (l * d->gain >> 8));
    assert(SPU_CH_VOL_R(ch) == (r * d->gain >> 8));
}

int main(int argc, char **argv) {
    assert(argc == 2);
    FILE *bank = fopen(argv[1], "rb");
    u32 header[2];
    assert(bank && fread(header, sizeof(header), 1, bank) == 1);
    assert(header[0] == 0x474e5342 && header[1] == NSONGS);
    const u8 *base = (const u8 *)seqbuf, *end = base + sizeof(seqbuf);
    assert(DJ_STAGE + 2*AUDIO_SECTOR <= decode_window(1,0,0));
    assert(decode_window(1,0,0) + MIX_WINDOW <= decode_window(1,1,0));
    assert(decode_window(1,1,0) + MIX_WINDOW <= end);
    for (int t = 0; t < DJ_N; ++t) assert(djt[t].sect <= DJ_EXCERPT_SECTORS);
    for (unsigned n = 1; n <= 18; ++n) {
        u8 *ring = decode_window(0,0,n);
        assert(ring >= base + n*AUDIO_SECTOR);
        assert(ring + MIX_WINDOW + (n == 18 ? 1 : 2)*AUDIO_SECTOR <= end);
    }
    int changed = 0;
    for (int id = 0; id < NSONGS; ++id) {
        load_deck(bank, id, 0, 0);
        const u8 *pan = (const u8 *)block[0] + dk[0].sq->o_bus;
        for (int b = 0; b < 14; ++b) changed += dk[0].bus[b] != pan[b];
        // Decode every shipped row through the first loop boundary.
        while (!dk[0].laps) deck_row(0);
        assert(dk[0].ord == dk[0].loop_ord && dk[0].act > 0);
        for (int in = 0; in < 32; ++in)
            for (int b = 0; b < 8; ++b) note(0, in, b, 10);
    }
    assert(changed > 0);
    for (int level = 0; level <= 10; ++level) note(0, 0, 0, level);
    dj_resolve();
    dj_mode = 1;
    for (int di = 0; di < 2; ++di) {
        assert(dj_song_ix[di] >= 0);
        load_deck(bank, dj_song_ix[di], di, 1);
        dj_fader(di, 128);
        note(di, 0, 2, 10);
    }
    dj_fader(0, 0);
    assert(!SPU_CH_VOL_L(0) && !SPU_CH_VOL_R(0));
    assert(SPU_CH_VOL_L(1) && SPU_CH_VOL_R(1));
    dj_fader(0, 256);
    assert(SPU_CH_VOL_L(0) == vbl[0] && SPU_CH_VOL_R(0) == vbr[0]);
    dk[0].mute = 1;
    note(0, 0, 3, 10);
    note(1, 0, 3, 10);
    fclose(bank);
    printf("Native audio PASS, %d songs, %d adjusted pan coefficients, two DJ decks\n", NSONGS, changed);
    return 0;
}
