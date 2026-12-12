/* Recipient-side household link transaction. The caller supplies the
 * explicitly selected, freshly imported native resident slot for each
 * input card; this helper never guesses identity from a name or slot.
 * Validate all records and native UIDs before touching a live Sim.
 * Does not create characters, write saves, grant traits or fire events. */
#ifndef BORE2_LEGACY_FAMILY_APPLY_H
#define BORE2_LEGACY_FAMILY_APPLY_H
#include "legacy_import.h"
#include "legacy_household_plan.h"
#include "legacy_archive.h"
enum { LF_SLOT=-10, LF_IDENTITY=-11, LF_EXISTING_LINK=-12 };
static inline int legacy_family_contains(const uint8_t*uids,int count,unsigned uid){
    if(!uid)return 1;
    for(int i=0;i<count;i++)if(uids[i]==uid)return 1;
    return 0;
}
/* Find the exact original full records, not resident names. References
 * avoid making eight full copies on the console's small stack. */
static inline int legacy_family_records(const LhHouse*h,const LtArchive*a,const LtRecord**cards){
    LhPlan plan;int status=lhp_graph(h,&plan);
    if(status!=LHP_OK)return status;
    uint8_t stages[LH_N];
    const LtRecord*matched[LH_N]={0};
    /* Encode each archived card at most once, not once for every
       household row. lhp_graph already validated distinct manifest CRCs. */
    for(int j=0,n=legacy_archive_count(a);j<n;j++){
        const LtRecord*r=legacy_archive_at(a,j);
        uint8_t packet[LT_MAX];int size=lt_encode(r,packet,sizeof packet);
        if(!size)continue;
        uint32_t id=lt_get32(packet+size-4);
        for(int i=0;i<h->count;i++)if(h->card[i]==id){
            if(matched[i])return LHP_CARD;
            matched[i]=r;stages[i]=r->stage;break;
        }
    }
    for(int i=0;i<h->count;i++)if(!matched[i])return LHP_CARD;
    status=lhp_ages(&plan,stages);
    if(status==LHP_OK)for(int i=0;i<h->count;i++)cards[i]=matched[i];
    return status;
}
static inline int legacy_family_identity(const LtRecord*r,const Sim*s){
    if(s->dead||s->away)return 0;
    Bore expected={0};legacy_map(r,&expected);
    memcpy(expected.first,r->first,LT_NAME);memcpy(expected.last,r->last,LT_NAME);
    look_fix(&expected);
    return s->bore.stage==expected.stage&&s->bore.asp==expected.asp&&s->bore.ltw==expected.ltw
           &&!memcmp(s->bore.first,expected.first,NAME_LEN)&&!memcmp(s->bore.last,expected.last,NAME_LEN)
           &&!memcmp(s->bore.tr,expected.tr,5)&&!memcmp(s->bore.look,expected.look,LK_COUNT);
}
static inline int legacy_family_apply_refs(const LhHouse*h,const LtRecord*const*cards,unsigned n,
    const uint8_t*resident_slots,Sim*residents,int resident_count,int apply){
    if(!residents||!resident_slots||!cards||resident_count<1||resident_count>MAX_SIMS)return LF_SLOT;
    LhPlan plan;int status=lhp_graph(h,&plan);
    if(status!=LHP_OK)return status;
    if(h->count>resident_count)return LHP_CAPACITY;
    if(n!=h->count)return LHP_CARD;
    uint8_t stages[LH_N];
    for(unsigned i=0;i<n;i++){
        if(!cards[i])return LHP_CARD;
        int slot=lh_card_slot(h,cards[i]);
        if(slot<0||plan.card_index[slot]!=LHP_NONE)return LHP_CARD;
        plan.card_index[slot]=(uint8_t)i;stages[slot]=cards[i]->stage;
    }
    status=lhp_ages(&plan,stages);if(status!=LHP_OK)return status;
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
        if(!legacy_family_identity(cards[card],&residents[slot]))return LF_IDENTITY;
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
    if(!apply)return LHP_OK;
    for(int i=0;i<plan.count;i++){
        Sim*s=&residents[slots[i]];
        memcpy(s->par,links.parent[i],2);s->partner=links.partner[i];
        for(int j=0;j<plan.count;j++)s->rel[slots[j]]=links.daily[i][j];
    }
    return LHP_OK;
}
static inline int legacy_family_apply(const LhHouse*h,const LtRecord*cards,unsigned n,
    const uint8_t*resident_slots,Sim*residents,int resident_count){
    if(!cards||n>LH_N)return LHP_CARD;
    const LtRecord*refs[LH_N];for(unsigned i=0;i<n;i++)refs[i]=&cards[i];
    return legacy_family_apply_refs(h,refs,n,resident_slots,residents,resident_count,1);
}
#endif
