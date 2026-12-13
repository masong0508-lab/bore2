/* Production main.c, population, naming, UI and shipped-font regression.
 * Only console I/O and world arrival boundaries are host doubles. The exact
 * ST_DIR dispatch arm is copied by the runner, never rewritten in this test. */
#include <sys/wait.h>
#include <unistd.h>
#define main bore_main
#include "../src/main.c"
#undef main
#include "../src/arrival_plan.h"
#define PEOPLE_MAIN
#include "people_population_support.h"

#ifdef BORE_DC
#define PORT "Dreamcast"
#else
#define PORT "PS1"
#endif

int gfx_frame_no, nsims = 1, player, world_zone = ZONE_CITY, world_wbx, world_wby, world_lvl;
Sim sims[MAX_SIMS];
long cash;
static int opened_bx, opened_by, home_queries, arrived_zone;
static Home arrival_home = {.dx = 23, .dy = 25};
static char captured_note[80];
static int draw_phone, draw_pause, draw_life, clear_calls;
static struct Text {
    char text[160];
    int x, y, min_x, max_x, min_y, max_y, glyphs;
} texts[128];
static int ntext, current_text = -1, first_uv, nglyph;

u16 *atlas_scratch(void) { static u16 scratch[16384]; return scratch; }
TexRef atlas_alloc_page(int page, int w, int h) { return (TexRef){.tpage = 1}; }
void atlas_vram_load(int x, int y, int w, int h, const u16 *pixels) {}
void atlas_upload(const TexRef *ref, const u16 *pixels) {}
int audio_cd_part(const char *name, u32 sector, int count, void *dst) {
    if (strcmp(name, "FONTS.BIN")) return 0;
    FILE *file = fopen("assets/FONTS.BIN", "rb");
    if (!file) return 0;
    int ok = fseek(file, sector * 2048L, SEEK_SET) == 0 &&
             fread(dst, 2048, count, file) == (size_t)count;
    fclose(file); return ok;
}
int gfx_text_ws(int style, const char *s) { return font_w(style, s); }
int gfx_text_wi(int style, const char *s) { return font_ink_w(style, s); }
int gfx_text_w(int scale, const char *s) { return font_w(font_style_of(scale), s); }
void gfx_text_raw_s(int style, int x, int y, const char *s, int r, int g, int b) {
    if (ntext >= (int)(sizeof texts / sizeof *texts)) { fputs("text capture overflow\n", stderr); abort(); }
    struct Text *t = &texts[ntext];
    memset(t, 0, sizeof *t); strncpy(t->text, s, sizeof t->text - 1);
    t->x = x; t->y = y; t->min_x = t->min_y = 9999;
    current_text = ntext++;
    font_text(style, x, y, s, r, g, b);
    current_text = -1;
}
void gfx_text_raw(int x, int y, int scale, const char *s, int r, int g, int b) {
    gfx_text_raw_s(font_style_of(scale), x, y, s, r, g, b);
}
void gfx_sprite_blend(int x, int y, int w, int h, u16 tpage, u16 clut,
                      int u, int v, int tw, int th, int r, int g, int b) {
    if (!nglyph++) first_uv = (v << 8) | u;
    if (current_text < 0) return;
    struct Text *t = &texts[current_text];
    t->min_x = MIN(t->min_x, x); t->max_x = MAX(t->max_x, x + w);
    t->min_y = MIN(t->min_y, y); t->max_y = MAX(t->max_y, y + h); t->glyphs++;
}
void gfx_sprite_c(int x, int y, int w, int h, u16 tpage,
                  int u, int v, int tw, int th, int r, int g, int b) {}
void gfx_rect(int x, int y, int w, int h, int r, int g, int b, int semi) {}
void gfx_grad(int x, int y, int w, int h, u32 c0, u32 c1, u32 c2, u32 c3, int semi) {}
void gfx_ui_blend(int abr) {}
void gfx_set_clear(int r, int g, int b) { clear_calls++; }
void gfx_camera_update(void) {}
void gfx_flip(void) {}
int DrawSync(int mode) { return 0; }
int VSync(int mode) { return 1; }
void audio_voice(int voice) {}
void sim_note(const char *s) { strncpy(captured_note, s, sizeof captured_note - 1); }
void sim_park_for_travel(void) {}
void sim_player_cancel_sim(Sim *s) {}
void world_switch(int zone) { world_zone = zone; }
void world_open_at(int bx, int by) { opened_bx = bx; opened_by = by; world_wbx = bx - 1; world_wby = by - 1; }
int world_walkable(int x, int y) { return 1; }
int world_free_arrival(int x,int y,const u16 *used,int n) {
    return bore_arrival_cell(x,y,MW,MH,used,n,world_walkable);
}
int world_home_find(int zone, int bx, int by, int unit) { home_queries++; return 0; }
const Home *world_home(int zone, int index) { return &arrival_home; }
void far_reset(void) {}
void citizens_enter(int zone) { arrived_zone = zone; }

static void reset_capture(void) {
    gfx_frame_no++; ntext = nglyph = first_uv = clear_calls = 0; current_text = -1;
    draw_phone = draw_pause = draw_life = 0;
}
static void host_phone_draw(void) { draw_phone++; }
static void host_pause_draw(void) { draw_pause++; }
static void host_life_draw(void) { draw_life++; }
static void dispatch_directory_frame(void) {
    switch (state) {
#define phone_draw host_phone_draw
#define pause_draw host_pause_draw
#define life_draw host_life_draw
#include "people_dispatch.inc"
#undef phone_draw
#undef pause_draw
#undef life_draw
        default: fputs("unexpected entry state in dispatch test\n", stderr); abort();
    }
}
static void press(int mask) { btn_prev = 0xffff; btn = (u16)~mask; nav_fire = mask; }
#define CHECK(expr, message) do { if (!(expr)) { fprintf(stderr, "%s FAIL: %s (line %d)\n", PORT, message, __LINE__); return 1; } } while (0)

static int selection_test(void) {
    pop_famcap = 19;
    dir_sel = 800; dir_open();
    CHECK(dir_sel == 18, "remembered selection must clamp after a smaller population is loaded");
    dir_sel = -99; dir_open(); CHECK(dir_sel == 0, "negative remembered selection must clamp");
    dir_sel = 3; dir_open(); CHECK(dir_sel == 3, "valid remembered selection must survive reopening");
    return 0;
}
static int pages_test(void) {
    state = ST_DIR; dir_sel = 0; dir_open();
    press(PAD_R1); dir_update(); CHECK(dir_sel == 13, "R1 must move one visible 13-row page");
    press(PAD_R2); dir_update(); CHECK(dir_sel == 163, "R2 must retain its 150-household jump");
    press(PAD_L1); dir_update(); CHECK(dir_sel == 150, "L1 must move back 13 rows");
    press(PAD_L2); dir_update(); CHECK(dir_sel == 0, "L2 must move back 150 households");
    press(PAD_L1); dir_update(); CHECK(dir_sel == 0, "page-back must stop at first household");
    press(PAD_UP); dir_update(); int last = dir_sel; CHECK(last > 150, "up must wrap to final household");
    press(PAD_R1); dir_update(); CHECK(dir_sel == last, "page-forward must stop at final household");
    press(PAD_DOWN); dir_update(); CHECK(dir_sel == 0, "down must wrap to first household");
    return 0;
}
static int exits_test(void) {
    int callers[] = {ST_PHONE, ST_PAUSE, ST_LIFE};
    for (unsigned i = 0; i < sizeof callers / sizeof *callers; i++) {
        state = ST_DIR; sub_back = callers[i]; dir_sel = 0; dir_open();
        press(PAD_CROSS); dir_update(); CHECK(dir_fam == 0 && state == ST_DIR, "confirm must open household detail");
        press(PAD_CIRCLE); dir_update(); CHECK(dir_fam == -1 && state == ST_DIR, "Circle/B in detail must return one level");
        press(PAD_CIRCLE); dir_update(); CHECK(state == callers[i], "Circle/B in list must return to its caller");
        state = ST_DIR; dir_open(); press(PAD_START); dir_update(); CHECK(state == ST_LIFE, "Start in list must close to life");
        state = ST_DIR; dir_open(); press(PAD_CROSS); dir_update();
        press(PAD_START); dir_update(); CHECK(state == ST_LIFE, "Start in detail must close to life");
    }
    return 0;
}
static int detail_start_test(void) {
    state = ST_DIR; sub_back = ST_PHONE; dir_sel = 0; dir_open();
    press(PAD_CROSS); dir_update();
    CHECK(dir_fam == 0, "detail Start fixture must enter a household");
    press(PAD_START); dir_update();
    CHECK(state == ST_LIFE, "Start from household detail must close to life");
    return 0;
}
static int empty_test(void) {
    pop_famcap = pop_nper = 0; pop_fam = NULL;
    dir_sel = 800; state = ST_DIR; sub_back = ST_PHONE; dir_open();
    CHECK(dir_sel == 0 && dir_fam == -1, "empty directory must reset selection");
    reset_capture(); dir_draw(); CHECK(ntext > 0, "empty directory must draw a message safely");
    press(PAD_CROSS | PAD_UP); dir_update(); CHECK(state == ST_DIR && dir_fam == -1, "empty list must ignore selection input");
    press(PAD_CIRCLE); dir_update(); CHECK(state == ST_PHONE, "empty Circle/B must return to its caller");
    state = ST_DIR; dir_open(); press(PAD_START); dir_update(); CHECK(state == ST_LIFE, "empty Start must close to life");
    return 0;
}
static int empty_draw_test(void) {
    pop_famcap = pop_nper = 0; pop_fam = NULL;
    dir_sel = 0; state = ST_DIR; dir_open(); reset_capture(); dir_draw();
    CHECK(ntext > 0, "zero-household draw must not dereference a family"); return 0;
}
static int dispatch_test(void) {
    int callers[] = {ST_PHONE, ST_PAUSE, ST_LIFE};
    for (unsigned i = 0; i < sizeof callers / sizeof *callers; i++) {
        state = ST_DIR; sub_back = callers[i]; dir_sel = 0; dir_open();
        press(PAD_CIRCLE); reset_capture(); dispatch_directory_frame();
        CHECK(!clear_calls && !ntext, "exit frame must not redraw the stale People card");
        CHECK(draw_phone == (callers[i] == ST_PHONE) && draw_pause == (callers[i] == ST_PAUSE) && draw_life == (callers[i] == ST_LIFE),
              "exit frame must render its actual destination screen");
    }
    state = ST_DIR; dir_open(); press(PAD_CROSS); dir_update();
    press(PAD_START); reset_capture(); dispatch_directory_frame();
    CHECK(!clear_calls && draw_life == 1, "detail Start must render life in its exit frame");
    return 0;
}
static int open_count_test(void) {
    unsigned live = 0;
    for (int p = 0; p < pop_nper; p++) live += !(pop_per[p].flags & PF_GONE);
    where_calls = 0; dir_open();
    CHECK(where_calls == live, "opening totals must evaluate exactly one schedule per live person");
    state = ST_DIR; press(0); where_calls = 0;
    for (int i = 0; i < 5; i++) { dir_update(); reset_capture(); dir_draw(); }
    CHECK(!where_calls, "list update/draw must not recompute location totals");
    return 0;
}
static int bounds(const char *view) {
    for (int i = 0; i < ntext; i++) {
        const struct Text *a = &texts[i]; if (!a->glyphs) continue;
        if (a->min_x < 8 || a->max_x > 312 || a->min_y < 8 || a->max_y > 232) {
            fprintf(stderr, "%s look=%d %s glyph bounds [%d,%d)-[%d,%d) for '%s' leave safe card\n",
                    PORT, font_look, view, a->min_x, a->min_y, a->max_x, a->max_y, a->text); return 1;
        }
        if (a->y < 29) continue; /* the heading deliberately draws a shadow */
        for (int j = i + 1; j < ntext; j++) {
            const struct Text *b = &texts[j];
            if (!b->glyphs || ABS(a->y - b->y) > 1) continue;
            if (a->min_x < b->max_x && b->min_x < a->max_x) {
                fprintf(stderr, "%s look=%d %s overlapping glyph runs y=%d: '%s' [%d,%d) and '%s' [%d,%d)\n",
                        PORT, font_look, view, a->y, a->text, a->min_x, a->max_x, b->text, b->min_x, b->max_x); return 1;
            }
        }
    }
    return 0;
}
static int layout_test(void) {
    CHECK(font_ready(), "shipped fonts must load for glyph-bound verification");
    unsigned list_rows = 0, member_rows = 0, screens = 0;
    int nf = 0; while (nf < pop_famcap && pop_fam[nf].n) nf++;
    for (font_look = LOOK_SIMS; font_look <= LOOK_CAPS; font_look++) {
        state = ST_DIR; dir_sel = 0; dir_open();
        for (int f = 0; f < nf; f += 13) {
            dir_sel = f; dir_fam = -1; reset_capture(); dir_draw(); screens++;
            if (bounds("list")) return 1;
            for (int i = 0; i < ntext; i++) if (texts[i].x == 16 && texts[i].y >= 57 && texts[i].y <= 205) list_rows++;
        }
        for (int f = 0; f < nf; f++) {
            dir_fam = f; dir_msel = MIN(5, pop_fam[f].n - 1); reset_capture(); dir_draw(); screens++;
            if (bounds("detail")) return 1;
            int rows = 0;
            for (int i = 0; i < ntext; i++) if (texts[i].x == 36 && (texts[i].y - 45) % 28 == 0 && texts[i].y >= 45 && texts[i].y < 200) {
                CHECK(!strchr(texts[i].text, ' '), "member rows must show first names without repeating the household surname"); rows++;
            }
            CHECK(rows == MIN(pop_fam[f].n, 6), "detail must render every member row, up to six"); member_rows += rows;
        }
        /* Exhaust all u16 surname seeds; sample every low-16 first-name seed.
         * The exact production names selected here become a six-row fixture. */
        int six = -1; for (int f = 0; f < nf; f++) if (pop_fam[f].n == 6) { six = f; break; }
        CHECK(six >= 0, "generated population must include a six-member household");
        Fam *f = &pop_fam[six]; int pid = f->first, widest = -1; u32 best = 0; char label[NAME_LEN];
        for (u32 seed = 0; seed < 65536; seed++) { look_last_gen(seed, label); int w = ui_tw(1, label); if (w > widest) { widest = w; best = seed; } }
        f->sur = (u16)best; widest = -1;
        for (u32 seed = 0; seed < 65536; seed++) { pop_per[pid].seed = seed | (1u << 20); pop_first(pid, label); int w = ui_tw(1, label); if (w > widest) { widest = w; best = pop_per[pid].seed; } }
        pop_per[pid].seed = best; pop_per[pid].stage = AG_ADULT; widest = -1; int job = 0; char joblabel[48];
        for (int j = 0; j < pop_nplace; j++) { pop_per[pid].job = j; pop_job_name(pid, joblabel); int w = ui_tw(1, joblabel); if (w > widest) { widest = w; job = j; } }
        pop_per[pid].job = job;
        bm_rename(f->set, "WWWWWWWWWWWWWWWWW");
        for (int k = 1; k < 6; k++) pop_per[pid + k] = pop_per[pid];
        for (clock_day = 0; clock_day < 7; clock_day++) for (clock_min = 0; clock_min < 1440; clock_min += 120) {
            dir_fam = six; dir_msel = 5; reset_capture(); dir_draw(); screens++;
            if (bounds("six longest generated labels")) return 1;
        }
        dir_sel = six; dir_fam = -1; reset_capture(); dir_draw(); CHECK(!bounds("long address and settlement"), "long address must fit beside hints");
        static const int fares[] = {-20, -2, 0, 3, 127};
        for (unsigned k = 0; k < sizeof fares / sizeof *fares; k++) {
            tr_clear(sims[player].tr); tr_fx_add(sims[player].tr, E_FARE, fares[k]);
            dir_fam = six; reset_capture(); dir_draw(); CHECK(!bounds("taxi footer"), "taxi footer must fit at every supported fare");
            char price[16]; snprintf(price, sizeof price, "$%d", taxi_fare()); int saw = 0;
            for (int i = 0; i < ntext; i++) if (texts[i].y >= 212 && strstr(texts[i].text, price)) saw = 1;
            CHECK(saw, "taxi footer must display the actual trait-adjusted fare");
        }
#ifdef BORE_DC
        reset_capture(); font_text(font_style_of(1), 20, 20, "A.", 255, 255, 255); int auv = first_uv;
        reset_capture(); ui_key(20, 20, "X"); CHECK(first_uv == auv, "confirm key must render the Dreamcast A glyph");
        reset_capture(); font_text(font_style_of(1), 20, 20, "B.", 255, 255, 255); int buv = first_uv;
        reset_capture(); ui_key(20, 20, "O"); CHECK(first_uv == buv, "back key must render the Dreamcast B glyph");
#endif
    }
    printf("%s real-font layout: %u screens, %u list rows, %u member rows; three looks and exhaustive u16 surname widths\n", PORT, screens, list_rows, member_rows);
    return 0;
}
static int taxi_test(void) {
    static const int tiers[] = {0, -2, 3, -20};
    for (unsigned i = 0; i < sizeof tiers / sizeof *tiers; i++) {
        tr_clear(sims[player].tr); tr_fx_add(sims[player].tr, E_FARE, tiers[i]);
        state = ST_DIR; dir_sel = 7; dir_open(); press(PAD_CROSS); dir_update();
        int fare = taxi_fare(); cash = fare ? fare - 1 : 0; opened_bx = opened_by = -1; home_queries = 0;
        if (fare) { press(PAD_CROSS); dir_update(); CHECK(state == ST_DIR && cash == fare - 1 && opened_bx == -1, "insufficient taxi fare must not travel or charge"); }
        int bx = pop_fam[dir_fam].bx, by = pop_fam[dir_fam].by;
        cash = fare; press(PAD_CROSS); dir_update();
        CHECK(state == ST_LIFE && cash == 0 && opened_bx == bx && opened_by == by && home_queries == 1 && arrived_zone == ZONE_CITY,
              "directory taxi must charge its displayed fare and travel to the selected household");
        CHECK(sims[player].x == arrival_home.dx * TILE + TILE / 2 && sims[player].z == -((arrival_home.dy + home_out(&arrival_home)) * TILE + TILE / 2),
              "directory taxi must finish outside the selected home's actual door");
    }
    return 0;
}
static int run_case(const char *name, int (*test)(void)) {
    fflush(NULL); pid_t child = fork();
    if (!child) { int result = test(); fflush(NULL); _exit(result); }
    if (child < 0) { perror("fork"); return 1; }
    int status; if (waitpid(child, &status, 0) != child) { perror("waitpid"); return 1; }
    if (!WIFEXITED(status) || WEXITSTATUS(status)) {
        fprintf(stderr, "%s %s FAIL%s\n", PORT, name, WIFSIGNALED(status) ? " (unsafe memory access / signal)" : ""); return 1;
    }
    printf("%s %s PASS\n", PORT, name); return 0;
}
int main(void) {
    font_init();
    sims[player].tr = &tr_pool[0]; people_generate(0x12345678u, 5, 3);
    clock_day = 0; clock_min = 720;
    int failed = 0;
    failed |= run_case("selection clamping", selection_test);
    failed |= run_case("13-row pages and 150-row jumps", pages_test);
    failed |= run_case("Circle/B and Start at both levels", exits_test);
    failed |= run_case("Start from household detail", detail_start_test);
    failed |= run_case("zero households and controls", empty_test);
    failed |= run_case("zero-household render", empty_draw_test);
    failed |= run_case("production render-after-exit dispatch", dispatch_test);
    failed |= run_case("one-pass opening totals", open_count_test);
    failed |= run_case("real-font glyph bounds", layout_test);
    failed |= run_case("taxi fare and destination", taxi_test);
    return failed;
}
