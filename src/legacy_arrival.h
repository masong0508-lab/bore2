/* Admission planning is separate from character creation. Use the live
 * family's current floor, its existing UID references, and a vacant floor
 * within four tiles. No world or Sim writes occur while finding a place. */
#ifndef BORE2_LEGACY_ARRIVAL_H
#define BORE2_LEGACY_ARRIVAL_H
#include <stdint.h>
typedef struct { int x,y,lvl; uint8_t uid,par[2],partner; } LegacyResident;
typedef struct { int x,y;uint8_t uid; } LegacyArrival;
static inline int legacy_arrival(const LegacyResident*r,int n,int player,int cap,
    int birth_pending,int width,int height,int uid_start,const uint8_t baby_par[2],
    int (*clear)(int,int,int),LegacyArrival*out){
    if(!r||!out||!clear||n<1||n>cap||player<0||player>=n||
       n+(birth_pending!=0)>=cap||width<1||height<1)return 0;
    int uid=0;
    for(int i=0;i<255;i++){
        int u=((uid_start<1?0:uid_start-1)+i)%255+1,used=0;
        for(int j=0;j<n;j++)if(r[j].uid==u||r[j].par[0]==u||r[j].par[1]==u||r[j].partner==u)used=1;
        if(birth_pending&&baby_par&&(baby_par[0]==u||baby_par[1]==u))used=1;
        if(!used){uid=u;break;}
    }
    if(!uid)return 0;
    int x0=r[player].x,y0=r[player].y,lvl=r[player].lvl;
    if(x0<0||x0>=width||y0<0||y0>=height)return 0;
    for(int d=1;d<=4;d++){
        for(int dy=-d;dy<=d;dy++){
            int dx=d-(dy<0?-dy:dy);
            for(int sign=0;sign<(dx?2:1);sign++){
                int x=x0+(sign?-dx:dx),y=y0+dy;
                if(x<1||y<1||x>=width-1||y>=height-1)continue;
                int busy=0;
                for(int i=0;i<n;i++)if(r[i].lvl==lvl&&r[i].x==x&&r[i].y==y)busy=1;
                if(!busy&&clear(lvl,x,y)){
                    LegacyArrival a={x,y,(uint8_t)uid};*out=a;return 1;
                }
            }
        }
    }
    return 0;
}
#endif
