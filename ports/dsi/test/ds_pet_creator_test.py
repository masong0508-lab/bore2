#!/usr/bin/env python3
"""Exercise DS dog creation, adoption, portraits and the save extension.

Uses the real editor, creator input, shared keyboard and profile codec. The
creator fixture stubs surrounding UI, hardware, world placement, notifications
and trait discounts. Native tests cover full EEPROM writes and live dispatch.
"""
import argparse

from ds_creator_test import run


TEST = r'''
static int same(DsPet a,DsPet b){
    return !strcmp(a.name,b.name)&&a.coat==b.coat&&a.ears==b.ears&&a.size==b.size;
}
static void fresh(void){
    reset();pet_assign(pet_roster[0]);
    dog_have=pet_page=pet_typing=pet_is_cas=popup=0;
    dog.hun=resets=purchases=ui_ver=life_ver=0;
    funds=3500;discount=100;message[0]=0;
}
static void press(int k){pet_center_input(k,k,0,0);}
static void touch(int x,int y){pet_center_input(KEY_TOUCH,KEY_TOUCH,x,y);}

static void profile_tests(void){
    DsPet rex={"Rex",0,0,1},custom={"A-Z'd1234",5,2,2};
    u8 wire[18],original[18];
    CHECK(same(pet_roster[0],rex)&&same(pet_read(NULL,0),rex),"old saves default to medium, pointy-eared Rex");
    memset(wire,0x5a,sizeof wire);memcpy(original,wire,sizeof wire);
    for(int n=0;n<16;n++)
        CHECK(!pet_pack(&custom,wire+1,n)&&!memcmp(wire,original,18),"short output never writes");
    CHECK(pet_pack(&custom,wire+1,16)==16&&wire[0]==0x5a&&wire[17]==0x5a,"exact profile capacity with canaries");
    CHECK(!memcmp(wire+1,"D1\014\000A-Z'd1234\005\002\002",16),"stable extension header, name and appearance bytes");
    CHECK(same(pet_read(wire+1,16),custom),"nine-character profile round trip");
    for(int n=0;n<16;n++)
        CHECK(same(pet_read(wire+1,n),rex),"truncated profile gets the legacy dog");
    for(int i=0;i<16;i++){
        u8 keep=wire[i+1];wire[i+1]=255;
        CHECK(same(pet_read(wire+1,16),rex),"invalid header, name or style falls back safely");
        wire[i+1]=keep;
    }
    for(int ch=0;ch<=255;ch++){
        DsPet p=custom;p.name[0]=(char)ch;
        int ok=(ch>='a'&&ch<='z')||(ch>='A'&&ch<='Z')||(ch>='0'&&ch<='9')||ch=='-'||ch==39;
        CHECK(pet_name_ok(p.name)==ok,"only keyboard characters form names");
    }
    for(int field=0;field<4;field++){
        DsPet p=custom;
        if(field==0)p.coat=6;
        if(field==1)p.ears=3;
        if(field==2)p.size=3;
        if(field==3)memset(p.name,'B',sizeof p.name);
        memcpy(wire,original,18);
        CHECK(!pet_pack(&p,wire+1,16)&&!memcmp(wire,original,18),"invalid profile never writes");
    }
}

static unsigned portrait_hash(void){
    /* Compare the editor's preview with an independent draw at the bottom
     * right, where off-by-one errors are visible to rect(). */
    u16 preview[64][64];
    pet_center_draw();
    for(int y=0;y<64;y++)memcpy(preview[y],&screen[26+y][8],sizeof preview[y]);
    backdrop();
    draw_dog_portrait(192,128,pet_draft.coat,pet_draft.ears,pet_draft.size);
    unsigned hash=2166136261u;
    int pixels=0,inside=1,matches=1;
    for(int y=0;y<192;y++)for(int x=0;x<256;x++){
        if(x<192||y<128){if(screen[y][x])inside=0;continue;}
        hash=(hash^screen[y][x])*16777619u;
        if(preview[y-128][x-192]!=(screen[y][x]?screen[y][x]:preview[0][0]))matches=0;
        if(screen[y][x])pixels++;
    }
    CHECK(matches&&inside&&pixels>0&&!screen[128][192]&&!screen[128][255]&&!screen[191][192]&&!screen[191][255],
          "editor draws the selected dog inside its transparent 64 by 64 tile");
    return hash;
}

static void combinations(void){
    unsigned hashes[54];int count=0;
    for(int c=0;c<6;c++)for(int e=0;e<3;e++)for(int s=0;s<3;s++){
        fresh();key(KEY_Y);
        CHECK(pet_page==PET_EDIT&&pet_is_cas&&!dog_have,"Y opens free family editor");
        for(int i=0;i<c;i++)key(KEY_RIGHT);
        key(KEY_DOWN);for(int i=0;i<e;i++)key(KEY_R);
        key(KEY_DOWN);for(int i=0;i<(s+2)%3;i++)key(KEY_RIGHT);
        DsPet target={"Rex",c,e,s};
        CHECK(same(pet_draft,target)&&!dog_have&&funds==3500,"appearance edits stay in the draft");
        unsigned hash=portrait_hash();
        int unique=1;
        for(int i=0;i<count;i++)if(hashes[i]==hash)unique=0;
        CHECK(unique,"each coat, ear and size combination has its own portrait");
        hashes[count++]=hash;
        key(KEY_A);
        CHECK(!pet_page&&dog_have&&same(pet_current(),target)&&dog.hun==80&&funds==3500&&
              !purchases&&!resets&&!cas_done&&cas_step==CS_BASICS,"family dog is free and does not advance the creator");
        DsPet p=pet_current();u8 bytes[16];
        CHECK(pet_pack(&p,bytes,16)==16&&same(pet_read(bytes,16),target),"all looks survive serialization");
        fresh();pet_begin(0);touch(96,176);
        for(int i=0;i<c;i++)touch(235,65);
        for(int i=0;i<e;i++)touch(235,91);
        for(int i=0;i<(s+2)%3;i++)touch(235,117);
        touch(205,176);
        CHECK(pet_page==PET_REVIEW&&!pet_is_cas&&same(pet_draft,target)&&!dog_have&&funds==3500,
              "shelter touch editor reaches the same look without charging");
        pet_center_draw();
        touch(180,137);
        CHECK(!popup&&!pet_page&&dog_have&&same(pet_current(),target)&&funds==3350&&
              purchases==1&&resets==1&&life_ver==1&&ui_ver==1,"confirmed adoption charges and places once");
    }
}

static void family_editor(void){
    fresh();tap(200,140);tap(115,35);
    CHECK(pet_typing&&cas_kb==2&&!strcmp(cas_draft[1],"Rex"),"touch opens dog name");
    tap(90,156);tap(220,156);
    CHECK(pet_typing&&!cas_draft[1][0]&&!strcmp(pet_draft.name,"Rex"),"empty dog name cannot save");
    tap(18,105);tap(42,105);tap(220,156);
    CHECK(!pet_typing&&!cas_kb&&!strcmp(pet_draft.name,"As")&&!strcmp(sname[0],"Jo Roe"),
          "dog keyboard saves only its own draft");
    key(KEY_X);key(KEY_SELECT);key(KEY_A);key(KEY_B|KEY_START);
    CHECK(!pet_typing&&pet_page==PET_EDIT&&!strcmp(pet_draft.name,"As"),"keyboard Back cancels only the name");
    key(KEY_X);key(KEY_SELECT);
    for(int i=0;i<11;i++)key(KEY_A);
    key(KEY_START|KEY_A);
    CHECK(!pet_typing&&!strcmp(pet_draft.name,"Aaaaaaaaa")&&!dog_have,"nine characters max, Start only accepts name");
    tap(200,176);DsPet saved=pet_current();
    CHECK(dog_have&&!strcmp(saved.name,"Aaaaaaaaa")&&!strcmp(cas_last,"Roe"),"creator and dog names remain separate");
    key(KEY_X);key(KEY_START);
    CHECK(cas_kb==2&&!strcmp(cas_draft[1],"Roe"),"human keyboard does not inherit dog's name");
    key(KEY_B);tap(20,174);tap(150,142);
    CHECK(cas_step==CS_DONE&&pet_page==PET_EDIT&&same(pet_draft,saved),"summary reopens existing dog");
    key(KEY_LEFT);key(KEY_B|KEY_A);
    CHECK(!pet_page&&same(pet_current(),saved)&&!cas_done,"Back abandons look edits without leaving summary");
    key(KEY_Y);key(KEY_Y|KEY_A);
    CHECK(pet_page==PET_REMOVE&&dog_have,"remove asks first");
    input(KEY_TOUCH|KEY_B,KEY_TOUCH|KEY_B,180,138);
    CHECK(pet_page==PET_EDIT&&same(pet_current(),saved)&&dog_have,"Back beats touch Remove");
    tap(85,175);tap(85,175);
    CHECK(pet_page==PET_REMOVE&&dog_have,"repeating editor touch cannot remove");
    tap(180,138);
    CHECK(!pet_page&&!dog_have&&!cas_done&&same(pet_current(),pet_roster[0])&&funds==3500,"confirmed removal resets only the dog");
    key(KEY_Y);key(KEY_B);
    CHECK(!dog_have&&!cas_pop&&!cas_done&&cas_step==CS_DONE,"canceling a new dog keeps summary active");
}

static void shelter(void){
    const char *names[]={"Rex","Penny","Cloud","Pepper","Biscuit","Domino"};
    for(int i=0;i<6;i++){
        fresh();pet_begin(0);
        for(int j=0;j<i;j++)press(KEY_R);
        CHECK(pet_page==PET_MEET&&popup==9&&pet_index==i&&same(pet_draft,pet_roster[i])&&
              !strcmp(pet_draft.name,names[i]),"each roster entry is reachable");
        pet_center_draw();press(KEY_A);
        CHECK(pet_page==PET_REVIEW&&funds==3500&&!purchases&&!dog_have,"review is not purchase");
        press(KEY_A);press(KEY_A);
        CHECK(same(pet_current(),pet_roster[i])&&dog_have&&strstr(message,names[i])&&
              funds==3350&&purchases==1&&resets==1,"pad adoption uses selected name once");
    }
    fresh();pet_begin(0);touch(30,112);
    CHECK(pet_index==5&&same(pet_draft,pet_roster[5]),"previous wraps to last dog");
    pet_center_input(KEY_TOUCH|KEY_START,KEY_TOUCH|KEY_START,215,115);
    CHECK(popup==9&&pet_index==0&&same(pet_draft,pet_roster[0]),"fresh touch owns Start and wraps to first");
    press(KEY_RIGHT);press(KEY_X);press(KEY_LEFT);press(KEY_X);press(KEY_SELECT);press(KEY_A);press(KEY_START);
    CHECK(!strcmp(pet_draft.name,"A")&&pet_draft.coat==0,"custom shelter name and coat");
    press(KEY_A);press(KEY_B);
    CHECK(pet_page==PET_EDIT&&!strcmp(pet_draft.name,"A"),"Back from review retains the editable draft");
    press(KEY_B);
    CHECK(pet_page==PET_MEET&&same(pet_draft,pet_roster[1])&&!dog_have&&funds==3500,
          "Back from editor restores roster name and coat");
    touch(190,176);touch(190,176);
    pet_center_input(KEY_TOUCH|KEY_A,KEY_A,190,176);
    CHECK(pet_page==PET_REVIEW&&!dog_have&&funds==3500,"repeated review touch and held stylus plus A cannot pay");
    pet_center_input(KEY_B|KEY_TOUCH,KEY_B|KEY_TOUCH,170,139);
    CHECK(pet_page==PET_MEET&&!dog_have&&!purchases,"Back beats touch Adopt");
    press(KEY_A);press(KEY_START|KEY_A);
    CHECK(!popup&&!pet_page&&!dog_have&&funds==3500,"Start closes shelter without adopting");
    fresh();funds=149;pet_begin(0);press(KEY_A);press(KEY_A);touch(180,130);
    CHECK(!dog_have&&funds==149&&!purchases&&!resets&&pet_page==PET_REVIEW,"one dollar short cannot pay");
    funds=150;press(KEY_A);
    CHECK(dog_have&&funds==0&&purchases==1,"exact funds accepted");
    funds=500;pet_begin(0);press(KEY_RIGHT);press(KEY_A);press(KEY_A);
    CHECK(funds==500&&purchases==1&&same(pet_current(),pet_roster[0]),"existing dog cannot be replaced");
    fresh();discount=80;funds=120;pet_begin(0);press(KEY_A);press(KEY_A);
    CHECK(dog_have&&!funds&&purchases==1,"shelter honors catalog discount");
}

int main(void){
    profile_tests();combinations();family_editor();shelter();
    printf("DS dog profiles and creator: %d checks, %d failures\n",checks,failures);
    return failures!=0;
}
'''


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--sanitize', action='store_true')
    raise SystemExit(run(TEST, parser.parse_args().sanitize))
