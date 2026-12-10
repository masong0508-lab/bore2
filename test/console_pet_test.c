// Run the real DOG.OVL against a controller, household and shipped fonts.
// Substitute only console hardware, audio, the world model and want side effects.
#include <assert.h>
#include <math.h>
#include "../src/dog_ui.c"
#include "font.h"
#include "atlas.h"
#ifdef BORE_DC
#include "../ports/dreamcast/dc_pad_map.h"
#define PORT "Dreamcast"
#define KEY(k) dc_pad_translate(DCI_ ## k, 0, 0)
#define YES KEY(A)
#define BACK KEY(B)
#define DICE KEY(X)
#define RESET KEY(Y)
#define NEXT dc_pad_translate(0, 0, 255)
#define PREV dc_pad_translate(0, 255, 0)
#define TURN dc_pad_translate(DCI_UP, 255, 255)
#else
#define PORT "PS1"
#define KEY(k) PAD_ ## k
#define YES PAD_CROSS
#define BACK PAD_CIRCLE
#define DICE PAD_SQUARE
#define RESET PAD_TRIANGLE
#define NEXT PAD_R1
#define PREV PAD_L1
#define TURN PAD_L2
#endif

void test_family(int toggle, int yes, int back);
Sim sims[MAX_SIMS];
int player, pet_kind, pet_hun, pet_zone, pet_col, pet_ph, gfx_frame_no, sim_want_dog;
long cash;
Camera cam;
static int fun, drawn, screens;
static DogLook model;
void wants_event(Sim *s, int kind, int arg) { assert(s == &sims[player] && kind == W_FUN); fun++; }
void audio_voice(int voice) {}
void sim_note(const char *text) {}
void gfx_set_clear(int r, int g, int b) {}
void gfx_set_ambient(int amb, int dif) {}
void gfx_sky(u32 top, u32 bottom) {}
int isin(int a) { return (int)(4096 * sin(a * M_PI / 2048)); }
int icos(int a) { return isin(a + 1024); }
void gfx_camera_update(void) {}
void gfx_set_fog(int near, int far) {}
void gfx_shadow(const VECTOR *pos, int radius) {}
void items_draw_dog(int x, int z, int yaw, int y, const DogLook *d, int phase) { model = *d; drawn = 1; }
void items_draw_pet(int x, int z, int yaw, int y, int kind, int col, int phase) { assert(kind == 2 && col == pet_col); drawn = 2; }
u16 *atlas_scratch(void) { static u16 scratch[16384]; return scratch; }
TexRef atlas_alloc_page(int page, int w, int h) { return (TexRef){.tpage = 1}; }
void atlas_vram_load(int x, int y, int w, int h, const u16 *pixels) {}
void atlas_upload(const TexRef *ref, const u16 *pixels) {}
int audio_cd_part(const char *name, u32 sector, int count, void *dst) {
    assert(!strcmp(name, "FONTS.BIN"));
    FILE *file = fopen("assets/FONTS.BIN", "rb"); assert(file);
    int ok = !fseek(file, sector * 2048L, SEEK_SET) && fread(dst, 2048, count, file) == (size_t)count;
    fclose(file); return ok;
}
void gfx_sprite_c(int x, int y, int w, int h, u16 tp, int u, int v, int tw, int th, int r, int g, int b) {}
void gfx_rect(int x, int y, int w, int h, int r, int g, int b, int semi) {}
void gfx_grad(int x, int y, int w, int h, u32 c0, u32 c1, u32 c2, u32 c3, int semi) {}
void gfx_ui_blend(int abr) {}
int gfx_text_ws(int style, const char *s) { return font_w(style, s); }
int gfx_text_wi(int style, const char *s) { return font_ink_w(style, s); }

extern int ui_lint_n;
extern char ui_lint[24][28];
static int family_screen, glyphs, seen_fee, seen_free, seen_low, seen_keep;
static int occupied[240][320];
static const char *current_text;
void gfx_sprite_blend(int x, int y, int w, int h, u16 tp, u16 clut,
                      int u, int v, int tw, int th, int r, int g, int b) {
    glyphs++;
    if (x < 8 || x + w > 312 || y < 8 || y + h > 232 || (!family_screen && x < 162 && x + w > 156)) {
        fprintf(stderr, "%s look %d: glyph outside pane at (%d, %d) in '%s'\n", PORT, font_look, x, y, current_text);
        abort();
    }
}
void gfx_text_raw_s(int style, int x, int y, const char *s, int r, int g, int b) {
    current_text = s;
    seen_fee |= !!strstr(s, "$150");
    seen_free |= !!strcasestr(s, "free");
    seen_low |= !!strcasestr(s, "not enough");
    seen_keep |= !!strcasestr(s, "keep");
    // Title text has a deliberate shadow. Other runs on a line must be disjoint.
    if (style != FS_HEAD) {
        for (int i = x; i < x + font_ink_w(style, s); i++) {
            assert(y >= 8 && y < 232 && i >= 8 && i < 312);
            if (occupied[y][i]++) { fprintf(stderr, "overlap at (%d,%d) in %s\n", i, y, s); abort(); }
        }
    }
    font_text(style, x, y, s, r, g, b);
}
void gfx_text_raw(int x, int y, int scale, const char *s, int r, int g, int b) {
    gfx_text_raw_s(font_style_of(scale), x, y, s, r, g, b);
}
void pet_screen(void (*draw)(void), int family) {
    family_screen = family;
    for (font_look = LOOK_SIMS; font_look <= LOOK_CAPS; font_look++) {
        screens++; gfx_frame_no++;
        memset(occupied, 0, sizeof occupied);
        drawn = glyphs = ui_lint_n = seen_fee = seen_free = seen_low = seen_keep = 0;
        draw();
        for (int i = 0; i < ui_lint_n; i++) fprintf(stderr, "%s layout warning: '%s'\n", PORT, ui_lint[i]);
        assert(!ui_lint_n && glyphs);
        if (family) { assert(seen_fee && seen_free); continue; }
        assert(drawn == (pet_kind == 2 ? 2 : 1));
        if (drawn == 1) assert(!memcmp(&model, &ed, sizeof ed));
        if (page == EDIT) assert(seen_keep);
        else if (!pet_kind && page == CENTER) assert(seen_fee && seen_free);
        else if (page == REVIEW) assert(seen_fee && (cash >= 150 || seen_low));
    }
}
static void draw(void) { pet_screen(dog_draw, 0); }
static int tap(int mask) {
    assert(dog_update(0, 0, 1));
    return dog_update(mask, mask, 1);
}
static void enter(void) {
    dog_open(DOG_CENTER);
    assert(page == CENTER && choice == 0);
}
static void adoption(void) {
    cash = 149; enter(); draw();
    assert(tap(YES) && page == REVIEW); draw();
    assert(tap(YES) && !pet_kind && !fun && cash == 149);
    assert(tap(BACK | YES) && page == CENTER && !pet_kind);
    assert(!tap(BACK) && cash == 149);
    cash = 150; sims[player].bore.stage = AG_BABY; enter();
    assert(tap(YES) && tap(YES) && !pet_kind && cash == 150);
    sims[player].bore.stage = AG_CHILD;
    unsigned breeds = 0;
    for (int i = 0; i < N_DOGS; i++) {
        pet_kind = 0; pet_hun = 6; pet_zone = 2; pet_ph = 127;
        int start = cash = 150 + i;
        enter();
        for (int j = 0; j < i; j++) assert(tap(KEY(DOWN) | YES) && page == CENTER);
        assert(choice == i && tr_total() <= 30);
        unsigned bit = 1u << ed.look[DL_BREED];
        assert(!(breeds & bit)); breeds |= bit;
        draw(); DogLook candidate = model;
        assert(tap(YES) && page == REVIEW); draw();
        for (int j = 0; j < 60; j++) assert(dog_update(YES, j % 2 ? 0 : YES, 1));
        assert(!pet_kind && cash == start && fun == i);
        assert(tap(BACK | YES) && page == CENTER && cash == start);
        assert(tap(YES) && tap(KEY(START)) && page == REVIEW);
        assert(!tap(YES) && pet_kind == 1 && cash == i && fun == i + 1);
        assert(!memcmp(&pet_dog, &candidate, sizeof candidate));
        assert(pet_hun == 100 && pet_zone == -1 && !pet_ph);
    }
}
static void creator(void) {
    cash = 0; pet_kind = 0; enter();
    assert(tap(KEY(UP)) && choice == N_DOGS); draw();
    assert(tap(YES) && page == EDIT);
    int before = turn;
    assert(tap(TURN) && turn != before && !row);
    assert(tap(KEY(RIGHT)) && ed.look[DL_BREED] == 1);
    assert(tap(NEXT | KEY(RIGHT)) && tab == 1 && ed.look[DL_BREED] == 1);
    assert(tap(KEY(RIGHT)) && tap(PREV) && !tab);
    assert(tap(PREV) && tab == 4);
    for (int i = 0; i < 5; i++) assert(tap(KEY(RIGHT)));
    assert(tap(KEY(DOWN)) && tap(KEY(RIGHT)));
    assert(tr_total() == 30 && msgT > 0); draw();
    for (int i = 0; i < 4; i++) assert(tap(KEY(DOWN)));
    assert(!tap(YES) && dog_resume && dog_want_name && !pet_kind);
    strcpy(dog_edit.name, "WWWWWWWWWWWW");
    dog_resume = dog_want_name = 0;
    dog_open(DOG_RESUME); draw();
    assert(tab == 4 && row == 5 && !memcmp(&ed, &dog_edit, sizeof ed));
    assert(tap(KEY(DOWN)) && !tap(YES) && pet_kind == 1 && !cash);
    assert(!memcmp(&pet_dog, &dog_edit, sizeof pet_dog));
    DogLook saved = pet_dog;
    pet_hun = 17; pet_zone = 5; pet_ph = 233; enter(); draw();
    assert(tap(YES) && tap(DICE) && tap(BACK | KEY(START)) && page == CENTER);
    assert(!memcmp(&saved, &pet_dog, sizeof saved));
    assert(tap(YES) && tap(RESET) && tap(KEY(RIGHT)));
    assert(!tap(KEY(START)) && !memcmp(&pet_dog, &ed, sizeof ed) && !cash);
    assert(pet_hun == 17 && pet_zone == 5 && pet_ph == 233);
    pet_kind = 2; pet_col = 4; enter(); draw();
    assert(tap(YES) && tap(KEY(START)) && tap(DICE) && page == CENTER && !tap(BACK));
    assert(pet_kind == 2 && pet_col == 4 && pet_hun == 17 && pet_ph == 233 && !cash);
    dog_open(DOG_MAKE); assert(page == CENTER && tap(KEY(START)) && pet_kind == 2);
}
static void editor_bounds(void) {
    pet_kind = 0; dog_open(DOG_MAKE);
    for (int t = 0; t < DOG_TABS; t++) {
        assert(t == tab);
        for (int i = 0; i < TABN[t]; i++) {
            assert(i == row); draw(); assert(tap(KEY(DOWN)));
        }
        assert(tap(NEXT));
    }
    for (int i = 0; i < 10000; i++) {
        dog_random(&ed, (u32)i);
        assert(ed.look[DL_SIZE] < 9 && ed.look[DL_BREED] < DOG_NBREED && tr_total() <= 30);
    }
}
int main(void) {
    font_init(); assert(font_ready());
    test_family(DICE, YES, BACK);
    sim_want_dog = 0; sims[player].bore.stage = AG_ADULT;
    adoption(); creator(); editor_bounds();
    printf("%s family opt-in, previews, adoption, creator, saved-pet guards and %d font layouts PASS\n", PORT, screens);
    return 0;
}
