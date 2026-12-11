/* Shared golden vectors are independently produced with the original
   mixed-radix share-code algorithm. Compile against either repository. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "legacy_transfer.h"
static unsigned seed=0x42304c54u;
static unsigned rnd(void){seed=seed*1664525u+1013904223u;return seed>>8;}
static void sample(LtRecord*r,unsigned mask){
    memset(r,0,sizeof *r);memcpy(r->first,"ORIGINAL",9);memcpy(r->last,"BORE",5);
    r->stage=(uint8_t)(rnd()%5);r->age=(uint8_t)rnd();r->asp=(uint8_t)(rnd()%6);r->ltw=(uint8_t)(rnd()%4);
    for(int i=0;i<5;i++)r->traits[i]=(uint8_t)(rnd()%11);
    for(int i=0;i<LT_LOOK_N;i++)r->look[i]=(uint8_t)(rnd()%lt_limits[i]);
    r->present=(uint8_t)mask;
    if(mask&LT_NEEDS){r->need_mask=(uint8_t)(1+rnd()%255);for(int i=0;i<8;i++)if(r->need_mask&(1u<<i))r->needs[i]=(uint8_t)(rnd()%101);}
    if(mask&LT_SKILLS){for(int i=0;i<8;i++)r->skills[i]=(uint16_t)(rnd()%251);r->skills[8]=(uint16_t)(rnd()%10000);}
    if(mask&LT_STATS)for(int i=0;i<18;i++)r->stats[i]=(uint32_t)rnd()<<8|rnd()%256;
    if(mask&LT_EFFECTS){
        r->aspiration_points=(uint16_t)(rnd()%10000);r->meter=(uint16_t)(rnd()%1001);r->dna=(uint16_t)(rnd()%10000);r->unlocks=(uint16_t)rnd();
        r->flags=(uint8_t)(rnd()%8);r->job=(uint8_t)(rnd()%9);r->rank=(uint8_t)(rnd()%6);r->branch=(uint8_t)(rnd()%2);r->unemployed=(uint8_t)(rnd()%2);
        for(int i=0;i<5;i++)r->ability[i]=(uint8_t)(rnd()%11);
    }
}
static void reseal(uint8_t*b,int n){lt_put16(b+4,(uint16_t)n);lt_put32(b+n-4,lt_crc(b,(size_t)n-4));}
static void unchanged_bad(uint8_t*b,int n,LtRecord*out){
    LtRecord before=*out;
    assert(!lt_decode(b,(size_t)n,out));assert(!memcmp(&before,out,sizeof before));
}
static void pagecheck(char*c){unsigned sum=lt_crc((const uint8_t*)c,48)&1023u;c[48]=lt_alphabet[sum>>5];c[49]=lt_alphabet[sum&31];}
static void shares(void){
    static const char*const codes[3]={"APMCLRYJVGS38NYFRVKRJJ3K9RNCVCWTGC8WDUFCEY6TQJ5HL5CM4YLCWK467HJPMZVZ45SE","BBSHWQ5GNR27UZBT7L7FWQTUWJUDT4HFBSWB8G938A2NWBNXWV26LLV78YBX6WF2JJZVZ45W7","CENYKAWXK2YA8VHG7UR2QLP8MDW4M9E6B2R5AEN5JQVQU4FAZNF4R6G27NTNQSVGPPZSB2U6X"};
    static const uint8_t expected[3][108]={
        {4,17,13,12,0,14,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7,8,7,6,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4,3,3,9,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,8,7,6,0},
        {4,17,13,12,0,14,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7,8,7,6,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4,3,3,9,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,8,7,6,2},
        {4,17,15,12,0,14,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7,9,8,6,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,5,4,4,9,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,8,7,6,2}
    };
    for(int i=0;i<3;i++){
        LtRecord r;assert(lt_read_share(codes[i],&r));assert(r.stage==3&&r.asp==2&&r.ltw==1&&!r.present);
        assert(!memcmp(r.look,expected[i],108));
        const uint8_t tr[]={5,8,6,3,3};assert(!memcmp(r.traits,tr,5));
        char spaced[256];int n=0;for(int j=0;codes[i][j];j++){spaced[n++]=(char)(codes[i][j]>='A'&&codes[i][j]<='Z'?codes[i][j]+32:codes[i][j]);if(j%4==3)spaced[n++]='-';}spaced[n]=0;
        assert(lt_read_share(spaced,&r)&&!memcmp(r.look,expected[i],108));
        assert(!lt_read_share("D1234",&r));
    }
}
int main(void){
    assert(lt_crc((const uint8_t*)"123456789",9)==0xcbf43926u);
    unsigned packets=0,pages=0,corruptions=0;
    for(unsigned mask=0;mask<16;mask++)for(int trial=0;trial<128;trial++){
        LtRecord r,q;sample(&r,mask);uint8_t b[LT_MAX],c[LT_MAX];int n=lt_encode(&r,b,sizeof b);assert(n>0&&n<=LT_MAX);
        assert(!lt_encode(&r,c,(size_t)n-1));assert(lt_decode(b,(size_t)n,&q));assert(lt_encode(&q,c,sizeof c)==n&&!memcmp(b,c,(size_t)n));
        LtPages set={0};int total=lt_page_count((size_t)n);
        for(int i=total-1;i>=0;i--){
            char page[51],spaced[75];assert(lt_page(b,(size_t)n,i,page));
            int j=0;for(int k=0;k<50;k++){spaced[j++]=(char)(page[k]>='A'&&page[k]<='Z'?page[k]+32:page[k]);if(k%4==3)spaced[j++]=' ';}spaced[j]=0;
            assert(lt_page_add(&set,spaced));assert(lt_page_add(&set,page));pages++;
            if(i)assert(!lt_complete(&set,&q));
        }
        assert(lt_complete(&set,&q));assert(lt_encode(&q,c,sizeof c)==n&&!memcmp(b,c,(size_t)n));
        /* CRC failures do not replace a previously decoded record. */
        for(int i=0;i<n;i++){b[i]^=1;unchanged_bad(b,n,&q);b[i]^=1;corruptions++;}
        packets++;
    }
    LtRecord r,q;sample(&r,0);uint8_t b[LT_MAX],c[LT_MAX];int n=lt_encode(&r,b,sizeof b);assert(n==115);
    assert(lt_decode(b,(size_t)n,&q));
    memcpy(c,b,(size_t)n);c[2]=2;reseal(c,n);unchanged_bad(c,n,&q);
    memcpy(c,b,(size_t)n);c[7]=255;reseal(c,n);unchanged_bad(c,n,&q);
    memcpy(c,b,(size_t)n);c[32]=5;reseal(c,n);unchanged_bad(c,n,&q); /* invalid stage */
    memcpy(c,b,(size_t)n);c[110]|=128;reseal(c,n);unchanged_bad(c,n,&q); /* noncanonical packed tail */
    memcpy(c,b,(size_t)n);c[n-4]=127;c[n-3]=1;c[n-2]=42;reseal(c,n+3);unchanged_bad(c,n+3,&q);
    c[n-4]=128;reseal(c,n+3);assert(lt_decode(c,(size_t)n+3,&q));
    memcpy(c,b,(size_t)n);memcpy(c+n-4,b+6,35);reseal(c,n+35);unchanged_bad(c,n+35,&q);
    for(int k=0;k<n;k++)unchanged_bad(b,k,&q);
    char page[51],other[51];LtPages set={0};assert(lt_page(b,(size_t)n,0,page));assert(lt_page_add(&set,page));
    LtPages before=set;strcpy(other,page);other[10]=lt_alphabet[(lt_digit(other[10])+1)&31];pagecheck(other);
    assert(!lt_page_add(&set,other)&&!memcmp(&set,&before,sizeof set)); /* conflicting duplicate */
    strcpy(other,page);other[3]=lt_alphabet[(lt_digit(other[3])+1)&31];pagecheck(other);
    assert(!lt_page_add(&set,other)&&!memcmp(&set,&before,sizeof set)); /* mixed group */
    strcpy(other,page);other[47]=lt_alphabet[lt_digit(other[47])|1];pagecheck(other);
    assert(!lt_page_add(&set,other)&&!memcmp(&set,&before,sizeof set)); /* bad padding */
    strcpy(other,page);other[49]=lt_alphabet[(lt_digit(other[49])+1)&31];
    assert(!lt_page_add(&set,other)&&!memcmp(&set,&before,sizeof set));
    shares();
    const unsigned at[]={0,5,15,30,55,90},sk[]={0,12,35,70,120,200};
    for(int k=0;k<6;k++){assert(lt_skill_convert(at[k],0)==(unsigned)k*800);assert(lt_skill_convert(sk[k],1)==(unsigned)k*800);}
    for(int k=0;k<10000;k++)for(int s=0;s<2;s++)assert(lt_skill_convert((unsigned)k,s)<=lt_skill_convert((unsigned)k+1,s)&&lt_skill_convert((unsigned)k,s)<=4000);
    printf("%u packet round trips, %u page round trips, %u CRC mutation checks; legacy A/B/C, malformed tags, duplicates and skill calibration passed\n",packets,pages,corruptions);
    return 0;
}
