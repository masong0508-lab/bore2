// Use the real Build Mode drawing functions and shipped font. Replace the
// console's disc, atlas and GPU interfaces with host I/O and draw recording.
#define main bore_main
#include "../src/main.c"
#undef main

#ifdef BORE_DC
#define PORT "Dreamcast"
#define FLOOR_KEY "(2T+R)"
#else
#define PORT "PS1"
#define FLOOR_KEY "(R3)"
#endif

int gfx_frame_no;
static int font_min_x, font_max_x, draw_count, glyph_count, first_glyph_uv;
static int saw_heading, saw_start, saw_done, saw_let_go, saw_put_back;
static int saw_use, shortened;

u16 *atlas_scratch(void) { static u16 scratch[16384]; return scratch; }
TexRef atlas_alloc_page(int page, int w, int h) { return (TexRef){.tpage = 1}; }
void atlas_vram_load(int x, int y, int w, int h, const u16 *pixels) {}
void atlas_upload(const TexRef *ref, const u16 *pixels) {}
int audio_cd_part(const char *name, u32 sector, int count, void *dst) {
    if (strcmp(name, "FONTS.BIN") != 0) return 0;
    FILE *file = fopen("assets/FONTS.BIN", "rb");
    if (!file) return 0;
    int ok = fseek(file, sector * 2048L, SEEK_SET) == 0 &&
             fread(dst, 2048, count, file) == (size_t)count;
    fclose(file);
    return ok;
}

const char *world_floor_name(int floor) { return "OAK"; }
int gfx_text_ws(int style, const char *s) { return font_w(style, s); }
int gfx_text_wi(int style, const char *s) { return font_ink_w(style, s); }
void gfx_text_raw_s(int style, int x, int y, const char *s, int r, int g, int b) {
    if(y>=215){
        saw_use |= !strcmp(s, BORE_USE_LABEL);
        shortened |= strstr(s,"...")!=NULL;
    }
    saw_heading |= strstr(s, FLOOR_KEY) != NULL;
    saw_start |= (y == 220 && strcmp(s, "START") == 0);
    saw_done |= (y == 220 && strcmp(s, "DONE") == 0);
    saw_let_go |= (y == 208 && strcmp(s, "LET GO") == 0);
    saw_put_back |= (y == 208 && strcmp(s, "PUT BACK") == 0);
    font_text(style, x, y, s, r, g, b);
}

static void record_bounds(int x, int w) {
    if (x < font_min_x) font_min_x = x;
    if (x + w > font_max_x) font_max_x = x + w;
    draw_count++;
}

void gfx_sprite_blend(int x, int y, int w, int h, u16 tpage, u16 clut,
                      int u, int v, int tw, int th, int r, int g, int b) {
    if (!glyph_count++) first_glyph_uv = (v << 8) | u;
    record_bounds(x, w);
}
void gfx_sprite_c(int x, int y, int w, int h, u16 tpage,
                  int u, int v, int tw, int th, int r, int g, int b) {
    record_bounds(x, w);
}
void gfx_rect(int x, int y, int w, int h, int r, int g, int b, int semi) {}
void gfx_grad(int x, int y, int w, int h, u32 c0, u32 c1, u32 c2, u32 c3, int semi) {}
void gfx_ui_blend(int abr) {}

static void reset_capture(void) {
    gfx_frame_no++;
    font_min_x = SCREEN_W;
    font_max_x = draw_count = glyph_count = first_glyph_uv = 0;
    saw_heading = saw_start = saw_done = saw_let_go = saw_put_back = 0;
    saw_use = shortened = 0;
}

static int check_footer(void) {
    reset_capture();
    build_draw_footer();
    if (!draw_count || font_min_x < 8 || font_max_x > 312) {
        fprintf(stderr, "%s look %d tool %d corner %d carry %d footer spans [%d,%d), expected [8,312)\n",
                PORT, font_look, build_tool, room_on, build_carry, font_min_x, font_max_x);
        return 1;
    }
    return 0;
}

static int check_actions(void) {
    const char *family[]={"TALK","JOKE","HUG","COMPLIMENT","TEASE","HELP WITH HOMEWORK","BEDTIME STORY","TALK FEELINGS"};
    for(int n=2;n<=8;n++)for(int wide=0;wide<2;wide++){
        PieButton row[8];
        for(int i=0;i<n;i++){
            const char *label=wide?"A VERY LONG OPTION NAME":family[i];
            PieButton b=row[i]=pie_button(i,n,102,label);
            if(b.x<PIE_LEFT+6 || b.x+b.w>PIE_LEFT+PIE_WIDTH-6 || b.y<44 || b.y+16>160)return 1;
            if(b.y<116 && b.y+16>88 && b.x<174 && b.x+b.w>146)return 1;
            for(int j=0;j<i;j++){
                PieButton a=row[j];
                if(abs(a.y-b.y)<20 && b.x<a.x+a.w+4 && a.x<b.x+b.w+4)return 1;
            }
            reset_capture();
            ui_fit_box(b.x+4,b.y,b.w-8,16,TX_CENTER|TX_MID,label,UI_INK);
            if(!glyph_count||font_min_x<b.x||font_max_x>b.x+b.w)return 1;
        }
    }
    return 0;
}

int main(void) {
    int failed = 0;
    font_init();
    if (!font_ready()) {
        fprintf(stderr, "Could not load shipped fonts\n");
        return 1;
    }

    for (font_look = LOOK_SIMS; font_look <= LOOK_CAPS; font_look++) {
        if(check_actions()){fprintf(stderr,"%s look %d action wheel overflow\n",PORT,font_look);failed=1;}
        const char *targets[]={"END CHAT","HANG UP","WAKE UP","STOP","TALK TO SHEEGROOT","TALK TO ABCDEFGHIJK","WAKE ABCDEFGHIJK"};
        for (unsigned i=0;i<sizeof targets/sizeof targets[0];i++){
            reset_capture();
            draw_live_prompt(targets[i],"");
            if(!saw_use || shortened || font_min_x<161 || font_max_x>309 || glyph_count<MIN(10,(int)strlen(targets[i]))){
                fprintf(stderr,"%s look %d clipped live prompt %s [%d,%d)\n",
                        PORT,font_look,targets[i],font_min_x,font_max_x);
                failed=1;
            }
        }
        for (build_tool = BT_BUY; build_tool < NTOOL; build_tool++)
            failed |= check_footer();

        build_tool = BT_ROOM;
        room_on = 1;
        failed |= check_footer();
        if (!saw_let_go || !saw_start || !saw_done) {
            fprintf(stderr, "%s active room corner must show Let Go and Start Done\n", PORT);
            failed = 1;
        }
        room_on = 0;

        reset_capture();
        build_draw_room_floor();
        if (!saw_heading || font_min_x < 197 || font_max_x > 311) {
            fprintf(stderr, "%s room floor heading must show %s inside the card\n", PORT, FLOOR_KEY);
            failed = 1;
        }

        build_tool = BT_BUY;
        build_carry = 'C';
        failed |= check_footer();
        if (!saw_put_back || !saw_start || !saw_done) {
            fprintf(stderr, "%s carried item must show Put Back and Start Done\n", PORT);
            failed = 1;
        }
        build_carry = 0;

#ifdef BORE_DC
        reset_capture();
        // The punctuation makes this X a literal with the font's existing
        // text substitution rules. Compare the first glyph it draws.
        font_text(font_style_of(1), 22, 20, "X.", 255, 255, 255);
        int expected = first_glyph_uv;
        reset_capture();
        ui_key(22, 20, "SQ");
        if (draw_count != 2 || first_glyph_uv != expected) {
            fprintf(stderr, "%s look %d Square action must draw a physical X key cap\n", PORT, font_look);
            failed = 1;
        }
#endif
    }

    if (!failed) printf("%s Build Mode hint layout and key caps PASS\n", PORT);
    return failed;
}
