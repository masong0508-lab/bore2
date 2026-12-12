/* Controller-level test of the real legacy input and confirmation state
 * machine. Use production look validation, mock only the GPU model build,
 * home admission and resident insertion boundary. */
#include <assert.h>
#include <stdio.h>
#include "../src/legacy_import.h"
#include "../src/legacy_archive.h"
#include "../src/gfx.h"
#include "../src/ui.h"
#include "../src/audio.h"
#include "../src/pad.h"
static Bore edit;
static LtArchive legacy_origin;
static int cas_go,life_story,state;
enum { ST_LIFE,ST_PAUSE,ST_LEGACY_ADD };
Sim sims[MAX_SIMS];
int nsims,player;
static int built,released,notes,added,allow=1,add_ok=1;
static long wallet=24000;
void __wrap_look_build(Bore*b){assert(b);built++;}
void __wrap_look_release(Bore*b){assert(b);released++;}
const char *sim_legacy_admission(void){return allow&&nsims<MAX_SIMS?0:"NO FREE HOUSEHOLD PLACE";}
const char *sim_legacy_family_admission(void){return allow&&nsims>=2?0:"GO HOME TO RESTORE FAMILY LINKS";}
int sim_legacy_add(const Bore*b){
    if(!allow||!add_ok||nsims>=MAX_SIMS)return -1;
    int i=nsims++;
    memset(&sims[i],0,sizeof sims[i]);sims[i].bore=*b;sims[i].uid=(u8)(20+i);sims[i].ai=1;
    sims[i].need[N_ROOM]=50<<10;added++;return i;
}
int sim_stage_len(int stage){assert(stage<AG_N);return 18;}
void sim_note(const char*s){assert(s&&*s);notes++;}
void audio_voice(int v){(void)v;}
#ifdef BORE_LEGACY_DRAW_OVERLAY
#include "../src/ovl.h"
static const OvlHead *ovl;
static int overlayLoads,overlayLeaves,overlayDraws,overlayFail,overlayFamilyCalls;
static void fake_draw(void);
static int fake_update(int held,int pressed,int steps);
static const OvlHead fakeOverlay={OVL_MAGIC,0,fake_update,fake_draw};
#define BORE_LEGACY_FAMILY_IMPLEMENTATION 1
#endif
#include "../src/legacy_ui.h"
#ifdef BORE_LEGACY_DRAW_OVERLAY
const OvlHead*ovl_load(const char*file){
 assert(!strcmp(file,"CREATE.OVL")&&!ovl);
 overlayLoads++;
 return overlayFail?0:&fakeOverlay;
}
void ovl_leave(void){assert(!ovl&&!legacy_draw_current&&!legacy_family_current);overlayLeaves++;}
static int fake_update(int held,int pressed,int steps){
 assert(!held&&!pressed&&!steps&&legacy_family_current&&ovl==&fakeOverlay&&!legacy_draw_current);
 overlayFamilyCalls++;
 return legacy_family_execute(legacy_family_current);
}
static void fake_draw(void){
 const LegacyDrawView*v=legacy_draw_current;
 assert(v&&v->pages==&li_pages&&v->record==&li_record&&v->archive==&legacy_origin);
 assert(v->mode==li_mode&&v->household==li_household&&v->n==li_n&&v->family_count==li_family_count);
 overlayDraws++;
}
static void overlay_controller(void){
 allow=1;overlayFail=1;
 int loads=overlayLoads,leaves=overlayLeaves,draws=overlayDraws;
 int people=nsims,archives=legacy_archive_count(&legacy_origin);
 li_open_family();assert(state==ST_LIFE&&!ovl&&!li_mode&&overlayLoads==loads+1&&overlayLeaves==leaves);
 overlayFail=0;li_open_family();assert(state==ST_LEGACY_ADD&&ovl==&fakeOverlay);
 li_draw();assert(!legacy_draw_current&&overlayDraws==draws+1);
 li_update(PAD_CIRCLE);assert(state==ST_PAUSE&&!ovl&&overlayLeaves==leaves+1);
 assert(nsims==people&&legacy_archive_count(&legacy_origin)==archives);
 /* In the creator, the existing overlay stays loaded when code entry
    opens and closes. No second CD load or arena release. */
 ovl=&fakeOverlay;li_open();li_draw();li_update(PAD_CIRCLE);
 assert(ovl==&fakeOverlay&&!li_mode&&overlayLoads==loads+2&&overlayLeaves==leaves+1);
 assert(overlayDraws==draws+2&&!legacy_draw_current);ovl=0;
 puts("PS1 transfer draw adapter: synchronous read-only view, load refusal, household cancellation, creator reuse and arena release passed");
}
#endif
static LtRecord make(int id){
    LtRecord r={0};memcpy(r.first,"ORIGINAL",9);r.first[0]=(char)('A'+id);
    memcpy(r.last,"BORE",5);r.stage=AG_ADULT;r.age=10;r.asp=AS_KNOW;r.ltw=1;
    r.traits[0]=5;r.traits[1]=8;r.traits[2]=6;r.traits[3]=3;r.traits[4]=3;
    r.look[LT_EYES]=13;r.look[LT_BROWSP]=8;r.look[LT_NECKW]=3;
    r.present=LT_NEEDS|LT_SKILLS|LT_STATS|LT_EFFECTS;r.need_mask=255;
    for(int i=0;i<8;i++)r.needs[i]=(u8)(20+i);
    r.skills[0]=90;r.skills[1]=5;r.skills[2]=15;r.skills[3]=30;r.skills[4]=55;
    r.stats[0]=1000;r.meter=500;r.dna=9999;r.unlocks=65535;r.flags=7;
    assert(lt_valid(&r));return r;
}
static void type_page(const char*s){
    assert(li_mode==1&&!li_n);
    for(;*s;s++){
        int d=lt_digit((unsigned char)*s);assert(d>=0);
        while(li_row!=d/8)li_update(PAD_DOWN);
        while(li_col!=d%8)li_update(PAD_RIGHT);
        li_update(PAD_CROSS);
    }
    li_update(PAD_START);
}
static void build_pages(const LtRecord*r,char page[LT_PAGES][LT_PAGE_CHARS+1],int*total){
    u8 b[LT_MAX];int n=lt_encode(r,b,sizeof b);assert(n>0);
    *total=lt_page_count((size_t)n);
    for(int i=0;i<*total;i++)assert(lt_page(b,(size_t)n,i,page[i]));
}
static void enter(const LtRecord*r){
    char p[LT_PAGES][LT_PAGE_CHARS+1];int total;build_pages(r,p,&total);
    for(int i=total-1;i>=0;i--)type_page(p[i]);
}
static void family_pages(const LhHouse*h){
    u8 b[LT_MAX];int n=lh_encode(h,b,sizeof b);assert(n>0);
    char page[LT_PAGE_CHARS+1];
    for(int i=lt_page_count(n)-1;i>=0;i--){assert(lt_page(b,n,i,page));type_page(page);}
}
static void family_controller(void){
    assert(nsims==2&&legacy_archive_count(&legacy_origin)==2);
    LhHouse h={0};h.count=2;
    for(int i=0;i<2;i++){
        u8 packet[LT_MAX];int n=lt_encode(legacy_archive_at(&legacy_origin,1-i),packet,sizeof packet);
        assert(n>0);h.card[i]=lt_get32(packet+n-4);
    }
    h.edge[0][1].kin=27;h.edge[1][0].kin=3;
    h.edge[0][1].daily=73;h.edge[1][0].daily=-29;
    h.edge[0][1].lifetime=99;h.edge[1][0].lifetime=-91;
    Sim before[2];memcpy(before,sims,sizeof before);allow=1;
    LhHouse missing=h;missing.card[0]^=1;
    li_open_family();family_pages(&missing);assert(li_mode==1&&li_bad==2&&li_error&&!memcmp(before,sims,sizeof before));
    li_update(PAD_CIRCLE);assert(state==ST_PAUSE);
    li_open_family();family_pages(&h);
    assert(li_mode==4&&li_family_slots[0]==255&&li_family_slots[1]==255);
    assert(li_family_count==2&&li_family_archive[0]==1&&li_family_archive[1]==0);
    /* Corrupt the frozen packet during a simulated idle period. Idle
       updates use only the validated indices; confirmation must reject it. */
    li_pages.data[6]^=1;
    for(int i=0;i<600;i++)li_update(0);
    assert(li_mode==4&&!li_error&&!memcmp(before,sims,sizeof before));
    li_update(PAD_CROSS);assert(li_error&&li_mode==4&&!memcmp(before,sims,sizeof before));
    li_pages.data[6]^=1;li_error=0;
    li_update(PAD_CROSS);assert(li_error&&li_mode==4&&!memcmp(before,sims,sizeof before));
    li_update(PAD_RIGHT);assert(li_family_slots[0]==1);
    li_update(PAD_DOWN);li_update(PAD_RIGHT);assert(li_family_slots[1]==0);
    li_update(PAD_CROSS);assert(li_mode==5&&!memcmp(before,sims,sizeof before));
    li_update(PAD_CIRCLE);assert(li_mode==4&&!memcmp(before,sims,sizeof before));
    li_update(PAD_CROSS);assert(li_mode==5);
    allow=0;li_update(PAD_CROSS);assert(li_mode==5&&li_error&&!memcmp(before,sims,sizeof before));
    allow=1;sims[0].partner=99;li_update(PAD_CROSS);assert(li_mode==5&&li_error&&sims[0].partner==99&&!sims[1].partner);
    sims[0].partner=0;li_update(PAD_CROSS);
    assert(state==ST_LIFE&&!li_mode&&nsims==2&&player==0);
    assert(sims[0].partner==sims[1].uid&&sims[1].partner==sims[0].uid);
    assert(sims[1].rel[0]==73&&sims[0].rel[1]==-29&&wallet==24000);
    assert(legacy_archive_count(&legacy_origin)==2&&added==1);
    /* A changed character must never be silently selected by name. */
    sims[1].bore.look[LK_EYES]^=1;
    li_open_family();family_pages(&h);assert(li_mode==4);
    li_update(PAD_RIGHT);assert(li_family_slots[0]==255);
    li_update(PAD_CIRCLE);li_update(PAD_CIRCLE);assert(state==ST_PAUSE);
    puts("Legacy household controller: reversed pages and cards, exact resident selection, missing record, cancelled review, admission and conflicting-link refusal, 600 idle frames without redecoding, corrupt confirmation refusal and confirmed directed score restoration passed");
}
/* Consume the exact displayed GBA password characters captured by the
 * pinned original-game UI regression, rather than producing PS1 cards here.
 * This still mocks the GPU, arrival and disk boundaries; it is not a native
 * disc power-cycle test. */
static void gba_fixture(const char*path){
    FILE*f=fopen(path,"r");assert(f);
    char codes[4][LT_PAGES][LT_PAGE_CHARS+1],line[128],code[51],extra;
    int count[4]={0},group;
    LtPages packets[4]={0};
    while(fgets(line,sizeof line,f)){
        if(strncmp(line,"GBA_PAGE ",9))continue;
        assert(sscanf(line,"GBA_PAGE %d %50s %c",&group,code,&extra)==2);
        assert(group>=0&&group<4&&count[group]<LT_PAGES);
        assert(strlen(code)==LT_PAGE_CHARS&&lt_page_add(&packets[group],code));
        strcpy(codes[group][count[group]++],code);
    }
    assert(!ferror(f));fclose(f);
    assert(count[0]==10&&count[1]==9&&count[2]==9&&count[3]==2);
    const int order[3]={0,2,1};
    const char*const names[3]={"ORIGINAL","MOSS","BEEP"};
    LtRecord wanted[3];
    for(int g=0;g<3;g++){
        assert(lt_complete(&packets[g],&wanted[g]));
        assert(!strcmp(wanted[g].first,names[g])&&!strcmp(wanted[g].last,"BORE"));
        assert(wanted[g].stage==AG_ADULT&&wanted[g].age==(g?7:12));
        assert(wanted[g].present==(g?(LT_NEEDS|LT_STATS):15));
        assert(wanted[g].stats[17]==(unsigned)(1000*g+17));
    }
    memset(&edit,0,sizeof edit);edit.stage=AG_ADULT;strcpy(edit.first,"STARTER");
    li_reset();
    for(int slot=0;slot<3;slot++){
        int g=order[slot];
        if(!slot)li_open();else li_open_household();
        assert(li_mode==1);
        for(int i=count[g]-1;i>=0;i--)type_page(codes[g][i]);
        assert(li_mode==2&&!li_bad);
        li_update(PAD_CROSS);
        if(!slot){
            assert(li_pending&&!li_mode);
            nsims=1;memset(sims,0,sizeof sims);sims[0].bore=edit;sims[0].uid=1;
            li_finish_life();
        }
        assert(nsims==slot+1&&legacy_archive_count(&legacy_origin)==slot+1);
        assert(!strcmp(sims[slot].bore.first,names[g]));
        assert(sims[slot].age_days==(g?7:12));
        assert(sims[slot].need[N_FOOD]==(g?10:12)*1024);
        u8 canonical[LT_MAX];int n=lt_encode(legacy_archive_at(&legacy_origin,slot),canonical,sizeof canonical);
        assert(n==lt_get16(packets[g].data+4)&&!memcmp(canonical,packets[g].data,n));
    }
    assert(sims[0].skill_cook==800&&sims[0].skill_logic==1600&&sims[0].skill_body==2400);
    assert(sims[0].skill_char==3200&&sims[0].skill_creat==4000);
    assert(!sims[1].skill_cook&&!sims[2].skill_cook&&wallet==24000);
    LhHouse house;
    assert(lh_complete(&packets[3],&house)&&house.count==3);
    assert(house.edge[0][1].daily==-100&&house.edge[1][0].daily==73);
    assert(house.edge[0][1].lifetime==100&&house.edge[1][0].lifetime==-21);
    Sim before[3];memcpy(before,sims,sizeof before);
    li_open_family();
    for(int i=count[3]-1;i>=0;i--)type_page(codes[3][i]);
    assert(li_mode==4&&li_family_count==3);
    const int slots[3]={0,2,1};
    for(int row=0;row<3;row++){
        if(row)li_update(PAD_DOWN);
        li_update(PAD_RIGHT);assert(li_family_slots[row]==slots[row]);
    }
    li_update(PAD_CROSS);assert(li_mode==5&&!memcmp(before,sims,sizeof before));
    li_update(PAD_CROSS);
    assert(state==ST_LIFE&&!li_mode&&nsims==3&&legacy_archive_count(&legacy_origin)==3);
    assert(sims[2].par[0]==sims[0].uid&&sims[2].par[1]==0);
    assert(sims[0].rel[2]==-100&&sims[2].rel[0]==73&&wallet==24000);
    /* Re-enter the original card after the relationship restore. */
    li_open_household();
    for(int i=count[1]-1;i>=0;i--)type_page(codes[1][i]);
    assert(li_mode==1&&li_bad==4&&nsims==3&&wallet==24000);
    li_update(PAD_CIRCLE);
#ifdef BORE_LEGACY_DRAW_OVERLAY
    assert(overlayFamilyCalls>0&&!ovl&&!legacy_family_current);
#endif
    puts("GBA-to-PS1 UI fixture: 30 displayed pages, 3 residents, reverse page and member order, byte-exact archives, skills, directed family links and duplicate refusal passed");
}
int main(int argc,char**argv){
    if(argc==2){gba_fixture(argv[1]);return 0;}
    assert(argc==1);
    LtRecord r=make(0),second=make(1);
    memset(&edit,0,sizeof edit);edit.stage=AG_ADULT;strcpy(edit.first,"STARTER");
    uint32_t initial=legacy_draft_key(&edit);
    li_reset();li_open();char pages[LT_PAGES][LT_PAGE_CHARS+1];int total;
    build_pages(&r,pages,&total);assert(total==10);
    /* Enter one valid-but-wrong page whose own checksum was recomputed.
       Keep every other page while replacing that specific page. */
    char wrong[LT_PAGE_CHARS+1];strcpy(wrong,pages[3]);wrong[10]=lt_alphabet[(lt_digit(wrong[10])+1)&31];
    unsigned crc=lt_crc((const u8*)wrong,48)&1023u;wrong[48]=lt_alphabet[crc>>5];wrong[49]=lt_alphabet[crc&31];
    for(int i=total-1;i>=0;i--)type_page(i==3?wrong:pages[i]);
    assert(li_mode==1&&li_bad==2&&legacy_draft_key(&edit)==initial&&!built);
    li_update(PAD_R1);assert(li_mode==3);
    for(int i=0;i<3;i++)li_update(PAD_RIGHT);
    li_update(PAD_CROSS);
    assert(li_mode==1&&li_pages.seen==((1u<<total)-1u-(1u<<3)));
    type_page(pages[3]);assert(li_mode==2&&!li_bad&&!built);
    li_update(PAD_CROSS);assert(li_pending&&!li_mode&&built==1&&!strcmp(edit.first,r.first));
    uint32_t accepted=legacy_draft_key(&edit);
    li_open();enter(&second);assert(li_mode==2);
    li_update(PAD_CIRCLE);li_update(PAD_CIRCLE);
    assert(li_pending&&!li_mode&&legacy_draft_key(&edit)==accepted);
    nsims=1;memset(sims,0,sizeof sims);sims[0].bore=edit;sims[0].uid=1;
    li_finish_life();
    assert(legacy_archive_count(&legacy_origin)==1&&sims[0].skill_cook==4000&&sims[0].age_days==10);
    assert(sims[0].need[N_FOOD]==20*1024&&!li_pending&&wallet==24000);
    /* A duplicate with changed history must not create a second Sim. */
    li_open_household();r.stats[0]++;enter(&r);
    assert(li_bad==4&&li_mode==1&&nsims==1);
    li_update(PAD_CIRCLE);assert(state==ST_PAUSE&&nsims==1);
    /* Recheck admission at confirm, and keep the accepted preview so
       a transient failure does not require typing all pages again. */
    li_open_household();enter(&second);assert(li_mode==2);
    allow=0;li_update(PAD_CROSS);assert(li_error&&li_mode==2&&nsims==1);
    allow=1;add_ok=0;li_update(PAD_CROSS);assert(li_error&&li_mode==2&&released==1&&nsims==1);
    add_ok=1;li_update(PAD_CROSS);assert(state==ST_LIFE&&nsims==2&&added==1&&player==0);
    assert(legacy_archive_count(&legacy_origin)==2&&!strcmp(sims[1].bore.first,second.first));
    assert(sims[1].skill_cook==4000&&sims[1].need[N_ROOM]==50*1024&&sims[1].uid==21);
    assert(!sims[1].partner&&!sims[1].par[0]&&!sims[1].par[1]&&wallet==24000);
    allow=0;li_open_household();assert(state==ST_LIFE&&!li_mode&&nsims==2);
    family_controller();
#ifdef BORE_LEGACY_DRAW_OVERLAY
    assert(overlayFamilyCalls>0&&!legacy_family_current);
    overlay_controller();
#endif
    puts("Legacy controller: 10-page entry, selective repair, cancelled preview, founder keep, duplicate refusal, admission retry and household add passed");
    return 0;
}
