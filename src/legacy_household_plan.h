/* Portable preflight for a future sequel household importer. No game
 * structs, allocation, event callbacks or save writes. Keep archive
 * fidelity distinct from the subset the destination can represent. */
#ifndef BORE_LEGACY_HOUSEHOLD_PLAN_H
#define BORE_LEGACY_HOUSEHOLD_PLAN_H
#include "legacy_household.h"
enum { LHP_NONE=255, LHP_OK=1, LHP_INVALID=-1, LHP_CAPACITY=-2,
       LHP_CARD=-3, LHP_PARENTS=-4, LHP_PARTNERS=-5, LHP_CYCLE=-6,
       LHP_AGE=-7, LHP_UID=-8, LHP_KIN_PARTNER=-9 };
typedef struct {
    uint8_t count,card_index[LH_N],parent[LH_N][2],partner[LH_N];
    uint8_t history_only; /* unsupported directed kin edges */
} LhPlan;
typedef struct {
    uint8_t parent[LH_N][2],partner[LH_N];
    int8_t daily[LH_N][LH_N];
} LhNativeLinks;
/* Original source ordinals are frozen by legacy_household.h. A parent
 * edge is what A is TO B. Other kin are retained in the raw archive. */
static inline int lhp_parent(unsigned k){return k>=5&&k<=7;}
static inline int lhp_child(unsigned k){return k>=8&&k<=10;}
static inline int lhp_partner(unsigned k){return k==2||k==3||k==4||k==27;}
static inline int lhp_graph(const LhHouse*h,LhPlan*out){
    if(!lh_valid(h))return LHP_INVALID;
    LhPlan p={0};p.count=h->count;
    memset(p.parent,LHP_NONE,sizeof p.parent);memset(p.partner,LHP_NONE,sizeof p.partner);
    memset(p.card_index,LHP_NONE,sizeof p.card_index);
    uint8_t ancestors[LH_N]={0};
    for(int i=0;i<h->count;i++)for(int j=0;j<h->count;j++)if(i!=j){
        unsigned k=h->edge[i][j].kin;
        if(lhp_parent(k)){
            if(p.parent[j][0]==LHP_NONE)p.parent[j][0]=(uint8_t)i;
            else if(p.parent[j][1]==LHP_NONE)p.parent[j][1]=(uint8_t)i;
            else return LHP_PARENTS;
            ancestors[j]|=(uint8_t)(1u<<i);
        }else if(lhp_partner(k)){
            if(p.partner[i]!=LHP_NONE)return LHP_PARTNERS;
            p.partner[i]=(uint8_t)j;
        }else if(k&&!lhp_child(k))p.history_only++;
    }
    /* Transitive closure, bounded to eight residents. Detect cycles and
       partner/ancestor contradictions without guessing missing kin. */
    for(int k=0;k<h->count;k++)for(int i=0;i<h->count;i++)
        if(ancestors[i]&(1u<<k))ancestors[i]|=ancestors[k];
    for(int i=0;i<h->count;i++){
        if(ancestors[i]&(1u<<i))return LHP_CYCLE;
        unsigned j=p.partner[i];if(j==LHP_NONE)continue;
        if((ancestors[i]&(1u<<j))||(ancestors[j]&(1u<<i))||(ancestors[i]&ancestors[j]))
            return LHP_KIN_PARTNER;
    }
    *out=p;return LHP_OK;
}
/* Age checks also serve the source-side preview. Stages follow manifest
 * order, so a source menu need not retain eight full resident records. */
static inline int lhp_ages(const LhPlan*p,const uint8_t*stages){
    if(p->count<2||p->count>LH_N)return LHP_INVALID;
    for(int i=0;i<p->count;i++){
        if(stages[i]>4)return LHP_AGE;
        for(int j=0;j<2;j++){
            unsigned parent=p->parent[i][j];
            if(parent!=LHP_NONE&&(parent>=p->count||stages[parent]<3))return LHP_AGE;
        }
        if(p->partner[i]!=LHP_NONE&&(p->partner[i]>=p->count||stages[i]<2))return LHP_AGE;
    }
    return LHP_OK;
}
/* Input cards may arrive in any order. Validate every card and map it
 * by its canonical packet checksum; no name-based or positional guesses. */
static inline int lhp_stage(const LhHouse*h,const LtRecord*cards,unsigned n,unsigned capacity,LhPlan*out){
    LhPlan p;int status=lhp_graph(h,&p);
    if(status!=LHP_OK)return status;
    if(h->count>capacity)return LHP_CAPACITY;
    if(n!=h->count)return LHP_CARD;
    for(unsigned i=0;i<n;i++){
        int s=lh_card_slot(h,&cards[i]);
        if(s<0||p.card_index[s]!=LHP_NONE)return LHP_CARD;
        p.card_index[s]=(uint8_t)i;
    }
    uint8_t stages[LH_N];
    for(int i=0;i<h->count;i++)stages[i]=cards[p.card_index[i]].stage;
    status=lhp_ages(&p,stages);
    if(status!=LHP_OK)return status;
    *out=p;return LHP_OK;
}
/* Bind only after the normal destination household creator has allocated
 * fresh unique UIDs. 'uids' is indexed by manifest slot, not original UID.
 * Output arrays follow manifest order; the caller maps native resident
 * positions separately, and must not emit old relationship reward events. */
static inline int lhp_bind(const LhHouse*h,const LhPlan*p,const uint8_t*uids,LhNativeLinks*out){
    LhPlan check;int status=lhp_graph(h,&check);
    if(status!=LHP_OK)return status;
    if(p->count!=check.count||memcmp(p->parent,check.parent,sizeof p->parent)
       ||memcmp(p->partner,check.partner,sizeof p->partner)||p->history_only!=check.history_only)return LHP_INVALID;
    for(int i=0;i<h->count;i++){
        if(p->card_index[i]>=h->count)return LHP_CARD;
        if(!uids[i])return LHP_UID;
        for(int j=0;j<i;j++){
            if(p->card_index[j]==p->card_index[i])return LHP_CARD;
            if(uids[j]==uids[i])return LHP_UID;
        }
    }
    LhNativeLinks links={0};
    for(int i=0;i<h->count;i++){
        for(int j=0;j<2;j++)if(p->parent[i][j]!=LHP_NONE)links.parent[i][j]=uids[p->parent[i][j]];
        if(p->partner[i]!=LHP_NONE)links.partner[i]=uids[p->partner[i]];
        for(int j=0;j<h->count;j++)links.daily[i][j]=h->edge[i][j].daily;
    }
    *out=links;return LHP_OK;
}
#endif
