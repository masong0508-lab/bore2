// Coarse, deterministic routine for the handheld's street-level citizens.
// No additional save state; stage numbers match STGN in main.c.
#pragma once
enum { DS_CIT_SLEEP, DS_CIT_HOME, DS_CIT_SCHOOL, DS_CIT_WORK, DS_CIT_OUT };
// Spawn and offscreen phone lookup must use the same age distribution.
static inline int ds_cit_stage(unsigned identity_hash) {
    unsigned r=identity_hash%100u;
    return r<16?2:r<30?3:r<86?4:5;
}
static inline int ds_cit_activity(unsigned id, int stage, int hour, int day) {
    int variant = (int)((id >> 1) % 6), weekend = day >= 5;
    int wake = stage == 5 ? 6 : stage <= 2 ? 7 : 6 + (variant & 1);
    int bed = stage <= 2 ? 20 : stage == 5 ? 21 : stage == 3 ? 22 : 23;
    if (hour < wake || hour >= bed) return DS_CIT_SLEEP;
    if (stage < 2) return DS_CIT_HOME;
    if (stage <= 3 && !weekend && hour >= 8 && hour < 14) return DS_CIT_SCHOOL;
    int from=9,to=bed-1;
    if (stage == 4 && variant >= 2 && day != (int)((id >> 4) % 7) && day != (int)(((id >> 4) + 1) % 7)) {
        int start = variant <= 3 ? 7 : 13, end = start + 7;
        if (hour >= start && hour < end) return DS_CIT_WORK;
        // Late workers do their errands before work; early workers go out after.
        from=start==7?end:8;to=start==7?bed-1:start;
    }else if(stage<=3){from=weekend?9:14;to=bed-1;}
    else if(stage==5){from=8+(variant&1);to=18+(variant&1);}
    // A stable identity/day plan replaces twelve-hour street wandering.
    // Use one contiguous 4-6 hour free-time block, with a staggered start.
    unsigned rhythm=id*0x9e3779b9u^(unsigned)(day+1)*0x85ebca6bu;
    rhythm^=rhythm>>16;rhythm*=0x7feb352du;rhythm^=rhythm>>15;
    int length=4+(int)(rhythm%3u),available=to-from;
    if(length>available)length=available;
    int delay=available-length,maxdelay=stage<=3?1:2;
    if(delay>maxdelay)delay=maxdelay;
    from+=(int)((rhythm>>8)%(unsigned)(delay+1));
    return hour>=from&&hour<from+length?DS_CIT_OUT:DS_CIT_HOME;
}
static inline const char *ds_cit_day_line(unsigned id, int stage, int hour, int day) {
    int activity = ds_cit_activity(id, stage, hour, day);
    if (activity == DS_CIT_WORK) return "Working my shift today.";
    if (activity == DS_CIT_SCHOOL) return "School is keeping me busy.";
    if (activity == DS_CIT_SLEEP) return "It's getting late for me.";
    if (activity == DS_CIT_HOME) return "Taking it easy today.";
    if (stage <= 3) return day >= 5 ? "No school! Time to play." : "Glad school is over.";
    if (stage == 5) return "Out for a little stroll.";
    if (hour < 12) return "Getting my errands done.";
    if (hour < 17) return "Enjoying some free time.";
    return "Heading home later.";
}
// All coordinates are in the patch's relative world units, not cells.
static inline int ds_cit_in_patch(int x, int y, int span) {
    return x >= -span && y >= -span && x < 2 * span && y < 2 * span;
}
static inline int ds_cit_incoming(int j, int dx, int dy) {
    int x = j % 3 - 1 + dx, y = j / 3 - 1 + dy;
    return x < -1 || x > 1 || y < -1 || y > 1;
}

// Visibility is queried by walking, rendering, traffic, social menus and
// speech bubbles. A resident's schedule changes only at hourly boundaries,
// or when a slot receives a different identity/stage.
typedef struct { int hour_key; unsigned short id; unsigned char stage,activity,valid; } DsCitRoutineCache;
static inline int ds_cit_activity_cached(DsCitRoutineCache *c,unsigned short id,int stage,int hour_key) {
    if(!c->valid || c->hour_key!=hour_key || c->id!=id || c->stage!=stage) {
        c->hour_key=hour_key;c->id=id;c->stage=(unsigned char)stage;
        c->activity=(unsigned char)ds_cit_activity(id,stage,hour_key%24,(hour_key/24)%7);c->valid=1;
    }
    return c->activity;
}
