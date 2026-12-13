/* Host replay of the shared PS1/Dreamcast action lifecycle. */
#include <math.h>
#include <assert.h>
#include "mcard.h"
#include "../src/sim.c"
#include "../src/life_feed.h"

int home_city, nprops;
u16 bfs_q[128 * 128];  // same scratch space as atlas.c
void audio_voice(int voice) { (void)voice; }
int traffic_pcar_tile(int x, int y) { (void)x; (void)y; return 0; }
int isin(int a) { return (int)lround(sin(a * (6.283185307179586 / 4096.0)) * 4096); }
int icos(int a) { return isin(a + 1024); }


/* Only external presentation, unrelated traffic and event recipients are doubled.
 * The world, inventory, trait counters, moodlets, simulation and actions are real. */
static int chat_with[MAX_SIMS], friends[MAX_SIMS];
static int wants[W_N], story_count, last_event, calls, rerolls, on_shift;
int ram8, dbg_miss[4], groceries, job_car;
ArcSave arc;
void *xalloc(u32 bytes) { return NULL; }
void story_event(int ev, int arg) { story_count++; last_event = ev; }
static int paid_to, promoted, finished_work;
void wants_event(Sim *s, int event, int value) {
    if(event==W_PAID)paid_to=(int)(s-sims);
    if(event==W_PROMO)promoted=(int)(s-sims);
    if(event==W_WORK)finished_work=(int)(s-sims);
    wants[event]++;
    if (event == W_CHAT_WITH) chat_with[s-sims] = value+1;
    if (event == W_FRIEND) friends[s-sims] = value+1;
}
void wants_fear(Sim *s, int kind) { abort(); }
void wants_reroll(Sim *s) { rerolls++; }
int wants_desperate(const Sim *s) { return 0; }
int wants_level(const Sim *s) { return 0; }
int wants_skill_level(int raw) { return SKL(raw); }
// A deterministic weekday shift. The simulation owns the clock, attendance,
// school transitions and pay. External calendar recipients count callbacks.
const Career careers[CAR_N] = { [CAR_FACTORY] = { .from=9, .to=15, .days=31 } };
char job_place[24] = "THE FACTORY";
int job_pay(void) { return 800; }
const char *job_title(void) { return "WORKER"; }
const char *hour_name(int h, char *out) { return "9 AM"; }
static int world_hours, world_midnights, vblanks;
void pop_hour(void) { world_hours++; }
void pop_midnight(void) { world_midnights++; }
int gfx_hb(void) { return 0; }
int VSync(int mode) { return vblanks; }
u32 dc_rtc_min(void) { return 0; }
void dc_rumble(int strength, int duration) { abort(); }
void gotchi_minute(void) {}
void wants_minute(Sim *s) {}
static int reloading;
void wants_roll_all(Sim *s) { if (!reloading) abort(); }
int citizens_send_buyer(int x, int y) { abort(); }
static int forgotten, released;
void crowd_forget(int id) { forgotten++; }
void look_default(Bore *b) { abort(); }
void look_random(Bore *b) { abort(); }
void look_release(Bore *b) { released++; }
void look_fix(Bore *b) { abort(); }
int look_count(int row) { abort(); }
int look_allowed(const Bore *b, int row, int v) { abort(); }
const char *look_stage_name(int stage) { abort(); }
static int guest_present;
int citizens_outing_contact(int x, int y, int bonus) {
    if(guest_present)sim_note("KAI +6  MET MIA");
    return guest_present;
}
int pop_call_friend(int text) { calls++; return 1; }
int job_on_shift(void) { return on_shift; }
int home_is_here(void) { return world_zone == ZONE_HOME; }
int job_here(int x, int y, char c) { return 0; }
int place_at(int x, int y, PlaceInfo *pi) { return 0; }
u32 look_rand(void) { return 50; }
int SquareRoot0(int v) { return (int)sqrt(v); }
int pop_family_at(int x, int y, int unit) { return -1; }
void pop_family_kinds(int f, u8 *a, u8 *k, u8 *t, u8 *e, u8 *c) { abort(); }
void look_theme(Bore *b, int t) { abort(); }
void look_build(Bore *b) { if (!reloading) abort(); }
void audio_jukebox_next(void) { abort(); }
void skate_on(Sim *s) { abort(); }
void skate_off(Sim *s) { abort(); }
void skate_step(Sim *s, int x, int z) { abort(); }
void traffic_park(int type, int x, int z, int yaw) { abort(); }
void traffic_unpark(int type) { abort(); }
int traffic_parked(int type) { abort(); }
int traffic_park_pose_near(int t, int x, int z, int *ox, int *oz, int *yaw) { abort(); }
int traffic_vehicle_blocked(int t, int x, int z, int yaw) { abort(); }

#ifdef BORE_DC
#define PORT "Dreamcast"
#else
#define PORT "PS1"
#endif
static int checks, failures;
#define CHECK(v, why) do { checks++; if (!(v)) { failures++; \
    fprintf(stderr, "%s FAIL line %d: %s\n", PORT, __LINE__, why); } } while (0)
static Sim *reset(void) {
    player = 0; nsims = 2; clock_min = 600; cash = 15000;
    home_city = sim_want_home = think_tok = 0;
    world_zone = ZONE_HOME; world_lvl = 0; world_wbx = world_wby = -1;
    memset(lifeMap, '.', sizeof lifeMap);
    memset(floorMap, 0, sizeof floorMap);
    memset(wallMap, 0, sizeof wallMap);
    world_touched();
    memset(sims, 0, sizeof sims);
    for (int i = 0; i < nsims; i++) {
        Sim *s = &sims[i];
        s->tr = &tr_pool[i]; tr_clear(s->tr); tr_stage_set(s->tr, AG_ADULT);
        s->bore.stage = AG_ADULT; s->talk_to = -1; s->grade = 60; s->uid = i + 1;
        s->x = (10 + i) * TILE + TILE/2; s->z = -(10 * TILE + TILE/2);
        for (int k = 0; k < NEED_N; k++) s->need[k] = 40 << 10;
    }
    memset(wants, 0, sizeof wants);
    memset(chat_with, 0, sizeof chat_with);
    memset(friends, 0, sizeof friends);
    story_talks = 0;
    memset(story_visit, 0, sizeof story_visit);
    story_count = last_event = calls = rerolls = on_shift = cake_slices = 0;
    isl_secrets = isl_food = isl_wood = 0;
    return &sims[0];
}
static void complete(Sim *s) {
    int steps = 0;
    while (s->action != ACT_NONE && ++steps <= 10000) run_action(s);
    CHECK(s->action == ACT_NONE && s->act_t == 0, "natural end releases action");
}
static void homework(void) {
    for (int path=0; path<5; path++) {
        Sim *s = reset();
        s->bore.stage = AG_CHILD;
        begin_action(s, ACT_READ, 10, 11); s->act_var = 3; s->act_t = 240;
        run_action(s);
        CHECK(s->skill_logic == 1 && !s->homework, "one step of study");
        switch (path) {
            case 0: sim_player_cancel(); break;
            case 1: sim_player_interact(); break;
            case 2: sim_player_move(3000, 0, 0); break;
            case 3: sim_player_tank(0, 30, 0); break;
            case 4: sim_player_cancel_sim(s); break;
        }
        CHECK(!s->homework && s->grade == 60 && s->skill_logic == 1 && !wants[W_HOMEWORK],
              "interrupted homework keeps just earned practice, no completed grade");
        CHECK(s->action == ACT_NONE && !s->act_t, "interrupted study releases action");
        begin_action(s, ACT_READ, 10, 11); s->act_var = 3; s->act_t = 240;
        complete(s);
        CHECK(s->homework && s->grade == 68 && s->skill_logic == 271 && wants[W_HOMEWORK] == 1,
              "full study earns the finished grade and bonus exactly once");
    }
}
static void phone(void) {
    Sim *s = reset();
    begin_action(s, ACT_READ, 10, 11); s->act_var = 3; run_action(s);
    cash = 39;
    CHECK(!sim_cell(1) && cash == 39 && s->action == ACT_READ && s->act_t == 419 && !s->homework,
          "failed pizza order leaves study in progress");
    cash = 40;
    CHECK(sim_cell(1) && !cash && !s->homework && s->action == ACT_PHONE,
          "accepted phone order interrupts without finishing homework");
    run_action(s);
    int food = s->need[N_FOOD];
    sim_player_cancel();
    CHECK(!cash && s->need[N_FOOD] == food && food > (40<<10) && !wants[W_PHONE] && !story_count &&
          !s->tr->ev[EV_CALLS] && !s->tr->ev[EV_PIZZAS], "cancel keeps partial food and charge, no pizza credit");
    cash = 40; sim_cell(1); complete(s);
    CHECK(!cash && wants[W_PHONE] == 1 && story_count == 1 && last_event == E_PIZZA &&
          s->tr->ev[EV_CALLS] == 1 && s->tr->ev[EV_PIZZAS] == 1, "full pizza delivery");
    sim_cell(3); sim_player_cancel();
    CHECK(!calls && wants[W_PHONE] == 1, "canceled text does not reach a friend or fulfill a want");
    sim_cell(3); complete(s);
    CHECK(calls == 1 && wants[W_PHONE] == 2, "normal text completes exactly once");
}

static void household(void) {
    Sim *s = reset(), *b = &sims[1];
    b->bore.stage = AG_BABY;
    care_start(s, 1, CARE_FEED); run_action(s); sim_player_cancel();
    CHECK(b->need[N_FOOD] == (40<<10) && !b->rel[0] && !s->rel[1] && !story_count && !s->tr->ev[EV_CARES],
          "interrupted feeding keeps child's needs, relationship and story intact");
    care_start(s, 1, CARE_FEED); complete(s);
    CHECK(b->need[N_FOOD] == (100<<10) && b->rel[0] == 6 && s->rel[1] == 6 &&
          story_count == 1 && last_event == E_CARE && s->tr->ev[EV_CARES] == 1, "feeding finishes once");
    care_start(s, 1, CARE_WALK); s->talk_to = -1; run_action(s);
    CHECK(s->action == ACT_NONE && s->tr->ev[EV_CARES] == 1 && !b->tod_walk, "missing child aborts care");
    s = reset();
    begin_action(s, ACT_TALK, 11, 10); begin_action(b, ACT_TALK, 10, 10);
    s->talk_to=1; b->talk_to=0;
    run_action(s); run_action(b); sim_player_cancel_sim(b);
    CHECK(s->action == ACT_NONE && b->action == ACT_NONE && !s->act_t && !b->act_t &&
          s->talk_to == -1 && b->talk_to == -1, "interruption releases both chat partners");
    CHECK(!s->rel[1] && !b->rel[0] && !wants[W_CHAT] && !b->tr->ev[EV_CHATS], "no chat completion bonus");
    begin_action(s, ACT_TALK, 11, 10); begin_action(b, ACT_TALK, 10, 10);
    s->talk_to=1; b->talk_to=0;
    complete(s);
    CHECK(s->rel[1] > 0 && s->rel[1] == b->rel[0] && wants[W_CHAT] == 2 && s->tr->ev[EV_CHATS] == 1 && b->tr->ev[EV_CHATS] == 1 &&
          b->action == ACT_NONE && !b->act_t, "completed conversation benefits both exactly once");
    s = reset();
    begin_action(s, ACT_WALK, 12, 10); s->path_n=4; s->path_i=1; s->errand=CARE_FEED; s->talk_to=1;
    sim_player_cancel_sim(s);
    CHECK(!s->path_n && !s->path_i && !s->errand && s->talk_to == -1, "drop an interrupted walk and its care errand");
}
static int has_memory(const Sim *s, int id) {
    for (int i=0; i<6; i++) if (s->ml[i].id==id) return 1;
    return 0;
}
static void conversations(void) {
    CHECK(!strcmp(stop_hint(ACT_TALK,0),"END CHAT") && !strcmp(stop_hint(ACT_PHONE,0),"HANG UP"), "standing conversations show the matching cancel action");
    CHECK(!strcmp(stop_hint(ACT_PHONE,3),"STOP") && !strcmp(stop_hint(ACT_PHONE,5),"STOP"), "texting and games are not calls");
    CHECK(!strcmp(stop_hint(ACT_SLEEP,0),"WAKE UP") && !strcmp(stop_hint(ACT_SIT,0),"GET UP") && !strcmp(stop_hint(ACT_RUN,0),"STOP"), "only seated activities ask to get up");
    int x, y, who;
    for (int lead=0; lead<2; lead++) {
        Sim *a=reset(), *b=&sims[1];
        player=1-lead;
        a->rel[1]=45; b->rel[0]=-30;
        begin_action(a,ACT_TALK,11,10); begin_action(b,ACT_TALK,10,10);
        a->talk_to=1; b->talk_to=0;
        CHECK(!story_talks, "a canceled start cannot fill the journal");
        complete(&sims[lead]);
        CHECK(a->rel[1]==58 && b->rel[0]==-17, "each participant keeps their own history in either update order");
        CHECK(a->skill_char==6 && b->skill_char==6 && a->tr->ev[EV_CHATS]==1 && b->tr->ev[EV_CHATS]==1,
              "both participants practice and record one chat");
        CHECK(wants[W_CHAT]==2 && chat_with[0]==2 && chat_with[1]==1 && story_talks==1,
              "both participants remember their actual partner and the player gets one journal entry");
        CHECK(friends[0]==2 && !friends[1] && wants[W_FRIEND]==1 && has_memory(a,ML_FRIEND) && !has_memory(b,ML_FRIEND),
              "only the resident crossing the friend threshold gets the milestone");
        CHECK(has_memory(a,ML_GOOD_CHAT) && has_memory(b,ML_GOOD_CHAT), "both remember a good chat");
    }
    Sim *a=reset(), *b=&sims[1];
    a->rel[1]=b->rel[0]=48;
    social(a,b,SO_JOKE);
    complete(b);
    CHECK(friends[0]==2 && friends[1]==1 && wants[W_FRIEND]==2,
          "an accepted joke can make friends before the follow-up chat finishes");
    a=reset();
    a->rel[1]=b->rel[0]=55;
    social(a,b,SO_TEASE);
    complete(a);
    CHECK(a->rel[1]==43 && b->rel[0]==43 && has_memory(b,ML_TEASED) && !has_memory(b,ML_GOOD_CHAT),
          "a tease cannot turn into a positive conversation");
    CHECK(!story_talks && !wants[W_CHAT] && !a->tr->ev[EV_CHATS] && !a->tr->ev[EV_KIND] && !story_count,
          "no friendly credit for a tease");
    for (int k=0;k<5;k++) {
        a=reset(); begin_action(a,ACT_TALK,11,10); begin_action(b,ACT_TALK,10,10);
        a->talk_to=1; b->talk_to=0; a->act_t=1;
        if (k==0) b->away=1;
        if (k==1) b->lvl=1;
        if (k==2) b->x+=3*TILE;
        if (k==3) { b->talk_to=-1; begin_action(b,ACT_READ,11,11); }
        if (k==4) { b->z-=TILE; lifeMap[11][10]='W'; lifeMap[10][11]='W'; }
        run_action(a);
        CHECK(!a->action && !a->rel[1] && !b->rel[0] && !story_talks && !wants[W_CHAT] && a->need[N_SOCIAL]==40<<10,
              "lost or unreachable partner ends the chat without a last tick or bonus");
        CHECK(b->action==(k==3?ACT_READ:ACT_NONE), "only cancel the matching conversation");
    }
    a=reset(); a->yaw=1024; b->lvl=1;
    CHECK(!target_of(a,&x,&y,&who) || who<0, "a resident directly above the front tile is not a target");
    a->yaw=0;
    CHECK(!target_of(a,&x,&y,&who) || who<0, "no sideways talk prompt from upstairs");
    b->lvl=0; b->z-=TILE; lifeMap[11][10]='W'; lifeMap[10][11]='W';
    CHECK(!target_of(a,&x,&y,&who) || who<0, "no talking across a sealed corner");
    lifeMap[11][10]='D';
    CHECK(target_of(a,&x,&y,&who) && who==1, "open door on one side of a corner still works");
}
static void care_interruptions(void) {
    for (int change = 0; change < 4; change++) {
        Sim *s = reset(), *child = &sims[1];
        child->bore.stage = AG_CHILD;
        care_start(s, 1, CARE_HWHELP);
        while (s->act_t > 1) run_action(s);
        CHECK(s->action == ACT_CARE && !child->homework, "help remains pending until the final step");
        if (change == 0) school_go();
        if (change == 1) child->lvl = 1;
        if (change == 2) s->talk_to = player;
        run_action(s);
        CHECK(s->action == ACT_NONE && s->talk_to == -1 && !s->act_t, "release care and its target");
        if (change == 3) {
            CHECK(child->homework && child->grade == 74 && s->tr->ev[EV_CARES] == 1 &&
                  wants[W_HOMEWORK] == 1 && story_count == 1, "present child finishes assisted homework once");
        } else {
            CHECK(!child->homework && child->grade == 60 && !s->homework && !s->skill_logic &&
                  !child->rel[0] && !s->tr->ev[EV_CARES] && !wants[W_HOMEWORK] && !story_count,
                  "school departure, different floor or lost partner cancels homework help");
        }
    }
}
static void objects(void) {
    Sim *s = reset();
    lifeMap[11][10] = 'v';
    begin_action(s, ACT_FUN, 10, 11); run_action(s); sim_player_cancel();
    CHECK(!story_count && !s->ml[0].id && !s->tr->ev[EV_FUNS] && !wants[W_FUN], "stopping TV avoids chapter progress");
    begin_action(s, ACT_FUN, 10, 11); complete(s);
    CHECK(story_count==1 && last_event==E_TV && wants[W_FUN] == 1 && s->tr->ev[EV_FUNS] == 1, "watching TV finishes normally");
    s = reset();
    begin_action(s, ACT_EAT, 10, 11); s->act_var=8; run_action(s); sim_player_cancel();
    CHECK(!cake_slices && !world_count(CH_CAKE), "no cake from canceled baking");
    floorMap[10][9]=FL_WATER; world_touched();
    begin_action(s, ACT_EAT, 10, 11); s->act_var=8; complete(s);
    CHECK(cake_slices == 5 && world_count(CH_CAKE)==1, "completed cake appears on a clear floor tile");
    int x,y; world_find(CH_CAKE,&x,&y);
    CHECK(floorMap[y][x]!=FL_WATER,"a table beside a cook never spawns in a pool");
    begin_action(s, ACT_EAT, x, y); s->act_var=9; sim_player_cancel();
    CHECK(cake_slices == 5 && !wants[W_EAT], "cancel before eating preserves a slice");
    begin_action(s, ACT_EAT, x, y); s->act_var=9; complete(s);
    CHECK(cake_slices == 4 && wants[W_EAT] == 1, "finished slice consumes one serving");
    s = reset(); world_zone=ZONE_ISLAND; lifeMap[11][10]=CH_DIG;
    begin_action(s, ACT_GATHER, 10, 11);
    CHECK(s->act_var == G_DIG, "island dig fixture");
    while (s->act_t > 1) run_action(s);
    sim_player_cancel();
    CHECK(cash == 15000 && lifeMap[11][10] == CH_DIG && !isl_secrets && !s->tr->ev[EV_GATHERS],
          "leaving one tick early keeps the treasure buried");
    begin_action(s, ACT_GATHER, 10, 11); complete(s);
    CHECK(cash == 17500 && lifeMap[11][10] == '.' && isl_secrets && s->tr->ev[EV_GATHERS] == 1,
          "finished dig awards the treasure once");
}
static void venue(void) {
    Sim *s = reset();
    world_zone=ZONE_CITY; world_wbx=500; world_wby=500;
    bm_ovr_clear(); bm_new(1234);
    CHECK(bm_ovr_set(500,500,BO_GROUND,BT_GRASS) && bm_ovr_set(500,500,BO_LOT,LOT_CAFE) && sim_outing_group() == 0, "real cafe venue");
    CHECK(sim_outing_start(0), "start coffee tasting"); run_action(s); sim_player_cancel();
    CHECK(cash == 14992 && s->need[N_REST] == (32<<10) && !wants[W_OUTING] && !s->skill_cook && !(story_visit[ZONE_CITY]&LIFE_LOCAL_OUTING),
          "interrupted outing keeps the entry cost without the reward");
    CHECK(sim_outing_start(0), "return for a full tasting"); complete(s);
    CHECK(cash == 14984 && s->need[N_REST] == (34<<10) && wants[W_OUTING] == 1 && s->skill_cook == 24 && (story_visit[ZONE_CITY]&LIFE_LOCAL_OUTING),
          "completed cafe visit receives its full bonus once");
    CHECK(!strcmp(last_note,outing_get(0)->done),"solo outing still shows the completion message");
    CHECK(bm_ovr_set(500,500,BO_LOT,LOT_LIBRARY),"place library for a shared outing");
    guest_present=1;note_qn=0;s->need[N_REST]=100<<10;
    CHECK(sim_outing_start(3) && !note_qn,"progress card already names the outing");
    complete(s);
    CHECK(note_qn==1 && !strcmp(note_q[0],"KAI +6  MET MIA") && wants[W_COMMUNITY]==1,
          "one shared result, no redundant completion toast");
    guest_present=0;
}
static void messages(void){
    LifeLabels labels={.top=60,.bottom=197};
    CHECK(!life_label_claim(&labels,178,8,100,16),"no speech under clock");
    CHECK(!life_label_claim(&labels,8,190,132,16),"no speech under needs");
    CHECK(!life_label_claim(&labels,299,90,24,16),"no cropped sign");
    CHECK(life_label_claim(&labels,8,60,100,16),"player bubble inside safe area");
    CHECK(!life_label_claim(&labels,107,74,60,16),"overlapping speech refused");
    CHECK(life_label_claim(&labels,110,60,80,16),"separate neighbor caption");
    CHECK(!life_label_claim(&labels,100,104,52,16),"crowds stay at two labels");
    labels=(LifeLabels){.top=108,.bottom=146};
    CHECK(!life_label_claim(&labels,126,96,80,16),"space for venue and goal cards");
    CHECK(!life_label_claim(&labels,126,131,80,16),"space for introductory controls");
    CHECK(life_label_claim(&labels,126,130,80,16),"labels reset between draws");
    LifeFeed f={0};
    const unsigned start=~0u-12;
    feed_push(&f,"",start);
    CHECK(!f.count,"ignore empty notices");
    feed_push(&f,"ONE",start);feed_push(&f,"TWO",start);feed_push(&f,"TWO",start+1);
    CHECK(f.count==2 && !strcmp(f.text[0],"ONE"),"duplicate pending notice is coalesced");
    feed_advance(&f,start+89,90);
    CHECK(!strcmp(f.text[0],"ONE"),"visible through the configured time, even across a timer wrap");
    feed_advance(&f,start+90,90);
    CHECK(f.count==1 && !strcmp(f.text[0],"TWO"),"next message takes over without a stack");
    feed_push(&f,"THREE",90);feed_push(&f,"FOUR",90);feed_push(&f,"FIVE",90);feed_push(&f,"SIX",90);
    CHECK(f.count==4 && !strcmp(f.text[0],"TWO") && !strcmp(f.text[1],"FOUR") && !strcmp(f.text[3],"SIX"),
          "full queue keeps the visible message and newest pending news");
    feed_advance(&f,300,300);
    CHECK(f.count==4,"long message setting is honored");
    feed_advance(&f,2000,300);
    CHECK(!f.count,"stale news expires after a long time away");
}
static void exits(void) {
    Sim *s = reset();
    s->lvl=1; world_lvl=1;
    *world_cell(1,10,10)='S'; *world_cell(1,10,9)='.';
    begin_action(s, ACT_SLEEP, 10, 10); world_lvl=0;
    sim_player_move(0, 0, 0);
    CHECK(world_lvl == 0 && s->action == ACT_SLEEP, "idle input restores the global storey while sleeping");
    sim_player_move(3000, 0, 0);
    CHECK(world_lvl == 0 && s->action == ACT_SLEEP, "ordinary movement cannot interrupt sleep or leak its floor");
    world_lvl=0; sim_player_cancel();
    CHECK(s->lvl == 1 && sim_tile_x(s)==10 && sim_tile_y(s)==9 && !world_lvl && !s->gait.sleep,
          "exit upstairs onto built floor, not ground-floor air");
    CHECK(!wants[W_SLEEP] && !rerolls && !s->tr->ev[EV_SLEPT], "unfinished sleep grants no full rest");
    s = reset(); s->need[N_REST] = 100<<10;
    begin_action(s, ACT_SLEEP, 10, 10); run_action(s);
    CHECK(s->action == ACT_NONE && wants[W_SLEEP] == 1 && rerolls == 1 && s->tr->ev[EV_SLEPT] == 1,
          "a fully rested sleeper still wakes and earns a full sleep");
    CHECK(story_visit[ZONE_CITY]&LIFE_HOME_SLEEP, "a complete night at home counts toward the journal");
    s = reset(); world_zone=ZONE_TOWN; s->need[N_REST]=100<<10;
    begin_action(s,ACT_SLEEP,10,10);run_action(s);
    CHECK(wants[W_SLEEP]==1 && !(story_visit[ZONE_CITY]&LIFE_HOME_SLEEP), "sleeping away earns rest while the home goal stays open");
    s = reset(); lifeMap[10][10]='h'; wallMap[10][10]=0x80; lifeMap[11][10]='W';
    begin_action(s, ACT_SIT, 10, 10); sim_player_cancel();
    CHECK(world_walkable(sim_tile_x(s), sim_tile_y(s)) && (sim_tile_x(s)!=10 || sim_tile_y(s)!=10),
          "blocked facing exit uses a free neighboring tile");
    s = reset(); floorMap[10][10]=FL_WATER;
    begin_action(s, ACT_SWIM, 10, 10); run_action(s); sim_player_cancel();
    CHECK(world_walkable(sim_tile_x(s),sim_tile_y(s)) && !s->gait.sleep && !wants[W_SWIM],
          "leaving a swim still gets you safely out of the pool");
    s = reset(); on_shift = 1; job_worked = 120;
    begin_action(s, ACT_WORK, 10, 10); run_action(s); sim_player_cancel();
    CHECK(!wants[W_WORK] && job_worked == 120, "leaving early keeps hours without completing work");
    begin_action(s, ACT_WORK, 10, 10); on_shift = 0; run_action(s);
    CHECK(s->action == ACT_NONE && wants[W_WORK] == 1, "scheduled shift end still counts");
}
static void set_errand(Sim *s, int to, int kind, int x, int y) {
    s->action=ACT_WALK; s->act_t=9999; s->path_n=4; s->path_i=1; s->errand=kind;
    s->talk_to=to; s->act_x=x; s->act_y=y;
}
static Sim *looking_for_company(void) {
    Sim *s=reset();
    nsims=3; sim_load_hi=0;
    sims[1].ai=SIM_FREE; sims[1].x+=TILE;
    sims[2]=sims[1]; sims[2].x+=TILE; sims[2].uid=3;
    for(int n=0;n<NEED_N;n++)s->need[n]=90<<10;
    s->ai=SIM_FREE; s->need[N_SOCIAL]=10<<10;
    return s;
}
static void social_choices(void) {
    Sim *s=looking_for_company();
    ai_think(s);
    CHECK(s->talk_to==1,"nearby available company first");
    sims[1].ai=SIM_WAIT;
    s->x+=TILE; arrive(s);
    CHECK(s->action==ACT_NONE&&sims[1].action==ACT_NONE,"wait order while approaching respected");
    s=looking_for_company(); sims[2].need[N_SOCIAL]=15<<10;
    ai_think(s);
    CHECK(s->talk_to==2,"prefer another lonely resident within two steps");
    s=looking_for_company(); s->rel[2]=65;
    ai_think(s);
    CHECK(s->talk_to==2,"a familiar face is worth one extra step");
    for(int k=0;k<9;k++){
        s=looking_for_company(); Sim *o=&sims[1];
        if(k<3)o->need[k]=8<<10;
        if(k==3)o->bore.stage=AG_BABY;
        if(k==4)o->ai=SIM_WAIT;
        if(k==5)o->dead=1;
        if(k==6)o->plant=1;
        if(k==7){player=1;o->ai=SIM_MANUAL;}
        if(k==8){nsims=4;sims[3]=sims[2];set_errand(&sims[3],1,0,12,10);}
        ai_think(s);
        CHECK(s->talk_to==2,"skip unavailable, reserved or struggling residents");
    }
    s=looking_for_company(); s->need[N_REST]=8<<10;
    ai_think(s);
    CHECK(s->talk_to==-1,"urgent needs beat a social visit");
    s=looking_for_company(); ai_think(s);
    sims[1].need[N_WC]=6<<10; walk_tick=0;
    CHECK(!follow_path(s),"companion needs the bathroom during the walk");
    s->x+=TILE;arrive(s);
    CHECK(s->action==ACT_NONE&&sims[1].action==ACT_NONE,"release both partners when needs change");
}
static void household_orders(void) {
    Sim *s = reset(), *other = &sims[1];
    other->ai = SIM_FREE;
    sim_toggle_wait(-1); sim_toggle_wait(player); sim_toggle_wait(nsims);
    other->away = 1; sim_toggle_wait(1); other->away = 0;
    other->bore.stage = AG_BABY; sim_toggle_wait(1); other->bore.stage = AG_ADULT;
    CHECK(other->ai == SIM_FREE && s->ai == SIM_MANUAL, "only other playable residents can wait");
    set_errand(other, 0, CARE_FEED, -1, 10);
    other->spd = 12; other->gait.amp = 1024;
    sim_toggle_wait(1);
    CHECK(other->ai == SIM_WAIT && other->action == ACT_NONE && !other->spd && !other->gait.amp && !other->path_n &&
          !other->path_i && !other->errand && other->talk_to == -1, "wait releases a walking order");
    sim_toggle_wait(1);
    CHECK(other->ai == SIM_FREE, "release wait resumes free will");
    begin_action(other, ACT_READ, 11, 11); other->act_t = 2;
    sim_toggle_wait(1);
    CHECK(other->action == ACT_READ && other->act_t == 2, "wait permits a book already started");
    complete(other);
    CHECK(other->ai == SIM_WAIT && other->action == ACT_NONE, "finish the action and stay put");

    sims[2] = sims[0]; sims[2].uid = 3; nsims = 3;
    sim_set_player(2); mood_phase[1] = 37; mood_phase[2] = -41;
    forgotten = released = 0;
    remove_sim(0);
    CHECK(nsims == 2 && player == 1 && sims[player].uid == 3 && sims[player].ai == SIM_MANUAL,
          "last resident keeps control when a preceding member moves out");
    CHECK(sims[0].uid == 2 && sims[0].ai == SIM_WAIT && mood_phase[0] == 37 && mood_phase[1] == -41,
          "wait and mood smoothing belong to people, not roster slots");
    CHECK(released == 1 && forgotten == 3, "free one face and refresh moved sprites");
    sim_switch_player();
    CHECK(player == 0 && sims[0].ai == SIM_MANUAL && sims[1].ai == SIM_FREE, "direct control clears wait");
    sim_switch_player();
    CHECK(sims[0].ai == SIM_FREE, "old wait stays cleared after switching back");
    remove_sim(1);
    CHECK(player == 0 && sims[0].ai == SIM_MANUAL, "select a successor when the player leaves");
}

static void self_care(void) {
    Sim *p = reset(), *other = &sims[1];
    world_zone = ZONE_CITY; home_city = 1;
    other->ai = SIM_FREE; other->need[N_FOOD] = 12 << 10;
    ai_think(other);
    CHECK(!sim_want_home, "a hungry housemate cannot send the player home");
    p->ai = SIM_FREE; p->need[N_FOOD] = 12 << 10;
    think_tok = 0; ai_think(p);
    CHECK(sim_want_home, "idle player can ask for a taxi when food is unavailable");
    sim_set_player(1);
    CHECK(!sim_want_home, "switching control cancels a pending self-care taxi");
    p = reset(); p->ai = SIM_FREE;
    p->need[N_REST] = 26 << 10; p->need[N_FOOD] = 30 << 10;
    lifeMap[12][10] = 'F'; lifeMap[9][10] = 'S';
    ai_think(p);
    CHECK(p->action == ACT_WALK && p->act_y == 12, "a daytime nap can wait for lunch");
    p = reset(); p->ai = SIM_FREE;
    p->need[N_REST] = 18 << 10; p->need[N_FOOD] = 30 << 10;
    lifeMap[12][10] = 'S'; lifeMap[9][10] = 'F';
    ai_think(p);
    CHECK(p->action == ACT_WALK && p->act_y == 12, "exhaustion still warrants daytime rest");

    p = reset(); world_own_set(500, 500, NULL);
    world_zone = ZONE_CITY; world_wbx = world_wby = 500;
    int x, y;
    lifeMap[4][10] = 'F'; lifeMap[17][10] = 'F';
    CHECK(nearest_item(p, 'F', &x, &y) && y == 17, "own fridge outranks a closer item off the lot");
    lifeMap[17][10] = '.';
    CHECK(!nearest_item(p, 'F', &x, &y), "avoid sending someone off the lot to use furniture");
    p->x = 5*TILE + TILE/2;
    CHECK(!pick_stroll(p, &x, &y) || world_own_lot(x, y), "an idle stroll ends on the home lot");
    p->x = 4*TILE + TILE/2;
    CHECK(nearest_item(p, 'F', &x, &y) && y == 4, "ordinary search still works away from home");
}

static Sim *home_resident(void) {
    reset(); world_own_set(500, 500, NULL);
    world_zone = ZONE_CITY; world_wbx = world_wby = 500;
    Sim *s = &sims[1]; s->ai = SIM_FREE;
    for (int n = 0; n < NEED_N; n++) s->need[n] = 80 << 10;
    s->need[N_FOOD] = 12 << 10;
    return s;
}

static void home_choices(void) {
    Sim *s = home_resident();
    lifeMap[10][12] = 'F'; s->wander_t = 300;
    sim_load_hi = 1;
    for (int t = 0; t < 391 && s->action == ACT_NONE; t++) {
        think_tok = 0; ai_think(s);
    }
    CHECK(s->action == ACT_WALK && s->act_x == 12, "five seconds of idle time still expire on a busy street");
    sim_load_hi = 0;

    s = home_resident();
    for (int y=5; y<18; y++) lifeMap[y][12] = 'W';
    lifeMap[10][13] = 'F'; lifeMap[15][11] = 'F';
    ai_think(s);
    CHECK(s->action == ACT_WALK && s->act_y == 15, "choose the reachable fridge across the room");
    CHECK(s->dest_x < 12 && s->dest_y == 14, "use a nearby reachable edge of the fridge");
    for (int i=0; i<s->path_n; i++)
        CHECK(world_own_lot(s->path_x[i],s->path_y[i]), "care route stays on the lot");

    // Actually follow the selected path under continuous frame pressure.
    sim_load_hi = 1;
    for(int i=0; i<1500 && s->action==ACT_WALK; i++){
        walk_tick++;
        if(!follow_path(s))arrive(s);
    }
    CHECK(s->action==ACT_EAT && s->act_y==15, "reach the meal without a teleport");
    if(s->action==ACT_EAT)complete(s);
    sim_load_hi = 0;

    s = home_resident();
    lifeMap[10][12] = 'F'; lifeMap[12][11] = 'T';
    s->need[N_WC] = 20 << 10;
    sims[0].action=ACT_WALK; sims[0].act_x=12; sims[0].act_y=10;
    ai_think(s);
    CHECK(s->action == ACT_WALK && s->act_x == 11 && s->act_y == 12, "a reserved fridge does not block bathroom care");

    s = home_resident();
    s->need[N_FUN]=1<<10;
    lifeMap[10][12] = 'v'; lifeMap[11][11] = 'F';
    ai_think(s);
    CHECK(s->action == ACT_WALK && s->act_y == 11, "urgent hunger outranks boredom");
    if (s->action==ACT_WALK && s->act_y==11) {
        arrive(s);
        CHECK(s->action == ACT_EAT, "start eating next to the fridge");
        if(s->action==ACT_EAT) complete(s);
        think_tok=0; ai_think(s);
        CHECK(s->need[N_FOOD] >= 90<<10 && s->act_x==12 && s->act_y==10, "return to fun once fed");
    }
    s = home_resident();
    lifeMap[11][11] = 'F'; ai_think(s);
    lifeMap[11][11] = 'v'; world_touched(); arrive(s);
    CHECK(s->action==ACT_NONE && !s->errand, "replacing the fridge cannot turn lunch into TV");
    s = home_resident();
    lifeMap[11][11] = (char)0x9A;
    ai_think(s);
    CHECK(s->action==ACT_WALK && s->act_x==11 && s->act_y==11, "a kitchen upgrade still serves the household");
    s = home_resident();
    lifeMap[10][15] = 'F'; ai_think(s);
    CHECK(s->action==ACT_WALK && s->act_x==15 && s->path_n>0, "plan a walk across the kitchen");
    for (int y=5; y<18; y++) lifeMap[y][13] = 'W';
    lifeMap[12][11] = 'F'; world_touched();
    // A failed route must trigger a new household decision, even if
    // ordinary street routing could reach the old target via the road.
    s->path_i=s->path_n;
    if (!follow_path(s)) arrive(s);
    think_tok=0; ai_think(s);
    CHECK(s->action==ACT_WALK && s->act_y==12, "reconsider a blocked route inside the lot");

    s = home_resident();
    lifeMap[10][15] = 'F'; ai_think(s);
    lifeMap[10][15] = 'v'; world_touched();
    for (int i=0; i<16 && s->action==ACT_WALK; i++){
        walk_tick++;
        if (!follow_path(s)) arrive(s);
    }
    CHECK(s->action==ACT_NONE && !s->errand, "stop walking when the appliance is sold");

    s = home_resident();
    s->lvl=world_lvl=1;
    lifeMap[10][12]='F'; *world_cell(1,11,10)='.'; *world_cell(1,11,11)='s';
    ai_think(s);
    CHECK(s->action==ACT_WALK && s->act_y==11, "find a stove on this floor");
    if(s->action==ACT_WALK)arrive(s);
    CHECK(s->action==ACT_EAT, "an upstairs stove serves food");
    *world_cell(1,11,10)=' '; *world_cell(1,11,11)=' ';

    s = home_resident();
    lifeMap[10][12]='F'; sims[0].action=ACT_EAT;
    sims[0].act_x=12; sims[0].act_y=10;
    ai_think(s);
    CHECK(s->action==ACT_NONE && s->wander_t>0, "wait for access when all food is in use");
    release_action(&sims[0]);
    for(int i=0; i<180 && s->action==ACT_NONE; i++){think_tok=0; ai_think(s);}
    CHECK(s->action==ACT_WALK && s->act_x==12 && s->act_y==10, "take a turn at the fridge");

}

// Independent four-corner reference for the walking and line-of-sight
// shortcuts. A board can touch two different heights on the same ramp.
static int corners_clear(int x,int z,int r,int walking) {
    for(int i=-1; i<=1; i+=2) for(int j=-1; j<=1; j+=2){
        int px=x+i*r, pz=z+j*r;
        if(px<0 || pz>0)return 0;
        int mx=px/TILE,my=-pz/TILE;
        if(world_walkable(mx,my))continue;
        if(!walking)return 0;
        char c=world_at(mx,my);
        if(ramp_pass && is_ramp(c) && ramp_g(px,pz,c,mx,my)<=board_lift+240)continue;
        if(ramp_pass && skate_deck(c) && items_height(c)<=board_lift+24)continue;
        if(!items_is_item(c) || !items_blocking(c) ||
           items_hit(c,world_item_facing(mx,my),items_along(c)?world_along(mx,my,c):0,
                     x-mx*TILE,-z-my*TILE,r))return 0;
    }
    return 1;
}
static void walking_clearance(void) {
    reset();
    const char cells[]=".WF1X2S9";
    for(int y=0; y<8; y++) for(int x=0; x<8; x++)lifeMap[y][x]=cells[(x+y*3)%8];
    world_touched();
    int mismatches=0;
    for(int mode=0; mode<3; mode++){
        ramp_pass=mode!=0; board_lift=mode==2?240:0;
        for(int z=16; z>=-8*TILE; z-=23) for(int x=-16; x<=8*TILE; x+=17) {
            mismatches+=footprint_free(x,z)!=corners_clear(x,z,SIM_RADIUS,1);
            mismatches+=footprint_r(x,z,LOS_R)!=corners_clear(x,z,LOS_R,0);
        }
    }
    ramp_pass=board_lift=0;
    CHECK(!mismatches,"walking, ramp and sight clearance match the four-corner reference");
}

static void room_changes(void) {
    Sim *s=reset(); s->need[N_ROOM]=0;
    tick_needs(s);
    CHECK(s->need[N_ROOM]==0, "unfurnished room");
    lifeMap[10][11]='T'; world_touched(); tick_needs(s);
    CHECK(s->need[N_ROOM]==80, "room score notices an edit at once");
    s->need[N_ROOM]=0; s->x+=6*TILE; tick_needs(s);
    CHECK(!s->need[N_ROOM], "walking out of the room drops its furniture bonus");
    s->x-=6*TILE;
    s->lvl=world_lvl=1;
    *world_cell(1,10,10)='F'; *world_cell(1,11,10)='H';
    world_touched();tick_needs(s);
    CHECK(s->need[N_ROOM]==160, "use the occupied storey");
    s->need[N_ROOM]=0; s->lvl=world_lvl=0; tick_needs(s);
    CHECK(s->need[N_ROOM]==80, "returning downstairs at the same coordinates");
    *world_cell(1,10,10)=' ';*world_cell(1,11,10)=' ';
}
static void handoffs(void) {
    for (int mode=0; mode<3; mode++) {
        Sim *s=reset(), *other=&sims[1];
        set_errand(other,0,CARE_FEED,-1,10);
        if (mode==0) sim_set_player(1);
        else if (mode==1) sim_switch_player();
        else sim_play_as(1);
        CHECK(player==1 && !other->ai && s->ai && other->action==ACT_NONE &&
              !other->path_n && !other->path_i && !other->errand && other->talk_to==-1,
              "manual takeover drops walking orders and care reservation");
        begin_action(other, ACT_READ, 10, 11); other->act_var=3; other->act_t=50;
        sim_set_player(0); sim_set_player(1);
        CHECK(other->action==ACT_READ && other->act_t==50 && !other->homework,
              "taking control retains an ongoing timed action");
    }
    Sim *s=reset(), *b=&sims[1];
    set_errand(s,1,CARE_FEED,-1,10); sim_player_move(0,0,0);
    CHECK(!s->errand && s->talk_to==-1, "third person takeover releases baby reservation");
    set_errand(s,1,CARE_FEED,-1,10); sim_player_tank(0,0,0);
    CHECK(!s->errand && s->talk_to==-1, "first person takeover releases baby reservation");
    set_errand(s,1,CARE_FEED,-1,10); sim_cell(3);
    CHECK(s->action==ACT_PHONE && !s->errand && s->talk_to==-1, "phone call releases prior walk target immediately");
    complete(s);
    b->bore.stage=AG_BABY; set_errand(s,1,CARE_FEED,-1,10); arrive(s);
    CHECK(s->action==ACT_CARE && s->act_var==CARE_FEED && s->talk_to==1 && !s->errand, "arrival hands off to care");
    complete(s);
    CHECK(b->need[N_FOOD]==(100<<10) && !s->errand && s->talk_to==-1, "care chain completes once");
    s=reset(); set_errand(s,1,0,11,10); arrive(s);
    CHECK(s->action==ACT_TALK && s->talk_to==1 && b->action==ACT_TALK && b->talk_to==0, "arrival preserves both chat partners");
    sim_player_cancel();
    s=reset(); s->bore.stage=AG_CHILD;
    lifeMap[20][20]='d'; set_errand(s,-1,9,20,20); arrive(s);
    CHECK(s->action==ACT_NONE && !s->errand, "giving up far from a desk does not start homework");
    set_errand(s,-1,9,10,11); arrive(s);
    CHECK(s->action==ACT_NONE, "removed desk cancels homework");
    lifeMap[11][10]='d'; set_errand(s,-1,9,10,11); arrive(s);
    CHECK(s->action==ACT_READ && s->act_var==3 && s->act_t==240, "arrival at the desk starts homework");
    s=reset(); b->lvl=1; b->bore.stage=AG_BABY;
    set_errand(s,1,CARE_FEED,-1,10); arrive(s);
    CHECK(s->action==ACT_NONE && s->talk_to==-1, "no feeding through a ceiling");
    b->bore.stage=AG_ADULT; set_errand(s,1,0,11,10); arrive(s);
    CHECK(s->action==ACT_NONE && b->action==ACT_NONE, "no chat through a ceiling");
    b->lvl=0; b->away=1; set_errand(s,1,0,11,10); arrive(s);
    CHECK(s->action==ACT_NONE && b->action==ACT_NONE, "no chat with absent residents");
    s=reset(); int x,y; s->lvl=1; world_lvl=1;
    lifeMap[11][10]='d'; *world_cell(1,10,12)='d';
    begin_action(b,ACT_READ,10,12);
    CHECK(nearest_item(s,'d',&x,&y) && x==10 && y==12, "upstairs lookup ignores downstairs desks and reservations");
    *world_cell(1,10,11)='d'; b->lvl=1; b->act_y=11;
    set_errand(s,-1,9,10,11); arrive(s);
    CHECK(s->action==ACT_NONE && b->action==ACT_READ, "another resident already at the desk gets priority");
    s=reset(); lifeMap[10][10]='h'; lifeMap[10][9]=lifeMap[10][11]=lifeMap[9][10]=lifeMap[11][10]='W';
    begin_action(s,ACT_SIT,10,10); sim_player_cancel();
    CHECK(sim_tile_x(s)==10 && sim_tile_y(s)==10, "no exit through a closed wall or diagonal corner");
}
static Sim *city_housemate(void) {
    Sim *p = reset(), *s = &sims[1];
    world_zone = ZONE_CITY; world_wbx = world_wby = 500;
    p->x = 55*TILE + TILE/2; p->z = -(35*TILE + TILE/2);
    s->x = 36*TILE + TILE/2; s->z = -(35*TILE + TILE/2);
    s->bore.stage = AG_CHILD;
    return s;
}
static void city_actions(void) {
    Sim *s = city_housemate();
    begin_action(s, ACT_READ, 36, 36); s->act_var = 3; s->act_t = 240;
    run_action(s);
    sim_shift(BM_BLK, 0);
    CHECK(s->action == ACT_READ && s->act_t == 239 && s->act_x == 36-BM_BLK && s->act_y == 36 &&
          sim_tile_x(s) == 36-BM_BLK, "stale walk destination cannot interrupt a housemate's study");
    complete(s);
    CHECK(s->homework && s->grade == 68 && wants[W_HOMEWORK] == 1, "study completes after crossing a block");

    s = city_housemate();
    set_errand(s, -1, 0, -1, 0);
    s->path_i = 0; s->path_n = 1;
    s->path_x[0] = s->dest_x = 39; s->path_y[0] = s->dest_y = 37;
    sim_shift(0, BM_BLK);
    CHECK(s->action == ACT_WALK && s->act_x == -1 && s->path_y[0] == 37-BM_BLK &&
          s->dest_y == 37-BM_BLK, "untargeted stroll keeps its valid destination");
    for (int bad = 0; bad < 4; bad++) {
        s = city_housemate();
        set_errand(s, -1, 9, 40, 36);
        s->dest_x = 40; s->dest_y = 35;
        // Only the success case loses the consumed first waypoint.
        if (bad) s->path_x[0] = 35;
        for (int k = 1; k < 4; k++) { s->path_x[k] = 37 + k; s->path_y[k] = 35; }
        if (bad == 1) s->dest_x = BM_BLK-1;
        if (bad == 2) s->path_x[2] = BM_BLK-1;
        if (bad == 3) s->act_x = BM_BLK-1;
        sim_shift(BM_BLK, 0);
        if (!bad) {
            CHECK(s->action == ACT_WALK && s->path_i == 1 && s->path_n == 4 && s->errand == 9 &&
                  s->path_x[1] == 38-BM_BLK && s->path_x[3] == 40-BM_BLK && s->dest_x == 40-BM_BLK &&
                  s->dest_y == 35 && s->act_x == 40-BM_BLK, "remaining route and target shift together");
        } else {
            CHECK(s->action == ACT_NONE && !s->errand && !s->path_n && !s->homework,
                  "an invalid destination, future waypoint or target still cancels the walk");
        }
    }
}
static void pacing(void) {
    Sim *s = reset();
    for (int pct = 50; pct <= 400; pct *= 2) {
        sim_day_pct = pct;
        for (sim_speed = 1; sim_speed <= 3; sim_speed++) {
            clock_phase = 0;
            int per = sim_speed == 3 ? 1 : 90 * pct / 100 / (sim_speed == 2 ? 3 : 1);
            int elapsed = 0;
            for (int k = 1; k <= per * 60; k++) elapsed += clock_due(s);
            CHECK(elapsed == 60 && !clock_phase, "one hour at each day length and speed");
        }
    }
    sim_speed = 1; sim_day_pct = 100;
    for (int k = 0; k < 45; k++) CHECK(!clock_due(s), "normal minute still in progress");
    sim_day_pct = 200;
    for (int k = 0; k < 89; k++) CHECK(!clock_due(s), "retime keeps elapsed half minute");
    CHECK(clock_due(s), "longer minute completes exactly");
    s->action = ACT_SLEEP; s->act_var = 2;
    CHECK(!clock_due(s), "massage keeps the regular clock");
    s->act_var = 0;
    CHECK(clock_due(s), "sleep still advances a minute per step");
    s->action = ACT_WORK;
    CHECK(clock_due(s), "work still advances a minute per step");
    sim_day_pct = 100;
    for (int k = 0; k < 4; k++) {
        s = reset(); s->asp_pts = 6000;
        sim_need_pct = k ? 25 << (k - 1) : 0;
        int pulses = k ? 5400 / (16 >> (k - 1)) : 0;
        for (walk_tick = 1; walk_tick <= 5400; walk_tick++) tick_needs(s);
        CHECK(s->need[N_FOOD] == (40 << 10) - pulses * 6, "one normal hour of passive hunger");
        CHECK(s->need[N_SOCIAL] == (40 << 10) - pulses * 3, "even Slow retains small social losses");
        CHECK(s->need[N_REST] == (40 << 10) - pulses * 7, "daytime energy uses the chosen needs pace");
    }
    s = reset(); sim_need_pct = 50; rt_on = 1;
    for (walk_tick = 1; walk_tick <= 120; walk_tick++) tick_needs(s);
    CHECK(s->need[N_FOOD] == (40 << 10) - 6, "real time keeps its own hunger cadence");
    rt_on = 0; sim_need_pct = 0;
    s->mood = 20; mood_phase[0] = 0;
    for (walk_tick = 1; walk_tick < 192; walk_tick++) tick_needs(s);
    CHECK(s->mood == 20, "even a large mood drop is buffered");
    tick_needs(s);
    CHECK(s->mood == 19, "mood falls by one point at a time");
    s->asp_pts = 6000; s->ml[0].id = 1; s->ml[0].val = 45;
    for (walk_tick = 193; walk_tick <= 240; walk_tick++) tick_needs(s);
    CHECK(s->mood == 20, "a small positive moodlet gap recovers promptly");
    s->tr->fx[E_MOOD_MIN] = 9; s->mood = -50; tick_needs(s);
    CHECK(s->mood >= -10, "trait floor still applies immediately");
    s = reset(); s->mood = -10; mood_phase[0] = 0; s->asp_pts = 6000;
    for (int i = 0; i < NEED_N; i++) s->need[i] = 40 << 10;
    s->ml[0].id = 1; s->ml[0].val = 1;
    for (walk_tick = 1; walk_tick <= 48; walk_tick++) tick_mood(s);
    CHECK(s->mood == -9, "even a one-point improvement is felt");
    s->ml[0].id = 0;
    for (walk_tick = 49; walk_tick <= 432; walk_tick++) tick_mood(s);
    CHECK(s->mood == -10, "a small setback settles without overshoot");
    sim_need_pct = 50; clock_phase = 0; walk_tick = 0;
}
static void schedule(void) {
    Sim *s = reset(), *child = &sims[1];
    child->bore.stage = AG_CHILD;
    clock_day = 1; day_count = 1; clock_min = 479; job_car = CAR_FACTORY;
    job_none = 0; job_worked = 0; baby_due = -1;
    for (int i = 0; i < 89; i++) clock_tick();
    CHECK(clock_min == 479 && !child->away, "first 89 steps do not trigger school early");
    clock_tick();
    CHECK(clock_min == 480 && child->away && world_hours == 1, "bus arrives at 8 AM once");
    for (int i = 0; i < 5400; i++) clock_tick();
    CHECK(clock_min == 540 && child->away && !job_worked, "one normal hour until work");
    s->action = ACT_WORK; on_shift = 1;
    for (int i = 0; i < 359; i++) clock_tick();
    CHECK(clock_min == 899 && cash == 15000 && child->away, "no early wage or school return");
    on_shift = 0; clock_tick();
    CHECK(clock_min == 900 && cash > 15000 && !child->away && child->grade == 66,
          "work pays and school ends together at 3 PM");
    int paid = cash; s->action = ACT_NONE;
    for (int i = 0; i < 90; i++) clock_tick();
    CHECK(cash == paid && child->grade == 66 && world_hours == 8, "one payment and grade per shift");
    job_none = 1; sim_skip_days(2);
    CHECK(day_count == 3 && world_midnights == 2 && clock_min == 480, "scripted skips process each midnight");
    rt_base = 1440 + 600; sim_rt_set(1); sim_speed = 3;
    for (vblanks = 0; vblanks < 3600; vblanks++) clock_tick();
    CHECK(clock_min == 600, "real time ignores accelerated speed");
    clock_tick(); CHECK(clock_min == 601, "real minute advances once");
    sim_skip_days(2);
    CHECK(clock_min == 601 && world_midnights == 2, "scripted skips respect real time");
    sim_rt_set(0); rt_base = 0; sim_speed = 1; day_count = clock_day = job_none = 0;
}
static void gait_checks(void) {
    int error = 0, jump = 0;
    for (int t=0; t<4096; ++t) {
        int yaw = yaw_towards(isin(t), -icos(t));
        int next = yaw_towards(isin(t+1), -icos(t+1));
        error = MAX(error, ABS(((yaw - t + 2048) & 4095) - 2048));
        jump = MAX(jump, ABS(((next - yaw + 2048) & 4095) - 2048));
    }
    CHECK(error <= 4 && jump <= 2, "full stick sweep stays continuous within 0.36 degrees");
    CHECK(yaw_towards(4096,-4096)==512 && yaw_towards(-4096,4096)==2560, "exact diagonals");
    Sim *s = reset();
    int z = s->z;
    sim_player_tank(4096,0,0);
    CHECK(s->z == z - WALK_SPEED && s->gait.phase > 0, "normal walking advances the stride");
    int full = s->gait.phase;
    s->gait.phase = 0;
    sim_player_tank(2048,0,0);
    CHECK(s->gait.phase > 0 && s->gait.phase < full, "partial stick shortens stride advance");
    CHECK(s->gait.amp < 4096, "partial stick limits swing");
    s->gait.phase = 0;
    sim_player_tank(-4096,0,1);
    CHECK(s->gait.phase > 4096-full && !s->gait.run, "backpedal reverses at walking pace");
    s->gait.phase = 0;
    sim_player_tank(4096,0,1);
    CHECK(s->gait.phase > full && s->gait.run, "running has a longer stride");
    // Both control modes push straight into the fixed edge of the lot.
    s->z = -SIM_RADIUS;
    s->yaw = 2048;
    for(int first=0; first<2; first++) {
        s->gait.amp=4096; s->gait.run=1; s->gait.phase=617;
        int x=s->x;
        for(int k=0;k<16;k++){
            if(first) sim_player_tank(4096,0,1);
            else sim_player_move(0,4096,1);
        }
        CHECK(s->x==x && s->z==-SIM_RADIUS, "blocked position is unchanged");
        CHECK(s->gait.phase==617 && !s->gait.amp && !s->gait.run, "no running in place");
    }
    sim_player_tank(0,50,0);
    CHECK(s->yaw==2098 && s->gait.amp>0 && !s->gait.run, "turn in place still animates");
    s->yaw=1536; s->gait.phase=0;
    int x=s->x;
    sim_player_move(2896,2896,0);
    CHECK(s->x>x && s->z==-SIM_RADIUS, "slide along the wall without crossing it");
    CHECK(s->gait.phase*WALK_SPEED==(s->x-x)*full, "only the unblocked axis advances the stride");
    s->yaw=0;
    sim_player_move(0,-4096,0);
    CHECK(s->z==-SIM_RADIUS-WALK_SPEED && s->gait.amp>0, "walk away immediately");
    for(int i=0;i<14;i++) sim_player_move(0,0,0);
    CHECK(!s->gait.amp && !s->gait.run, "release settles the stance");
}

// Exercise the real household save codec in memory. Other modes write
// no data here and read none back, keeping their blocks out of the test.
ArcRun arun; DogLook pet_dog;
int arcade_tix, fight_wins, fight_best, fight_champ, room_bx, room_by, room_until, job_bx, job_by;
void dog_random(DogLook *d, u32 seed){}
void arcade_save(void){} void arcade_load(void){}
void skate_reset(void){}
void band_save(void){} void band_load(int v){}
void gotchi_save(void){} void gotchi_load(int v){}
void traffic_save(void){} void traffic_load(int v){}
void realm_save(void){} void realm_load(int v){}
static u8 card[8192];
static int written, consumed;
void mcard_wput(const void *p, int n){
    assert(n>=0 && written+n<=sizeof card);
    memcpy(card+written,p,n); written+=n;
}
void mcard_rget(void *p, int n){
    assert(n>=0 && consumed+n<=written);
    memcpy(p,card+consumed,n); consumed+=n;
}
static void reload_household(void){
    Bore empty={0};
    written=consumed=0;
    sim_save();
    nsims=story_talks=0; tr_new_life();
    memset(sims,0,sizeof sims); memset(tr_pool,0,sizeof tr_pool);
    save_ver=save_format(); reloading=1;
    sim_load(&empty);
    reloading=0;
}
static void saved_conversation(void){
    Sim *a=reset(), *b=&sims[1];
    a->rel[1]=45; b->rel[0]=-30;
    begin_action(a,ACT_TALK,11,10); begin_action(b,ACT_TALK,10,10);
    a->talk_to=1; b->talk_to=0; complete(b);
    reload_household();
    CHECK(consumed==written && nsims==2 && story_talks==1,"one journal entry after reload");
    CHECK(a->rel[1]==58 && b->rel[0]==-17,"directional relationships persist");
    for(int i=0;i<2;i++){
        CHECK(sims[i].skill_char==6,"conversation practice persists");
        CHECK(sims[i].tr->ev[EV_CHATS]==1,"trait counter persists");
        CHECK(sims[i].action==ACT_NONE,"finished chat cannot replay on load");
    }
}
static void shift_handoff(void){
    for(int who=0;who<2;who++){
        reset(); player=who;
        Sim *worker=&sims[who],*other=&sims[1-who];
        worker->ai=SIM_MANUAL;
        other->ai=SIM_FREE;
        job_none=job_worked=job_level=job_strikes=clock_phase=story_paid=0;
        job_days_good=2; job_car=CAR_FACTORY; on_shift=1;
        clock_min=540; clock_day=day_count=1; sim_day_pct=sim_need_pct=100;sim_speed=1;
        paid_to=promoted=finished_work=-1;
        begin_action(worker,ACT_WORK,10,10);
        for(int n=0;n<60;n++){clock_tick();run_action(worker);}
        CHECK(job_worked==60,"one paid minute per compressed minute");
        take_control(1-who);
        begin_action(other,ACT_WORK,10,10);
        CHECK(other->action==ACT_NONE,"one household job cannot book two simultaneous shifts");
        if(other->action==ACT_WORK)release_action(other);
        int fun=worker->need[N_FUN];
        for(int n=0;n<90*120;n++){clock_tick();run_action(worker);}
        CHECK(clock_min==720 && worker->action==ACT_WORK && job_worked==180,"offscreen worker stays until end of shift without speeding the active resident");
        CHECK(fun-worker->need[N_FUN]==120*20,"work strain follows paid time, not frames");
        reload_household();
        CHECK(player==1-who && worker->action==ACT_WORK && job_worked==180,"midday reload restores worker, hours and control");
        for(int n=0;n<90*180;n++){clock_tick();if(worker->action==ACT_WORK)run_action(worker);}
        CHECK(clock_min==900 && job_worked==360 && cash==15960 && story_paid==1,"whole shift pays exactly once, including last minute");
        CHECK(worker->action==ACT_NONE && !other->action && paid_to==who && promoted==who && finished_work==who,"earned goals stay with the worker");
        CHECK(has_memory(worker,ML_PAYDAY) && !has_memory(other,ML_PAYDAY) && worker->tr->ev[EV_PROMOS]==1,"only worker remembers payday and promotion");
        reload_household();clock_minute();
        CHECK(cash==15960 && story_paid==1 && !worker->action && job_level==1,"saved paycheck does not repeat");
    }
    job_none=1;on_shift=0;
}
static void real_time_shift(void){
    Sim *worker=reset();
    job_car=CAR_FACTORY; job_none=job_worked=job_level=story_paid=0;
    job_days_good=job_strikes=0; on_shift=1; paid_to=-1;
    vblanks=rt_vb0=0; rt_base=2*1440+540; // Monday, 09:00
    sim_rt_set(1); clock_tick();
    begin_action(worker,ACT_WORK,10,10);
    for(int n=0;n<15;n++)clock_tick();
    CHECK(clock_min==540 && job_worked==15,"real-time active shift still compresses work");
    take_control(1);
    for(int n=0;n<15;n++)clock_tick();
    CHECK(job_worked==15,"offscreen worker earns no time from extra display steps");
    vblanks=120*rt_hz*60; clock_tick();
    CHECK(clock_min==660 && job_worked==135,"clock catch-up credits each elapsed working minute once");
    vblanks=360*rt_hz*60; clock_tick(); clock_tick();
    CHECK(clock_min==900 && paid_to==0 && story_paid==1 && cash==15960 && !worker->action,
          "real-time catch-up through closing caps pay and ends work once");
    sim_rt_set(0);rt_base=0;job_none=1;on_shift=0;
}
static void school_arrivals(void){
    Sim *p=reset(), *kid=&sims[1];
    kid->bore.stage=AG_CHILD;
    kid->ai=SIM_WAIT;
    nsims=3; sims[2]=*kid; sims[2].uid=3;
    school_go();
    floorMap[10][11]=FL_WATER;lifeMap[10][9]='W';
    lifeMap[11][10]='W'; world_touched();
    school_back();
    for(int i=1;i<nsims;i++){
        int x=sim_tile_x(&sims[i]),y=sim_tile_y(&sims[i]);
        CHECK(!sims[i].away && sims[i].ai==SIM_WAIT && sims[i].grade==66,"return keeps household orders and gives school credit");
        CHECK(world_walkable(x,y) && (x!=sim_tile_x(p)||y!=sim_tile_y(p)),"children arrive on dry floor, clear of the player");
        CHECK(i==1||x!=sim_tile_x(kid)||y!=sim_tile_y(kid),"returning siblings have separate landing spots");
    }
    school_back();CHECK(kid->grade==66,"school credit cannot repeat");
    school_go();sim_skip_days(2);
    CHECK(!kid->away&&!sims[2].away,"scripted travel cannot strand children at school");
}
int main(void) {
    household_orders(); self_care(); home_choices(); walking_clearance(); room_changes();
    gait_checks();
    pacing(); schedule();
    messages(); homework(); phone(); household(); social_choices(); conversations(); care_interruptions(); objects(); venue(); exits(); handoffs(); city_actions(); saved_conversation(); shift_handoff(); real_time_shift(); school_arrivals();
    printf("%s console actions: %d checks, %d failures\n", PORT, checks, failures);
    return failures != 0;
}
