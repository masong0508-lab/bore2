// Deterministic 30 Hz Hoops geometry, shared by PS1, Dreamcast and DS.
#pragma once
#define HOOPS_FLIGHT 24
#define HOOPS_END 1350
#define HOOPS_RELEASE_Y 114
#define HOOPS_RIM_Y 52
static inline int hoops_abs(int v){return v<0?-v:v;}
static inline int hoops_center(int tick){
    if(tick<=240)return 120;
    int a=(tick-240)/12;if(a>60)a=60;
    int phase=(tick%80)*3;
    return 120+(phase<120?phase-60:180-phase)*a/60;
}
static inline int hoops_ideal(int x,int goal){
    int ideal=22+hoops_abs(x-goal)*60/100;
    return ideal>94?94:ideal;
}
static inline int hoops_half(int x,int goal,int level){
    int half=14-level*2-hoops_abs(x-goal)/20;
    return half<5?5:half;
}
static inline int hoops_flight_x(int from,int to,int tick){
    return from+(to-from)*tick/HOOPS_FLIGHT;
}
static inline int hoops_flight_y(int tick){
    return HOOPS_RELEASE_Y+(HOOPS_RIM_Y-HOOPS_RELEASE_Y)*tick/HOOPS_FLIGHT
        -tick*(HOOPS_FLIGHT-tick)/3;
}
static inline int hoops_fall_x(int end,int result,int offset,int tick){
    return end+(result>=2?0:(offset<0?-1:1)*tick*2);
}
static inline int hoops_fall_y(int result,int tick){
    return HOOPS_RIM_Y+(result>=2?tick*3:result==1?tick*tick/5-tick*3:tick*4);
}
