// One readable message at a time in the live view. New arrivals queue
// behind the current message, with room for a full sim_note batch.
#pragma once
#include <string.h>

enum { FEED_SLOTS=4 };
typedef struct {
    char text[FEED_SLOTS][32];
    unsigned start;
    int count;
} LifeFeed;

static inline void feed_advance(LifeFeed *f,unsigned now,unsigned duration) {
    if(!f->count)return;
    unsigned age=now-f->start;
    if(age<duration)return;
    // Don't play back old news on returning from a long menu visit.
    if(age>=duration*FEED_SLOTS)f->count=0;
    else if(--f->count)memmove(f->text,f->text+1,f->count*sizeof f->text[0]);
    f->start=now;
}
static inline void feed_push(LifeFeed *f,const char *text,unsigned now) {
    if(!text[0])return;
    for(int i=0;i<f->count;i++)if(!strncmp(f->text[i],text,31)){
        if(!i && f->count==1)f->start=now;
        return;
    }
    if(!f->count)f->start=now;
    if(f->count==FEED_SLOTS){
        // Keep the visible item and the most recent pending updates.
        memmove(f->text+1,f->text+2,(FEED_SLOTS-2)*sizeof f->text[0]);
        --f->count;
    }
    strncpy(f->text[f->count],text,31);
    f->text[f->count++][31]=0;
}
