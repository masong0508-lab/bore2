/* Creator-local transfer input. No new save format or network dependency.
 * The original card remains authoritative for fields not mapped to live
 * sequel data. Complete and validate all pages before editing the draft. */
#include "legacy_family_apply.h"
static LtPages li_pages;
static LtRecord li_record;
/* A new preview may be cancelled without losing the earlier accepted card. */
static LtRecord li_accepted;
static char li_text[129];
static int li_mode,li_old,li_n,li_row,li_col,li_bad,li_pending,li_changed,li_household;
static const char *li_error;
static int li_repair;
static uint8_t li_family_slots[LH_N],li_family_archive[LH_N],li_family_count;
/* The paused matching view keeps only archive indices; the original page
 * buffer is still authoritative and is revalidated on both confirmations. */
static uint32_t li_key;
static LegacyLookReport li_report;
static void li_reset(void){
    li_mode=li_old=li_n=li_row=li_col=li_bad=li_pending=li_changed=li_household=0;
    li_error=0;li_repair=0;li_family_count=0;
    li_text[0]=0;memset(&li_pages,0,sizeof li_pages);
}
static void li_check_draft(void){
    if(li_pending&&li_key!=legacy_draft_key(&edit)){li_pending=0;li_changed=1;}
}
static void li_finish_life(void){
    li_check_draft();
    legacy_archive_clear(&legacy_origin);
    if(li_pending&&!life_story&&nsims>0){
        legacy_apply_life(&li_accepted,&sims[0],sim_stage_len(sims[0].bore.stage));
        legacy_archive_keep(&legacy_origin,&li_accepted);
    }
    li_reset();
}
static void li_open(void){
    li_household=0;li_error=0;
    li_mode=1;li_old=li_n=li_row=li_col=li_bad=0;
    li_text[0]=0;memset(&li_pages,0,sizeof li_pages);
}
static void li_open_household(void){
    const char*why=sim_legacy_admission();
    if(why){sim_note(why);audio_voice(VOICE_NAH);state=ST_LIFE;return;}
    if(legacy_archive_count(&legacy_origin)>=LT_ARCHIVE_MAX){
        sim_note("LEGACY HISTORY IS FULL");audio_voice(VOICE_NAH);state=ST_LIFE;return;
    }
    li_reset();li_mode=1;li_household=1;state=ST_LEGACY_ADD;
}
/* Scope 2 reuses the same page-entry buffer. No additional archived
 * household copy: the exact full cards are looked up in world history. */
static void li_open_family(void){
    const char*why=sim_legacy_family_admission();
    if(!why&&legacy_archive_count(&legacy_origin)<2)why="IMPORT EVERY FULL MEMBER CARD FIRST";
    if(why){sim_note(why);audio_voice(VOICE_NAH);state=ST_LIFE;return;}
    li_reset();li_mode=1;li_household=2;state=ST_LEGACY_ADD;
}
static const char*li_family_error(int status){
    switch(status){
    case LHP_CARD:return "IMPORT EVERY EXACT FULL MEMBER CARD";
    case LHP_CAPACITY:return "FAMILY MEMBERS STILL MISSING";
    case LF_SLOT:return "MATCH EACH MEMBER TO A DIFFERENT BORE";
    case LF_IDENTITY:return "RESIDENT NO LONGER MATCHES THIS CARD";
    case LF_EXISTING_LINK:return "EXISTING FAMILY LINK WOULD CONFLICT";
    case LHP_AGE:return "INCOMPATIBLE PARENT OR PARTNER AGE";
    default:return "FAMILY LINKS NEED REVIEW";
    }
}
static int li_family_read(LhHouse*h,const LtRecord**cards){
    if(!lh_complete(&li_pages,h))return LHP_INVALID;
    return legacy_family_records(h,&legacy_origin,cards);
}
static void li_family_update(int pr){
    if(!pr)return;  // idle frames do not parse packets or hash archive records
    if(pr&PAD_CIRCLE){li_mode=li_mode==5?4:1;li_error=0;return;}
    if(!li_family_count)return;
    if(li_mode==4){
        if(pr&PAD_UP)li_row=(li_row+li_family_count-1)%li_family_count;
        if(pr&PAD_DOWN)li_row=(li_row+1)%li_family_count;
        if(pr&(PAD_LEFT|PAD_RIGHT)){
            const LtRecord*card=legacy_archive_at(&legacy_origin,li_family_archive[li_row]);
            if(!card){li_error=li_family_error(LHP_CARD);return;}
            int at=li_family_slots[li_row]==255?0:li_family_slots[li_row]+1;
            for(int k=0;k<=nsims;k++){
                at=(at+(pr&PAD_LEFT?nsims:1))%(nsims+1);
                if(!at||legacy_family_identity(card,&sims[at-1]))break;
            }
            li_family_slots[li_row]=at?(u8)(at-1):255;li_error=0;
        }
    }
    if(!(pr&PAD_CROSS))return;
    const char*why=sim_legacy_family_admission();
    if(why){li_error=why;return;}
    LhHouse h;const LtRecord*cards[LH_N];int status=li_family_read(&h,cards);
    if(status!=LHP_OK){li_error=li_family_error(status);return;}
    status=legacy_family_apply_refs(&h,cards,h.count,li_family_slots,sims,nsims,li_mode==5);
    if(status!=LHP_OK){li_error=li_family_error(status);return;}
    if(li_mode==4){li_mode=5;li_error=0;return;}
    li_reset();state=ST_LIFE;sim_note("FAMILY LINKS RESTORED. SAVE YOUR WORLD.");audio_voice(VOICE_MOVE_YES);
}
static int li_add_resident(void){
    if(!legacy_archive_can_add(&legacy_origin,&li_record)){
        li_error="POSSIBLE DUPLICATE OR FULL HISTORY";return 0;
    }
    const char*why=sim_legacy_admission();
    if(why){li_error=why;return 0;}
    Bore newcomer={0};
    legacy_apply_draft(&li_record,&newcomer,1);
    int i=sim_legacy_add(&newcomer);
    if(i<0){look_release(&newcomer);li_error="NO SAFE HOUSEHOLD ARRIVAL";return 0;}
    legacy_apply_life(&li_record,&sims[i],sim_stage_len(sims[i].bore.stage));
    legacy_archive_add(&legacy_origin,&li_record);
    li_reset();state=ST_LIFE;
    sim_note("YOUR ORIGINAL BORE MOVED IN");audio_voice(VOICE_MOVE_YES);
    return 1;
}
static void li_submit(void){
    LtRecord candidate;
    if(li_old){
        if(!lt_read_share(li_text,&candidate)){li_bad=1;return;}
    }else{
        if(!lt_page_add(&li_pages,li_text)){li_bad=1;return;}
        li_n=0;li_text[0]=0;li_bad=0;
        if(li_pages.seen!=(1u<<li_pages.total)-1)return;
        if(li_household==2){
            LhHouse h;const LtRecord*cards[LH_N];int status=li_family_read(&h,cards);
            if(status!=LHP_OK){li_bad=2;li_error=li_family_error(status);return;}
            for(int i=0;i<h.count;i++){
                int j=0,n=legacy_archive_count(&legacy_origin);
                while(j<n&&legacy_archive_at(&legacy_origin,j)!=cards[i])j++;
                if(j==n){li_bad=2;li_error=li_family_error(LHP_CARD);return;}
                li_family_archive[i]=(u8)j;
            }
            li_family_count=h.count;
            li_bad=0;li_error=0;li_mode=4;li_row=0;
            memset(li_family_slots,255,sizeof li_family_slots);return;
        }
        if(!lt_complete(&li_pages,&candidate)){li_bad=2;return;}
    }
    if(!legacy_can_lead(&candidate)){li_bad=3;return;}
    if(li_household&&!legacy_archive_can_add(&legacy_origin,&candidate)){li_bad=4;return;}
    /* The temporary draft holds no allocated texture. Mapping only reads
       look tables and age rules; the existing creator stays intact. */
    Bore sample={0};
    li_report=legacy_map(&candidate,&sample);
    li_record=candidate;li_bad=0;li_error=0;li_mode=2;
}
static void li_update(int pr){
    if(li_mode==4||li_mode==5){li_family_update(pr);return;}
    if(li_mode==3){
        /* A valid individual page may have been copied from the wrong
           card, or a full set failed its packet check. Replace only the
           chosen page; keep every other page and the accepted draft. */
        int total=li_pages.total;
        if(!total||total>LT_PAGES){li_mode=1;return;}
        if(pr&PAD_CIRCLE){li_mode=1;return;}
        if(pr&(PAD_LEFT|PAD_UP))li_repair=(li_repair+total-1)%total;
        if(pr&(PAD_RIGHT|PAD_DOWN))li_repair=(li_repair+1)%total;
        if(pr&PAD_CROSS){
            li_pages.seen&=(uint16_t)~(1u<<li_repair);
            memset(li_pages.data+li_repair*LT_PAYLOAD,0,LT_PAYLOAD);
            if(!li_pages.seen){memset(&li_pages,0,sizeof li_pages);}
            li_mode=1;li_n=li_bad=0;li_text[0]=0;li_error=0;
        }
        return;
    }
    if(li_mode==2){
        if(pr&PAD_CIRCLE){li_mode=1;return;}
        if(pr&PAD_CROSS){
            if(li_household){li_add_resident();return;}
            li_report=legacy_apply_draft(&li_record,&edit,!li_old);
            li_pending=!li_old;li_accepted=li_record;li_key=legacy_draft_key(&edit);li_changed=0;
            li_mode=0;cas_go=0;
        }
        return;
    }
    if(pr&PAD_CIRCLE){if(li_household){li_reset();state=ST_PAUSE;}else li_mode=0;return;}
    if((pr&PAD_R1)&&!li_old&&li_pages.total){li_mode=3;li_repair=0;return;}
    if((pr&PAD_L1)&&!li_household){
        li_old^=1;li_n=0;li_text[0]=0;li_bad=0;memset(&li_pages,0,sizeof li_pages);return;
    }
    if(pr&PAD_UP)li_row=(li_row+3)%4;
    if(pr&PAD_DOWN)li_row=(li_row+1)%4;
    if(pr&PAD_LEFT)li_col=(li_col+7)%8;
    if(pr&PAD_RIGHT)li_col=(li_col+1)%8;
    if(pr&PAD_SQUARE){if(li_n)li_text[--li_n]=0;li_bad=0;}
    if(pr&PAD_TRIANGLE){li_n=0;li_text[0]=0;li_bad=0;memset(&li_pages,0,sizeof li_pages);}
    if(pr&PAD_CROSS){
        int cap=li_old?128:LT_PAGE_CHARS;
        if(li_n<cap){li_text[li_n++]=lt_alphabet[li_row*8+li_col];li_text[li_n]=0;li_bad=0;}
    }
    if(pr&PAD_START)li_submit();
}
static void li_draw(void){
    char b[80];
    gfx_set_clear(188,204,222);gfx_camera_update();ui_backdrop();
    int top=ui_window(12,12,296,216,li_household==2?"RESTORE FAMILY LINKS":"IMPORT FROM BORE",IC_PEOPLE);
    if(li_mode==4||li_mode==5){
        if(!li_family_count){ui_textfit(24,top+20,272,li_family_error(LHP_CARD),UI_BLUE2);ui_hints(160,top+179,"O BACK",1);return;}
        ui_textfit(24,top+4,272,li_mode==5?"CONFIRM: REPLACE GROUP DAILY SCORES":"MATCH ORIGINAL CARD TO CURRENT BORE",UI_BLUE2);
        for(int i=0;i<li_family_count;i++){
            const LtRecord*card=legacy_archive_at(&legacy_origin,li_family_archive[i]);
            int y=top+20+i*15,slot=li_family_slots[i],on=i==li_row&&li_mode==4;
            ui_round(22,y,276,14,3,on?UI_HILITE:UI_PANEL,on?UI_BLUE2:UI_CARD,0);
            snprintf(b,sizeof b,"%d %s",i+1,card?card->first:"MISSING");ui_textfit(28,y+3,110,b,UI_INK);
            if(slot<nsims){snprintf(b,sizeof b,"%s %s",sims[slot].bore.first,sims[slot].bore.last);ui_textfit(150,y+3,140,b,UI_INK);}
            else ui_textfit(150,y+3,140,"UNMATCHED",UI_SOFT);
        }
        ui_textfit(24,top+145,272,li_error?li_error:"PARENTS / PARTNERS / DAILY SCORES",UI_BLUE2);
        ui_textfit(24,top+158,272,"OTHER ORIGINAL HISTORY IS NOT APPLIED",UI_SOFT);
        ui_hints(160,top+179,li_mode==5?"X APPLY|O BACK":"D PAD MATCH|X REVIEW|O BACK",1);return;
    }
    if(li_mode==3){
        ui_text(24,top+5,1,"CHECK OR REPLACE A SINGLE PAGE",UI_BLUE2);
        ui_textfit(24,top+18,272,"SELECT A PAGE. THE OTHERS STAY SAVED.",UI_SOFT);
        for(int i=0;i<li_pages.total;i++){
            int x=24+(i%2)*138,y=top+35+(i/2)*20;
            int have=(li_pages.seen>>i)&1,on=i==li_repair;
            ui_round(x,y,132,18,4,on?UI_HILITE:UI_PANEL,on?UI_BLUE2:UI_CARD,0);
            snprintf(b,sizeof b,"PAGE %d  %s",i+1,have?"KEPT":"MISSING");
            ui_textfit(x+5,y+5,122,b,on?UI_BLUE2:UI_INK);
        }
        ui_textfit(24,top+158,272,"X REMOVES THIS PAGE FOR RE-ENTRY",UI_INK);
        ui_hints(160,top+179,"X REPLACE|O BACK",1);
        return;
    }
    if(li_mode==2){
        ui_text(24,top+4,1,li_old?"OLD CREATURE CODE":"FULL LEGACY CHARACTER",UI_BLUE2);
        snprintf(b,sizeof b,"%s %s",li_record.first,li_record.last);
        ui_textfit(24,top+19,270,b,UI_INK);
        snprintf(b,sizeof b,"%s  /  %s",look_stage_name(li_record.stage),look_asp_name(li_record.asp));
        ui_textfit(24,top+33,270,b,UI_INK);
        snprintf(b,sizeof b,"LOOK ADJUSTMENTS: %u   UNMAPPED: %u",li_report.changed,li_report.unsupported);
        ui_textfit(24,top+48,270,b,UI_SOFT);
        ui_text(24,top+63,1,"VOICE, GENDER AND EXTRA SLIDERS: NOT YET",UI_SOFT);
        if(li_record.present&LT_SKILLS){
            static const char*const nm[]={"COOKING","LOGIC","BODY","CHARISMA","CREATIVITY"};
            for(int i=0;i<5;i++){
                snprintf(b,sizeof b,"%s: %u/10",nm[i],lt_skill_convert(li_record.skills[i],0)/400);
                ui_text(24,top+77+11*i,1,b,UI_INK);
            }
        }else ui_text(24,top+83,1,"NO SKILL DATA ON THIS CARD",UI_SOFT);
        ui_text(24,top+135,1,"NEEDS / AGE / 5 SKILLS / METER IF PRESENT",UI_INK);
        ui_textfit(24,top+147,272,li_household?"NEW HOUSEMATE / NO OLD CASH OR REWARDS":"SOURCE HISTORY SAVED WITH NEW LIFE",UI_SOFT);
        ui_textfit(24,top+159,272,li_error?li_error:li_household?"NO FAMILY LINKS ARE ASSUMED":"CHANGING DRAFT CLEARS PENDING STATS",UI_SOFT);
        ui_hints(160,top+179,li_household?"X ADD RESIDENT|O BACK":"X IMPORT DRAFT|O BACK",1);return;
    }
    snprintf(b,sizeof b,li_old?"A/B/C SHARE CODE  %d/128":"LEGACY PAGE  %d/50",li_n);
    ui_text(24,top+4,1,b,UI_BLUE2);
    if(!li_old){
        int have=0;for(int i=0;i<LT_PAGES;i++)have+=(li_pages.seen>>i)&1;
        snprintf(b,sizeof b,"PAGES RECEIVED %d / %d",have,li_pages.total);
        ui_text(24,top+17,1,b,UI_SOFT);
    }else ui_text(24,top+17,1,"LOOK AND PERSONALITY ONLY",UI_SOFT);
    ui_round(22,top+31,276,42,4,UI_WHITE,UI_PANEL,0);
    int begin=li_n>60?((li_n-1)/20-2)*20:0;
    for(int i=begin;i<li_n;){
        int n=0,start=i;while(i<li_n&&i-start<20){b[n++]=li_text[i++];if((i-start)%4==0&&i<li_n&&i-start<20)b[n++]=' ';}
        b[n]=0;ui_text(28,top+35+((start-begin)/20)*11,1,b,UI_INK);
    }
    if(li_bad)ui_textfit(24,top+76,272,li_error?li_error:li_bad==4?"POSSIBLE DUPLICATE OR FULL HISTORY":li_bad==3?"BABY IMPORT NOT YET SUPPORTED":li_bad==2?"SET CHECK FAILED. R1 CHECK PAGES":"CHECK CODE / PAGE GROUP",UI_BLUE2);
    else ui_text(24,top+76,1,"ENTER PAGES IN ANY ORDER",UI_SOFT);
    for(int row=0;row<4;row++)for(int col=0;col<8;col++){
        int x=25+col*34,y=top+88+row*18,on=row==li_row&&col==li_col;
        ui_round(x,y,30,16,3,on?UI_BLUE:UI_PANEL,on?UI_BLUE2:UI_HILITE,0);
        char k[2]={lt_alphabet[row*8+col],0};ui_textc(x+15,y+5,1,k,on?UI_WHITE:UI_INK);
    }
    ui_textfit(24,top+164,272,li_old?"L1 FULL CARDS   TRI CLEAR ALL":li_household==2?"ENTER RELATIONSHIP COMPANION PAGES":li_household?"R1 CHECK PAGES   TRI CLEAR ALL":"L1 OLD / FULL   R1 CHECK PAGES",UI_SOFT);
    ui_hints(160,top+180,"X TYPE|SQ DELETE|START CHECK|O CANCEL",1);
}
