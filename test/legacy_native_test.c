/* Production adapter and real save.c, with only the memory card hardware
 * replaced by an in-memory stream. No full-world or hardware claim. */
#include <assert.h>
#include "../src/legacy_import.h"
#include "../src/legacy_save_io.h"
#include "../src/mcard.h"

enum { MARKER=0x12345678u };
static LtArchive origin,loaded;
static u8 card[8192],draft[8192];
static int stored,writing,reading,readok;
int mcard_last_err;
int mcard_wbegin(const char*n,int blocks){
    assert(n&&blocks==1);writing=0;memset(draft,0,sizeof draft);return 1;
}
void mcard_wput(const void*p,int n){assert(n>=0&&writing+n<=(int)sizeof draft);memcpy(draft+writing,p,n);writing+=n;}
int mcard_wend(void){return 1;}
int mcard_wpatch(int sector,const u8*p){
    assert(sector==2&&writing>=384);memcpy(draft+sector*128,p,128);
    memcpy(card,draft,(size_t)writing);stored=writing;return 1;
}
int mcard_rbegin(const char*n){assert(n);reading=0;readok=stored!=0;return readok;}
void mcard_rget(void*p,int n){
    if(n<0||reading+n>stored){readok=0;return;}
    memcpy(p,card+reading,n);reading+=n;
}
int mcard_rok(void){return readok;}
void mcard_title_sector(u8*s,const char*t,int blocks,const u16*p){
    assert(t&&p&&blocks==1);memset(s,0,128);
}
int mcard_delete(const char*n){assert(n);stored=0;return 1;}
static void body(void){sv_u32(MARKER);legacy_archive_write(&origin);}
static void load(void){assert(ld_u32()==MARKER);legacy_archive_read(&loaded,save_ver);}
static void fill(LtRecord*r){
    memset(r,0,sizeof *r);memcpy(r->first,"LEGACY",7);memcpy(r->last,"FOUNDER",8);
    r->stage=AG_ADULT;r->age=13;r->asp=AS_KNOW;r->ltw=2;
    const u8 tr[]={5,8,6,3,3};memcpy(r->traits,tr,5);
    r->look[LT_EYES]=13;r->look[LT_MOUTH]=11;r->look[LT_BROW]=7;
    r->look[LT_NOSE]=6;r->look[LT_CHEEK]=7;r->look[LT_GLASS]=6;
    r->look[LT_SEX]=2;r->look[LT_VOICE]=2;r->look[LT_BROWSP]=8;
    r->look[LT_GLASSHT]=7;r->look[LT_CHEEKHT]=6;
    r->look[LT_CHESTW]=8;r->look[LT_HANDSZ]=3;r->look[LT_NECKW]=4;
    r->present=15;r->need_mask=255;
    for(int i=0;i<8;i++)r->needs[i]=(u8)(i*10+5);
    const u16 skills[]={5,15,30,55,90,250,5,30,200};memcpy(r->skills,skills,sizeof skills);
    for(int i=0;i<18;i++)r->stats[i]=0xffffffffu-(u32)i;
    r->meter=700;r->aspiration_points=9999;r->dna=9999;r->unlocks=65535;r->flags=7;
    r->job=8;r->rank=5;r->branch=1;
    for(int i=0;i<5;i++)r->ability[i]=(u8)(6+i);
    assert(lt_valid(r));
}
static void mapping(void){
    LtRecord r;fill(&r);Bore b={0};
    LegacyLookReport report=legacy_map(&r,&b);
    assert(report.unsupported==5);
    assert(!strcmp(look_option_name(LK_EYES,b.look[LK_EYES]),"ANIME"));
    assert(!strcmp(look_option_name(LK_MOUTH,b.look[LK_MOUTH]),"POUT"));
    assert(!strcmp(look_option_name(LK_BROW,b.look[LK_BROW]),"SHORT"));
    assert(!strcmp(look_option_name(LK_NOSE,b.look[LK_NOSE]),"TINY"));
    assert(!strcmp(look_option_name(LK_CHEEK,b.look[LK_CHEEK]),"WAR PAINT"));
    assert(!strcmp(look_option_name(LK_GLASS,b.look[LK_GLASS]),"VISOR"));
    assert(b.look[LK_CHESTW]==8&&b.look[LK_HANDSZ]==3&&b.look[LK_NECKW]==4);
    for(int i=LK_N;i<LK_COUNT;i++)assert(!b.look[i]);
    unsigned checks=0;
    for(int stage=0;stage<AG_N;stage++){
        r.stage=(u8)stage;
        for(int field=0;field<LT_LOOK_N;field++){
            int id=legacy_dest[field];
            for(int v=0;v<lt_limits[field];v++){
                memset(r.look,0,sizeof r.look);r.look[field]=(u8)v;
                legacy_map(&r,&b);
                if(id>=0){
                    assert(look_count(id)>0&&b.look[id]<look_count(id));
                    assert(look_allowed(&b,id,b.look[id]));
                }
                for(int k=LK_N;k<LK_COUNT;k++)assert(!b.look[k]);
                checks++;
            }
        }
    }
    r.stage=AG_BABY;assert(!legacy_can_lead(&r));
    fill(&r);assert(legacy_can_lead(&r));
    Sim s={0};legacy_map(&r,&s.bore);s.uid=19;s.need[N_ROOM]=51200;
    legacy_apply_life(&r,&s,10);
    assert(s.uid==19&&s.age_days==9&&s.need[N_ROOM]==51200&&s.asp_pts==8400);
    for(int i=0;i<7;i++)assert(s.need[i]==(int)r.needs[i]*1024);
    assert(s.skill_cook==800&&s.skill_logic==1600&&s.skill_body==2400&&s.skill_char==3200&&s.skill_creat==4000);
    assert(!s.skill_fun&&!s.skill_mech&&!s.skill_farm&&!s.action&&!s.tr);
    printf("%u source look/age choices mapped within actual sequel option ranges\n",checks);
}
static void archive(void){
    LtRecord r;fill(&r);SaveInfo info={0};memcpy(info.name,"FOUNDER",8);info.nsims=1;save_set_info(&info);
    legacy_archive_clear(&origin);assert(save_write(0,body));assert(card[263]==56&&stored==388);
    assert(legacy_archive_keep(&loaded,&r));assert(save_read(0,load)&&!loaded.present);
    assert(legacy_archive_keep(&origin,&r));
    assert(save_write_version(0,body,SAVE_LEGACY_VERSION));
    assert(card[263]==57&&stored==630);assert(lt_get16(card+388)==240);
    u8 exact[LT_MAX],decoded[LT_MAX];int n=legacy_archive_encode(&origin,exact,sizeof exact);
    assert(n==240&&!memcmp(card+390,exact,240));
    legacy_archive_clear(&loaded);assert(save_info(0,&info)&&save_read(0,load)&&loaded.present);
    assert(legacy_archive_encode(&loaded,decoded,sizeof decoded)==n&&!memcmp(exact,decoded,240));
    LtArchive before=loaded;
    for(int i=0;i<n;i++){
        card[390+i]^=1;assert(!save_read(0,load));
        assert(!memcmp(&before,&loaded,sizeof before));card[390+i]^=1;
    }
    card[388]=255;card[389]=255;assert(!save_read(0,load));assert(!memcmp(&before,&loaded,sizeof before));
    lt_put16(card+388,240);stored--;assert(!save_read(0,load));stored++;
    assert(save_read(0,load));
    legacy_archive_clear(&origin);assert(save_write(0,body)&&card[263]==56);
    assert(save_read(0,load)&&!loaded.present);
    puts("Production save transport: v56 unchanged, v57 history restored, every archive byte corruption and truncation rejected");
}
static void roster(void){
    LtRecord r;fill(&r);legacy_archive_clear(&origin);
    for(int i=0;i<LT_ARCHIVE_MAX;i++){
        r.first[0]=(char)('A'+i);r.stats[0]=(u32)i;
        assert(legacy_archive_add(&origin,&r));
        LtRecord duplicate=r;duplicate.stats[0]++;
        assert(!legacy_archive_can_add(&origin,&duplicate));
        assert(!legacy_archive_add(&origin,&duplicate));
    }
    assert(legacy_archive_count(&origin)==8&&legacy_archive_version(&origin)==58);
    r.first[0]='Z';assert(!legacy_archive_add(&origin,&r));
    assert(save_write_version(0,body,legacy_archive_version(&origin)));
    assert(card[263]==58&&stored==388+8*242+1);
    assert(card[630]==7);
    legacy_archive_clear(&loaded);assert(save_read(0,load)&&legacy_archive_count(&loaded)==8);
    u8 a[LT_MAX],b[LT_MAX];
    for(int i=0;i<8;i++){
        int n=lt_encode(legacy_archive_at(&origin,i),a,sizeof a);
        assert(n==240&&lt_encode(legacy_archive_at(&loaded,i),b,sizeof b)==n&&!memcmp(a,b,240));
    }
    LtArchive before=loaded;
    /* Refuse oversized counts, a corrupted final record, a duplicate
       record with a valid CRC, and a truncated card without replacing
       the already loaded archive. */
    card[630]=8;assert(!save_read(0,load));assert(!memcmp(&before,&loaded,sizeof before));card[630]=7;
    card[stored-1]^=1;assert(!save_read(0,load));assert(!memcmp(&before,&loaded,sizeof before));card[stored-1]^=1;
    u8 second[242];memcpy(second,card+631,242);memcpy(card+631,card+388,242);
    assert(!save_read(0,load));assert(!memcmp(&before,&loaded,sizeof before));
    memcpy(card+631,second,242);
    stored--;assert(!save_read(0,load));assert(!memcmp(&before,&loaded,sizeof before));stored++;
    assert(save_read(0,load)&&legacy_archive_count(&loaded)==8);
    legacy_archive_clear(&origin);assert(save_write(0,body)&&card[263]==56);
    assert(save_read(0,load)&&!legacy_archive_count(&loaded));
    puts("Multi-character v58 archive: eight exact records, duplicate/capacity guard, atomic invalid-read rejection and v56 reload passed");
}
int main(void){mapping();archive();roster();return 0;}
