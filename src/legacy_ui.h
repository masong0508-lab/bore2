/* Creator-local transfer input. No new save format or network dependency.
 * The original card remains authoritative for fields not mapped to live
 * sequel data. Complete and validate all pages before editing the draft. */
#include "legacy_family_ops.h"
#include "legacy_draw_view.h"
#ifdef BORE_LEGACY_DRAW_OVERLAY
const LegacyDrawView *legacy_draw_current;
const LegacyFamilyRequest *legacy_family_current;
#endif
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
static int li_open_draw_overlay(void){
#ifdef BORE_LEGACY_DRAW_OVERLAY
    /* Never replace a live overlay. CREATE already draws the founder
       importer; household entry opens its renderer from ordinary life. */
    if(ovl)return 0;
    ovl=ovl_load("CREATE.OVL");if(!ovl)return 0;
#endif
    return 1;
}
static void li_open_household(void){
    const char*why=sim_legacy_admission();
    if(why){sim_note(why);audio_voice(VOICE_NAH);state=ST_LIFE;return;}
    if(legacy_archive_count(&legacy_origin)>=LT_ARCHIVE_MAX){
        sim_note("LEGACY HISTORY IS FULL");audio_voice(VOICE_NAH);state=ST_LIFE;return;
    }
    if(!li_open_draw_overlay()){audio_voice(VOICE_NAH);state=ST_LIFE;return;}
    li_reset();li_mode=1;li_household=1;state=ST_LEGACY_ADD;
}
/* Scope 2 reuses the same page-entry buffer. No additional archived
 * household copy: the exact full cards are looked up in world history. */
static void li_open_family(void){
    const char*why=sim_legacy_family_admission();
    if(!why&&legacy_archive_count(&legacy_origin)<2)why="IMPORT EVERY FULL MEMBER CARD FIRST";
    if(why){sim_note(why);audio_voice(VOICE_NAH);state=ST_LIFE;return;}
    if(!li_open_draw_overlay()){audio_voice(VOICE_NAH);state=ST_LIFE;return;}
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
static int li_family_dispatch(const LegacyFamilyRequest*r){
#ifdef BORE_LEGACY_DRAW_OVERLAY
    if(!ovl||!ovl->update||legacy_family_current)return LHP_INVALID;
    legacy_family_current=r;
    int result=ovl->update(0,0,0);
    legacy_family_current=0;
    return result;
#else
    return legacy_family_execute(r);
#endif
}
static int li_family_read(LhHouse*h,const LtRecord**cards){
    LegacyFamilyRequest r={.op=LF_READ,.pages=&li_pages,.house=h,.archive=&legacy_origin,.cards=cards};
    return li_family_dispatch(&r);
}
static int li_family_match(const LtRecord*card,const Sim*resident){
    LegacyFamilyRequest r={.op=LF_MATCH,.card=card,.resident=resident};
    return li_family_dispatch(&r)==1;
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
                if(!at||li_family_match(card,&sims[at-1]))break;
            }
            li_family_slots[li_row]=at?(u8)(at-1):255;li_error=0;
        }
    }
    if(!(pr&PAD_CROSS))return;
    const char*why=sim_legacy_family_admission();
    if(why){li_error=why;return;}
    LhHouse h;const LtRecord*cards[LH_N];int status=li_family_read(&h,cards);
    if(status!=LHP_OK){li_error=li_family_error(status);return;}
    LegacyFamilyRequest r={.op=LF_APPLY,.house=&h,.cards=cards,.slots=li_family_slots,.residents=sims,.count=nsims,.apply=li_mode==5};
    status=li_family_dispatch(&r);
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
static void li_update_core(int pr){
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
static void li_update(int pr){
#ifdef BORE_LEGACY_DRAW_OVERLAY
    int household=state==ST_LEGACY_ADD;
#endif
    li_update_core(pr);
#ifdef BORE_LEGACY_DRAW_OVERLAY
    if(household&&state!=ST_LEGACY_ADD&&ovl){ovl=0;ovl_leave();}
#endif
}
static void li_draw(void){
    LegacyDrawView v={
      .pages=&li_pages,.record=&li_record,.archive=&legacy_origin,
      .text=li_text,.error=li_error,.family_slots=li_family_slots,.family_archive=li_family_archive,.report=li_report,
      .mode=li_mode,.old=li_old,.n=li_n,.row=li_row,.col=li_col,.bad=li_bad,
      .household=li_household,.repair=li_repair,.family_count=li_family_count
    };
#ifdef BORE_LEGACY_DRAW_OVERLAY
    if(!ovl)return;
    legacy_draw_current=&v;ovl->draw();legacy_draw_current=0;
#else
    legacy_draw_render(&v);
#endif
}
