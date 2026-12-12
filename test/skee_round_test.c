#include <assert.h>
#include <stdio.h>
#include "../src/skee_round.h"
static SkeeScore reference(int x,int y){
    int best=-1,bd=999;
    for(int i=0;i<SKEE_RINGS;i++){
        int dx=x-skee_rings[i][0],dy=y-skee_rings[i][1],r=0;
        while((r+1)*(r+1)<=dx*dx+dy*dy)r++;
        int d=r-skee_rings[i][2];if(d<bd){bd=d;best=i;}
    }
    return bd>9?(SkeeScore){-1,0}:(SkeeScore){best,bd<=2?skee_rings[best][3]:skee_rings[best][3]/2};
}
static int shoot(SkeeRound *s,int x,int power){
    assert(s->phase==SKEE_AIM&&power>0&&power<=100&&power%4==0);
    while(s->aim!=x){int d=x-s->aim;assert(d%3==0);assert(!skee_step(s,d<0,d>0,0));}
    for(int j=0;j<power/4;j++)assert(!skee_step(s,0,0,1));
    SkeeScore preview=skee_score(x,skee_landing_y(s->power));
    int balls=s->balls;assert(skee_step(s,0,0,0)==SKEE_RELEASED);
    assert(s->balls==balls-1&&s->x==x&&s->y==SKEE_RELEASE_Y);
    for(int t=1;t<=SKEE_FLIGHT_TICKS;t++){
        int e=skee_step(s,1,0,1);assert(e==(t==SKEE_FLIGHT_TICKS?SKEE_SCORED:SKEE_NONE));
        assert(s->aim==x&&s->landingX==x&&s->balls==balls-1);
    }
    assert(s->x==s->landingX&&s->y==s->landingY&&s->ring==preview.ring&&s->points==preview.points);
    int score=s->points+s->bonus;
    for(int t=1;t<=SKEE_SETTLE_TICKS;t++){
        int e=skee_step(s,1,1,1);assert(e==(!s->balls&&t==SKEE_SETTLE_TICKS?SKEE_COMPLETE:SKEE_NONE));
    }
    return score;
}
int main(void){
    unsigned cases=0,reachable=0,release_cases=0;
    for(int x=0;x<240;x++)for(int y=0;y<160;y++){
        SkeeScore a=skee_score(x,y),b=reference(x,y);
        assert(a.ring==b.ring&&a.points==b.points);cases++;
    }
    /* All eleven full-value rings must be reachable by actual 3px/4% input. */
    for(int x=24;x<=216;x+=3)for(int p=4;p<=100;p+=4){
        SkeeScore score=skee_score(x,skee_landing_y(p));
        if(score.ring>=0&&score.points==skee_rings[score.ring][3])reachable|=1u<<score.ring;
    }
    assert(reachable==(1u<<SKEE_RINGS)-1);
    SkeeRound s;skee_begin(&s);
    int sum=0;
    for(int j=0;j<9;j++)sum+=shoot(&s,39,100);
    assert(sum==1050&&s.balls==0&&s.phase==SKEE_DONE);
    for(int j=0;j<100;j++)assert(skee_step(&s,0,1,1)==SKEE_COMPLETE&&s.balls==0);
    skee_begin(&s);for(int j=0;j<50;j++)skee_step(&s,0,0,1);
    assert(!s.power&&s.dir==1&&s.balls==9&&skee_step(&s,0,0,0)==SKEE_NONE);
    for(int x=24;x<=216;x+=3)for(int power=4;power<=100;power+=4){
        skee_begin(&s);int score=shoot(&s,x,power);
        assert(score==reference(x,skee_landing_y(power)).points&&s.phase==SKEE_AIM);
    }
    for(int x=20;x<=220;x++)for(int p=4;p<=100;p+=4)for(int d=-1;d<=1;d++){
        skee_begin(&s);s.aim=x;s.power=p;
        SkeeScore preview=skee_score(x,skee_landing_y(p));
        assert(skee_step(&s,d<0,d>0,0)==SKEE_RELEASED);
        assert(s.aim==x&&s.landingX==x&&s.landingY==skee_landing_y(p));
        for(int t=0;t<SKEE_FLIGHT_TICKS;t++)skee_step(&s,d<0,d>0,0);
        assert(s.ring==preview.ring&&s.points==preview.points);release_cases++;
    }
    printf("Skee-Bore: %u exact score cases, all %d rings reachable, 1625 input-driven shots, %u release cases and full nine-ball streak PASS\n",cases,SKEE_RINGS,release_cases);
    return 0;
}
