/* Production adapter and real save.c, with only the memory card hardware
 * replaced by an in-memory stream. No full-world or hardware claim. */
#include <assert.h>
#include "../src/legacy_family_apply.h"
#include "../src/legacy_save_io.h"
#include "../src/mcard.h"
#include "../src/legacy_peer_tail.h"

enum { MARKER=0x12345678u, BODY=388, ARCH=BODY+BORE_PEER_SAVE_BYTES };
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
static BorePeerMeeting peers[BORE_PEER_SLOTS],loadedPeers[BORE_PEER_SLOTS];
static int oldTail;
static void body(void){
 sv_u32(MARKER);
 if(!oldTail){u8 bytes[BORE_PEER_SAVE_BYTES];bore_peer_pack(peers,100,bytes);sv_n(bytes,sizeof bytes);}
 legacy_archive_write(&origin);
}
static void load(void){
 assert(ld_u32()==MARKER);
 int prefix=legacy_peer_read(loadedPeers,100,save_ver);
 legacy_archive_read_tail(&loaded,save_ver,prefix);
}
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
    legacy_archive_clear(&origin);assert(save_write(0,body));assert(card[263]==SAVE_WORLD_VERSION&&stored==ARCH);
    assert(legacy_archive_keep(&loaded,&r));assert(save_read(0,load)&&!loaded.present);
    assert(legacy_archive_keep(&origin,&r));
    assert(save_write_version(0,body,SAVE_LEGACY_VERSION));
    assert(card[263]==SAVE_LEGACY_VERSION&&stored==ARCH+242);assert(lt_get16(card+ARCH)==240);
    u8 exact[LT_MAX],decoded[LT_MAX];int n=legacy_archive_encode(&origin,exact,sizeof exact);
    assert(n==240&&!memcmp(card+ARCH+2,exact,240));
    legacy_archive_clear(&loaded);assert(save_info(0,&info)&&save_read(0,load)&&loaded.present);
    assert(legacy_archive_encode(&loaded,decoded,sizeof decoded)==n&&!memcmp(exact,decoded,240));
    LtArchive before=loaded;
    for(int i=0;i<n;i++){
        card[ARCH+2+i]^=1;assert(!save_read(0,load));
        assert(!memcmp(&before,&loaded,sizeof before));card[ARCH+2+i]^=1;
    }
    card[ARCH]=255;card[ARCH+1]=255;assert(!save_read(0,load));assert(!memcmp(&before,&loaded,sizeof before));
    lt_put16(card+ARCH,240);stored--;assert(!save_read(0,load));stored++;
    assert(save_read(0,load));
    legacy_archive_clear(&origin);assert(save_write(0,body)&&card[263]==SAVE_WORLD_VERSION);
    assert(save_read(0,load)&&!loaded.present);
    puts("Production save transport: v57 peer tail retained, v58 history restored, every archive byte corruption and truncation rejected");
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
    assert(legacy_archive_count(&origin)==8&&legacy_archive_version(&origin)==SAVE_LEGACY_ROSTER_VERSION);
    r.first[0]='Z';assert(!legacy_archive_add(&origin,&r));
    assert(save_write_version(0,body,legacy_archive_version(&origin)));
    assert(card[263]==SAVE_LEGACY_ROSTER_VERSION&&stored==ARCH+8*242+1);
    assert(card[ARCH+242]==7);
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
    card[ARCH+242]=8;assert(!save_read(0,load));assert(!memcmp(&before,&loaded,sizeof before));card[ARCH+242]=7;
    card[stored-1]^=1;assert(!save_read(0,load));assert(!memcmp(&before,&loaded,sizeof before));card[stored-1]^=1;
    u8 second[242];memcpy(second,card+ARCH+243,242);memcpy(card+ARCH+243,card+ARCH,242);
    assert(!save_read(0,load));assert(!memcmp(&before,&loaded,sizeof before));
    memcpy(card+ARCH+243,second,242);
    stored--;assert(!save_read(0,load));assert(!memcmp(&before,&loaded,sizeof before));stored++;
    assert(save_read(0,load)&&legacy_archive_count(&loaded)==8);
    legacy_archive_clear(&origin);assert(save_write(0,body)&&card[263]==SAVE_WORLD_VERSION);
    assert(save_read(0,load)&&!legacy_archive_count(&loaded));
    puts("Multi-character v59 archive: eight exact records, duplicate/capacity guard, atomic invalid-read rejection and v57 reload passed");
}
static void migration(void){
 LtRecord r;fill(&r);SaveInfo info={0};memcpy(info.name,"MIGRATION",10);save_set_info(&info);
 memset(peers,0,sizeof peers);bore_peer_met(peers,11,42,100);
 legacy_archive_clear(&origin);
 assert(save_write(0,body)&&card[263]==57&&stored==ARCH);
 assert(save_read(0,load)&&!legacy_archive_count(&loaded));
 u8 expected[BORE_PEER_SAVE_BYTES],actual[BORE_PEER_SAVE_BYTES];
 bore_peer_pack(peers,100,expected);bore_peer_pack(loadedPeers,100,actual);assert(!memcmp(expected,actual,sizeof actual));
 oldTail=1;assert(save_write(0,body)&&stored==BODY);card[263]=56;
 assert(save_read(0,load)&&!legacy_archive_count(&loaded)&&!loadedPeers[0].stamp);
 assert(legacy_archive_keep(&origin,&r));
 assert(save_write_version(0,body,SAVE_WORLD_VERSION)&&stored==BODY+242);
 assert(save_read(0,load)&&legacy_archive_count(&loaded)==1&&!memcmp(&loaded.record,&r,sizeof r)&&!loadedPeers[0].stamp);
 LtRecord second=r;second.first[0]='S';assert(legacy_archive_add(&origin,&second));
 assert(save_write_version(0,body,SAVE_LEGACY_VERSION)&&stored==BODY+2*242+1);
 assert(save_read(0,load)&&legacy_archive_count(&loaded)==2&&!memcmp(&loaded.extra[0],&second,sizeof second));
 oldTail=0;assert(save_write_version(0,body,legacy_archive_version(&origin))&&card[263]==59&&stored==ARCH+2*242+1);
 assert(save_read(0,load)&&legacy_archive_count(&loaded)==2);
 bore_peer_pack(loadedPeers,100,actual);assert(!memcmp(expected,actual,sizeof actual));
 LtArchive before=loaded;
 card[BODY+2]=2;assert(!save_read(0,load)&&!memcmp(&before,&loaded,sizeof loaded));card[BODY+2]=1;
 card[BODY]='?';assert(!save_read(0,load)&&!memcmp(&before,&loaded,sizeof loaded));card[BODY]='P';
 assert(save_read(0,load)&&legacy_archive_count(&loaded)==2);
 oldTail=1;assert(save_write_version(0,body,SAVE_LEGACY_VERSION));card[BODY+2]='?';
 assert(!save_read(0,load)&&!memcmp(&before,&loaded,sizeof loaded));oldTail=0;
 puts("Save migration: old v56, pre-PE v57/v58 candidates, current PE v57, new v59 roster and malformed tail rejection passed");
}
static void mastery(void){
    LtRecord r;fill(&r);Sim s={0};TrState traits={0};s.tr=&traits;
    legacy_map(&r,&s.bore);
    s.want[0].kind=W_SK_COOK;s.want[0].arg=1;s.want[0].pts=1000;
    s.want[1].kind=W_SK_BODY;s.want[1].arg=7;s.want[1].pts=2200;
    s.want[2].kind=W_SK_FUN;s.want[2].arg=1;s.want[2].pts=1000;
    s.want[3].kind=W_EAT;s.want[3].pts=500;
    traits.tid[0]=12;traits.fx[E_SK_COOK]=3;
    legacy_apply_life(&r,&s,20);
    assert(!s.want[0].kind&&!s.want[0].pts&&s.want[1].kind==W_SK_BODY&&s.want[1].arg==7);
    assert(s.want[2].kind==W_SK_FUN&&s.want[3].kind==W_EAT&&s.asp_pts==8400);
    assert(traits.ev[EV_SK_COOK]==2&&traits.ev[EV_SK_LOGIC]==4&&traits.ev[EV_SK_BODY]==6&&traits.ev[EV_SK_CHAR]==8&&traits.ev[EV_SK_CREAT]==10);
    assert(traits.tid[0]==12&&traits.fx[E_SK_COOK]==3&&!traits.wd[0]&&!traits.title);
    s.tr=&tr_null;TrState empty=tr_null;legacy_apply_life(&r,&s,20);assert(!memcmp(&empty,&tr_null,sizeof empty));
    Sim before=s;r.skills[0]=251;legacy_apply_life(&r,&s,20);assert(!memcmp(&before,&s,sizeof s));
    puts("Imported mastery retains actual skill levels and meter, initializes trait levels quietly and retires only pre-completed skill wishes");
}
static void family(void){
    LtRecord source[4],ordered[4];LhHouse h={0};h.count=4;
    for(int i=0;i<4;i++){
        fill(&source[i]);source[i].first[0]=(char)('A'+i);source[i].stage=i<2?AG_ADULT:AG_CHILD;
        u8 bytes[LT_MAX];int n=lt_encode(&source[i],bytes,sizeof bytes);assert(n>0);h.card[i]=lt_get32(bytes+n-4);
        for(int j=0;j<4;j++)if(i!=j)h.edge[i][j].daily=(int8_t)(i*20-j*20);
    }
    h.edge[0][1].kin=3;h.edge[1][0].kin=27;
    for(int i=0;i<2;i++)for(int j=2;j<4;j++){h.edge[i][j].kin=7;h.edge[j][i].kin=10;}
    h.edge[2][3].kin=h.edge[3][2].kin=13;
    static Sim resident[5],before[5];const int slot[4]={2,0,3,1};
    int cases=0;
    for(int a=0;a<4;a++)for(int b=0;b<4;b++)if(a!=b)for(int c=0;c<4;c++)if(c!=a&&c!=b){
        int d=6-a-b-c;const int perm[]={a,b,c,d};u8 indices[4];
        memset(resident,0,sizeof resident);
        for(int i=0;i<5;i++){resident[i].uid=(u8)(17+i*3);resident[i].rel[4]=-40;resident[i].need[0]=1234;resident[i].skill_body=321;resident[i].x=101*i;}
        for(int i=0;i<4;i++){
            ordered[i]=source[perm[i]];indices[i]=(u8)slot[perm[i]];
            Sim*s=&resident[slot[i]];legacy_map(&source[i],&s->bore);
            memcpy(s->bore.first,source[i].first,NAME_LEN);memcpy(s->bore.last,source[i].last,NAME_LEN);look_fix(&s->bore);
        }
        memcpy(before,resident,sizeof resident);
        assert(legacy_family_apply(&h,ordered,4,indices,resident,5)==LHP_OK);
        for(int i=0;i<4;i++){
            Sim*s=&resident[slot[i]],*old=&before[slot[i]];
            assert(s->uid==old->uid&&s->need[0]==1234&&s->skill_body==321&&s->x==old->x&&s->rel[4]==-40);
            if(i<2)assert(s->partner==resident[slot[1-i]].uid&&!s->par[0]);
            else assert(s->par[0]==resident[slot[0]].uid&&s->par[1]==resident[slot[1]].uid&&!s->partner);
            for(int j=0;j<4;j++)assert(s->rel[slot[j]]==h.edge[i][j].daily);
        }
        assert(!memcmp(&before[4],&resident[4],sizeof(Sim)));
        memcpy(before,resident,sizeof resident);
        assert(legacy_family_apply(&h,ordered,4,indices,resident,5)==LHP_OK&&!memcmp(before,resident,sizeof resident));
        u8 previous=indices[1];indices[1]=indices[0];
        assert(legacy_family_apply(&h,ordered,4,indices,resident,5)==LF_SLOT&&!memcmp(before,resident,sizeof resident));indices[1]=previous;
        resident[4].partner=resident[slot[0]].uid;memcpy(before,resident,sizeof resident);
        assert(legacy_family_apply(&h,ordered,4,indices,resident,5)==LF_EXISTING_LINK&&!memcmp(before,resident,sizeof resident));
        resident[4].partner=0;resident[slot[0]].bore.first[0]='Z';memcpy(before,resident,sizeof resident);
        assert(legacy_family_apply(&h,ordered,4,indices,resident,5)==LF_IDENTITY&&!memcmp(before,resident,sizeof resident));
        cases++;
    }
    printf("%d card permutations: exact native UID links, directed scores, external-link rejection and unchanged failed transactions passed\n",cases);
}
int main(void){mapping();archive();roster();migration();mastery();family();return 0;}
