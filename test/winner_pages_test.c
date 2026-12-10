// Exercise production paging code against the two native lead banks.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lead_pages.h"

typedef uint8_t u8;
typedef uint32_t u32;
static u32 rd32(const u8 *p) {
    return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24;
}
static u8 mus_buf[0x4a000], *card;
static u32 mus_base = 512, mus_size, mus_armed, reads;
static struct {u32 gen,ack,ticks,laps;} mus_ctl;
static void cart_read(u32 address, u8 *into, u32 n) {
    assert(!(address & 511) && !(n & 511) && n <= 8192);
    assert(address >= mus_base && address + n <= mus_base + mus_size);
    assert(into >= mus_buf && into + n <= mus_buf + sizeof mus_buf);
    memcpy(into, card + address - mus_base, n);
    reads++;
}
static void DC_FlushRange(u8 *dst, u32 len) { (void)dst; (void)len; }
#include "../ports/dsi/source/ds_music_pages.h"

static void ds_pages(void) {
    u8 *e = card;
    u32 len = rd32(e + 4);
    e[0] = 0; e[1] = 2; // the test cartridge copies the packet to a 512-byte offset
    assert(len <= sizeof mus_buf);
    mus_size--;
    assert(!mus_pages_start(e));
    mus_size++;
    assert(mus_pages_start(e));
    memcpy(mus_buf, card + 512, len);
    const u8 *pages = card + 512 + len - 2 * MUS_PAGE_BYTES;
    mus_armed = 1; mus_ctl.gen = 1;
    mus_ctl.ticks = 6000;
    mus_pages_tick();
    assert(!reads);  // no writes before ARM7 acknowledges
    mus_ctl.ack = 1;
    for (unsigned lap=0; lap<2; lap++) {
        mus_ctl.laps = lap;
        for (unsigned i=0; i<MUS_PAGE_COUNT; i++) {
            u32 tick=(unsigned)((i * 4ull * 33513982 + 16384) / 32768) + lap * MUS_PAGE_TICKS;
            u8 *active = mus_buf + len - 2 * MUS_PAGE_BYTES + (i&1)*MUS_PAGE_BYTES;
            assert(!memcmp(active,pages+i*MUS_PAGE_BYTES,MUS_PAGE_BYTES));
            for (u32 dt=0; dt<1400; dt+=89) {
                mus_ctl.ticks = tick + dt;
                mus_pages_tick();
                assert(!memcmp(active,pages+i*MUS_PAGE_BYTES,MUS_PAGE_BYTES));
            }
        }
    }
    assert(reads == 5 * (2 * MUS_PAGE_COUNT - 1));
    e[31] = 0;
    assert(mus_pages_start(e));
    mus_ctl.ticks = 6000;
    mus_pages_tick();
    assert(reads == 5 * (2 * MUS_PAGE_COUNT - 1));
}

static void spu_pages(void) {
    LeadPages p;
    assert(!lead_setup(&p,1,2200,140));
    assert(!lead_setup(&p,1,2491,141));
    assert(lead_setup(&p,1,2489,139));
    unsigned src, dst;
    for (unsigned lap=0; lap<2; lap++) {
        for (unsigned page=0; page<LEAD_COUNT; page++) {
            assert(lead_trigger(&p, 24+(page&1)));
            unsigned next=(page+1)%LEAD_COUNT, total=0;
            for (int frame=0; frame<20; frame++) {
                unsigned n=lead_next(&p,&src,&dst);
                if (!n) continue;
                assert(n<=2 && src==1+89+next*LEAD_SECTORS+total);
                assert(dst==89+(next&1)*LEAD_SECTORS+total);
                assert(dst+n<=139);
                lead_advance(&p,n);
                total+=n;
            }
            assert(total==(lap==0 && page==0 ? 0 : LEAD_SECTORS));
        }
    }
    assert(lead_setup(&p,1,2489,139));
    assert(lead_trigger(&p,24) && lead_trigger(&p,25));
    assert(!lead_next(&p,&src,&dst));
    assert(!lead_trigger(&p,24));  // miss the deadline: suppress a stale page
}

int main(int argc, char **argv) {
    assert(argc==2);
    FILE *f=fopen(argv[1],"rb"); assert(f);
    fseek(f,0,SEEK_END); mus_size=(u32)ftell(f)+512-96; rewind(f);
    card=calloc(1,mus_size); assert(card);
    assert(fread(card,1,96,f)==96);
    assert(fread(card+512,1,mus_size-512,f)==mus_size-512);
    fclose(f);
    ds_pages(); spu_pages(); free(card);
    puts("DS and console lead paging passed, including wrap, acknowledgement and cancellation");
}
