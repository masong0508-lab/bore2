// Use the production console player against an in-memory CD and SPU. Keep
// the real table stride, timer, decoder, sector requests and upload limits.
#include <assert.h>
#include "audio.c"

unsigned char dc_iobase[0x10000] __attribute__((aligned(65536)));
static unsigned char spu[0x80000], *bank;
static unsigned size, sector, dest;
void prof_sample(void) {}
int EnterCriticalSection(void) { return 1; }
void ExitCriticalSection(void) {}
void *InterruptCallback(IRQ_Channel irq, void (*func)(void)) { (void)irq; (void)func; return NULL; }
void *DMACallback(DMA_Channel dma, void (*func)(void)) { (void)dma; (void)func; return NULL; }
void SpuInit(void) {}
int CdInit(void) { return 1; }
CdlLOC *CdIntToPos(int i, CdlLOC *p) { memcpy(p,&i,4); return p; }
int CdPosToInt(const CdlLOC *p) { int i; memcpy(&i,p,4); return i; }
int CdControl(CdlCommand cmd, const void *param, uint8_t *r) {
    (void)cmd; (void)r; sector=CdPosToInt(param); return 1;
}
int CdRead(int n, uint32_t *buf, int mode) {
    (void)mode;
    assert(n > 0 && (sector+n)*2048 <= size);
    memcpy(buf,bank+sector*2048,n*2048);
    return 1;
}
int CdReadSync(int mode, uint8_t *r) { (void)mode; (void)r; return 0; }
CdlFILE *CdSearchFile(CdlFILE *f, const char *name) {
    if (!strstr(name,"SONGS.BIN")) return NULL;
    CdIntToPos(0,&f->pos); f->size=size; return f;
}
SPU_TransferMode SpuSetTransferMode(SPU_TransferMode mode) { return mode; }
uint32_t SpuSetTransferStartAddr(uint32_t addr) { return dest=addr; }
int SpuIsTransferCompleted(int mode) { (void)mode; return 1; }
size_t SpuWrite(const uint32_t *data, size_t n) {
    assert(dest+n <= sizeof spu); // includes the final reverb transfer
    memcpy(spu+dest,data,n);
    return n;
}

int main(int argc,char **argv) {
    assert(argc==2);
    FILE *fp=fopen(argv[1],"rb"); assert(fp);
    fseek(fp,0,SEEK_END); size=ftell(fp); rewind(fp);
    bank=malloc(size); assert(bank);
    assert(fread(bank,1,size,fp)==size); fclose(fp);
    memset(spu, 0x55, sizeof spu);
    spu_next=ALLOC_START+216000; // reserve the voice sample region
    audio_init();
    assert(audio_cd_ok());
    int song=NSONGS-1;
    assert(!strcmp(audio_song_name(song),"YOU'RE A WINNER V9"));
    audio_jukebox_play(song);
    for (int i=0; i<60&&!dk[0].on; i++) audio_update();
    assert(cur_song==song && dk[0].on && dk[0].sq->ninst==26);
    for (unsigned i=REV_ADDR; i<sizeof spu; i++) assert(!spu[i]);
    unsigned hits=0;
    for (int t=0; t<184000 && !dk[0].laps; t++) {
        unsigned before=lead.triggered;
        SPU_KEY_ON1=0;
        seq_tick();
        if (lead.triggered!=before) {
            int ch=14+(before&1);
            assert(lead.triggered==before+1);
            assert(SPU_KEY_ON1 & (1u<<ch));
            unsigned addr=SPU_CH_ADDR(ch)*8, source=(lead.source+before*25)*2048;
            assert(addr>=(unsigned)song_base && addr+51200<=REV_ADDR);
            assert(source+51200<=size && !memcmp(spu+addr,bank+source,51200));
            hits++;
        }
        if ((t%40)==0 && !dk[0].laps) audio_update();  // 12 video updates per second
    }
    assert(hits==96 && dk[0].act==6107 && dk[0].laps==1);
    audio_jukebox_stop();
    assert(!lead.source && !dk[0].on);
    printf("BSQ2 console playback %d entries, all %u lead pages, %d notes\n",NSONGS,hits,dk[0].act);
    free(bank);
}
