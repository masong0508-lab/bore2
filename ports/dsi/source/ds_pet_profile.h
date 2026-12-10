#ifndef BORE_DS_PET_PROFILE_H
#define BORE_DS_PET_PROFILE_H
#include <string.h>
/* Member identity is independent of the dog AI's transient path and position.
 * Earlier lives that own a dog and predate this extension still have Rex. */
typedef struct { char name[10]; unsigned char coat, ears, size; } DsPet;
enum { PET_CHOICES=6, PET_SAVE_BYTES=16 };
static const DsPet pet_roster[PET_CHOICES]={
    {"Rex",0,0,1}, {"Penny",1,1,0}, {"Cloud",2,2,2},
    {"Pepper",3,0,0}, {"Biscuit",4,1,2}, {"Domino",5,2,1}
};
static int pet_name_ok(const char *name) {
    if(!name[0])return 0;
    for(int i=0;i<10;i++){
        unsigned char c=(unsigned char)name[i];
        if(!c)return 1;
        if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c==39))return 0;
    }
    return 0;
}
static int pet_valid(const DsPet *p) {
    return p->coat<6&&p->ears<3&&p->size<3&&pet_name_ok(p->name);
}
static int pet_pack(const DsPet *p,unsigned char *out,int cap) {
    if(cap<PET_SAVE_BYTES||!pet_valid(p))return 0;
    memset(out,0,PET_SAVE_BYTES);
    out[0]='D';out[1]='1';out[2]=12;
    memcpy(out+4,p->name,strlen(p->name));
    out[13]=p->coat;out[14]=p->ears;out[15]=p->size;
    return PET_SAVE_BYTES;
}
static DsPet pet_read(const unsigned char *in,int len) {
    DsPet p={{0},0,0,1};
    if(len<PET_SAVE_BYTES||in[0]!='D'||in[1]!='1'||in[2]!=12||in[3])return pet_roster[0];
    memcpy(p.name,in+4,9);p.coat=in[13];p.ears=in[14];p.size=in[15];
    return pet_valid(&p)?p:pet_roster[0];
}
#endif
