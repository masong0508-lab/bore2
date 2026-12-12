/* Shared nine-ball Skee-Bore rules. Coordinates are cabinet pixels. */
#pragma once
#define SKEE_RINGS 11
#define SKEE_FLIGHT_TICKS 22
#define SKEE_SETTLE_TICKS 21
#define SKEE_RELEASE_Y 135
enum { SKEE_AIM, SKEE_FLIGHT, SKEE_SETTLE, SKEE_DONE };
enum { SKEE_NONE, SKEE_RELEASED, SKEE_SCORED, SKEE_COMPLETE };
static const short skee_rings[SKEE_RINGS][4] = {
    {120,26,8,50},{80,38,8,40},{160,38,8,40},{38,24,7,100},{202,24,7,100},
    {100,58,9,30},{140,58,9,30},{120,74,10,20},{62,84,11,10},{178,84,11,10},{120,94,11,10}
};
typedef struct { int ring,points; } SkeeScore;
typedef struct {
    int aim,power,dir,phase,tick,balls,from,x,y,landingX,landingY,ring,points,hot,bonus;
} SkeeRound;
static inline int skee_clamp(int v,int lo,int hi){return v<lo?lo:v>hi?hi:v;}
static inline int skee_sqrt(unsigned n){
    unsigned bit=1u<<30,r=0;
    while(bit>n)bit>>=2;
    while(bit){if(n>=r+bit){n-=r+bit;r=(r>>1)+bit;}else r>>=1;bit>>=2;}
    return (int)r;
}
static inline int skee_landing_y(int power){return 106-skee_clamp(power,0,100)*78/100;}
static inline SkeeScore skee_score(int x,int y){
    int best=-1,bd=10;
    for(int i=0;i<SKEE_RINGS;i++){
        int dx=x-skee_rings[i][0],dy=y-skee_rings[i][1];
        int limit=skee_rings[i][2]+bd;
        // floor(sqrt(d2)) - radius must be strictly less than bd.
        // Reject distant rings and equal-score ties without a square root.
        if(limit<=0||dx<=-limit||dx>=limit||dy<=-limit||dy>=limit)continue;
        int d2=dx*dx+dy*dy;
        if(d2>=limit*limit)continue;
        bd=skee_sqrt((unsigned)d2)-skee_rings[i][2];best=i;
    }
    if(best<0)return (SkeeScore){-1,0};
    return (SkeeScore){best,bd<=2?skee_rings[best][3]:skee_rings[best][3]/2};
}
static inline void skee_begin(SkeeRound *s){
    *s=(SkeeRound){.aim=120,.dir=1,.balls=9,.x=120,.y=SKEE_RELEASE_Y,.ring=-1};
}
/* The visible preview is the actual landing; no hidden random correction. */
static inline int skee_step(SkeeRound *s,int left,int right,int held){
    if(s->phase==SKEE_DONE)return SKEE_COMPLETE;
    if(s->phase==SKEE_AIM){
        // A release commits the last visible aim/power, even if the
        // directional button is still down on the release frame.
        if(held||s->power==0)s->aim=skee_clamp(s->aim+3*((right!=0)-(left!=0)),20,220);
        if(held){
            s->power+=s->dir*4;
            if(s->power>=100){s->power=100;s->dir=-1;}
            if(s->power<=0){s->power=0;s->dir=1;}
        }else if(s->power>0){
            s->from=s->x=s->landingX=s->aim;s->y=SKEE_RELEASE_Y;
            s->landingY=skee_landing_y(s->power);
            s->phase=SKEE_FLIGHT;s->tick=0;s->balls--;s->power=0;s->dir=1;
            s->ring=-1;s->points=s->bonus=0;return SKEE_RELEASED;
        }
    }else if(s->phase==SKEE_FLIGHT){
        int t=++s->tick,T=SKEE_FLIGHT_TICKS;
        s->x=s->from+(s->landingX-s->from)*t/T;
        s->y=SKEE_RELEASE_Y+(s->landingY-SKEE_RELEASE_Y)*t/T-t*(T-t)/5;
        if(t>=T){
            SkeeScore score=skee_score(s->landingX,s->landingY);
            s->ring=score.ring;s->points=score.points;
            if(s->points>=40){if(++s->hot==3){s->bonus=50;s->hot=0;}}
            else s->hot=0;
            s->phase=SKEE_SETTLE;s->tick=0;return SKEE_SCORED;
        }
    }else if(++s->tick>=SKEE_SETTLE_TICKS){
        s->phase=s->balls>0?SKEE_AIM:SKEE_DONE;
        if(s->phase==SKEE_DONE)return SKEE_COMPLETE;
    }
    return SKEE_NONE;
}
