/* BORE 2 adapter: map frozen source fields to the destination's actual
 * controls, not the memory layout of either creature. The source's last
 * five look fields must never be interpreted as sequel accessories. */
#ifndef BORE2_LEGACY_IMPORT_H
#define BORE2_LEGACY_IMPORT_H
#include "legacy_transfer.h"
#include "sim.h"
#include "wants.h"
typedef struct { unsigned changed,unsupported; } LegacyLookReport;
static const int16_t legacy_dest[LT_LOOK_N]={
    LK_SHAPE,LK_SKIN,LK_EYES,LK_MOUTH,LK_EARS,LK_HSTYLE,LK_HCOL,LK_TOP,LK_BOT,LK_BASE,LK_EARSZ,LK_EARLF,
    LK_TAIL,LK_HORNS,LK_BACK,LK_HAT,LK_HATCOL,LK_BEARD,LK_TOPSTY,LK_BOTSTY,LK_SHOE,LK_BROW,LK_NOSE,LK_CHEEK,
    LK_GLASS,LK_EYECOL,LK_HEIGHT,LK_WEIGHT,LK_EYESZ,LK_EYESP,LK_EYEHT,LK_MOUTHW,LK_MOUTHHT,LK_CLAWS,LK_ANTENNA,LK_PATTERN,
    LK_PATCOL,LK_HTONE,LK_TTONE,LK_BTONE,LK_EYETONE,LK_BROWHT,LK_NOSEHT,LK_TORSO,LK_ARMS,LK_STANCE,LK_FEARS,LK_MUZZLE,
    LK_FTAIL,LK_BUTT,LK_BUTTH,LK_BUTTW,LK_LEGW,LK_ARMW,LK_ANTLEN,LK_ANTSPR,LK_ANTTIP,LK_TAILLEN,LK_HORNSZ,LK_TAILCURL,
    LK_TAILTHK,LK_HORNSPR,LK_HORNCRV,LK_HORNHT,LK_EARFWD,LK_EARSPR,LK_HEADSZ,LK_HANDFT,LK_WINGSZ,LK_TAILTIP,LK_NECK,LK_HIPW,
    LK_WAISTW,LK_SHOULW,LK_THIGHW,LK_CALFW,LK_TAILHT,LK_TAILSW,LK_TAILTL,LK_HORNFB,LK_HORNTH,LK_WINGSP,LK_WINGHT,LK_ANTFB,
    LK_ANTGAP,LK_EARWID,LK_CHESTW,LK_BELLYW,LK_UARMW,LK_FARMW,LK_TAILTONE,LK_HORNTONE,LK_TAILTAPER,LK_TAILFLUF,LK_TAILWAVE,LK_TIPTONE,
    LK_HORNTIP,LK_WINGDROOP,LK_WINGTONE,LK_JAWW,LK_HANDSZ,LK_FOOTSZ,LK_NECKW,-1,-1,-1,-1,-1,
};
static inline int legacy_option(int field,int v,int*approx){
    /* The expanded sequel face tables reorder several old choices.
       Exact-name matches keep the intended look. Missing names use an
       explicitly reported nearby style, not the unrelated numeric slot. */
    static const uint8_t eye[16]={0,1,2,3,4,5,6,7,8,9,31,15,11,39,40,1};
    static const uint8_t mouth[15]={0,1,2,3,4,5,6,7,8,11,12,23,35,22,21};
    static const uint8_t brow[9]={0,1,2,3,4,5,6,8,7};
    static const uint8_t nose[10]={0,1,2,3,4,5,9,6,11,17};
    static const uint8_t cheek[9]={0,1,2,3,4,7,8,16,3};
    static const uint8_t glass[7]={0,1,2,3,6,12,14};
    switch(field){
        case LT_EYES: if(v>=14)*approx=1;return eye[v];
        case LT_MOUTH: if(v>=12)*approx=1;return mouth[v];
        case LT_BROW:return brow[v];
        case LT_NOSE:if(v==7||v==9)*approx=1;return nose[v];
        case LT_CHEEK:if(v==8)*approx=1;return cheek[v];
        case LT_GLASS:return glass[v];
        case LT_FEARS:if(v==5){*approx=1;return 2;}return v;
        case LT_MUZZLE:if(v==4){*approx=1;return 2;}return v;
        case LT_FTAIL:if(v==4){*approx=1;return 2;}return v;
        case LT_PATCOL:if(v==6){*approx=1;return 3;}return v;
        case LT_HCOL:if(v>=1&&v<=3)*approx=1;return v; /* retuned palettes */
        default:return v;
    }
}
/* Validate BEFORE changing the creator. A baby may only be imported into
   a later household-member flow, not as the playable new-life lead. */
static inline int legacy_can_lead(const LtRecord*r){return lt_valid(r)&&r->stage!=AG_BABY;}
static inline LegacyLookReport legacy_map(const LtRecord*r,Bore*b){
    LegacyLookReport report={0,0};
    memset(b->look,0,sizeof b->look);
    b->stage=r->stage;b->asp=r->asp;
    if(b->stage>=AG_TEEN&&b->asp>=AS_PICK){b->asp=AS_FORTUNE;report.changed++;}
    b->ltw=r->ltw;memcpy(b->tr,r->traits,5);
    for(int i=0;i<LT_LOOK_N;i++){
        int id=legacy_dest[i];if(id<0){report.unsupported++;continue;}
        int approx=0,v=legacy_option(i,r->look[i],&approx),cnt=look_count(id);
        if(v>=cnt||v<0||!look_allowed(b,id,v)){
            approx=1;v=0;
            for(int k=0;k<cnt;k++)if(look_allowed(b,id,k)){v=k;break;}
        }
        if(approx)report.changed++;
        b->look[id]=(u8)v;
    }
    return report;
}
static inline LegacyLookReport legacy_apply_draft(const LtRecord*r,Bore*b,int has_name){
    LegacyLookReport report=legacy_map(r,b);
    if(has_name){memcpy(b->first,r->first,LT_NAME);memcpy(b->last,r->last,LT_NAME);}
    u8 mapped[LK_COUNT];memcpy(mapped,b->look,sizeof mapped);
    look_fix(b);look_build(b);
    for(int i=0;i<LK_COUNT;i++)if(mapped[i]!=b->look[i])report.changed++;
    return report;
}
/* Only the identity/personality/draft's legal choices contribute to this
   fingerprint. Cached model pointers and padding never enter the hash. */
static inline uint32_t legacy_draft_key(const Bore*b){
    uint8_t v[LK_COUNT+3+5+2*NAME_LEN];
    memcpy(v,b->look,LK_COUNT);v[LK_COUNT]=b->stage;v[LK_COUNT+1]=b->asp;v[LK_COUNT+2]=b->ltw;
    memcpy(v+LK_COUNT+3,b->tr,5);
    memcpy(v+LK_COUNT+8,b->first,NAME_LEN);memcpy(v+LK_COUNT+8+NAME_LEN,b->last,NAME_LEN);
    return lt_crc(v,sizeof v);
}
/* A new-life want rolled before imported skills were applied can
 * already be satisfied by the old game. Retire only those stale skill
 * goals; the normal wants minute rolls a new goal, without reward. */
static inline void legacy_skill_baseline(Sim*s){
    for(int i=0;i<4;i++){
        int kind=s->want[i].kind;
        int level=kind==W_SK_COOK?SKL(s->skill_cook):kind==W_SK_BODY?SKL(s->skill_body):-1;
        if(level>=0&&level>=s->want[i].arg)memset(&s->want[i],0,sizeof s->want[i]);
    }
    if(s->tr){
        tr_ev_quiet(s->tr,EV_SK_COOK,SKL(s->skill_cook));
        tr_ev_quiet(s->tr,EV_SK_LOGIC,SKL(s->skill_logic));
        tr_ev_quiet(s->tr,EV_SK_BODY,SKL(s->skill_body));
        tr_ev_quiet(s->tr,EV_SK_CHAR,SKL(s->skill_char));
        tr_ev_quiet(s->tr,EV_SK_CREAT,SKL(s->skill_creat));
    }
}
/* Called exactly once for the new resident, after the normal starter
   household has been made. No imported cash, unlock IDs, achievement
   flags, arbitrary effects, or world-specific values are granted. */
static inline void legacy_apply_life(const LtRecord*r,Sim*s,int stage_length){
    if(!lt_valid(r)||s->bore.stage!=r->stage)return;
    s->age_days=(u8)(stage_length>0&&r->age>=stage_length?stage_length-1:r->age);
    if(r->present&LT_NEEDS){
        for(int i=0;i<7;i++)if(r->need_mask&(1u<<i))s->need[i]=(int)r->needs[i]<<10;
    }
    if(r->present&LT_SKILLS){
        s->skill_cook=(int)lt_skill_convert(r->skills[0],0);
        s->skill_logic=(int)lt_skill_convert(r->skills[1],0);
        s->skill_body=(int)lt_skill_convert(r->skills[2],0);
        s->skill_char=(int)lt_skill_convert(r->skills[3],0);
        s->skill_creat=(int)lt_skill_convert(r->skills[4],0);
        legacy_skill_baseline(s);
    }
    if(r->present&LT_EFFECTS)s->asp_pts=(int)r->meter*12;
}
#endif
