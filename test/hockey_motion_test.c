#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include "../src/hockey_motion.h"
static uint32_t rng=123456789u;
static unsigned rnd(unsigned n){rng=rng*1664525u+1013904223u;return (rng>>8)%n;}
int main(void){
    HockeyMallet m[2]={{28,87,0,0},{212,87,0,0}};
    HockeyPuck p={28*16,87*16,-160,0};
    assert(hockey_contact(&p,&m[0],0,4)==HOCKEY_HIT0&&p.vx>0&&p.x>28*16);
    p=(HockeyPuck){28*16,87*16,0,0};hockey_contact(&p,&m[0],0,4);assert(p.x>28*16);
    p=(HockeyPuck){(28+14)*16,87*16,120,0};assert(!hockey_contact(&p,&m[0],0,4)&&p.vx==120&&p.x>=(28+15)*16);
    // Opponent travels across the puck: the two centers cross within one tick.
    m[0]=(HockeyMallet){75,87,5,0};p=(HockeyPuck){(70+16)*16,87*16,-220,0};
    assert(hockey_advance(&p,m)&HOCKEY_HIT0);assert(p.vx>0);
    m[0]=(HockeyMallet){28,87,0,0};
    for(int y=26;y<=150;y++){
        p=(HockeyPuck){235*16,y*16,220,0};int e=hockey_advance(&p,m);
        if(y>62&&y<112)assert((e&HOCKEY_GOAL0)&&!(e&HOCKEY_GOAL1));
        else assert(!(e&(HOCKEY_GOAL0|HOCKEY_GOAL1))&&p.x<=HOCKEY_RIGHT&&p.vx<=0);
        p=(HockeyPuck){5*16,y*16,-220,0};e=hockey_advance(&p,m);
        if(y>62&&y<112)assert((e&HOCKEY_GOAL1)&&!(e&HOCKEY_GOAL0));
        else assert(!(e&(HOCKEY_GOAL0|HOCKEY_GOAL1))&&p.x>=HOCKEY_LEFT&&p.vx>=0);
    }
    unsigned count=0,hits=0,goals=0;
    for(int trial=0;trial<256;trial++){
        p=(HockeyPuck){120*16,87*16,(int)rnd(441)-220,(int)rnd(441)-220};
        m[0]=(HockeyMallet){28,87,0,0};m[1]=(HockeyMallet){212,87,0,0};
        for(int t=0;t<512;t++){
            for(int s=0;s<2;s++){
                int ox=m[s].x,oy=m[s].y;int lo=s?128:14,hi=s?226:112;
                m[s].x+=(int)rnd(11)-5;m[s].y+=(int)rnd(11)-5;
                if(m[s].x<lo)m[s].x=lo;
                if(m[s].x>hi)m[s].x=hi;
                if(m[s].y<28)m[s].y=28;
                if(m[s].y>148)m[s].y=148;
                m[s].dx=m[s].x-ox;m[s].dy=m[s].y-oy;
            }
            int e=hockey_advance(&p,m);count++;
            assert(p.y>=HOCKEY_TOP&&p.y<=HOCKEY_BOTTOM);
            assert(hockey_abs(p.vx)+hockey_abs(p.vy)<=HOCKEY_MAX_SPEED);
            if(e&(HOCKEY_HIT0|HOCKEY_HIT1))hits++;
            if(e&(HOCKEY_GOAL0|HOCKEY_GOAL1)){
                assert(hockey_mouth(p.y)&&hockey_goal(&p)==(e&(HOCKEY_GOAL0|HOCKEY_GOAL1)));
                assert((e&(HOCKEY_GOAL0|HOCKEY_GOAL1))!=(HOCKEY_GOAL0|HOCKEY_GOAL1));
                goals++;p=(HockeyPuck){120*16,87*16,rnd(2)?40:-40,8};
            }else{
                assert(!hockey_goal(&p));
                if(!hockey_mouth(p.y))assert(p.x>=HOCKEY_LEFT&&p.x<=HOCKEY_RIGHT);
            }
        }
    }
    assert(hits>100&&goals>0);
    printf("Air Hockey: %u simulated ticks, %u hit ticks, %u goals; direct overlap and goal boundaries PASS\n",count,hits,goals);
    return 0;
}
