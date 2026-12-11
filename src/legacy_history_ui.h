/* World-level original-founder history. The currently selected Sim
 * above may be someone else; label the source name on every page. */
static int legacy_history_page,legacy_history_index;
static void legacy_history_draw(const LtRecord*r,int y){
    char b[64];
    static const char*const tabs[]={"ORIGINAL BORE / IDENTITY","ORIGINAL BORE / SKILL POINTS","ORIGINAL BORE / LIFETIME STATS"};
    int page=legacy_history_page%3;
    ui_section(12,y,294,tabs[page]);
    snprintf(b,sizeof b,"%d/%d  %s %s  P%d",legacy_history_index+1,legacy_archive_count(&legacy_origin),r->first,r->last,page+1);
    ui_textfit(12,y+12,294,b,UI_BLUE2);
    if(page==0){
        snprintf(b,sizeof b,"%s / DAY %u",look_stage_name(r->stage),(unsigned)r->age+1);
        ui_text(12,y+25,1,b,UI_INK);
        snprintf(b,sizeof b,"ASPIRATION: %s",look_asp_name(r->asp));
        ui_textfit(12,y+37,294,b,UI_INK);
        if(r->present&LT_EFFECTS){
            snprintf(b,sizeof b,"SOURCE DNA %u  /  REWARD PTS %u",(unsigned)r->dna,(unsigned)r->aspiration_points);
            ui_textfit(12,y+49,294,b,UI_INK);
            static const char*const jobs[]={"ENTERTAINMENT","SLACKER","ATHLETIC","BUSINESS","CRIMINAL","MILITARY","EDUCATION","FOOD","SKATING"};
            snprintf(b,sizeof b,"CAREER: %s",r->unemployed?"UNEMPLOYED":jobs[r->job]);
            ui_textfit(12,y+61,294,b,UI_INK);
            if(!r->unemployed){
                snprintf(b,sizeof b,"SOURCE LEVEL %u / BRANCH %c",(unsigned)r->rank+1,r->branch?'B':'A');
                ui_text(12,y+73,1,b,UI_INK);
            }
            static const char*const ab[]={"SPEED","JUMP","GRIP","STYLE","STAMINA"};
            for(int i=0;i<5;i++){
                int x=12+(i%3)*98,yy=y+88+(i/3)*13;
                snprintf(b,sizeof b,"%s %u",ab[i],(unsigned)r->ability[i]);
                ui_textfit(x,yy,96,b,UI_INK);
            }
        }else ui_text(12,y+52,1,"NO ACTIVE-LIFE EFFECT DATA ON CARD",UI_SOFT);
    }else if(page==1){
        static const char*const names[]={"COOKING","LOGIC","BODY","CHARISMA","CREATIVITY","GRINDING","AIR TRICKS","BALANCE","SKATING"};
        if(!(r->present&LT_SKILLS))ui_text(12,y+30,1,"NO SKILL DATA ON THIS CARD",UI_SOFT);
        else for(int i=0;i<9;i++){
            int yy=y+26+i*10;
            ui_textfit(12,yy,106,names[i],UI_INK);
            snprintf(b,sizeof b,"%u",(unsigned)r->skills[i]);
            ui_text(122,yy,1,b,UI_INK);
            if(i<5){
                snprintf(b,sizeof b,"IMPORTED LV %u",lt_skill_convert(r->skills[i],0)/400);
                ui_textfit(180,yy,126,b,UI_BLUE2);
            }else ui_textfit(180,yy,126,"HISTORY ONLY",UI_SOFT);
        }
    }else{
        static const char*const names[]={"SCORE","SECONDS","TRICKS","BEST COMBO","BEST TRICK","BAILS","DEATHS","DAYS","LIVES","COMBOS","WANTS","PROMOTIONS","AIRS","GRINDS","MEALS","BOARD SECS","GRIND SECS","STEPS"};
        if(!(r->present&LT_STATS))ui_text(12,y+30,1,"NO LIFETIME DATA ON THIS CARD",UI_SOFT);
        else for(int i=0;i<18;i++){
            int x=12+(i/9)*149,yy=y+26+(i%9)*10;
            ui_textfit(x,yy,82,names[i],UI_INK);
            snprintf(b,sizeof b,"%lu",(unsigned long)r->stats[i]);
            ui_textfit(x+84,yy,61,b,UI_INK);
        }
    }
    ui_textfit(12,y+119,294,"SOURCE HISTORY ONLY  /  NO EXTRA REWARDS",UI_SOFT);
    ui_textfit(12,y+129,294,"X PAGE  /  TRIANGLE NEXT ORIGINAL BORE",UI_BLUE2);
}
