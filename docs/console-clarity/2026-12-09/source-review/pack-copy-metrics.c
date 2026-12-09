// Use the real Build Mode drawing functions and shipped font. Replace the
// console's disc, atlas and GPU interfaces with host I/O and draw recording.
#define main bore_main
#include "/workspace/scratch/afa59f52f896/bore2/src/main.c"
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

int main(void) {
 font_init(); if (!font_ready()) return 2;
 const char *copy[] = {"THIS IS A PREVIEW OF A PLANNED PACK. ITS ACTIVITIES ARE NOT AVAILABLE IN THIS BUILD.",
"BACK RETURNS TO THE EXPANSIONS SHELF. CHOOSE A PACK MARKED ON THIS DISC OR BASE GAME TO SEE WHAT YOU CAN PLAY NOW."};
 for (font_look=LOOK_SIMS; font_look<=LOOK_CAPS; font_look++) {
  for (int i=0;i<2;i++) {
   int rows=ui_wrap_n(292,copy[i]);
   printf("Planned pack body %d, font look %d: %d lines (limit 3)\n",i,font_look,rows);
   if (rows>3) return 1;
  }
 }
 puts("Planned-pack copy fits existing native-font row budgets: PASS");return 0;
}
