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

// Projected speech and signs share the space between the two HUD rows.
// Never move a tail away from its speaker to make another label fit.
enum { LIFE_LABEL_CAP=2 };
typedef struct { short x,y,right,bottom; } LifeBox;
typedef struct {
    LifeBox shown[LIFE_LABEL_CAP];
    int count,top,bottom;
} LifeLabels;
static inline int life_label_claim(LifeLabels *labels,int x,int y,int w,int h) {
    if(labels->count>=LIFE_LABEL_CAP || x<8 || x+w>312 ||
       y<labels->top || y+h>labels->bottom)return 0;
    for(int i=0;i<labels->count;i++){
        const LifeBox *b=&labels->shown[i];
        if(x<b->right+2 && x+w+2>b->x && y<b->bottom+2 && y+h+2>b->y)return 0;
    }
    labels->shown[labels->count++]=(LifeBox){x,y,x+w,y+h};
    return 1;
}
