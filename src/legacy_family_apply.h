/* Recipient-side household link transaction. The caller supplies the
 * explicitly selected, freshly imported native resident slot for each
 * input card; this helper never guesses identity from a name or slot.
 * Validate all records and native UIDs before touching a live Sim.
 * Does not create characters, write saves, grant traits or fire events. */
#ifndef BORE2_LEGACY_FAMILY_APPLY_H
#define BORE2_LEGACY_FAMILY_APPLY_H
#include "legacy_import.h"
#include "legacy_household_plan.h"
enum { LF_SLOT=-10, LF_IDENTITY=-11, LF_EXISTING_LINK=-12 };
static inline int legacy_family_contains(const uint8_t*uids,int count,unsigned uid){
    if(!uid)return 1;
    for(int i=0;i<count;i++)if(uids[i]==uid)return 1;
    return 0;
}
static inline int legacy_family_apply(const LhHouse*h,const LtRecord*cards,unsigned n,
    const uint8_t*resident_slots,Sim*residents,int resident_count){
    if(!residents||!resident_slots||resident_count<1||resident_count>MAX_SIMS)return LF_SLOT;
    LhPlan plan;int status=lhp_stage(h,cards,n,(unsigned)resident_count,&plan);
    if(status!=LHP_OK)return status;
    uint8_t slots[LH_N],uids[LH_N];unsigned used=0;
    for(int i=0;i<resident_count;i++){
        if(!residents[i].uid)return LHP_UID;
        for(int j=0;j<i;j++)if(residents[i].uid==residents[j].uid)return LHP_UID;
    }
    for(int i=0;i<plan.count;i++){
        unsigned card=plan.card_index[i],slot=resident_slots[card];
        if(slot>=(unsigned)resident_count||(used&(1u<<slot)))return LF_SLOT;
        slots[i]=(uint8_t)slot;uids[i]=residents[slot].uid;used|=1u<<slot;
    }
    /* Classify malformed slot permutations before examining any identity.
       A duplicate destination slot must fail regardless of card order. */
    for(int i=0;i<plan.count;i++){
        unsigned card=plan.card_index[i],slot=slots[i];
        const Sim*s=&residents[slot];const LtRecord*r=&cards[card];
        /* Only freshly mapped, unchanged resident drafts are accepted.
           The controller must establish the explicit slot association. */
        Bore expected={0};legacy_map(r,&expected);
        memcpy(expected.first,r->first,LT_NAME);memcpy(expected.last,r->last,LT_NAME);
        look_fix(&expected);
        if(s->dead||s->away||s->bore.stage!=expected.stage||s->bore.asp!=expected.asp||s->bore.ltw!=expected.ltw
           ||memcmp(s->bore.first,expected.first,NAME_LEN)||memcmp(s->bore.last,expected.last,NAME_LEN)
           ||memcmp(s->bore.tr,expected.tr,5)||memcmp(s->bore.look,expected.look,LK_COUNT))
            return LF_IDENTITY;
    }
    LhNativeLinks links;
    status=lhp_bind(h,&plan,uids,&links);if(status!=LHP_OK)return status;
    /* Never overwrite a link outside the imported group, or steal an
       existing partner. Existing matching native links are idempotent. */
    for(int i=0;i<plan.count;i++){
        const Sim*s=&residents[slots[i]];
        for(int p=0;p<2;p++)
            if(s->par[p]&&(!legacy_family_contains(uids,plan.count,s->par[p])
               ||(s->par[p]!=links.parent[i][0]&&s->par[p]!=links.parent[i][1])))return LF_EXISTING_LINK;
        if(s->partner&&s->partner!=links.partner[i])return LF_EXISTING_LINK;
        for(int j=0;j<resident_count;j++)if(!(used&(1u<<j))&&residents[j].partner==s->uid)return LF_EXISTING_LINK;
    }
    for(int i=0;i<plan.count;i++){
        Sim*s=&residents[slots[i]];
        memcpy(s->par,links.parent[i],2);s->partner=links.partner[i];
        for(int j=0;j<plan.count;j++)s->rel[slots[j]]=links.daily[i][j];
    }
    return LHP_OK;
}
#endif
