/* Native equivalents of the mobile contextual speech and activity poses.
 * No floating point, heap allocations, saved bytes, or extra geometry. */
#pragma once
enum { BC_UNKNOWN, BC_HOME, BC_WORK, BC_SCHOOL, BC_OUT, BC_SLEEP, BC_TRAVEL, BC_EAT, BC_WASH, BC_REST, BC_VISIT, BC_N };
enum { BT_IDLE, BT_EAT, BT_COOK, BT_WORK, BT_READ, BT_WASH, BT_TALK, BT_EXERCISE, BT_GAME, BT_CRAFT, BT_RELAX, BT_N };

/* Text always has static lifetime: the PS1's speech bubbles keep pointers.
 * Scheduled work/school replies describe the day, not an invented job or location. */
static inline const char *bore_context_line(int activity, int tone, int affinity, int ask_day, unsigned variant) {
    int v = (int)(variant & 1u);
    if (!ask_day && (activity == BC_HOME || activity == BC_OUT || activity == BC_UNKNOWN)) {
        // Relationship history takes precedence over generic temperament.
        if (affinity < 0) return affinity <= -30 ? "I NEED A LITTLE SPACE" : "LET'S START OVER";
        if (affinity >= 50) return v ? "NICE TO SEE AN OLD FRIEND" : "GOOD TO SEE YOU AGAIN!";
        if (affinity >= 15) return tone == 1 ? "OH. HELLO AGAIN" : v ? "NICE RUNNING INTO YOU AGAIN" : "HOW HAVE YOU BEEN?";
        if (tone == 1) return v ? "OH. HELLO THEN" : "HELLO. WHAT IS IT?";
        if (tone == 3) return v ? "OH, HI THERE" : "HELLO. NICE TO MEET YOU";
        return tone == 2 ? "HOW LOVELY TO SEE YOU" : v ? "HI! HOW ARE THINGS?" : "HELLO! NICE TO MEET YOU";
    }
    switch (activity) {
    case BC_HOME: return v ? "A QUIET DAY AT HOME" : "TAKING IT EASY AT HOME";
    case BC_WORK: return v ? "WORK KEEPS ME BUSY" : "GOT WORK ON MY MIND TODAY";
    case BC_SCHOOL: return v ? "SCHOOL HAS BEEN KEEPING ME BUSY" : "IT'S A SCHOOL DAY";
    case BC_OUT: return v ? "ENJOYING SOME TIME OUT" : "GOOD TO GET OUT FOR A WHILE";
    case BC_SLEEP: return v ? "I COULD USE SOME SLEEP" : "IT'S PAST MY BEDTIME";
    case BC_TRAVEL: return v ? "I'M ON MY WAY SOMEWHERE" : "JUST ON MY WAY";
    case BC_EAT: return v ? "LET ME FINISH MY MEAL" : "HAVING A LITTLE MEAL";
    case BC_WASH: return v ? "JUST WASHING UP" : "GETTING CLEANED UP";
    case BC_REST: return v ? "I NEEDED A REST" : "TAKING A LITTLE REST";
    case BC_VISIT: return v ? "CATCHING UP WITH A NEIGHBOR" : "I'M MAKING A VISIT";
    default: return v ? "TAKING THINGS AS THEY COME" : "I'M DOING ALL RIGHT";
    }
}

/* Ambient encounters use stable identity pairs rather than the global
 * gameplay RNG. No relationship rewards or persistent state are changed. */
static inline unsigned bore_encounter_hash(unsigned a,unsigned b,unsigned slot){
    if(a>b){unsigned q=a;a=b;b=q;}
    unsigned h=a*0x9e3779b9u+b*0x85ebca6bu+slot*0xc2b2ae35u;
    h^=h>>16;h*=0x7feb352du;h^=h>>15;
    return h;
}
/* A stable compatibility preference, not fabricated interaction history.
 * Callers supply a small distance band in their own coordinate system. */
static inline int bore_encounter_rank(unsigned a,unsigned b,int ta,int tb,int distance){
    return (int)(bore_encounter_hash(a,b,0)&15u)*8+(ta==tb?12:0)-4*distance;
}
static inline int bore_encounter_pause(unsigned a,unsigned b,unsigned slot,int quiet){
    if(a==b)return 0;
    unsigned h=bore_encounter_hash(a,b,slot);
    if((h&7u)>=(quiet?1u:4u))return 0;
    return 60+(int)((h>>8)%61u);
}
/* Four exact identity pairs, never recycled actor slots.
 * A cooldown avoids repeated greetings; a remembered pair is preferred. */
#define BORE_PEER_SLOTS 4
typedef struct { unsigned a,b,stamp; } BorePeerMeeting;
// Upper two bits of stamp hold the number of meetings (saturated at 3).
// The frame scheduler's slot uses at most 27 bits, so this costs no RAM.
#define BORE_PEER_TIME_MASK 0x3fffffffu
static inline unsigned bore_peer_age(unsigned stamp,unsigned slot){
    return (slot+1u-stamp)&BORE_PEER_TIME_MASK;
}
// A conversation may refer to an existing acquaintance even during the
// cooldown. Reading this relationship never schedules a second encounter.
static inline int bore_peer_bond(const BorePeerMeeting *m,unsigned a,unsigned b){
    if(a>b){unsigned q=a;a=b;b=q;}
    for(int i=0;i<BORE_PEER_SLOTS;i++)
        if(m[i].a==a&&m[i].b==b)return (int)(m[i].stamp>>30);
    return 0;
}
static inline int bore_peer_recent(const BorePeerMeeting *m,unsigned a,unsigned b,unsigned slot){
    if(a>b){unsigned q=a;a=b;b=q;}
    int familiar=0;
    for(int i=0;i<BORE_PEER_SLOTS;i++)if(m[i].stamp){
        unsigned age=bore_peer_age(m[i].stamp,slot);
        if(m[i].a==a&&m[i].b==b){
            if(age<8u)return -1;
            familiar=(int)(m[i].stamp>>30);
        }
        // A resident needs a short break after ANY encounter, even when
        // a different potential partner is nearby. Same pair rests longer.
        if(age<4u&&(m[i].a==a||m[i].a==b||m[i].b==a||m[i].b==b))return -1;
    }
    return familiar;
}
static inline int bore_peer_met(BorePeerMeeting *m,unsigned a,unsigned b,unsigned slot){
    if(a==b)return 0;
    if(a>b){unsigned q=a;a=b;b=q;}
    int best=-1;unsigned meetings=1,highest=0;
    for(int i=0;i<BORE_PEER_SLOTS;i++){
        if(!m[i].stamp){best=i;highest=~0u;continue;}
        unsigned age=bore_peer_age(m[i].stamp,slot),prior=m[i].stamp>>30;
        if(m[i].a==a&&m[i].b==b){
            if(age<8u)return 0;
            meetings=prior<3u?prior+1u:3u;
            best=i;break;
        }
        // Keep active cooldowns intact. Each reunion offsets 16 slots of
        // age, up to the save format's age limit. Old bonds can still fade.
        if(age<8u)continue;
        unsigned score=(age>63u?63u:age)+(3u-prior)*16u;
        if(score>highest){best=i;highest=score;}
    }
    if(best<0)return 0;
    m[best]=(BorePeerMeeting){a,b,(meetings<<30)|((slot+1u)&BORE_PEER_TIME_MASK)};
    return 1;
}
// Community outings use the same identities and cooldown as street
// encounters. The second guest never earns a player relationship award.
enum { BORE_PEER_NONE, BORE_PEER_INTRODUCED, BORE_PEER_REUNION };
static inline int bore_peer_outing(BorePeerMeeting *m,unsigned a,unsigned b,unsigned slot){
    if(a==b)return BORE_PEER_NONE;
    int known=bore_peer_recent(m,a,b,slot);
    if(known<0)return BORE_PEER_NONE;
    if(!bore_peer_met(m,a,b,slot))return BORE_PEER_NONE;
    return known?BORE_PEER_REUNION:BORE_PEER_INTRODUCED;
}
/* Fixed, endian-independent record. Cooldowns use relative ages rather
 * than the old session's frame clock. A missing or invalid record clears
 * only acquaintance history, never the household or player contacts. */
#define BORE_PEER_SAVE_BYTES (BORE_PEER_SLOTS*9+4)
static inline void bore_peer_pack(const BorePeerMeeting *m,unsigned slot,unsigned char *out){
    out[0]='P';out[1]='E';out[2]=1;out[3]=BORE_PEER_SLOTS;
    for(int i=0;i<BORE_PEER_SLOTS;i++){
        unsigned char *p=out+4+i*9;
        unsigned a=m[i].stamp?m[i].a:0,b=m[i].stamp?m[i].b:0;
        for(int j=0;j<4;j++){p[j]=(unsigned char)(a>>(8*j));p[4+j]=(unsigned char)(b>>(8*j));}
        unsigned age=bore_peer_age(m[i].stamp,slot);
        p[8]=m[i].stamp?(unsigned char)((m[i].stamp>>30)<<6|(age>63u?63u:age)):0;
    }
}
static inline int bore_peer_unpack(BorePeerMeeting *m,unsigned slot,const unsigned char *in,int len){
    for(int i=0;i<BORE_PEER_SLOTS;i++)m[i]=(BorePeerMeeting){0,0,0};
    if(!in||len<BORE_PEER_SAVE_BYTES||in[0]!='P'||in[1]!='E'||in[2]!=1||in[3]!=BORE_PEER_SLOTS)return 0;
    for(int i=0;i<BORE_PEER_SLOTS;i++){
        const unsigned char *p=in+4+i*9;
        unsigned a=0,b=0,k=p[8]>>6;
        for(int j=0;j<4;j++){a|=(unsigned)p[j]<<(8*j);b|=(unsigned)p[4+j]<<(8*j);}
        if(!k){if(a||b||p[8])goto bad;continue;}
        if(a>=b)goto bad;
        for(int j=0;j<i;j++)if(m[j].stamp&&m[j].a==a&&m[j].b==b)goto bad;
        m[i]=(BorePeerMeeting){a,b,(k<<30)|((slot+1u-(p[8]&63u))&BORE_PEER_TIME_MASK)};
    }
    return 1;
bad:
    for(int i=0;i<BORE_PEER_SLOTS;i++)m[i]=(BorePeerMeeting){0,0,0};
    return 0;
}
/* The two renderers share activity and phase, not geometry. Angles are
 * native PS1/DC joint units; handheld lift/reach are model-space units.
 * Two quantized poses per task keep DS cache churn and PS1 sprite cost low. */
typedef struct { int swing, elbow, lift, reach; } BoreArm;
static inline int bore_task_active(int task, int moving, int lying, int skating, int custom) {
    return task > BT_IDLE && task < BT_N && !moving && !lying && !skating && !custom;
}
static inline unsigned bore_task_phase(unsigned clock, unsigned seed) { return ((clock >> 4) + seed) & 1u; }
/* All existing poses fit in six bytes. A table avoids duplicating the
 * arithmetic and switch in the full-body and distant-body renderers. */
static inline BoreArm bore_task_arm(int task, unsigned phase, int side) {
    typedef struct { short swing, elbow; unsigned char lift, reach; } PackedArm;
    static const PackedArm poses[BT_N][2][2] = {
        [BT_IDLE] = {{{0,0,0,0}, {0,0,0,0}}, {{0,0,0,0}, {0,0,0,0}}},
        [BT_EAT] = {{{-260,-500,15,36}, {-420,-500,22,45}}, {{-260,-500,15,36}, {-700,-950,86,115}}},
        [BT_COOK] = {{{-350,-550,25,55}, {-510,-720,47,90}}, {{-510,-720,47,90}, {-350,-550,25,55}}},
        [BT_WORK] = {{{-260,-520,20,35}, {-420,-610,38,75}}, {{-420,-610,38,75}, {-260,-520,20,35}}},
        [BT_READ] = {{{-440,-700,48,65}, {-440,-700,48,65}}, {{-440,-700,53,65}, {-440,-700,53,65}}},
        [BT_WASH] = {{{-320,-460,25,42}, {-320,-660,25,68}}, {{-420,-660,43,68}, {-420,-460,43,42}}},
        [BT_TALK] = {{{-150,-300,6,15}, {-440,-600,25,40}}, {{-150,-300,6,15}, {-700,-800,60,82}}},
        [BT_EXERCISE] = {{{-370,-300,18,28}, {-1150,-760,88,96}}, {{-1150,-760,88,96}, {-370,-300,18,28}}},
        [BT_GAME] = {{{-360,-740,40,70}, {-360,-810,54,70}}, {{-360,-810,54,70}, {-360,-740,40,70}}},
        [BT_CRAFT] = {{{-390,-660,36,63}, {-500,-690,40,80}}, {{-390,-660,36,63}, {-640,-820,58,100}}},
        [BT_RELAX] = {{{-60,-160,4,8}, {-60,-160,4,8}}, {{-60,-160,4,8}, {-60,-160,4,8}}},
    };
    if ((unsigned)task >= BT_N) task = BT_IDLE;
    const PackedArm *a = &poses[task][phase & 1u][side != 0];
    return (BoreArm){a->swing,a->elbow,a->lift,a->reach};
}

/* A shared clock gives household partners alternating turns, even for
 * nonconsecutive slots. Ease the right arm up and down in 64 ticks and
 * rest for the other half. Both native detail levels use this pose. */
enum { CHAT_SOLO=1, CHAT_FIRST=2, CHAT_SECOND=3 };
static inline int bore_chat_gesture(unsigned clock, int role) {
    int t=(clock+(role==CHAT_SECOND ? 64u : 0u))&127u;
    if (t>=64) return 0;
    int u=t<=32?t:64-t;
    return (u*u*(96-2*u))>>10;  // smoothstep 0..32
}
static inline int bore_chat_swing(int gesture) { return -150-17*gesture; }
