/* A single editor and keyboard serve both Create a Bore and the shelter.
 * No browsing or editing action changes the household or its funds. */
static const char *const pet_coats[]={"Brown","Honey","Snow","Coal","Copper","Patches"};
static const char *const pet_ears[]={"Pointy","Floppy","Button"};
static const char *const pet_sizes[]={"Small","Medium","Large"};
static const char *const pet_intro[PET_CHOICES]={
    "Brings you a muddy ball.", "Waves one tiny paw.", "Has snow on his nose.",
    "Pounces on a shoelace.", "Knows the cookie tin.", "Leans in for a cuddle."
};
static int pet_index, pet_field, pet_prior;
static int adoption_fee(void){return shop_pr(&ITEMS[48]);}
static void pet_begin(int creating){
    pet_is_cas=creating;
    pet_index=pet_field=pet_typing=0;
    pet_page=creating?PET_EDIT:PET_MEET;
    pet_draft=creating&&dog_have?pet_current():pet_roster[0];
    if(!creating){popup=9;msg_t=0;}
    pet_rev++;
}
static void pet_end(void){
    if(!pet_is_cas)popup=0;
    pet_page=pet_is_cas=pet_typing=cas_kb=0;
    pet_rev++;
}
static void pet_review(void) {
    pet_prior=pet_page;pet_page=PET_REVIEW;
}
static void pet_confirm(void) {
    if(pet_page!=PET_REVIEW||pet_is_cas||dog_have||!pet_valid(&pet_draft))return;
    int fee=adoption_fee();
    if(funds<fee)return;
    funds-=fee;
    pet_assign(pet_draft);dog_have=1;dog.hun=80;
    dog_reset();life_ver++;ui_ver++;
    pet_end();pet_message("Welcome home, ","!");
    life_ev(ctl,WN_BUY,0);
}
static void pet_edit_action(void) {
    if(!pet_is_cas){pet_review();return;}
    if(!pet_valid(&pet_draft))return;
    pet_assign(pet_draft);dog_have=1;dog.hun=80;pet_end();
}
static void pet_rotate(int step) {
    if(pet_page==PET_MEET){
        pet_index=(pet_index+PET_CHOICES+step)%PET_CHOICES;
        pet_draft=pet_roster[pet_index];
    }else if(pet_page==PET_EDIT){
        unsigned char *p=pet_field==0?&pet_draft.coat:pet_field==1?&pet_draft.ears:&pet_draft.size;
        int n=pet_field==0?6:3;
        *p=(unsigned char)((*p+n+step)%n);
    }
}
static void pet_name_begin(void){
    cas_drag=0;cas_kb=2;pet_typing=1;
    strcpy(cas_draft[1],pet_draft.name);
    cas_shift=0;cas_row=2;cas_col=0;
}
static void pet_cancel(void){
    if(pet_typing){cas_kb_command(KEY_B);return;}
    if(pet_page==PET_REVIEW||pet_page==PET_REMOVE){pet_page=pet_prior;return;}
    if(pet_page==PET_EDIT&&!pet_is_cas){pet_draft=pet_roster[pet_index];pet_page=PET_MEET;return;}
    pet_end();
}
static void pet_center_input(int held,int down,int tx,int ty){
    int touch=!!(down&KEY_TOUCH);
    if(!pet_page)return;
    pet_rev++;
    if(down&KEY_B){pet_cancel();return;}
    if((held&KEY_TOUCH)&&!touch)return;
    if(pet_typing){
        if(touch)cas_kb_touch(tx,ty);else cas_kb_keys(held,down);
        return;
    }
    if(touch&&hit(5,163,57,28,tx,ty)){pet_cancel();return;}
    if(!touch&&(down&KEY_START)&&!pet_is_cas){pet_end();return;}
    if(pet_page==PET_REVIEW||pet_page==PET_REMOVE){
        /* The review button and final confirmation do not share a touch
         * target. A tap repeated at the bottom cannot pay for a puppy. */
        if(touch&&hit(8,122,114,31,tx,ty)){pet_cancel();return;}
        if(touch?!hit(130,122,118,31,tx,ty):!(down&KEY_A))return;
        if(pet_page==PET_REMOVE){
            if(pet_is_cas){dog_have=0;pet_assign(pet_roster[0]);pet_end();}
        }else pet_confirm();
        return;
    }
    if(pet_page==PET_MEET){
        if(touch){
            if(hit(8,100,64,28,tx,ty))pet_rotate(-1);
            else if(hit(184,100,64,28,tx,ty))pet_rotate(1);
            else if(hit(64,163,89,28,tx,ty)){pet_page=PET_EDIT;pet_field=0;}
            else if(hit(156,163,95,28,tx,ty))pet_review();
            return;
        }
        if(down&(KEY_LEFT|KEY_L|KEY_UP))pet_rotate(-1);
        else if(down&(KEY_RIGHT|KEY_R|KEY_DOWN))pet_rotate(1);
        else if(down&KEY_X){pet_page=PET_EDIT;pet_field=0;}
        else if(down&KEY_A)pet_review();
        return;
    }
    if(touch){
        if(hit(80,25,168,29,tx,ty)){pet_name_begin();return;}
        if(tx>=80&&tx<248&&ty>=55&&ty<133){pet_field=(ty-55)/26;pet_rotate(tx<113?-1:1);return;}
        if(hit(64,163,89,28,tx,ty)){
            if(pet_is_cas&&dog_have){pet_page=PET_REMOVE;pet_prior=PET_EDIT;}
            else pet_name_begin();
        }else if(hit(156,163,95,28,tx,ty))pet_edit_action();
        return;
    }
    if(down&KEY_X)pet_name_begin();
    else if((down&KEY_Y)&&pet_is_cas&&dog_have){pet_page=PET_REMOVE;pet_prior=PET_EDIT;}
    else if(down&KEY_UP)pet_field=(pet_field+2)%3;
    else if(down&KEY_DOWN)pet_field=(pet_field+1)%3;
    else if(down&(KEY_LEFT|KEY_L))pet_rotate(-1);
    else if(down&(KEY_RIGHT|KEY_R))pet_rotate(1);
    else if(down&KEY_A)pet_edit_action();
}
static void pet_center_draw(void) {
    if(pet_typing){cas_draw_kb();return;}
    char line[64];
    int fee=pet_is_cas?0:adoption_fee();
    int reviewing=pet_page==PET_REVIEW,removing=pet_page==PET_REMOVE;
    backdrop();
    text_fit(8,5,FS_HEAD,162,TXT,removing?"Leave dog out?":reviewing?"Confirm adoption":pet_page==PET_MEET?"Adoption Center":"Create a Dog");
    if(pet_is_cas)strcpy(line,"Family");
    else snprintf(line,sizeof line,"$%d",funds);
    text_box(170,2,78,18,FS_NUM,TXT,AL_R,line);
    rect(7,25,66,66,C15(19,27,31));rect(8,26,64,64,C15(11,19,27));
    draw_dog_portrait(8,26,pet_draft.coat,pet_draft.ears,pet_draft.size);
    if(pet_page==PET_EDIT){
        chip(80,25,168,28,"",0);
        text_fit(86,33,FS_HEAD,104,TXT,pet_draft.name);
        text_fit(192,34,FS_SMALL,52,TXT,"X: Name");
        const char *labels[]={"Coat","Ears","Size"};
        const char *values[]={pet_coats[pet_draft.coat],pet_ears[pet_draft.ears],pet_sizes[pet_draft.size]};
        for(int i=0;i<3;i++){
            int y=55+i*26;
            chip(80,y,168,25,"",i==pet_field);
            text_fit(90,y+7,FS_BODY,20,TXT,"<");
            text_fit(110,y+8,FS_SMALL,44,TXT,labels[i]);
            text_fit(157,y+7,FS_BODY,68,TXT,values[i]);
            text_fit(232,y+7,FS_BODY,15,TXT,">");
        }
        text_box(4,97,72,15,FS_SMALL,TXT,AL_C,pet_is_cas?"No fee":"Adoption");
        if(!pet_is_cas){snprintf(line,sizeof line,"$%d",fee);text_box(4,111,72,14,FS_BODY,TXT,AL_C,line);}
        text_fit(8,141,FS_BODY,240,TXT,"Up/Down: row    Left/Right: change");
        chip(64,163,89,28,pet_is_cas&&dog_have?"Y: Remove":"X: Name",0);
        chip(156,163,95,28,pet_is_cas?(dog_have?"A: Save":"A: Add dog"):"A: Review",1);
    }else{
        text_fit(84,28,FS_TITLE,164,TXT,pet_draft.name);
        snprintf(line,sizeof line,"%s   %s   %s ears",pet_sizes[pet_draft.size],pet_coats[pet_draft.coat],pet_ears[pet_draft.ears]);
        text_fit(84,51,FS_BODY,164,C15(25,29,31),line);
        if(reviewing||removing){
            if(removing)strcpy(line,"Leave out of this family?");
            else snprintf(line,sizeof line,"Adoption fee   $%d",fee);
            text_fit(84,71,FS_BODY,164,TXT,line);
            if(removing)strcpy(line,"You can add a dog again before Play.");
            else if(funds<fee)snprintf(line,sizeof line,"You need $%d more.",fee-funds);
            else snprintf(line,sizeof line,"After adoption    $%d",funds-fee);
            text_box(8,95,240,21,FS_HEAD,(funds<fee)?C15(31,23,12):TXT,AL_C,line);
            chip(8,122,114,31,removing?"B: Keep":"B: Go back",0);
            chip(130,122,118,31,removing?"A: Remove":funds<fee?"Need funds":"A: Adopt",removing||funds>=fee);
            text_box(8,164,240,18,FS_SMALL,TXT,AL_C,removing?"Only changes this new family.":"Food costs $5 when your dog is hungry.");
            return;
        }
        text_fit(84,71,FS_BODY,164,TXT,pet_intro[pet_index]);
        chip(8,100,64,28,"< Prev",0);chip(184,100,64,28,"Next >",0);
        snprintf(line,sizeof line,"%d / %d",pet_index+1,PET_CHOICES);
        text_box(76,102,104,23,FS_BODY,TXT,AL_C,line);
        snprintf(line,sizeof line,"Adoption $%d    Food $5",fee);
        text_box(8,134,240,20,FS_BODY,TXT,AL_C,line);
        chip(64,163,89,28,"X: Edit dog",0);chip(156,163,95,28,"A: Review",1);
    }
    chip(5,163,57,28,"Back",0);
}
