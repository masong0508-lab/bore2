/* Shared read-only transfer view. PS1 draws this from CREATE.OVL;
 * other native ports retain the same renderer in their normal build.
 * The view and all referenced storage stay resident for this synchronous
 * draw call; the overlay never owns or changes controller/save state. */
#ifndef BORE2_LEGACY_DRAW_VIEW_H
#define BORE2_LEGACY_DRAW_VIEW_H
#include "legacy_import.h"
#include "legacy_archive.h"
#include "gfx.h"
#include "ui.h"
typedef struct {
    const LtPages *pages;
    const LtRecord *record;
    const LtArchive *archive;
    const char *text,*error;
    const uint8_t *family_slots,*family_archive;
    LegacyLookReport report;
    int mode,old,n,row,col,bad,household,repair,family_count;
} LegacyDrawView;
#ifdef BORE_LEGACY_DRAW_OVERLAY
extern const LegacyDrawView *legacy_draw_current;
#endif
#if !defined(BORE_LEGACY_DRAW_OVERLAY) || defined(BORE_LEGACY_DRAW_IMPLEMENTATION)
static void legacy_draw_render(const LegacyDrawView*v){
    char b[80];
    gfx_set_clear(188,204,222);gfx_camera_update();ui_backdrop();
    int top=ui_window(12,12,296,216,v->household==2?"RESTORE FAMILY LINKS":"IMPORT FROM BORE",IC_PEOPLE);
    if(v->mode==4||v->mode==5){
        if(!v->family_count){ui_textfit(24,top+20,272,"IMPORT EVERY EXACT FULL MEMBER CARD",UI_BLUE2);ui_hints(160,top+179,"O BACK",1);return;}
        ui_textfit(24,top+4,272,v->mode==5?"CONFIRM: REPLACE GROUP DAILY SCORES":"MATCH ORIGINAL CARD TO CURRENT BORE",UI_BLUE2);
        for(int i=0;i<v->family_count;i++){
            const LtRecord*card=legacy_archive_at(v->archive,v->family_archive[i]);
            int y=top+20+i*15,slot=v->family_slots[i],on=i==v->row&&v->mode==4;
            ui_round(22,y,276,14,3,on?UI_HILITE:UI_PANEL,on?UI_BLUE2:UI_CARD,0);
            snprintf(b,sizeof b,"%d %s",i+1,card?card->first:"MISSING");ui_textfit(28,y+3,110,b,UI_INK);
            if(slot<nsims){snprintf(b,sizeof b,"%s %s",sims[slot].bore.first,sims[slot].bore.last);ui_textfit(150,y+3,140,b,UI_INK);}
            else ui_textfit(150,y+3,140,"UNMATCHED",UI_SOFT);
        }
        ui_textfit(24,top+145,272,v->error?v->error:"PARENTS / PARTNERS / DAILY SCORES",UI_BLUE2);
        ui_textfit(24,top+158,272,"OTHER ORIGINAL HISTORY IS NOT APPLIED",UI_SOFT);
        ui_hints(160,top+179,v->mode==5?"X APPLY|O BACK":"D PAD MATCH|X REVIEW|O BACK",1);return;
    }
    if(v->mode==3){
        ui_text(24,top+5,1,"CHECK OR REPLACE A SINGLE PAGE",UI_BLUE2);
        ui_textfit(24,top+18,272,"SELECT A PAGE. THE OTHERS STAY SAVED.",UI_SOFT);
        for(int i=0;i<v->pages->total;i++){
            int x=24+(i%2)*138,y=top+35+(i/2)*20;
            int have=(v->pages->seen>>i)&1,on=i==v->repair;
            ui_round(x,y,132,18,4,on?UI_HILITE:UI_PANEL,on?UI_BLUE2:UI_CARD,0);
            snprintf(b,sizeof b,"PAGE %d  %s",i+1,have?"KEPT":"MISSING");
            ui_textfit(x+5,y+5,122,b,on?UI_BLUE2:UI_INK);
        }
        ui_textfit(24,top+158,272,"X REMOVES THIS PAGE FOR RE-ENTRY",UI_INK);
        ui_hints(160,top+179,"X REPLACE|O BACK",1);
        return;
    }
    if(v->mode==2){
        ui_text(24,top+4,1,v->old?"OLD CREATURE CODE":"FULL LEGACY CHARACTER",UI_BLUE2);
        snprintf(b,sizeof b,"%s %s",v->record->first,v->record->last);
        ui_textfit(24,top+19,270,b,UI_INK);
        snprintf(b,sizeof b,"%s  /  %s",look_stage_name(v->record->stage),look_asp_name(v->record->asp));
        ui_textfit(24,top+33,270,b,UI_INK);
        snprintf(b,sizeof b,"LOOK ADJUSTMENTS: %u   UNMAPPED: %u",v->report.changed,v->report.unsupported);
        ui_textfit(24,top+48,270,b,UI_SOFT);
        ui_text(24,top+63,1,"VOICE, GENDER AND EXTRA SLIDERS: NOT YET",UI_SOFT);
        if(v->record->present&LT_SKILLS){
            static const char*const nm[]={"COOKING","LOGIC","BODY","CHARISMA","CREATIVITY"};
            for(int i=0;i<5;i++){
                snprintf(b,sizeof b,"%s: %u/10",nm[i],lt_skill_convert(v->record->skills[i],0)/400);
                ui_text(24,top+77+11*i,1,b,UI_INK);
            }
        }else ui_text(24,top+83,1,"NO SKILL DATA ON THIS CARD",UI_SOFT);
        ui_text(24,top+135,1,"NEEDS / AGE / 5 SKILLS / METER IF PRESENT",UI_INK);
        ui_textfit(24,top+147,272,v->household?"NEW HOUSEMATE / NO OLD CASH OR REWARDS":"SOURCE HISTORY SAVED WITH NEW LIFE",UI_SOFT);
        ui_textfit(24,top+159,272,v->error?v->error:v->household?"NO FAMILY LINKS ARE ASSUMED":"CHANGING DRAFT CLEARS PENDING STATS",UI_SOFT);
        ui_hints(160,top+179,v->household?"X ADD RESIDENT|O BACK":"X IMPORT DRAFT|O BACK",1);return;
    }
    snprintf(b,sizeof b,v->old?"A/B/C SHARE CODE  %d/128":"LEGACY PAGE  %d/50",v->n);
    ui_text(24,top+4,1,b,UI_BLUE2);
    if(!v->old){
        int have=0;for(int i=0;i<LT_PAGES;i++)have+=(v->pages->seen>>i)&1;
        snprintf(b,sizeof b,"PAGES RECEIVED %d / %d",have,v->pages->total);
        ui_text(24,top+17,1,b,UI_SOFT);
    }else ui_text(24,top+17,1,"LOOK AND PERSONALITY ONLY",UI_SOFT);
    ui_round(22,top+31,276,42,4,UI_WHITE,UI_PANEL,0);
    int begin=v->n>60?((v->n-1)/20-2)*20:0;
    for(int i=begin;i<v->n;){
        int n=0,start=i;while(i<v->n&&i-start<20){b[n++]=v->text[i++];if((i-start)%4==0&&i<v->n&&i-start<20)b[n++]=' ';}
        b[n]=0;ui_text(28,top+35+((start-begin)/20)*11,1,b,UI_INK);
    }
    if(v->bad)ui_textfit(24,top+76,272,v->error?v->error:v->bad==4?"POSSIBLE DUPLICATE OR FULL HISTORY":v->bad==3?"BABY IMPORT NOT YET SUPPORTED":v->bad==2?"SET CHECK FAILED. R1 CHECK PAGES":"CHECK CODE / PAGE GROUP",UI_BLUE2);
    else ui_text(24,top+76,1,"ENTER PAGES IN ANY ORDER",UI_SOFT);
    for(int row=0;row<4;row++)for(int col=0;col<8;col++){
        int x=25+col*34,y=top+88+row*18,on=row==v->row&&col==v->col;
        ui_round(x,y,30,16,3,on?UI_BLUE:UI_PANEL,on?UI_BLUE2:UI_HILITE,0);
        char k[2]={lt_alphabet[row*8+col],0};ui_textc(x+15,y+5,1,k,on?UI_WHITE:UI_INK);
    }
    ui_textfit(24,top+164,272,v->old?"L1 FULL CARDS   TRI CLEAR ALL":v->household==2?"ENTER RELATIONSHIP COMPANION PAGES":v->household?"R1 CHECK PAGES   TRI CLEAR ALL":"L1 OLD / FULL   R1 CHECK PAGES",UI_SOFT);
    ui_hints(160,top+180,"X TYPE|SQ DELETE|START CHECK|O CANCEL",1);
}

#endif
#endif
