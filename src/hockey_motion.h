// Shared air-hockey collision geometry, in sixteenths of a screen pixel.
#pragma once
enum { HOCKEY_LEFT=12*16, HOCKEY_RIGHT=228*16, HOCKEY_TOP=26*16, HOCKEY_BOTTOM=150*16,
       HOCKEY_RADIUS=15*16, HOCKEY_SUBSTEPS=4, HOCKEY_MAX_SPEED=220 };
enum { HOCKEY_WALL=1, HOCKEY_HIT0=2, HOCKEY_HIT1=4, HOCKEY_GOAL0=8, HOCKEY_GOAL1=16 };
typedef struct { int x,y,vx,vy; } HockeyPuck;
typedef struct { int x,y,dx,dy; } HockeyMallet; // Final pixel center and this tick's movement.
static inline int hockey_abs(int v){return v<0?-v:v;}
static inline int hockey_sqrt(unsigned n){
    unsigned bit=1u<<30,r=0;
    while(bit>n)bit>>=2;
    while(bit){if(n>=r+bit){n-=r+bit;r=(r>>1)+bit;}else r>>=1;bit>>=2;}
    return (int)r;
}
static inline void hockey_cap(HockeyPuck *p){
    int speed=hockey_abs(p->vx)+hockey_abs(p->vy);
    if(speed>HOCKEY_MAX_SPEED){p->vx=p->vx*HOCKEY_MAX_SPEED/speed;p->vy=p->vy*HOCKEY_MAX_SPEED/speed;}
}
static inline int hockey_mouth(int y){return y>62*16&&y<112*16;}
static inline int hockey_walls(HockeyPuck *p){
    int hit=0;
    if(p->y<HOCKEY_TOP){p->y=HOCKEY_TOP;p->vy=hockey_abs(p->vy);hit=HOCKEY_WALL;}
    if(p->y>HOCKEY_BOTTOM){p->y=HOCKEY_BOTTOM;p->vy=-hockey_abs(p->vy);hit=HOCKEY_WALL;}
    if(!hockey_mouth(p->y)){
        if(p->x<HOCKEY_LEFT){p->x=HOCKEY_LEFT;p->vx=hockey_abs(p->vx);hit=HOCKEY_WALL;}
        if(p->x>HOCKEY_RIGHT){p->x=HOCKEY_RIGHT;p->vx=-hockey_abs(p->vx);hit=HOCKEY_WALL;}
    }
    return hit;
}
static inline int hockey_goal(const HockeyPuck *p){
    if(!hockey_mouth(p->y))return 0;
    return p->x<3*16?HOCKEY_GOAL1:p->x>237*16?HOCKEY_GOAL0:0;
}
static inline int hockey_contact(HockeyPuck *p,const HockeyMallet *m,int side,int sub){
    int x=m->x*16-m->dx*16*(HOCKEY_SUBSTEPS-sub)/HOCKEY_SUBSTEPS;
    int y=m->y*16-m->dy*16*(HOCKEY_SUBSTEPS-sub)/HOCKEY_SUBSTEPS;
    int dx=p->x-x,dy=p->y-y;
    if(hockey_abs(dx)>=HOCKEY_RADIUS||hockey_abs(dy)>=HOCKEY_RADIUS)return 0;
    int d2=dx*dx+dy*dy;
    if(d2>=HOCKEY_RADIUS*HOCKEY_RADIUS)return 0;
    int rvx=p->vx-m->dx*16,rvy=p->vy-m->dy*16;
    if(!d2){
        // A coincident center has no radial normal. Use the incoming relative
        // direction, or the direction toward the opposite half when at rest.
        dx=-rvx;dy=-rvy;if(!dx&&!dy)dx=side?-16:16;
        d2=dx*dx+dy*dy;
    }
    int d=hockey_sqrt((unsigned)d2);if(d<1)d=1;
    // Push just outside the circle. A receding overlap is corrected without
    // a fresh kick, sound, or combo award.
    p->x=x+dx*(HOCKEY_RADIUS+2)/d;
    p->y=y+dy*(HOCKEY_RADIUS+2)/d;
    if(rvx*dx+rvy*dy>=0)return 0;
    int speed=hockey_sqrt((unsigned)(m->dx*m->dx+m->dy*m->dy));
    int kick=speed*2+3;if(kick<6)kick=6;
    p->vx=dx*kick*16/d;p->vy=dy*kick*16/d;hockey_cap(p);
    return side?HOCKEY_HIT1:HOCKEY_HIT0;
}
// Four short advances avoid tunneling when both puck and mallet are moving.
// Return contact/goal events once per tick; goal terminates the remaining steps.
static inline int hockey_advance(HockeyPuck *p,const HockeyMallet m[2]){
    int events=0,rx=0,ry=0;hockey_cap(p);
    for(int sub=1;sub<=HOCKEY_SUBSTEPS;sub++){
        rx+=p->vx;ry+=p->vy;
        int dx=rx/HOCKEY_SUBSTEPS,dy=ry/HOCKEY_SUBSTEPS;
        rx-=dx*HOCKEY_SUBSTEPS;ry-=dy*HOCKEY_SUBSTEPS;
        p->x+=dx;p->y+=dy;
        events|=hockey_walls(p);
        int goal=hockey_goal(p);if(goal)return events|goal;
        for(int side=0;side<2;side++)events|=hockey_contact(p,&m[side],side,sub);
        events|=hockey_walls(p);
        goal=hockey_goal(p);if(goal)return events|goal;
    }
    p->vx-=p->vx/128;p->vy-=p->vy/128;
    return events;
}
