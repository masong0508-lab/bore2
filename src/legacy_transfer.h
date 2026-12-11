/* BORE Legacy Transfer v1. Shared verbatim between BORE and BORE 2.
 * Wire fields are independent of native object layouts and save versions.
 * No heap, no game headers, no host-endian casts. CRCs detect mistakes,
 * not authenticity; never use a card as proof of earned rewards. */
#ifndef BORE_LEGACY_TRANSFER_H
#define BORE_LEGACY_TRANSFER_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
enum {
    LT_SHAPE=0,
    LT_SKIN=1,
    LT_EYES=2,
    LT_MOUTH=3,
    LT_EARS=4,
    LT_HSTYLE=5,
    LT_HCOL=6,
    LT_TOP=7,
    LT_BOT=8,
    LT_BASE=9,
    LT_EARSZ=10,
    LT_EARLF=11,
    LT_TAIL=12,
    LT_HORNS=13,
    LT_BACK=14,
    LT_HAT=15,
    LT_HATCOL=16,
    LT_BEARD=17,
    LT_TOPSTY=18,
    LT_BOTSTY=19,
    LT_SHOE=20,
    LT_BROW=21,
    LT_NOSE=22,
    LT_CHEEK=23,
    LT_GLASS=24,
    LT_EYECOL=25,
    LT_HEIGHT=26,
    LT_WEIGHT=27,
    LT_EYESZ=28,
    LT_EYESP=29,
    LT_EYEHT=30,
    LT_MOUTHW=31,
    LT_MOUTHHT=32,
    LT_CLAWS=33,
    LT_ANTENNA=34,
    LT_PATTERN=35,
    LT_PATCOL=36,
    LT_HTONE=37,
    LT_TTONE=38,
    LT_BTONE=39,
    LT_EYETONE=40,
    LT_BROWHT=41,
    LT_NOSEHT=42,
    LT_TORSO=43,
    LT_ARMS=44,
    LT_STANCE=45,
    LT_FEARS=46,
    LT_MUZZLE=47,
    LT_FTAIL=48,
    LT_BUTT=49,
    LT_BUTTH=50,
    LT_BUTTW=51,
    LT_LEGW=52,
    LT_ARMW=53,
    LT_ANTLEN=54,
    LT_ANTSPR=55,
    LT_ANTTIP=56,
    LT_TAILLEN=57,
    LT_HORNSZ=58,
    LT_TAILCURL=59,
    LT_TAILTHK=60,
    LT_HORNSPR=61,
    LT_HORNCRV=62,
    LT_HORNHT=63,
    LT_EARFWD=64,
    LT_EARSPR=65,
    LT_HEADSZ=66,
    LT_HANDFT=67,
    LT_WINGSZ=68,
    LT_TAILTIP=69,
    LT_NECK=70,
    LT_HIPW=71,
    LT_WAISTW=72,
    LT_SHOULW=73,
    LT_THIGHW=74,
    LT_CALFW=75,
    LT_TAILHT=76,
    LT_TAILSW=77,
    LT_TAILTL=78,
    LT_HORNFB=79,
    LT_HORNTH=80,
    LT_WINGSP=81,
    LT_WINGHT=82,
    LT_ANTFB=83,
    LT_ANTGAP=84,
    LT_EARWID=85,
    LT_CHESTW=86,
    LT_BELLYW=87,
    LT_UARMW=88,
    LT_FARMW=89,
    LT_TAILTONE=90,
    LT_HORNTONE=91,
    LT_TAILTAPER=92,
    LT_TAILFLUF=93,
    LT_TAILWAVE=94,
    LT_TIPTONE=95,
    LT_HORNTIP=96,
    LT_WINGDROOP=97,
    LT_WINGTONE=98,
    LT_JAWW=99,
    LT_HANDSZ=100,
    LT_FOOTSZ=101,
    LT_NECKW=102,
    LT_SEX=103,
    LT_BROWSP=104,
    LT_GLASSHT=105,
    LT_CHEEKHT=106,
    LT_VOICE=107,
    LT_LOOK_N=108, LT_NAME=12, LT_NEED_N=8, LT_SKILL_N=9, LT_STAT_N=18,
    LT_MAX=256, LT_PAYLOAD=24, LT_PAGES=11, LT_PAGE_CHARS=50,
    LT_NEEDS=1, LT_SKILLS=2, LT_STATS=4, LT_EFFECTS=8
};
static const uint8_t lt_limits[LT_LOOK_N]={
    30,24,16,15,3,15,8,8,8,9,9,9,
    3,3,3,6,6,3,4,3,6,9,10,9,
    7,8,9,9,9,9,9,9,9,4,3,7,
    7,9,9,9,9,9,9,9,9,9,6,5,
    5,10,9,9,9,9,9,9,9,9,9,9,
    9,9,9,9,9,9,9,9,9,7,9,9,
    9,9,9,9,9,9,9,9,9,9,9,9,
    9,9,9,9,9,9,9,9,9,9,9,9,
    9,9,9,9,9,9,9,3,9,9,9,3,
};
typedef struct {
    char first[LT_NAME],last[LT_NAME];
    uint8_t stage,age,asp,ltw,traits[5],look[LT_LOOK_N],present,need_mask,needs[8];
    /* Raw source points: cooking, logic, body, charisma, creativity,
       grinding, air tricks, balance, skating. Only active-life export. */
    uint16_t skills[LT_SKILL_N];
    uint32_t stats[LT_STAT_N];
    /* Source history, not direct destination rewards. */
    uint16_t aspiration_points,meter,dna,unlocks;
    uint8_t flags,job,rank,branch,unemployed,ability[5];
} LtRecord;
typedef struct {
    uint8_t data[LT_PAGES*LT_PAYLOAD];
    uint32_t group;
    uint16_t seen;
    uint8_t total;
} LtPages;
static inline uint16_t lt_get16(const uint8_t*p){return (uint16_t)(p[0]|(uint16_t)p[1]<<8);}
static inline uint32_t lt_get32(const uint8_t*p){return (uint32_t)lt_get16(p)|(uint32_t)lt_get16(p+2)<<16;}
static inline void lt_put16(uint8_t*p,uint16_t n){p[0]=(uint8_t)n;p[1]=(uint8_t)(n>>8);}
static inline void lt_put32(uint8_t*p,uint32_t n){lt_put16(p,(uint16_t)n);lt_put16(p+2,(uint16_t)(n>>16));}
static inline uint32_t lt_crc(const uint8_t*p,size_t n){
    uint32_t c=0xffffffffu;
    while(n--){c^=*p++;for(int k=0;k<8;k++)c=(c>>1)^(0xedb88320u& (0u-(c&1u)));}
    return ~c;
}
static inline int lt_name_ok(const char*s,int required){
    int ended=0;
    for(int i=0;i<LT_NAME;i++){
        unsigned c=(unsigned char)s[i];
        if(!c)ended=1;
        else if(ended||c<32||c>126)return 0;
    }
    return ended&&(!required||s[0]);
}
static inline int lt_valid(const LtRecord*r){
    if(!lt_name_ok(r->first,1)||!lt_name_ok(r->last,0)||r->stage>4||r->asp>5||r->ltw>3||r->present&~15)return 0;
    for(int i=0;i<5;i++)if(r->traits[i]>10)return 0;
    for(int i=0;i<LT_LOOK_N;i++)if(r->look[i]>=lt_limits[i])return 0;
    if(r->present&LT_NEEDS){
        if(!r->need_mask)return 0;
        for(int i=0;i<8;i++)if(r->needs[i]>100||(!(r->need_mask&(1u<<i))&&r->needs[i]))return 0;
    }
    if(r->present&LT_SKILLS){
        for(int i=0;i<8;i++)if(r->skills[i]>250)return 0;
        if(r->skills[8]>9999)return 0;
    }
    if(r->present&LT_EFFECTS){
        if(r->aspiration_points>9999||r->meter>1000||r->dna>9999||r->flags>7||r->job>8||r->rank>5||r->branch>1||r->unemployed>1)return 0;
        for(int i=0;i<5;i++)if(r->ability[i]>10)return 0;
    }
    return 1;
}
/* Fixed tags 1 identity, 2 packed source look, 3 needs, 4 skills,
   5 lifetime counters, 6 active-life effect/career history. Optional
   unknown high-bit tags can be ignored; unknown critical tags fail. */
static inline int lt_encode(const LtRecord*r,uint8_t*out,size_t cap){
    uint8_t b[LT_MAX]={0};size_t n=6;
    if(!lt_valid(r))return 0;
    b[0]='B';b[1]='L';b[2]=1;b[3]=1;
    b[n++]=1;b[n++]=33;
    memcpy(b+n,r->first,12);n+=12;memcpy(b+n,r->last,12);n+=12;
    b[n++]=r->stage;b[n++]=r->age;b[n++]=r->asp;b[n++]=r->ltw;memcpy(b+n,r->traits,5);n+=5;
    b[n++]=2;b[n++]=68;
    for(int i=0;i<LT_LOOK_N;i++){
        unsigned bit=(unsigned)i*5, v=(unsigned)r->look[i]<<(bit&7);
        b[n+bit/8]|=(uint8_t)v;
        if((bit&7)>3)b[n+bit/8+1]|=(uint8_t)(v>>8);
    }
    n+=68;
    if(r->present&LT_NEEDS){b[n++]=3;b[n++]=9;b[n++]=r->need_mask;memcpy(b+n,r->needs,8);n+=8;}
    if(r->present&LT_SKILLS){b[n++]=4;b[n++]=18;for(int i=0;i<9;i++,n+=2)lt_put16(b+n,r->skills[i]);}
    if(r->present&LT_STATS){b[n++]=5;b[n++]=72;for(int i=0;i<18;i++,n+=4)lt_put32(b+n,r->stats[i]);}
    if(r->present&LT_EFFECTS){
        b[n++]=6;b[n++]=18;
        lt_put16(b+n,r->aspiration_points);lt_put16(b+n+2,r->meter);lt_put16(b+n+4,r->dna);lt_put16(b+n+6,r->unlocks);n+=8;
        b[n++]=r->flags;b[n++]=r->job;b[n++]=r->rank;b[n++]=r->branch;b[n++]=r->unemployed;memcpy(b+n,r->ability,5);n+=5;
    }
    if(n+4>cap||n+4>LT_MAX)return 0;
    lt_put16(b+4,(uint16_t)(n+4));lt_put32(b+n,lt_crc(b,n));n+=4;
    memcpy(out,b,n);return (int)n;
}
static inline int lt_decode(const uint8_t*b,size_t n,LtRecord*out){
    LtRecord r={0};unsigned seen=0;
    if(n<10||n>LT_MAX||b[0]!='B'||b[1]!='L'||b[2]!=1||b[3]!=1||lt_get16(b+4)!=n||lt_get32(b+n-4)!=lt_crc(b,n-4))return 0;
    for(size_t p=6;p<n-4;){
        if(n-4-p<2)return 0;
        unsigned tag=b[p++],len=b[p++];if(len>n-4-p)return 0;
        const uint8_t*d=b+p;p+=len;
        if(tag<1||tag>6){if(!(tag&128))return 0;continue;}
        unsigned bit=1u<<tag;if(seen&bit)return 0;seen|=bit;
        switch(tag){
        case 1: if(len!=33)return 0;memcpy(r.first,d,12);memcpy(r.last,d+12,12);r.stage=d[24];r.age=d[25];r.asp=d[26];r.ltw=d[27];memcpy(r.traits,d+28,5);break;
        case 2:
            if(len!=68||(d[67]&0xf0))return 0;
            for(int i=0;i<LT_LOOK_N;i++){unsigned bitpos=(unsigned)i*5,k=bitpos/8,v=d[k];if((bitpos&7)>3)v|=(unsigned)d[k+1]<<8;r.look[i]=(uint8_t)((v>>(bitpos&7))&31);}
            break;
        case 3: if(len!=9)return 0;r.present|=LT_NEEDS;r.need_mask=d[0];memcpy(r.needs,d+1,8);break;
        case 4: if(len!=18)return 0;r.present|=LT_SKILLS;for(int i=0;i<9;i++)r.skills[i]=lt_get16(d+2*i);break;
        case 5: if(len!=72)return 0;r.present|=LT_STATS;for(int i=0;i<18;i++)r.stats[i]=lt_get32(d+4*i);break;
        case 6:
            if(len!=18)return 0;r.present|=LT_EFFECTS;r.aspiration_points=lt_get16(d);r.meter=lt_get16(d+2);r.dna=lt_get16(d+4);r.unlocks=lt_get16(d+6);
            r.flags=d[8];r.job=d[9];r.rank=d[10];r.branch=d[11];r.unemployed=d[12];memcpy(r.ability,d+13,5);break;
        }
    }
    if((seen&6)!=6||!lt_valid(&r))return 0;
    *out=r;return 1;
}
static const char lt_alphabet[]="ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
static inline int lt_digit(unsigned c){
    if(c>='a'&&c<='z')c-=32;
    for(int i=0;i<32;i++)if((unsigned char)lt_alphabet[i]==c)return i;
    return -1;
}
static inline int lt_page_count(size_t n){return n>=10&&n<=LT_MAX?(int)((n+LT_PAYLOAD-1)/LT_PAYLOAD):0;}
/* Page = BL B + 20-bit group (4 symbols) + index + count-1 +
   24 payload bytes (39 base32 symbols, zero tail bits) + 10-bit page CRC. */
static inline int lt_page(const uint8_t*b,size_t n,int index,char out[LT_PAGE_CHARS+1]){
    int total=lt_page_count(n);if(index<0||index>=total)return 0;
    uint32_t group=lt_crc(b,n-4)&0xfffffu;
    out[0]='B';out[1]='L';out[2]='B';
    for(int i=0;i<4;i++)out[3+i]=lt_alphabet[(group>>(15-5*i))&31];
    out[7]=lt_alphabet[index];out[8]=lt_alphabet[total-1];
    uint32_t bits=0;int have=0,k=9;
    for(int i=0;i<LT_PAYLOAD;i++){size_t p=(size_t)index*LT_PAYLOAD+i;bits=(bits<<8)|(p<n?b[p]:0);have+=8;while(have>=5){have-=5;out[k++]=lt_alphabet[(bits>>have)&31];}}
    if(have)out[k++]=lt_alphabet[(bits<<(5-have))&31];
    unsigned check=lt_crc((const uint8_t*)out,(size_t)k)&1023u;
    out[k++]=lt_alphabet[check>>5];out[k++]=lt_alphabet[check&31];out[k]=0;return k==LT_PAGE_CHARS;
}
static inline int lt_page_add(LtPages*s,const char*code){
    char c[LT_PAGE_CHARS+1];int n=0;
    for(;*code;code++){
        if(*code==' '||*code=='-'||*code=='\n'||*code=='\r'||*code=='\t')continue;
        int d=lt_digit((unsigned char)*code);if(d<0||n==LT_PAGE_CHARS)return 0;c[n++]=lt_alphabet[d];
    }
    if(n!=LT_PAGE_CHARS||c[0]!='B'||c[1]!='L'||c[2]!='B')return 0;
    unsigned check=(unsigned)lt_digit(c[48])*32u+(unsigned)lt_digit(c[49]);
    if((lt_crc((const uint8_t*)c,48)&1023u)!=check)return 0;
    uint32_t group=0;for(int i=3;i<7;i++)group=group*32u+(unsigned)lt_digit(c[i]);
    int index=lt_digit(c[7]),total=lt_digit(c[8])+1;
    if(total<1||total>LT_PAGES||index>=total||(s->total&&(s->group!=group||s->total!=total)))return 0;
    uint8_t payload[LT_PAYLOAD];uint32_t bits=0;int have=0,k=0;
    for(int i=9;i<48;i++){bits=(bits<<5)|(unsigned)lt_digit(c[i]);have+=5;if(have>=8){have-=8;payload[k++]=(uint8_t)(bits>>have);}}
    if(k!=LT_PAYLOAD||(bits&((1u<<have)-1)))return 0;
    uint8_t*d=s->data+index*LT_PAYLOAD;
    if(s->seen&(1u<<index))return !memcmp(d,payload,LT_PAYLOAD);
    memcpy(d,payload,LT_PAYLOAD);s->group=group;s->total=(uint8_t)total;s->seen|=(uint16_t)(1u<<index);return 1;
}
static inline int lt_complete(const LtPages*s,LtRecord*out){
    if(!s->total||s->total>LT_PAGES||s->seen!=(1u<<s->total)-1)return 0;
    size_t n=lt_get16(s->data+4);
    if(lt_page_count(n)!=s->total||(lt_crc(s->data,n-4)&0xfffffu)!=s->group)return 0;
    for(size_t i=n;i<(size_t)s->total*LT_PAYLOAD;i++)if(s->data[i])return 0;
    return lt_decode(s->data,n,out);
}
/* Original A/B/C share-code decoder, frozen to the original format-17
   field dictionary. It cannot supply names, age-days or live stats. */
static inline unsigned lt_share_rad(int f,int modern){
    if(f==0)return 251;if(f==1)return 5;if(f==2)return 5;if(f==3)return 4;
    if(f<9)return 11;
    int id=f-9;
    if(!modern){
        switch(id){case LT_EYES:return 15;case LT_NOSE:return 9;case LT_CHEEK:return 8;
        case LT_FEARS:return 5;case LT_MUZZLE:return 4;case LT_FTAIL:return 4;case LT_PATCOL:return 6;}
    }
    return lt_limits[id];
}
static inline int lt_read_share(const char*code,LtRecord*out){
    while(*code==' '||*code=='-')code++;
    int version=lt_digit((unsigned char)*code);
    if(version<0||version>2)return 0;
    code++;
    int nf=9+LT_LOOK_N-(version==0),digits=0;uint8_t v[9+LT_LOOK_N]={0},b[72]={0};
    for(;*code;code++){
        if(*code==' '||*code=='-'||*code=='\n'||*code=='\r'||*code=='\t')continue;
        int d=lt_digit((unsigned char)*code);if(d<0||++digits>115)return 0;
        unsigned c=(unsigned)d;
        for(int i=0;i<72;i++){c+=(unsigned)b[i]*32u;b[i]=(uint8_t)c;c>>=8;}
        if(c)return 0;
    }
    for(int f=0;f<nf;f++){
        unsigned d=lt_share_rad(f,version==2),rem=0;
        for(int i=71;i>=0;i--){rem=(rem<<8)|b[i];b[i]=(uint8_t)(rem/d);rem%=d;}
        v[f]=(uint8_t)rem;
    }
    for(int i=0;i<72;i++)if(b[i])return 0;
    uint32_t check=0x2fu;
    for(int f=1;f<nf;f++)check=(check*31u+v[f]+1u)%1000003u;
    if(v[0]!=check%251u)return 0;
    LtRecord r={0};memcpy(r.first,"BORE",5);r.stage=v[1];r.asp=v[2];r.ltw=v[3];
    memcpy(r.traits,v+4,5);memcpy(r.look,v+9,LT_LOOK_N);
    if(!lt_valid(&r))return 0;*out=r;return 1;
}
/* Preserve each source mastery level on the sequel's 0..10 scale and
   fractional progress to the next tier (two destination levels per
   source level). This is a proposed conversion, not a grant of perks. */
static inline unsigned lt_skill_convert(unsigned points,int skating){
    static const uint16_t base[6]={0,5,15,30,55,90},board[6]={0,12,35,70,120,200};
    const uint16_t*t=skating?board:base;
    for(int i=0;i<5;i++)if(points<t[i+1])return (unsigned)i*800u+(points-t[i])*800u/(t[i+1]-t[i]);
    return 4000;
}
#endif
