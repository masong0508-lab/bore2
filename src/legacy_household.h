/* Household companion wire candidate. Original BL v1 resident cards stay
 * byte-identical. Scope 2 is a separate read-only relationship snapshot.
 * Card CRCs bind a manifest to exact full member cards, not real identity.
 * No save structs, native UIDs, town NPCs, cash, or earned reward grants. */
#ifndef BORE_LEGACY_HOUSEHOLD_H
#define BORE_LEGACY_HOUSEHOLD_H
#include "legacy_transfer.h"
enum { LH_N=8, LH_SCOPE=2, LH_KIN_N=28 };
typedef struct {
    int8_t daily, lifetime;
    uint8_t flags, kin;
} LhEdge;
typedef struct {
    uint8_t count;
    uint32_t card[LH_N];
    LhEdge edge[LH_N][LH_N];
} LhHouse;
static inline int lh_edge_ok(const LhEdge*e){
    return e->daily>=-100&&e->daily<=100&&e->lifetime>=-100&&e->lifetime<=100
        &&e->flags<=127&&e->kin<LH_KIN_N;
}
/* Source kin classes: reverse roles need not imply the same gender.
 * This validates the archive, not destination parent/partner assignment. */
static inline int lh_inverse(int a,int b){
    static const uint8_t cls[LH_KIN_N]={
        0,1,2,3,3,4,4,4,5,5,5,6,6,6,7,7,8,8,9,9,10,10,11,12,12,13,13,3
    };
    static const uint8_t inv[]={0,1,2,3,5,4,6,8,7,10,9,11,13,12};
    return a>=0&&a<LH_KIN_N&&b>=0&&b<LH_KIN_N&&inv[cls[a]]==cls[b];
}
static inline int lh_valid(const LhHouse*h){
    if(h->count<2||h->count>LH_N)return 0;
    for(int i=0;i<h->count;i++){
        const LhEdge*d=&h->edge[i][i];
        if(d->daily||d->lifetime||d->flags||d->kin)return 0;
        for(int j=0;j<i;j++)if(h->card[i]==h->card[j])return 0;
        for(int j=0;j<h->count;j++)if(!lh_edge_ok(&h->edge[i][j])
            ||!lh_inverse(h->edge[i][j].kin,h->edge[j][i].kin))return 0;
    }
    return 1;
}
static inline uint32_t lh_pack_edge(const LhEdge*e){
    return (uint32_t)(e->daily+100)|((uint32_t)(e->lifetime+100)<<8)
        |((uint32_t)e->flags<<16)|((uint32_t)e->kin<<23);
}
static inline int lh_unpack_edge(uint32_t w,LhEdge*e){
    unsigned d=w&255u,l=(w>>8)&255u;
    if(d>200||l>200)return 0;
    e->daily=(int8_t)((int)d-100);e->lifetime=(int8_t)((int)l-100);
    e->flags=(uint8_t)((w>>16)&127u);e->kin=(uint8_t)((w>>23)&31u);
    return lh_edge_ok(e);
}
static inline size_t lh_size(unsigned n){return n>=2&&n<=LH_N?11u+4u*n+7u*n*(n-1u)/2u:0;}
/* 7 header bytes + 4 bytes/card + 7 bytes/unordered pair + CRC32.
 * Two directional 28-bit records share the middle byte. Max 239 bytes. */
static inline int lh_encode(const LhHouse*h,uint8_t*out,size_t cap){
    if(!lh_valid(h))return 0;
    size_t n=lh_size(h->count),p=7;
    if(n>cap||n>LT_MAX)return 0;
    uint8_t b[LT_MAX]={0};
    b[0]='B';b[1]='L';b[2]=1;b[3]=LH_SCOPE;lt_put16(b+4,(uint16_t)n);b[6]=h->count;
    for(int i=0;i<h->count;i++,p+=4)lt_put32(b+p,h->card[i]);
    for(int i=0;i<h->count;i++)for(int j=i+1;j<h->count;j++){
        uint32_t a=lh_pack_edge(&h->edge[i][j]),z=lh_pack_edge(&h->edge[j][i]);
        b[p++]=(uint8_t)a;b[p++]=(uint8_t)(a>>8);b[p++]=(uint8_t)(a>>16);
        b[p++]=(uint8_t)((a>>24)|(z<<4));b[p++]=(uint8_t)(z>>4);
        b[p++]=(uint8_t)(z>>12);b[p++]=(uint8_t)(z>>20);
    }
    if(p+4!=n)return 0;
    lt_put32(b+p,lt_crc(b,p));memcpy(out,b,n);return (int)n;
}
static inline int lh_decode(const uint8_t*b,size_t n,LhHouse*out){
    LhHouse h={0};
    if(n<11||n>LT_MAX||b[0]!='B'||b[1]!='L'||b[2]!=1||b[3]!=LH_SCOPE
        ||lt_get16(b+4)!=n||lh_size(b[6])!=n||lt_get32(b+n-4)!=lt_crc(b,n-4))return 0;
    h.count=b[6];size_t p=7;
    for(int i=0;i<h.count;i++,p+=4)h.card[i]=lt_get32(b+p);
    for(int i=0;i<h.count;i++)for(int j=i+1;j<h.count;j++){
        uint32_t a=(uint32_t)b[p]|((uint32_t)b[p+1]<<8)|((uint32_t)b[p+2]<<16)|((uint32_t)(b[p+3]&15u)<<24);
        uint32_t z=(uint32_t)(b[p+3]>>4)|((uint32_t)b[p+4]<<4)|((uint32_t)b[p+5]<<12)|((uint32_t)b[p+6]<<20);
        p+=7;
        if(!lh_unpack_edge(a,&h.edge[i][j])||!lh_unpack_edge(z,&h.edge[j][i]))return 0;
    }
    if(p+4!=n||!lh_valid(&h))return 0;
    *out=h;return 1;
}
static inline int lh_complete(const LtPages*s,LhHouse*out){
    if(!s->total||s->total>LT_PAGES||s->seen!=(1u<<s->total)-1u)return 0;
    size_t n=lt_get16(s->data+4);
    if(lt_page_count(n)!=s->total||(lt_crc(s->data,n-4)&0xfffffu)!=s->group)return 0;
    for(size_t i=n;i<(size_t)s->total*LT_PAYLOAD;i++)if(s->data[i])return 0;
    return lh_decode(s->data,n,out);
}
/* Only exact full canonical resident packets can bind a manifest slot.
 * Destination must still validate capacity, ages, kin graph, and fresh UIDs. */
static inline int lh_card_slot(const LhHouse*h,const LtRecord*r){
    uint8_t b[LT_MAX];int n=lt_encode(r,b,sizeof b);
    if(!n||!lh_valid(h))return -1;
    uint32_t id=lt_get32(b+n-4);
    for(int i=0;i<h->count;i++)if(h->card[i]==id)return i;
    return -1;
}
#endif
