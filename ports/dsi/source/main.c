#ifndef BEARDV
#define BEARDV 0   /* test builds: -DBEARDV=n gives Kit that beard */
#endif
// BORE 2 for Nintendo DS / DSi. Live uses the touch screen for the world;
// named menus share pad and touch actions. Map B/Start safely returns to life.
#define PMN 28
#ifdef DS_CHEATDEF
#define CHEAT_DEF 1   // (shot builds: cheat traits on)
#else
#define CHEAT_DEF 0
#endif
static int o_rep = 1, o_hint = 1, o_gtime, o_roof, o_aa = 1, o_out, o_shd = 1, o_det = 1, o_fps30, o_bri = 4, o_sky = 4, o_chk = 1, o_spin = 2, o_turbo, o_cam = 1, o_spd, o_page, opt_on, o_dirty = 1, o_lit = 1, o_sty, o_pm, o_fog, o_smax, o_ocol, o_dd = 1, o_fogd = 1, o_trf = 3, o_vol = 7, o_mus = 6, o_sfx = 8, o_trk, o_ckl = 1, o_chm = 1, o_pan = 1, o_auto = 1, o_c24, o_tab, lit_on, lit_sgn = -1, o_msrc, o_song, o_need = 2, o_day = 4, o_pause = 1, o_pacing = 1, o_msgt = 1, o_tmus = 1, o_gmus = 1, o_shuf = 1, o_look = 1, o_detl, prof_full, fast_cpu, o_tex = 1, o_rt, rt_mon = -1, rt_md, rt_jump = 1, o_cheat = CHEAT_DEF, op_cc;   // (o_rt: Options > Game > Real time; the real month (0 Jan) and day; 1: put the clock straight to the real one, nothing played through)

// ---- the options: one table (name, the choices, the value, the tab it lives on, its default). Saved in table order, so new ones are only ever added at the end.
typedef struct { const char *name, *vals; int *v; unsigned char tab, def; } Opt;
static const Opt OPT[] = {
    { "Anti-alias", "Off|On", &o_aa, 0, 1 }, { "Outlines", "Off|On", &o_out, 0, 0 }, { "Shadows", "Off|On", &o_shd, 0, 1 }, { "Lighting", "Off|On", &o_lit, 0, 1 },
    { "Item detail", "Simple|Detailed", &o_det, 0, 1 }, { "Ground check", "Off|On", &o_chk, 0, 1 }, { "Frame rate", "Steady 30|Up to 60", &o_fps30, 3, 0 }, { "Brightness", "-4|-3|-2|-1|+0|+1|+2|+3|+4", &o_bri, 0, 4 },
    { "Sky", "Day|Sunset|Night|Mint|Auto", &o_sky, 0, 4 }, { "Camera", "Close|Normal|Far", &o_cam, 2, 1 }, { "Map spin", "Off|Slow|Normal|Fast", &o_spin, 2, 2 }, { "Game speed", "1x|2x|3x", &o_spd, 2, 0 },
    { "Turbo CPU", "Auto|On|Off", &o_turbo, 3, 0 }, { "Sim style", "Classic|Sims 3|Chunky", &o_sty, 0, 0 }, { "Poly meter", "Off|On", &o_pm, 0, 0 }, { "Fog", "Off|On", &o_fog, 0, 0 },
    { "Save space", "Safe|Max", &o_smax, 2, 0 },
    { "Outline color", "Dark|Black|White|Pink", &o_ocol, 0, 0 }, { "Draw distance", "Near|Normal|Far", &o_dd, 0, 1 }, { "Fog range", "Close|Normal|Far", &o_fogd, 0, 1 }, { "Traffic", "Off|Few|Some|All", &o_trf, 0, 3 },
    { "Master volume", "Off|1|2|3|4|5|6|7|8|9|10", &o_vol, 1, 7 }, { "Music volume", "Off|1|2|3|4|5|6|7|8|9|10", &o_mus, 1, 6 }, { "Effects volume", "Off|1|2|3|4|5|6|7|8|9|10", &o_sfx, 1, 8 },
    { "Music track", "Auto|Daydream|Evening|Bounce|Night", &o_trk, 1, 0 }, { "Tap clicks", "Off|On", &o_ckl, 1, 1 }, { "Chimes", "Off|On", &o_chm, 1, 1 }, { "Stereo", "Center|Spread", &o_pan, 1, 1 },
    { "Autosave", "Off|On", &o_auto, 2, 1 }, { "Clock", "12 hour|24 hour", &o_c24, 2, 0 },
    { "Reset graphics", "tap", 0, 3, 0 }, { "Reset audio", "tap", 0, 3, 1 }, { "Reset all", "tap", 0, 3, 255 },
    { "Music source", "Songs|Synth", &o_msrc, 1, 0 }, { "Song", "Auto|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16|17|18|19|20|21|22|23|24|25|26|27|28|29|30|31|32|33|34|35|36|37|38|39|40|41|42|43|44|45|46|47|48|49|50|51|52|53|54|55|56|57|58|59|60|61|62|63|64|65|66|67|68|69|70|71|72|73|74|75|76|77|78|79|80|81|82|83|84|85|86|87|88|89|90|91|92|93|94|95|96|97|98|99|100|101|102|103|104|105|106|107|108|109|110|111|112|113|114|115|116|117|118|119|120|121|122|123|124|125|126|127|128", &o_song, 1, 0 },
    { "Roofs", "Cutaway|Always|Hide", &o_roof, 0, 0 },
    // (D33, from the PS1 OPTIONS: these are saved in their own block after the others, so old saves load with the defaults)
    { "Needs speed", "Off|Slow|Normal|Fast", &o_need, 2, 2 }, { "Day length", "6 min|12 min|24 min|48 min|144 min|192 min|384 min|768 min", &o_day, 2, 4 }, { "Message time", "Short|Normal|Long", &o_msgt, 2, 1 },
    { "Title music", "Off|On", &o_tmus, 1, 1 }, { "Game music", "Off|On", &o_gmus, 1, 1 }, { "Shuffle songs", "In order|At random", &o_shuf, 1, 1 },
    { "Reset game", "tap", 0, 3, 2 },
    // (D40) the 3D look (Classic: as before D40; Rich: a sky, haze in the distance, highlights; Toon: Rich with outlines round every thing) and the detail (Auto: DSi when the CPU is the DSi's fast one)
    { "3D look", "Classic|Rich|Toon", &o_look, 0, 1 }, { "Detail", "Auto|DS|DSi", &o_detl, 3, 0 },
    { "Textures", "Off|On", &o_tex, 0, 1 },   // (D43: the PS1's patterns on the ground, floors, walls and roofs)
    { "Real time", "Off|On", &o_rt, 2, 0 },
    { "Boreagotchi time", "Game clock|LIVE|Off", &o_gtime, 2, 0 },   // (D53: how the pets live: on the game clock, LIVE (real time while you hold the toy too), or off)   // (D44: the clock is the DS's own: time of day, weekday, season by the month; sleep and work stay quick)
    // (D70) the new Options screen: hold-to-repeat speed, the button hints bar, and the page you left it on (the last one is saved so Options opens where you were)
    { "Hold repeat", "Slow|Normal|Fast", &o_rep, 255, 1 }, { "Hints bar", "Off|On", &o_hint, 255, 1 }, { "Options page", "0|1|2|3|4|5|6|7", &o_tab, 255, 0 },
    { "Cheat traits", "Off|On", &o_cheat, 2, CHEAT_DEF },   // (D73) very strong traits for slots 7 to 10; no medals or high scores while one is on
    { "Pacing version", "Legacy|Current", &o_pacing, 255, 1 },
    { "Pause in menus", "Off|On", &o_pause, 2, 1 },
};
#define OPT_PACING_VERSION 52
#define OPT_PAUSE_MENUS 53
#define OPT_OLD 36   // options saved in the save's first 40 bytes (the rest go in the 'OX' block)
static void open_opts(void); static void opt_enter(void);
#define NOPT ((int)(sizeof OPT / sizeof OPT[0]))
static int opt_cnt(int i) { int n = 1; for (const char *p = OPT[i].vals; *p; p++) if (*p == '|') n++; return n; }
static const char *opt_tok(int i, int n, char *b) { const char *p = OPT[i].vals; while (n-- > 0) { while (*p && *p != '|') p++; if (*p) p++; } int k = 0; while (*p && *p != '|' && k < 15) b[k++] = *p++; b[k] = 0; return b; }
#include <nds.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "ds_pacing.h"
#include "ds_presentation.h"

static DsPacing live_pacing;
static int pacing_rt_was;
static void pacing_reset(void) {
    memset(&live_pacing, 0, sizeof live_pacing);
    pacing_rt_was = 0; rt_jump = 1;
}

#include "bigmap.h"
#include "world_surface.h"
#include "arrival_plan.h"
#include "scene_music.h"
#define OUTINGS_IMPLEMENTATION
#include "outings.h"
#include "outing_links.h"
#include "world_access.h"
#include "audio_slice.h"
#include "ds_menu.h"

int bsprintf(char *o, const char *f, ...) { va_list a; va_start(a, f); int r = vsprintf(o, f, a); va_end(a); return r; }
int bsnprintf(char *o, unsigned cap, const char *f, ...) { va_list a; va_start(a, f); int r = vsnprintf(o, cap, f, a); va_end(a); return r; }
void boot(const char *s) { (void)s; }
void loading(const char *w, int p) { (void)w; (void)p; }
// what bigmap.c (shared with the PS1) asks of the PS1 side: no 8 MB heap here, no world.c height cache, debug counters
int ram8 = 0; void *xalloc(unsigned n) { (void)n; return 0; } int dbg_miss[4]; void world_gh_reset(void) {}

// ---------- the bottom screen: a 256 x 256 16-bit bitmap ----------
static u16 *scr, *scr_sub, *hud;
#define C15(r, g, b) (RGB15(r, g, b) | BIT(15))
static u32 dr_mask;   // (D70) the bands of 16 rows drawn into since it was last cleared: bit k is rows 16k..16k+15; draw_hud() copies and clears only those
static inline void dr_mark(int y, int h) { int a = y >> 4, b = (y + h - 1) >> 4; if (a < 0) a = 0; if (b > 11) b = 11; if (b >= a) dr_mask |= ((2u << b) - 1) & ~((1u << a) - 1); }
static void px(int x, int y, u16 c) { if ((unsigned)x < 256 && (unsigned)y < 192) { scr[y * 256 + x] = c; dr_mask |= 1u << (y >> 4); } }
static void rect(int x, int y, int w, int h, u16 c) {
    if (x < 0) { w += x; x = 0; } if (y < 0) { h += y; y = 0; } if (x + w > 256) w = 256 - x; if (y + h > 192) h = 192 - y; if (w <= 0 || h <= 0) return; dr_mark(y, h);
    u32 cc = (u32)c | ((u32)c << 16);
    for (int j = 0; j < h; j++) { u16 *p = scr + (y + j) * 256 + x; int i = 0, n = w; if (x & 1) { p[0] = c; i = 1; n--; } u32 *q = (u32 *)(p + i); for (int k = 0; k < n / 2; k++) q[k] = cc; if (n & 1) p[i + n - 1] = c; }
}
#include "ds_fonts.h"   // (D65) tools/dsbuild/mk_dsfonts.py: BODY, HEAD, SMALL, NUM, TITLE
// ---- text (D65): five fonts; the s argument of text() / tw() / text_c() ... picks one. Same roles as the PS1's docs/FONTS.md: HEAD bold, BODY clean, SMALL labels, NUM money and clock, TITLE the fun big face.
enum { FS_BODY = 1, FS_HEAD = 2, FS_SMALL = 3, FS_NUM = 4, FS_TITLE = 5 };
enum { AL_C = 0, AL_L = -1, AL_R = 1 };
static int t_tight;   // (D35) 1: the letters one pixel closer (long names on the shop's cards)
static int fnt_sel = FS_BODY;
static void font_select(int f) { fnt_sel = (f >= 1 && f <= 5) ? f : FS_BODY; }   // the font-select API: text_u() and text_cu() use the selected font
static const DsFont *fnt(int s) { if (s < 1) s = 1; if (s > 5) s = 5; return &DSFONT[s - 1]; }
static int th(int s) { return fnt(s)->fcap; }   // the cap height: what looks like "the height" of a line
static int tw(int s, const char *t) {   // the width of a string in pixels, from the pen to the last ink
    const DsFont *f = fnt(s); int w = 0, lastgap = 0;
    for (; *t; t++) { int c = (unsigned char)*t; if (c < 32 || c > 126) continue; c -= 32; w += f->adv[c] - t_tight; lastgap = f->adv[c] - (f->xoff[c] + f->w[c]); }
    return w - (lastgap > 0 ? lastgap - t_tight : 0);
}
// y of text(): the middle row of the capitals is y + 1 in every font, so a call can swap fonts and stay in place
static void text(int x, int y, int s, u16 c, const char *t) {   // a soft shadow under it (a dark outline for TITLE)
    const DsFont *f = fnt(s); int dark = ((c & 31) + ((c >> 5) & 31) + ((c >> 10) & 31)) > 45; u16 sh = C15(0, 2, 8);
    int row0 = y + 1 - f->fcap / 2 + f->fcap - 1 - (f->fb - 1);
    if (s != FS_TITLE && x >= 1 && y >= 3 + f->fcap && row0 >= 1 && row0 + f->fh + 2 < 192) { int ww = tw(s, t) + f->fh; if (x + ww + 3 < 256) {   // (D70) all inside the screen: no bounds test on each pixel
        u16 *base = scr; int pen = x; dr_mark(row0, f->fh + 2);
        for (const char *p = t; *p; p++) { int ch = (unsigned char)*p; if (ch < 32 || ch > 126) continue; ch -= 32;
            const u16 *rw = f->rows + ch * f->fh; int w = f->w[ch], gx = pen + f->xoff[ch];
            for (int r = 0; r < f->fh; r++) { unsigned v = rw[r]; if (!v) continue; u16 *d = base + (row0 + r) * 256 + gx;
                if (dark) { unsigned m = v; while (m) { int q = __builtin_clz(m) - 16; m &= ~(0x8000u >> q); d[q + 257] = sh; } }
                { unsigned m = v; while (m) { int q = __builtin_clz(m) - 16; m &= ~(0x8000u >> q); d[q] = c; } } }
            pen += f->adv[ch] - t_tight; }
        return; } }
    for (int pass = (s == FS_TITLE ? 0 : 1); pass < 2; pass++) { int pen = x;
        for (const char *p = t; *p; p++) { int ch = (unsigned char)*p; if (ch < 32 || ch > 126) continue; ch -= 32;
            const u16 *rw = f->rows + ch * f->fh; int w = f->w[ch], gx = pen + f->xoff[ch];
            for (int r = 0; r < f->fh; r++) { unsigned v = rw[r]; if (!v) continue; int yy = row0 + r;
                for (int q = 0; q < w; q++) if (v >> (15 - q) & 1) {
                    if (pass == 0) { px(gx + q - 1, yy, sh); px(gx + q + 1, yy, sh); px(gx + q, yy - 1, sh); px(gx + q, yy + 1, sh); }
                    else { if (dark && s != FS_TITLE) px(gx + q + 1, yy + 1, sh); px(gx + q, yy, c); } } }
            pen += f->adv[ch] - t_tight; } }
}
// ---- measure, then centre (D65): one place does the sums, so a label sits in the middle of its box whatever it says ----
static const u8 FS_SMALLER[6] = { 0, 3, 1, 0, 3, 2 };   // the next smaller font: HEAD -> BODY -> SMALL; NUM -> SMALL; TITLE -> HEAD
static int fit_font(int s, int w, const char *t) {   // the biggest font from s down that fits w (0 if none)
    while (s) { if (tw(s, t) <= w) return s; s = FS_SMALLER[s]; } return 0; }
static void text_c(int cx, int cy, int s, u16 c, const char *t) { text(cx - tw(s, t) / 2, cy - 1, s, c, t); }   // centred on (cx, cy): cy is the middle row of the capitals
static void text_r(int rx, int cy, int s, u16 c, const char *t) { text(rx - tw(s, t), cy - 1, s, c, t); }       // its right edge at rx
static void text_u(int x, int y, u16 c, const char *t) { text(x, y, fnt_sel, c, t); }
static void text_cu(int cx, int cy, u16 c, const char *t) { text_c(cx, cy, fnt_sel, c, t); }
static int box_mid(int y, int h, int s) { return y + (h - th(s) + 1) / 2 + (th(s) - 1) / 2; }   // the middle row of the capitals for a line centred in a box y..y+h
static void text_box(int x, int y, int w, int h, int s, u16 c, int al, const char *t) {   // t in the box: measured, the font stepped down if it is too wide, cut with a dot as the last resort, then centred both ways (al AL_L / AL_R: 3 px in from that side)
    int pad = al == AL_C ? 1 : 3, f = fit_font(s, w - 2 * pad, t); char b[48];
    if (!f) { f = s; while (FS_SMALLER[f]) f = FS_SMALLER[f]; int n = (int)strlen(t); if (n > 44) n = 44; memcpy(b, t, (size_t)n); b[n] = 0;
        while (n > 1 && tw(f, b) > w - 2 * pad) { n--; b[n] = 0; if (n > 2) b[n - 1] = '.'; } t = b; }
    int tx = al == AL_L ? x + pad : al == AL_R ? x + w - pad - tw(f, t) : x + (w - tw(f, t)) / 2;
    text(tx, box_mid(y, h, f) - 1, f, c, t);
}

// ---------- the map ----------
#define MW 32                 // blocks across the map window, 8 pixels each
#define MH 20                 // blocks down (160 pixels; the text lines go below)
#include "ds_mapview.h"
#include "ds_render_geom.h"
#include "frame_render_policy.h"
#include "park_plan.h"
#include "roof_profile.h"
#include "ds_lot_shell.h"
#include "ds_action_spots.h"
#include "ds_confirm.h"
static int map_x0 = -1, map_y0 = -1;   // moving map viewport, not a fixed window on the capital
static int cur_set, sel_x, sel_y, seed = 1234;
extern int bm_edit_stamp;  // changed by the generator and the neighborhood editor
static BInfo map_cells[MH][MW];  // memoized block info; avoid 640 world queries per cursor move
static int map_cx = -1, map_cy = -1, map_cseed, map_cgen, map_cedit;
static void map_cache_at(int left, int top) {
    if (map_cx == left && map_cy == top && map_cseed == seed &&
        map_cgen == bm_gen && map_cedit == bm_edit_stamp) return;
    int dx = left - map_cx, dy = top - map_cy;
    int same = map_cx >= 0 && map_cy >= 0 && map_cseed == seed &&
               map_cgen == bm_gen && map_cedit == bm_edit_stamp;
    if (same && dy == 0 && (dx == 1 || dx == -1)) {
        for (int y = 0; y < MH; y++) {
            if (dx == 1) {
                memmove(map_cells[y], map_cells[y] + 1, (MW - 1) * sizeof(BInfo));
                bm_block(left + MW - 1, top + y, &map_cells[y][MW - 1]);
            } else {
                memmove(map_cells[y] + 1, map_cells[y], (MW - 1) * sizeof(BInfo));
                bm_block(left, top + y, &map_cells[y][0]);
            }
        }
    } else if (same && dx == 0 && (dy == 1 || dy == -1)) {
        if (dy == 1) {
            memmove(map_cells, map_cells + 1, (MH - 1) * sizeof(map_cells[0]));
            for (int x = 0; x < MW; x++)
                bm_block(left + x, top + MH - 1, &map_cells[MH - 1][x]);
        } else {
            memmove(map_cells + 1, map_cells, (MH - 1) * sizeof(map_cells[0]));
            for (int x = 0; x < MW; x++)
                bm_block(left + x, top, &map_cells[0][x]);
        }
    } else {
        for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++)
            bm_block(left + x, top + y, &map_cells[y][x]);
    }
    map_cx = left; map_cy = top; map_cseed = seed;
    map_cgen = bm_gen; map_cedit = bm_edit_stamp;
}
static u16 lot_rgb(const BInfo *b) {
    if (b->terrain == BT_SEA) return C15(4, 10, 22);
    if (b->lot == LOT_RIVER) return C15(8, 16, 28);
    if (b->lot == LOT_WILD || b->lot == LOT_EMPTY) switch (b->terrain) {
        case BT_BEACH: return C15(27, 25, 15); case BT_GRASS: return C15(9, 19, 7); case BT_FOREST: return C15(4, 13, 5);
        case BT_DESERT: return C15(26, 22, 11); default: return C15(14, 14, 14); }
    if (b->lot == LOT_PARK || b->lot == LOT_SQUARE || b->lot == LOT_SKATE) return C15(12, 25, 9);
    if (b->lot == LOT_FARM) return C15(22, 24, 8);
    if (b->lot <= LOT_APART) return C15(27, 17, 8);                 // homes
    if (b->lot == LOT_TOWER || b->lot == LOT_OFFICE || b->lot == LOT_HOTEL) return C15(18, 20, 26);
    return C15(28, 8, 8);                                            // the places people go
}
// ---------- PROPERTY: the lots you own (kept for good, edited freely) and the rest, which are for sale ----------
// The first home and subsequent properties use the same neighborhood prices.
// A lot you sell goes back to the market (70 % of its price back, what you built there is gone). The lot you are standing on, and your last lot, cannot be sold.
#define OWN_MAX 64
typedef struct { s16 bx, by; } OwnL;
static OwnL own[OWN_MAX]; static int nown;
static int funds, lot_bx = -1, lot_by = -1, home_bx = -1, home_by = -1;   // lot_bx/by: the lot you are on now; home_bx/by: the one you live in (always one of yours)
static int is_home(int bx, int by) { return home_bx == bx && home_by == by; }
static int lot_owned(int bx, int by) { for (int i = 0; i < nown; i++) if (own[i].bx == bx && own[i].by == by) return 1; return 0; }
static int lot_price(const BInfo *b) {   // 0: not for sale (the sea, a river)
    if (b->terrain == BT_SEA || b->lot == LOT_RIVER || b->lot == LOT_SPACE || b->lot == LOT_OBS) return 0;
    int p;
    switch (b->lot) {
        case LOT_WILD: p = 600; break; case LOT_EMPTY: p = 1200; break; case LOT_FARM: p = 4000; break; case LOT_PARK: p = 5000; break;
        case LOT_COTTAGE: p = 3500; break; case LOT_HOUSE: p = 6000; break; case LOT_TOWN: p = 9000; break; case LOT_TWO: p = 11000; break; case LOT_APART: p = 14000; break;
        case LOT_SQUARE: case LOT_SKATE: p = 8000; break; case LOT_CAFE: case LOT_CONV: case LOT_GAS: p = 12000; break; case LOT_DINER: case LOT_BAR: case LOT_SALON: p = 16000; break;
        case LOT_SHOP: case LOT_GYM: case LOT_POOL: case LOT_ARCADE: case LOT_INN: p = 18000; break; case LOT_SCHOOL: case LOT_OFFICE: case LOT_CLINIC: case LOT_LIBRARY: p = 22000; break;
        case LOT_HOTEL: case LOT_CINEMA: case LOT_SPA: case LOT_GALLERY: case LOT_RESTAURANT: p = 30000; break; case LOT_TOWER: p = 45000; break; default: p = 10000; }
    if (b->terrain == BT_BEACH) p = p * 6 / 5; else if (b->terrain == BT_FOREST || b->terrain == BT_ROCKY) p = p * 9 / 10;
    return (p + (int)(b->h & 15) * 50) / 4 / 50 * 50;
}
static int lot_sell_price(const BInfo *b) { return lot_price(b) * 7 / 10; }
static void own_add(int bx, int by) { if (!lot_owned(bx, by) && nown < OWN_MAX) { own[nown].bx = (s16)bx; own[nown].by = (s16)by; nown++; } }
static void own_remove(int bx, int by) { for (int i = 0; i < nown; i++) if (own[i].bx == bx && own[i].by == by) { own[i] = own[--nown]; return; } }
static int hit(int x, int y, int w, int h, int tx, int ty);
static void prop_trade(void);
static void say(const char *m); static int shop_lot(int p);
static int map_enter, ne_on, ne_tool, ne_lot_i, ne_g_i, ne_road = 1, ne_radius = 1, ne_last_x = -1, ne_last_y;
static const u8 NELOT[] = { LOT_HOUSE, LOT_COTTAGE, LOT_TOWN, LOT_TWO, LOT_APART, LOT_SHOP, LOT_DINER, LOT_OFFICE, LOT_PARK, LOT_SCHOOL, LOT_GYM, LOT_CAFE, LOT_TOWER, LOT_EMPTY, LOT_FARM };
static const u8 NEG[] = { BT_GRASS, BT_FOREST, BT_DESERT, BT_ROCKY, BT_BEACH, BT_SEA };
static const char *const NEGN[] = { "Grass", "Forest", "Desert", "Rocky", "Beach", "Sea" };
static const char *const NETN[7] = { "Lot", "Ground", "Road", "Up", "Down", "Wild", "Undo" };
static int ne_near(int bx, int by) { int bi = 0, bd = 1 << 30; for (int i = 0; i < bm_nset(); i++) { const Settle *s2 = bm_set(i); int dx = bx - s2->x, dy = by - s2->y, d = dx * dx + dy * dy; if (d < bd) { bd = d; bi = i; } } return bi; }
static void ne_cell(int bx, int by) {   // the tool on one block, the same changes the PS1 neighbourhood editor makes
    if (bx < 0 || by < 0 || bx >= BM_N || by >= BM_N) return;
    BInfo b0; bm_block(bx, by, &b0);
    switch (ne_tool) {
        case 1: bm_ovr_set(bx, by, BO_GROUND, NEG[ne_g_i]); break;
        case 3: case 4: if(!bm_ovr_sculpt(bx,by,ne_radius,ne_tool==3?1:-1))say("Terrain edit table full"); break;
        case 2: bm_ovr_set(bx, by, BO_ROAD, ne_road ? 3 : 0); break;
        case 0: { int lot = NELOT[ne_lot_i]; if (b0.set == 255) { bm_ovr_set(bx, by, BO_TERR, ne_near(bx, by)); bm_ovr_set(bx, by, BO_ROAD, 3); } bm_ovr_set(bx, by, BO_LOT, lot); } break;
        case 5: bm_ovr_set(bx, by, BO_TERR, 255); bm_ovr_set(bx, by, BO_ROAD, 0); bm_ovr_set(bx, by, BO_LOT, LOT_WILD); break;
        case 6: bm_ovr_set(bx, by, BO_NONE, 0); break;
    }
}
static void chip(int x, int y, int w, int h, const char *t, int on) {
    rect(x, y, w, h, on ? C15(31, 31, 20) : C15(2, 4, 12)); rect(x + 1, y + 1, w - 2, h - 2, on ? C15(1, 13, 13) : C15(6, 12, 26)); text_box(x, y, w, h, h > 17 ? FS_HEAD : FS_BODY, C15(31, 31, 31), AL_C, t);   // (D65) measured and centred in the chip, whatever it says
}
static void map_chip(int px_, int py_) {   // a tap on the strip under the map
    if (lot_bx < 0) { if (hit(2, 178, 140, 14, px_, py_)) map_enter = 1; return; }
    if (!ne_on) {
        if (hit(229, 178, 25, 14, px_, py_)) ne_on = 1; else if (hit(202, 178, 25, 14, px_, py_)) open_opts();
        else if (hit(56, 178, 38, 14, px_, py_)) map_enter = 1;
        else if (hit(96, 178, 62, 14, px_, py_)) prop_trade();
        else if (hit(2, 178, 52, 14, px_, py_) && lot_owned(sel_x, sel_y) && !is_home(sel_x, sel_y)) { BInfo b; bm_block(sel_x, sel_y, &b); if (b.terrain == BT_SEA) say("Cannot live at sea"); else { home_bx = sel_x; home_by = sel_y; say("Welcome home! Your new place"); map_enter = 1; } }   // (the old home stays yours, as a property)
        return; }
    for (int i = 0; i < 7; i++) if (hit(2 + i * 36, 162, 34, 13, px_, py_)) ne_tool = i;
    if (hit(2, 177, 110, 13, px_, py_)) { if (ne_tool == 0) ne_lot_i = (ne_lot_i + 1) % (int)sizeof NELOT; else if (ne_tool == 1) ne_g_i = (ne_g_i + 1) % 6; else if (ne_tool == 2) ne_road ^= 1; else if (ne_tool == 3 || ne_tool == 4) ne_radius = (ne_radius + 1) % 3; }
    if (hit(212, 177, 40, 13, px_, py_)) ne_on = 0;
}
#define DS_POP_MAX 2000                // the most bores you can meet, talk to and take into a household on this map (the PS1 has 3700)
#define DS_FAM_MAX 640                 // the most households (the PS1 has 874 to 1748); every home on the map belongs to one of them
#include "ds_resident_home.h"
typedef DsHomeRoster PopB;
static PopB popb[DS_FAM_MAX]; static int pop_nb, pop_fam, pop_per, pop_born;
/* Households for the DS's smaller memory budget. Old worlds retain their
 * original population order (so existing saves keep their towns). Version 8
 * visits all settlements at each radius before taking the next ring: smaller
 * towns no longer turn into ghost towns when the capital consumes the cap. */
static void pop_add(int bx, int by, int unique) {
    if (bx < 0 || by < 0 || bx >= BM_N || by >= BM_N ||
        pop_nb >= DS_FAM_MAX || pop_fam >= DS_FAM_MAX || pop_per >= DS_POP_MAX) return;
    if (unique) for (int q = 0; q < pop_nb; q++)
        if (popb[q].bx == bx && popb[q].by == by) return;
    BInfo b; bm_block(bx, by, &b);
    if (b.terrain == BT_SEA || b.lot < LOT_HOUSE || b.lot > LOT_APART) return;
    int fam = bm_units(&b);
    if (fam < 1) fam = 1;
    if (fam > DS_FAM_MAX - pop_fam) fam = DS_FAM_MAX - pop_fam;
    if (fam < 1) return;
    int per = 0;
    for (int f = 0; f < fam; f++) per += 1 + (int)((b.h >> (f & 15) * 2) & 3) % 4;
    if (per > DS_POP_MAX - pop_per) per = DS_POP_MAX - pop_per;
    if (per < fam) fam = per;
    if (fam < 1) return;
    popb[pop_nb].bx = (u16)bx; popb[pop_nb].by = (u16)by;
    popb[pop_nb].first=(u16)(pop_per+1);
    popb[pop_nb].fam = (u8)(fam > 255 ? 255 : fam);
    popb[pop_nb].per = (u8)(per > 255 ? 255 : per);
    pop_nb++; pop_fam += fam; pop_per += per;
}
static void pop_build(void) {
    pop_nb = pop_fam = pop_per = pop_born = 0;
    if (bm_gen < 8) {
        /* Exact pre-v8 traversal, including its early-cap behavior. */
        for (int si = 0; si < bm_nset() && pop_per < DS_POP_MAX && pop_fam < DS_FAM_MAX; si++) {
            const Settle *st = bm_set(si); int r = st->r + 1; if (r > 14) r = 14;
            for (int d = 0; d <= r && pop_per < DS_POP_MAX && pop_fam < DS_FAM_MAX; d++)
                for (int yy = -d; yy <= d; yy++) for (int xx = -d; xx <= d; xx++) {
                    if ((xx < 0 ? -xx : xx) != d && (yy < 0 ? -yy : yy) != d) continue;
                    pop_add(st->x + xx, st->y + yy, 0);
                }
        }
    } else {
        /* Population can be packed, but it must be geographically spread. */
        for (int d = 0; d <= 14 && pop_per < DS_POP_MAX && pop_fam < DS_FAM_MAX; d++) {
            for (int si = 0; si < bm_nset() && pop_per < DS_POP_MAX && pop_fam < DS_FAM_MAX; si++) {
                const Settle *st = bm_set(si); int r = st->r + 1; if (r > 14) r = 14;
                if (d > r) continue;
                for (int yy = -d; yy <= d; yy++) for (int xx = -d; xx <= d; xx++) {
                    if ((xx < 0 ? -xx : xx) != d && (yy < 0 ? -yy : yy) != d) continue;
                    pop_add(st->x + xx, st->y + yy, 1);
                }
            }
        }
    }
}
static int pop_at(int bx, int by, int *fam) { for (int i = 0; i < pop_nb; i++) if (popb[i].bx == bx && popb[i].by == by) { if (fam) *fam = popb[i].fam; return popb[i].per; } if (fam) *fam = 0; return 0; }
static int starter_price(const BInfo *b, int x, int y) {
    return b->lot >= LOT_HOUSE && b->lot <= LOT_APART && !pop_at(x, y, 0) ? shop_lot(lot_price(b)) : 0;
}
static void town_pick(int si) {   // the nearest home inside that settlement (so a new life starts in a town, with a street and neighbours)
    const Settle *st = bm_set(si); sel_x = st->x; sel_y = st->y;
    for (int d = 0; d <= 16; d++) for (int yy = -d; yy <= d; yy++) for (int xx = -d; xx <= d; xx++) { if ((xx < 0 ? -xx : xx) != d && (yy < 0 ? -yy : yy) != d) continue;
        int bx = st->x + xx, by = st->y + yy; if (bx < 0 || by < 0 || bx >= BM_N || by >= BM_N) continue; BInfo b; bm_block(bx, by, &b);
        if (b.terrain == BT_SEA || b.set != si || b.lot < LOT_HOUSE || b.lot > LOT_APART) continue;
        if (lot_bx < 0 && funds > 0) { int price = starter_price(&b, bx, by); if (!price || price > funds) continue; }
        sel_x = bx; sel_y = by; return;
    }
}
static void draw_map(void) {
    const Settle *s = bm_set(cur_set);
    if (map_x0 < 0 || map_y0 < 0)
        ds_mapview_follow(&map_x0, &map_y0, sel_x, sel_y, MW, MH, BM_N, 1);
    int x0 = map_x0, y0 = map_y0;
    map_cache_at(x0, y0);
    for (int j = 0; j < MH; j++) for (int i = 0; i < MW; i++) {
        BInfo b = map_cells[j][i]; int bx = x0 + i, by = y0 + j;
        if (bx < 0 || by < 0 || bx >= BM_N || by >= BM_N) { rect(i * 8, j * 8, 8, 8, 0); continue; }
        rect(i * 8, j * 8, 8, 8, lot_rgb(&b));
        if (b.terrain != BT_SEA) {   // the streets: along the top and left of the block
            if (b.road & 1) rect(i * 8, j * 8, 8, 1, C15(9, 9, 10));
            if (b.road & 2) rect(i * 8, j * 8, 1, 8, C15(9, 9, 10));
        }
        if (lot_owned(bx, by)) { u16 g = is_home(bx, by) ? C15(31, 26, 4) : C15(8, 28, 31);   /* gold: your home; light blue: a property you own */ rect(i * 8, j * 8, 8, 1, g); rect(i * 8, j * 8 + 7, 8, 1, g); rect(i * 8, j * 8, 1, 8, g); rect(i * 8 + 7, j * 8, 1, 8, g); }
        if (bx == sel_x && by == sel_y) { rect(i * 8, j * 8, 8, 1, 31 | 31 << 5 | 31 << 10 | BIT(15)); rect(i * 8, j * 8 + 7, 8, 1, 0xFFFF); rect(i * 8, j * 8, 1, 8, 0xFFFF); rect(i * 8 + 7, j * 8, 1, 8, 0xFFFF); }
    }
    rect(0, 160, 256, 32, C15(3, 3, 5));
    BInfo b; bm_block(sel_x, sel_y, &b);
    char t[48];
    if (lot_bx < 0) {
        int price = starter_price(&b, sel_x, sel_y);
        snprintf(t, sizeof t, "%.14s   Funds $%d", s->name, funds);
        text_box(4, 160, 248, 15, FS_BODY, C15(31,31,31), AL_L, t);
        if (price) {
            snprintf(t, sizeof t, "Buy %s $%d", bm_lot_name(b.lot), price);
            chip(2, 178, 140, 14, t, price <= funds);
        } else text_box(4, 178, 140, 14, FS_SMALL, C15(31,31,31), AL_L, "Choose a vacant home");
        text_box(150, 177, 102, 14, FS_BODY, C15(31,31,31), AL_R, "A Buy   B Back");
    } else if (!ne_on) {
        int own_ = lot_owned(sel_x, sel_y), price = shop_lot(lot_price(&b)), fm, pp = pop_at(sel_x, sel_y, &fm), home = is_home(sel_x, sel_y), mv = own_ && !home;
        BoreTrail trail;bm_trail_plan(sel_x,sel_y,&b,&trail);
        const char *trailname=bm_trail_label(trail.kind);
        sprintf(t, "%.15s", trailname?trailname:bm_lot_name(b.lot)); text_box(2, 159, 146, 11, FS_HEAD, C15(31, 31, 22), AL_L, t);   // (D65) row A: the lot and what it is; row B (small): the town, who lives there, where; row C: the buttons
        if (own_) { int tw_ = home ? 44 : 64; rect(150, 160, tw_, 10, home ? C15(31, 24, 2) : C15(8, 26, 31)); text_box(150, 160, tw_, 10, FS_BODY, C15(8, 4, 0), AL_C, home ? "HOME" : "PROPERTY"); }
        else if (price && pp) text_box(150, 159, 104, 11, FS_BODY, C15(20, 22, 28), AL_L, "Family home");   // (someone lives there: not for sale)
        else if (price) { sprintf(t, "FOR SALE  %d", price); text_box(150, 159, 104, 11, FS_BODY, C15(31, 24, 10), AL_L, t); }
        else text_box(150, 159, 104, 11, FS_BODY, C15(20, 22, 28), AL_L, "Not for sale");
        char nbn_[24]; const char *tn_ = bm_nb_name(sel_x, sel_y, nbn_); if (!tn_) tn_ = s->name;   // (D81) a gen 7 town shows the neighbourhood's name (MAPLE HEIGHTS, OLD TOWN)
        if (pp && !own_) sprintf(t, "%.17s  %d bores  %d,%d", tn_, pp, sel_x, sel_y); else sprintf(t, "%.17s  %d,%d  pop %d/%d", tn_, sel_x, sel_y, pop_per + pop_born, DS_POP_MAX); (void)fm; (void)mv;
        text_box(2, 170, 252, 9, FS_SMALL, C15(24, 27, 31), AL_L, t);
        if (mv) chip(2, 179, 52, 12, "Move in", 0);
        chip(56, 179, 38, 12, "Visit", 0);
        if (own_) { char sb[24]; sprintf(sb, "Sell %d", lot_sell_price(&b)); chip(96, 179, 62, 12, sb, 0); }
        else if (price && !pp) { char bb[24]; sprintf(bb, "Buy %d", price); chip(96, 179, 62, 12, bb, funds >= price); }
        chip(202, 179, 25, 12, "Opt", 0); chip(229, 179, 25, 12, "Edit", 0);
    } else {
        for (int i = 0; i < 7; i++) chip(2 + i * 36, 162, 34, 13, NETN[i], ne_tool == i);
        const char *v = ne_tool == 0 ? bm_lot_name(NELOT[ne_lot_i]) : ne_tool == 1 ? NEGN[ne_g_i] : ne_tool == 2 ? (ne_road ? "Add road" : "Remove road") : (ne_tool == 3 || ne_tool == 4) ? (ne_radius == 0 ? "Brush 1x1" : ne_radius == 1 ? "Brush 3x3" : "Brush 5x5") : 0;
        if (v) chip(2, 177, 110, 13, v, 0); else text_box(2, 177, 200, 13, FS_BODY, C15(24, 28, 31), AL_L, "Drag across the map");
        if (v) text_box(114, 177, 94, 13, FS_SMALL, C15(24, 28, 31), AL_L, "tap = next");
        chip(212, 177, 40, 13, "Done", 0);
    }
}

// ---------- the top screen: one lot in 3D ----------
#define T 330                  // a tile in 4.12 fixed point (1.0 = 4096), so a 13-tile lot is about a unit wide
#define LOTN 13
static int polys, gy_off, polys_last, fps_now, ui_n; static volatile int ui_fps, st_rec;   // (gy_off: the rise of a storey being drawn, D36)
static inline int tl(int t) { return (t - LOTN) * T; }   // tile coordinate -> centred model coordinate
// ---- (D39) GX DISPLAY LISTS: the lot's 3D is written into RAM as the geometry engine's own packed commands and sent to it by DMA.
// The still part (ground, floors, walls, things, streets, the lots round) is recorded only when something in it changes; what moves is recorded every frame.
// Saves the ARM9 nearly all of its 3D work; vertices that share two coordinates with the one before go as one word (VTX_XY / XZ / YZ).
#define GXS_MAX 49152
#define GXD_MAX 24576
#define GXW_MAX 16384
static u32 gx_wlb[2][GXW_MAX + 64] __attribute__((aligned(32)));   // (D41) the world round the lot
#define GXB_MAX 16384
static u32 gx_blb[2][GXB_MAX + 64] __attribute__((aligned(32)));   // (D41) the lot's build (lawn, floors, walls, roof)
static u32 gx_slb[2][GXS_MAX + 64] __attribute__((aligned(32))), gx_dlb[2][GXD_MAX + 64] __attribute__((aligned(32)));   // (two of each: one is being sent while the next is written)
// A FRAME is a run of pieces (the moving list cut where a sim's cached model goes in, the still list, the swap), sent one after another by DMA (channel 0)
// from the vblank interrupt: the 3D goes out on a steady beat whatever the game loop is doing.
typedef struct { const u32 *p; int n; } GSeg;
typedef struct { GSeg s[48]; int ns,bad; } GFrm;
static GFrm gfr[2]; static volatile int gf_ready = -1, gf_fly = -1, gf_busy, gf_on, gf_shown; static int gf_ss;   // (gf_ss: where the piece being written began)

#ifdef DSTEST
volatile int test_scene
#ifdef AUTOSC
    = AUTOSC
#endif
    ; volatile int prof_ms[12]; static u32 prof_t[12], prof_last;   // (test builds only: where the ARM9's time goes, ms a second: steps, 2D and logic, moving list, still signature and list, DMA, the rest)
static inline u32 prof_now(void) { u16 lo = TIMER_DATA(0); u16 hi = TIMER_DATA(1); if (TIMER_DATA(0) < lo) hi = TIMER_DATA(1); return ((u32)hi << 16) | lo; }
#define PROF(k) do { u32 _n = prof_now(); prof_t[k] += _n - prof_last; prof_last = _n; } while (0)
u32 dbg_pt[3]; volatile int dbg_ui[4], dbg_mb[8], dbg_log[48][6], dbg_logn;   // dbg_log: passes of 3+ vblanks: vblank, steps, the HUD and the status draw in ticks   // (D70) ticks (33.5 MHz) of the last draw_hud pieces, draw_top_status, draw_ui; and the micro-bench of rect, text_box, face, chip
#define DBGT(k, ...) do { u32 _a = prof_now(); __VA_ARGS__; dbg_ui[k] = (int)(prof_now() - _a); } while (0)
#else
#define PROF(k) do {} while (0)
#define DBGT(k, ...) do { __VA_ARGS__; } while (0)
#endif
static int dpass;          // (D39) 0: draw everything (straight to the GPU), 1: the still part only (recorded once), 2: what moves only (every frame)
static u32 gx_base, gx_spec; static int gx_far = 12; static u32 *gxb; static int gxn, gxh, gxk = 4, gx_cap, gx_full, gx_lx, gx_ly, gx_lz, gx_lv; static u32 gx_mat, gx_nrm, gx_col, gx_attr;
static inline void gx_id(u32 id) { if (gxk >= 4) { gxh = gxn++; gxb[gxh] = 0; gxk = 0; } gxb[gxh] |= id << (gxk++ * 8); }
static inline void gx_c1(u32 id, u32 v) { gx_id(id); gxb[gxn++] = v; }
ITCM_CODE static void gx_c0(u32 id) { gxk = 4; gx_id(id); gxb[gxn++] = 0; gxk = 4; }   // (a command with no parameters gets a packed word of its own and a dummy zero, as GBATEK asks)
static int tx_want, gx_txp, imm_txp = -2;
static void gx_begin(u32 *b, int cap) { gxb = b; gxn = 0; gxk = 4; gx_cap = cap - 32; gx_full = 0; gx_lv = 0; gx_mat = gx_nrm = gx_col = ~0u; tx_want = -1; gx_txp = -2; }
static int gx_end(void) { gxb = 0; return gxn; }
static void gx_fmt(u32 attr) {   // the polygon attributes (takes effect at the next BEGIN): recorded, or straight to the GPU
    gx_attr = attr; if (gxb) { if (gxn > gx_cap) return; gx_c1(0x29, attr); gx_c1(0x40, GL_QUADS); gx_lv = 0; } else { glEnd(); glPolyFmt(attr); glBegin(GL_QUADS); } }
static void gx_pid(int id) {   // (D40) a polygon id for what follows (outlines are drawn where the id changes): only when outlines are on, each id costs a BEGIN
    if (gxb && (o_out || o_look == 2) && gxn < gx_cap) { gx_c1(0x29, (gx_base & ~0x3F000000u) | ((u32)id << 24)); gx_c1(0x40, GL_QUADS); gx_lv = 0; } }
static void gx_run(const u32 *b, int n) {   // send a list to the geometry FIFO by DMA (channel 0) and wait for it
    if (n <= 0) return; DC_FlushRange(b, n * 4); while (DMA_CR(0) & DMA_BUSY) {}
    DMA_SRC(0) = (u32)b; DMA_DEST(0) = 0x4000400; DMA_CR(0) = DMA_FIFO | n; while (DMA_CR(0) & DMA_BUSY) {} }
static GFrm *gf_rec;   // the frame whose moving list is being written (0: none)
static void gf_add(const u32 *p,int n){
    if(!gf_rec||n<=0)return;
    if(!p||gf_rec->ns>=48){gf_rec->bad=1;return;}
    gf_rec->s[gf_rec->ns].p=p;gf_rec->s[gf_rec->ns].n=n;gf_rec->ns++;
}
static void gf_cut(void) { if (gf_rec) { gf_add(gxb + gf_ss, gxn - gf_ss); gf_ss = gxn; gxk = 4; } }   // end the piece written so far (the next command starts a fresh packed word)
// ---- (D85) THOUGHT BUBBLES over heads, as the PS1's: the need a sim is thinking about, in a bubble over its head. They are hardware sprites (the main engine's OBJ layer, VRAM bank E): no polygons,
// nothing redrawn in the HUD, and the position goes out with the 3D frame it belongs to (gf_kick), so a bubble keeps to its head. bub_calc() (below, before the vblank handler) works out which sims get one.
#define BUB_MAX 4
static u16 bub_oam[2][BUB_MAX][3]; static u8 bub_n[2], bub_vis;   // the OAM words of the frame being built / sent (two lists, as the 3D's)
static void bub_apply(int b) {   // (from the vblank interrupt) the bubbles of the frame that goes out now
    volatile u16 *o = (volatile u16 *)0x07000000; int n = bub_n[b];
    for (int k = 0; k < BUB_MAX; k++) { if (k < n) { o[k * 4 + 1] = bub_oam[b][k][1]; o[k * 4 + 2] = bub_oam[b][k][2]; o[k * 4] = bub_oam[b][k][0]; } else o[k * 4] = 0x200; }
    bub_vis = (u8)n; }
static void bub_hide(void) { bub_n[0] = bub_n[1] = 0; if (bub_vis) { volatile u16 *o = (volatile u16 *)0x07000000; for (int k = 0; k < BUB_MAX; k++) o[k * 4] = 0x200; bub_vis = 0; } }
static void gf_kick(u32 vb) {   // (from the vblank interrupt) the next frame, if one is ready and it is its turn
    if (!gf_on || gf_busy || gf_ready < 0 || (!o_fps30 && (vb & 1))) return;
    gf_fly = gf_ready; gf_ready = -1; gf_shown++; gf_busy = 1; bub_apply(gf_fly);   // (the pieces one after another, waiting on each: a DMA-end interrupt chain hung the sound's FIFO in melonDS)
    for (int k = 0; k < gfr[gf_fly].ns; k++) { const GSeg *g = &gfr[gf_fly].s[k]; DMA_SRC(0) = (u32)g->p; DMA_DEST(0) = 0x4000400; DMA_CR(0) = DMA_FIFO | (u32)g->n; while (DMA_CR(0) & DMA_BUSY) {} }
    gf_busy = 0; }
static void gf_stop(void) { gf_on = 0; while (gf_busy) {} gf_ready = -1; }   // (before the CPU writes to the GPU itself: the title, Create-a-Sim and the Map)
// (D43) TEXTURES: the PS1's ground, floor, wall and roof patterns (tools/dsbuild/mk_dstex.py -> ds_tex.h), 8x8 16-bit textures in VRAM bank A, one a cell, laid
// on each face by its plane (the ground by x and z, a wall by its run and its height). They hold the pattern's light and shade; the colour is the material's.
// Far off (the far ring, the horizon) nothing is textured: the plain colour is the pattern's average, a mip level of one texel, and the haze is over it.
#include "ds_tex.h"
static int far_lod;
static inline void gx_tex(int ax, int x, int y, int z) {   // the texture coordinate before a vertex (ax: 0 the ground, 1 a face along z, 2 a face along x)
    int sc = ax == 0 ? x : ax == 1 ? z : x, tc = ax == 0 ? z : -y; int sh = ax == 0 ? 10 : 11; gx_c1(0x22, (u32)(((sc * 199) >> sh) & 0xFFFF) | ((u32)((tc * 199) >> sh) << 16)); }   // (D86: a wall's pattern is twice as wide: one texel was about a pixel, and the stripes and bricks shimmered and tore)
static inline int gx_txon(void) {   // the texture for the next quad (0: none); emits the change
    int w = far_lod || !o_tex ? -1 : tx_want; if (w != gx_txp) { gx_c1(0x2A, w < 0 ? 0 : (u32)(w * 16) | (1u << 16) | (1u << 17) | (7u << 26)); gx_txp = w; } return w >= 0; }
static inline void gx_v(int x, int y, int z) {   // one vertex: the shortest command that sets it
    u32 xy = (u32)(x & 0xFFFF) | ((u32)y << 16);
    if (gx_lv) { if (z == gx_lz) { gx_c1(0x25, xy); goto done; } if (y == gx_ly) { gx_c1(0x26, (u32)(x & 0xFFFF) | ((u32)z << 16)); goto done; } if (x == gx_lx) { gx_c1(0x27, (u32)(y & 0xFFFF) | ((u32)z << 16)); goto done; } }
    gx_id(0x23); gxb[gxn++] = xy; gxb[gxn++] = (u32)(z & 0xFFFF);
done: gx_lx = x; gx_ly = y; gx_lz = z; gx_lv = 1; }
static u16 sky_key_light = RGB15(27, 25, 21), sky_fill_light = RGB15(7, 10, 17);
static void gx_cam(int dist, int pitch, int yaw, int cx, int cy, int cz) {   // (D39) the projection, the camera, the lights and the material into the list (the CPU must not write to the GPU while a frame is being sent)
    int nr = dist >= 10240 ? 4096 * 3 / 4 : dist * 3 / 10 < 700 ? 700 : dist * 3 / 10, ymax = mulf32(nr, tanLerp(degreesToAngle(40) >> 1)), xmax = mulf32(ymax, 256 * 4096 / 192), fr = 4096 * gx_far;   // (D55: zoomed in, the near plane stays in front of the sim: the camera was nearer than 0.75 and the faces were cut into shards)   // (D40: the far plane goes with the view: 14 to 22 units)
    gx_c1(0x10, 0); gx_c0(0x15); gx_id(0x18); u32 *o = &gxb[gxn]; memset(o, 0, 64);
    o[0] = (u32)divf32(2 * nr, 2 * xmax); o[5] = (u32)divf32(2 * nr, 2 * ymax); o[10] = (u32)-divf32(fr + nr, fr - nr); o[11] = (u32)-4096; o[14] = (u32)-divf32(2 * mulf32(fr, nr), fr - nr); gxn += 16;
    gx_c1(0x10, 2); gx_c0(0x15); gx_c1(0x10, 1);
    gx_id(0x1C); gxb[gxn++] = 0; gxb[gxn++] = 0; gxb[gxn++] = (u32)-dist;
    int c = cosLerp(pitch), sn = sinLerp(pitch); gx_id(0x1A); o = &gxb[gxn]; o[0] = 4096; o[1] = 0; o[2] = 0; o[3] = 0; o[4] = (u32)c; o[5] = (u32)sn; o[6] = 0; o[7] = (u32)-sn; o[8] = (u32)c; gxn += 9;
    c = cosLerp(yaw); sn = sinLerp(yaw); gx_id(0x1A); o = &gxb[gxn]; o[0] = (u32)c; o[1] = 0; o[2] = (u32)-sn; o[3] = 0; o[4] = 4096; o[5] = 0; o[6] = (u32)sn; o[7] = 0; o[8] = (u32)c; gxn += 9;
    gx_id(0x1C); gxb[gxn++] = (u32)-cx; gxb[gxn++] = (u32)-cy; gxb[gxn++] = (u32)-cz;
    if (lit_on) { gx_c1(0x31, gx_spec);
        gx_c1(0x32, (0u << 30) | ((u32)(-358 & 0x3FF) << 20) | ((u32)(-281 & 0x3FF) << 10) | (u32)(230 & 0x3FF)); gx_c1(0x33, (0u << 30) | sky_key_light);
        gx_c1(0x32, (1u << 30) | ((u32)(358 & 0x3FF) << 20) | ((u32)(51 & 0x3FF) << 10) | (u32)(-358 & 0x3FF)); gx_c1(0x33, (1u << 30) | sky_fill_light); }
    gx_c1(0x29, gx_base); gx_c1(0x40, GL_QUADS); gx_lv = 0;
}
static void gx_push(int x, int y, int z) { if (gxb) { gx_c0(0x11); gx_id(0x1C); gxb[gxn++] = (u32)x; gxb[gxn++] = (u32)y; gxb[gxn++] = (u32)z; gx_lv = 0; } else { glPushMatrix(); glTranslatef32(x, y, z); } }   // (a far lot drawn round its own centre: no 16-bit overflow)
static void gx_pop(void) { if (gxb) { gx_c1(0x12, 1); gx_lv = 0; } else glPopMatrix(1); }
ITCM_CODE static void qd_n(int x0, int y0, int z0, int x1, int y1, int z1, int x2, int y2, int z2, int x3, int y3, int z3, u16 c, u32 nm) {   // (D39) recording, the normal known (a box face)
    if (gxn > gx_cap) { gx_full = 1; return; }
    if (lit_on) { u32 m = (u32)(c | BIT(15)) | ((u32)RGB15(((c & 31) * 11) >> 4, (((c >> 5) & 31) * 11) >> 4, (((c >> 10) & 31) * 11) >> 4) << 16);
        if (m != gx_mat || nm != gx_nrm) { if (m != gx_mat) gx_c1(0x30, m); gx_c1(0x21, nm); gx_mat = m; gx_nrm = nm; } }
    else if (c != gx_col) { gx_c1(0x20, c); gx_col = c; }
    y0 += gy_off; y1 += gy_off; y2 += gy_off; y3 += gy_off;
    if (gx_txon()) { int ax = nm == NORMAL_PACK(0, 511, 0) ? 0 : (nm == NORMAL_PACK(511, 0, 0) || nm == NORMAL_PACK(-511, 0, 0)) ? 1 : 2;
        gx_tex(ax, x0, -y0, z0); gx_v(x0, -y0, z0); gx_tex(ax, x1, -y1, z1); gx_v(x1, -y1, z1); gx_tex(ax, x2, -y2, z2); gx_v(x2, -y2, z2); gx_tex(ax, x3, -y3, z3); gx_v(x3, -y3, z3); polys += 2; return; }
    gx_v(x0, -y0, z0); gx_v(x1, -y1, z1); gx_v(x2, -y2, z2); gx_v(x3, -y3, z3); polys += 2;
}
#define NRM_NX NORMAL_PACK(-511, 0, 0)
#define NRM_PX NORMAL_PACK(511, 0, 0)
#define NRM_NZ NORMAL_PACK(0, 0, -511)
#define NRM_PZ NORMAL_PACK(0, 0, 511)
#define NRM_UP NORMAL_PACK(0, 511, 0)
ITCM_CODE static void qd(int x0, int y0, int z0, int x1, int y1, int z1, int x2, int y2, int z2, int x3, int y3, int z3, u16 c) {
    if (gxb) {   // (D39) recording
        if (gxn > gx_cap) { gx_full = 1; return; }
        if (lit_on) { u32 m = (u32)(c | BIT(15)) | ((u32)RGB15(((c & 31) * 11) >> 4, (((c >> 5) & 31) * 11) >> 4, (((c >> 10) & 31) * 11) >> 4) << 16), nm = 0;
            s64 ux = x1 - x0, uy = y0 - y1, uz = z1 - z0, vx = x3 - x0, vy = y0 - y3, vz = z3 - z0, inx = uy * vz - uz * vy, iny = uz * vx - ux * vz, inz = ux * vy - uy * vx; int s = lit_sgn * 511;
            if (!inx && !iny) nm = NORMAL_PACK(0, 0, inz > 0 ? s : -s); else if (!inx && !inz) nm = NORMAL_PACK(0, iny > 0 ? s : -s, 0); else if (!iny && !inz) nm = NORMAL_PACK(inx > 0 ? s : -s, 0, 0);
            else { float nx = (float)inx, ny = (float)iny, nz = (float)inz, l = nx * nx + ny * ny + nz * nz; if (l > 0) { float k = 511.0f * lit_sgn / __builtin_sqrtf(l); nm = NORMAL_PACK((int)(nx * k), (int)(ny * k), (int)(nz * k)); } }
            if (m != gx_mat || nm != gx_nrm) { if (m != gx_mat) gx_c1(0x30, m); gx_c1(0x21, nm); gx_mat = m; gx_nrm = nm; } }
        else if (c != gx_col) { gx_c1(0x20, c); gx_col = c; }
        y0 += gy_off; y1 += gy_off; y2 += gy_off; y3 += gy_off;
        if (gx_txon()) { int ax = 0; { s64 ux = x1 - x0, uy = y1 - y0, uz = z1 - z0, vx = x3 - x0, vy = y3 - y0, vz = z3 - z0, nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
                if (nx < 0) nx = -nx; if (ny < 0) ny = -ny; if (nz < 0) nz = -nz; ax = ny >= nx && ny >= nz ? 0 : nx >= nz ? 1 : 2; }
            gx_tex(ax, x0, -y0, z0); gx_v(x0, -y0, z0); gx_tex(ax, x1, -y1, z1); gx_v(x1, -y1, z1); gx_tex(ax, x2, -y2, z2); gx_v(x2, -y2, z2); gx_tex(ax, x3, -y3, z3); gx_v(x3, -y3, z3); polys += 2; return; }
        gx_v(x0, -y0, z0); gx_v(x1, -y1, z1); gx_v(x2, -y2, z2); gx_v(x3, -y3, z3); polys += 2; return; }
    if (lit_on) {   // lit: set the material from the colour, then the normal (which computes the lit colour); no glColor after it
        glMaterialf(GL_DIFFUSE, (u16)(c | BIT(15))); glMaterialf(GL_AMBIENT, (u16)(RGB15(((c & 31) * 11) >> 4, (((c >> 5) & 31) * 11) >> 4, (((c >> 10) & 31) * 11) >> 4)));
        s64 ux = x1 - x0, uy = y0 - y1, uz = z1 - z0, vx = x3 - x0, vy = y0 - y3, vz = z3 - z0, inx = uy * vz - uz * vy, iny = uz * vx - ux * vz, inz = ux * vy - uy * vx;
        int s = lit_sgn * 511;   // (D35) a box face lies along an axis: its normal is known without floats or a square root (the ARM9 has no FPU; this was most of a frame)
        if (!inx && !iny) { if (inz) glNormal(NORMAL_PACK(0, 0, inz > 0 ? s : -s)); }
        else if (!inx && !inz) glNormal(NORMAL_PACK(0, iny > 0 ? s : -s, 0));
        else if (!iny && !inz) glNormal(NORMAL_PACK(inx > 0 ? s : -s, 0, 0));
        else { float nx = (float)inx, ny = (float)iny, nz = (float)inz, l = nx * nx + ny * ny + nz * nz;
            if (l > 0) { float k = 511.0f * lit_sgn / __builtin_sqrtf(l); glNormal(NORMAL_PACK((int)(nx * k), (int)(ny * k), (int)(nz * k))); } }
    } else glColor(c);
    y0 += gy_off; y1 += gy_off; y2 += gy_off; y3 += gy_off;
    { int w = far_lod || !o_tex ? -1 : tx_want;   // (D52) the direct path (the Map's lot picture, the title) takes the patterns too
      if (w != imm_txp) { GFX_TEX_FORMAT = w < 0 ? 0 : (u32)(w * 16) | (1u << 16) | (1u << 17) | (7u << 26); imm_txp = w; }
      if (w >= 0) { int ax; { s64 ux = x1 - x0, uy = y1 - y0, uz = z1 - z0, vx = x3 - x0, vy = y3 - y0, vz = z3 - z0, nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
                if (nx < 0) nx = -nx; if (ny < 0) ny = -ny; if (nz < 0) nz = -nz; ax = ny >= nx && ny >= nz ? 0 : nx >= nz ? 1 : 2; }
            #define ITX(x, y, z) { int sc_ = ax == 0 ? (x) : ax == 1 ? (z) : (x), tc_ = ax == 0 ? (z) : -(y); int sh_ = ax == 0 ? 10 : 11; GFX_TEX_COORD = (u32)(((sc_ * 199) >> sh_) & 0xFFFF) | ((u32)((tc_ * 199) >> sh_) << 16); }
            ITX(x0, -y0, z0) glVertex3v16(x0, -y0, z0); ITX(x1, -y1, z1) glVertex3v16(x1, -y1, z1); ITX(x2, -y2, z2) glVertex3v16(x2, -y2, z2); ITX(x3, -y3, z3) glVertex3v16(x3, -y3, z3); polys += 2; return;
            #undef ITX
      } }
    glVertex3v16(x0, -y0, z0); glVertex3v16(x1, -y1, z1); glVertex3v16(x2, -y2, z2); glVertex3v16(x3, -y3, z3); polys += 2;
}
ITCM_CODE static u16 shade(u16 c, int k) {   // k/8 of the colour
    int r = ((c & 31) * k) >> 3, g = (((c >> 5) & 31) * k) >> 3, b = (((c >> 10) & 31) * k) >> 3;   // (k is never negative: >> 3 is / 8)
    return (u16)(RGB15(r > 31 ? 31 : r, g > 31 ? 31 : g, b > 31 ? 31 : b) | BIT(15));
}
ITCM_CODE static void ground(int x0, int z0, int x1, int z1, int y, u16 c) { if (x0 > x1) { int t = x0; x0 = x1; x1 = t; } if (z0 > z1) { int t = z0; z0 = z1; z1 = t; } qd(x0, y, z0, x1, y, z0, x1, y, z1, x0, y, z1, c); }
ITCM_CODE static void block(int x0, int z0, int x1, int z1, int y0, int y1, u16 wall, u16 roof) {   // a box (y up is negative in this view: we flip below)
    if (x0 > x1) { int t = x0; x0 = x1; x1 = t; } if (z0 > z1) { int t = z0; z0 = z1; z1 = t; } if (y1 > y0) { int t = y0; y0 = y1; y1 = t; }   // (D39: always wound the same way, so the GPU can skip the faces turned away)
    if (gxb) { u16 sw = shade(wall, 6);   // (D39) recording: the five normals are known
        qd_n(x0, y0, z0, x1, y0, z0, x1, y1, z0, x0, y1, z0, wall, NRM_NZ); qd_n(x1, y0, z0, x1, y0, z1, x1, y1, z1, x1, y1, z0, sw, NRM_PX);
        qd_n(x1, y0, z1, x0, y0, z1, x0, y1, z1, x1, y1, z1, wall, NRM_PZ); qd_n(x0, y0, z1, x0, y0, z0, x0, y1, z0, x0, y1, z1, sw, NRM_NX);
        // A repeating facade belongs on vertical faces only.
        int surface = tx_want;
        if (surface == TX_WINDOWS) tx_want = TX_NONE;
        qd_n(x0, y1, z0, x1, y1, z0, x1, y1, z1, x0, y1, z1, roof, NRM_UP);
        tx_want = surface;
        return; }
    qd(x0, y0, z0, x1, y0, z0, x1, y1, z0, x0, y1, z0, wall);
    qd(x1, y0, z0, x1, y0, z1, x1, y1, z1, x1, y1, z0, shade(wall, 6));
    qd(x1, y0, z1, x0, y0, z1, x0, y1, z1, x1, y1, z1, wall);
    qd(x0, y0, z1, x0, y0, z0, x0, y1, z0, x0, y1, z1, shade(wall, 6));
    int surface = tx_want;
    if (surface == TX_WINDOWS) tx_want = TX_NONE;
    qd(x0, y1, z0, x1, y1, z0, x1, y1, z1, x0, y1, z1, roof);
    tx_want = surface;
}
static void gable(int x0, int z0, int x1, int z1, int y, int ridge, u16 roof) {   // a pitched roof, ridge along x
    int zm = (z0 + z1) / 2;
    qd(x0, y, z0, x1, y, z0, x1, y + ridge, zm, x0, y + ridge, zm, roof);
    qd(x0, y + ridge, zm, x1, y + ridge, zm, x1, y, z1, x0, y, z1, shade(roof, 6));
    qd(x0, y, z0, x0, y, z1, x0, y + ridge, zm, x0, y + ridge, zm, shade(roof, 5));   // (D36: the gable ends; they were drawn with y the wrong way up, under the ground)
    qd(x1, y, z0, x1, y + ridge, zm, x1, y, z1, x1, y + ridge, zm, shade(roof, 5));
}
static int fm_season(void);

// Two sloping rings share the widest row. Their four normals are fixed for
// the display list, sparing ARM9 eight normalizations per tree. The immediate
// preview uses the same corner positions and qd's normal calculation.
static void crown_ring(int x, int z, int lo, int hi, int r, int t, u16 color) {
    int up = r > t ? 300 : -300;
    u16 side = shade(color, 7);
#define LEAVES(a,b,c,d,e,f,g,h,paint,nx,nz) do { \
    if (gxb) qd_n(a,lo,b,c,lo,d,e,hi,f,g,hi,h,paint,NORMAL_PACK(nx,up,(u32)(nz))); \
    else qd(a,lo,b,c,lo,d,e,hi,f,g,hi,h,paint); \
} while (0)
    LEAVES(x-r,z-r,x+r,z-r,x+t,z-t,x-t,z-t,color,0,-414);
    LEAVES(x+r,z-r,x+r,z+r,x+t,z+t,x+t,z-t,side,414,0);
    LEAVES(x+r,z+r,x-r,z+r,x-t,z+t,x+t,z+t,color,0,414);
    LEAVES(x-r,z+r,x-r,z-r,x-t,z-t,x-t,z+t,side,-414,0);
#undef LEAVES
}

static void tree(int x, int z, int s) {
    // Preserve the old footprint and use 14 quads instead of 15. The skyward
    // plane catches the snow while the needles below keep their winter green.
    static const u16 foliage[4][3] = {
        { C15(5,14,7), C15(9,21,6), C15(17,25,8) },
        { C15(4,12,8), C15(6,18,8), C15(12,22,9) },
        { C15(13,6,4), C15(23,12,4), C15(30,20,6) },
        { C15(5,10,11), C15(12,18,18), C15(27,29,30) }
    };
    const u16 *leaf = foliage[fm_season()];
    int foot = -(s * 3 / 8), rim = -(s * 11 / 16), top = -s;
    int a = s / 4, b = s / 2;
    block(x-s/10,z-s/10,x+s/10,z+s/10,0,foot,C15(13,8,4),C15(10,6,4));
    crown_ring(x,z,foot,rim,a,b,leaf[0]);
    crown_ring(x,z,rim,top,b,a,leaf[1]);
    if (gxb) qd_n(x-a,top,z-a,x+a,top,z-a,x+a,top,z+a,x-a,top,z+a,leaf[2],NRM_UP);
    else ground(x-a,z-a,x+a,z+a,top,leaf[2]);
}
static void person(int x, int z, u16 c, int yaw) {   // a person: one quad that faces the camera
    int s = T, hx = (s * sinLerp(yaw)) >> 13, hz = (s * cosLerp(yaw)) >> 13;
    qd(x - hx, 0, z - hz, x + hx, 0, z + hz, x + hx, -s * 2, z + hz, x - hx, -s * 2, z - hz, c);
    qd(x + hx, 0, z + hz, x - hx, 0, z - hz, x - hx, -s * 2, z - hz, x + hx, -s * 2, z + hz, c);   // (D39: and its back, for the faces the GPU skips)
}
static u16 seas(u16 c) {   // (D50) the grass as the season makes it, as the PS1's world.c skin_c: spring greener, autumn toward brown, winter toward snow (summer as it is)
    int s = fm_season(); if (s == 1) return c;
    int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31, tr, tg, tb, f; if (s == 0) { tr = 9; tg = 27; tb = 8; f = 8; } else if (s == 2) { tr = 24; tg = 15; tb = 6; f = 11; } else { tr = 29; tg = 30; tb = 31; f = 15; }
    r += (tr - r) * f / 16; g += (tg - g) * f / 16; b += (tb - b) * f / 16; return (u16)(r | g << 5 | b << 10 | 0x8000); }
static u32 hsh(u32 a); static void roof_shape(int X0, int Z0, int X1, int Z1, int ry, int sty, int rise, u16 rc, u16 wc); static const u16 ROOFC[6];
// (D82) THE PS1'S ROOF AND WALL RULES, mirrored (world.c is not in the DS build): roof_pick / world_roof_of (the form: hip, gable, front gable or flat, the colour, the pitch),
// world_roof_rgb (ROOFC below), world_plan_wall_rgb (a neighbourhood's six materials: PWALL15 and PWTX) and far.c's wallc (FWALL15). The DS's sty: 1 flat, 2 gable, 3 hip, 4 front gable.
#define PWALL_LIST C15(20, 11, 8), C15(26, 26, 22), C15(26, 22, 16), C15(17, 13, 9), C15(25, 24, 22), C15(14, 13, 12)
static const u16 PWALL15[6] = { PWALL_LIST };   // BRICK, CLAPBOARD, STUCCO, SHINGLE WALL, BEADBOARD, STONE WALL: the average of each one's four colours (world.c wp_top)
#define W8(r, g, b) C15((r) >> 3, (g) >> 3, (b) >> 3)
static const u16 FWALL15[10] = { W8(226, 214, 190), W8(176, 96, 76), W8(236, 234, 226), W8(214, 190, 150), W8(160, 160, 164), W8(180, 200, 214), W8(186, 206, 170), W8(226, 180, 180), W8(120, 140, 160), W8(150, 120, 96) };   // far.c's wallc
static void roof_dice(int x, int y, int w, int d, int top, const LotPlan *known, int *sty, int *pit, int *col) {   // roof_pick: x y the building's north-west tile in the whole map, w d its size in tiles, top its storeys over the ground one; known: its lot's plan (a home's roof comes from it)
    u32 h = bm_hash(x, y, bm_seed() ^ 0x500Fu); int s = bore_generated_roof(h,w,d,top);
    *col = (int)((h >> 4) % 6); *pit = 1 + (int)((h >> 8) & 1);
    if (bm_gen >= 7 && known && known->type != HT_NONE) { const LotPlan *pp = known; s = pp->roof == RF_HIP || pp->type == HT_MANSION ? 0 : pp->roof == RF_FRONT && (pp->type == HT_COMPACT || pp->type == HT_BOX || pp->type == HT_TWO) ? 3 : 1;
        *col = (pp->pal + pp->rcol * 3) % 6; *pit = pp->type <= HT_RANCH ? 1 : 2; }
    *sty = s == 0 ? 3 : s == 1 ? 2 : s == 2 ? 1 : 4; }
static int plan_roof(const LotPlan *pl, int *sty, int *pit, int *col) {   // a home's roof from the town plan alone (the plan branch of roof_dice)
    if (!pl || !pl->type) return 0; roof_dice(0, 0, 0, 0, 0, pl, sty, pit, col); return 1; }
static int roof_far7(int bx, int by, const BInfo *b, int *sty, int *pit, int *col, int *home, int *pwall) {   // world_roof_of through bm_lot_foot, what far.c does for every building it draws: 0 if nothing stands on the lot
    u8 ft[5]; LotPlan pl; if (bx < 0 || bx >= BM_N || by < 0 || by >= BM_N || !bm_lot_foot(bx, by, b, ft, &pl)) return 0;
    const LotPlan *pq = &pl; LotPlan q; if (bm_gen >= 7 && pl.pal == 255) { bm_lot_plan(bx, by, b, &q); pq = &q; }
    roof_dice(bx * BM_BLK + ft[0], by * BM_BLK + ft[1], ft[2] - ft[0] + 1, ft[3] - ft[1] + 1, bm_storeys(b) - 1, pq, sty, pit, col);
    *home = ft[4]; *pwall = ft[4] && bm_gen >= 7 && b->set != 255 && pq->type ? (pq->pal * 2 + pq->wall) % 6 : -1; return 1; }
static u16 far_wall7(const BInfo *b, int pwall) { return pwall >= 0 ? PWALL15[pwall] : FWALL15[b->lot == LOT_TOWER ? 8 : (b->h >> 20) % 8u]; }   // far.c: a plan home's material, else the lot's hash (a tower 8)
static u16 map_wall7(const BInfo *b, int home, int pwall) {   // the town model's walls (main.c d_bld): a plan home's material, an older home's by its dice, a block of flats, a tower, a civic building or a shop
    static const u16 OLD[6] = { W8(240, 226, 186), W8(196, 214, 232), W8(238, 208, 128), W8(244, 244, 238), W8(232, 186, 178), W8(184, 196, 178) };
    int l = b->lot; return pwall >= 0 ? PWALL15[pwall] : home ? OLD[(u8)(b->h >> 8) % 6] : l == LOT_APART ? W8(214, 170, 140) : (l == LOT_TOWER || l == LOT_OFFICE || l == LOT_HOTEL) ? W8(168, 184, 210) : (l == LOT_SCHOOL || l == LOT_LIBRARY || l == LOT_GALLERY || l == LOT_CLINIC || l == LOT_CINEMA) ? W8(236, 228, 212) : W8(214, 220, 240); }
/* A planned L-house garage is a lower wing, not an unrelated dark slab.
 * The lot preview and far city use the same exposed plan rectangle, colour
 * and roof form. No eave crosses the shared wall with the taller house.
 * Its compact distant ridge fits the existing display-list budget. */
static void ds_l_garage_model(const LotPlan *pl, int ox, int oz,
                               int sty, int pit, int col, u16 wall, int distant)
{
    int x0, z0, x1, z1;
    if (!pl || pl->type != HT_L ||
        !ds_l_garage_rect(BM_LOT0, pl->x0, pl->x1, pl->wx0, pl->wx1,
                           pl->wy0, pl->wy1, &x0, &z0, &x1, &z1)) return;
    int X0 = ox + tl(2 * x0), X1 = ox + tl(2 * x1);
    int Z0 = oz + tl(2 * z0), Z1 = oz + tl(2 * z1);
    u16 wc = shade(wall, 7), rc = ROOFC[col % 6];
    tx_want = -1;
    block(X0, Z0, X1, Z1, 0, -2 * T, wc, rc);
    if (!distant || (ds_world_far_budget(polys+10)&&(!gxb||gxn+170<gx_cap))) {
        static const s16 PITCH[3] = { 110, 170, 250 };
        int eave = T / 3, west = pl->wx0 < pl->x0;
        /* Lift the lower roof slightly over the garage's flat wall cap;
         * otherwise two coplanar roof faces shimmer as the camera moves. */
        roof_shape(X0 - (west ? eave : 0), Z0 - eave,
                   X1 + (west ? 0 : eave), Z1 + eave,
                   -2 * T - T / 16, sty,
                   PITCH[pit >= 0 && pit < 3 ? pit : 1], rc, wc);
    }
}
/* Both the neighborhood lot preview and distant city now depict the
 * *actual kind* of place: a paved skate plaza, quarter banks, funbox and
 * rail. Previously the map showed nine trees and the far view one crate.
 * This is an inexpensive LOD silhouette, not duplicate playable geometry.
 * The playable lot still uses the full collision-matched curved ramps. */
static void ds_skate_preview(int ox, int oz)
{
    int x0 = ox + tl(2), x1 = ox + tl(24);
    int zn = oz + tl(2), zin = oz + tl(6);
    int zs = oz + tl(24), zsin = oz + tl(20);
    int low = -26, high = -T * 5 / 2 - 26;
    u16 concrete = C15(20, 20, 22), slope = C15(15, 17, 20);
    tx_want = TX_PAVING;
    ground(ox + tl(0), oz + tl(0), ox + tl(26), oz + tl(26),
           low, concrete);
    tx_want = -1;
    /* North and south quarter-pipe banks, continuous inclined faces. */
    qd(x0, high, zn, x1, high, zn, x1, low, zin, x0, low, zin, slope);
    qd(x0, low, zsin, x1, low, zsin, x1, high, zs, x0, high, zs, slope);
    /* A recognizable raised funbox and the approach to its two ends. */
    block(ox + tl(9), oz + tl(10), ox + tl(17), oz + tl(16),
          low, -T / 2, C15(12, 14, 17), C15(23, 23, 25));
    qd(ox + tl(6), low, oz + tl(11), ox + tl(9), -T / 2, oz + tl(11),
       ox + tl(9), -T / 2, oz + tl(15), ox + tl(6), low, oz + tl(15),
       C15(18, 19, 22));
    qd(ox + tl(17), -T / 2, oz + tl(11), ox + tl(20), low, oz + tl(11),
       ox + tl(20), low, oz + tl(15), ox + tl(17), -T / 2, oz + tl(15),
       C15(18, 19, 22));
    /* The metal grind rail must read as a narrow rail, not a skyscraper. */
    block(ox + tl(6), oz + tl(7), ox + tl(14), oz + tl(7) + T / 7,
          low, -T / 4, C15(10, 11, 12), C15(27, 27, 28));
}
static int r7_bx = -1, r7_by = -1;   // the block the lot being drawn (far_lot, draw_lot) stands on
#ifdef DSTEST
volatile unsigned ds_proxy_shells,ds_proxy_triangles;
volatile unsigned ds_proxy_near_attempts,ds_proxy_near_bodies,ds_proxy_near_degraded;
#endif
#define DS_PROXY_HEIGHT (T * 21 / 5) // same as WHF, the actual playable storey
static void ds_proxy_box(DsShellRect r,int ox,int oz,int bottom,int top,u16 wall,u16 roof,int tex){
    if(!ds_shell_valid(r))return;
    tx_want=tex;
    int before=polys;
    block(ox+tl(2*r.x0),oz+tl(2*r.z0),ox+tl(2*r.x1),oz+tl(2*r.z1),bottom,top,wall,roof);
    tx_want=-1;
#ifdef DSTEST
    if(polys-before==10){ds_proxy_shells++;ds_proxy_triangles+=(unsigned)(polys-before);}
#else
    (void)before;
#endif
}
static void ds_proxy_roof(DsShellRect r,int ox,int oz,int top,int sty,int pit,u16 rc,u16 wc){
    if(!ds_shell_valid(r))return;
    // Near-shell pass (far_lod==2) reserves all roof planes up front.
    // The compact roof keeps its pitch; only parapets/eaves are omitted.
    int previous_lod=far_lod;
    if(!far_lod&&(!ds_world_detail_budget(polys+80)||(gxb&&gxn+1050>=gx_cap)))
        far_lod=2; // retain the ridge, omit fascia while the list is tight
    static const s16 PITCH[3]={110,170,250};
    roof_shape(ox+tl(2*r.x0),oz+tl(2*r.z0),ox+tl(2*r.x1),oz+tl(2*r.z1),
               top-4,sty,PITCH[pit>=0&&pit<3?pit:1],rc,wc);
    far_lod=previous_lod;
}
static int ds_draw_planned_proxy(const BInfo*b,const LotPlan*p,int ox,int oz){
    DsLotShell s;
    if(bm_gen<7||r7_bx<0||!ds_lot_shell(b,p,r7_bx,r7_by,&s))return 0;
    int boxes=1+ds_shell_valid(s.wing)+ds_shell_valid(s.loft);
#ifdef DSTEST
    if(far_lod==2)ds_proxy_near_attempts++;
#endif
    int quota=ds_proxy_shell_quota(polys,gxb?gx_cap-gxn:-1,boxes);
    if(!quota)return 1;
    int sty,pit,col;roof_dice(r7_bx*BM_BLK+s.body.x0+BM_LOT0,
        r7_by*BM_BLK+s.body.z0+BM_LOT0,s.body.x1-s.body.x0,s.body.z1-s.body.z0,
        ds_shell_valid(s.loft),p,&sty,&pit,&col);
    static const u16 PUBLIC[4]={C15(30,28,22),C15(28,20,16),C15(20,24,30),C15(30,30,30)};
    int material=s.home&&p->type?(p->pal*2+p->wall)%6:-1;
    u16 wc=material>=0?PWALL15[material]:PUBLIC[b->h&3u];
    if(s.home&&!p->type){
        unsigned h=((unsigned)r7_bx*73856093u^(unsigned)r7_by*19349663u)*2654435761u+12345u;
        wc=PUBLIC[(h>>9)&3u];
    }
    static const s8 MAT[6]={TX_BRICK,TX_CLAPBOARD,TX_STUCCO,TX_SHINGLE_WALL,TX_BEADBOARD,TX_STONE_WALL};
    int tex=s.home?(material>=0?MAT[material]:TX_CLAPBOARD):TX_WINDOWS;
    u16 rc=ROOFC[col%6];
    int top=-DS_PROXY_HEIGHT;
#ifdef DSTEST
    int before_body=polys;
#endif
    ds_proxy_box(s.body,ox,oz,0,top,wc,rc,tex);
#ifdef DSTEST
    if(far_lod==2&&polys-before_body==10)ds_proxy_near_bodies++;
    if(far_lod==2&&quota<boxes)ds_proxy_near_degraded++;
#endif
    if(quota>1){
        if(ds_shell_valid(s.wing))ds_proxy_box(s.wing,ox,oz,0,top,wc,rc,tex);
        else ds_proxy_box(s.loft,ox,oz,top,2*top,wc,rc,tex);
    }
    if(quota>2)ds_proxy_box(s.loft,ox,oz,top,2*top,wc,rc,tex);
    // The quota includes a compact roof for every body it admits.
    if(quota<boxes){
        ds_proxy_roof(s.body,ox,oz,top,sty,pit,rc,wc);
        if(quota>1)ds_proxy_roof(s.wing,ox,oz,top,sty,pit,rc,wc);
        return 1;
    }
    DsShellRect lower=s.body;
    if(ds_shell_valid(s.loft)){
        if(s.north)lower.z1=s.loft.z0;else lower.z0=s.loft.z1;
        ds_proxy_roof(s.loft,ox,oz,2*top,sty,pit,rc,wc);
    }
    ds_proxy_roof(lower,ox,oz,top,sty,pit,rc,wc);
    ds_proxy_roof(s.wing,ox,oz,top,sty,pit,rc,wc);
    return 1;
}
static void ds_park_picture(const BInfo*b,const LotPlan*pl,int ox,int oz,int detail){
    int square=b->lot==LOT_SQUARE,north=pl&&pl->face==LF_NORTH;
    // Merge horizontal equal-material runs. Draw paths before trees;
    // distant LOD keeps the first four real landmarks, never random ones.
    for(int y=0;y<13;y++)for(int x=0;x<13;){
        int m=park_surface(b->h,square,north,x,y),end=x+1;
        while(end<13&&park_surface(b->h,square,north,end,y)==m)end++;
        if(m!=PARK_GRASS&&ds_world_far_budget(polys+2)&&(!gxb||gxn+45<gx_cap)){
            // DS uses a paved fountain garden rather than the PS1 pond water.
            u16 c=m==PARK_SOIL?C15(16,12,7):C15(21,20,17);
            tx_want=m==PARK_SOIL?TX_GRAVEL:TX_PAVING;
            ground(ox+tl(x*2),oz+tl(y*2),ox+tl(end*2),oz+tl((y+1)*2),-26,c);
        }
        x=end;
    }
    tx_want=-1;
    for(int i=0,x,y;i<(detail?11:4)&&park_tree_at(b->h,square,north,i,&x,&y);i++){
        if(!ds_world_detail_budget(polys+32)||(gxb&&gxn+160>=gx_cap))break;
        tree(ox+tl(2*x+1),oz+tl(2*y+1),T*2);
    }
}
static void draw_lot(const BInfo *b, int yaw, const LotPlan *pl) {   // (D79: pl, the town plan's home for the lot, when the world is version 7)
    u32 h = b->h; int k = b->lot;
    int tr = pl && ((k >= LOT_HOUSE && k <= LOT_TWO) || k == LOT_PARK) ? BT_GRASS : b->terrain;   // (D80: lawn in a dry town for homes and parks)
    u16 grass = tr == BT_DESERT ? C15(24, 20, 10) : tr == BT_ROCKY ? C15(13, 13, 13) : tr == BT_BEACH ? C15(26, 24, 14) : C15(11, 20, 8);
    if (b->terrain == BT_SEA) { grass = C15(5, 12, 24); } else if (tr == BT_GRASS || tr == BT_FOREST) grass = seas(grass);
    // The map preview does not need a quad per build cell. Match the
    // larger lawn patches used in Live and use a single quad for plain
    // ground/water. Each rectangle owns its cells exactly once.
    int step=ds_preview_ground_step(LOTN,o_chk,b->terrain==BT_SEA);
    for(int z=0;z<LOTN;z+=step)for(int x=0;x<LOTN;x+=step){
        int X=ds_preview_ground_end(x,step,LOTN),Z=ds_preview_ground_end(z,step,LOTN);
        u16 color=step==2&&((x/2+z/2)&1)?shade(grass,7):grass;
        ground(tl(x*2),tl(z*2),tl(X*2),tl(Z*2),0,color);
    }
    /* The map's lot picture must reflect this block's real planned
     * streets, not paint both sides as road on every rural/urban lot.
     * Older saves keep their original two-strip preview. */
    { unsigned roads = ds_preview_road_mask(b->road, pl && bm_gen >= 7);
      if (roads & 1) ground(tl(-2), tl(-2), tl(LOTN * 2 + 2), tl(0), 0, C15(8, 8, 9));
      if (roads & 2) ground(tl(-2), tl(0), tl(0), tl(LOTN * 2 + 2), 0, C15(8, 8, 9));
      if ((roads & 6) && !(roads & 1))
          ground(tl(-2), tl(-2), tl(0), tl(0), 0, C15(8, 8, 9)); }
    if(b->terrain==BT_SEA)return;
    if(ds_draw_planned_proxy(b,pl,0,0))return;
    if(bm_gen>=9&&k==LOT_POOL){
        int w=6+(h&1),d=4+((h>>1)&1),z=pl&&pl->face==LF_NORTH?13-3-d:3;
        ground(tl(0),tl(0),tl(26),tl(26),-24,C15(24,24,23));
        ground(tl(6),tl(2*z),tl(2*(3+w)),tl(2*(z+d)),-32,C15(5,12,24));return;
    }
    if(k==LOT_RIVER){
        if(b->road&BR_MEGA){ground(tl(4),tl(0),tl(18),tl(26),-26,C15(5,12,24));}
        else ground(tl(0),tl(4),tl(26),tl(18),-26,C15(5,12,24));
        return;
    }
    if (k == LOT_WILD || k == LOT_EMPTY) { for (int i = 0; i < 5; i++) tree(tl(3 + (int)((h >> (i * 4)) & 15) * 2 % 22), tl(3 + (int)((h >> (i * 4 + 2)) & 15) * 2 % 22), T * 2); return; }
    if (k == LOT_SKATE) { ds_skate_preview(0, 0); return; }
    if(k==LOT_PARK||k==LOT_SQUARE){ds_park_picture(b,pl,0,0,1);return;}
    if (pl && bm_gen >= 7 && k == LOT_POOL) { ground(tl(2), tl(2), tl(24), tl(24), 2, C15(24, 24, 23)); ground(tl(6), tl(6), tl(20), tl(18), 3, C15(8, 20, 30)); return; }   // (D81: a pool lot is a paved deck, no building)
    if (pl && bm_gen >= 7 && k == LOT_FARM && pl->face == LF_NONE) { for (int r = 1; r < 12; r += 2) ground(tl(2), tl(2 * r), tl(24), tl(2 * r + 2), 3, C15(14, 9, 5)); for (int r = 2; r < 11; r += 2) for (int c = 1; c < 12; c += 2) ground(tl(2 * c), tl(2 * r), tl(2 * c + 2), tl(2 * r + 2), 4, C15(20, 24, 6)); return; }   // (D81: a field: crop rows, no barn)
    int w = 10 + (int)(h & 3) * 2, d = 8 + (int)((h >> 2) & 3) * 2, x0 = 4 + (24 - w) / 2 / 2 * 2 - 4, z0 = 4;
    int st = bm_storeys(b); int hh = (k >= LOT_SHOP ? 2 : 2) * st + (st == 1 ? 2 : 0);
    u16 walls[6] = { C15(26, 22, 16), C15(24, 14, 10), C15(22, 24, 26), C15(26, 26, 18), C15(16, 22, 14), C15(24, 20, 22) };
    u16 wall = walls[(h >> 8) % 6];
    if (k >= LOT_SHOP && k != LOT_PARK) wall = k == LOT_TOWER || k == LOT_OFFICE || k == LOT_HOTEL ? C15(16, 20, 26) : C15(27, 12, 10);
    int rs7 = 0, rp7 = 0, rc7 = 0, rh7 = 0, rw7 = -1, rf7 = r7_bx >= 0 && roof_far7(r7_bx, r7_by, b, &rs7, &rp7, &rc7, &rh7, &rw7); if (rf7) wall = map_wall7(b, rh7, rw7);   // (D82: the PS1's walls and roof for the lot's building)
    int X0 = tl(x0), X1 = tl(x0 + w), Z0 = tl(z0), Z1 = tl(z0 + d), Y = -(hh * T), nth = 0, p7 = pl && pl->type && k <= LOT_APART;
    if (p7) { X0 = tl(2 * (pl->x0 - BM_LOT0)); X1 = tl(2 * (pl->x1 - BM_LOT0 + 1)); Z0 = tl(2 * (pl->y0 - BM_LOT0)); Z1 = tl(2 * (pl->y1 - BM_LOT0 + 1)); nth = pl->face == LF_NORTH;
        if (pl->wx1 && pl->type != HT_L) { int wa = pl->wx0 - BM_LOT0, wb = pl->wx1 - BM_LOT0 + 1; if (wa < pl->x0 - BM_LOT0) wb = pl->x0 - BM_LOT0; else wa = pl->x1 - BM_LOT0 + 1; X0 = X0 < tl(2 * wa) ? X0 : tl(2 * wa); X1 = X1 > tl(2 * wb) ? X1 : tl(2 * wb); }   // (D82: a terrace's second home: the picture shows both under one roof, as far_lot)
        if (pl->drv) ground(tl(2 * (pl->drv - BM_LOT0)), nth ? tl(0) : Z1, tl(2 * (pl->drv - BM_LOT0 + 2)), nth ? Z0 : tl(26), -26, C15(20, 20, 20));
        int sw = nth ? 0 : 26 * T; (void)sw; }
    else if (pl && bm_gen >= 7 && pl->face == LF_NORTH && k > LOT_APART) { int a = tl(26) + tl(0) - Z1, c = tl(26) + tl(0) - Z0; Z0 = a; Z1 = c; nth = 1; }   // (D81: a north-facing building is turned over)
    block(X0, Z0, X1, Z1, 0, Y, wall, wall);
    // The facade occupies three equal bays. Wind each panel like its wall.
    int facade_z=nth?Z0-14:Z1+14;
    for(int r=0;r<st;r++)for(int bay=0;bay<3;bay++){
        int center=X0+(2*bay+1)*(X1-X0)/6, half=(X1-X0)/13;
        int left=center-half,right=center+half,door=r==0&&bay==1;
        int a=nth?left:right,bx=nth?right:left;
        int low=door?0:-T*(1+2*r),high=door?-3*T/2:-T*(2+2*r);
        qd(a,low,facade_z,bx,low,facade_z,bx,high,facade_z,a,high,facade_z,
           door?C15(14,9,6):C15(14,21,26));
    }
    block((X0 + X1) / 2 + T, Z0 + T / 2, (X0 + X1) / 2 + T * 3 / 2, Z0 + T, Y, Y - T * 3 / 2, C15(12, 6, 5), C15(12, 6, 5));   // a chimney
    { u32 rh = hsh(h ^ 0x500Fu); int sty = 2 + ((rh >> 2) & 1), pt = 1 + (int)((rh >> 8) & 1), cl = (int)((rh >> 4) % 6); static const s16 PIT[3] = { 110, 170, 250 };   // (D42: the map's picture has the lot's real roof)
      if (p7 && k <= LOT_APART) plan_roof(pl, &sty, &pt, &cl);   // (D80: the plan's roof, the same as in the lot)
      if (rf7) { sty = rs7; pt = rp7; cl = rc7; }   // (D82: world_roof_of)
      roof_shape(X0 - T / 3, Z0 - T / 3, X1 + T / 3, Z1 + T / 3, Y, sty, PIT[pt], ROOFC[cl], wall);
      if (p7 && pl->type == HT_L) ds_l_garage_model(pl, 0, 0, sty, pt, cl, wall, 0); }
    if (p7) { for (int i = 0; i < 2; i++) tree(tl(2 * (pl->x0 - BM_LOT0) / 2 + 3 + i * 9), nth ? tl(26 - 3) : tl(3), T * 2); }   // (the plan's yard: a tree or two behind)
    else if (k <= LOT_APART) {   // a fence and a pool behind, or a garden
        int bk = (int)((h >> 12) % 6);
        if (bk == 0) ground(tl(x0 + 1), tl(z0 + d + 2), tl(x0 + w - 1), tl(z0 + d + 6), -24, C15(6, 18, 28));
        else if (bk == 1) for (int i = 0; i < 3; i++) tree(tl(x0 + 2 + i * 3), tl(z0 + d + 4), T);
        if ((h >> 15) % 5 < 3) { int fz = tl(z0 + d + 8); for (int i = 0; i < 6; i++) block(tl(x0) + i * (X1 - X0) / 6, fz, tl(x0) + i * (X1 - X0) / 6 + T / 3, fz + T / 4, 0, -T / 2, C15(28, 26, 20), C15(28, 26, 20)); }
    }
    for (int i = 0; i < 6; i++) person(tl(4 + i * 3), tl(LOTN * 2 - 3 + (i & 1) * 2), C15(6 + i * 4, 10, 25 - i * 3), yaw);
}

// ---------- the lot: LIVE, BUY and BUILD (the top screen is the live lot, the bottom screen is the tool: catalogue or plan) ----------
#define GN 13                  // the buildable plot: 13 x 13 cells, each 2 units
enum { M_MAP, M_LIVE, M_BUY, M_BUILD, M_CAS, M_TITLE };
#include "ds_items.h"   // (D35) the catalogue: the DS's 52 items (ids 0-51, saved as c * 4 + i), then the PS1's others, in the PS1's ten tabs (tools/dsbuild/mk_dsitems.py)
#define OBJ_ID(o) ((o)->c * 4 + (o)->i)
#define IT_OF(o) (&ITEMS[OBJ_ID(o) < NITEM ? OBJ_ID(o) : 0])
static const u16 FLOORC[5] = { C15(22, 16, 9), C15(26, 26, 24), C15(10, 16, 24), C15(21, 15, 13), C15(8, 8, 10) };
static const u16 WALLC[12] = { C15(30, 28, 22), C15(28, 20, 16), C15(20, 24, 30), C15(30, 30, 30), C15(13, 8, 5), C15(28, 24, 14), PWALL_LIST };   // (D82: 7 .. 12 are the PS1's six plan-home materials: BRICK, CLAPBOARD, STUCCO, SHINGLE WALL, BEADBOARD, STONE WALL; a plan home's outside walls)   // 5 = a door, 6 = a fence
static void set_mode(int m);
static void live_clear_panels(void);
static int opt_ret = -1;   // where Back in Options returns to (-1 = the title)
static int cas_mult = 1;
static void eff_pm(const u8 *pm, int *p) { for (int q = 0; q < PMN; q++) { int v = 50 + (pm[q] - 50) * cas_mult; p[q] = v; } }
static u32 lot_seed = 1;
static int camx, camz, door_cx, door_cy; static int yard_i0 = 0x7FFF;   // (D81: the first thing of a plan home's yard)
static int gframes, cam_on, cam_pan, cam_free, live_pitch = 4300, cam_deff = 9000, bb_yaw = 3000, bb_pitch = 3900, bb_dist = 12500, cam_lx, cam_ly, cam_drag;
static void sim3d(int i, int yaw);
static int has_board, on_board, board_lift; static long skate_score, skate_best; static const int *em_R; static int sk_x3, sk_z3, sk_cr, sk_Rm[9];   // (D44) the skateboard: owned, ridden, the rider's height (PS1 units); em_R: a free turn for the rider's model
static void skate_draw_board(int ground); static void skate_top(void); static unsigned skate_sig(void); static void skate_on(void), skate_off(void); static void skate_frame(int held, int down, int steps);
static int mg_ui, mg_ver, arcade_tix, fight_wins, fight_champ, fight_best; static void fight_3d(void), fight_cam(int *, int *, int *, int *, int *, int *); static unsigned mg_sig(void), mg_bsig(void); static void mg_top(void), mg_bottom(void), mg_frame(int held, int down, int steps, int tx, int ty); static void ag_open(int g), hs_open(void), hs_open_site(int site), hs_day_roll(void), gm_open(void), gt_minute(void); static int hs_travel_blocked(void); static int arcade_game_at(int x, int y), in_arcade(void), ag_price(int g); static const char *ag_title(int g);
#define MG_SAVE 256   // (D45 on) the most the mini-games' save blocks take, after the farm's
static int mg_pack(u8 *o); static int mg_unpack(const u8 *p, int left); static void mg_reset(void);
typedef struct { u8 x, y, c, i, rot; } Obj;
static Obj objs[400]; static int nobj, funds = 20000;
static void obj_fp(const Obj *o, int *w, int *h) { const Item *it = IT_OF(o); if (o->rot & 1) { *w = it->fl; *h = it->fw; } else { *w = it->fw; *h = it->fl; } }   // (D35) the cells it covers: a two-tile bed is 1 x 2, turned 2 x 1
// ---- (D36) WALKABLE STOREYS: up to UPN floors over the ground, each with its own floor (0: open air), walls and things; stairs join them (as the PS1's)
#define UPN 3                                  // upper storeys (the PS1 has 5): the ground and three more
#define WHF (T * 21 / 5)                       // a storey's height (the walls')
#define OBJ_LV(o) (((o)->rot >> 2) & 3)        // a thing's storey rides in its turn byte (bits 2-3), so every save's objects are still 5 bytes and old ones are on the ground
static u8 uflr[UPN][GN][GN], uhwl[UPN][GN + 1][GN], uvwl[UPN][GN][GN + 1];
static int LV, ed_lv, cam_y;                   // the storey being worked on (walking, taps, the plan), the one Buy and Build edit, the camera's rise
static void ups_clear(void); static int obj_solid(int cx, int cy);
static u16 occ[UPN + 1][GN][GN]; static int occ_ok; static u32 occ_sum, occ_epoch;   // what stands on each cell of each storey: its object + 1 (bit 15: it blocks walking), rebuilt when the objects change
static void obj_delete(int index); // keeps active object commands valid after the array shifts
static int ds_oob;   // (test readout: things a generator put outside the plot, taken off)
static void occ_build(void) { for (int i = 0; i < nobj; ) { if (objs[i].x >= GN || objs[i].y >= GN) { obj_delete(i); ds_oob++; } else i++; }   /* (nothing stands off the 13 x 13 plot, where the street and its pavement are) */
    memset(occ, 0, sizeof occ); for (int i = 0; i < nobj; i++) { int w, h, l = OBJ_LV(&objs[i]); if (l > UPN) continue; obj_fp(&objs[i], &w, &h); u16 v = (u16)((i + 1) | (IT_OF(&objs[i])->kind != 1 ? 0x8000 : 0)); for (int y = objs[i].y; y < objs[i].y + h && y < GN; y++) for (int x = objs[i].x; x < objs[i].x + w && x < GN; x++) occ[l][y][x] = v; } occ_ok = 1; occ_epoch++; }
static void occ_check(void) { u32 sm = (u32)nobj * 2654435761u; const u8 *q = (const u8 *)objs; for (int i = 0; i < nobj * 5; i++) sm = sm * 31 + q[i]; if (sm != occ_sum) { occ_sum = sm; occ_ok = 0; } }   // (once a frame, so nothing that moves an object is missed)
static u8 flr[GN][GN], hwl[GN + 1][GN], vwl[GN][GN + 1];     // floors (0 none, else 1..5), walls on the cell edges (0 none, else 1..4)
static u8 (*FLv(int L))[GN] { return L ? uflr[L - 1] : flr; }      // a storey's floor, walls along x, walls along z
static u8 (*HWv(int L))[GN] { return L ? uhwl[L - 1] : hwl; }
static u8 (*VWv(int L))[GN + 1] { return L ? uvwl[L - 1] : vwl; }
static int mode = M_MAP, cat, pick = -1, pcx = 6, pcy = 6, prot, tool, pal, cam = 3000, pitch = 3200, msg_t;
static const char *msg = "";
typedef struct { int x, y, tx, ty, wx, wy, need[6], acc[6], act, act_left, act_amt, act_obj, face, rel, dirn, age, soc, tgt; u8 skin, hair, hcol, shirt, beard, fc, pm[PMN]; u16 cc[3]; } Sim;   // x, y in 1/16 cells; needs 0..100: hunger, fun, energy, social, bladder, hygiene
#define SIM_MAX 6
// Only a free walk owns the destination marker and tap-to-stop gesture.
static int free_walk(const Sim *m) {
    return m->act == -1 && !m->act_left && (m->tx != m->x || m->ty != m->y);
}
static Sim sims[SIM_MAX]; static int cur_sim, nsim = 3, ctl, minutes = 11 * 60 + 40;
static u32 trg_seed_of(int i); static u32 psd[SIM_MAX];   // (D76) a Sim's personality seed (a townie who moved in: the one their card showed; a baby: from its parents). 0: from the name (old saves, Create-a-Sim). Save block 'PS'
static u8 fid[SIM_MAX], fpar[SIM_MAX][2], fpt[SIM_MAX], fid_next = 1;   // (D62) who is whose: a stable id per sim, its two parents' ids, its partner's id (0: none). Its own save block ('FY'); old saves have none
static int fam_id(int i) { if (!fid[i]) { fid[i] = fid_next++; if (!fid_next) fid_next = 1; } return fid[i]; }
// ---- (D67) what Create-a-Sim adds to a Sim, kept beside it (the Sim struct is saved whole, so it stays as it was): a hat, gender, trousers, three traits, a lifetime wish. Its own save block 'CX'; old saves have none (all zero) ----
typedef struct { u8 hat, gen, wish, wdone, pants, tr[3]; } Cx;   // hat 0-5; gen 0 girl 1 boy; wish 0 none, 1-5; wdone 1 when done; pants 0-5; traits 0 none, 1-12
static Cx csx[SIM_MAX];
static const char *const HATN[6] = { "None", "Cap", "Beanie", "Top hat", "Party", "Crown" };
static const char *const PANTN[6] = { "Navy", "Black", "Tan", "Grey", "Red", "Green" };
static const u16 PANTC[6] = { C15(6, 7, 12), C15(4, 4, 5), C15(20, 17, 10), C15(14, 14, 16), C15(22, 7, 7), C15(8, 18, 10) };
static const char *const TRN[12] = { "Neat", "Slob", "Foodie", "Light eater", "Night owl", "Sleepyhead", "Friendly", "Loner", "Playful", "Easygoing", "Iron bladder", "Tiny bladder" };
static const char *const TRD[12] = { "Stays clean for longer", "Gets grubby fast", "Gets hungry fast", "Hunger comes slowly", "Needs less sleep", "Needs lots of sleep", "Wants to chat a lot", "Happy on their own", "Gets bored fast", "Is never bored", "Can wait to go", "Has to go often" };
static const u8 TRE[12][2] = { {5, 0}, {5, 1}, {0, 1}, {0, 0}, {2, 0}, {2, 1}, {3, 1}, {3, 0}, {1, 1}, {1, 0}, {4, 0}, {4, 1} };   // the need a trait touches (hunger fun energy social bladder hygiene = 0-5) and 0 slower, 1 faster
static const char *const WSN[5] = { "Swimming in Cash", "Climb the Ladder", "Landlord", "Big Family", "Fight Champion" };
static const char *const WSD[5] = { "Have $20,000.", "Get promoted twice.", "Own 3 lots.", "Have 5 people at home.", "Win the Bortua ladder." };
static u8 slv[SIM_MAX];   // (D36) the storey each sim is on
/* Modifying a furnishing can invalidate a queued action. Cancel only
 * commands which actually address that item; social actions have no item.
 * No new Sim fields, heap allocations or save-layout changes. */
static void obj_cancel_use(int index) {
    for (int i = 0; i < nsim; ++i) {
        Sim *m = &sims[i];
        if (m->act < 0 || m->act >= 100 || m->act_obj != index) continue;
        m->act = -1; m->act_left = 0; m->act_obj = -1;
        m->tx = m->wx = m->x;
        m->ty = m->wy = m->y;
    }
}
static void obj_delete(int index) {
    if (index < 0 || index >= nobj) return;
    int last = nobj - 1;
    obj_cancel_use(index);
    for (int i = 0; i < nsim; ++i) {
        Sim *m = &sims[i];
        if (m->act < 0 || m->act >= 100 || m->act_obj < 0) continue;
        m->act_obj = ds_action_reindex_after_delete(m->act_obj, index, last);
    }
    objs[index] = objs[last];
    nobj = last;
    occ_ok = 0;
}

static char sname[SIM_MAX][20] = { "Ashley Newbie", "Ronald Bacon", "Kit Farlow" };
static const char *const STGN[6] = { "Baby", "Toddler", "Child", "Teen", "Adult", "Elder" };   // the life stages: 0-2, 3-5, 6-12, 13-17, 18-59, 60+ years (a year is a day on the clock)
// ============ LIFE (D31): careers, wants and fears, the dog, ghosts, roofs and storeys ============
#define JOBN 6
enum { WN_NONE, WN_EAT, WN_SLEEP, WN_SHOWER, WN_FUN, WN_CHAT, WN_FRIEND, WN_JOB, WN_WORK, WN_PAID, WN_PROMO, WN_CASH, WN_BUY, WN_VISIT, WN_BABY, WN_PET, WN_SONG, WN_PETFEED, WN_HARVEST, WN_FARMSELL, WN_ANIMALS, WN_SECRET, WN_NEIGHBOR, WN_TOWNFRIEND, WN_CALL, WN_SHARE, WN_HELP, WN_STORYTIME, WN_OUTING, WN_CLASS, WN_COMMUNITY, WN_N };
enum { FR_NONE, FR_PASS, FR_WET, FR_BAD, FR_DEMOTE, FR_GHOST, FR_N };
typedef struct { u8 job, lvl, prog, strike, fear, worked, wk[3]; s16 wa[3]; u16 pts, shifts; } Life;
typedef struct { s16 bx, by; int x, y, tx, ty; u8 skin, hair, shirt, on; } Ghost;
#define GH_MAX 4
static Life life[SIM_MAX]; static Ghost gh[GH_MAX]; static int ngh, gh_next;
enum { GOAL_SLEEP = 1, GOAL_VISIT = 2, GOAL_OUTING = 4, GOAL_PAY = 8, GOAL_FRIEND = 16 };
static u8 life_goal_flags;
static int life_ver, info_pg, jobui, juke, dog_have, roof_st, up_st;
static int juke_archive, area_context;
static struct { int x, y, tx, ty, wx, wy, hun, fx, fz; } dog;
#include "ds_pet_profile.h"
#include "ds_dog_portrait.h"
static char dog_name[10]="Rex";
static int dog_coat,dog_ears,dog_size=1;
enum { PET_MEET=1,PET_EDIT,PET_REVIEW,PET_REMOVE };
static DsPet pet_draft;
static int pet_page,pet_is_cas,pet_typing;
static unsigned pet_rev;
static void pet_begin(int creating);
static void pet_center_draw(void);
static void pet_center_input(int held,int down,int tx,int ty);
static void pet_assign(DsPet p){
    strcpy(dog_name,p.name);dog_coat=p.coat;dog_ears=p.ears;dog_size=p.size;
}
static DsPet pet_current(void){
    DsPet p={{0},dog_coat,dog_ears,dog_size};
    strcpy(p.name,dog_name);
    return p;
}
static void pet_message(const char *prefix,const char *suffix){
    static char line[56];
    snprintf(line,sizeof line,"%s%s%s",prefix,dog_name,suffix);say(line);
}
static void life_ev(int i, int ev, int arg), ghost_add(const Sim *m), dog_reset(void), dog_draw(void), ghost_draw(void), day_roll(void); static int cl100(int v);
static int stage_of(int a) { return a < 3 ? 0 : a < 6 ? 1 : a < 13 ? 2 : a < 18 ? 3 : a < 60 ? 4 : 5; }
static const int STSC[6] = { 36, 50, 68, 88, 100, 95 };   // how tall each stage is, in percent
static u8 ilim[SIM_MAX][SIM_MAX];   // how many times two household members have talked today
static const u16 SKINC[6] = { C15(30, 24, 20), C15(27, 20, 15), C15(22, 15, 10), C15(16, 10, 6), C15(11, 7, 4), C15(29, 22, 17) };
static const u16 HAIRC[6] = { C15(3, 3, 4), C15(14, 8, 4), C15(26, 20, 8), C15(24, 8, 4), C15(24, 24, 24), C15(10, 14, 28) };
static const u16 SHIRTC[6] = { C15(26, 26, 26), C15(24, 8, 8), C15(8, 14, 26), C15(8, 22, 10), C15(28, 22, 8), C15(16, 8, 22) };
static inline u16 skin_of(const Sim *m) { return m->cc[0] ? m->cc[0] : SKINC[m->skin]; }
static inline u16 hair_of(const Sim *m) { return m->cc[1] ? m->cc[1] : HAIRC[m->hcol]; }
static inline u16 shirt_of(const Sim *m) { return m->cc[2] ? m->cc[2] : SHIRTC[m->shirt]; }
#define NHAIRD 26   // (D62) the PS1's 26 hair styles: the DS's old 12 keep their numbers (old saves), the 14 others follow
static const char *const HAIRN[NHAIRD] = { "Short", "Bob", "Spikes", "Long", "Braids", "Bald", "Buzz", "Mohawk", "Afro", "Ponytail", "Fringe", "Pigtails",
    "Flattop", "Sidetail", "Bun", "Pixie", "Curls", "Sidepart", "Slicked", "Wavy", "Friar", "Thinning", "Messy", "Topknot", "Curtains", "Mullet" };
static const u8 DS2PS[NHAIRD] = { 0, 9, 4, 2, 18, 3, 15, 12, 5, 10, 1, 11, 6, 7, 8, 13, 14, 16, 17, 19, 20, 21, 22, 23, 24, 25 };   // DS number -> the PS1's style (hstyles order)
static const u8 DS2OLD[NHAIRD] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 6, 0, 0, 0, 8, 0, 0, 3, 0, 6, 2, 0, 10, 3 };   // the flat 2D portraits draw a new style as the nearest old one
#include "ds_hair.h"
static inline int hair2d(int h) { return DS2OLD[h % NHAIRD]; }
static const char *const BEARDN[6] = { "None", "Stubble", "Mustache", "Goatee", "Beard", "Long" };
static const char *const FACEN[6] = { "Classic", "Round", "Long", "Big Eyes", "Sleepy", "Freckles" };
static int st_days, st_born, st_died;   // lifetime stats
#include "ds_trfx.h"   // (D73) the PS1's traits engine and the DS's hooks (docs/DS_TRAITS.md)
static TrState dtr[SIM_MAX];   // (D73) each household member's traits (the 6 slots + 4 that unlock), beside sims[]
static s8 trg_mp[SIM_MAX], trg_mf[SIM_MAX]; static u8 trg_ah[SIM_MAX], trg_ak[SIM_MAX]; static int trg_pl = -1, trg_lastf = -1; static u32 trg_rs = 12345;
static void trg_evi(int i, int ev, int n);
static void trg_ev(int ev, int n), trg_evs(int ev, int v), trg_tick(int frames), trg_died(int k), trg_newsim(int i), trg_act_end(int i, int an), trg_arrive(int i), trg_reset_all(void);
static void trg_cheat_set(int on); static int tp_open; static void tp_draw(void), tp_top(void), tp_slots_draw(void), tp_wishpage_draw(void), tp_random(void), tp_keys(u32 down), tp_commit(void), tp_begin(void), tp_random_wish(void), trg_page(int i), trg_wishpage(int i), trg_title(char *d, const char *s, int mx);
static int tp_touch(int tx, int ty), tp_slots_touch(int tx, int ty), tp_wishpage_touch(int tx, int ty), trg_wdone_n(void); static const char *trg_tname(int id);
volatile unsigned trg_sig; static int trg_loaded, trg_cheat_now(void), trg_pack(u8 *o), trg_unpack(const u8 *p, int len); static void trg_migrate(void), trg_begin(void), trg_after_load(void);
static u32 trg_rnd(void) { trg_rs = trg_rs * 1664525u + 1013904223u; return trg_rs >> 8; }
static void trg_fsync(void) { trg_lastf = funds; }
static void trg_funds(void) {   // E_INCOME / E_SPEND: whatever changed the money since the last look, more or less of it (the player's traits)
    if (trg_lastf < 0) { trg_lastf = funds; return; } int d = funds - trg_lastf; if (!d) return; TrState *t = &dtr[ctl >= 0 && ctl < SIM_MAX ? ctl : 0];
    if (d > 0) tr_earned = tr_earned + (u32)d > 4000000000u ? 4000000000u : tr_earned + (u32)d;
    int nd = (int)trf_cash(t, d); if (nd != d) { funds += nd - d; if (funds < 0) funds = 0; } trg_lastf = funds; }
static int shop_pr(const Item *it) { return trf_shop(&dtr[ctl], it->price); }   // E_SHOP_DISC: what a thing costs the player
static int shop_lot(int p) { return p ? trf_shop(&dtr[ctl], p) : 0; }

// ---- sound: the ARM7 plays the DS's square-wave voices; the game sends notes to them. Four voices: lead, bass, pad (the music) and one for effects.
static int vid[4], snd_on, snd_dirty = 1, song = -2, sstep, stick, sfx_n = -1, sfx_i, sfx_t, sfx_sh;
static const u16 MB[12] = { 1635, 1732, 1835, 1945, 2060, 2183, 2312, 2450, 2596, 2750, 2914, 3087 };
static int mfreq(int m) { return MB[m % 12] * (1 << (m / 12 - 1)) / 100; }
static const u8 SONGL[4][32] = {
    { 72, 0, 76, 0, 79, 0, 76, 0, 74, 0, 77, 0, 81, 0, 77, 0, 72, 0, 76, 79, 84, 0, 79, 0, 77, 0, 76, 74, 72, 0, 0, 0 },
    { 69, 0, 72, 0, 76, 0, 72, 0, 71, 0, 74, 0, 77, 0, 74, 0, 69, 0, 72, 76, 81, 0, 76, 0, 74, 0, 72, 71, 69, 0, 0, 0 },
    { 79, 83, 86, 83, 79, 83, 86, 0, 81, 84, 88, 84, 81, 84, 88, 0, 79, 83, 86, 91, 88, 86, 83, 79, 74, 78, 81, 78, 74, 0, 0, 0 },
    { 0, 0, 67, 0, 0, 0, 71, 0, 0, 0, 74, 0, 0, 0, 71, 0, 0, 0, 64, 0, 0, 0, 67, 0, 0, 0, 71, 0, 0, 0, 0, 0 } };
static const u8 SONGB[4][8] = { { 48, 55, 53, 55, 48, 57, 53, 55 }, { 45, 40, 43, 40, 45, 41, 43, 40 }, { 43, 50, 48, 50, 43, 52, 50, 47 }, { 40, 40, 43, 38, 40, 40, 45, 43 } };
static const u8 SONGF[4] = { 12, 16, 9, 22 };   // frames per step
static const u8 SFXN[10][6] = { { 84, 0 }, { 72, 79, 84, 0 }, { 48, 45, 0 }, { 72, 76, 79, 84, 0 }, { 79, 84, 88, 0 }, { 72, 76, 79, 84, 88, 0 }, { 91, 96, 0 }, { 86, 0 }, { 79, 88, 0 }, { 84, 74, 0 } };   // (D70) 7 move, 8 confirm, 9 back
static const u8 SFXD[10][6] = { { 2 }, { 4, 4, 9 }, { 6, 12 }, { 4, 4, 4, 12 }, { 8, 8, 16 }, { 4, 4, 4, 4, 14 }, { 2, 3 }, { 1 }, { 2, 5 }, { 2, 5 } };
static void snd_init(void) {
    soundEnable(); static const u8 dc[4] = { DutyCycle_25, DutyCycle_50, DutyCycle_12, DutyCycle_50 };
    for (int i = 0; i < 4; i++) vid[i] = soundPlayPSG((DutyCycle)dc[i], 8 * 440, 0, 64); snd_on = 1;
}
static void vset(int v, int m, int vol) { if (!snd_on || vid[v] < 0) return; if (!m || vol <= 0) { soundSetVolume(vid[v], 0); return; } soundSetFreq(vid[v], (u16)(8 * mfreq(m))); soundSetVolume(vid[v], (u8)(vol > 127 ? 127 : vol)); }
static int mvol(int base) { return base * o_vol * o_mus / 100; }
static void sfx(int n) {
    if (!snd_on || !o_sfx || !o_vol || ((n == 0 || n >= 7) && !o_ckl) || (n >= 3 && n <= 5 && !o_chm)) return;
    if (sfx_n >= 0 && (n == 0 || n == 7)) return; sfx_n = n; sfx_i = 0; sfx_t = 0; sfx_sh = 0; }
static void sfx_p(int n, int sh) { sfx(n); if (sfx_n == n) sfx_sh = sh; }   // (D64) a pet's voice: the same jingle a few semitones up or down
static void snd_apply(void) { snd_dirty = 1; }
static int scene_music_context_ds(void);
static int mus_ok = -1, mus_cur = -1, mus_n; static void mus_init(void), mus_stop(void), mus_tick(void); static int mus_start(int);
static void snd_tick(void) {
    if (!snd_on) return;
    if (snd_dirty) { snd_dirty = 0; static const u8 pn[2][4] = { { 64, 64, 64, 64 }, { 36, 92, 64, 64 } }; for (int i = 0; i < 4; i++) if (vid[i] >= 0) soundSetPan(vid[i], pn[o_pan][i]); song = -2; }
    int title = mode == M_TITLE || mode == M_CAS, quiet = title ? !o_tmus : (!o_gmus && !(o_msrc == 0 ? o_song : o_trk));   // (Title music / Game music off: quiet, unless you picked a song or a track yourself)
    int want = -1; if (o_mus && o_vol && !quiet) { if (o_trk) want = o_trk - 1; else { int h = (minutes / 60) % 24; want = mode == M_TITLE || mode == M_CAS ? 0 : mode == M_BUY || mode == M_BUILD ? 2 : h >= 22 || h < 6 ? 3 : h >= 18 ? 1 : 0; } }
    { int songs_on = o_msrc == 0 && o_mus && o_vol && !quiet && mus_ok != 0;
      if (mus_ok < 0) mus_init();
      if (songs_on && mus_ok == 1) {
          if (o_song > mus_n || o_song < 0) o_song = 0;
          static SceneMusicGate area = SC_MUSIC_GATE_INIT;
          static unsigned area_poll;
          int pick = -1;
          if (title) { scene_music_reset(&area); pick=0; }
          else if (o_song) { scene_music_reset(&area); pick=o_song-1; }
          else if (area_context && mus_n >= SC_FIRST+SC_N) {
              if (!(area_poll++ & 15u) || area.settled<0)
                  scene_music_settle(&area,scene_music_context_ds());
              if (area.settled>=0) pick=living_score_index(area.settled,minutes%1440,(minutes/1440)%7,mus_n);
          } else {
              // Classic background playback stays on a song until it ends;
              // even old banks work and the appended score never enters shuffle.
              scene_music_reset(&area);
              if(music_classic_playing(mus_n,mus_cur))pick=mus_cur;
              else {static u32 rs=12345;static int last;rs=rs*1664525u+1013904223u+(u32)minutes;pick=music_classic_next(mus_n,last,o_shuf,rs>>8);last=pick;}
          }
          if (pick>=0 && mus_cur!=pick) mus_start(pick);
          if (mus_cur >= 0) mus_tick();
          if(mus_ok==1 && mus_cur>=0) {want=-1;if(song>=0){vset(0,0,0);vset(1,0,0);vset(2,0,0);song=-1;}}
      } else if (mus_cur >= 0) mus_stop(); }
    if (want != song) { song = want; sstep = 0; stick = 0; vset(0, 0, 0); vset(1, 0, 0); vset(2, 0, 0); }
    if (song >= 0) { int f = SONGF[song];
        if (stick == 0) { int nl = SONGL[song][sstep]; vset(0, nl, mvol(60)); if (!(sstep & 3)) { int nb = SONGB[song][(sstep >> 2) & 7]; vset(1, nb, mvol(55)); vset(2, nb + 12 + 7, mvol(22)); } }
        else if (stick == f * 2 / 3) vset(0, SONGL[song][sstep], mvol(34)); else if (stick == f - 1 && SONGL[song][sstep]) vset(0, 0, 0);
        if (++stick >= f) { stick = 0; sstep = (sstep + 1) & 31; } }
    if (sfx_n >= 0) { int m = SFXN[sfx_n][sfx_i]; if (m) { m += sfx_sh; if (m < 12) m = 12; if (m > 108) m = 108; } if (!SFXN[sfx_n][sfx_i]) { vset(3, 0, 0); sfx_n = -1; } else { if (sfx_t == 0) vset(3, m, o_vol * o_sfx * 90 / 100); if (++sfx_t >= SFXD[sfx_n][sfx_i]) { sfx_i++; sfx_t = 0; } } }
}

// ---- THE SONGS: the PS1 game's jukebox on the DS, with no streaming. tools/dsmusic turns every song into a note list plus its instruments' samples
// (IMA-ADPCM), and tools/dsbuild/addmusic.py appends it to the ROM. The song you hear is read off the cartridge into RAM and handed to the ARM7
// (tools/dsbuild/arm7/main7.c), which plays it with its own 1022.76 Hz timer on ten sample channels: the tempo and the grid of the notes do not depend on
// how long this loop's passes take (D72; before, the notes were counted off in passes, one frame short each, and put on video frames).
// If the cartridge cannot be read (a loader that only gives us the game's code), the synth tunes play instead.
#define MUS_BUFSZ 0x4A000
static u8 mus_buf[MUS_BUFSZ] __attribute__((aligned(32)));
static u8 mus_dir[12800] __attribute__((aligned(32)));
typedef struct { volatile u32 gen, run, seq, loop_off, smp, tbl, vol, stereo; volatile u32 laps, ticks, pos, ack, pad[4]; } MusCtl;   // (the ARM7's view: first 32 bytes ours, last 32 its)
static MusCtl mus_ctl __attribute__((aligned(32)));
static int mus_ent, mus_laps, mus_next = -1, mus_play, mus_ld = -1; static volatile u32 mus_hello, mus_armed;   // (mus_armed: the ARM7 has been told to play and not to stop)
static void mus_hi(u32 v, void *u) { (void)u; if (v == 0x4D555331u) mus_hello = v; }   // (the ARM7 answers 'MUS1' when it has the song player)
static u32 mus_base, mus_size;
static volatile const u32 MUS_LOC[4] __attribute__((used, aligned(4))) = { 0x41444D42u, 0, 0, 0x2E4D4442u };   // 'BMDA', the songs' ROM address (patched in), the size, '.BDM'
static int cart_blk(u32 addr, u32 *dst) {   // 512 bytes of the cartridge at addr (a multiple of 512)
    u32 rc = *(vu32 *)0x027FFE60; if (!rc) rc = 0x00586000;
    sysSetCartOwner(true); REG_AUXSPICNTH = CARD_CR1_ENABLE;
    cardParamCommand(CARD_CMD_DATA_READ, addr, (rc & 0x00FFFFFF) | CARD_ACTIVATE | CARD_nRESET | CARD_BLK_SIZE(1), dst, 128);
    return 1;
}
static void cart_read(u32 addr, void *dst, u32 len) { u32 *d = (u32 *)dst; for (u32 o = 0; o < len; o += 512) cart_blk(addr + o, d + o / 4); }
static u32 rd32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }
static void mus_init(void) {
    mus_ok = 0; static u32 blk[128]; const volatile u32 *loc = MUS_LOC; if (loc[0] != 0x41444D42u || !loc[1] || loc[3] != 0x2E4D4442u) return;   // (addmusic.py wrote where the songs start)
    mus_base = loc[1]; mus_size = loc[2]; if (mus_size < 8192 || (mus_base & 511) || mus_base + mus_size < mus_base) return; cart_blk(mus_base, blk); if (memcmp(blk, "BDM2", 4)) return;
    memcpy(mus_dir, blk, 512);
    mus_n = (int)rd32(mus_dir + 4); mus_ent = (int)rd32(mus_dir + 8); if (mus_n < 1 || mus_n > MUSIC_IMPORT_MAX || mus_ent != 96 || rd32(mus_dir+12) != 16 || 16 + mus_n * mus_ent > (int)sizeof mus_dir) return;
    u32 dir_bytes = (16 + mus_n * mus_ent + 511) & ~511u;
    if (dir_bytes > mus_size) return;
    if (dir_bytes > 512) cart_read(mus_base + 512, mus_dir + 512, dir_bytes - 512);
    mus_ctl.gen = mus_ctl.run = 0; mus_ctl.ack = 0; DC_FlushRange(&mus_ctl, sizeof mus_ctl); fifoSetValue32Handler(FIFO_USER_01, mus_hi, 0); fifoSendValue32(FIFO_USER_01, (u32)&mus_ctl);   // (the ARM7 player learns where its control block is)
    for (int i = 0; i < 12 && !mus_hello; i++) swiWaitForVBlank();   // (D77: an ARM7 without the player never answers: then the synth tunes play, not silence)
    if (!mus_hello) return;
    mus_ok = 1;
}
static const u8 *mus_e(int n) { return mus_dir + 16 + n * mus_ent; }
static const char *mus_name(int n) { return n >= 0 && n < mus_n ? (const char *)mus_e(n) + 40 : ""; }
static void mus_cmd(int run) { mus_ctl.run = (u32)run; mus_ctl.stereo = (u32)(o_pan != 0); mus_ctl.vol = (u32)(o_vol * o_mus); mus_ctl.gen++; DC_FlushRange(&mus_ctl, 32); }
static int mus_wait_stop;
static unsigned mus_wait_polls;
static void mus_stop(void) {
    // Request stop once. The main loop continues while ARM7 acknowledges.
    if (mus_armed) {mus_armed=0;mus_cmd(0);mus_wait_stop=1;mus_wait_polls=0;}
    mus_cur=-1;mus_ld=-1;
}
static u32 mus_ld_off, mus_ld_len;   // the song being read off the cartridge, a slice a pass (D77)
static void mus_psg_off(void) { for (int i = 0; i < 4; i++) vset(i, 0, 0); }
#include "ds_music_pages.h"
#include "ds_score_mix.h"
static unsigned mus_mix_cursor;
static int mus_start(int n) {   // D77: silence everything, then read the song a slice at a time (mus_tick): the whole read (up to 300 KB, a good half second on a cartridge) used to freeze the loop, and the click's square-wave voice rang on for all of it
    mus_stop(); mus_ld = -1; if (mus_ok != 1 || n < 0 || n >= mus_n) return 0;
    const u8 *e = mus_e(n); u32 pos = rd32(e), len = rd32(e + 4), seq = rd32(e+24), tbl = rd32(e+8), smp = rd32(e+12), sz = rd32(e+16);
    unsigned ni=(unsigned)e[28]|(unsigned)e[29]<<8;
    if (len > MUS_BUFSZ || !len || (pos & 511) || pos > mus_size || ((len+511)&~511u) > mus_size-pos || !seq || seq > tbl || tbl > smp || smp > len || sz > len-smp || rd32(e+20) >= seq || !ni || ni>32 || ni*8u>smp-tbl || !mus_pages_start(e)) {mus_ok=0;return 0;}
    mus_psg_off(); mus_ld = n; mus_ld_off = 0; mus_ld_len = (len + 511) & ~511u; if (mus_ld_len > MUS_BUFSZ) mus_ld_len = MUS_BUFSZ;
    mus_mix_cursor = 0;
    mus_laps = 0; mus_cur = n; return 1;
}
static void mus_tick(void) {   // once a frame: load the next slice of a song being read; then the volume as it is now, and has the song played through (Auto: on to the next)?
    if(mus_wait_stop) {
        DC_InvalidateRange((void *)&mus_ctl.laps,32);
        int ack=audio_wait_ack(mus_ctl.gen,mus_ctl.ack,&mus_wait_polls);
        if(ack==AU_WAIT_PENDING)return;
        if(ack==AU_WAIT_TIMEOUT){mus_ok=0;mus_cur=mus_ld=-1;return;}
        mus_wait_stop=0;
    }
    if (mus_ld >= 0) {
        const u8 *e = mus_e(mus_ld); u32 n = mus_ld_len - mus_ld_off; if (n > 16 * 512) n = 16 * 512;
        cart_read(mus_base + rd32(e) + mus_ld_off, mus_buf + mus_ld_off, n); mus_ld_off += n;
        unsigned bytes = rd32(e + 24);
        if (mus_mix_cursor < bytes &&
            !ds_mix_slice(mus_buf, &mus_mix_cursor, mus_ld_off, bytes, e[28], mus_ld, mus_n)) {
            mus_ok = 0; mus_cur = mus_ld = -1; return;
        }
        if (mus_ld_off >= mus_ld_len) {
            DC_FlushRange(mus_buf, mus_ld_len);
            mus_ctl.seq = (u32)mus_buf; mus_ctl.tbl = (u32)mus_buf + rd32(e + 8); mus_ctl.smp = (u32)mus_buf + rd32(e + 12); mus_ctl.loop_off = rd32(e + 20);
            mus_ld = -1; mus_armed = 1; mus_cmd(1); }
        return; }
    u32 vs = (u32)(o_vol * o_mus), st = (u32)(o_pan != 0);
    if (mus_ctl.vol != vs || mus_ctl.stereo != st) { mus_ctl.vol = vs; mus_ctl.stereo = st; DC_FlushRange(&mus_ctl, 32); }
    DC_InvalidateRange((void *)&mus_ctl.laps, 32); mus_laps = (int)mus_ctl.laps; mus_pages_tick();
    if (mus_laps > 0 && o_song == 0 && music_classic_playing(mus_n,mus_cur)) mus_cur = -1;
}
static const char *clk(char *b, int mn) { int h = (mn / 60) % 24, m = mn % 60, h12 = h % 12 ? h % 12 : 12; if (o_c24) sprintf(b, "%02d:%02d", h, m); else sprintf(b, "%d:%02d %s", h12, m, h >= 12 ? "pm" : "am"); return b; }
static void say(const char *m) { static const u8 MT[3] = { 45, 90, 150 }; msg = m; msg_t = MT[o_msgt % 3];   // (Options > Game > Message time)
   
    if (strstr(m, "Bought") || strstr(m, "Sold")) sfx(1); else if (strstr(m, "saved") || strstr(m, "loaded")) sfx(3); else if (strstr(m, "is now a")) sfx(5);
    else if (strstr(m, "Cannot") || strstr(m, "full") || strstr(m, "Not ") || strstr(m, "Too ") || strstr(m, "failed") || strstr(m, "No ") || strstr(m, "damaged")) sfx(2); }
static int obj_at(int x, int y) { if (x < 0 || y < 0 || x >= GN || y >= GN) return -1; if (!occ_ok) occ_build(); return (occ[LV][y][x] & 0x7FFF) - 1; }   // the object covering that cell (of the storey LV)
static int spawn_x[3], spawn_y[3]; static int lot_dn = 1;   // (D79) +1: the front door looks south, -1: north (a lot that fronts a street to its north)

// ---------- the open street world (D16): the lot you live on is the middle of a 3x3 patch of lot slots; walk off it and the next lot is there ----------
#define SLC 18                         // a slot is 18 cells (36 tiles): the lot (13 cells), a pavement, a 3-cell road, a pavement
static int nb_ok; static BInfo nb[3][3]; static u8 nb_pop[3][3], nb_fam[3][3];
static int fdiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
enum { Z_CITY, Z_BASE, Z_ISLAND, Z_TOWN, Z_N };
static int zone; static void zone_block(int bx, int by, BInfo *b); static void gen_zone(int bx, int by);   // (D37) the zone you are in, and its lots
#define RING_MAX 3
#ifndef POLY7
#define POLY7 2450   // (D79) gen 7 draws the far land only while the frame is under this many quads (the far lots are the first thing to go: the frame rate holds at 30)
#endif
static BInfo nbf[RING_MAX * 2 + 1][RING_MAX * 2 + 1];   // (D40) the lots round, out to three slots each way (the ring past the 3x3 is only drawn)
static LotPlan nlp[RING_MAX * 2 + 1][RING_MAX * 2 + 1];   // (D79) world version 7: the town plan of each of those lots (docs/DS_TOWN7.md), indexed like nbf
static u8 nrd[RING_MAX * 2 + 2][RING_MAX * 2 + 2];       // (D79) the streets of the blocks dx, dy = -3..4 round the lot (road bits: 1 along its top, 2 down its left, 4 its corner)
static void nb7_load(void); static int far_foot7(const BInfo *b, const LotPlan *p, int *x0, int *z0, int *x1, int *z1);
static int t7(void) { return bm_gen >= 7 && !zone && lot_bx >= 0 && lot_bx < 2000; }   // (D79) the lot you are on is in a world made by the town plan
/* Keep the existing street and building renderer in mixed neighborhoods.
   In uninterrupted wilderness, terrain, actor feet and camera share a patch. */
static BoreLandPatch ds_relief_patches[3][3];
static int ds_relief_stamp=-1,ds_relief_x=-1,ds_relief_y=-1,ds_relief_on,ds_relief_base;
static int ds_relief_active(void){
    if(mode!=M_LIVE||zone!=Z_CITY||!nb_ok||lot_bx<1||lot_by<1||lot_bx>=BM_N-1||lot_by>=BM_N-1||
       nb[1][1].lot!=LOT_WILD||lot_owned(lot_bx,lot_by)||roof_st||up_st)return 0;
    if(ds_relief_stamp==bm_edit_stamp&&ds_relief_x==lot_bx&&ds_relief_y==lot_by)return ds_relief_on;
    ds_relief_stamp=bm_edit_stamp;ds_relief_x=lot_bx;ds_relief_y=lot_by;ds_relief_on=0;
    for(int y=0;y<3;y++)for(int x=0;x<3;x++){
        const BInfo *b=&nb[y][x];if(b->lot!=LOT_WILD||b->set!=255||b->road||b->terrain==BT_SEA)return 0;
    }
    for(unsigned k=0;k<sizeof flr;k++)if(((const u8*)flr)[k])return 0;
    for(unsigned k=0;k<sizeof hwl;k++)if(((const u8*)hwl)[k])return 0;
    for(unsigned k=0;k<sizeof vwl;k++)if(((const u8*)vwl)[k])return 0;
    ds_relief_base=bm_hill(lot_bx,lot_by);
    int lo=32767,hi=0;
    for(int y=0;y<3;y++)for(int x=0;x<3;x++){
        BoreLandPatch *p=&ds_relief_patches[y][x];bm_land_patch(lot_bx+x-1,lot_by+y-1,p);
        for(int j=0;j<4;j++)for(int i=0;i<4;i++){lo=MIN(lo,p->h[j][i]);hi=MAX(hi,p->h[j][i]);}
    }
    ds_relief_on=hi-lo>=48;return ds_relief_on;
}
static int ds_relief_units(int h){return (h-ds_relief_base)*2*T/TILE;}
// Actor positions are in sixteenths, with zero at the first cell centre.
// Keep the fractional position through the local-to-block conversion.
static int ds_walk_grade(int sx,int sy){
    const int side=BM_BLK*16;
    int x=sx+BM_LOT0*16+8,y=sy+BM_LOT0*16+8,bx=fdiv(x,side),by=fdiv(y,side);
    if(bx<-1||bx>1||by<-1||by>1)return 0;
    return ds_relief_units(bore_land_sample16(&ds_relief_patches[by+1][bx+1],x-bx*side,y-by*side));
}
static int ds_relief_grade(int cx,int cy){
    return ds_relief_active()?ds_walk_grade(cx*16,cy*16):0;
}
static u8 pk_ok;   // (d83) the parked cars of the lots round this one are worked out (0: again)
static int ds_surface_bx=-1,ds_surface_by=-1;
static s8 ds_water_count[9];
static u32 ds_water_rect[9][24];
static void nb_load(void) {
    pk_ok = 0;ds_relief_stamp=-1;ds_surface_bx=-1;
    memset(ds_water_count,-1,sizeof ds_water_count);
    for (int dy = -RING_MAX; dy <= RING_MAX; dy++) for (int dx = -RING_MAX; dx <= RING_MAX; dx++) { int x = lot_bx + dx, y = lot_by + dy; BInfo *b = &nbf[dy + RING_MAX][dx + RING_MAX];
        if (dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1) continue;
        if (lot_bx >= 2000) zone_block(x, y, b); else if (x < 0 || y < 0 || x >= BM_N || y >= BM_N) { memset(b, 0, sizeof(BInfo)); b->terrain = BT_SEA; } else bm_block(x, y, b); }
    for (int dy = 0; dy < 3; dy++) for (int dx = 0; dx < 3; dx++) { int x = lot_bx + dx - 1, y = lot_by + dy - 1;
    if (x >= 2000) { zone_block(x, y, &nb[dy][dx]); nb_pop[dy][dx] = 0; nb_fam[dy][dx] = 0; continue; }
    if (x < 0 || y < 0 || x >= BM_N || y >= BM_N) { memset(&nb[dy][dx], 0, sizeof(BInfo)); nb[dy][dx].terrain = BT_SEA; nb_pop[dy][dx] = 0; nb_fam[dy][dx] = 0; }
    else { bm_block(x, y, &nb[dy][dx]); int f; nb_pop[dy][dx] = (u8)pop_at(x, y, &f); nb_fam[dy][dx] = (u8)f; } }
    for (int dy = 0; dy < 3; dy++) for (int dx = 0; dx < 3; dx++) nbf[dy + RING_MAX - 1][dx + RING_MAX - 1] = nb[dy][dx];
    if(t7()){nb7_load();ds_surface_bx=lot_bx;ds_surface_by=lot_by;}
}
static void city_spawn(void); static void city_shift(int dx, int dy); static void car_step(int frames);
static int popup, popup_i, contact_sel, soc_page, action_sel, household_sel, help_page;
#ifdef DSTEST
static void car_audit(void);
#endif
static int far_house(const BInfo *b) { return b->terrain != BT_SEA && b->lot >= LOT_HOUSE && b->lot != LOT_PARK && b->lot != LOT_SQUARE && b->lot != LOT_SKATE && b->lot != LOT_EMPTY && b->lot != LOT_RIVER && !(bm_gen >= 7 && b->lot == LOT_POOL); }   // (D81: a pool lot is a paved deck, no building)
static int far_house7(const BInfo *b, const LotPlan *pl) { return far_house(b) && !(bm_gen >= 7 && b->lot == LOT_FARM && pl && pl->face == LF_NONE); }   // (D81: a field has crops and hedgerows, no barn)
static void far_foot(const BInfo *b, int *x0, int *z0, int *x1, int *z1) { int w = 10 + (int)(b->h & 3) * 2, d = 8 + (int)((b->h >> 2) & 3) * 2, t0 = 4 + (24 - w) / 2 / 2 * 2 - 4; *x0 = t0 / 2; *x1 = (t0 + w + 1) / 2; *z0 = 2; *z1 = (4 + d + 1) / 2; }
/* Collision is expressed in the same shifted block coordinates as
 * the live DS plot, including the southern/eastern street strips. */
static int ds_water_at(int wx,int wy){
    if(!t7()||ds_surface_bx!=lot_bx||ds_surface_by!=lot_by)return 0;
    int x,y,bx=bore_surface_slot(wx,&x),by=bore_surface_slot(wy,&y);
    if(bx<-RING_MAX||bx>RING_MAX||by<-RING_MAX||by>RING_MAX)return 1;
    const BInfo *b=&nbf[by+RING_MAX][bx+RING_MAX];
    if(bm_gen>=9&&b->lot==LOT_POOL&&x>=BM_LOT0&&y>=BM_LOT0){
        const LotPlan *p=&nlp[by+RING_MAX][bx+RING_MAX];
        int u=x-BM_LOT0,v=y-BM_LOT0;
        if(p->face==LF_NORTH)v=12-v;
        return u>=3&&u<9+(b->h&1)&&v>=3&&v<7+((b->h>>1)&1);
    }
    if(b->terrain!=BT_SEA&&b->lot!=LOT_RIVER&&!(b->road&BR_MEGA))return 0;
    return bore_surface(b,x,y)==BS_WATER;
}
static int far_solid(int wx, int wy) {   // a cell outside the plot: open street and grass, except the sea and the buildings of the lots round it
    if(ds_water_at(wx,wy))return 1;
    int sx = fdiv(wx, SLC), sy = fdiv(wy, SLC); if (sx == 0 && sy == 0) return 0; if (sx < -1 || sx > 1 || sy < -1 || sy > 1) return 1;
    const BInfo *b = &nb[sy + 1][sx + 1]; if (b->terrain == BT_SEA) return !t7();
    int lx=wx-sx*SLC,ly=wy-sy*SLC;
    if(t7()){
        DsLotShell shell;
        if(!ds_lot_shell(b,&nlp[sy+RING_MAX][sx+RING_MAX],lot_bx+sx,lot_by+sy,&shell))return 0;
        return ds_shell_contains(&shell,lx,ly);
    }
    if(!far_house7(b,0))return 0;
    int x0,z0,x1,z1;far_foot(b,&x0,&z0,&x1,&z1);
    return lx>=x0&&lx<x1&&ly>=z0&&ly<z1;
}
static int z_put(int x, int y, int ch, int rot);
static int gen_two;   // (D36) the lot is a TWO-STOREY: the house gets its loft
static void gen_house(void) {   // a roomy starter home from the lot's seed: bedroom + bathroom at the back, living room + kitchen/dining at the front, real doors between, each room furnished as a room (groups, not rows)
    u32 h = lot_seed * 2654435761u + 12345; int mir = (h >> 3) & 1, w = 11 + ((h >> 5) & 1), d = 9, x0 = ((h >> 7) & 1), y0 = 1, x1 = x0 + w, y1 = y0 + d;
    int ym = y0 + 4, xm = x0 + 7, xk = x0 + 7, xd = x0 + 3; u8 ow = (u8)(1 + ((h >> 9) & 3)), iw = 4;
    #define MC(xx) (mir ? x0 + x1 - 1 - (xx) : (xx))
    #define ME(ee) (mir ? x0 + x1 - (ee) : (ee))
    #define FL(xa, ya, xb, yb, t) for (int yy = (ya); yy < (yb); yy++) for (int xx = (xa); xx < (xb); xx++) flr[yy][MC(xx)] = (u8)(t)
    FL(x0, y0, xm, ym, 4); FL(xm, y0, x1, ym, 3); FL(x0, ym, xk, y1, 1); FL(xk, ym, x1, y1, 2);
    for (int x = x0; x < x1; x++) { hwl[y0][MC(x)] = ow; hwl[y1][MC(x)] = ow; }
    for (int y = y0; y < y1; y++) { vwl[y][ME(x0)] = ow; vwl[y][ME(x1)] = ow; }
    for (int x = x0; x < x1; x++) hwl[ym][MC(x)] = iw;
    for (int y = y0; y < ym; y++) vwl[y][ME(xm)] = iw;
    for (int y = ym; y < y1; y++) if (y != ym + 2) vwl[y][ME(xk)] = 0;   // living room and kitchen share one open space
    hwl[ym][MC(x0 + 2)] = 5; hwl[ym][MC(xm + 1)] = 5;                       // bedroom door, bathroom door
    hwl[y1][MC(xd)] = 5;                                                    // the front door
    #define PUT(xx, yy, cc, ii, rr) do { objs[nobj].x = (u8)MC(xx); objs[nobj].y = (u8)(yy); objs[nobj].c = (cc); objs[nobj].i = (ii); objs[nobj].rot = (u8)(mir && ((rr) & 1) ? (rr) ^ 2 : (rr)); nobj++; } while (0)
    // (D78) ROOMS, NOT ROWS (docs/HOUSING_DESIGN.md 4b, as the PS1's src/lots.inc): each room is built from groups round what it is for, every piece turned the way it is used
    #define PI(xx, yy, id, rr) PUT(xx, yy, (id) >> 2, (id) & 3, rr)
    // the bedroom: the bed's head on the back wall, a nightstand either side, a rug at its foot; the wardrobe on the side wall; the desk, its chair and the computer on the other; a plant by the door
    PI(x0 + 3, y0, 100, 0); PI(x0 + 4, y0, 16, 0); PI(x0 + 5, y0, 100, 0); PI(x0 + 4, y0 + 1, 13, 0);
    PI(x0, y0 + 1, 101, 1); PI(x0, y0, 12, 0);
    PI(xm - 1, y0 + 2, 5, 3); PI(xm - 2, y0 + 2, 0, 1); PI(xm - 1, y0 + 3, 9, 3); PI(x0, ym - 1, 14, 0);
    // the bathroom: the bath and the toilet down the far wall, the sink nearest the door with the mirror by it
    PI(x1 - 1, y0, 17, 3); PI(x1 - 1, y0 + 2, 18, 3); PI(xm, y0 + 2, 19, 1); PI(xm, y0 + 1, 33, 1); PI(x1 - 1, ym - 1, 14, 0);
    // the living room: the telly on the side wall (the stereo beside it, a lamp in the corner), a rug, the coffee table, the sofa facing it, an armchair at a right angle; books and a plant on the back wall
    PI(x0, ym + 2, 8, 1); PI(x0, ym + 3, 10, 1); PI(x0, y1 - 1, 12, 0); PI(x0 + 1, ym + 2, 13, 0); PI(x0 + 2, ym + 2, 6, 0); PI(x0 + 3, ym + 2, 2, 3); PI(x0 + 3, ym + 1, 2, 3); PI(x0 + 2, ym + 3, 1, 2);
    PI(x0 + 5, ym, 22, 0); PI(x0 + 6, ym, 14, 0);
    // the kitchen: one run down the end wall (fridge, counter, stove, sink), the tiles before it clear; the dining table beside it, a chair on each side (the bathroom's door stays clear)
    PI(x1 - 1, ym, 11, 3); PI(x1 - 1, ym + 1, 7, 3); PI(x1 - 1, ym + 2, 28, 3); PI(x1 - 1, ym + 3, 30, 3);
    PI(xk + 1, ym + 3, 4, 0); PI(xk + 1, ym + 2, 0, 0); PI(xk + 1, ym + 4, 0, 2); PI(xk, ym + 3, 0, 1);
    if (gen_two) {   // the loft: a floor over the back rooms, walls round it, stairs up from the living room (they rise to the back), a bed, a lamp and a rug up there
        for (int yy = y0; yy < ym; yy++) for (int xx = x0; xx < x1; xx++) uflr[0][yy][MC(xx)] = 2;
        for (int xx = x0; xx < x1; xx++) { uhwl[0][y0][MC(xx)] = ow; uhwl[0][ym][MC(xx)] = ow; } for (int yy = y0; yy < ym; yy++) { uvwl[0][yy][ME(x0)] = ow; uvwl[0][yy][ME(x1)] = ow; }
        uhwl[0][ym][MC(x0 + 5)] = 0;                                         // (the top of the stairs: open)
        PUT(x0 + 5, ym, ID_STAIRS >> 2, ID_STAIRS & 3, 0);                  // the stairs (their landing: the loft's cell behind them)
        PI(x0 + 1, y0, 16, 4); PI(x0, y0, 100, 4); PI(x0 + 1, y0 + 1, 13, 4); PI(x1 - 3, y0, 5, 4); PI(x1 - 2, y0, 9, 4); PI(x1 - 3, y0 + 1, 0, 2 | 4);   // the bed and its nightstand, a rug at its foot; the desk, its chair and the computer (rot | storey 1 << 2)
        roof_st = 2; }
    {   // (D68) the yard, as the PS1's yard(): the path from the front door out through a gate in the fence, planters either side, trees in a pair, a lamp, the mailbox and a bin
        for (int y = y1; y <= 12; y++) flr[y][MC(xd)] = 2;
        for (int x = x0 + 1; x < x1; x++) if (x != xd) hwl[12][MC(x)] = 6;
        z_put(MC(xd - 2), y1, 'Z', 0); z_put(MC(xd + 2), y1, 'Z', 0); z_put(MC(xd + 1), y1, 'l', 0);
        z_put(MC(x0 + 1), y1 + 1, '3', 0); z_put(MC(x1 - 2), y1 + 1, '3', 0); z_put(MC(xd - 4), y1, 'p', 0); z_put(MC(xd + 4), y1, 'p', 0);
        z_put(MC(xd + 2), y1 + 2, (char)0xE0, 0); z_put(MC(xd - 2), y1 + 2, 'Y', 0); }
    pcx = MC(xd); pcy = y1 + 1; door_cx = MC(xd); door_cy = y1; { static const int sp[3] = { 1, 4, 5 }; for (int k = 0; k < 3; k++) { spawn_x[k] = MC(x0 + sp[k]); spawn_y[k] = y1 - 3; } }
    #undef PI
    #undef PUT
    #undef FL
}
#include "ds_town7.h"
// ---- FARM LIFE (D38): the PS1's farm (sim.c: farm_midnight, the crop bed / hen coop / cow / farm stand choices) and its ledger (farm_ui.c). One farm for the household, as on the PS1 ----
static u8 fm_n[4], fm_g[4], fm_dry[4], fm_wet, fm_hens, fm_cows, fm_fed, fm_fert, fm_fz, fm_pest, fm_up, fm_wc, fm_ordk, fm_ordq, fm_ordt, fm_fair, fm_cdone, fm_cday = 255;
static u16 fm_stock[4], fm_egg, fm_milk, fm_pe, fm_pm, fm_built, fm_last, fsk[SIM_MAX];   // (fm_built / fm_last / fm_cdone / fm_cday: the ledger's pk_data 16-21; fsk: each Bore's farming skill, the PS1's skill_farm)
static int farm_ui, farm_tab; static volatile u32 vbl_n;   // (vbl_n: the hens peck by the frame)
static int fm_skl(int i) { int l = fsk[i] / 400; return l > 10 ? 10 : l; }   // (the PS1's SKL: a skill counter to its level 0..10)
static int fm_season(void) { return o_rt && rt_mon >= 0 ? (rt_mon + 10) / 3 % 4 : (st_days / 10) & 3; }   // (the PS1's seasons: ten days each, spring first; Real time: by the month, March spring .. December winter)
static const char *const SEASN[4] = { "Spring", "Summer", "Autumn", "Winter" };
static void farm_reset(void) { memset(fm_n, 0, 4); memset(fm_g, 0, 4); memset(fm_dry, 0, 4); fm_wet = fm_hens = fm_cows = fm_fed = fm_fert = fm_fz = fm_pest = fm_up = fm_wc = fm_ordk = fm_ordq = fm_ordt = fm_fair = fm_cdone = 0; fm_cday = 255;
    memset(fm_stock, 0, sizeof fm_stock); fm_egg = fm_milk = fm_pe = fm_pm = fm_built = fm_last = 0; memset(fsk, 0, sizeof fsk); farm_ui = 0; }
static int z_put(int x, int y, int ch, int rot); static void z_room(int x0, int y0, int x1, int y1, int fl, int wc);
static int g7_field;   // (D81) 1 while a gen 7 field lot (no street, no barn) is built
/* A venue's own floor plan, clear entry and purpose-specific equipment.
 * z_put is the actual DS catalogue; check its full footprint, not just
 * its anchor, before adding any object. */
static int venue_put9(const DsVenuePlan *p,int x,int y,int ch,int rot){
    int id=PS1ID[(u8)ch]-1;
    if(id<0||id>=NITEM)return 0;
    Obj o={(u8)x,(u8)y,(u8)(id>>2),(u8)(id&3),(u8)rot};
    int w,h;obj_fp(&o,&w,&h);
    if(!ds_venue_item_fits(p,x,y,w,h))return 0;
    for(int yy=y;yy<y+h;yy++)for(int xx=x;xx<x+w;xx++)
        if(obj_at(xx,yy)>=0)return 0;
    return z_put(x,y,ch,rot)>=0;
}
static int gen_venue9(int lot,u32 h){
    DsVenuePlan p;
    if(!ds_venue_plan(lot,&p))return 0;
    z_room(p.x0,p.y0,p.x1,p.y1,2+(h&1),1+((h>>3)&3));
    hwl[p.y1][p.door]=5;door_cx=p.door;door_cy=p.y1;
    pcx=p.door;pcy=p.y1-1;
    for(int y=p.y1;y<GN;y++)flr[y][p.door]=5;
    const char *items=ds_venue_catalogue(lot);
    /* Rear-wall service groups, two wings and a reception. Leave the
     * last two rows and a three-cell-wide central spine unobstructed. */
    for(int side=0;side<2;side++){
        int lo=side?p.door+2:p.x0,hi=side?p.x1:p.door-1;
        for(int x=lo;x<hi;x+=2)venue_put9(&p,x,p.y0,items[(x-lo)&1],0);
        for(int y=p.y0+2;y<p.y1-2;y+=3){
            int x=side?hi-2:lo;
            venue_put9(&p,x,y,items[2+side],side?3:1);
            if(hi-lo>=3)venue_put9(&p,side?lo:hi-2,y+1,items[4+side],0);
        }
    }
    for(int q=0;q<3;q++){spawn_x[q]=p.door+q-1;spawn_y[q]=p.y1-1;}
    return 1;
}
static void gen_public(int k, u32 h) {   // lots that are not homes: parks, squares, farms and wild land outdoors; shops, diners, gyms, schools, clinics... as one open hall
    #define PUTP(xx, yy, cc, ii, rr) do { if (nobj < 400) { objs[nobj].x = (u8)(xx); objs[nobj].y = (u8)(yy); objs[nobj].c = (cc); objs[nobj].i = (ii); objs[nobj].rot = (u8)(rr); nobj++; occ_ok = 0; } } while (0)
    int outdoor = k == LOT_WILD || k == LOT_PARK || k == LOT_SQUARE || k == LOT_SKATE || k == LOT_EMPTY || k == LOT_RIVER || k == LOT_FARM || (bm_gen>=9&&k==LOT_POOL);
    door_cx = 6; pcx = 6; pcy = 11;
    if(bm_gen>=9&&!outdoor&&gen_venue9(k,h))return;
    if (outdoor) {
        /* A river is not an empty park: its banks are rendered by the
         * common surface owner, and its water is never walkable. */
        if(k==LOT_RIVER){
            BInfo b;bm_block(lot_bx,lot_by,&b);
            door_cy=12;
            for(int q=0;q<3;q++){
                spawn_x[q]=(b.road&BR_MEGA)?0:5+q;
                spawn_y[q]=(b.road&BR_MEGA)?5+q:0;
            }
            return;
        }
        if(bm_gen>=9&&k==LOT_POOL){
            int w=6+(h&1),d=4+((h>>1)&1);
            for(int y=0;y<GN;y++)for(int x=0;x<GN;x++)
                flr[y][x]=(x>=3&&x<3+w&&y>=3&&y<3+d)?0:2;
            for(int x=0;x<GN;x++){hwl[0][x]=6;if(x!=5&&x!=6)hwl[GN][x]=6;}
            for(int y=0;y<GN;y++)vwl[y][0]=vwl[y][GN]=6;
            z_put(1,1,'H',0);z_put(11,1,'>',0);z_put(1,4,'Z',0);
            z_put(11,10,'Y',0);z_put(10,8,0xE7,0);
            z_put(2,3,0xE6,0);z_put(3+w,4,0xE6,0);
            door_cy=GN;door_cx=6;
            for(int q=0;q<3;q++){spawn_x[q]=5+q;spawn_y[q]=GN-1;}
            return;
        }
        BoreTrail trail={0};
        if(k==LOT_WILD&&lot_bx>=0&&lot_bx<BM_N&&lot_by>=0&&lot_by<BM_N){
            BInfo b;bm_block(lot_bx,lot_by,&b);bm_trail_plan(lot_bx,lot_by,&b,&trail);
        }
        door_cy = 12;
        if (k == LOT_SQUARE || k == LOT_SKATE) for (int y = 2; y < 11; y++) for (int x = 2; x < 11; x++) flr[y][x] = 2;
        if (k == LOT_SKATE) {   // (D44) the PS1's SKATE PLAZA (world.c city_skate): quarter pipes round three sides, a funbox with a kicker either side, a rail, a ledge, a manual pad, a launch ramp
            for (int y = 0; y < GN; y++) for (int x = 0; x < GN; x++) flr[y][x] = 2;
            for (int x = 1; x <= 10; x++) { z_put(x, 0, '5', 0); z_put(x, 1, '5', 0); z_put(x, 12, '5', 2); z_put(x, 11, '5', 2); }
            for (int y = 2; y <= 10; y++) { z_put(12, y, '5', 3); z_put(11, y, '5', 3); }
            for (int y = 5; y <= 6; y++) { z_put(4, y, '1', 3); for (int x = 5; x <= 7; x++) z_put(x, y, 'X', 0); z_put(8, y, '1', 1); }
            for (int x = 3; x <= 8; x++) { z_put(x, 3, '=', 0); z_put(x, 9, 'L', 0); }
            for (int y = 5; y <= 6; y++) { z_put(1, y, 'M', 0); z_put(2, y, 'M', 0); }
            z_put(1, 8, '9', 3); z_put(2, 8, '9', 3); z_put(12, 0, 'Y', 0); z_put(12, 12, 'Y', 0); z_put(11, 0, 'Y', 0); z_put(0, 1, 'B', 0);
            door_cx = 0; door_cy = 6; for (int q = 0; q < 3; q++) { spawn_x[q] = 0; spawn_y[q] = 5 + q; } return; }
        if(k==LOT_SQUARE){
            for(int y=0;y<13;y++)for(int x=0;x<13;x++)flr[y][x]=2;
            z_put(6,6,'}',0);z_put(4,6,'N',0);z_put(8,6,'N',0);z_put(6,4,'N',0);z_put(6,8,'N',0);
            z_put(1,1,'Z',0);z_put(11,1,'Z',0);z_put(1,11,'Z',0);z_put(11,11,'Z',0);
            for(int i=0,x,y;park_tree_at(h,1,0,i,&x,&y);i++)z_put(x,y,'3',0);
            z_put(1,6,'a',0);z_put(11,6,'Y',0);
        }
        if (k == LOT_PARK) {   // (D68) a designed park, the PS1's five designs (src/lots.inc lot_park), mirrored half the time: the walk up from the gate, benches on the path side, trees in pairs, beds in rows, a bin and the flag at the gate
            int pm = (int)(h & 1), v = park_variant(h), tp = (int)((h >> 6) & 1);
            #define PKX(xx) (pm ? 12 - (xx) : (xx))
            #define PK(xx, yy, cc) z_put(PKX(xx), (yy), (cc), 0)
            #define PKF(xa, ya, xb, yb) for (int yy = (ya); yy <= (yb); yy++) for (int xx = (xa); xx <= (xb); xx++) flr[yy][PKX(xx)] = 2
            PKF(6, 0, 6, 12);
            if (v == 0) { PKF(0, 6, 12, 6); PKF(4, 4, 8, 8); PK(6, 6, '}'); PK(4, 4, 'N'); PK(8, 4, 'N'); PK(4, 8, 'N'); PK(8, 8, 'N');
                for (int q = 0; q < 4; q++) { int sx = (q & 1) ? 10 : 2, sy = (q & 2) ? 10 : 2; PK(sx, sy, 'p'); PK(sx - 1, sy, 'Z'); PK(sx + 1, sy, 'Z'); }
                }
            else if (v == 1) { PKF(0, 6, 12, 6); PK(3, 3, '}'); PK(1, 7, 'N'); PK(4, 7, 'N'); PK(6, 4, 'N'); 
                PKF(8, 8, 10, 10); PK(9, 9, 'K'); PK(11, 9, 'Y'); }
            else if (v == 2) { PKF(1, 2, 5, 9); PKF(7, 6, 11, 6); PK(3, 2, '_'); PK(3, 9, '_'); PK(7, 4, 'N'); PK(7, 8, 'N');
                PK(9, 9, 'K'); PK(10, 10, 'Y'); }
            else if (v == 3) { for (int r = 0; r < 3; r++) { int y = 2 + r * 3; for (int x = 1; x <= 4; x++) { PK(x, y, 'p'); PK(12 - x, y, 'p'); } }
                PK(6, 1, (char)0xE4); PK(5, 11, 'N'); PK(7, 11, 'N'); PK(0, 6, 'Z'); PK(12, 6, 'Z'); }
            else { PKF(0, 6, 12, 6); PK(5, 5, 'N'); PK(7, 5, 'N'); PK(5, 7, 'N'); PK(7, 7, 'N');
                PK(9, 4, 'K'); PK(3, 4, 'K'); if (tp) PK(6, 2, '}'); }
            for(int y=0;y<13;y++)for(int x=0;x<13;x++){
                int m=park_surface(h,0,0,x,y);
                if(m==PARK_PATH||m==PARK_PATIO||m==PARK_WATER)flr[y][x]=2;
            }
            for(int i=0,x,y;park_tree_at(h,0,0,i,&x,&y);i++)z_put(x,y,'3',0);
            PK(5, 12, 'Y');
            #undef PKX
            #undef PK
            #undef PKF
        }
        for (int i = 0; i < 14 && k != LOT_PARK && k != LOT_SQUARE; i++) { int x = (int)((h >> (i * 2)) & 15) % 13, y = (int)((h >> (i * 2 + 1)) % 11) % 13; if (y > 10 || obj_at(x, y) >= 0 || bore_trail_cell(&trail,x+BM_LOT0,y+BM_LOT0)) continue;
            int pick = (int)((h >> (i + 3)) % 5);
            if (k == LOT_PARK || k == LOT_SQUARE) { if (pick == 0) PUTP(x, y, 0, 3, abs(x - 6) > abs(y - 6) ? 1 : 0);   // (D42, as the PS1: a bench lies along the walk by it, not at random)
                else if (pick == 1) PUTP(x, y, 6, 1, 0); else if (pick == 2) PUTP(x, y, 6, 3, 0); else if (pick == 3) PUTP(x, y, 6, 2, 0); else PUTP(x, y, 3, 2, 0); }
            else if (k == LOT_FARM) continue; else PUTP(x, y, pick & 1 ? 3 : 6, pick & 1 ? 2 : 2, 0); }
        if (k == LOT_FARM && g7_field) {   // (D81) a field of a gen 7 town (no street to front on): crop rows across the lot, slim hedgerows down both sides with gaps (the PS1's field7), no barn
            for (int y = 2; y <= 10; y += 2) for (int x = 1; x <= 11; x += 2) z_put(x, y, 0xDB, 0);
            for (int y = 1; y <= 11; y++) { if (y % 3 == 0) continue; z_put(0, y, 0x8E, 1); z_put(12, y, 0x8E, 1); }
            z_put(12, 1, '3', 0); z_put(0, 12, '3', 0); }
        else if (k == LOT_FARM) {   // (D38) the PS1's lot_farm: rows of crop beds, a barn with the hen coops and the cows, a fence along the front with a gate
            for (int y = 2; y <= 10; y += 2) for (int x = 1; x <= 6; x += 2) z_put(x, y, 0xDB, 0);
            z_room(8, 1, 13, 7, 1, 2); hwl[7][10] = 5; z_put(9, 2, 0xDC, 0); z_put(9, 4, 0xDC, 0); z_put(11, 2, 0xDD, 0); z_put(11, 4, 0xDD, 0); z_put(10, 6, 0xDE, 0);
            for (int x = 0; x < GN; x++) if (x != 7) hwl[12][x] = 6; }
        for (int q = 0; q < 3; q++) { spawn_x[q] = 5 + q; spawn_y[q] = 12; } return; }
    if (k == LOT_ARCADE) {   // (D46) the PS1's lot_arcade (world.c): a row of cabinets along the back, two down the side, the prize counter by the door
        int ax0 = 1, ay0 = 2, ax1 = 11, ay1 = 9, aw = 1 + (int)(h & 3);
        z_room(ax0, ay0, ax1, ay1, 2 + (int)(h >> 4) % 3, aw); hwl[ay1][6] = 5; door_cx = 6; door_cy = ay1;
        for (int x = ax0 + 1; x <= ax1 - 1; x++) z_put(x, ay0 + 1, '!', 0);
        z_put(ax0 + 1, ay0 + 3, '!', 0); z_put(ax0 + 1, ay0 + 4, '!', 0); z_put(ax1 - 1, ay0 + 3, 'j', 0); z_put(ax1 - 1, ay0 + 5, 'V', 0);
        z_put(ax0 + 4, ay0 + 4, '?', 0); z_put(ax0 + 1, ay1 - 1, 'C', 0); z_put(ax1 - 2, ay1 - 1, 'y', 0); z_put(ax1 - 1, ay1 - 1, 'c', 0); z_put(ax0 + 6, ay0 + 4, 'U', 0);
        for (int q = 0; q < 3; q++) { spawn_x[q] = 5 + q; spawn_y[q] = ay1 - 2; } return; }
    int x0 = 2, x1 = 11, y0 = 1, y1 = 9, ow = 1 + (int)(h & 3);
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) flr[y][x] = (u8)(2 + (int)(h >> 4) % 3);
    for (int x = x0; x < x1; x++) { hwl[y0][x] = (u8)ow; hwl[y1][x] = (u8)ow; } for (int y = y0; y < y1; y++) { vwl[y][x0] = (u8)ow; vwl[y][x1] = (u8)ow; }
    hwl[y1][6] = 5; door_cy = y1;
    int food = k == LOT_DINER || k == LOT_CAFE || k == LOT_RESTAURANT || k == LOT_BAR || k == LOT_INN || k == LOT_HOTEL, learn = k == LOT_SCHOOL || k == LOT_LIBRARY || k == LOT_OFFICE || k == LOT_TOWER || k == LOT_GALLERY, care = k == LOT_CLINIC || k == LOT_SPA || k == LOT_POOL;
    for (int x = x0 + 1; x < x1 - 1; x += 2) { if (food) PUTP(x, y0, 1, 3, 0); }   // counters / stacks along the back
    if (learn) { for (int x = x0 + 1; x < x1 - 1; x++) PUTP(x, y0, 5, 2, 0); for (int y = y0 + 3; y < y1 - 1; y += 2) for (int x = x0 + 1; x < x1 - 1; x += 3) { PUTP(x, y, 1, 1, 0); PUTP(x, y + 1, 0, 0, 0); } }
    else if (food) { for (int y = y0 + 3; y < y1 - 1; y += 2) for (int x = x0 + 1; x < x1 - 1; x += 3) { PUTP(x, y, 1, 0, 0); PUTP(x + 1, y, 0, 0, 3); } PUTP(x1 - 1, y0, 2, 3, 0); }
    else if (care) { for (int x = x0 + 1; x < x1 - 1; x += 2) PUTP(x, y0, 4, 0, 0); PUTP(x1 - 1, y0 + 2, 4, 3, 0); PUTP(x0 + 1, y0 + 4, 3, 2, 0); }
    else if (k == LOT_SHOP) {   // (D68) a shop as the PS1's lot_shop(): shelves along the back wall by what it sells, rows of stands either side of the aisle from the door (each joined to a side wall), the till and plants by the door
        static const char *const back[5] = { "F7", "i`", "vv[R", "SiCb", "$(" }; static const char rows[5] = { '7', 'i', 'y', 'i', 'A' };
        int kind = (int)(h % 5u), lay = (int)((h >> 5) & 1); const char *bk = back[kind]; int bn = (int)strlen(bk);
        for (int x = x0; x < x1; x++) z_put(x, y0, bk[(x - x0) % bn], 0);
        for (int side = 0; side < 2; side++) { int a = side ? 8 : x0, b = side ? x1 - 1 : 4; for (int x = a; x <= b; x++) { z_put(x, y0 + 2, rows[kind], 0); if (!lay) z_put(x, y0 + 4, rows[kind], 0); } }
        z_put(x1 - 1, y1 - 1, 'y', 0); z_put(x1 - 2, y1 - 1, 'y', 0); z_put(x1 - 3, y1 - 1, 'I', 0); z_put(x0, y1 - 1, 'p', 0); z_put(x0 + 1, y1 - 1, 'l', 0); }
    else { for (int x = x0 + 1; x < x1 - 1; x += 2) { PUTP(x, y0, 1, 3, 0); } for (int x = x0 + 2; x < x1 - 1; x += 3) PUTP(x, y0 + 3, 3, 1, 0); PUTP(x0 + 1, y0 + 4, 2, 0, 1); PUTP(x1 - 1, y0 + 4, 2, 3, 3); PUTP(x0 + 1, y1 - 1, 3, 2, 0); }
    if (k == LOT_SHOP && ((h >> 5) & 3) < 2) z_put(x1 - 2, y1 - 2, 0xBE, 0);   // (D53) an electronics shop sells the Boreagotchi: its display dock (tap it)
    for (int q = 0; q < 3; q++) { spawn_x[q] = 5 + q; spawn_y[q] = y1 - 2; }
    #undef PUTP
}
static int arrival_clear_ds(int x,int y){return !obj_solid(x,y);}
static void place_sims(void){
    memset(slv,0,sizeof slv);LV=0;
    uint16_t used[SIM_MAX];int n=0;
    for(int i=0;i<nsim;i++){
        Sim *m=&sims[i];
        int cx=i<3?spawn_x[i]:door_cx+i%3-1,cy=i<3?spawn_y[i]:door_cy+(lot_dn>0?1+i/3:-1-i/3);
        int id=bore_arrival_cell(cx,cy,GN,GN,used,n,arrival_clear_ds);
        if(id<0&&n)id=used[0];
        if(id>=0){cx=id%GN;cy=id/GN;used[n++]=(uint16_t)id;}
        else {cx=CLAMP(cx,0,GN-1);cy=CLAMP(cy,0,GN-1);}
        m->x=m->tx=m->wx=cx*16;m->y=m->ty=m->wy=cy*16;
        m->act=-1;m->act_left=0;
    }
}
static void lot_reset(void) {
    memset(flr, 0, sizeof flr); memset(hwl, 0, sizeof hwl); memset(vwl, 0, sizeof vwl); ups_clear(); memset(slv, 0, sizeof slv); ed_lv = 0; nobj = 0; occ_ok = 0; pick = -1; mode = M_LIVE;   /* (funds are the household's: set by new_household, not reset on every lot you walk into) */ cat = 0; tool = 0; pal = 1;
    gen_house();
#ifdef DS_LOT   /* test only: the shot rig shows lot kind DS_LOT (0 the starter house) with the seed DS_SEED */
    if (DS_LOT) { memset(flr, 0, sizeof flr); memset(hwl, 0, sizeof hwl); memset(vwl, 0, sizeof vwl); nobj = 0; gen_public(DS_LOT, 0x9E3779B9u * (u32)(DS_SEED)); }
#endif
    nsim = 3; ctl = 0; cur_sim = 0; memset(ilim, 0, sizeof ilim); strcpy(sname[0], "Ashley Newbie"); strcpy(sname[1], "Ronald Bacon"); strcpy(sname[2], "Kit Farlow");
    for (int i = 0; i < 3; i++) { Sim *m = &sims[i]; m->x = spawn_x[i] * 16; m->y = spawn_y[i] * 16; m->tx = m->x; m->ty = m->y; m->wx = m->x; m->wy = m->y; m->act = -1; m->act_left = 0; m->age = i == 0 ? 24 : i == 1 ? 31 : 9; m->soc = -1; m->tgt = 0;
        for (int n = 0; n < 6; n++) { m->need[n] = 90 - (n * 17 + i * 11) % 60; m->acc[n] = 0; } m->rel = 0; for (int q = 0; q < PMN; q++) m->pm[q] = 50; m->cc[0] = m->cc[1] = m->cc[2] = 0; if (i) { m->skin = (u8)(i * 2); m->hair = (u8)(i); m->hcol = (u8)(i * 2); m->shirt = (u8)(i + 2); m->hair = (u8)(6 + i * 2); m->beard = (u8)(i == 1 ? 3 : i == 2 ? BEARDV : 0); m->fc = (u8)i; } }
}

typedef struct { int bx, by, nobj, pcx, pcy, dcx, dcy; u8 flr[GN][GN], hwl[GN + 1][GN], vwl[GN][GN + 1]; Obj objs[400]; u8 roof, up, hasup; u8 ufl[UPN][GN][GN], uhw[UPN][GN + 1][GN], uvw[UPN][GN][GN + 1]; } LotSave;
static int top_lv(void); static int lv_box(int L, int *x0, int *y0, int *x1, int *y1);
static void ups_clear(void) { memset(uflr, 0, sizeof uflr); memset(uhwl, 0, sizeof uhwl); memset(uvwl, 0, sizeof uvwl); }
static void shell_to_floors(int up) {   // (D36) a lot saved before D36: its upper storeys were a shell over the house; now real floors with walls round them (and stairs to buy)
    int x0, y0, x1, y1; if (!lv_box(0, &x0, &y0, &x1, &y1)) return;
    for (int L = 1; L <= up && L <= UPN; L++) { for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) uflr[L - 1][y][x] = 2;
        for (int x = x0; x < x1; x++) { uhwl[L - 1][y0][x] = 1; uhwl[L - 1][y1][x] = 1; } for (int y = y0; y < y1; y++) { uvwl[L - 1][y][x0] = 1; uvwl[L - 1][y][x1] = 1; } }
}
static void bed_fix7(void) {   // (d83) a saved lot from when the four poster / family / single bed were smaller: a bed (2 x 2 or 2 x 1) whose far cells meet a wall, a thing, the plot's edge or no floor goes back to the one-cell bed (the PS1's bed_fix)
    for (int i = 0; i < nobj; i++) {
        int id = OBJ_ID(&objs[i]); if (id != 177 && id != 178 && id != 188) continue;
        int w, h, l = OBJ_LV(&objs[i]); if (l > UPN) continue; obj_fp(&objs[i], &w, &h); int ok = 1, x0 = objs[i].x, y0 = objs[i].y;
        for (int y = y0; y < y0 + h && ok; y++) for (int x = x0; x < x0 + w && ok; x++) {
            if (x >= GN || y >= GN) { ok = 0; break; }
            if (!(l ? uflr[l - 1][y][x] : flr[y][x])) { ok = 0; break; }
            if (x > x0 && (l ? uvwl[l - 1][y][x] : vwl[y][x])) { ok = 0; break; }
            if (y > y0 && (l ? uhwl[l - 1][y][x] : hwl[y][x])) { ok = 0; break; }
            for (int j = 0; j < nobj && ok; j++) { if (j == i || OBJ_LV(&objs[j]) != l || IT_OF(&objs[j])->kind == 1) continue; int w2, h2; obj_fp(&objs[j], &w2, &h2); if (x >= objs[j].x && x < objs[j].x + w2 && y >= objs[j].y && y < objs[j].y + h2) ok = 0; } }
        if (!ok) { objs[i].c = (u8)(16 >> 2); objs[i].i = (u8)(16 & 3); } }
    occ_ok = 0; }
#define LSV_N 48   // lots remembered (and saved)
static LotSave lsv[LSV_N]; static int lsv_n, lsv_next;
static void lot_save(void) { if (lot_bx < 0) return; int k = -1; for (int i = 0; i < lsv_n; i++) if (lsv[i].bx == lot_bx && lsv[i].by == lot_by) k = i; if (k < 0) { if (lsv_n < LSV_N) k = lsv_n++; else { for (int t = 0; t < LSV_N && lot_owned(lsv[lsv_next].bx, lsv[lsv_next].by); t++) lsv_next = (lsv_next + 1) % LSV_N; k = lsv_next; lsv_next = (lsv_next + 1) % LSV_N; } }
    LotSave *q = &lsv[k]; q->bx = lot_bx; q->by = lot_by; q->nobj = nobj; q->pcx = pcx; q->pcy = pcy; q->dcx = door_cx; q->dcy = door_cy; q->roof = (u8)roof_st; up_st = top_lv(); q->up = (u8)up_st; q->hasup = 1; memcpy(q->flr, flr, sizeof flr); memcpy(q->hwl, hwl, sizeof hwl); memcpy(q->vwl, vwl, sizeof vwl); memcpy(q->objs, objs, sizeof objs);
    memcpy(q->ufl, uflr, sizeof uflr); memcpy(q->uhw, uhwl, sizeof uhwl); memcpy(q->uvw, uvwl, sizeof uvwl); }
static void prop_trade(void) {   // Buy or Sell on the Map
    BInfo b; bm_block(sel_x, sel_y, &b);
    if (lot_owned(sel_x, sel_y)) {
        if (is_home(sel_x, sel_y)) say("Your home: move out first");
        else if (lot_bx == sel_x && lot_by == sel_y) say("You are on it: leave first");
        else if (nown < 2) say("Keep at least one lot");
        else { funds += lot_sell_price(&b); own_remove(sel_x, sel_y); for (int i = 0; i < lsv_n; i++) if (lsv[i].bx == sel_x && lsv[i].by == sel_y) { lsv[i] = lsv[--lsv_n]; if (lsv_next >= lsv_n) lsv_next = 0; break; } say("Sold! Cha-ching!"); }
    } else { int pr = shop_lot(lot_price(&b)); if (!pr) say("Not for sale"); else if (pop_at(sel_x, sel_y, 0)) say("A family lives here"); else if (funds < pr) say("Your wallet says no!"); else if (nown >= OWN_MAX) say("Too many lots"); else { funds -= pr; own_add(sel_x, sel_y); say("Yours now! Home sweet lot"); } }
}
#ifdef DS_TOUR
int tour_ovr;   // (test) the lot kind the tour builds on the next lot_enter (0: what the map has)
#endif
static void ensure_world_marker_ds(int lot,int terrain);
static void lot_enter(int bx, int by) {   // the lot you walk into
    gf_stop(); // discard any queued frame for the previous coordinate origin
    if (lot_bx >= 0 && (lot_bx != bx || lot_by != by)) life_ev(ctl, WN_VISIT, 0);
    yard_i0 = 0x7FFF; lot_bx = bx; lot_by = by; lot_dn = bm_gen >= 7 && bx >= 0 && bx < 2000 && bm_lot_face(bx, by) == LF_NORTH ? -1 : 1; lot_seed = (u32)(bx * 73856093 ^ by * 19349663); pick = -1; memset(slv, 0, sizeof slv); ed_lv = 0; int keep = LV; LV = 0;
    for (int i = 0; i < lsv_n; i++) if (lsv[i].bx == bx && lsv[i].by == by) { LotSave *q = &lsv[i]; nobj = q->nobj; pcx = q->pcx; pcy = q->pcy; door_cx = q->dcx; door_cy = q->dcy; roof_st = q->roof; up_st = q->up; memcpy(flr, q->flr, sizeof flr); memcpy(hwl, q->hwl, sizeof hwl); memcpy(vwl, q->vwl, sizeof vwl); memcpy(objs, q->objs, sizeof objs); occ_ok = 0;
        if (q->hasup) { memcpy(uflr, q->ufl, sizeof uflr); memcpy(uhwl, q->uhw, sizeof uhwl); memcpy(uvwl, q->uvw, sizeof uvwl); } else { ups_clear(); shell_to_floors(up_st); }
        bed_fix7();nb_load();if(bx>=0&&bx<2000)ensure_world_marker_ds(nb[1][1].lot,nb[1][1].terrain);
        for(int k=0;k<3;k++){spawn_x[k]=door_cx+k-1;spawn_y[k]=door_cy+(lot_dn>0?0:-1);}
        LV=keep;return;}
    memset(flr, 0, sizeof flr); memset(hwl, 0, sizeof hwl); memset(vwl, 0, sizeof vwl); ups_clear(); nobj = 0; occ_ok = 0; roof_st = up_st = 0;
    if (bx >= 2000) gen_zone(bx, by); else { BInfo bi; bm_block(bx, by, &bi);
#ifdef DS_LOT
 if (DS_LOT) { bi.lot = DS_LOT; bi.h = 0x9E3779B9u * (u32)(DS_SEED); }
#endif
#ifdef DS_TOUR
 if (tour_ovr) { bi.lot = tour_ovr; }
#endif
 LotPlan pl7; int g7 = bm_gen >= 7; if (g7) bm_lot_plan(bx, by, &bi, &pl7);   // (D79) world version 7: the town plan builds the home, and a lot that fronts north is turned over
 if (g7 && pl7.type && bi.lot >= LOT_HOUSE && bi.lot <= LOT_APART) { gen_two = bi.lot == LOT_TWO; gen_home7(&pl7, hsh(lot_seed), bi.terrain, bm_nb(bx, by)); gen_two = 0; }
 else { if (bi.lot >= LOT_HOUSE && bi.lot <= LOT_APART) { gen_two = bi.lot == LOT_TWO; gen_house(); gen_two = 0; } else g7_field = g7 && bi.lot == LOT_FARM && pl7.face == LF_NONE; gen_public(bi.lot, bi.h); g7_field = 0; if (g7 && pl7.face == LF_NORTH) flip7(); } } nb_load();if(bx>=0&&bx<2000)ensure_world_marker_ds(nb[1][1].lot,nb[1][1].terrain);LV=keep;
}
static void lot_cross(void) {   // the sim you are playing left the lot's slot: the next lot becomes the middle one and everything slides back by one slot
    const Sim *m = &sims[ctl]; int dx = fdiv(m->x + 8, 16 * SLC), dy = fdiv(m->y + 8, 16 * SLC); if (!dx && !dy) return;
    int nx = lot_bx + dx, ny = lot_by + dy; if (zone) { BInfo zb_; zone_block(nx, ny, &zb_); if (zb_.terrain == BT_SEA) return; } else if (nx < 0 || ny < 0 || nx >= BM_N || ny >= BM_N) return;
    lot_save(); lot_enter(nx, ny); if (popup == 2 || popup == 3) popup = 0;
    /* Furniture and dialogue references refer to the PREVIOUS lot. On a
     * seamless neighborhood crossing they must not resolve against an
     * unrelated object or citizen slot in the next lot. Free walking
     * commands remain intact so stepping between streets stays smooth. */
    for (int i = 0; i < nsim; i++) {
        Sim *s2 = &sims[i];
        if (s2->act >= 0 || s2->act_left > 0) {
            s2->act = -1; s2->act_left = 0; s2->act_obj = -1; s2->tgt = -1; s2->soc = -1;
            s2->tx = s2->wx = s2->x;
            s2->ty = s2->wy = s2->y;
        }
        int ax = dx * SLC * 16, ay = dy * SLC * 16;
        s2->x -= ax; s2->y -= ay;
        s2->tx -= ax; s2->ty -= ay;
        s2->wx -= ax; s2->wy -= ay;
    }
    { int ax = dx * SLC * 16, ay = dy * SLC * 16; dog.x -= ax; dog.y -= ay; dog.tx -= ax; dog.ty -= ay; dog.wx -= ax; dog.wy -= ay; }
    city_shift(dx, dy); camx -= dx * 36 * T; camz -= dy * 36 * T; }
static void bar(int x, int y, int w, int v, u16 c) { rect(x, y, w, 6, C15(4, 4, 6)); rect(x + 1, y + 1, (w - 2) * v / 100, 4, c); }
static void button(int x, int y, int w, int h, const char *t, u16 c, int on) {
    rect(x, y, w, h, on ? C15(31, 31, 20) : C15(2, 2, 4)); rect(x + 1, y + 1, w - 2, h - 2, on ? c : shade(c, 4));
    text_box(x, y, w, h, FS_BODY, on ? C15(2, 2, 4) : C15(31, 31, 31), AL_C, t);   // (D65) centred (it was 4 px from the left)
}
static int hit(int x, int y, int w, int h, int tx, int ty) { return tx >= x && tx < x + w && ty >= y && ty < y + h; }
static void plumbob(int x, int y) {   // (D65) the little green diamond: it marks a toast, a thought and a want
    static const u8 PB[5][5] = { { 0, 0, 2, 0, 0 }, { 0, 2, 1, 1, 0 }, { 2, 1, 1, 1, 3 }, { 0, 3, 1, 3, 0 }, { 0, 0, 3, 0, 0 } };
    static const u16 PC[4] = { 0, C15(10, 30, 10), C15(22, 31, 20), C15(3, 17, 6) };
    for (int j = 0; j < 5; j++) for (int i = 0; i < 5; i++) if (PB[j][i]) px(x + i, y + j, PC[PB[j][i]]);
}
static void toast(int cx, int y, const char *m) {   // (D65) a notification toast: a dark rim, a warm fill, a plumbob, the words centred in what is left; it keeps inside the screen
    int s = fit_font(FS_BODY, 226, m); if (!s) s = FS_SMALL; int w = tw(s, m) + 24; if (w > 252) w = 252; int x = cx - w / 2; if (x < 2) x = 2; if (x + w > 254) x = 254 - w;
    rect(x, y, w, 13, C15(2, 2, 4)); rect(x + 1, y + 1, w - 2, 11, C15(26, 10, 6)); rect(x + 1, y + 1, w - 2, 1, C15(30, 17, 11)); plumbob(x + 4, y + 4);
    text_box(x + 11, y, w - 12, 13, s, C15(31, 31, 31), AL_C, m);
}
static void text_fit(int x, int y, int s, int w, u16 c, const char *t) {   // (D35, D65) t in w pixels: the next smaller font first (BODY -> SMALL), then the letters closer, then cut short with a dot
    { int f = fit_font(s, w, t); if (f) { text(x, y, f, c, t); return; } while (FS_SMALLER[s]) s = FS_SMALLER[s]; }
    if (tw(s, t) <= w) { text(x, y, s, c, t); return; }
    t_tight = 1; if (tw(s, t) <= w) { text(x, y, s, c, t); t_tight = 0; return; }
    char b[40]; int n = (int)strlen(t); if (n > 38) n = 38; memcpy(b, t, (size_t)n); b[n] = 0;
    while (n > 1) { b[n - 1] = '.'; b[n] = 0; if (tw(s, b) <= w) break; n--; }
    text(x, y, s, c, b); t_tight = 0;
}
// ---- the UI kit (D70): one set of parts for every menu, so they look and answer alike ----
// Touch targets are at least 24 px; the back button is always at the bottom right (BK_*); the hints bar says which buttons do what; B = touch BACK.
#define BK_X 184
#define BK_Y 162
#define BK_W 64
#define BK_H 24
enum { UI_MOVE = 7, UI_OK = 8, UI_BACK = 9 };   // sfx numbers: a soft tick for moving, two notes up for a choice, two notes down for back
static void ui_snd(int n) { sfx(n); }
static void ui_back_btn(void) { rect(BK_X, BK_Y, BK_W, BK_H, C15(2, 2, 4)); rect(BK_X + 1, BK_Y + 1, BK_W - 2, BK_H - 2, C15(24, 8, 8)); rect(BK_X + 1, BK_Y + 1, BK_W - 2, 1, C15(30, 16, 14)); text_box(BK_X, BK_Y, BK_W, BK_H, FS_HEAD, C15(31, 31, 31), AL_C, "Back"); }
static int ui_back_hit(int tx, int ty) { return tx >= BK_X - 4 && tx < BK_X + BK_W + 4 && ty >= BK_Y - 4 && ty < BK_Y + BK_H + 4; }
static void ui_button(int x, int y, int w, int h, const char *t, int style) {   // style 0 blue, 1 green (on), 2 red, 3 grey (cannot)
    static const u16 UBF[4] = { C15(6, 12, 26), C15(8, 22, 8), C15(24, 8, 8), C15(10, 12, 15) }, UBT[4] = { C15(14, 20, 31), C15(18, 29, 14), C15(30, 16, 14), C15(15, 17, 20) };
    rect(x, y, w, h, C15(2, 2, 4)); rect(x + 1, y + 1, w - 2, h - 2, UBF[style]); rect(x + 1, y + 1, w - 2, 1, UBT[style]);
    text_box(x, y, w, h, h > 17 ? FS_HEAD : FS_BODY, style == 3 ? C15(22, 24, 27) : C15(31, 31, 31), AL_C, t);
}
static void ui_focus(int x, int y, int w, int h) { u16 c = C15(31, 31, 8); rect(x - 1, y - 1, w + 2, 2, c); rect(x - 1, y + h - 1, w + 2, 2, c); rect(x - 1, y - 1, 2, h + 2, c); rect(x + w - 1, y - 1, 2, h + 2, c); }   // the yellow ring round the chosen thing (d-pad)
// the hints bar: spec "KEY:Label|KEY:Label": a little key cap and a word; it is skipped when Options > Controls > Hints bar is Off
static void ui_hints(int y, const char *spec) {
    if (!o_hint) return;
    rect(0, y, 256, 13, C15(2, 3, 8)); rect(0, y, 256, 1, C15(10, 14, 22));
    char key[8][8], lab[8][16]; int n = 0; const char *p = spec;
    while (*p && n < 8) { int k = 0, l = 0; while (*p && *p != ':' && k < 7) key[n][k++] = *p++; key[n][k] = 0; if (*p == ':') p++; while (*p && *p != '|' && l < 15) lab[n][l++] = *p++; lab[n][l] = 0; if (*p == '|') p++; n++; }
    int tot = 0; for (int i = 0; i < n; i++) tot += tw(FS_SMALL, key[i]) + 7 + 3 + tw(FS_SMALL, lab[i]) + 8; tot -= 8;
    int x = (256 - tot) / 2; if (x < 4) x = 4;
    for (int i = 0; i < n; i++) { int kw = tw(FS_SMALL, key[i]) + 7; rect(x, y + 2, kw, 9, C15(24, 27, 31)); rect(x + 1, y + 3, kw - 2, 7, C15(14, 18, 26)); text_box(x, y + 2, kw, 9, FS_SMALL, C15(31, 31, 31), AL_C, key[i]);
        x += kw + 3; text_box(x - 1, y, tw(FS_SMALL, lab[i]) + 8, 13, FS_SMALL, C15(25, 28, 31), AL_L, lab[i]); x += tw(FS_SMALL, lab[i]) + 8; }
}
// wrapped text: breaks at spaces so every line fits w; returns the lines drawn (at most maxl); the line height is lh
static int ui_wrap(int x, int y, int w, int lh, int maxl, int s, u16 c, const char *t) {
    int n = 0; char ln[64];
    while (*t && n < maxl) { int len = 0, best = 0; while (t[len] && len < 62) { ln[len] = t[len]; ln[len + 1] = 0; if (t[len] == ' ') best = len; if (tw(s, ln) > w) break; len++; }
        if (!t[len]) best = len; else { if (best <= 0) best = len ? len : 1; }
        memcpy(ln, t, (size_t)best); ln[best] = 0; text(x, y + n * lh, s, c, ln); n++; t += best; while (*t == ' ') t++; }
    return n;
}
// held keys that act now: the first press at once, then a pause, then repeats that speed up (every 8, 4, 2, 1 vblanks); o_rep scales it. d = the four d-pad keys
static u32 rep_next[4], rep_cnt[4];
static int ui_rep(int held, int down, u32 now) {
    static const u32 K[4] = { KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT }; int out = 0; int sc = o_rep == 0 ? 3 : o_rep == 1 ? 2 : 1;   // Slow, Normal, Fast: the pause and the step in vblanks / 2
    for (int i = 0; i < 4; i++) {
        if (down & (int)K[i]) { out |= (int)K[i]; rep_cnt[i] = 0; rep_next[i] = now + (u32)(8 * sc + 4); }
        else if (held & (int)K[i]) { if ((int)(now - rep_next[i]) >= 0) { out |= (int)K[i]; rep_cnt[i]++; int iv = rep_cnt[i] < 4 ? 8 : rep_cnt[i] < 10 ? 4 : rep_cnt[i] < 24 ? 2 : 1; iv = (iv * sc + 1) / 2; if (iv < 1) iv = 1; rep_next[i] = now + (u32)iv; } } }
    return out;
}
// The same ten shop categories and price order, in a readable touch/pad list.
enum { CATALOG_ROWS = 5, CATALOG_Y = 48, CATALOG_H = 24 };
static u8 tab_id[NTAB][64]; static int tab_n[NTAB], bpage, bsel;
static int buy_categories, bcat_page, bcat_sel;
static void tabs_init(void) {
    for (int t = 0; t < NTAB; t++) tab_n[t] = 0;
    for (int i = 0; i < NITEM; i++) { if (i==48) continue;  /* Old puppy ID remains reserved in saves. */
        int t = ITEMS[i].tab; if (t >= NTAB || tab_n[t] >= 64) continue; int k = tab_n[t]++;
        while (k > 0 && ITEMS[tab_id[t][k - 1]].price > ITEMS[i].price) { tab_id[t][k] = tab_id[t][k - 1]; k--; } tab_id[t][k] = (u8)i; }
}
static int tab_pages(void) { int p = (tab_n[cat] + CATALOG_ROWS - 1) / CATALOG_ROWS; return p < 1 ? 1 : p; }
// a little picture of an item for the shop: its own boxes (the 3D model's), seen from the front and a little above
#define PVMAX 48
typedef struct { s16 x0, z0, x1, z1, h0, h1; u16 c, t; } PBox;
static PBox pv[PVMAX]; static int npv, pv_cap;
static void obj3d(int x, int y, const Item *it, int rot, int ghost);
static void draw_mini(int x, int y, int w, int h, int id) {
    const Item *it = &ITEMS[id]; pv_cap = 1; npv = 0; obj3d(0, 0, it, 0, 0); pv_cap = 0; if (!npv) return;
    int L = it->fl * 80, u0 = 1 << 30, u1 = -(1 << 30), v0 = 1 << 30, v1 = -(1 << 30), ord_[PVMAX];
    for (int k = 0; k < npv; k++) { const PBox *b = &pv[k];   // (across and depth as the 3D lot draws them, 68 a unit; depth at half; height 82 a unit)
        int xa = b->x0 * 68 / 10, xb = b->x1 * 68 / 10, df = (L - b->z1) * 34 / 10, db = (L - b->z0) * 34 / 10, ha = b->h0 * 82 / 10, hb = b->h1 * 82 / 10;
        if (xa + df < u0) u0 = xa + df; if (xb + db > u1) u1 = xb + db; if (ha + df < v0) v0 = ha + df; if (hb + db > v1) v1 = hb + db;
        int j = k; while (j > 0 && (pv[ord_[j - 1]].z1 > b->z1 || (pv[ord_[j - 1]].z1 == b->z1 && pv[ord_[j - 1]].h0 > b->h0))) { ord_[j] = ord_[j - 1]; j--; } ord_[j] = k; }   // back to front
    int du = u1 - u0 < 1 ? 1 : u1 - u0, dv = v1 - v0 < 1 ? 1 : v1 - v0, sc = w * 256 / du;
    if (h * 256 / dv < sc) sc = h * 256 / dv; if (sc > h * 256 / 700) sc = h * 256 / 700;   // (a phone stays small; a bed fills the frame)
    int ox = x + (w - du * sc / 256) / 2 - u0 * sc / 256, oy = y + h - (h - dv * sc / 256) / 2 + v0 * sc / 256;
    for (int q = 0; q < npv; q++) { const PBox *b = &pv[ord_[q]];
        int df = (L - b->z1) * 34 / 10, db = (L - b->z0) * 34 / 10, l = ox + (b->x0 * 68 / 10 + df) * sc / 256, r = ox + (b->x1 * 68 / 10 + df) * sc / 256;
        int bt = oy - (b->h0 * 82 / 10 + df) * sc / 256, tp = oy - (b->h1 * 82 / 10 + df) * sc / 256, dpx = (db - df) * sc / 256;
        if (r <= l) r = l + 1; if (bt <= tp) bt = tp + 1; u16 dk = shade(b->c, 6);
        for (int t = 0; t < dpx; t++) rect(r + t, tp - t, 1, bt - tp, dk);       // the right side
        for (int t = 0; t < dpx; t++) rect(l + t + 1, tp - t - 1, r - l, 1, b->t);  // the top
        rect(l, tp, r - l, bt - tp, b->c); }                                     // the front
}
static void age_txt(char *t, int mk) { int lo = 0, hi = 5; while (lo < 5 && !((mk >> lo) & 1)) lo++; while (hi > 0 && !((mk >> hi) & 1)) hi--; if (lo == 0 && hi == 5) strcpy(t, "Anyone"); else sprintf(t, "%.3s-%.3s", STGN[lo], STGN[hi]); }
#define PX 2                  // the plan view: 13 cells of 12 pixels
#define PY 22
static int stairs_below(int L, int x, int y) { if (!L) return -1; int keep = LV; LV = L - 1; int o = obj_at(x, y); LV = keep; return o >= 0 && OBJ_ID(&objs[o]) == ID_STAIRS ? o : -1; }   // (D36) the flight that rises into this cell from the storey below
static void plan(int ghost) {
    u8 (*fl)[GN] = FLv(LV); u8 (*hw)[GN] = HWv(LV); u8 (*vw)[GN + 1] = VWv(LV);
    for (int y = 0; y < GN; y++) for (int x = 0; x < GN; x++) {
        rect(PX + x * 12, PY + y * 12, 12, 12, fl[y][x] ? FLOORC[fl[y][x] <= 5 ? fl[y][x] - 1 : 0] : LV ? (((x + y) & 1) ? C15(4, 6, 10) : C15(5, 7, 12)) : (((x + y) & 1) ? C15(9, 18, 7) : C15(11, 20, 8)));
        if (LV && !fl[y][x] && stairs_below(LV, x, y) >= 0) { rect(PX + x * 12 + 2, PY + y * 12 + 2, 8, 8, C15(24, 18, 11)); rect(PX + x * 12 + 4, PY + y * 12 + 4, 4, 4, C15(4, 6, 10)); }   // the stairwell
        rect(PX + x * 12, PY + y * 12, 12, 1, C15(0, 0, 0) | 0); }
    for (int y = 0; y <= GN; y++) for (int x = 0; x < GN; x++) if (hw[y][x]) rect(PX + x * 12, PY + y * 12 - 1, 13, 3, WALLC[hw[y][x] <= 12 ? hw[y][x] - 1 : 0]);
    for (int y = 0; y < GN; y++) for (int x = 0; x <= GN; x++) if (vw[y][x]) rect(PX + x * 12 - 1, PY + y * 12, 3, 13, WALLC[vw[y][x] <= 12 ? vw[y][x] - 1 : 0]);
    for (int i = 0; i < nobj; i++) { if (OBJ_LV(&objs[i]) != LV) continue; int w, h; obj_fp(&objs[i], &w, &h); rect(PX + objs[i].x * 12 + 2, PY + objs[i].y * 12 + 2, w * 12 - 4, h * 12 - 4, IT_OF(&objs[i])->col); }
    if (ghost) { int w = 1, h = 1; if (mode == M_BUY && pick >= 0) { const Item *it = &ITEMS[pick]; w = prot & 1 ? it->fl : it->fw; h = prot & 1 ? it->fw : it->fl; }
        int X = PX + pcx * 12, Y = PY + pcy * 12, gw = w * 12, gh = h * 12; rect(X, Y, gw, 1, 0xFFFF); rect(X, Y + gh - 1, gw, 1, 0xFFFF); rect(X, Y, 1, gh, 0xFFFF); rect(X + gw - 1, Y, 1, gh, 0xFFFF); }
}
static int drag, wall_val, move_obj = -1, ui_ver, last_tx, last_ty;
static const u16 BG_L = C15(18, 25, 31), PAN = C15(8, 16, 28), PANB = C15(2, 7, 20), PANH = C15(5, 12, 26), TXT = C15(31, 31, 31);
static void panel(int x, int y, int w, int h, const char *title); static void backdrop(void); static void backdrop_y(int y0, int y1);
static void cat_icon(int x, int y, int i, u16 c) {   // a 12x12 pictogram for each shop tab
    switch (i) {
        case 0: rect(x + 2, y, 3, 9, c); rect(x + 2, y + 5, 9, 3, c); rect(x + 2, y + 8, 2, 4, c); rect(x + 9, y + 8, 2, 4, c); break;   // a chair
        case 1: rect(x, y + 3, 12, 3, c); rect(x + 1, y + 6, 2, 6, c); rect(x + 9, y + 6, 2, 6, c); break;                              // a table
        case 2: rect(x, y + 1, 12, 8, c); rect(x + 1, y + 2, 10, 6, C15(4, 8, 18)); rect(x + 5, y + 9, 2, 2, c); rect(x + 3, y + 11, 6, 1, c); break;   // a screen
        case 3: rect(x + 4, y + 8, 4, 4, c); rect(x + 3, y + 1, 6, 3, C15(8, 24, 8)); rect(x + 1, y + 3, 10, 3, C15(8, 24, 8)); rect(x + 5, y + 5, 2, 3, C15(8, 24, 8)); break;   // a plant
        case 7: rect(x + 1, y + 3, 10, 8, c); rect(x + 2, y + 1, 3, 2, c); rect(x + 7, y + 1, 3, 2, c); rect(x + 3, y + 6, 6, 3, C15(4, 4, 6)); break;   // a stove
        case 14: rect(x, y + 6, 12, 3, c); rect(x, y + 5, 2, 1, c); rect(x + 10, y + 5, 2, 1, c); rect(x + 2, y + 9, 2, 2, C15(4, 4, 6)); rect(x + 8, y + 9, 2, 2, C15(4, 4, 6)); break;   // a skateboard
        case 15: rect(x + 3, y, 6, 12, c); rect(x + 2, y + 2, 8, 9, c); rect(x + 4, y + 3, 4, 3, C15(10, 22, 12)); rect(x + 4, y + 8, 1, 1, C15(4, 8, 18)); rect(x + 7, y + 8, 1, 1, C15(4, 8, 18)); break;   // the toy egg
        case 16: rect(x + 3, y, 6, 7, C15(31, 10, 14)); rect(x + 2, y + 1, 8, 5, C15(31, 10, 14)); rect(x + 4, y + 1, 2, 2, C15(31, 24, 26)); rect(x + 5, y + 7, 1, 5, c); break;   // a balloon
        case 17: rect(x + 5, y, 2, 12, C15(31, 26, 6)); rect(x, y + 4, 12, 2, C15(31, 26, 6)); rect(x + 2, y + 2, 8, 7, C15(31, 26, 6)); rect(x + 3, y + 9, 2, 3, C15(31, 26, 6)); rect(x + 7, y + 9, 2, 3, C15(31, 26, 6)); break;   // a star
        default: rect(x + 5, y + 7, 2, 5, C15(14, 8, 4)); rect(x + 1, y, 10, 4, C15(6, 20, 6)); rect(x + 2, y + 3, 8, 5, C15(8, 24, 8)); break;   // a tree
    }
}
static const u8 TABICON[NTAB] = { 0, 1, 7, 2, 3, 13, 14, 15, 16, 17 };
static void coin(int x, int y) { rect(x + 1, y, 5, 7, C15(31, 25, 4)); rect(x, y + 1, 7, 5, C15(31, 25, 4)); rect(x + 2, y + 1, 3, 5, C15(31, 30, 12)); }
static int catalog_count(void) { return buy_categories ? NTAB : tab_n[cat]; }
static int catalog_pages(void) { return buy_categories ? (NTAB + CATALOG_ROWS - 1) / CATALOG_ROWS : tab_pages(); }
static void catalog_clamp(void) {
    cat = CLAMP(cat, 0, NTAB - 1);
    bcat_sel = CLAMP(bcat_sel, 0, NTAB - 1); bcat_page = bcat_sel / CATALOG_ROWS;
    bsel = CLAMP(bsel, 0, tab_n[cat] > 0 ? tab_n[cat] - 1 : 0); bpage = bsel / CATALOG_ROWS;
}
static void catalog_page(int step) {
    catalog_clamp(); int pages = catalog_pages(), page = buy_categories ? bcat_page : bpage;
    page = (page + pages + step) % pages;
    if (buy_categories) bcat_sel = page * CATALOG_ROWS; else bsel = page * CATALOG_ROWS;
    catalog_clamp(); ui_ver++;
}
static void catalog_category(int category) {
    cat = (category + NTAB) % NTAB; bsel = bpage = 0; buy_categories = 0; ui_ver++;
}
static void catalog_choose(void) {
    catalog_clamp();
    if (buy_categories) { catalog_category(bcat_sel); return; }
    if (!tab_n[cat]) return;
    int id = tab_id[cat][bsel];
    if (funds < shop_pr(&ITEMS[id])) { say("Your wallet says no!"); ui_ver++; return; }
    pick = id; prot = 0; ui_ver++;
}
static void catalog_keys(int down) {
    catalog_clamp();
    if (down & KEY_L) { if (buy_categories) catalog_page(-1); else catalog_category(cat - 1); return; }
    if (down & KEY_R) { if (buy_categories) catalog_page(1); else catalog_category(cat + 1); return; }
    if (down & KEY_LEFT) { catalog_page(-1); return; }
    if (down & KEY_RIGHT) { catalog_page(1); return; }
    int n = catalog_count(), *sel = buy_categories ? &bcat_sel : &bsel;
    if (n && (down & (KEY_UP | KEY_DOWN))) { *sel = (*sel + n + ((down & KEY_UP) ? -1 : 1)) % n; catalog_clamp(); ui_ver++; return; }
    if (down & KEY_A) catalog_choose();
}
static void catalog_touch(int tx, int ty) {
    catalog_clamp();
    if (hit(4, 0, 50, 22, tx, ty)) { if (buy_categories) buy_categories = 0; else set_mode(M_LIVE); ui_ver++; return; }
    if (hit(4, 24, 248, 22, tx, ty)) { buy_categories = 1; bcat_sel = cat; catalog_clamp(); ui_ver++; return; }
    if (hit(4, 170, 60, 22, tx, ty)) { catalog_page(-1); return; }
    if (hit(192, 170, 60, 22, tx, ty)) { catalog_page(1); return; }
    int page = buy_categories ? bcat_page : bpage;
    for (int row = 0; row < CATALOG_ROWS; row++) {
        int q = page * CATALOG_ROWS + row;
        if (q < catalog_count() && hit(4, CATALOG_Y + row * CATALOG_H, 248, CATALOG_H, tx, ty)) {
            if (buy_categories) bcat_sel = q; else bsel = q;
            drag = 1; ui_ver++; return;
        }
    }
}
static void catalog_draw(void) {
    catalog_clamp(); char t[48];
    chip(4, 0, 50, 22, "Back", 0); text_box(58, 0, 87, 22, FS_HEAD, TXT, AL_L, "Furnish");
    sprintf(t, "$%d", funds); text_box(146, 0, 106, 22, FS_NUM, C15(31, 31, 20), AL_R, t);
    chip(4, 24, 248, 22, "", buy_categories);
    text_box(8, 24, 169, 22, FS_HEAD, TXT, AL_L, buy_categories ? "Choose a category" : TABN[cat]);
    text_box(177, 24, 72, 22, FS_SMALL, C15(26, 29, 31), AL_R, buy_categories ? "A: open" : "Categories");
    int page = buy_categories ? bcat_page : bpage, sel = buy_categories ? bcat_sel : bsel;
    for (int row = 0; row < CATALOG_ROWS; row++) {
        int q = page * CATALOG_ROWS + row, y = CATALOG_Y + row * CATALOG_H;
        if (q >= catalog_count()) break;
        int on = q == sel;
        rect(4, y, 248, 23, on ? C15(31, 31, 20) : PANB);
        rect(5, y + 1, 246, 21, on ? C15(1, 13, 13) : PANH);
        if (buy_categories) {
            cat_icon(12, y + 5, TABICON[q], TXT); text_box(31, y, 180, 23, FS_HEAD, TXT, AL_L, TABN[q]);
            sprintf(t, "%d", tab_n[q]); text_box(210, y, 38, 23, FS_NUM, C15(26, 29, 31), AL_R, t);
        } else {
            int id = tab_id[cat][q]; const Item *it = &ITEMS[id]; int price = shop_pr(it), can = funds >= price;
            draw_mini(7, y + 2, 25, 19, id);
            text_box(34, y, 150, 13, FS_HEAD, TXT, AL_L, it->name);
            char age[20]; age_txt(age, it->mask); sprintf(t, "%dx%d  %s", it->fw, it->fl, age);
            text_box(34, y + 12, 150, 11, FS_SMALL, C15(25, 28, 31), AL_L, t);
            sprintf(t, "$%d", price); text_box(184, y, 66, 23, FS_NUM, can ? C15(31, 31, 20) : C15(31, 16, 14), AL_R, t);
        }
    }
    chip(4, 170, 60, 22, "< Page", 0); chip(192, 170, 60, 22, "Page >", 0);
    sprintf(t, "%d / %d   A: choose", page + 1, catalog_pages()); text_box(66, 170, 124, 22, FS_SMALL, TXT, AL_C, t);
    if (msg_t > 0) toast(128, 154, msg);
}
static void draw_ui(void) {
    backdrop();
    if (mode == M_BUY && pick < 0) { catalog_draw(); return; }
    const char *tn[4] = { "Map", "Live", "Buy", "Build" };
    rect(0, 0, 256, 18, C15(2, 4, 12));
    for (int i = 0; i < 4; i++) chip(i * 52 + 1, 1, 50, 15, tn[i], mode == i);
    char t[40];
    if (mode == M_BUY || mode == M_BUILD) { sprintf(t, "Floor %d", ed_lv + 1); chip(210, 1, 45, 15, t, ed_lv > 0); }   // (D36) the storey Buy and Build work on
    rect(0, 172, 160, 20, C15(2, 4, 12)); rect(1, 173, 158, 18, C15(5, 12, 26)); coin(5, 178); sprintf(t, "%d", funds); text_box(16, 173, 68, 18, FS_NUM, C15(31, 31, 20), AL_L, t);   // (D65: money and the clock in the NUMBER font, centred in the bar)
    clk(t, minutes % 1440); text_box(84, 173, 74, 18, FS_NUM, C15(24, 28, 31), AL_R, t);
    if (msg_t > 0) toast(120, 158, msg);
    { const char *cc[7] = { "<", ">", "^", "v", "+", "-", "Rst" }; for (int k = 0; k < 7; k++) { int cx = 164 + (k < 4 ? k * 22 : (k - 4) * 29), cy = k < 4 ? 164 : 178; rect(cx, cy, k < 4 ? 20 : 27, 12, C15(2, 4, 12)); rect(cx + 1, cy + 1, k < 4 ? 18 : 25, 10, C15(8, 16, 28)); text_box(cx, cy, k < 4 ? 20 : 27, 12, FS_BODY, TXT, AL_C, cc[k]); } }
    if (mode == M_BUY) {
        plan(1); const Item *it = &ITEMS[pick];
        rect(160, 20, 94, 140, C15(2, 4, 12)); rect(161, 21, 92, 138, C15(28, 31, 31)); rect(161, 21, 92, 14, C15(8, 18, 31)); text_box(161, 21, 92, 14, FS_HEAD, TXT, AL_L, it->name);
        rect(165, 38, 84, 42, C15(20, 26, 31)); rect(170, 72, 74, 4, C15(14, 20, 27)); draw_mini(167, 40, 80, 36, pick);
        coin(166, 83); sprintf(t, "%d", shop_pr(it)); text_box(176, 80, 46, 12, FS_NUM, C15(8, 12, 22), AL_L, t); if (it->fw * it->fl > 1) { sprintf(t, "%dx%d", prot & 1 ? it->fl : it->fw, prot & 1 ? it->fw : it->fl); text_box(210, 80, 42, 12, FS_SMALL, C15(8, 12, 22), AL_R, t); }
        chip(166, 96, 82, 20, "Place", 1); chip(166, 118, 82, 20, "Turn", 0); chip(166, 140, 82, 18, "Back", 0);
    } else if (mode == M_BUILD) {
        plan(1);
        static char rl[16]; static const char *const RN[4] = { "Auto", "Flat", "Gable", "Hip" }; sprintf(rl, "Roof: %s", RN[roof_st]);
        const char *tl2[6] = { "Floor", "Wall", "Erase", "Move", "Sell", rl };
        for (int i = 0; i < 6; i++) button(164, 22 + i * 14, 88, 13, tl2[i], C15(24, 14, 8), tool == i);
        if (ed_lv) { sprintf(t, "Floor %d of %d", ed_lv + 1, UPN + 1); text_box(162, 106, 92, 12, FS_BODY, TXT, AL_L, t); }
        int n = tool == 0 ? 5 : tool == 1 ? 6 : 0;
        for (int i = 0; i < n; i++) { rect(164 + i * 15, 124, 14, 15, pal == i + 1 ? 0xFFFF : C15(2, 2, 4)); rect(166 + i * 15, 126, 10, 11, tool == 0 ? FLOORC[i] : WALLC[i]); }
        text_box(162, 141, 92, 11, FS_BODY, C15(20, 24, 28), AL_L, tool == 1 ? "Drag along edges" : tool == 3 ? "Drag furniture" : tool == 4 ? "Tap furniture" : tool == 5 ? "Tap to change" : "Drag to paint");
        if (tool == 5) text_box(162, 152, 92, 11, FS_BODY, C15(20, 24, 28), AL_L, "See Options>Roofs"); else if (ed_lv) text_box(162, 152, 92, 11, FS_BODY, C15(20, 24, 28), AL_L, "Stairs: Buy>Special");
    }
}
static int lot_touch(int tx, int ty) {   // a stylus tap on the plan: the cell (or -1)
    if (tx < PX || ty < PY || tx >= PX + GN * 12 || ty >= PY + GN * 12) return -1;
    return ((ty - PY) / 12) * GN + (tx - PX) / 12;
}
static u8 *edge_at(int tx, int ty) {   // the wall slot nearest the stylus
    int c = lot_touch(tx, ty); if (c < 0) return 0; int x = c % GN, y = c / GN, fx = (tx - PX) % 12, fy = (ty - PY) % 12, d[4] = { fy, 11 - fy, fx, 11 - fx }, b = 0;
    for (int k = 1; k < 4; k++) if (d[k] < d[b]) b = k;
    u8 (*hw)[GN] = HWv(LV); u8 (*vw)[GN + 1] = VWv(LV); return b == 0 ? &hw[y][x] : b == 1 ? &hw[y + 1][x] : b == 2 ? &vw[y][x] : &vw[y][x + 1];
}
static int fp_free(int x, int y, int w, int h, int skip) {   // (D35) every cell of a footprint inside the plot, and nothing else on it
    if (x < 0 || y < 0 || x + w > GN || y + h > GN) return 0;
    for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) { int o = obj_at(i, j); if ((o >= 0 && o != skip) || (LV && !uflr[LV - 1][j][i])) return 0; }   // (upstairs: on the floor only)
    return 1;
}
static void place_here(void) {
    // A pad confirmation also finishes any held stylus placement. A later
    // release cannot buy twice or reuse a cleared selection.
    drag = 0;
    if ((unsigned)pick >= NITEM) { pick = -1; return; }
    const Item *it = &ITEMS[pick];
    if (pick == 48) { pick = -1; say("Use Home > Adoption Center."); return; }
    int w = prot & 1 ? it->fl : it->fw, h = prot & 1 ? it->fw : it->fl;
    if (pcx + w > GN || pcy + h > GN) { say("Not enough room"); return; }
    if (LV) for (int j = pcy; j < pcy + h; j++) for (int i = pcx; i < pcx + w; i++) if (!uflr[LV - 1][j][i]) { say("Build a floor there first"); return; }
    if (pick == ID_STAIRS && LV >= UPN) { say("No storey above the top one"); return; }   // (the PS1's words)
    if (!fp_free(pcx, pcy, w, h, -1)) { say("Something is there"); return; }
    if (nobj >= 400) { say("Lot is full"); return; }
    if (funds < shop_pr(it)) { say("Your wallet says no!"); pick = -1; return; }
    funds -= shop_pr(it); objs[nobj].x = (u8)pcx; objs[nobj].y = (u8)pcy; objs[nobj].c = (u8)(pick >> 2); objs[nobj].i = (u8)(pick & 3); objs[nobj].rot = (u8)(prot | LV << 2); nobj++; occ_ok = 0; say("Bought! Nice choice"); ui_ver++; life_ev(ctl, WN_BUY, 0);
    if (pick == ID_STAIRS) { uflr[LV][pcy][pcx] = 0; say("Stairs: build a floor above, behind them"); }   // the cell over the flight becomes its stairwell
}
static int floor_ok(int L, int x, int y) {   // (D36) an upper floor needs something under it, or a floor beside it on its own storey (the PS1's rule); a stairwell stays open
    if (!L) return 1; if (stairs_below(L, x, y) >= 0) return 0; if (L == 1 || FLv(L - 1)[y][x]) return 1;
    u8 (*fl)[GN] = FLv(L); return (x > 0 && fl[y][x - 1]) || (x < GN - 1 && fl[y][x + 1]) || (y > 0 && fl[y - 1][x]) || (y < GN - 1 && fl[y + 1][x]);
}
static void build_apply(int c) {   // paint or erase one cell (of the storey being worked on)
    int x = c % GN, y = c / GN; pcx = x; pcy = y; u8 (*fl)[GN] = FLv(LV); u8 (*hw)[GN] = HWv(LV); u8 (*vw)[GN + 1] = VWv(LV);
    if (tool == 0 && fl[y][x] != pal && floor_ok(LV, x, y)) { fl[y][x] = (u8)pal; ui_ver++; }
    else if (tool == 2) { if (LV && obj_at(x, y) >= 0) return; if (LV) fl[y][x] = 0; else flr[y][x] = 0; hw[y][x] = 0; hw[y + 1][x] = 0; vw[y][x] = 0; vw[y][x + 1] = 0; ui_ver++; }   // (upstairs the floor itself goes: open air)
}
static void ui_down(int tx, int ty) {
    last_tx = tx; last_ty = ty; drag = 0;
    if (mode == M_BUY && pick < 0) { catalog_touch(tx, ty); return; }
    for (int i = 0; i < 4; i++) if (hit(i * 52, 0, 50, 16, tx, ty)) { set_mode(i); pick = -1; return; }
    if (hit(210, 0, 46, 16, tx, ty)) { ed_lv = (ed_lv + 1) % (UPN + 1); LV = ed_lv; ui_ver++; return; }
    if (mode == M_BUY) {
        int c = lot_touch(tx, ty);
        if (c >= 0) { pcx = c % GN; pcy = c / GN; drag = 2; return; }
        if (hit(166, 96, 82, 20, tx, ty)) place_here();
        if (hit(166, 118, 82, 20, tx, ty)) prot = (prot + 1) & 3;
        if (hit(166, 140, 82, 18, tx, ty)) pick = -1;
    } else if (mode == M_BUILD) {
        for (int i = 0; i < 6; i++) if (hit(164, 22 + i * 14, 88, 13, tx, ty)) { tool = i; if (pal < 1) pal = 1; if (tool == 1 && pal > 6) pal = 6; if (i == 5) roof_st = roof_st<2 ? 2 : (roof_st+1)%4; ui_ver++; }
        int n = tool == 0 ? 5 : tool == 1 ? 6 : 0;
        for (int i = 0; i < n; i++) if (hit(164 + i * 15, 124, 14, 15, tx, ty)) pal = i + 1;
        int c = lot_touch(tx, ty);
        if (c >= 0) { int x = c % GN, y = c / GN; pcx = x; pcy = y;
            if (tool == 0 || tool == 2) { drag = 3; build_apply(c); }
            else if (tool == 1) { u8 *e = edge_at(tx, ty); if (e) { wall_val = *e ? 0 : pal; *e = (u8)wall_val; drag = 4; ui_ver++; } }
            else if (tool == 3) { int o = obj_at(x, y); if (o >= 0) { if (OBJ_ID(&objs[o]) == ID_STAIRS) say("Stairs stay put"); else { drag = 5; move_obj = o; } } }   // (the PS1 cannot pick stairs up either)
            else if (tool == 4) { int o = obj_at(x, y); if (o >= 0) { int sx = objs[o].x, sy = objs[o].y, st = OBJ_ID(&objs[o]) == ID_STAIRS; funds += IT_OF(&objs[o])->price / 2; obj_delete(o); say("Sold! Cha-ching!"); ui_ver++;
                if (st && LV < UPN) { u8 (*up)[GN] = FLv(LV + 1); int f = sx > 0 ? up[sy][sx - 1] : 0; if (!f && sx < GN - 1) f = up[sy][sx + 1]; if (!f && sy > 0) f = up[sy - 1][sx]; if (!f && sy < GN - 1) f = up[sy + 1][sx]; up[sy][sx] = (u8)f; } } } }   // (selling stairs closes their stairwell, if there is floor round it)
    }
}
static void ui_hold(int tx, int ty) {
    last_tx = tx; last_ty = ty;
    if (drag == 2) { int c = lot_touch(tx, ty); if (c >= 0 && (c % GN != pcx || c / GN != pcy)) { pcx = c % GN; pcy = c / GN; } }
    else if (drag == 3) { int c = lot_touch(tx, ty); if (c >= 0) build_apply(c); }
    else if (drag == 4) { u8 *e = edge_at(tx, ty); if (e && *e != wall_val) { *e = (u8)wall_val; ui_ver++; } }
    else if (drag == 5) { int c = lot_touch(tx, ty), w, h; if (c >= 0 && move_obj >= 0) { obj_fp(&objs[move_obj], &w, &h); if ((c % GN != objs[move_obj].x || c / GN != objs[move_obj].y) && fp_free(c % GN, c / GN, w, h, move_obj)) { obj_cancel_use(move_obj); objs[move_obj].x = (u8)(c % GN); objs[move_obj].y = (u8)(c / GN); occ_ok = 0; pcx = c % GN; pcy = c / GN; ui_ver++; } } }
}
static void ui_up(void) {
    if (drag == 1 && mode == M_BUY && pick < 0) {   // select only on release in the same visible row
        int row = (buy_categories ? bcat_sel : bsel) % CATALOG_ROWS;
        if (hit(4, CATALOG_Y + row * CATALOG_H, 248, CATALOG_H, last_tx, last_ty)) catalog_choose();
    }
    else if (drag == 2 && mode == M_BUY && pick >= 0 && lot_touch(last_tx, last_ty) >= 0) place_here();
    drag = 0; move_obj = -1;
}
static int ob_base = -40;   // (D41) the height an item stands on (y up is negative)
static int ob_x, ob_z, ob_sx = 68, ob_sz = 68, ob_w = 80, ob_l = 80, ob_rot, ob_hs = 100, lod_force;   // the item being drawn: its corner, its scale across and along (a 10th of a unit), its footprint (80 a cell), its turn
static int lod_ex, lod_ez; static s32 lod_r2 = 0x7FFFFFFF;   // (D38) the eye's place on the ground and how far from it things keep their detail
static int lod_far(void) { int dx = (ob_x - lod_ex) >> 2, dz = (ob_z - lod_ez) >> 2; return dx * dx + dz * dz > lod_r2; }   // (was: far from the point looked at, so the things nearest the eye, at the foot of the screen, were the ones drawn as blocks)
static const u8 HSC[28] = { 140, 140, 140, 140, 200, 200, 200, 200, 200, 200, 180, 200, 200, 100, 170, 200, 150, 200, 170, 200, 150, 100, 200, 150, 100, 200, 90, 100 };
static int ob_tx_ok;   // (D52) 1 while a bought thing is drawn: its parts take the PS1's patterns by their colour
static int item_tx(u16 c) {   // (D52) wood grain on brown, lawn on green, carpet on bright colours, plaster on grey; white and the very dark stay plain
    int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31, mx = MAX(r, MAX(g, b)), mn = MIN(r, MIN(g, b)), sat = mx - mn;
    if (mx < 8) return -1; if (sat < 4) return mn >= 24 ? -1 : TX_STUCCO;
    if (g > r + 3 && g > b + 3) return TX_GRASS;
    if (r >= g && g >= b && r - b >= 6 && mx <= 23) return TX_WOOD_DECK;
    return TX_SOIL; }
// Collect floor contacts while the full model is emitted. The resulting
// shadow takes one quad, follows rotations and excludes raised overhangs.
static int shadow_collect,shadow_x0,shadow_z0,shadow_x1,shadow_z1;
ITCM_CODE static void ob2(int lx0, int lz0, int lx1, int lz1, int h0, int h1, u16 c, u16 top) {   // a part in cell units (0..80 a cell, front = +z), heights in tenths of a quarter-tile; sides c, top
    if (pv_cap) { if (npv < PVMAX && h1 > 0) { PBox *b = &pv[npv++]; b->x0 = (s16)lx0; b->z0 = (s16)lz0; b->x1 = (s16)lx1; b->z1 = (s16)lz1; b->h0 = (s16)(h0 * ob_hs / 100); b->h1 = (s16)(h1 * ob_hs / 100); b->c = c; b->t = top; } return; }   // (the shop's picture)
    int ax, az, bx2, bz;
    switch (ob_rot & 3) { case 1: ax = lz0; az = ob_w - lx0; bx2 = lz1; bz = ob_w - lx1; break; case 2: ax = ob_w - lx0; az = ob_l - lz0; bx2 = ob_w - lx1; bz = ob_l - lz1; break; case 3: ax = ob_l - lz0; az = lx0; bx2 = ob_l - lz1; bz = lx1; break; default: ax = lx0; az = lz0; bx2 = lx1; bz = lz1; }
    int X0 = ob_x + (ax < bx2 ? ax : bx2) * ob_sx / 10, X1 = ob_x + (ax < bx2 ? bx2 : ax) * ob_sx / 10, Z0 = ob_z + (az < bz ? az : bz) * ob_sz / 10, Z1 = ob_z + (az < bz ? bz : az) * ob_sz / 10;
    if(shadow_collect&&h0==0){
        shadow_x0=MIN(shadow_x0,X0);shadow_z0=MIN(shadow_z0,Z0);
        shadow_x1=MAX(shadow_x1,X1);shadow_z1=MAX(shadow_z1,Z1);
    }
    int hq = T / 4; tx_want = ob_tx_ok ? item_tx(c) : -1; block(X0, Z0, X1, Z1, ob_base - h0 * hq / 10 * ob_hs / 100, ob_base - h1 * hq / 10 * ob_hs / 100, c, top); tx_want = -1;
}
static void ob(int lx0, int lz0, int lx1, int lz1, int h0, int h1, u16 c) { ob2(lx0, lz0, lx1, lz1, h0, h1, c, shade(c, 10)); }
#define LC(r, g, b) C15(r, g, b)
static int fm_need(int k);
static void farm_extras(int ch, int x, int y, int base) {   // (D38) the PS1's farm_extras: what grows in a crop bed (its crop by where the bed is), the hens about a coop
    int lod = ch >> 8; ch &= 0xFF;
    if (ch == 0xDB) { int k = ((x >> 1) + (y >> 1)) & 3, n = fm_n[k]; if (!n) return;
        int need = fm_need(k), g = fm_g[k], ready = g >= need, h = ready ? 32 : 8 + 20 * g / need, cnt = (n + 3) / 4 + 1, dry = fm_dry[k] > 0 && !ready; if (cnt > 4) cnt = 4;
        u16 st = dry ? C15(19, 16, 6) : C15(5, 21, 6);
        if (lod) { static const u16 RC[4] = { C15(31, 26, 10), C15(30, 26, 7), C15(29, 5, 5), C15(30, 16, 4) }; ob(14, 14, 66, 66, base, base + (k == 3 ? 10 : h * 3 / 4), ready ? RC[k] : k == 0 && !dry ? C15(27, 22, 7) : st); return; }   // (far off: one block of the crop)
        for (int i = 0; i < cnt; i++) { int cx = (i & 1) ? 57 : 23, cz = (i & 2) ? 57 : 23;
            switch (k) {
            case 0: ob(cx - 12, cz - 3, cx + 12, cz + 3, base, base + h, dry ? C15(22, 18, 6) : C15(27, 22, 7)); if (ready) ob(cx - 13, cz - 4, cx + 13, cz + 4, base + h, base + h + 5, C15(31, 26, 10)); break;   // wheat: a row of stalks, golden ears when ripe
            case 1: ob(cx - 4, cz - 4, cx + 4, cz + 4, base, base + h + 8, st); if (ready) ob(cx + 4, cz - 3, cx + 10, cz + 3, base + h - 4, base + h + 6, C15(30, 26, 7)); break;   // corn: a stalk, a cob when ripe
            case 2: ob(cx - 11, cz - 11, cx + 11, cz + 11, base, base + h * 3 / 4, st); if (ready) { ob(cx - 9, cz + 8, cx - 3, cz + 13, base + h / 3, base + h / 3 + 5, C15(29, 5, 5)); ob(cx + 3, cz + 8, cx + 9, cz + 13, base + h / 2, base + h / 2 + 5, C15(29, 5, 5)); } break;   // tomatoes: a bush, red fruit
            default: ob(cx - 13, cz - 13, cx + 13, cz + 13, base, base + 4, st); if (ready) ob(cx - 9, cz - 9, cx + 9, cz + 9, base + 4, base + 4 + h / 2, C15(30, 16, 4)); else if (h > 16) ob(cx - 3, cz - 3, cx + 3, cz + 3, base + 4, base + 8, C15(15, 21, 7)); break;   // pumpkins
            } }
        if ((fm_pest >> k) & 1) for (int i = 0; i < 3; i++) ob(10 + i * 25, 30 + i * 8, 16 + i * 25, 36 + i * 8, base, base + 3, C15(5, 4, 4));   // pests
    } else if (!lod) { int ci = (y >> 1) & 1, nh = (fm_hens - ci + 1) / 2, t = (int)vbl_n; if (nh > 3) nh = 3;   // (two coops share the hens, as on the PS1)
        for (int i = 0; i < nh; i++) { int ph = (t * 3 + i * 97 + ci * 40) & 255, hx = 16 + i * 24 + (sinLerp((s16)(ph << 7)) >> 10), hz = 76 + ((i * 13) & 7), pk = ((t / 10 + i * 3) & 7) == 0 ? 2 : 0;
            ob(hx - 4, hz - 6, hx + 4, hz + 3, 0, 8 - pk, C15(30, 30, 29)); ob(hx - 2, hz + 2, hx + 2, hz + 6, 6 - pk, 10 - pk, C15(28, 6, 5)); } }
}
static u8 ID2CH[NITEM]; static void ramp3d(int x, int y, int ch, int r, int base);   // (D45)
static int paved_lift(int cx,int cy){
    if (cx >= 0 && cy >= 0 && cx < GN && cy < GN)
        return ds_plot_ground_lift(&flr[0][0], GN, cx, cy, o_chk);
    int lx = ((cx % SLC) + SLC) % SLC, ly = ((cy % SLC) + SLC) % SLC;
    int sx = fdiv(cx, SLC), sy = fdiv(cy, SLC);
    if (t7() && sx >= -1 && sx <= 1 && sy >= -1 && sy <= 1)
        return ds_street_ground_lift(lx, ly, st_s(sx, sy), st_e(sx, sy),
                                     st_c(sx, sy), 1);
    return ds_street_ground_lift(lx, ly, 1, 1, 3, 0);
}
static int actor_lift(int sx,int sy,int level){
    if(level>0)return 40;
    if(ds_relief_active())return ds_walk_grade(sx,sy);
    return paved_lift(fdiv(sx+8,16),fdiv(sy+8,16));
}
static int ground_lift(int cx,int cy,int level){
    return actor_lift(cx*16,cy*16,level);
}
static void obj3d_in(int x, int y, const Item *it, int rot, int ghost) {   // every item is a little model built from several boxes (coordinates 0..80 across the cell, heights in tenths of a quarter-tile)
    (void)ghost; tx_want = -1; int id = (int)(it - ITEMS); u16 c = it->col, d = shade(c, 6), l = shade(c, 10), wd = LC(16, 10, 5), dk = LC(3, 3, 4);
    { int ww = rot & 1 ? it->fl : it->fw, wl = rot & 1 ? it->fw : it->fl; ob_w = it->fw * 80; ob_l = it->fl * 80; ob_sx = (ww * 2 * T - T / 3) * 10 / (ww * 80); ob_sz = (wl * 2 * T - T / 3) * 10 / (wl * 80); }   // (a two-cell thing stretches to fill both)
    ob_x = tl(x * 2) + T / 6; ob_z = tl(y * 2) + T / 6; ob_rot = rot; ob_hs = id >= 0 && id < 28 ? HSC[id] : 100; ob_base = -ground_lift(x, y, gy_off ? 1 : 0);
    if (!pv_cap && id >= 0) { int rc = ID2CH[id]; if ((rc == '1' || rc == '5' || rc == '9') && !gy_off) { if (dpass == 2 && !ghost) return; ramp3d(x, y, rc, rot & 3, ob_base); return; } }   // (D45) a ramp: the PS1's curve (ds_games.c)
    if (it->nbox) {   // (D35) a PS1 model: its own boxes, converted by tools/dsbuild/mk_dsitems.py (PS1 units: 10 across, 7 up)
        int fch = id == PS1ID[0xDB] - 1 ? 0xDB : id == PS1ID[0xDC] - 1 ? 0xDC : 0, nb = fch == 0xDB ? 1 : it->nbox;   // (D38: a crop bed is its soil and what the farm has growing; a coop has its hens)
        if (dpass == 2 && !pv_cap && !ghost) { if (fch == 0xDC && o_det && !lod_force && !(mode == M_LIVE && lod_far())) farm_extras(fch, x, y, IBOX[it->box0].z1 * 7); return; }   // (D39: the moving pass draws only the hens)
        if (!pv_cap && (!o_det || lod_force || (mode == M_LIVE && lod_far()))) {   // far off: keep gameplay-critical stair silhouette, simplify the rest
            if (id == ID_STAIRS) {
                /* A floor-height solid box looked like a vertical wall
                 * instead of a staircase in Simple or distant views.
                 * Four paired risers preserve the full stair landing
                 * height and its true rotation for half the detail cost. */
                for (int k = 0; k < nb; k += 2) {
                    const IBx *a = &IBOX[it->box0 + k];
                    const IBx *b = &IBOX[it->box0 + (k + 1 < nb ? k + 1 : k)];
                    int x0 = MIN(a->a0, b->a0), x1 = MAX(a->a1, b->a1);
                    int z0 = MIN(a->b0, b->b0), z1 = MAX(a->b1, b->b1);
                    int h = MAX(a->z1, b->z1) * 7;
                    ob2(x0 * 10, z0 * 10, x1 * 10, z1 * 10, 0, h, b->side, b->top);
                }
                return;
            }
            if (fch == 0xDB) { const IBx *b = &IBOX[it->box0]; ob(0, 0, 80, 80, 0, b->z1 * 7, b->side); farm_extras(fch | 0x100, x, y, b->z1 * 7); return; }
            int ch=ID2CH[id];
            if(ch=='S'||ch==0xEB||ch==0xEC||ch==0xED||ch==0xF6){
                int a0=80,b0=80,a1=0,b1=0;
                for(int k=0;k<nb;k++){
                    const IBx *part=&IBOX[it->box0+k];
                    a0=MIN(a0,part->a0);b0=MIN(b0,part->b0);
                    a1=MAX(a1,part->a1);b1=MAX(b1,part->b1);
                }
                const IBx *head=&IBOX[it->box0];int width=(a1-a0)*10;
                ob(a0*10,b0*10,a1*10,b1*10,0,20,head->side);
                ob(a0*10+7,b0*10+9,a1*10-7,b1*10-7,20,35,c);
                ob(a0*10,b0*10,a1*10,b0*10+9,0,head->z1*7,head->top);
                ob(a0*10+width/5,b0*10+12,a1*10-width/5,b0*10+26,35,41,C15(30,29,25));
                return;
            }
            for(int k=0;k<MIN(nb,3);k++){
                const IBx *part=&IBOX[LOD_BOX0[id]+k];
                ob2(part->a0*10,part->b0*10,part->a1*10,part->b1*10,
                    part->z0*7,part->z1*7,part->side,part->top);
            }
            return;
        }
        shadow_collect=o_shd&&!pv_cap&&!ghost&&it->kind!=1;
        for (int k = 0; k < nb; k++) { const IBx *b = &IBOX[it->box0 + k]; ob2(b->a0 * 10, b->b0 * 10, b->a1 * 10, b->b1 * 10, b->z0 * 7, b->z1 * 7, b->side, b->top); }
        if (fch && !pv_cap && !(fch == 0xDC && dpass == 1)) farm_extras(fch, x, y, IBOX[it->box0].z1 * 7);
        return; }
    if (!pv_cap && (!o_det || lod_force || (mode == M_LIVE && lod_far()))) {
        switch(id){
        case 0: case 1: case 2: // seat and back
            ob(4,12,76,22,0,id==0?62:48,c);
            ob(7,22,73,74,id==0?20:0,id==0?26:24,l);
            if(id==0)ob(10,64,70,70,0,20,d);
            break;
        case 3: case 4: case 5: case 6: { // table or bench on two end supports
            int low=id==3?20:id==4?28:id==5?26:12;
            ob(8,24,16,58,0,low,d);ob(64,24,72,58,0,low,d);
            ob(4,18,76,64,low,low+6,c);break;
        }
        case 8: case 9:
            ob(6,18,74,60,0,18,wd);
            ob2(11,21,69,32,18,50,dk,dk);
            ob(14,32,66,34,22,46,LC(8,16,24));break;
        case 12: case 25:
            ob(28,28,52,52,0,4,d);ob(37,37,43,43,4,id==12?36:72,d);
            ob(22,22,58,58,id==12?36:72,id==12?57:80,LC(31,28,17));break;
        case 16:
            ob(0,0,80,8,0,40,wd);ob(2,8,78,78,0,20,c);
            ob(9,8,71,26,20,26,LC(31,30,28));break;
        default:
            if(it->kind==1)ob(0,0,80,80,0,3,c);
            else ob(8,8,72,72,0,it->h*10+6,c);
        }
        return;
    }
    if (it->kind == 1) { ob(0, 0, 80, 80, 0, 2, d); ob(6, 6, 74, 74, 0, 4, c); ob(14, 14, 66, 66, 0, 5, l); return; }   // rug: border and centre
    shadow_collect=o_shd&&!pv_cap&&!ghost;
    switch (id) {
    case 0: for (int k = 0; k < 4; k++) ob(k % 2 ? 62 : 8, k / 2 ? 62 : 8, k % 2 ? 72 : 18, k / 2 ? 72 : 18, 0, 20, d); ob(6, 6, 74, 74, 20, 26, c); ob(6, 6, 74, 18, 26, 62, l); break;   // chair
    case 1: ob(0, 0, 80, 80, 0, 12, d); ob(8, 20, 72, 80, 12, 24, l); ob(0, 0, 80, 20, 12, 50, c); ob(0, 20, 12, 80, 12, 36, c); ob(68, 20, 80, 80, 12, 36, c); ob(24, 6, 56, 22, 24, 40, LC(28, 22, 8)); break;   // armchair with a cushion
    case 2: ob(0, 4, 80, 80, 0, 12, d); ob(4, 4, 76, 24, 12, 48, c); ob(4, 24, 40, 76, 12, 26, l); ob(40, 24, 76, 76, 12, 26, l); ob(0, 24, 10, 80, 12, 38, c); ob(70, 24, 80, 80, 12, 38, c); ob(8, 26, 24, 42, 26, 40, LC(28, 22, 8)); ob(56, 26, 72, 42, 26, 40, LC(10, 20, 26)); break;   // sofa with two pillows
    case 3: ob(0, 20, 80, 60, 20, 26, wd); ob(2, 22, 10, 30, 0, 20, d); ob(70, 22, 78, 30, 0, 20, d); ob(2, 50, 10, 58, 0, 20, d); ob(70, 50, 78, 58, 0, 20, d); break;   // bench
    case 4: ob(0, 0, 80, 80, 28, 34, c); for (int k = 0; k < 4; k++) ob(k % 2 ? 66 : 6, k / 2 ? 66 : 6, k % 2 ? 74 : 14, k / 2 ? 74 : 14, 0, 28, d); ob(30, 30, 50, 50, 34, 38, LC(30, 30, 29)); ob(34, 34, 46, 46, 38, 40, LC(31, 22, 8)); break;   // dining table with a plate
    case 5: ob(0, 8, 80, 72, 26, 32, c); ob(0, 8, 18, 72, 0, 26, d); ob(62, 8, 80, 72, 0, 26, d); ob(2, 10, 16, 40, 10, 18, dk); ob(46, 14, 66, 30, 32, 34, LC(28, 28, 22)); break;   // desk with drawers and paper
    case 6: ob(6, 14, 74, 66, 12, 17, c); for (int k = 0; k < 4; k++) ob(k % 2 ? 62 : 8, k / 2 ? 56 : 18, k % 2 ? 72 : 18, k / 2 ? 64 : 26, 0, 12, d); ob(30, 30, 50, 46, 17, 24, LC(8, 22, 10)); break;   // coffee table and a plant bowl
    case 7: ob(0, 0, 80, 80, 0, 28, d); ob(0, 0, 80, 80, 28, 33, l); ob(8, 80, 36, 82, 6, 24, c); ob(44, 80, 72, 82, 6, 24, c); ob(16, 4, 28, 16, 33, 40, LC(20, 20, 22)); break;   // kitchen counter
    case 8: ob(4, 30, 76, 54, 0, 14, wd); ob(8, 30, 72, 52, 14, 50, dk); ob(10, 52, 70, 54, 16, 48, LC(8, 16, 24)); ob(24, 54, 56, 56, 6, 10, LC(10, 10, 12)); break;   // tv on a stand
    case 9: ob(6, 10, 20, 65, 0, 20, d); ob(62, 10, 72, 65, 0, 20, d); ob(4, 6, 76, 70, 20, 24, c); ob(20, 6, 60, 12, 24, 52, dk); ob(22, 12, 58, 14, 26, 50, LC(6, 16, 28)); ob(16, 42, 64, 62, 24, 27, LC(14, 14, 16)); break;   // computer: desk, monitor, keyboard
    case 10: ob(4, 14, 76, 66, 0, 22, c); ob(10, 66, 36, 68, 4, 20, LC(10, 10, 12)); ob(44, 66, 70, 68, 4, 20, LC(10, 10, 12)); ob(14, 68, 32, 70, 8, 16, LC(16, 20, 28)); ob(50, 68, 66, 70, 8, 16, LC(16, 20, 28)); ob(8, 14, 72, 22, 22, 25, l); break;   // stereo with two speakers
    case 11: ob(8, 8, 72, 72, 0, 70, c); ob(8, 72, 72, 74, 0, 28, shade(c, 7)); ob(8, 72, 72, 74, 30, 66, shade(c, 8)); ob(60, 74, 64, 76, 34, 56, dk); ob(60, 74, 64, 76, 8, 24, dk); ob(8, 8, 72, 72, 70, 72, l); break;   // fridge with two doors and handles
    case 12: ob(24, 24, 56, 56, 0, 3, d); ob(36, 36, 44, 44, 3, 36, LC(18, 16, 8)); ob(16, 16, 64, 64, 36, 56, c); ob(22, 22, 58, 58, 56, 58, LC(31, 31, 24)); break;   // lamp
    case 14: ob(24, 24, 56, 56, 0, 16, LC(16, 9, 5)); ob(18, 18, 62, 62, 16, 36, c); ob(26, 26, 54, 54, 36, 48, l); ob(34, 34, 46, 46, 48, 54, shade(c, 12)); break;   // plant
    case 15: ob(10, 10, 70, 70, 0, 14, LC(20, 20, 19)); ob(14, 14, 66, 66, 14, 18, LC(24, 24, 22)); ob(28, 28, 52, 52, 18, 46, c); ob(24, 28, 28, 36, 30, 40, c); ob(52, 28, 56, 36, 30, 40, c); ob(30, 30, 50, 50, 46, 58, l); break;   // statue on a pedestal
    case 16: ob(0, 0, 80, 80, 0, 10, wd); ob(2, 14, 78, 78, 10, 20, c); ob(8, 6, 72, 30, 20, 26, LC(31, 31, 31)); ob(0, 0, 80, 6, 0, 40, wd); break;   // bed with headboard and pillow
    case 17: ob(0, 4, 80, 76, 0, 22, c); ob(8, 12, 72, 68, 22, 24, LC(8, 20, 30)); ob(34, 0, 46, 6, 22, 34, LC(20, 20, 22)); break;   // bathtub with water
    case 18: ob(26, 34, 54, 76, 0, 14, c); ob(24, 32, 56, 78, 14, 17, l); ob(26, 6, 54, 30, 0, 32, c); ob(30, 8, 50, 12, 32, 36, LC(20, 20, 22)); break;   // toilet
    case 20: ob(4, 4, 76, 76, 3, 8, wd); ob(8, 8, 72, 72, 8, 12, LC(28, 28, 31)); ob(4, 4, 76, 10, 8, 34, c); ob(4, 70, 76, 76, 8, 34, c); ob(4, 4, 10, 76, 8, 34, c); ob(70, 4, 76, 76, 8, 34, c); ob(4, 4, 12, 12, 0, 40, d); ob(68, 4, 76, 12, 0, 40, d); ob(4, 68, 12, 76, 0, 40, d); ob(68, 68, 76, 76, 0, 40, d); break;   // a crib
    case 21: ob(10, 20, 70, 70, 0, 14, c); ob(8, 18, 72, 72, 14, 17, l); ob(20, 30, 34, 44, 17, 27, LC(31, 8, 8)); ob(40, 40, 54, 54, 17, 25, LC(8, 16, 31)); ob(44, 24, 58, 38, 17, 22, LC(8, 26, 8)); break;   // a toy box with blocks
    case 22: case 40: { // exposed shelves, with spines in front of the back panel
        int rows=id==22?3:4, height=rows*16+4;
        ob(8,40,72,45,0,height,wd);
        ob(6,40,10,76,0,height,wd);ob(70,40,74,76,0,height,wd);
        for(int row=0;row<rows;row++){
            int sill=row*16;
            ob(10,44,70,76,sill,sill+3,wd);
            for(int k=0;k<3;k++)ob(12+k*17,49,24+k*17,72,sill+3,sill+14-(row+k)%3,
                k==0?LC(23,10,8):k==1?LC(10,16,22):LC(16,21,12));
        }
        ob(6,40,74,76,height-3,height,wd);break;
    }
    case 23: ob(12, 10, 68, 18, 0, 3, wd); ob(12, 62, 68, 70, 0, 3, wd); ob(18, 20, 62, 60, 8, 14, c); ob(18, 56, 62, 66, 14, 44, c); ob(14, 20, 22, 60, 14, 26, d); ob(58, 20, 66, 60, 14, 26, d); break;   // a rocking chair
    case 24: for (int k = 0; k < 4; k++) ob(k * 24, 34, k * 24 + 8, 46, 0, 26, c); ob(0, 36, 80, 44, 8, 12, d); ob(0, 36, 80, 44, 17, 21, d); break;   // a picket fence along the cell: posts and two rails (turn it to run the other way)
    case 25: ob(34, 34, 46, 46, 0, 4, d); ob(38, 38, 42, 42, 4, 72, c); ob(30, 30, 50, 50, 72, 80, LC(31, 28, 14)); break;   // a lamp post
    case 26: ob(0, 20, 80, 60, 0, 22, c); ob(4, 24, 76, 56, 22, 26, l); break;   // a hedge
    case 27: ob(0, 0, 80, 80, 0, 2, LC(8, 18, 6)); for (int k = 0; k < 5; k++) ob(8 + (k % 3) * 24, 8 + (k / 3) * 36 + (k & 1) * 6, 20 + (k % 3) * 24, 20 + (k / 3) * 36 + (k & 1) * 6, 2, 8, k & 1 ? c : LC(31, 28, 8)); break;   // a flower bed
    case 19: ob(32, 24, 48, 48, 0, 20, d); ob(10, 14, 70, 56, 20, 26, c); ob(18, 20, 62, 50, 26, 27, LC(8, 20, 30)); ob(36, 8, 44, 16, 26, 38, LC(20, 20, 22)); break;   // sink on a pedestal
    case 28: ob(4, 8, 76, 76, 0, 28, c); ob(8, 12, 72, 70, 28, 30, dk); ob(14, 16, 30, 32, 30, 33, LC(12, 12, 12)); ob(46, 16, 62, 32, 30, 33, LC(12, 12, 12)); ob(14, 44, 30, 60, 30, 33, LC(12, 12, 12)); ob(46, 44, 62, 60, 30, 33, LC(12, 12, 12)); ob(10, 76, 70, 79, 16, 24, LC(28, 8, 8)); break;   // stove
    case 29: ob(10, 20, 70, 66, 0, 14, c); ob(14, 64, 50, 67, 2, 12, dk); ob(54, 64, 66, 67, 4, 10, LC(8, 26, 8)); break;   // microwave
    case 30: ob(0, 8, 80, 72, 0, 28, c); ob(14, 20, 54, 60, 28, 30, LC(16, 20, 28)); ob(58, 18, 64, 26, 30, 44, LC(20, 20, 22)); ob(58, 18, 74, 24, 44, 46, LC(20, 20, 22)); break;   // kitchen sink
    case 31: ob(0, 20, 80, 56, 0, 30, wd); ob(0, 18, 80, 58, 30, 34, LC(22, 14, 8)); ob(8, 64, 22, 76, 0, 18, dk); ob(8, 64, 22, 76, 18, 22, c); ob(54, 64, 68, 76, 0, 18, dk); ob(54, 64, 68, 76, 18, 22, c); break;   // bar with stools
    case 32: ob(4, 4, 76, 76, 0, 4, c); ob(4, 4, 8, 76, 4, 64, LC(22, 28, 31)); ob(4, 72, 76, 76, 4, 64, LC(22, 28, 31)); ob(4, 4, 76, 8, 4, 64, LC(22, 28, 31)); ob(58, 8, 72, 20, 56, 62, LC(20, 20, 22)); ob(64, 8, 66, 12, 20, 56, LC(20, 20, 22)); break;   // shower cabin
    case 33: ob(14, 34, 66, 42, 0, 8, wd); ob(16, 36, 64, 40, 8, 56, c); ob(14, 34, 66, 36, 56, 60, wd); break;   // standing mirror
    case 34: ob(0, 0, 80, 80, 0, 26, wd); ob(8, 8, 72, 72, 26, 28, LC(10, 22, 30)); ob(0, 0, 80, 6, 26, 32, wd); ob(0, 74, 80, 80, 26, 32, wd); break;   // hot tub
    case 35: ob(10, 30, 70, 50, 0, 4, wd); ob(12, 36, 16, 44, 4, 50, wd); ob(64, 36, 68, 44, 4, 50, wd); ob(12, 38, 68, 42, 44, 48, wd); ob(20, 34, 60, 46, 20, 44, c); break;   // towel rack
    case 36: ob(0, 16, 80, 64, 0, 22, dk); ob(0, 8, 80, 30, 22, 42, dk); ob(6, 52, 74, 66, 22, 25, LC(31, 31, 31)); ob(10, 56, 70, 64, 25, 26, LC(2, 2, 2)); ob(26, 68, 54, 80, 0, 16, LC(8, 6, 6)); break;   // piano and stool
    case 37: ob(0, 10, 80, 70, 0, 20, wd); ob(4, 14, 76, 66, 20, 24, c); ob(40, 36, 46, 42, 24, 28, LC(31, 31, 31)); ob(24, 32, 30, 38, 24, 28, LC(28, 6, 6)); ob(52, 44, 58, 50, 24, 28, LC(28, 24, 4)); break;   // pool table
    case 38: ob(14, 14, 66, 66, 0, 70, c); ob(14, 14, 66, 30, 70, 82, c); ob(18, 58, 62, 66, 36, 60, LC(4, 16, 26)); ob(18, 52, 62, 66, 26, 32, dk); ob(26, 54, 32, 60, 32, 38, LC(28, 6, 6)); break;   // arcade cabinet
    case 39: ob(8, 30, 72, 52, 0, 6, wd); ob(14, 26, 66, 34, 6, 36, dk); ob(18, 28, 62, 33, 10, 32, LC(8, 18, 28)); ob(28, 40, 52, 56, 6, 10, LC(14, 14, 16)); break;   // a console and a screen

    case 41: ob(36, 36, 44, 44, 0, 40, dk); ob(26, 26, 40, 40, 0, 6, dk); ob(20, 30, 60, 50, 40, 52, c); ob(54, 32, 72, 48, 46, 60, LC(10, 20, 30)); break;   // telescope
    case 42: ob(14, 40, 24, 46, 0, 60, c); ob(56, 40, 66, 46, 0, 60, c); ob(18, 34, 62, 40, 20, 58, LC(30, 30, 28)); ob(26, 30, 36, 34, 22, 26, LC(28, 8, 8)); ob(40, 30, 50, 34, 24, 28, LC(8, 14, 28)); break;   // an easel
    case 43: ob(6, 10, 74, 70, 0, 10, dk); ob(10, 14, 70, 66, 10, 14, LC(14, 14, 16)); ob(6, 6, 74, 16, 10, 52, dk); ob(24, 6, 56, 12, 52, 58, LC(20, 20, 22)); break;   // treadmill
    case 44: ob(0, 0, 80, 80, 0, 6, LC(24, 24, 22)); ob(6, 6, 74, 74, 6, 8, c); ob(66, 30, 72, 40, 6, 34, LC(26, 26, 28)); break;   // swimming pool
    case 45: ob(14, 24, 66, 56, 26, 36, dk); ob(18, 28, 62, 52, 36, 38, LC(8, 8, 8)); ob(20, 26, 26, 32, 0, 26, dk); ob(54, 26, 60, 32, 0, 26, dk); ob(20, 46, 26, 52, 0, 26, dk); ob(54, 46, 60, 52, 0, 26, dk); ob(14, 56, 66, 60, 30, 34, LC(26, 10, 6)); break;   // barbecue
    case 46: ob(6, 34, 12, 46, 0, 72, c); ob(68, 34, 74, 46, 0, 72, c); ob(6, 34, 74, 46, 66, 72, c); ob(26, 38, 28, 42, 18, 66, LC(20, 20, 22)); ob(52, 38, 54, 42, 18, 66, LC(20, 20, 22)); ob(22, 34, 58, 46, 14, 18, wd); break;   // swing set
    case 47: ob(10, 10, 70, 70, 0, 12, c); ob(14, 14, 66, 66, 12, 14, LC(8, 18, 30)); ob(36, 36, 44, 44, 14, 44, c); ob(28, 28, 52, 52, 44, 48, LC(8, 20, 30)); break;   // fountain
    case 48: ob(20, 30, 60, 50, 10, 30, c); ob(52, 30, 72, 48, 24, 42, c); ob(22, 28, 28, 34, 0, 10, d); ob(52, 28, 58, 34, 0, 10, d); ob(22, 46, 28, 52, 0, 10, d); ob(52, 46, 58, 52, 0, 10, d); break;   // puppy
    case 49: ob(8, 8, 72, 72, 0, 10, wd); ob(14, 14, 66, 66, 10, 12, c); break;   // dog bed
    case 50: ob(24, 24, 56, 56, 0, 6, LC(26, 26, 28)); ob(28, 28, 52, 52, 6, 8, LC(20, 10, 6)); break;   // dog bowl
    case 51: ob(6, 16, 74, 64, 0, 14, wd); ob(8, 18, 72, 62, 14, 50, c); ob(30, 30, 40, 40, 14, 26, LC(31, 20, 6)); ob(50, 40, 58, 48, 20, 30, LC(31, 8, 8)); ob(8, 18, 72, 62, 50, 52, wd); break;   // fish tank
    default: ob(4, 4, 76, 76, 0, it->h * 10, c); break; }
}
static void obj3d(int x, int y, const Item *it, int rot, int ghost) {
    ob_tx_ok=!pv_cap;
    shadow_collect=0;
    shadow_x0=shadow_z0=32767;shadow_x1=shadow_z1=-32768;
    obj3d_in(x,y,it,rot,ghost);
    if(shadow_collect&&shadow_x0<shadow_x1&&shadow_z0<shadow_z1){
        int floor=0;
        if((unsigned)x<GN&&(unsigned)y<GN)floor=FLv(CLAMP(-gy_off/WHF,0,UPN))[y][x];
        u16 surface=floor>=1&&floor<=5?FLOORC[floor-1]:seas(C15(10,17,8));
        ground(shadow_x0-9,shadow_z0-7,shadow_x1+4,shadow_z1+4,ob_base-3,shade(surface,5));
    }
    shadow_collect=0;ob_tx_ok=0;
}
static int door_open;
ITCM_CODE static void wall_seg(int x0, int z0, int x1, int z1, int v, int vert, int wh) {   // one wall piece (or a door) on a cell edge; vert: it runs along z
    /* Saved/edited wall bytes must never index outside WALLC/PWT. Fall back
     * to a conventional wall rather than corrupting geometry/materials. */
    if (v < 1 || v > 12) v = 1;
    u16 c = WALLC[v - 1], cap = shade(c, 10), base = shade(c, 6), frame = C15(11, 7, 4); int th = T / 16, ps = T / 6;
    if (v == 6) {   // a fence: two posts and two rails on the cell edge (gardens, yards, paddocks)
        int fh = T * 7 / 10; u16 pc = shade(c, 7), rc = c;
        if (!vert) { int zc = (z0 + z1) / 2; block(x0, zc - 14, x0 + 36, zc + 14, 0, -fh, pc, shade(pc, 10)); block(x1 - 36, zc - 14, x1, zc + 14, 0, -fh, pc, shade(pc, 10)); block(x0, zc - 7, x1, zc + 7, -fh * 30 / 100, -fh * 45 / 100, rc, shade(rc, 10)); block(x0, zc - 7, x1, zc + 7, -fh * 70 / 100, -fh * 85 / 100, rc, shade(rc, 10)); }
        else { int xc = (x0 + x1) / 2; block(xc - 14, z0, xc + 14, z0 + 36, 0, -fh, pc, shade(pc, 10)); block(xc - 14, z1 - 36, xc + 14, z1, 0, -fh, pc, shade(pc, 10)); block(xc - 7, z0, xc + 7, z1, -fh * 30 / 100, -fh * 45 / 100, rc, shade(rc, 10)); block(xc - 7, z0, xc + 7, z1, -fh * 70 / 100, -fh * 85 / 100, rc, shade(rc, 10)); }
        return; }
    if (v == 5) {   // a door: frame, lintel, and a solid leaf that is shut, or swung open while a sim is at it
        u16 lf = C15(17, 11, 6), gold = C15(30, 26, 8); int lin = T * 7 / 2, lh2 = wh < lin ? wh : lin, hi = door_open;
        int handle=-(lh2+40)/2;
        if (!vert) {
            block(x0, z0, x0 + ps, z1, -40, -wh, frame, shade(frame, 10)); block(x1 - ps, z0, x1, z1, -40, -wh, frame, shade(frame, 10));
            if (wh > lin + T / 2) block(x0 + ps, z0, x1 - ps, z1, -lin, -wh, c, cap); 
            if (!hi) { block(x0 + ps, z0 + 4, x1 - ps, z1 - 4, -40, -lh2, lf, shade(lf, 10));
                if(lh2>130)block(x1 - ps - 70, z0 - 12, x1 - ps - 40, z1 + 12, handle + 12, handle - 12, gold, gold); }
            else { int zc=(z0+z1)/2,foot=zc-(x1-x0-2*ps);
                block(x0+ps,foot,x0+ps+th,zc,-40,-lh2,lf,shade(lf,10));
                if(lh2>130)block(x0+ps-10,foot+34,x0+ps+th+10,foot+63,handle+12,handle-12,gold,gold); }
        } else {
            block(x0, z0, x1, z0 + ps, -40, -wh, frame, shade(frame, 10)); block(x0, z1 - ps, x1, z1, -40, -wh, frame, shade(frame, 10));
            if (wh > lin + T / 2) block(x0, z0 + ps, x1, z1 - ps, -lin, -wh, c, cap); 
            if (!hi) { block(x0 + 4, z0 + ps, x1 - 4, z1 - ps, -40, -lh2, lf, shade(lf, 10));
                if(lh2>130)block(x0 - 12, z1 - ps - 70, x1 + 12, z1 - ps - 40, handle + 12, handle - 12, gold, gold); }
            else { int xc=(x0+x1)/2,foot=xc-(z1-z0-2*ps);
                block(foot,z0+ps,xc,z0+ps+th,-40,-lh2,lf,shade(lf,10));
                if(lh2>130)block(foot+34,z0+ps-10,foot+63,z0+ps+th+10,handle+12,handle-12,gold,gold); }
        }
        return; }
    if (o_det) block(x0 - 3, z0 - 3, x1 + 3, z1 + 3, -40, -40 - T / 7, base, shade(base, 9));                       // skirting board
    { static const s8 WT[4] = { TX_CLAPBOARD, TX_BRICK, TX_STUCCO, TX_BEADBOARD }, PWT[6] = { TX_BRICK, TX_CLAPBOARD, TX_STUCCO, TX_SHINGLE_WALL, TX_BEADBOARD, TX_STONE_WALL }; tx_want = v >= 7 ? PWT[(v - 7) % 6] : WT[(v - 1) & 3]; }   // (D43: the PS1's wall patterns, in the colour you painted)
    block(x0, z0, x1, z1, -40 - T / 7, -wh, c, cap); tx_want = -1;                                                       // the wall, with a pale cap
    (void)vert; (void)th;
}


// ---------- the living city (D18): citizens stroll the pavements, cars drive the roads, everyone follows the clock ----------
#define NCIT 24
#define NCAR 12
#define CITN (o_trf * (prof_full ? 8 : 4))                          // (D40: twice the crowd with the DSi's detail)
#define CARN (o_trf == 3 ? (prof_full ? 12 : 8) : o_trf * 3)
// The greeting pose shares the old direction word. Travel keeps its heading.
typedef struct { int x, y; u16 dir, greeting; int stop; u8 on, stage, skin, shirt, hair, pants; u16 id; u32 ps; } Cit;
_Static_assert(sizeof(Cit)==28,"street resident budget");
#include "ds_contacts.h"
#include "social_activity.h"
#include "native_life.h"
#include "ds_cit_routine.h"
#include "ds_city_budget.h"
#include "vehicle_stability.h"
typedef struct { int x, y, dx, dy; u16 col; int px, py, ang; s16 s, L, wt; s8 sg, lj, tx, ty; u8 on, st, tn, tj; } Car;   // (d83) x, y: its centre in 1/16 cells; dx, dy: its way (0, 0: not on the road); st: 0 straight, 1 in a turn (sg +1 right, -1 left, from px, py, s of L); lj: its street's slot; tj: the junction it has claimed (+1), tx ty its slot; tn: 0 straight 1 right 2 left; wt: steps held up
static Cit cits[NCIT]; static CRel crt[64]; static Car cars[NCAR];
static BorePeerMeeting peer_meetings[BORE_PEER_SLOTS];
static const char *const FNAMES[12] = { "Mia", "Leo", "Zoe", "Max", "Ivy", "Sam", "Ana", "Kai", "Eli", "Ola", "Dex", "Una" };
static const char *const LNAMES[8] = { "Park", "Reyes", "Ford", "Nash", "Cole", "Vega", "Hart", "Lund" };
static u32 hsh(u32 a) { a ^= a >> 16; a *= 0x7feb352dU; a ^= a >> 15; a *= 0x846ca68bU; a ^= a >> 16; return a; }
static CRel *crel(u16 id) { return ds_contact_acquire(crt, id); }
static int crel_peek(u16 id) { const CRel *c = ds_contact_find(crt, id); return c ? c->rel : 0; }
static int crel_taken(u16 id) { const CRel *c = ds_contact_find(crt, id); return c && c->taken; }
static int contact_count(int friends) { return ds_contact_count(crt, friends); }
static void cit_name(const Cit *c, char *o) { sprintf(o, "%s %s", FNAMES[c->id % 12], LNAMES[(c->id / 12) % 8]); }
static int cit_street(int x, int y) { int lx = ((x % SLC) + SLC) % SLC, ly = ((y % SLC) + SLC) % SLC;
    if (t7()) { int sx = fdiv(x, SLC), sy = fdiv(y, SLC); if (sx < -1 || sx > 1 || sy < -1 || sy > 1) return 0; int S = st_s(sx, sy), E = st_e(sx, sy), C = st_c(sx, sy); return (lx <= 12 ? ly >= 13 && S && (ly == 13 || ly == 17) : ly <= 12 ? E && (lx == 13 || lx == 17) : C != 0) && !far_solid(x, y); }
    return (lx == 13 || lx == 17 || ly == 13 || ly == 17 || (lx >= 13 && ly >= 13)) && !far_solid(x, y); }   // (D40: the pavements, and across the road only at the corners; it was the whole street, lanes too)
static int cit_activity(const Cit *c) {
    static int last_min=-1,hour_key;
    static DsCitRoutineCache cache[NCIT];
    if(last_min!=minutes){last_min=minutes;hour_key=minutes/60;}
    return ds_cit_activity_cached(&cache[c-cits],c->id,c->stage,hour_key);
}
static const char *cit_context_reply(const Cit *c,int affinity,int ask_day){
    int status;
    switch(cit_activity(c)){
    case DS_CIT_SLEEP:status=BC_SLEEP;break;
    case DS_CIT_HOME:status=BC_HOME;break;
    case DS_CIT_WORK:status=BC_WORK;break;
    case DS_CIT_SCHOOL:status=BC_SCHOOL;break;
    case DS_CIT_OUT:status=BC_OUT;break;
    default:status=BC_UNKNOWN;break;
    }
    unsigned identity=c->ps?c->ps:(unsigned)c->id;
    return bore_context_line(status,(int)((identity>>1)&3u),affinity*10,ask_day,identity^(unsigned)(minutes/30));
}
static int cit_vis(const Cit *c) { return c->on && (c->stop > 0 || cit_activity(c) == DS_CIT_OUT); }
volatile unsigned town_sig, town_sig_seed = 777, pers_sig, pers_dist, pers_dup;   // (test readouts)
static u8 town_resident; // new lives use immutable home roster identities
static u8 town_legacy;   // (D75) 1: a save from before D75: its townies are made from the place alone, as they were (their relations and who moved in are kept by that id). Anything else: the save's world seed goes in as well, so another save has other people
static u32 pers_key(const Cit *q) {   // (test builds) a townie's personality as one number: bars, sign, aspiration (from their seed; an old save's from the name)
    TrPers p; if (q->ps) trf_pers_from_seed(q->ps, q->stage, &p); else { char n[24], f[16], l[16]; cit_name(q, n); const char *sp = strchr(n, ' '); int k = sp ? (int)(sp - n) : (int)strlen(n); if (k > 15) k = 15; memcpy(f, n, (size_t)k); f[k] = 0; strncpy(l, sp ? sp + 1 : "", 15); l[15] = 0; trf_pers_from_name(f, l, q->stage, &p); }
    u32 k = 0; for (int b = 0; b < 5; b++) k = k * 11 + p.bar[b]; return (k * 12 + p.sign) * 6 + p.asp; }
// ---- (d83) the traffic: cars keep to their lane (right hand), turn on arcs (right R 1 cell, left R 3), stop at a line before a junction, claim the junction first come first served
// (one way through at a time: cars going straight along the same street share it, a turning car has it alone), wait for people in the road and keep a gap; they come in at the patch's edge (24+ cells from the lot)
static u8 hz_on[3], vt_on[3], jcnt[9], jax[9], jtn[9];
static const s8 CDX[4] = { 1, 0, -1, 0 }, CDY[4] = { 0, 1, 0, -1 };
static void car_lanes(void) { for (int k = 0; k < 3; k++) { int a = 1, b = 1; if (t7()) for (int q = -1; q <= 1; q++) { if (!st_s(q, k - 1)) a = 0; if (!st_e(k - 1, q)) b = 0; } hz_on[k] = (u8)a; vt_on[k] = (u8)b; } }
static int car_lane(Car *c, u32 g, int edge) {   // puts the car on a lane picked by the dice g (hz: lane row, dir); edge: at the patch's edge where it comes in. 0: no such lane
    int hz = (int)(g & 1), row = (int)((g >> 1) % 3u), fw = (int)((g >> 3) & 1); if (!(hz ? hz_on[row] : vt_on[row])) return 0;
    int d = hz ? (fw ? 0 : 2) : (fw ? 1 : 3), ln = (row - 1) * SLC + (hz ? (fw ? 16 : 14) : (fw ? 14 : 16)); c->dx = CDX[d]; c->dy = CDY[d]; c->lj = (s8)(row - 1); c->st = 0; c->tj = 0; c->tn = 0; c->wt = 0; c->ang = d * 8192;
    if (hz) { c->y = ln * 16; if (edge) c->x = fw ? -SLC * 16 : SLC * 2 * 16 - 1; } else { c->x = ln * 16; if (edge) c->y = fw ? -SLC * 16 : SLC * 2 * 16 - 1; } return 1; }
static int car_d(const Car *c) { return c->dx > 0 ? 0 : c->dy > 0 ? 1 : c->dx < 0 ? 2 : 3; }
static int car_near(const Car *c, int r) { for (int k = 0; k < CARN; k++) { const Car *q = &cars[k]; if (q == c || !q->on) continue; int a = q->x - c->x, b = q->y - c->y; if (a>-r&&a<r&&b>-r&&b<r&&a*a+b*b<r*r) return 1; } return 0; }
static int car_inj(const Car *c) { int cx = c->x, cy = c->y; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { int x0 = (i * SLC + 13) * 16 - 40, y0 = (j * SLC + 13) * 16 - 40; if (cx >= x0 && cx <= x0 + 160 && cy >= y0 && cy <= y0 + 160) return 1; } return 0; }
static int car_ent(int d, int i) { return d < 2 ? (i * SLC + 13) * 16 : -((i * SLC + 17) * 16); }   // where, along its way, a car's turn starts in the junction square of slot i (the square is the 5 x 5 cells 13..17)
static int car_a(const Car *c, int d) { return d == 0 ? c->x : d == 1 ? c->y : d == 2 ? -c->x : -c->y; }
static CityGrid traffic_people;
static void traffic_people_build(void) {
    city_grid_clear(&traffic_people);
    int n=CITN;
    for(int k=0;k<n;k++)if(cit_vis(&cits[k]))city_grid_put(&traffic_people,(unsigned)k,cits[k].x,cits[k].y);
}
static int car_person(int px, int py, int r) {
    uint32_t mask=city_grid_query(&traffic_people,px,py,r);
    while(mask){int k=__builtin_ctz(mask);mask&=mask-1;
        const Cit *q=&cits[k];if(city_within(q->x,q->y,px,py,r))return 1;}
    // People upstairs cannot block a car driving at street level.
    for(int k=0;k<nsim&&k<SIM_MAX;k++)if(!slv[k]&&city_within(sims[k].x,sims[k].y,px,py,r))return 1;
    return 0;
}
static int car_blocked(const Car *c) {   // something ahead: a person within a cell or two, or a car closer than a gap
    int fx=cosLerp(c->ang),fy=sinLerp(c->ang);
    int ax=c->x+((fx*16)>>12),ay=c->y+((fy*16)>>12);
    int bx=c->x+((fx*32)>>12),by=c->y+((fy*32)>>12);
    if(car_person(ax,ay,13)||car_person(bx,by,13))return 1;
    int count=CARN;
    for(int k=0;k<count;k++){
        const Car *q=&cars[k];if(q==c||!q->on)continue;
        if(city_two_within(q->x,q->y,ax,ay,bx,by,15))return 1;
    }
    return 0;
}
static void car_rel(Car *c) { if (!c->tj) return; int ji = c->tj - 1; if (jcnt[ji] > 0) jcnt[ji]--; if (!jcnt[ji]) jtn[ji] = 0; c->tj = 0; }
static int car_claim(Car *c, int d, int i) {   // the junction square of this street's slot i ahead: may it go in? (and which way: tn)
    int jx = d & 1 ? c->lj : i, jy = d & 1 ? i : c->lj, ji = (jy + 1) * 3 + (jx + 1), cx = (jx * SLC + 15) * 16, cy = (jy * SLC + 15) * 16;
    int tn = 0; { u32 g = hsh((u32)(c - cars) * 2654435u + (u32)minutes * 31u + (u32)c->x * 7u + (u32)c->y); int r = (int)(g % 10);   // (a turn only where the street across runs on)
        int nd = (d + 1) & 3, ld = (d + 3) & 3; int okr = (nd & 1 ? vt_on : hz_on)[(nd & 1) ? jx + 1 : jy + 1], okl = (ld & 1 ? vt_on : hz_on)[(ld & 1) ? jx + 1 : jy + 1];
        if (r < 2 && okr) tn = 1; else if (r < 4 && okl) tn = 2; }
    if (car_person(cx, cy, 29)) return 0;
    if (!bore_vehicle_claim_ok(jcnt[ji],jax[ji],jtn[ji],d&1,tn)) return 0;
    { int ed = tn == 1 ? (d + 1) & 3 : tn == 2 ? (d + 3) & 3 : d, ex = cx + CDX[ed] * 56, ey = cy + CDY[ed] * 56; int ln = ed & 1 ? (ed == 1 ? 14 : 16) : (ed == 0 ? 16 : 14);   // (the way out must be clear for a car's length or two)
        if (ed & 1) ex = (jx * SLC + ln) * 16; else ey = (jy * SLC + ln) * 16;
        for (int k = 0; k < CARN; k++) { const Car *q = &cars[k]; if (q == c || !q->on || q->tj == ji + 1) continue; int a = q->x - ex, b = q->y - ey; if (a * a + b * b < 30 * 30) return 0; } }
    jcnt[ji]++; jax[ji] = (u8)(d & 1); if (tn) jtn[ji] = 1; c->tj = (u8)(ji + 1); c->tx = (s8)jx; c->ty = (s8)jy; c->tn = (u8)tn; return 1; }
static int citizen_id_available(unsigned id,void *ctx){
    int slot=*(const int *)ctx;
    if(crel_taken((u16)id))return 0;
    for(int n=0;n<NCIT;n++)if(n!=slot&&cits[n].on&&cits[n].id==id)return 0;
    return 1;
}
static void city_spawn_cit(int k, int j) {
    Cit *c = &cits[k]; c->on = 0; c->stop = c->greeting = 0;
    int sy = j / 3 - 1, sx = j % 3 - 1;
        u32 h;
        if(town_resident&&!town_legacy){
            unsigned id=ds_home_select(popb,pop_nb,lot_bx+sx,lot_by+sy,(unsigned)seed,(unsigned)k,citizen_id_available,&k);
            if(!id)return;
            c->id=(u16)id;
            h=ds_home_hash((u32)seed^id*0x9e3779b9u);
        }else{
            h=hsh((u32)(lot_bx+sx)*73856093u^(u32)(lot_by+sy)*19349663u^(u32)k*83492791u^(town_legacy?0u:hsh((u32)seed^0x70574E49u)));
            c->id=(u16)((h>>8)|1);
        }
        c->ps=town_legacy?0u:persona_town_seed((u32)seed,c->id);
        if(crel_taken(c->id))return;
        for (int n = 0; n < NCIT; n++) if (n != k && cits[n].on && cits[n].id == c->id) return;   // (D76: their personality seed from the world seed and their unique id, as the PS1; an old save: 0, from the name)
       
        c->stage = (u8)ds_cit_stage(h);
        int lx = (h >> 8) & 1 ? 17 : 13, ly = (int)((h >> 12) % 18);   // (D40: on a pavement, not in a lane) if ((h >> 20) & 1) { int t = lx; lx = ly; ly = t; }
        int cx = sx * SLC + lx, cy = sy * SLC + ly; if (far_solid(cx, cy)) return;
        if (t7()) { int ok = 0; for (int t = 0; t < 8 && !ok; t++) { int a = (int)((h >> (t + 8)) & 1) ? 17 : 13, b = (int)((h >> (t * 3)) % 18), px = t & 1 ? b : a, py = t & 1 ? a : b; cx = sx * SLC + px; cy = sy * SLC + py; if (cit_street(cx, cy)) ok = 1; } if (!ok) return; }
        c->x = cx * 16; c->y = cy * 16; c->dir = (int)((h >> 24) & 3); c->skin = (u8)((h >> 5) % 6); c->shirt = (u8)((h >> 9) % 6); c->hair = (u8)((h >> 13) % 6); c->pants = (u8)((h >> 17) % 4); c->on = 1;
}
static void city_spawn(void) {
    int sl[9], ns = 0; for (int j = 0; j < 9; j++) if (nb[j / 3][j % 3].set != 255 && nb[j / 3][j % 3].terrain != BT_SEA) sl[ns++] = j;
    memset(cits, 0, sizeof cits);
    for (int k = 0; k < NCIT && ns; k++) {
        int j = (k < 6 && nb[1][1].set != 255 && nb[1][1].terrain != BT_SEA) ? 4 : sl[k % ns];
        city_spawn_cit(k, j);
    }
    car_lanes(); memset(jcnt, 0, sizeof jcnt); memset(jtn, 0, sizeof jtn);
    for (int k = 0; k < NCAR; k++) { Car *c = &cars[k]; memset(c, 0, sizeof *c); c->x = c->y = -9999; if (!ns || k >= CARN) continue;
        u32 h = hsh((u32)k * 977u + (u32)lot_bx * 31u + (u32)lot_by * 7u);
        for (int t = 0; t < 12 && !c->on; t++) { u32 g = hsh(h + (u32)t * 7919u); if (!car_lane(c, g, 0)) continue; int at = (int)((g >> 12) % (u32)(SLC * 3 * 16)) - SLC * 16;
            if (c->dx) c->x = at; else c->y = at; if (car_inj(c) || car_near(c, 44)) { c->x = c->y = -9999; continue; } { static const u16 cc[6] = { C15(28, 6, 6), C15(8, 12, 28), C15(28, 26, 6), C15(10, 24, 10), C15(26, 26, 28), C15(4, 4, 6) }; c->col = cc[h % 6]; } c->on = 1; }
        if (!c->on) c->dx = c->dy = 0; }
}
// Bounded street greetings: existing stop timer and facing, no new save fields.
static void cit_ambient_encounter(int frames){
    int n=CITN;if(n<2||(frames&31))return;
    int k=(int)(((unsigned)frames>>5)%(unsigned)n);Cit *a=&cits[k];
    if(!a->on||a->stop||a->stage<2||cit_activity(a)!=DS_CIT_OUT)return;
    // A step covers a tile every 32 ticks, exactly the sampling period.
    // Waiting for two exact centres would lock out walkers after a pause.
    Cit *best=0;int best_rank=-32767,best_pause=0;
    unsigned sa=a->ps?a->ps:a->id;
    int ta=(int)((sa>>1)&3u);
    for(int step=1;step<n&&step<=8;step++){
        Cit *b=&cits[(k+step)%n];
        if(!b->on||b->stop||b->stage<2)continue;
        int dx=b->x-a->x,dy=b->y-a->y;
        if((dx&&dy)||(dx?(a->y&15):(a->x&15)))continue;
        int distance=abs(dx)+abs(dy);
        if(distance<12||distance>32||cit_activity(b)!=DS_CIT_OUT)continue;
        // Both on the same pavement. Test every intervening cell including
        // negative patch coordinates, without turning either walk off course.
        int x0=fdiv(MIN(a->x,b->x),16),x1=fdiv(MAX(a->x,b->x)+15,16);
        int y0=fdiv(MIN(a->y,b->y),16),y1=fdiv(MAX(a->y,b->y)+15,16);
        int clear=1;
        for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++)if(!cit_street(x,y))clear=0;
        if(!clear)continue;
        unsigned sb=b->ps?b->ps:b->id;
        int tb=(int)((sb>>1)&3u);
        int known=bore_peer_recent(peer_meetings,sa,sb,(unsigned)frames>>5);
        if(known<0)continue;
        int pause=bore_encounter_pause(sa,sb,(unsigned)frames>>5,!known&&(ta==1||ta==3||tb==1||tb==3));
        if(!pause)continue;
        int rank=bore_encounter_rank(sa,sb,ta,tb,distance/8)+known*24;
        if(rank>best_rank){best=b;best_rank=rank;best_pause=pause;}
    }
    if(best&&bore_peer_met(peer_meetings,sa,best->ps?best->ps:best->id,(unsigned)frames>>5)){
        int dx=best->x-a->x,dy=best->y-a->y;
        int face=dx>0?0:dy>0?1:dx<0?2:3;
        a->greeting=face+1;best->greeting=((face+2)&3)+1;
        a->stop=best->stop=best_pause;
    }
}
static void city_step(int frames) {
    static const int DXs[4] = { 1, 0, -1, 0 }, DYs[4] = { 0, 1, 0, -1 };
    for (int k = 0; k < CITN; k++) { Cit *c = &cits[k]; if (!c->on) continue; if (c->stop > 0) { if(--c->stop==0)c->greeting=0; continue; } if (((frames + k) & 1) || !cit_vis(c)) continue;
        if (!(c->x & 15) && !(c->y & 15)) { int cx = c->x / 16, cy = c->y / 16, d = c->dir; if (hsh((u32)(frames * 31 + k)) % 100 < 30) d = (d + (hsh((u32)frames + (u32)k) & 1 ? 1 : 3)) & 3;
            int found=0;for (int t = 0; t < 4; t++) { int dd = (d + t) & 3; if (cit_street(cx + DXs[dd], cy + DYs[dd])) { c->dir = dd; found=1;break; } } if(!found)continue; }
        c->x+=DXs[c->dir];c->y+=DYs[c->dir]; }
    cit_ambient_encounter(frames);
    traffic_people_build(); car_step(frames);
#ifdef DSTEST
    car_audit();
#endif
}
#ifdef DSTEST
volatile u32 car_flt[8];   // (test builds) steps in which: cars overlap, a straight car is off its lane, two cars with crossing ways are in one square, a car is held 600 steps, cars on the road (sum), steps
static void car_audit(void) {
    car_flt[7]++; for (int k = 0; k < CARN; k++) { const Car *c = &cars[k]; if (!c->on) continue; car_flt[6]++; int d = car_d(c);
        if (!c->st) { int ln = (d & 1 ? c->x : c->y) - c->lj * SLC * 16; int w = d == 0 ? 16 : d == 1 ? 14 : d == 2 ? 14 : 16; if (ln != w * 16) car_flt[1]++; }
        if (c->wt >= 600) car_flt[3]++;
        for (int q = k + 1; q < CARN; q++) { const Car *e = &cars[q]; if (!e->on) continue; int a = e->x - c->x, b = e->y - c->y; if (a * a + b * b < 11 * 11) car_flt[0]++;
            if (c->tj && c->tj == e->tj && ((d & 1) != (car_d(e) & 1) || c->st || e->st)) car_flt[2]++; } } }
#endif
static void car_step(int frames) {
    int count=CARN;
    // Changing traffic density must release junctions owned by actors no
    // longer simulated. Otherwise a remaining car can wait for a ghost.
    for(int k=count;k<NCAR;k++)if(cars[k].on||cars[k].tj){car_rel(&cars[k]);cars[k].on=0;}
    if(!count)return;
    int slot=(int)((unsigned)frames%(unsigned)count);
    for (int n = 0; n < count; n++) { Car *c = &cars[slot];if(++slot>=count)slot=0;
        if (!c->on) { if (!(hsh((u32)frames * 131u + (u32)n) & 63)) { Car t; memset(&t, 0, sizeof t); if (car_lane(&t, hsh((u32)frames * 977u + (u32)n * 31u + 5u), 1) && !car_near(&t, 44)) { t.col = c->col; t.on = 1; *c = t; } } continue; }
        int d = car_d(c); if (c->st) {   // in a turn: along the arc
            int R = c->L == 25 ? 16 : 48, v = 2; if (car_blocked(c)) { if (++c->wt > 900) { car_rel(c); c->on = 0; } continue; } c->wt = 0;
            c->s = (s16)(c->s + v); if (c->s >= c->L) { int nd = c->sg > 0 ? (d + 1) & 3 : (d + 3) & 3;
                c->x = c->px + CDX[d] * R + (c->sg > 0 ? -CDY[d] : CDY[d]) * R; c->y = c->py + CDY[d] * R + (c->sg > 0 ? CDX[d] : -CDX[d]) * R; c->dx = CDX[nd]; c->dy = CDY[nd]; c->st = 0; c->tn = 0; c->ang = nd * 8192; c->lj = (s8)(nd & 1 ? c->tx : c->ty); continue; }
            { int ph = c->s * 8192 / c->L, sn = sinLerp(ph), cs = cosLerp(ph), sd = c->sg > 0 ? 1 : -1;
              c->x = c->px + ((R * sn >> 12)) * CDX[d] + ((R * (4096 - cs)) >> 12) * (-CDY[d]) * sd; c->y = c->py + ((R * sn >> 12)) * CDY[d] + ((R * (4096 - cs)) >> 12) * CDX[d] * sd; c->ang = (d * 8192 + sd * ph) & 32767; }
            continue; }
        { int a = car_a(c, d), v = 3, stop = 0;
          if (c->tj) { int ia = d & 1 ? c->ty : c->tx; if (a > car_ent(d, ia) + 90) { car_rel(c); } }   // (it has left the square)
          else { int ni = -9; for (int q = 0; q < 3; q++) { int i = d < 2 ? q - 1 : 1 - q; if (car_ent(d, i) >= a - 1) { ni = i; break; } }
              if (ni != -9) { int line = car_ent(d, ni) - 20; if (a + v > line && a <= line + 3) { if (!car_claim(c, d, ni)) { stop = 1; if (a < line) { int m = line - a; if (m < v) v = m; } else v = 0; } } } }
          if (c->tj && c->tn && !stop) { int ia = d & 1 ? c->ty : c->tx, e = car_ent(d, ia); if (a + v >= e) { v = e - a; if (v < 0) v = 0; if (a + v >= e) { c->st = (u8)(c->tn); c->sg = (s8)(c->tn == 1 ? 1 : -1); c->L = (s16)(c->tn == 1 ? 25 : 75); c->s = 0; c->px = c->x + CDX[d] * v; c->py = c->y + CDY[d] * v;
 c->x = c->px; c->y = c->py; c->wt = 0; continue; } } }
          if (!v || car_blocked(c)) { if (++c->wt > 900) { car_rel(c); c->on = 0; } continue; } c->wt = 0;
          c->x += CDX[d] * v; c->y += CDY[d] * v; int lo = -SLC * 16, hi = SLC * 2 * 16;
          if (c->x < lo || c->x >= hi || c->y < lo || c->y >= hi) { car_rel(c); c->on = 0; } } }   // (it drove out of the patch: it comes in again at the far edge, later)
}
static void city_shift(int dx, int dy) {
    // Retain actors inside the new 3x3 window. Only fill vacant slots from
    // the incoming fringe, so people never teleport into the center lot.
    int edge[9], ne = 0, span = SLC * 16;
    for (int k = 0; k < NCIT; k++) if (cits[k].on) {
        Cit *c = &cits[k]; c->x -= dx * span; c->y -= dy * span;
        if (!ds_cit_in_patch(c->x, c->y, span)) { c->on = 0; c->stop = 0; }
    }
    for (int j = 0; j < 9; j++) if (ds_cit_incoming(j, dx, dy) && nb[j / 3][j % 3].set != 255 && nb[j / 3][j % 3].terrain != BT_SEA) edge[ne++] = j;
    for (int k = 0; k < NCIT && ne; k++) if (!cits[k].on) {
        for (int t = 0; t < ne && !cits[k].on; t++) city_spawn_cit(k, edge[(k + t) % ne]);
    }
    /* Preserve in-flight turns and claims in the retained neighborhood.
     * Leaving cars retire at the fringe; none wraps onto an unrelated road. */
    u8 old_axis[9],old_turn[9];memcpy(old_axis,jax,9);memcpy(old_turn,jtn,9);
    car_lanes();memset(jcnt,0,sizeof jcnt);memset(jax,0,sizeof jax);memset(jtn,0,sizeof jtn);
    for(int k=0;k<NCAR;k++){
        Car *c=&cars[k];if(!c->on)continue;
        int d=car_d(c),old=c->tj,lj=c->lj-(d&1?dx:dy);
        if(k>=CARN||!bore_vehicle_rebase(&c->x,&c->y,dx,dy,span)||lj<-1||lj>1){
            c->on=c->tj=0;continue;
        }
        c->lj=(s8)lj;
        c->px-=dx*span;c->py-=dy*span;
        if(!((d&1)?vt_on:hz_on)[lj+1]){c->on=c->tj=0;continue;}
        if(old){
            int jx=c->tx-dx,jy=c->ty-dy,claim=bore_vehicle_junction(jx,jy);
            if(!claim||old>9){
                if(c->st){c->on=c->tj=0;continue;}
                c->tj=c->tn=0;
            }else{
                int ji=claim-1,axis=old_axis[old-1],turn=old_turn[old-1];
                if(!bore_vehicle_claim_ok(jcnt[ji],jax[ji],jtn[ji],axis,turn)){
                    c->on=c->tj=0;continue;
                }
                c->tx=(s8)jx;c->ty=(s8)jy;c->tj=(u8)claim;
                jcnt[ji]++;jax[ji]=(u8)axis;jtn[ji]=(u8)turn;
            }
        }
    }
}
static void rblock(int x, int z, int cs, int sn, int a0, int b0, int a1, int b1, int y0, int y1, u16 wall, u16 roof) {   // (d83) a car's box turned (cs, sn: its heading, 4.12): a along it, b to its right
#define RX(a, b) (x + (((a) * cs - (b) * sn) >> 12))
#define RZ(a, b) (z + (((a) * sn + (b) * cs) >> 12))
    u16 sw = shade(wall, 6);
    qd(RX(a0, b0), y0, RZ(a0, b0), RX(a1, b0), y0, RZ(a1, b0), RX(a1, b0), y1, RZ(a1, b0), RX(a0, b0), y1, RZ(a0, b0), wall);
    qd(RX(a1, b0), y0, RZ(a1, b0), RX(a1, b1), y0, RZ(a1, b1), RX(a1, b1), y1, RZ(a1, b1), RX(a1, b0), y1, RZ(a1, b0), sw);
    qd(RX(a1, b1), y0, RZ(a1, b1), RX(a0, b1), y0, RZ(a0, b1), RX(a0, b1), y1, RZ(a0, b1), RX(a1, b1), y1, RZ(a1, b1), wall);
    qd(RX(a0, b1), y0, RZ(a0, b1), RX(a0, b0), y0, RZ(a0, b0), RX(a0, b0), y1, RZ(a0, b0), RX(a0, b1), y1, RZ(a0, b1), sw);
    qd(RX(a0, b0), y1, RZ(a0, b0), RX(a1, b0), y1, RZ(a1, b0), RX(a1, b1), y1, RZ(a1, b1), RX(a0, b1), y1, RZ(a0, b1), roof);
#undef RX
#undef RZ
}
static Car pkc[7]; static int npk_;
static void pk_build(void) {   // (D81, src/traffic.c pcars_*) parked cars on some homes' drives, from the town plan: five homes in eight, nose in, near the lot only; (d83) solid: obj_solid asks pcar_solid
    npk_ = 0; pk_ok = 1;
    if (t7()) for (int j = -1; j <= 1 && npk_ < 6; j++) for (int i = -1; i <= 1 && npk_ < 6; i++) {
        const LotPlan *q = &nlp[j + RING_MAX][i + RING_MAX]; if (q->type == HT_NONE || !q->drv) continue;
        u32 ph = bm_hash(lot_bx + i, lot_by + j, 0xCA85u); if ((ph & 7) >= 5) continue;
        int nn = q->face == LF_NORTH, y0 = nn ? 22 - q->y1 : q->y0, y1 = nn ? 22 - q->y0 : q->y1, wy1 = nn ? 22 - q->wy0 : q->wy1;
        int garage = q->wx1 || q->type == HT_RANCH, top = q->wx1 ? wy1 + 1 : q->type == HT_RANCH ? y1 + 1 : y0; if (18 - top < 4) continue;
        int yc = garage ? ((top - BM_LOT0) * 16 + 30) : 168; if (nn) yc = 13 * 16 - yc;   // (centre row: against the garage, or by the street; seen from the south, then turned over)
        int inn = ((ph >> 8) & 3) != 0, dir = (inn ? -1 : 1) * (nn ? -1 : 1);
        static const u8 TCOL[6] = { 0, 1, 2, 3, 4, 5 }; (void)TCOL; static const u16 PC[6] = { C15(28, 5, 4), C15(6, 10, 26), C15(26, 26, 27), C15(5, 5, 7), C15(28, 24, 6), C15(8, 22, 10) };
        Car *c = &pkc[npk_++]; c->x = i * SLC * 16 + (q->drv - BM_LOT0 + 1) * 16; c->y = j * SLC * 16 + yc; c->dx = 0; c->dy = dir; c->col = PC[(ph >> 16) % 6u]; }
}
static int pcar_solid(int cx, int cy) {   // (d83) a car parked on a drive is not walkable: the cells a quarter or more of it stands on (never the front door's column)
    if (mode != M_LIVE || !t7()) return 0; if (!pk_ok) pk_build(); if (cx == door_cx) return 0;
    for (int k = 0; k < npk_; k++) { const Car *c = &pkc[k]; int ox = MIN(cx * 16 + 8, c->x + 4) - MAX(cx * 16 - 8, c->x - 4), oy = MIN(cy * 16 + 8, c->y + 7) - MAX(cy * 16 - 8, c->y - 7); if (ox > 0 && oy > 0 && ox * oy >= 64) return 1; }
    return 0; }
static int city_draw_distance(int x,int z) {int dx=(x-camx)>>4,dz=(z-camz)>>4;return dx*dx+dz*dz;}
// Dynamic street models are drawn after the camera is set. Only one
// side per axis can face the eye. Preserve the block winding and normals.
// Four boxes cost 24 triangles here, down from 30 for three full boxes.
static void pedestrian_box(int x,int z,int w,int d,int base,int top,u16 wall,u16 cap){
    int x0=x-w,x1=x+w,z0=z-d,z1=z+d,y0=-base,y1=-top;
    u16 side=shade(wall,6);
#define PED_FACE(normal,...) do{if(gxb)qd_n(__VA_ARGS__,normal);else qd(__VA_ARGS__);}while(0)
    if(lod_ez<z)PED_FACE(NRM_NZ,x0,y0,z0,x1,y0,z0,x1,y1,z0,x0,y1,z0,wall);
    else PED_FACE(NRM_PZ,x1,y0,z1,x0,y0,z1,x0,y1,z1,x1,y1,z1,wall);
    if(lod_ex>x)PED_FACE(NRM_PX,x1,y0,z0,x1,y0,z1,x1,y1,z1,x1,y1,z0,side);
    else PED_FACE(NRM_NX,x0,y0,z1,x0,y0,z0,x0,y1,z0,x0,y1,z1,side);
    PED_FACE(NRM_UP,x0,y1,z0,x1,y1,z0,x1,y1,z1,x0,y1,z1,cap);
#undef PED_FACE
}
static void draw_city(int yaw) {
    static const u16 SK[6] = { C15(30, 24, 20), C15(27, 20, 15), C15(22, 15, 10), C15(16, 10, 6), C15(11, 7, 4), C15(29, 22, 17) };
    static const u16 SH[6] = { C15(26, 26, 26), C15(24, 8, 8), C15(8, 14, 26), C15(8, 22, 10), C15(28, 22, 8), C15(16, 8, 22) };
    static const u16 HR[6] = { C15(3, 3, 4), C15(14, 8, 4), C15(26, 20, 8), C15(24, 8, 4), C15(25, 25, 25), C15(10, 14, 28) };
    CityView view={camx,cam_y,camz,cam_deff,cosLerp(yaw),sinLerp(yaw),cosLerp(pitch),sinLerp(pitch)};
    CityDraw order[NCIT];int nc=0;
    // Prioritize visible nearby residents, rather than their allocation
    // order. A conservative sphere includes the complete head/feet/grade.
    for(int k=0;k<CITN&&polys<=2800;k++) {
        const Cit *c=&cits[k];if(!cit_vis(c))continue;
        int x=c->x*2*T/16-GN*T+T,z=c->y*2*T/16-GN*T+T;
        if(city_visible(&view,x,400+actor_lift(c->x,c->y,0),z,640))city_draw_insert(order,&nc,NCIT,k,city_draw_distance(x,z));
    }
    for(int j=0;j<nc;j++){
        if(polys+24>2800)break;
        const Cit *c=&cits[order[j].id];
        int sc=STSC[c->stage],x=c->x*2*T/16-GN*T+T,z=c->y*2*T/16-GN*T+T;
        int facing=c->greeting?c->greeting-1:c->dir;
        int eastWest=!(facing&1),sign=facing<2?1:-1;
        DsStride step=ds_street_stride(c->x,c->y,facing,c->stop>0);
        int rise=abs(step.lift)/3,hip=(300+rise)*sc/100,neck=(590+rise)*sc/100;
        gy_off=-actor_lift(c->x,c->y,0);
        u16 pn = c->pants == 0 ? C15(6, 7, 12) : c->pants == 1 ? C15(10, 10, 14) : c->pants == 2 ? C15(14, 10, 6) : C15(8, 12, 8);
        int w=30*sc/100,d=38*sc/100;
        for(int leg=-1;leg<=1;leg+=2){
            int along=leg*sign*step.swing*sc/100,across=leg*sign*36*sc/100;
            int dx=eastWest?along:across,dz=eastWest?-across:along;
            int up=MAX(0,leg*step.lift)*sc/100;
            pedestrian_box(x+dx,z+dz,eastWest?d:w,eastWest?w:d,up,hip,pn,pn);
        }
        int halfWidth=90*sc/100,halfDepth=50*sc/100,head=60*sc/100;
        pedestrian_box(x,z,eastWest?halfDepth:halfWidth,eastWest?halfWidth:halfDepth,
                       hip,neck,SH[c->shirt],SH[c->shirt]);
        pedestrian_box(x,z,head,head,neck,(800+rise)*sc/100,SK[c->skin],
                       c->stage==5?C15(25,25,26):HR[c->hair]);
    }
    gy_off = 0;
    if (!pk_ok) pk_build(); Car *pk = pkc; int npk = (t7() && mode == M_LIVE) ? npk_ : 0;
    CityDraw vehicles[NCAR+7];int nv=0,active=CARN;
    for(int k=0;k<active+npk&&polys<=2950;k++) {
        const Car *c=k<active?&cars[k]:&pk[k-active];
        if((k<active&&!c->on)||(!c->dx&&!c->dy))continue;
        int x=c->x*2*T/16-GN*T+T,z=c->y*2*T/16-GN*T+T;
        if(city_visible(&view,x,125,z,420))city_draw_insert(vehicles,&nv,NCAR+7,k,city_draw_distance(x,z));
    }
    for(int j=0;j<nv;j++){if(polys+50>2950)break;int k=vehicles[j].id;const Car *c=k<active?&cars[k]:&pk[k-active];
        int ax = c->dx != 0, sg = (ax ? c->dx : c->dy) < 0 ? -1 : 1, x = c->x * 2 * T / 16 - GN * T + T, z = c->y * 2 * T / 16 - GN * T + T, la = 300, lb = 140;   // (along its way, across)
        int turning = k < active && c->st, cs = 0, sn = 0; if (turning) { cs = cosLerp(c->ang); sn = sinLerp(c->ang); }
#define CARB(a0, b0, a1, b1, y0, y1, w, r) do { if (turning) rblock(x, z, cs, sn, a0, b0, a1, b1, y0, y1, w, r); else { int A0 = sg * (a0), A1 = sg * (a1); if (ax) block(x + A0, z + (b0), x + A1, z + (b1), y0, y1, w, r); else block(x + (b0), z + A0, x + (b1), z + A1, y0, y1, w, r); } } while (0)
        u16 col = c->col, glass = C15(13, 19, 25);
        CARB(-la + 20, -lb + 12, la - 20, lb - 12, -8, -48, C15(5, 5, 7), C15(6, 6, 8));                                 // (the skirt and the wheels)
        CARB(-la, -lb, la, lb, -40, -140, col, shade(col, 10));                                                           // (the body)
        CARB(-la + 70, -lb + 18, la - 150, lb - 18, -140, -250, glass, shade(col, 6));                                    // (the cabin: glass, a roof the colour of the car)
        CARB(la - 12, -lb + 24, la, lb - 24, -60, -100, C15(31, 29, 18), C15(31, 29, 18));                                // (the headlamps)
        CARB(-la, -lb + 24, -la + 12, lb - 24, -60, -100, C15(28, 5, 4), C15(28, 5, 4)); }
#undef CARB
}
static void far_lot(const BInfo *b, int ox, int oz, int pop, int yaw, const LotPlan *pl) {   // a neighbour's lot: flat ground, a plain house or a few trees (cheap: the polygon budget is the DS's limit)
    u32 h = b->h; int k = b->lot; if (far_lod) pop = 0;
    int tr = pl && ((k >= LOT_HOUSE && k <= LOT_TWO) || k == LOT_PARK) ? BT_GRASS : b->terrain;   // (D80: a home's yard and a park are lawn in a dry town, as the PS1)
    u16 grass = tr == BT_DESERT ? C15(24, 20, 10) : tr == BT_ROCKY ? C15(13, 13, 13) : tr == BT_BEACH ? C15(26, 24, 14) : seas(C15(11, 20, 8));
    /* Neighbouring lots share the live plot's grade (0), not the old -20:
     * the old height buried walls/doors and left a step at lot boundaries. */
    tx_want = tr == BT_DESERT || tr == BT_BEACH ? TX_SAND : tr == BT_ROCKY ? TX_GRAVEL : TX_GRASS; ground(ox + tl(0), oz + tl(0), ox + tl(26), oz + tl(26), 0, grass); tx_want = -1;
    if(ds_draw_planned_proxy(b,pl,ox,oz))return;
    if(bm_gen>=9&&k==LOT_POOL){
        int w=6+(h&1),d=4+((h>>1)&1),z=pl&&pl->face==LF_NORTH?13-3-d:3;
        ground(ox+tl(0),oz+tl(0),ox+tl(26),oz+tl(26),-24,C15(24,24,23));
        if(!(t7()&&r7_bx>=0&&ABS(r7_bx-lot_bx)<=1&&ABS(r7_by-lot_by)<=1))
            ground(ox+tl(6),oz+tl(2*z),ox+tl(2*(3+w)),oz+tl(2*(z+d)),-32,C15(5,12,24));
        return;
    }
    if (!far_house7(b, pl)) {
        if(k==LOT_RIVER){
            if(t7()&&r7_bx>=0&&ABS(r7_bx-lot_bx)<=1&&ABS(r7_by-lot_by)<=1)return;
            if(b->road&BR_MEGA)ground(ox+tl(4),oz+tl(0),ox+tl(18),oz+tl(26),-26,C15(5,12,24));
            else ground(ox+tl(0),oz+tl(4),ox+tl(26),oz+tl(18),-26,C15(5,12,24));
            return;
        }
        if(k==LOT_PARK||k==LOT_SQUARE){ds_park_picture(b,pl,ox,oz,!far_lod);return;}
        /* At any distance or world generation, a skate plaza must remain
         * recognizable. Do not replace it with a random grove in far LOD;
         * the shared low-polygon bank/funbox silhouette is deterministic. */
        if (k == LOT_SKATE) { ds_skate_preview(ox, oz); return; }
        /* A nearby public space should look like its actual use, not a
         * random grove. Only the nearest ring gets these tiny landmarks.
         * Keep older saved-world visuals and the distant low LOD unchanged. */
        if (bm_gen >= 8 && !far_lod && ds_world_detail_budget(polys + 80)) {
            if (k == LOT_FARM) {
                /* Parallel crop beds with lanes: field lots have no barn. */
                tx_want = TX_GRASS;
                for (int row = 0; row < 4; row++)
                    ground(ox + tl(3 + row * 5), oz + tl(4),
                           ox + tl(5 + row * 5), oz + tl(22), -30,
                           C15(19 + (row & 1), 24, 8));
                tx_want = -1;
                return;
            }

        }
        if (bm_gen >= 8 && k == LOT_FARM) return;
        int n = (k == LOT_PARK || k == LOT_SQUARE) ? 4 : 2;
        for (int i = 0; i < n; i++)
            tree(ox + tl(3 + (int)((h >> (i * 4)) & 15) * 3 / 2 % 20),
                 oz + tl(3 + (int)((h >> (i * 4 + 2)) & 15) * 3 / 2 % 20), T * 2);
        return;
    }
    int w = 10 + (int)(h & 3) * 2, d = 8 + (int)((h >> 2) & 3) * 2, x0 = 4 + (24 - w) / 2 / 2 * 2 - 4, z0 = 4;
    int st = bm_storeys(b); int hh = 2 * st + (st == 1 ? 2 : 0);
    u16 walls[6] = { C15(26, 22, 16), C15(24, 14, 10), C15(22, 24, 26), C15(26, 26, 18), C15(16, 22, 14), C15(24, 20, 22) }; u16 wall = walls[(h >> 8) % 6];
    if (k >= LOT_SHOP) wall = k == LOT_TOWER || k == LOT_OFFICE || k == LOT_HOTEL ? C15(16, 20, 26) : C15(27, 12, 10);
    int rs7 = 0, rp7 = 0, rc7 = 0, rh7 = 0, rw7 = -1, rf7 = r7_bx >= 0 && roof_far7(r7_bx, r7_by, b, &rs7, &rp7, &rc7, &rh7, &rw7); if (rf7) wall = far_wall7(b, rw7);   // (D82: far.c's wall colour and world_roof_of's roof for the lot's building)
    int X0 = ox + tl(x0), X1 = ox + tl(x0 + w), Z0 = oz + tl(z0), Z1 = oz + tl(z0 + d), Y = -(hh * T), nth = 0;
    if (pl) { nth = pl->face == LF_NORTH; if (pl->type) { int a, c, e, f; far_foot7(b, pl, &a, &e, &c, &f); int bx1 = pl->x1 - BM_LOT0 + 1, by0 = pl->y0 - BM_LOT0, by1 = pl->y1 - BM_LOT0 + 1; (void)c; (void)f; X0 = ox + tl(2 * (pl->x0 - BM_LOT0)); X1 = ox + tl(2 * bx1); Z0 = oz + tl(2 * by0); Z1 = oz + tl(2 * by1);
            if (pl->wx1 && pl->type != HT_L) { int wa = pl->wx0 - BM_LOT0, wb = pl->wx1 - BM_LOT0 + 1; if (wa < pl->x0 - BM_LOT0) wb = pl->x0 - BM_LOT0; else wa = pl->x1 - BM_LOT0 + 1; X0 = X0 < ox + tl(2 * wa) ? X0 : ox + tl(2 * wa); X1 = X1 > ox + tl(2 * wb) ? X1 : ox + tl(2 * wb); }
            if (!far_lod && pl->drv) ground(ox + tl(2 * (pl->drv - BM_LOT0)), oz + tl(nth ? 0 : 2 * (pl->y1 - BM_LOT0 + 1)), ox + tl(2 * (pl->drv - BM_LOT0 + 2)), oz + tl(nth ? 2 * (pl->y0 - BM_LOT0) : 26), -26, C15(20, 20, 20)); }
        else if (nth) { Z0 = oz + tl(26 - z0 - d); Z1 = oz + tl(26 - z0); } }
    // Restore the solid shell (the old block() call was swallowed by a line comment).
    if(!ds_world_far_budget(polys+(far_lod?20:10))||(gxb&&gxn+(far_lod?300:157)>=gx_cap))return;
    tx_want=k!=LOT_HOUSE&&k!=LOT_COTTAGE?TX_WINDOWS:TX_CLAPBOARD;
    block(X0,Z0,X1,Z1,0,Y,wall,wall);
    tx_want=-1;
    if(!far_lod&&(!ds_world_detail_budget(polys+110)||(gxb&&gxn+1400>=gx_cap)))return;
    if (!far_lod) { int wn = (X1 - X0) / 5, zf = nth ? Z0 - 14 : Z1, zg = nth ? Z0 : Z1 + 14; block(X0 + wn * 2, zf, X0 + wn * 2 + wn * 7 / 10, zg, 0, -T * 3 / 2, C15(12, 7, 4), C15(12, 7, 4)); block(X0 + wn, zf, X0 + wn + wn * 7 / 10, zg, -T, -T * 2, C15(17, 24, 31), C15(17, 24, 31)); block(X0 + wn * 3, zf, X0 + wn * 3 + wn * 7 / 10, zg, -T, -T * 2, C15(17, 24, 31), C15(17, 24, 31)); }
    { u32 rh = hsh(h ^ 0x500Fu); int sty = 2 + ((rh >> 2) & 1), pt = 1 + (int)((rh >> 8) & 1), cl = (int)((rh >> 4) % 6); static const s16 PIT[3] = { 110, 170, 250 };   // (D42) hip, gable or flat, a colour and a pitch per building
      if (pl && pl->type && k <= LOT_APART) plan_roof(pl, &sty, &pt, &cl);   // (D80) the plan's roof
      if (rf7) { sty = rs7; pt = rp7; cl = rc7; }   // (D82: world_roof_of)
      roof_shape(X0 - T / 3, Z0 - T / 3, X1 + T / 3, Z1 + T / 3, Y, sty, PIT[pt], ROOFC[cl], wall);
      if (pl && pl->type == HT_L) ds_l_garage_model(pl, ox, oz, sty, pt, cl, wall, far_lod); }
    for (int i = 0; i < pop && i < 3; i++) person(ox + tl(4 + i * 3), nth ? oz + tl(1) : oz + tl(z0 + d + 3), C15(6 + i * 4, 10, 25 - i * 3), yaw);   // the bores who live there
}
static u16 land_col(int t) { return t == BT_BEACH || t == BT_DESERT ? C15(26, 23, 15) : t == BT_ROCKY ? C15(14, 16, 12) : t == BT_FOREST ? seas(C15(8, 17, 6)) : seas(C15(11, 20, 8)); }   // (D37; D50: by the season)
static void lamp_kerb(int x, int z, int dx, int dz) {   // (D40, as the PS1's kerb_lamp) a street lamp on the pavement at the kerb, its arm out over the street (dx, dz: towards the road)
    /* Conservatively reserve space for both boxes. Keep streets and neighboring
     * ground intact when a busy household uses the remaining geometry. */
    if (!ds_world_detail_budget(polys + 24)) return;
    u16 pc = C15(9, 10, 11); block(x - 12, z - 12, x + 12, z + 12, 0, -T * 5 / 2, pc, pc);
    int ax = x + dx * T / 2, az = z + dz * T / 2;   // (the arm and the lamp in one box: lamp-coloured underneath)
    block(dx ? (x < ax ? x : ax) - 22 * (dx < 0) : x - 22, dz ? (z < az ? z : az) - 22 * (dz < 0) : z - 22, dx ? (x > ax ? x : ax) + 22 * (dx > 0) : x + 22, dz ? (z > az ? z : az) + 22 * (dz > 0) : z + 22, -T * 5 / 2 + 30, -T * 5 / 2 - 6, C15(31, 29, 18), C15(12, 12, 13));
}
static void bin_at(int x, int z) { if (ds_world_detail_budget(polys + 12)) block(x - 30, z - 30, x + 30, z + 30, 0, -110, C15(6, 14, 8), C15(4, 8, 5)); }
static void kerb_set(int ox, int oz) {   // (D40) a slot's street lamps (two a side, by the corner and half way, never within two cells of each other) and a bin in the pavement's corner square
    lamp_kerb(tl(ox + 14), tl(oz + 28) - 30, 0, 1); lamp_kerb(tl(ox + 4), tl(oz + 34) + 30, 0, -1); lamp_kerb(tl(ox + 28) - 30, tl(oz + 4), 1, 0); lamp_kerb(tl(ox + 34) + 30, tl(oz + 14), -1, 0);   // (half way on the lot's side, by the corner across the street)
    bin_at(tl(ox + 26) + 70, tl(oz + 26) + 70);
}
static void slot_street(int ox, int oz) {   // (D40) a far slot's own streets (along its front and its right side) in its local tiles
    ground(tl(ox), tl(oz + 28), tl(ox + 36), tl(oz + 34), 0, C15(7, 7, 9)); ground(tl(ox + 28), tl(oz), tl(ox + 34), tl(oz + 28), 0, C15(7, 7, 9));
    ground(tl(ox), tl(oz + 26), tl(ox + 26), tl(oz + 28), -24, C15(22, 22, 22)); ground(tl(ox), tl(oz + 34), tl(ox + 36), tl(oz + 36), -24, C15(22, 22, 22));
    ground(tl(ox + 26), tl(oz), tl(ox + 28), tl(oz + 28), -24, C15(22, 22, 22)); ground(tl(ox + 34), tl(oz), tl(ox + 36), tl(oz + 34), -24, C15(22, 22, 22));
}
static void st7(int sx, int sy, int ox, int oz, int pass) {   // (D79) one slot's streets by the town plan: south side, east side, south-east corner (pass 0 asphalt, 1 pavement)
    int S = st_s(sx, sy), E = st_e(sx, sy), C = st_c(sx, sy), cH = C & 1, cV = (C >> 1) & 1; if (C && !cH && !cV) cH = cV = 1;
    const u16 AS = C15(7, 7, 9), PV = C15(22, 22, 22);
    if (pass == 0) {
        if (S) ground(tl(ox), tl(oz + 28), tl(ox + 26), tl(oz + 34), 0, AS);
        if (E) ground(tl(ox + 28), tl(oz), tl(ox + 34), tl(oz + 26), 0, AS);
        if (cH) ground(tl(ox + 26), tl(oz + 28), tl(ox + 36), tl(oz + 34), 0, AS);
        if (cV && cH) { // horizontal strip already owns the central crossing
            ground(tl(ox + 28), tl(oz + 26), tl(ox + 34), tl(oz + 28), 0, AS);
            ground(tl(ox + 28), tl(oz + 34), tl(ox + 34), tl(oz + 36), 0, AS);
        } else if (cV) ground(tl(ox + 28), tl(oz + 26), tl(ox + 34), tl(oz + 36), 0, AS);
    } else {
        if (S) { ground(tl(ox), tl(oz + 26), tl(ox + 26), tl(oz + 28), -24, PV); ground(tl(ox), tl(oz + 34), tl(ox + 26), tl(oz + 36), -24, PV); }
        if (E) { ground(tl(ox + 26), tl(oz), tl(ox + 28), tl(oz + 26), -24, PV); ground(tl(ox + 34), tl(oz), tl(ox + 36), tl(oz + 26), -24, PV); }
        if (cH && cV) { ground(tl(ox + 26), tl(oz + 26), tl(ox + 28), tl(oz + 28), -24, PV); ground(tl(ox + 34), tl(oz + 26), tl(ox + 36), tl(oz + 28), -24, PV); ground(tl(ox + 26), tl(oz + 34), tl(ox + 28), tl(oz + 36), -24, PV); ground(tl(ox + 34), tl(oz + 34), tl(ox + 36), tl(oz + 36), -24, PV); }
        else if (cH) { ground(tl(ox + 26), tl(oz + 26), tl(ox + 36), tl(oz + 28), -24, PV); ground(tl(ox + 26), tl(oz + 34), tl(ox + 36), tl(oz + 36), -24, PV); }
        else if (cV) { ground(tl(ox + 26), tl(oz + 26), tl(ox + 28), tl(oz + 36), -24, PV); ground(tl(ox + 34), tl(oz + 26), tl(ox + 36), tl(oz + 36), -24, PV); }
    }
}
static void world7(void) {   // (D79) the 3x3 patch of slots with the streets the plan gives them (a suburb's inner blocks have none: lawn, trees and the next back yard)
    tx_want = TX_ASPHALT; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) st7(i, j, 36 * i, 36 * j, 0);
    tx_want = TX_PAVING; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) st7(i, j, 36 * i, 36 * j, 1);
    tx_want = -1;
    if (st_s(0, 0)) for (int x = 0; x < 26; x += 6) ground(tl(x), tl(31) - 14, tl(x) + T * 2, tl(31) + 14, -30, C15(28, 26, 8));
    if (st_e(0, 0)) for (int x = 0; x < 26; x += 6) ground(tl(31) - 14, tl(x), tl(31) + 14, tl(x) + T * 2, -30, C15(28, 26, 8));
    /* Spend the street-detail budget beside the playable lot first. */
    for (int pass = 0; pass < 9; ++pass) { int cell = !pass ? 4 : pass <= 4 ? pass - 1 : pass;
        int i = cell % 3 - 1, j = cell / 3 - 1;
        if (nb[j + 1][i + 1].terrain == BT_SEA) continue; int ox = 36 * i, oz = 36 * j, S = st_s(i, j), E = st_e(i, j), C = st_c(i, j);
        if (S) { lamp_kerb(tl(ox + 14), tl(oz + 28) - 30, 0, 1); lamp_kerb(tl(ox + 4), tl(oz + 34) + 30, 0, -1); }
        else if (nb[j + 1][i + 1].set != 255 && polys < 2300) tree(tl(ox + 8 + (i & 1) * 9), tl(oz + 31), T * 2);   // (the green strip between two back yards)
        if (E) { lamp_kerb(tl(ox + 28) - 30, tl(oz + 4), 1, 0); lamp_kerb(tl(ox + 34) + 30, tl(oz + 14), -1, 0); }
        else if (nb[j + 1][i + 1].set != 255 && polys < 2300) tree(tl(ox + 31), tl(oz + 8 + (j & 1) * 9), T * 2);
        if (C & 3) bin_at(tl(ox + 26) + 70, tl(oz + 26) + 70); }
}
/* 9 quads per block; do not spend the city polygon budget on mountains. */
static void ds_draw_relief(int first,int last){
    int old_lod=far_lod;
    for(int r=first;r<=last;r++)for(int y=-r;y<=r;y++)for(int x=-r;x<=r;x++){
        if(MAX(ABS(x),ABS(y))!=r)continue;
        if((r>1&&!ds_world_far_budget(polys+18))||(gxb&&gxn+600>=gx_cap))goto done;
        const BInfo *b=&nbf[y+RING_MAX][x+RING_MAX];
        BoreLandPatch tmp;const BoreLandPatch *p;
        if(r<=1)p=&ds_relief_patches[y+1][x+1];
        else {bm_land_patch(lot_bx+x,lot_by+y,&tmp);p=&tmp;}
        far_lod=r>1;
        gx_push(x*36*T,0,y*36*T);
        tx_want=-1;
        u16 col=b->terrain==BT_SEA?C15(5,12,24):land_col(b->terrain);
        /* Local path is part of the ground, not a coplanar decal.
         * Distant patches retain nine quads; detail needs budget headroom. */
        BoreTrail trail={0};
        if(r==0)bm_trail_plan(lot_bx,lot_by,b,&trail);
        unsigned split=0;int cost=0;
        if(trail.links)for(int j=0;j<3;j++)for(int i=0;i<3;i++){
            int hit=0,a=bore_land_knots[i],b0=bore_land_knots[i+1],c=bore_land_knots[j],d=bore_land_knots[j+1];
            for(int v=c;v<d&&!hit;v++)for(int u=a;u<b0;u++)if(bore_trail_cell(&trail,u,v)){hit=1;break;}
            if(hit){split|=1u<<(j*3+i);cost+=(b0-a)*(d-c)-1;}
        }
        if(split&&(!ds_world_detail_budget(polys+18+2*cost)||(gxb&&gxn+600+32*cost>=gx_cap)))split=0;
        for(int j=0;j<3;j++)for(int i=0;i<3;i++){
            if(split&(1u<<(j*3+i))){
                for(int v=bore_land_knots[j];v<bore_land_knots[j+1];v++)for(int u=bore_land_knots[i];u<bore_land_knots[i+1];u++){
                    int x0=tl(2*(u-BM_LOT0)),x1=x0+2*T,z0=tl(2*(v-BM_LOT0)),z1=z0+2*T;
                    u16 c=bore_trail_cell(&trail,u,v)?C15(22,17,10):col;
                    qd(x0,-ds_relief_units(bore_land_sample(p,u,v)),z0,x1,-ds_relief_units(bore_land_sample(p,u+1,v)),z0,
                       x1,-ds_relief_units(bore_land_sample(p,u+1,v+1)),z1,x0,-ds_relief_units(bore_land_sample(p,u,v+1)),z1,c);
                }
                continue;
            }
            int x0=tl(2*(bore_land_knots[i]-BM_LOT0)),x1=tl(2*(bore_land_knots[i+1]-BM_LOT0));
            int z0=tl(2*(bore_land_knots[j]-BM_LOT0)),z1=tl(2*(bore_land_knots[j+1]-BM_LOT0));
            qd(x0,-ds_relief_units(p->h[j][i]),z0,x1,-ds_relief_units(p->h[j][i+1]),z0,
               x1,-ds_relief_units(p->h[j+1][i+1]),z1,x0,-ds_relief_units(p->h[j+1][i]),z1,col);
        }
        gx_pop();
    }
done:
    far_lod=old_lod;tx_want=-1;
}
/* Draw the exact visible water cells as row runs, not a sea-colored
 * rectangle over the causeway. The street pass still owns road lanes. */
static void ds_water_slot(int sx,int sy){
    int slot=(sy+1)*3+sx+1,ox=sx*SLC,oy=sy*SLC;
    int n=ds_water_count[slot];u32 rows[SLC];
    if(n<0){
        int needs=0;
        for(int dy=0;dy<=1;dy++)for(int dx=0;dx<=1;dx++){
            const BInfo *b=&nbf[sy+dy+RING_MAX][sx+dx+RING_MAX];
            if(b->terrain==BT_SEA||b->lot==LOT_RIVER||(bm_gen>=9&&b->lot==LOT_POOL)||((b->road&BR_MEGA)&&BR_PART(b->road)==3))needs=1;
        }
        if(!needs){ds_water_count[slot]=0;return;}
        memset(rows,0,sizeof rows);
        for(int y=0;y<SLC;y++)for(int x=0;x<SLC;x++)if(ds_water_at(ox+x,oy+y))rows[y]|=1u<<x;
        n=bore_water_rects(rows,ds_water_rect[slot],24);
        ds_water_count[slot]=(s8)(n>24?25:n);
    }
    tx_want=-1;
    if(n<=24){
        for(int k=0;k<n;k++){
            u32 r=ds_water_rect[slot][k];int x=r&31,y=(r>>5)&31,X=(r>>10)&31,Y=(r>>15)&31;
            ground(tl(2*(ox+x)),tl(2*(oy+y)),tl(2*(ox+X)),tl(2*(oy+Y)),-32,C15(5,12,24));
        }
    }else{
        /* Defensive overflow path: never drop water because the cache
         * was too small. The normal canonical masks need far fewer rects. */
        for(int y=0;y<SLC;y++)for(int x=0;x<SLC;){
            if(!ds_water_at(ox+x,oy+y)){x++;continue;}
            int X=x+1;while(X<SLC&&ds_water_at(ox+X,oy+y))X++;
            ground(tl(2*(ox+x)),tl(2*(oy+y)),tl(2*(ox+X)),tl(2*(oy+y+1)),-32,C15(5,12,24));
            x=X;
        }
    }
}
static void draw_world(int yaw) {   // LIVE: all round the lot, the lots next door, the streets and the land (a 3x3 patch of slots)
    if(ds_relief_active()){ds_draw_relief(0,1);return;}
    if (zone == Z_ISLAND) { ground(tl(-40), tl(-40), tl(76), tl(76), 90, C15(25, 22, 14)); return; }   // (the island: sand between the lots, the sea is the neighbours')
    tx_want = zone == Z_TOWN ? TX_SAND : TX_GRASS; ground(tl(-40), tl(-40), tl(76), tl(76), 90, zone == Z_TOWN ? C15(24, 21, 13) : seas(C15(7, 16, 6))); tx_want = TX_ASPHALT;
    if(t7()){
        /* Near waterways must be present even when the far scenery is shed. */
        world7();
        for(int sy=-1;sy<=1;sy++)for(int sx=-1;sx<=1;sx++)ds_water_slot(sx,sy);
        return;
    }
    for (int j = -1; j <= 1; j++) { int o = 36 * j;   // roads both ways
        ground(tl(-36), tl(28 + o), tl(72), tl(34 + o), 0, C15(7, 7, 9)); ground(tl(28 + o), tl(-36), tl(34 + o), tl(72), 0, C15(7, 7, 9)); }
    tx_want = TX_PAVING; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { int ox = 36 * i, oz = 36 * j;   // pavements in the stretches between the roads
        ground(tl(ox), tl(oz + 26), tl(ox + 26), tl(oz + 28), -24, C15(22, 22, 22)); ground(tl(ox), tl(oz + 34), tl(ox + 26), tl(oz + 36), -24, C15(22, 22, 22));
        ground(tl(ox + 26), tl(oz + 26), tl(ox + 28), tl(oz + 28), -24, C15(22, 22, 22)); ground(tl(ox + 34), tl(oz + 26), tl(ox + 36), tl(oz + 28), -24, C15(22, 22, 22)); ground(tl(ox + 26), tl(oz + 34), tl(ox + 28), tl(oz + 36), -24, C15(22, 22, 22)); ground(tl(ox + 34), tl(oz + 34), tl(ox + 36), tl(oz + 36), -24, C15(22, 22, 22));
        ground(tl(ox + 26), tl(oz), tl(ox + 28), tl(oz + 26), -24, C15(22, 22, 22)); ground(tl(ox + 34), tl(oz), tl(ox + 36), tl(oz + 26), -24, C15(22, 22, 22)); }
    tx_want = -1; for (int x = 0; x < 36; x += 6) { ground(tl(x), tl(31) - 14, tl(x) + T * 2, tl(31) + 14, -30, C15(28, 26, 8)); ground(tl(31) - 14, tl(x), tl(31) + 14, tl(x) + T * 2, -30, C15(28, 26, 8)); }   // lane dashes by this lot
    if (!zone) for (int pass = 0; pass < 9; ++pass) { int cell = !pass ? 4 : pass <= 4 ? pass - 1 : pass;
        int i = cell % 3 - 1, j = cell / 3 - 1;
        if (nb[j + 1][i + 1].terrain != BT_SEA) kerb_set(36 * i, 36 * j); }   // playable lot's kerbs first, then the neighboring street decorations
}
static int ring_r = 1;   // (D40) how many slots out the land is drawn (Options > Draw distance, one more with the DSi's detail)
static u16 horizon_col(void) { return zone == Z_ISLAND ? C15(5, 12, 24) : zone == Z_TOWN ? C15(24, 21, 13) : C15(7, 16, 6); }
static void draw_near_shells(int yaw) {
    // Stable roof profile for the eight adjacent lots. Submit this before
    // street lamps and optional outer-ring scenery; never toggle pitched
    // roofs to flat because a resident added a few triangles.
    for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
        if(!i&&!j)continue;
        const BInfo *b=&nb[j+1][i+1];
        const LotPlan *pl=t7()?&nlp[j+RING_MAX][i+RING_MAX]:0;
        if(!far_house7(b,pl))continue;
        far_lod=2;
        r7_bx=!zone&&lot_bx>=0&&lot_bx<2000?lot_bx+i:-1;r7_by=lot_by+j;
        far_lot(b,36*i*T,36*j*T,0,yaw,pl);
        r7_bx=-1;far_lod=0;
    }
}
static void draw_far_all(int yaw) {
    if(ds_relief_active()){ds_draw_relief(2,ring_r);return;}
    // Houses already own their geometry. Do not submit the same lot twice.
    for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
        if(!i&&!j)continue;
        const BInfo *b=&nb[j+1][i+1];
        const LotPlan *pl=t7()?&nlp[j+RING_MAX][i+RING_MAX]:0;
        if(far_house7(b,pl))continue;
        if(!ds_world_far_budget(polys+12)||(gxb&&gxn+160>=gx_cap))continue;
        if(b->terrain==BT_SEA){if(!t7())ground(tl(36*i),tl(36*j),tl(36*i+36),tl(36*j+36),-8,C15(5,12,24));continue;}
        int lite=!ds_world_detail_budget(polys+160);
        if(lite&&b->lot!=LOT_RIVER&&!(bm_gen>=9&&b->lot==LOT_POOL)){
            ground(tl(36*i),tl(36*j),tl(36*i+26),tl(36*j+26),0,land_col(b->terrain));continue;
        }
        far_lod=lite;
        r7_bx=!zone&&lot_bx>=0&&lot_bx<2000?lot_bx+i:-1;r7_by=lot_by+j;
        far_lot(b,36*i*T,36*j*T,nb_pop[j+1][i+1],yaw,pl);
        r7_bx=-1;far_lod=0;
    }
    // (D40) THE FAR RING: the slots past the 3x3, each drawn round its own corner (a matrix move: no 16-bit overflow): plain houses, streets, the land; then the
    // horizon, one big quad scaled up four times, under everything out to the far plane. The haze fades it all into the sky, so nothing pops in.
    far_lod = 1;
    for (int r = 2; r <= ring_r; r++) for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) {
        if (abs(i) != r && abs(j) != r) continue;
        /* Reserve FIFO room for matrix pop and horizon; never push past
         * the DS hardware frame budget. */
        if (!ds_world_far_budget(polys) || (gxb && gxn + 160 >= gx_cap)) goto far_ring_done;
        const BInfo *b = &nbf[j + RING_MAX][i + RING_MAX];
        gx_push(36 * i * T, 0, 36 * j * T);
        int skip7 = t7() && polys > DS_RENDER_FRAME_TRI_LIMIT - DS_RENDER_NEAR_RESERVE;
        if (b->terrain == BT_SEA) ground(tl(0), tl(0), tl(36), tl(36), -8, C15(5, 12, 24));
        else if (skip7) ground(tl(0), tl(0), tl(36), tl(36), 90, land_col(b->terrain));
        else { ground(tl(0), tl(0), tl(36), tl(36), 90, land_col(b->terrain)); if (t7()) { st7(i, j, 0, 0, 0); st7(i, j, 0, 0, 1); } else if (!zone || zone == Z_TOWN) slot_street(0, 0); r7_bx = !zone && lot_bx >= 0 && lot_bx < 2000 ? lot_bx + i : -1; r7_by = lot_by + j; far_lot(b, 0, 0, 0, yaw, t7() ? &nlp[j + RING_MAX][i + RING_MAX] : 0); r7_bx = -1; }
        gx_pop(); }
far_ring_done:
    far_lod = 0;
    if (gxb && gxn + 24 < gx_cap) { int X = (gx_far + 9) * 1024; if (X > 32000) X = 32000; gx_c0(0x11); gx_id(0x1B); gxb[gxn++] = 4 * 4096; gxb[gxn++] = 4096; gxb[gxn++] = 4 * 4096; gx_lv = 0; ground(-X, -X, X, X, 180, horizon_col()); gx_c1(0x12, 1); gx_lv = 0; }
}
// ============ TRAVEL (D37): the PS1's zones, each a few DS lots laid out from the PS1's maps with the PS1's own things ============
// SAN BOREAS is the big map (zone 0). THE MAN BASE (house, factory, rail park), CASTAWAY ISLAND (the camp, the jungle, the hills, the east beach and the
// islet, by raft) and STRANGE TOWN (the diner, main street, the lab, the trailer) are 3x3 patches of lots past the map's edge (blocks 2000 and on).

#define ZB 2000
static const char *const ZNAME[Z_N] = { "San Boreas", "The Man Base", "Castaway Island", "Strange Town" };
static int zbx(int z, int col) { return ZB + z * 8 + col; }
static int z_of(int bx) { return bx >= ZB ? (bx - ZB) / 8 : 0; }
// what each zone lot is: its ground and what it is (for the neighbours' look and the walls of the sea round the island)
static void zone_block(int bx, int by, BInfo *b) {
    int z = z_of(bx), c = (bx - ZB) % 8, r = by - ZB; memset(b, 0, sizeof *b); b->set = 255; b->h = (u32)(bx * 7919 + by * 104729); b->terrain = BT_SEA; b->lot = LOT_WILD;
    if (r < 0 || r > 2 || c < 0) return;
    if (z == Z_BASE && c <= 2) { b->terrain = BT_GRASS; b->lot = c == 1 && r == 1 ? LOT_HOUSE : c == 2 && r == 1 ? LOT_OFFICE : c == 1 && r == 2 ? LOT_SKATE : LOT_WILD; b->road = 3; }
    if (z == Z_TOWN && c <= 2) { b->terrain = BT_DESERT; b->lot = c == 0 && r == 1 ? LOT_DINER : c == 2 && r == 1 ? LOT_OFFICE : c == 1 && r == 2 ? LOT_HOUSE : LOT_WILD; b->road = 3; }
    if (z == Z_ISLAND) { if (c == 4 && r == 1) { b->terrain = BT_BEACH; return; }   // the islet, out in the sea
        if (c <= 2 && r <= 1) { b->terrain = c == 2 || (c == 1 && r == 1) ? BT_BEACH : r == 0 && c == 1 ? BT_ROCKY : BT_FOREST; } }
}
static void blk(int bx, int by, BInfo *b) { if (bx >= ZB) zone_block(bx, by, b); else bm_block(bx, by, b); }
static int z_put(int x, int y, int ch, int rot) {   // a PS1 thing by its letter, as the PS1's zone maps place them
    /* '2' and '4' are PS1 fixed-facing kicker variants, not separate DS
     * catalogue IDs. Map them onto the actual Kicker item with the same
     * lip direction as PS1 so they render as a slope and are rideable. */
    ch = ds_skate_ramp_alias(ch, &rot);
    int id = PS1ID[ch & 255] - 1, keep = LV; LV = (rot >> 2) & 3; int busy = id < 0 || nobj >= 400 || x < 0 || y < 0 || x >= GN || y >= GN || obj_at(x, y) >= 0; LV = keep; if (busy) return -1;
    objs[nobj].x = (u8)x; objs[nobj].y = (u8)y; objs[nobj].c = (u8)(id >> 2); objs[nobj].i = (u8)(id & 3); objs[nobj].rot = (u8)rot; nobj++; occ_ok = 0; return nobj - 1; }
static void z_room(int x0, int y0, int x1, int y1, int fl, int wc) {   // a room: its floor, and walls round it on the cell edges
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) flr[y][x] = (u8)fl;
    for (int x = x0; x < x1; x++) { hwl[y0][x] = (u8)wc; hwl[y1][x] = (u8)wc; } for (int y = y0; y < y1; y++) { vwl[y][x0] = (u8)wc; vwl[y][x1] = (u8)wc; } }
static void z_scatter(u32 h, int n, const char *what, int x0, int y0, int x1, int y1) {   // nature: n things from 'what' on free cells of the box, by the lot's dice
    int len = (int)strlen(what);
    for (int k = 0; k < n * 4 && n > 0; k++) { h = hsh(h + (u32)k * 977u); int x = x0 + (int)(h % (u32)(x1 - x0)), y = y0 + (int)((h >> 8) % (u32)(y1 - y0)); if (z_put(x, y, (u8)what[(h >> 16) % (u32)len], (int)((h >> 20) & 3)) >= 0) n--; }
}
static int isl_wood, isl_stone, isl_leaves, isl_food = 3, isl_spear, isl_shells; static u16 isl_secrets;
enum { G_NONE, G_WOOD, G_STONE, G_LEAVES, G_BERRIES, G_COCONUT, G_FISH, G_DIG, G_WRECK, G_BOTTLE, G_JOURNAL, G_IDOL, G_SHELL, G_GOLD };
enum { SEC_BOTTLE, SEC_TREASURE, SEC_IDOL, SEC_WRECK, SEC_SHELLS, SEC_JOURNAL, SEC_ISLET, SEC_GOLD, SEC_N };
#define ISL_SHELLS 6
static void gen_zone(int bx, int by) {   // a zone lot, from the PS1's map of that zone (world.c world_gen, world_gen_island, world_gen_town), at a lot's size
    int z = z_of(bx), c = (bx - ZB) % 8, r = by - ZB; u32 h = (u32)(bx * 73856093 ^ by * 19349663);
    door_cx = 6; door_cy = 12; for (int q = 0; q < 3; q++) { spawn_x[q] = 5 + q; spawn_y[q] = 11; }
    if (z == Z_BASE) {
        if (c == 1 && r == 1) {   // THE MAN BASE's house: peach walls, a lino kitchen, a pink-tile bathroom; the GBA game's things; stairs up to a bedroom
            z_room(1, 1, 12, 11, 1, 1); z_room(1, 1, 5, 5, 5, 3); hwl[5][3] = 5; hwl[11][6] = 5; door_cy = 11;
            for (int y = 6; y < 11; y++) for (int x = 8; x < 12; x++) flr[y][x] = 3;
            z_put(1, 1, 'T', 0); z_put(4, 1, 'H', 0);
            z_put(11, 6, 'F', 3); z_put(11, 7, 'F', 3); z_put(6, 1, '#', 0); z_put(7, 1, '#', 0); z_put(6, 2, '#', 0); z_put(7, 2, '#', 0);
            z_put(2, 9, 'S', 0); z_put(1, 6, 'C', 1); z_put(1, 5, 'V', 0); z_put(3, 6, 'G', 0); z_put(1, 8, 'U', 1); z_put(4, 7, 'Q', 0); z_put(5, 7, 'I', 0);
            z_put(5, 9, 'R', 0); z_put(5, 10, 'A', 0); z_put(8, 8, 'v', 0); z_put(9, 10, 'h', 2); z_put(9, 9, 't', 0); z_put(10, 10, 'h', 2); z_put(8, 10, 'p', 0); z_put(11, 9, 'y', 3); z_put(11, 10, 'c', 3); z_put(4, 9, 'B', 0);
            z_put(9, 3, '|', 2);   // the stairs, rising north (to the bedroom over the crate room)
            for (int y = 1; y < 6; y++) for (int x = 6; x < 12; x++) uflr[0][y][x] = 2;
            for (int x = 6; x < 12; x++) { uhwl[0][1][x] = 4; uhwl[0][6][x] = 4; } for (int y = 1; y < 6; y++) { uvwl[0][y][6] = 4; uvwl[0][y][12] = 4; }
            uflr[0][3][9] = 0; z_put(7, 1, 'S', 4); z_put(11, 1, 'b', 4); z_put(7, 4, 'l', 4); z_put(11, 4, 'C', 4 | 3); roof_st = 2;
            for (int q = 0; q < 3; q++) { spawn_x[q] = 6 + q; spawn_y[q] = 8; } }
        else if (c == 2 && r == 1) {   // the FACTORY: a big hall, crates, a rail line, the work spot
            z_room(1, 1, 12, 12, 8, 2); hwl[12][6] = 5; vwl[6][1] = 5; door_cy = 12;
            static const u8 cr[][2] = { {2,2},{3,2},{2,3},{3,3},{9,9},{10,9},{9,10},{10,10},{10,2},{10,3} }; for (unsigned k = 0; k < sizeof cr / 2; k++) z_put(cr[k][0], cr[k][1], '#', 0);
            for (int x = 3; x < 9; x++) z_put(x, 7, '=', 1); z_put(9, 5, 'x', 0); }
        else if (c == 1 && r == 2) {   // the RAIL PARK: concrete, rails, kickers, quarter pipes, ledges, benches, barrels, the bus stop
            for (int y = 0; y < GN; y++) for (int x = 0; x < GN; x++) flr[y][x] = 5;
            for (int x = 1; x < 5; x++) { z_put(x, 2, '=', 1); z_put(x + 7, 2, '=', 1); } for (int x = 3; x < 9; x++) z_put(x, 9, 'J', 1);
            z_put(4, 5, '4', 1); z_put(8, 5, '2', 3); z_put(5, 0, '5', 0); z_put(6, 0, '5', 0); z_put(1, 6, 'L', 1); z_put(1, 7, 'L', 1); z_put(11, 6, 'N', 1); z_put(11, 7, 'N', 1);
            z_put(6, 5, 'X', 0); z_put(7, 5, 'X', 0); z_put(6, 6, '9', 2); z_put(1, 10, 'O', 0); z_put(2, 10, 'O', 0); z_put(10, 4, 'K', 0); z_put(0, 3, 'Y', 0); z_put(12, 3, 'Y', 0);
            for (int x = 5; x < 9; x++) z_put(x, 11, 'M', 0); z_put(0, 12, '+', 0); z_put(12, 12, 'k', 0); z_put(0, 0, 'Z', 0); z_put(12, 0, 'Z', 0); }
        else z_scatter(h, 6, "3pZ6", 1, 1, 12, 12);
    } else if (z == Z_TOWN) {
        if (c == 0 && r == 1) {   // the DINER: a lino floor, a counter, tables and chairs, a fridge, a toilet, the fish tank
            z_room(1, 2, 12, 10, 3, 2); hwl[10][6] = 5; hwl[10][7] = 5; door_cy = 10;
            z_put(2, 2, 'F', 0); z_put(3, 2, 'y', 0); z_put(4, 2, 'y', 0); z_put(5, 2, 'c', 0); z_put(11, 2, 'T', 0); z_put(10, 2, 'R', 0);
            z_put(3, 6, 't', 0); z_put(2, 6, 'h', 1); z_put(4, 6, 'h', 3); z_put(8, 6, 't', 0); z_put(7, 6, 'h', 1); z_put(9, 6, 'h', 3); z_put(11, 8, 'q', 0);
            z_scatter(h, 3, "u*", 1, 11, 12, 13); }
        else if (c == 2 && r == 1) {   // the LAB: a hazard floor, crates, the work spot, the DeadSet, a desk
            z_room(1, 1, 11, 10, 4, 3); hwl[10][5] = 5; door_cy = 10; door_cx = 5;
            z_put(2, 2, '#', 0); z_put(3, 2, '#', 0); z_put(9, 2, 'Q', 0); z_put(6, 5, 'x', 0); z_put(2, 7, 'd', 0); z_put(3, 7, 'h', 0); z_put(9, 8, 'n', 0); }
        else if (c == 1 && r == 2) {   // the TRAILER across the street: a tiny home
            z_room(2, 3, 10, 8, 1, 4); hwl[3][5] = 5; door_cx = 5; door_cy = 3;
            z_put(2, 7, 'S', 0); z_put(9, 7, 'T', 0); z_put(9, 4, 'H', 0); z_put(2, 4, 'C', 1); z_put(6, 7, 'v', 2); }
        else if (c == 1 && r == 1) {   // MAIN STREET: the bus stop, a bench, the phone, planters
            for (int y = 0; y < GN; y++) for (int x = 0; x < GN; x++) flr[y][x] = 5;
            z_put(6, 4, '+', 0); z_put(4, 4, 'N', 1); z_put(8, 4, 'I', 0); z_put(1, 4, 'Z', 0); z_put(11, 4, 'Z', 0); z_put(3, 9, 'a', 0); z_put(10, 9, 'k', 0);
            for (int q = 0; q < 3; q++) { spawn_x[q] = 5 + q; spawn_y[q] = 6; } }
        else z_scatter(h, 7, "uuu*", 0, 0, 13, 13);
    } else if (z == Z_ISLAND) {
        if (c == 1 && r == 1) {   // the CAMP: the fire, a tent, an outhouse, log benches; the fishing spot and the boat on the south shore
            z_put(6, 6, 's', 0); z_put(4, 5, 'z', 0); z_put(9, 4, '&', 0); z_put(5, 7, '%', 1); z_put(7, 7, '%', 1); z_put(3, 8, 'a', 0);
            z_put(7, 12, 0x8A, 0); z_put(6, 12, '@', 2); z_scatter(h, 3, "g", 0, 0, 13, 3); z_put(10, 9, 0x88, 0); z_put(1, 11, 0x88, 0);
            for (int q = 0; q < 3; q++) { spawn_x[q] = 6 + q; spawn_y[q] = 9; } }
        else if (c == 0 && r == 1) { z_put(5, 5, 0x86, 0); z_scatter(h, 18, "g3g3\x89\x89", 0, 0, 13, 13); }                                   // the JUNGLE: palms, oaks, berry bushes, the tiki idol in the thick of it
        else if (c == 1 && r == 0) { z_put(5, 6, '*', 0); z_put(6, 6, 0x85, 0); z_put(9, 3, '0', 0); z_put(2, 9, 'z', 1); z_put(3, 9, 0x8D, 0); z_scatter(h, 12, "**6", 0, 0, 13, 13); }   // the HILLS: rocks and pines, the spring, the big rock and its mound, the hermit's old camp
        else if (c == 2 && r == 1) { z_put(10, 6, 0x87, 0); z_put(4, 11, 0x84, 0); z_put(8, 10, 0x88, 0); z_put(2, 3, 0x88, 0); z_put(12, 9, 0x8A, 0); z_scatter(h, 5, "g\x89", 0, 0, 13, 13); }   // the EAST BEACH: the wreck, a bottle, shells, a fishing spot
        else if (c == 4 && r == 1) { z_put(6, 6, 0x8C, 0); z_put(4, 4, 'g', 0); z_put(9, 8, 'g', 0); z_put(8, 3, 'g', 0); z_put(3, 9, 0x88, 0); z_put(1, 6, 0x8B, 1); for (int q = 0; q < 3; q++) { spawn_x[q] = 2; spawn_y[q] = 5 + q; } }   // the ISLET: the golden idol, palms, a raft home
        else z_scatter(h, 9, "g3\x89", 0, 0, 13, 13);
    }
}
static int zone_open(int z) { int paid = 0, lvl = 0;
#ifdef DSTEST
    if (z == Z_TOWN) return 1;   // (test builds only)
#endif
    for (int i = 0; i < nsim; i++) { if (life[i].shifts) paid = 1; if (life[i].job && life[i].lvl > lvl) lvl = life[i].lvl; } return z == Z_BASE || z == Z_CITY || (z == Z_ISLAND && paid) || (z == Z_TOWN && lvl >= 2); }   // (the PS1's: the island after the first paycheck, the town after two promotions)
static int travel_ui, craft_ui, travel_sel, craft_sel;
enum { SERVICE_TRAVEL, SERVICE_CRAFT, SERVICE_FARM };
static void service_open(int which);
static void lot_go(int bx, int by);
static void isl_found(int sec) {
    if ((isl_secrets >> sec) & 1) return; isl_secrets |= (u16)(1 << sec); static char t[40]; int n = 0; for (int i = 0; i < SEC_N; i++) n += (isl_secrets >> i) & 1;
    sprintf(t, "Secret found! %d of %d", n, SEC_N); say(n == SEC_N ? "Every secret of the island!" : t); sfx(5); life_ev(ctl, WN_SECRET, 0); }
static void travel_go(int z) {   // the whole household goes (the PS1's travel_go): to the zone's arrival lot, or home
    static char b[40];
    if (z == Z_CITY) { if (home_bx < 0) { say("No home yet: pick one on the Map"); return; } zone = Z_CITY; lot_go(home_bx, home_by); sprintf(b, "Welcome home"); say(b); return; }
    zone = z; lot_go(zbx(z, 1), ZB + 1); sprintf(b, "Welcome to %s", ZNAME[z]); say(b); life_ev(ctl, WN_VISIT, 0);
    if (z == Z_ISLAND) { msg_t = 160; say("Find food: berries, fish. Tap trees and rocks to gather"); }
}

// ---- storeys and the roof (D36): every storey drawn at its height, the roof over the top one ----
static int top_lv(void) {   // the highest storey with a floor or a wall on it
    for (int L = UPN; L > 0; L--) { const u8 *f = &uflr[L - 1][0][0], *h = &uhwl[L - 1][0][0], *v = &uvwl[L - 1][0][0];
        for (int k = 0; k < GN * GN; k++) if (f[k]) return L; for (int k = 0; k < (GN + 1) * GN; k++) if (h[k] || v[k]) return L; }
    return 0;
}
static int lv_box(int L, int *x0, int *y0, int *x1, int *y1) {   // the outline of a storey's walls (not fences), or of its floor
    u8 (*hw)[GN] = HWv(L); u8 (*vw)[GN + 1] = VWv(L); u8 (*fl)[GN] = FLv(L); *x0 = GN; *x1 = -1; *y0 = GN; *y1 = -1;
    for (int y = 0; y <= GN; y++) for (int x = 0; x < GN; x++) if (hw[y][x] && hw[y][x] != 6) { if (x < *x0) *x0 = x; if (x + 1 > *x1) *x1 = x + 1; if (y < *y0) *y0 = y; if (y > *y1) *y1 = y; }
    for (int y = 0; y < GN; y++) for (int x = 0; x <= GN; x++) if (vw[y][x] && vw[y][x] != 6) { if (x < *x0) *x0 = x; if (x > *x1) *x1 = x; if (y < *y0) *y0 = y; if (y + 1 > *y1) *y1 = y + 1; }
    if (L) for (int y = 0; y < GN; y++) for (int x = 0; x < GN; x++) if (fl[y][x]) { if (x < *x0) *x0 = x; if (x + 1 > *x1) *x1 = x + 1; if (y < *y0) *y0 = y; if (y + 1 > *y1) *y1 = y + 1; }
    return *x1 > *x0 && *y1 > *y0;
}
// ---- (D42) ROOFS, as the PS1's (world.c roof_region): every enclosed building gets a roof over its top storey, from its footprint: HIP (sloped all round),
// GABLE (two slopes, plaster gable ends) or FLAT (a slab with a parapet). The height goes in from the edge at the pitch and levels off three cells in, as the PS1's
// caps; eaves overhang the walls. In San Boreas each building rolls its own style, colour and pitch (the PS1's dice: towers and big blocks flat); Build > Roof
// sets one style for the lot (Auto / Gable / Hip; old saves can still have Flat). Cutaway hides the roof of a building a Bore of
// yours is in, so you see in, and every roof over storeys you are below (as the PS1's b_see); Always shows them all; Hide none.
static int view_lv(void);
static const u16 ROOFC[6] = { C15(21, 12, 9), C15(10, 12, 14), C15(16, 11, 9), C15(11, 14, 13), C15(8, 10, 13), C15(19, 17, 14) };   // the PS1's CLAY RED, SLATE, CEDAR, MOSS GREEN, NAVY, SANDSTONE
static void roof_shape(int X0, int Z0, int X1, int Z1, int ry, int sty, int rise, u16 rc, u16 wc) {   // a roof over the box (eaves included), its foot at ry (up is negative)
    int w = X1-X0,d=Z1-Z0;
    BoreRoofRun profile=bore_roof_run(w,d,sty==3?1:sty==2?2:sty==4?3:0,6*T);
    u16 fas = shade(rc, 5);
    if(far_lod==2&&sty==1){tx_want=-1;return;} // cap is already present
    if (sty == 1) {   // FLAT: the slab, a parapet round it, a box on top (the PS1's towers and big blocks)
        u16 tc = shade(C15(18, 18, 19), 8), pc = shade(wc, 7); tx_want = TX_GRAVEL;
        block(X0, Z0, X1, Z1, ry + 40, ry - 40, fas, tc); tx_want = TX_STUCCO;
        block(X0, Z0, X1, Z0 + 40, ry - 40, ry - 110, pc, shade(pc, 10)); block(X0, Z1 - 40, X1, Z1, ry - 40, ry - 110, pc, shade(pc, 10));
        block(X0, Z0 + 40, X0 + 40, Z1 - 40, ry - 40, ry - 110, pc, shade(pc, 10)); block(X1 - 40, Z0 + 40, X1, Z1 - 40, ry - 40, ry - 110, pc, shade(pc, 10));
        tx_want = -1; if (w > 4 * T && d > 4 * T) { int cx = X0 + w * 2 / 3, cz = Z0 + d / 3; block(cx - T / 2, cz - T / 2, cx + T / 2, cz + T / 2, ry - 40, ry - 40 - T * 2 / 3, C15(20, 20, 21), C15(25, 25, 26)); }
        return; }
    int RH_=profile.run*rise/256,rtop=ry-RH_,rx=profile.x,rz=profile.z;
    tx_want = -1; if(!far_lod)block(X0, Z0, X1, Z1, ry + 40, ry, fas, fas); tx_want = TX_SHINGLE_WALL;   // (the eaves' thickness; then the slopes in the PS1's shingles)
    u16 c0 = rc, c1 = shade(rc, 6), ce = rx ? shade(rc, 7) : wc, cf = rz ? rc : wc;   // (gable ends are the walls' plaster)
    qd(X0, ry, Z0, X1, ry, Z0, X1 - rx, rtop, Z0 + rz, X0 + rx, rtop, Z0 + rz, cf);
    qd(X0 + rx, rtop, Z1 - rz, X1 - rx, rtop, Z1 - rz, X1, ry, Z1, X0, ry, Z1, rz ? c1 : shade(wc, 7));
    qd(X0, ry, Z0, X0 + rx, rtop, Z0 + rz, X0 + rx, rtop, Z1 - rz, X0, ry, Z1, ce);
    qd(X1 - rx, rtop, Z0 + rz, X1, ry, Z0, X1, ry, Z1, X1 - rx, rtop, Z1 - rz, rx ? c1 : shade(wc, 6));
    if (X1 - rx > X0 + rx && Z1 - rz > Z0 + rz) ground(X0 + rx, Z0 + rz, X1 - rx, Z1 - rz, rtop, shade(rc, 9));   // (levelled off: a flat top)
    tx_want = -1; (void)c0;
}
typedef struct { s8 x0, y0, x1, y1, top; u8 sty, col, pit; } Bld;
static int cutaway_building_id;   // frame snapshot: only this building loses upper geometry
static Bld blds[12]; static int nbld; static u8 bld_id[GN][GN];   // (bld_id: the building, 1 up, each inside cell belongs to)
static void bld_scan(void) {   // the enclosed buildings of the lot (cells the outside cannot reach without crossing a wall or a shut door), each with its box and top storey
    static u8 out[GN + 2][GN + 2]; u8 (*id)[GN] = bld_id; static u8 qx[(GN + 2) * (GN + 2)], qy[(GN + 2) * (GN + 2)]; memset(out, 0, sizeof out); memset(bld_id, 0, sizeof bld_id); nbld = 0;
    int qh = 0, qt = 0;
    for (int y = 0; y < GN + 2; y++) for (int x = 0; x < GN + 2; x++) if (!x || !y || x == GN + 1 || y == GN + 1) { out[y][x] = 1; qx[qt] = (u8)x; qy[qt++] = (u8)y; }
    while (qh < qt) { int x = qx[qh], y = qy[qh++];   // (grid with a border: cell (x-1, y-1))
        static const s8 DD4[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
        for (int k = 0; k < 4; k++) { int nx = x + DD4[k][0], ny = y + DD4[k][1]; if (nx < 0 || ny < 0 || nx > GN + 1 || ny > GN + 1 || out[ny][nx]) continue;
            int cx = x - 1, cy = y - 1, wv = 0;
            if (k == 0 && cy >= 0 && cy < GN && cx + 1 >= 0 && cx + 1 <= GN) wv = vwl[cy][cx + 1]; if (k == 1 && cy >= 0 && cy < GN && cx >= 0 && cx <= GN) wv = vwl[cy][cx];
            if (k == 2 && cx >= 0 && cx < GN && cy + 1 >= 0 && cy + 1 <= GN) wv = hwl[cy + 1][cx]; if (k == 3 && cx >= 0 && cx < GN && cy >= 0 && cy <= GN) wv = hwl[cy][cx];
            if (wv && wv != 6) continue; out[ny][nx] = 1; qx[qt] = (u8)nx; qy[qt++] = (u8)ny; } }
    for (int y = 0; y < GN; y++) for (int x = 0; x < GN; x++) if (!out[y + 1][x + 1] && !id[y][x] && nbld < 12) {   // a building: every inside cell joined to it (walls inside it do not part it)
        Bld *b = &blds[nbld++]; b->x0 = b->x1 = (s8)x; b->y0 = b->y1 = (s8)y; qh = qt = 0; id[y][x] = (u8)nbld; qx[qt] = (u8)x; qy[qt++] = (u8)y;
        while (qh < qt) { int cx = qx[qh], cy = qy[qh++]; if (cx < b->x0) b->x0 = (s8)cx; if (cx > b->x1) b->x1 = (s8)cx; if (cy < b->y0) b->y0 = (s8)cy; if (cy > b->y1) b->y1 = (s8)cy;
            static const s8 DD4[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
            for (int k = 0; k < 4; k++) { int nx = cx + DD4[k][0], ny = cy + DD4[k][1]; if (nx < 0 || ny < 0 || nx >= GN || ny >= GN || out[ny + 1][nx + 1] || id[ny][nx]) continue; id[ny][nx] = (u8)nbld; qx[qt] = (u8)nx; qy[qt++] = (u8)ny; } }
        int t = 0; for (int L = 1; L <= UPN; L++) { int any = 0; for (int yy = b->y0; yy <= b->y1 && !any; yy++) for (int xx = b->x0; xx <= b->x1; xx++) if (uflr[L - 1][yy][xx]) { any = 1; break; } if (any) t = L; }
        b->top = (s8)t;
        u32 h = hsh(lot_seed * 2654435761u ^ (u32)(b->x0 * 31 + b->y0 * 977)); int w = b->x1 - b->x0 + 1, dd = b->y1 - b->y0 + 1;
        BInfo bi; int kind = LOT_HOUSE; if (lot_bx >= 0 && lot_bx < 2000) { bm_block(lot_bx, lot_by, &bi); kind = bi.lot; }
        int auto_style=bore_generated_roof(h,w,dd,t);
        b->sty = (u8)(roof_st ? roof_st : auto_style==0 ? 3 : auto_style==3 ? 4 : 2);
        b->col = (u8)(zone == Z_ISLAND ? 2 : (h >> 4) % 6); b->pit = (u8)(1 + ((h >> 8) & 1));
        if (t7() && !roof_st && kind >= LOT_HOUSE && kind <= LOT_APART) {
            static int pk = -1, gen = -1, edit = -1;
            static u32 sseed = ~0u; static LotPlan pp;
            u32 now_seed = bm_seed();
            if (pk != lot_bx * 4096 + lot_by || gen != bm_gen ||
                edit != bm_edit_stamp || sseed != now_seed) {
                pk = lot_bx * 4096 + lot_by; gen = bm_gen;
                edit = bm_edit_stamp; sseed = now_seed;
                bm_lot_plan(lot_bx, lot_by, &bi, &pp);
            }   // (D80) a home's roof comes from the town plan: its form, its neighbourhood's two colours
            int sy, pt, cl; if (plan_roof(&pp, &sy, &pt, &cl)) { b->sty = (u8)sy; b->col = (u8)cl; b->pit = (u8)pt; } }
        if (!zone && lot_bx >= 0 && lot_bx < 2000) {
            static int pk = -1, gen = -1, edit = -1;
            static u32 sseed = ~0u; static LotPlan pp; static BInfo pbi;
            int sy, pt, cl; u32 now_seed = bm_seed();
            if (bm_gen >= 7 && (pk != lot_bx * 4096 + lot_by ||
                gen != bm_gen || edit != bm_edit_stamp || sseed != now_seed)) {
                pk = lot_bx * 4096 + lot_by; gen = bm_gen;
                edit = bm_edit_stamp; sseed = now_seed;
                bm_block(lot_bx, lot_by, &pbi);
                bm_lot_plan(lot_bx, lot_by, &pbi, &pp);
            }
            roof_dice(lot_bx * BM_BLK + BM_LOT0 + b->x0, lot_by * BM_BLK + BM_LOT0 + b->y0, w, dd, t, bm_gen >= 7 && pk == lot_bx * 4096 + lot_by ? &pp : 0, &sy, &pt, &cl);
            if (!roof_st) b->sty = (u8)sy; b->col = (u8)cl; b->pit = (u8)pt; }
        if (zone == Z_ISLAND && b->sty == 1) b->sty = 2; }   // (the island's huts: thatch-brown gables)
}
static int camera_building(void) {
    if (mode != M_LIVE || ctl < 0 || ctl >= nsim) return 0;
    int x = fdiv(sims[ctl].x + 8, 16), y = fdiv(sims[ctl].y + 8, 16);
    return x >= 0 && y >= 0 && x < GN && y < GN ? bld_id[y][x] : 0;
}
/* Floors, walls, furniture and Sims must agree with the roof's building
 * ownership. A global storey cutoff left a detached building's roof
 * floating when the controlled Sim entered another building on the lot. */
static int storey_cell_visible(int L, int x, int y) {
    return L <= view_lv() || !cutaway_building_id ||
           x < 0 || y < 0 || x >= GN || y >= GN ||
           bld_id[y][x] != cutaway_building_id;
}
static int storey_wall_owner(int x, int y, int vertical) {
    int a = x >= 0 && y >= 0 && x < GN && y < GN ? bld_id[y][x] : 0;
    if (vertical) --x; else --y;
    int b = x >= 0 && y >= 0 && x < GN && y < GN ? bld_id[y][x] : 0;
    return cutaway_building_id && (a == cutaway_building_id || b == cutaway_building_id);
}
static int storey_wall_visible(int L, int x, int y, int vertical) {
    return L <= view_lv() || !storey_wall_owner(x, y, vertical);
}
static int bld_seen(const Bld *b) {   // (Cutaway) only the *controlled* Sim can open this building's roof
    if (mode != M_LIVE) return mode == M_BUILD && tool == 5;
    if (o_roof == 2 || o_roof == 1) return ds_camera_roof_visible(o_roof, 0);
    /* The cutaway belongs to the camera, not any household member.
     * When an unselected Sim goes inside, the exterior must stay intact.
     * Use actual enclosed cells, not the bounding box of L courtyards. */
    return ds_camera_roof_visible(o_roof, camera_building() == (int)(b - blds) + 1);
}
static u32 roof_bits(void) { bld_scan(); u32 m = 0; for (int i = 0; i < nbld; i++) if (bld_seen(&blds[i])) m |= 1u << i; return m; }
#if defined(DSTEST) && defined(DS_ROOF_STAIRS_TEST)
int roof_stair_height, roof_stair_sections, roof_stair_floor, roof_stair_triangles;
#endif
static void roof_draw(int top) {   // (D82) a roof over each rectangle of the building that stands as high as its neighbours: an L's garage wing has its own roof (not the body's over the notch), a loft only covers its part
    bld_scan(); static const s16 PIT[3] = { 110, 170, 250 }; static u8 dn[GN][GN];
    unsigned visible = 0;
    for (int i = 0; i < nbld; ++i) if (bld_seen(&blds[i])) visible |= 1u << i;
    if (!visible) return;
    /* Low bits are the ceiling's storey; bit 7 marks an emitted rectangle.
     * Reuse the existing scratch grid: no new permanent render buffer.
     * Enclosed upstairs stairwells must share the bedroom's roof even
     * though their intentionally open floor tiles have value zero. */
    ds_roof_height_map(&dn[0][0], &uflr[0][0][0], &uhwl[0][0][0],
                       &uvwl[0][0][0], GN, top);
#if defined(DSTEST) && defined(DS_ROOF_STAIRS_TEST)
#ifdef DS_ROOF_STAIRS_LEGACY
    /* Exact historical support rule, available only in this A/B replay. */
    for (int y = 0; y < GN; ++y) for (int x = 0; x < GN; ++x) {
        dn[y][x] = 0;
        for (int L = UPN; L > 0; --L) if (uflr[L - 1][y][x]) { dn[y][x] = (u8)L; break; }
    }
#endif
    roof_stair_height = dn[3][9]; roof_stair_floor = uflr[0][3][9];
    roof_stair_sections = 0; int before_roof_polys = polys;
#endif
    for (int i = 0; i < nbld; i++) { const Bld *b = &blds[i]; if (!(visible & (1u << i))) continue;
        u16 wc = WALLC[0]; { int v = hwl[b->y0][b->x0]; if ((v >= 1 && v <= 4) || (v >= 7 && v <= 12)) wc = WALLC[v - 1]; }
        for (int y = b->y0; y <= b->y1; y++) for (int x = b->x0; x <= b->x1; x++) { if (bld_id[y][x] != i + 1 || (dn[y][x] & 0x80)) continue;
            int lv = dn[y][x], w = 1, d = 1;
            while (x + w <= b->x1 && bld_id[y][x + w] == i + 1 && dn[y][x + w] == lv) w++;
            for (;;) { if (y + d > b->y1) break; int ok = 1; for (int k = 0; k < w; k++) if (bld_id[y + d][x + k] != i + 1 || dn[y + d][x + k] != lv) ok = 0; if (!ok) break; d++; }
            for (int j = 0; j < d; j++) for (int k = 0; k < w; k++) dn[y + j][x + k] |= 0x80;
#if defined(DSTEST) && defined(DS_ROOF_STAIRS_TEST)
            roof_stair_sections++;
#endif
            int X0, Z0, X1, Z1;
            ds_floor_bounds(x, y, w, d, T, LOTN, &X0, &Z0, &X1, &Z1);
            /* Eaves only on EXPOSED borders. Overhang on an internal
             * join made two pitched roofs occupy the same depth plane. */
            if (ds_roof_eave_clear(&bld_id[0][0], &dn[0][0], GN, x, y, w, d, lv, DS_ROOF_WEST)) X0 -= T / 3;
            if (ds_roof_eave_clear(&bld_id[0][0], &dn[0][0], GN, x, y, w, d, lv, DS_ROOF_EAST)) X1 += T / 3;
            if (ds_roof_eave_clear(&bld_id[0][0], &dn[0][0], GN, x, y, w, d, lv, DS_ROOF_NORTH)) Z0 -= T / 3;
            if (ds_roof_eave_clear(&bld_id[0][0], &dn[0][0], GN, x, y, w, d, lv, DS_ROOF_SOUTH)) Z1 += T / 3;
            int ry = -40 - WHF * (lv + 1);
            roof_shape(X0, Z0, X1, Z1, ry, b->sty,
                       PIT[b->pit < 3 ? b->pit : 1], ROOFC[b->col % 6], wc); } }
#if defined(DSTEST) && defined(DS_ROOF_STAIRS_TEST)
    roof_stair_triangles = polys - before_roof_polys;
#endif
}
static void draw_floors(int L) {   // floors as the biggest same-type rectangles: no seams for the edge anti-aliasing to show the grass through (upstairs: slabs, so a storey has a thickness)
    static u8 dn[GN][GN]; memset(dn, 0, sizeof dn); u8 (*fl)[GN] = FLv(L);
    for (int y = 0; y < GN; y++) for (int x = 0; x < GN; x++) { int t = fl[y][x]; if (!t || dn[y][x] || !storey_cell_visible(L, x, y)) continue; int w = 1, d = 1;
        while (x + w < GN && fl[y][x + w] == t && !dn[y][x + w] && storey_cell_visible(L, x + w, y)) w++;
        for (;;) { if (y + d >= GN) break; int ok = 1; for (int k = 0; k < w; k++) if (fl[y + d][x + k] != t || dn[y + d][x + k] || !storey_cell_visible(L, x + k, y + d)) ok = 0; if (!ok) break; d++; }
        for (int j = 0; j < d; j++) for (int k = 0; k < w; k++) dn[y + j][x + k] = 1;
        { static const s8 FT[5] = { TX_WOOD_DECK, TX_POOL_TILE, TX_SOIL, TX_GRAVEL, TX_PAVING }; tx_want = FT[t >= 1 && t <= 5 ? t - 1 : 0]; }   // (D43: wood, tiles, carpet, rush mat, slate)
        /* The old +/-4 overlap placed two different floor materials at the
         * same depth along every threshold: visible flicker/bleed-through.
         * Exact shared edges preserve watertight geometry without Z fights. */
        int X0, Z0, X1, Z1, ci = (t >= 1 && t <= 5) ? t - 1 : 0;
        ds_floor_bounds(x, y, w, d, T, LOTN, &X0, &Z0, &X1, &Z1);
        if (!L) ground(X0, Z0, X1, Z1, -40, FLOORC[ci]);
        else block(X0, Z0, X1, Z1, 30, -40, C15(24, 22, 19), FLOORC[ci]); }
    tx_want = -1;
}
static u32 *wsig;          // (D39) set: draw_walls only mixes which walls are cut down into *wsig (the still list's signature)
static void draw_walls(int L, int yaw) {   // thin walls (a skirting board, the wall, a pale cap) and proper doors
    u8 (*hw)[GN] = HWv(L); u8 (*vw)[GN + 1] = VWv(L);
    int inside=0;
    if(mode==M_LIVE&&o_roof!=1&&ctl>=0&&ctl<nsim&&slv[ctl]==L){
        int cx=fdiv(sims[ctl].x+8,16),cy=fdiv(sims[ctl].y+8,16);
        inside=ds_cell_enclosed(&hw[0][0],&vw[0][0],GN,cx,cy);
    }
    int allow_cut=ds_wall_cutaway_allowed(mode==M_LIVE,o_roof,inside);
    int th = T / 16, whf = WHF, whl = T * 2, cs = cosLerp(yaw), sn = sinLerp(yaw); int tx0 = mode == M_LIVE ? camx : 0, tz0 = mode == M_LIVE ? camz : 0;
    for (int y = 0; y <= GN; y++) for (int x = 0; x < GN; x++) { int v = hw[y][x]; if (!v || !storey_wall_visible(L, x, y, 0)) continue;
        int cut = storey_wall_owner(x, y, 0), e = x + 1;
        if (v != 5 && v != 6) while (e < GN && hw[y][e] == v && storey_wall_visible(L, e, y, 0) && storey_wall_owner(e, y, 0) == cut) e++;   // runs of the same wall are one piece (the polygon budget)
        int mx = (tl(x * 2) + tl(e * 2)) / 2, mz = tl(y * 2); int near = allow_cut && (mode != M_LIVE || cut) && (((mx - tx0) * -sn + (mz - tz0) * cs) >> 12) > 2000;
        if (wsig) { *wsig = (*wsig ^ (u32)(near + x * 2 + y * 64)) * 16777619u; x = e - 1; continue; }
        if (v == 5 ? (dpass != 0 && dpass != 2) : (dpass != 0 && dpass != 1)) { x = e - 1; continue; }   // (doors open and shut as the sims pass: they are drawn with what moves)
        if (v == 5) { door_open = 0; for (int q = 0; q < nsim; q++) if (slv[q] == L && abs(sims[q].x - x * 16) < 26 && abs(sims[q].y - (y * 16 - 8)) < 26) door_open = 1; }
        int through0 = v != 6 && y > 0 && y < GN && vw[y - 1][x] && vw[y][x], through1 = v != 6 && y > 0 && y < GN && e <= GN && vw[y - 1][e] && vw[y][e];   // does a wall run right across the end? then stop inside it (no poking out)
        wall_seg(tl(x * 2) - (through0 ? -6 : th + 4), tl(y * 2) - th, tl(e * 2) + (through1 ? -6 : th + 4), tl(y * 2) + th, v, 0, near ? whl : whf); x = e - 1; }
    for (int x = 0; x <= GN; x++) for (int y = 0; y < GN; y++) { int v = vw[y][x]; if (!v || !storey_wall_visible(L, x, y, 1)) continue;
        int cut = storey_wall_owner(x, y, 1), e = y + 1;
        if (v != 5 && v != 6) while (e < GN && vw[e][x] == v && storey_wall_visible(L, x, e, 1) && storey_wall_owner(x, e, 1) == cut) e++;
        int mx = tl(x * 2), mz = (tl(y * 2) + tl(e * 2)) / 2; int near = allow_cut && (mode != M_LIVE || cut) && (((mx - tx0) * -sn + (mz - tz0) * cs) >> 12) > 2000;
        if (wsig) { *wsig = (*wsig ^ (u32)(near + x * 4096 + y * 128)) * 16777619u; y = e - 1; continue; }
        if (v == 5 ? (dpass != 0 && dpass != 2) : (dpass != 0 && dpass != 1)) { y = e - 1; continue; }
        if (v == 5) { door_open = 0; for (int q = 0; q < nsim; q++) if (slv[q] == L && abs(sims[q].x - (x * 16 - 8)) < 26 && abs(sims[q].y - y * 16) < 26) door_open = 1; }
        int through0 = v != 6 && x > 0 && x < GN && hw[y][x - 1] && hw[y][x], through1 = v != 6 && x > 0 && x < GN && e <= GN && hw[e][x - 1] && hw[e][x];
        wall_seg(tl(x * 2) - th, tl(y * 2) - (through0 ? -6 : th + 12), tl(x * 2) + th, tl(e * 2) + (through1 ? -6 : th + 12), v, 1, near ? whl : whf); y = e - 1; }
}
static int view_lv(void) { return mode == M_LIVE ? slv[ctl] : ed_lv; }   // the storey you are looking at: the ones above it are cut away
static u8 ID2CH[NITEM];
static int show_lv(void) {
    /* Consider all live storeys; the cell/wall filters cut only the
     * controlled building. Buy/Build retain their selected-floor view. */
    return ds_visible_storey_top(top_lv(), view_lv(), mode == M_LIVE, o_roof, 0,
                                 mode == M_BUILD && tool == 5);
}
static int roof_seen(int top) {   // (D39, from roof_draw) 0: Cutaway hides the roof because someone is up there
    int x0, y0, x1, y1; if (!lv_box(top, &x0, &y0, &x1, &y1)) return 0;
    if (mode == M_LIVE && o_roof == 0) for (int q = 0; q < nsim; q++) { int cx = fdiv(sims[q].x + 8, 16), cy = fdiv(sims[q].y + 8, 16); if (slv[q] == top && cx >= x0 && cx < x1 && cy >= y0 && cy < y1) return 0; }
    return 1;
}
static int obj_far(const Obj *o) { ob_x = tl(o->x * 2) + T / 6; ob_z = tl(o->y * 2) + T / 6; return mode == M_LIVE && lod_far(); }
static void draw_build(int yaw) {   // (D39) dpass 1: the still part (recorded once), 2: what moves (every frame), 0: both
    int st = dpass == 0 || dpass == 1, mv = dpass == 0 || dpass == 2, wd = dpass == 0 || dpass == 3, it = dpass == 0 || dpass == 4;
#if defined(DSTEST)
    /* Test telemetry describes the most recently built world display list,
     * not the cumulative number of shells emitted since game startup.
     * Cached lists retain their last values until they are rebuilt. */
    if (wd && mode == M_LIVE) {
        ds_proxy_shells = 0;
        ds_proxy_triangles = 0;
        ds_proxy_near_attempts = 0;
        ds_proxy_near_bodies = 0;
        ds_proxy_near_degraded = 0;
    }
#endif   // (D41: 1 the lot's build, 4 its things, 3 the world round it, 2 what moves)
    int lawn7 = t7() && ((nb[1][1].lot >= LOT_HOUSE && nb[1][1].lot <= LOT_TWO) || nb[1][1].lot == LOT_PARK);   // (D80: version 7, as the PS1: a home's yard and a park are lawn even in a dry town)
    u16 lawn = land_col(lawn7 ? BT_GRASS : nb[1][1].terrain);
    if (dpass == 3) goto world;
    int ltx = lawn7 ? TX_GRASS : nb[1][1].terrain == BT_BEACH || nb[1][1].terrain == BT_DESERT || zone == Z_ISLAND || zone == Z_TOWN ? TX_SAND : nb[1][1].terrain == BT_ROCKY ? TX_GRAVEL : TX_GRASS;
    if (st&&!ds_relief_active()) { gx_pid(1); tx_want = ltx; ground(tl(0), tl(0), tl(GN * 2), tl(GN * 2), 0, lawn);   // the lawn (sand on a beach): one quad and big darker squares (every polygon counts on the DS)
        if (o_chk) for (int z = 0; z < GN; z += 2) for (int x = 0; x < GN; x += 2) if (((x + z) / 2) & 1) { int e = x + 2 > GN ? GN : x + 2, f = z + 2 > GN ? GN : z + 2; if (flr[z][x] || flr[z][e - 1] || flr[f - 1][x] || flr[f - 1][e - 1]) continue; ground(tl(x * 2), tl(z * 2), tl(e * 2), tl(f * 2), -20, shade(lawn, 7)); }
        if (!zone && !t7()) ground(tl(0), tl(26) - 30, tl(GN * 2), tl(26), -20, C15(14, 24, 10));   // a low hedge line along the back of the plot (no more posts sticking out)
        tx_want = TX_PAVING; if (!zone && !t7()) block(tl(door_cx * 2) + T / 2, tl(door_cy * 2 + 1), tl(door_cx * 2 + 2) - T / 2, tl(26), 0, -26, C15(19, 18, 16), C15(23, 22, 20)); tx_want = -1; }   // a path from the front door to the pavement
    if (dpass == 2) PROF(10);
    int top = top_lv(), vl = view_lv(), show = show_lv(); if (dpass == 2) PROF(9);
    for (int L = show; L >= 0; L--) {   // (from the storey you look at down: the DS draws at most 2048 polygons, and what is sent last is what it drops)
        gy_off = -WHF * L; lod_force = L < vl;   // (the things on the storeys under yours: simple boxes)
        if (st) { gx_pid(1); draw_floors(L); }
        gx_pid(2); draw_walls(L, yaw);
        if (mv) { if (dpass == 2) PROF(6); for (int i = 0; i < nsim; i++) if (slv[i] == L && storey_cell_visible(L, fdiv(sims[i].x + 8, 16), fdiv(sims[i].y + 8, 16))) { gx_pid(8 + i); sim3d(i, yaw); }   // sims first: they always get their polygons
            if (dpass == 2) PROF(7);
            for (int i = 0; i < nobj; i++) if (OBJ_LV(&objs[i]) == L && storey_cell_visible(L, objs[i].x, objs[i].y) && ID2CH[OBJ_ID(&objs[i])] == 0xDC) gx_pid(16 + i % 40), obj3d(objs[i].x, objs[i].y, IT_OF(&objs[i]), objs[i].rot, 0); }   // (the hens peck about: they move)
        if (it) for (int i = 0; i < nobj; i++) {   // then the items, nearest the camera first in budget terms: far ones are skipped when the DS runs out of polygons
            if (OBJ_LV(&objs[i]) != L || !storey_cell_visible(L, objs[i].x, objs[i].y)) continue;
            if (mode == M_LIVE) { int ox2 = tl(objs[i].x * 2) - camx, oz2 = tl(objs[i].y * 2) - camz; if (!on_board && abs(ox2) + abs(oz2) > 9000 && polys > 3600) continue; }
            if (ds_item_over_budget(polys, i >= yard_i0)) continue;
            int lf_ = lod_force;
            if (polys > DS_RENDER_FRAME_TRI_LIMIT - DS_RENDER_WORLD_RESERVE - 240)
                lod_force = 1; /* low-polygon model before skipping the object */   // (D86: short of polygons a thing is one box, not dropped: the rooms were bare)   // (D81: the yard's things come last in the list: the rooms leave them a share of the budget, so the hedges and planters are not what runs out)
            gx_pid(16 + i % 40); obj3d(objs[i].x, objs[i].y, IT_OF(&objs[i]), objs[i].rot, 0); lod_force = lf_; } }
    gy_off = 0; lod_force = 0; if (dpass == 2) PROF(6);
world:
    if (wd) { gx_pid(3); if (mode == M_LIVE) { draw_near_shells(yaw); draw_world(yaw); } else {   // (D36: the street round the plot after the house, so the house is never what the DS's polygon list drops)
        tx_want = TX_ASPHALT; ground(tl(-14), tl(-9), tl(40), tl(-2), 0, C15(7, 7, 9)); ground(tl(-14), tl(28), tl(40), tl(35), 0, C15(7, 7, 9)); tx_want = TX_PAVING;   // two proper streets, three cells wide
        block(tl(-14), tl(-2), tl(40), tl(0), 0, -14, C15(20, 20, 20), C15(24, 24, 24)); block(tl(-14), tl(26), tl(40), tl(28), 0, -14, C15(20, 20, 20), C15(24, 24, 24));   // pavements
        tx_want = -1; for (int x = -13; x < 40; x += 4) { ground(tl(x), tl(-6) - 14, tl(x) + T * 2, tl(-6) + 14, -6, C15(28, 26, 8)); ground(tl(x), tl(31) - 14, tl(x) + T * 2, tl(31) + 14, -6, C15(28, 26, 8)); }   // lane dashes (flat: one quad each, not five)
        tx_want = TX_GRASS; ground(tl(-14), tl(-9), tl(40), tl(35), 90, seas(C15(7, 16, 6))); tx_want = -1;   // grass all round, so the lot does not float
        if (polys < 2600) for (int i = 0; i < 5; i++) { tree(tl(-6 + (i * 7) % 5 * 1), tl(2 + i * 5), T * 2); tree(tl(GN * 2 + 3 - (i * 5) % 4), tl(1 + i * 5), T * 2); }
        if (o_look && gxb) { int X = (gx_far + 9) * 1024; if (X > 32000) X = 32000; gx_c0(0x11); gx_id(0x1B); gxb[gxn++] = 4 * 4096; gxb[gxn++] = 4096; gxb[gxn++] = 4 * 4096; gx_lv = 0; ground(-X, -X, X, X, 180, C15(7, 16, 6)); gx_c1(0x12, 1); gx_lv = 0; }   // (D40: land to the haze, not a lot floating in the sky)
        } }
    if (mv) { gx_pid(6); dog_draw(); ghost_draw(); }
    if (st) { gy_off = 0; gx_pid(4); roof_draw(top); }   // (D42: each building's own roof over its own top storey)
    if (mode == M_LIVE) { if (mv) { PROF(2); gx_pid(56); draw_city(yaw); PROF(7); } if (wd) { gx_pid(3); draw_far_all(yaw); } }
    gy_off = -WHF * vl;
    if (mv && mode == M_LIVE && !on_board && slv[ctl] == vl && free_walk(&sims[ctl])) {
        // Follow the actual destination across lot changes. Keep the edges
        // of the ground tile visible, and clear the cue as soon as we stop.
        int x = sims[ctl].tx / 16, y = sims[ctl].ty / 16;
        int X = tl(x * 2 + 1), Z = tl(y * 2 + 1);
        ground(X-T/2, Z-T/2, X+T/2, Z+T/2, -36-(vl ? 0 : ds_relief_grade(x,y)), C15(31,31,12));
    }
    if (mv && (mode == M_BUY || mode == M_BUILD)) {   // the cursor
        ground(tl(pcx * 2), tl(pcy * 2), tl(pcx * 2 + 2), tl(pcy * 2 + 2), -80, C15(31, 31, 31));
        if (mode == M_BUY && pick >= 0) obj3d(pcx, pcy, &ITEMS[pick], prot, 1);
    }
    gy_off = 0;
}
static u32 world_sig(void) {   // (D41) what the world round the lot depends on
    u32 h = 2166136261u; h = (h ^ (u32)(mode == M_LIVE)) * 16777619u; h = (h ^ (u32)zone) * 16777619u; h = (h ^ (u32)lot_bx) * 16777619u; h = (h ^ (u32)lot_by) * 16777619u; h = (h ^ (u32)nb_ok) * 16777619u;
    h = (h ^ bm_seed()) * 16777619u;
    h = (h ^ (u32)bm_gen) * 16777619u;
    h = (h ^ (u32)bm_edit_stamp) * 16777619u;
    h = (h ^ (u32)ds_relief_active()) * 16777619u;
    h = (h ^ (u32)(ring_r | gx_far << 4 | o_look << 10 | o_out << 12 | lit_on << 13 | o_det << 14 | o_chk << 15 | o_tex << 16)) * 16777619u;
    h = (h ^ (u32)fm_season()) * 16777619u; for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) h = (h ^ nb_pop[j][i]) * 16777619u; return h; }
static u32 still_sig(int yaw, int part) {   // (D39) everything a still list depends on: when this changes, it is recorded again (D41: part 0 the build, 1 the things)
    u32 h = 2166136261u + (u32)part;
    #define HM(v) h = (h ^ (u32)(v)) * 16777619u
    HM(cutaway_building_id); HM(fm_season()); HM(mode); HM(zone); HM(bm_seed()); HM(bm_gen); HM(bm_edit_stamp); HM(ds_relief_active()); HM(lot_bx); HM(lot_by); HM(nb_ok); HM(nobj); HM(roof_st); HM(tool); HM(ed_lv); HM(view_lv()); HM(door_cx + door_cy * 32); HM(lit_on); HM(lit_sgn);
    int show = show_lv(), top = top_lv(); HM(show); HM(top); if (part == 0) { HM(roof_bits()); HM(roof_st | lot_seed << 2); }
    HM(o_det | o_chk << 1 | o_shd << 2 | o_lit << 3 | o_roof << 4 | o_dd << 6 | o_sty << 8 | o_trf << 10 | o_look << 12 | o_out << 14 | ring_r << 16 | prof_full << 20 | o_tex << 22);
    h = ds_floor_signature(h, &flr[0][0], sizeof flr);
    if (part == 0) { const u8 *q = &hwl[0][0]; for (unsigned k = 0; k < sizeof hwl; k++) HM(q[k]); q = &vwl[0][0]; for (unsigned k = 0; k < sizeof vwl; k++) HM(q[k]); }
    if (top) { const u8 *q = &uflr[0][0][0]; for (unsigned k = 0; k < sizeof uflr; k++) if (q[k]) HM(k * 256 + q[k]); q = &uhwl[0][0][0]; for (unsigned k = 0; k < sizeof uhwl; k++) if (q[k]) HM(k * 256 + q[k]); q = &uvwl[0][0][0]; for (unsigned k = 0; k < sizeof uvwl; k++) if (q[k]) HM(k * 256 + q[k]); }
    if (part == 1) for (int i = 0; i < nobj; i++) { const Obj *o = &objs[i]; HM(o->x | o->y << 8 | o->c << 16 | (u32)o->i << 24); HM(o->rot);
        if (mode == M_LIVE) { int ox2 = tl(o->x * 2) - camx, oz2 = tl(o->y * 2) - camz; HM((!on_board && abs(ox2) + abs(oz2) > 9000) | obj_far(o) << 1); } }
    for (int k = 0; k < 4; k++) HM(fm_n[k] | fm_g[k] << 8 | fm_dry[k] << 16); HM(fm_pest);
    for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) HM(nb_pop[j][i]);
    if (part == 0) { wsig = &h; for (int L = show; L >= 0; L--) draw_walls(L, yaw); wsig = 0; }
    #undef HM
    return h;
}

// ============ the Sims-style game: LIVE (status on the top screen, the lot and its icons on the bottom, touch to play) ============
static const char *const NEEDN[6] = { "Hunger", "Fun", "Energy", "Social", "Bladder", "Hygiene" };
static int menu_sel, menu_tab, menu_open, speed = 1, yaw_t = 4096, live_yaw = 4096, live_dist = 12000, camx, camz, cas_tab, cas_done, cas_stage, cas_page;
enum { CS_BASICS, CS_LOOKS, CS_HAIR, CS_OUTFIT, CS_TRAITS, CS_DONE, CS_N };   // (D67) Create-a-Sim's six steps, as The Sims 3 has them
static int cas_step, cas_sub;


static int scene_music_context_ds(void) {
    if (mg_ui) return -1;
    int menu=mode==M_BUY || mode==M_BUILD ? SC_MENU_BUILD : mode==M_MAP || travel_ui ? SC_MENU_TRAVEL : SC_MENU_NONE;
    if (menu==SC_MENU_NONE && mode!=M_LIVE) return -1;
    int lot=nb_ok ? nb[1][1].lot : LOT_HOUSE, terrain=nb_ok ? nb[1][1].terrain : BT_GRASS;
    int street=nb_ok && zone==Z_CITY && (sims[ctl].x>=13*16 || sims[ctl].y>=13*16);
    return scene_music_role(menu,zone==Z_ISLAND,on_board,0,lot,terrain,street);
}
static void lot_go(int bx, int by) {   // (D37) the household goes to a lot: the one it was on is kept, the new one entered, everyone at its arrival spot
    lot_save(); lot_enter(bx, by); place_sims(); if (dog_have) dog_reset(); city_spawn(); nb_ok = 1; popup = 0; menu_open = 0; travel_ui = craft_ui = farm_ui = 0; cam_free = 0; set_mode(M_LIVE); life_ver++; }
// ---- CASTAWAY ISLAND (D37): gathering, the secrets, the crafts and the raft, as the PS1's (sim.c gather_done, island.c) ----
// ---- FARM LIFE (D38): the farm's day and what a tap on its things offers (the PS1's words and numbers, sentence case) ----
static const char *const FMN[6] = { "Wheat", "Corn", "Tomatoes", "Pumpkins", "Eggs", "Milk" };
static const u8 FM_PR[6] = { 4, 7, 9, 16, 5, 10 };   // (the PS1's market prices)
static u32 fm_rs = 12345;
static u32 fm_rand(void) { fm_rs = hsh(fm_rs + (u32)minutes * 2654435761u + 77u); return fm_rs; }
static int fm_need(int k) { static const u8 d[4] = { 2, 3, 3, 4 }; int n = d[k] - (fm_skl(ctl) >= 5 ? 1 : 0); return n < 2 ? 2 : n; }   // nights of watered growth to be ready
static int fm_have(int k) { return k < 4 ? fm_stock[k] : k == 4 ? fm_egg : fm_milk; }
static void fm_take(int k, int n) { if (k < 4) fm_stock[k] -= (u16)n; else if (k == 4) fm_egg -= (u16)n; else fm_milk -= (u16)n; }
static int fm_fest(void) { int mn = minutes % 1440; return (o_rt && rt_mon >= 0 ? (minutes / 1440) % 7 == 5 && rt_md <= 7 : st_days % 10 == 9) && mn >= 600 && mn < 1320; }   // (Real time: the month's first Saturday)   // (the PS1's festival: the tenth day of each season, 10am to 10pm)
static void fm_sk(int i, int v) { if (i >= 0 && i < SIM_MAX) { v = trf_farm_sk(&dtr[i], v); fsk[i] = (u16)(fsk[i] + v > 60000 ? 60000 : fsk[i] + v); } }   // (D73: E_SK_FARM)
static char fm_say_b[4][48]; static int fm_say_k;
static void fm_say(const char *fmt, int v) { char *b = fm_say_b[fm_say_k++ & 3]; sprintf(b, fmt, v); say(b); }   // (say keeps the pointer: a few buffers in turn)
static void farm_midnight(void) {   // the PS1's farm_midnight: the crops grow where watered, wither after three dry nights, frost in winter, pests; the buyer's order; eggs and milk from fed animals
    int se = fm_season();
    if (fm_up & 1) fm_wet = 15;   // (a sprinkler; the DS has no rain)
    for (int k = 0; k < 4; k++) { if (!fm_n[k]) continue;
        if (se == 3 && !(fm_up & 4)) { fm_n[k] = 0; fm_g[k] = 0; fm_dry[k] = 0; fm_fz &= ~(1 << k); fm_pest &= ~(1 << k); say("Frost killed a crop. A greenhouse helps"); continue; }
        if ((fm_pest >> k) & 1) { fm_pest &= ~(1 << k); fm_n[k] = (u8)((fm_n[k] + 1) / 2); say("Pests ate half a crop"); }
        if (fm_g[k] >= fm_need(k)) continue;
        if ((fm_wet >> k) & 1) { fm_g[k]++; fm_dry[k] = 0; if (fm_g[k] >= fm_need(k)) say("Crops are ready to harvest"); }
        else if (++fm_dry[k] >= 3) { fm_n[k] = 0; fm_g[k] = 0; fm_dry[k] = 0; fm_fz &= ~(1 << k); say("A crop withered. Water it!"); } }
    fm_wet = 0; fm_wc = 0; fm_fair = 0;
    { int any = 0; for (int k = 0; k < 4; k++) if (fm_n[k]) any = 1;
      if (any && !(fm_up & 2) && (int)(fm_rand() % 100) < (se == 1 ? 24 : 12)) { int k = (int)(fm_rand() % 4u); if (fm_n[k] && !((fm_pest >> k) & 1)) { static char b[40]; fm_pest |= (u8)(1 << k); sprintf(b, "Pests are at the %s! Spray", FMN[k]); say(b); } } }
    if (fm_ordq && fm_ordt && --fm_ordt == 0) { fm_ordq = 0; say("The order expired"); }
    if (!fm_ordq) { fm_ordk = (u8)(fm_rand() % 6u); fm_ordq = (u8)(5 + fm_rand() % 8u); fm_ordt = 5; }
    if (fm_hens && (fm_fed & 1)) { int v = fm_pe + fm_hens * (1 + (fm_skl(ctl) >= 4)); fm_pe = (u16)(v > 60 ? 60 : v); }
    if (fm_cows && (fm_fed & 2)) { int v = fm_pm + fm_cows * (1 + (fm_skl(ctl) >= 6)); fm_pm = (u16)(v > 40 ? 40 : v); }
    fm_fed = 0;
}
static int fm_pay(int v) { if (funds < v) { say("Your wallet says no!"); return 0; } funds -= v; return 1; }
static int act_stand(const Sim *m, int obj, int *tx, int *ty, int inside_plot);
static void fm_work(int i, int o, int t, int need, int amt) {   // walk to a free, reachable cell by the crop bed / farm equipment
    if (i < 0 || i >= nsim || o < 0 || o >= nobj) return;
    Sim *m = &sims[i]; int tx, ty;
    if (!act_stand(m, o, &tx, &ty, 0)) { if (i == ctl) say("No clear way to use that"); return; }
    m->tx = tx; m->ty = ty; m->act = need; m->act_amt = amt;
    m->face = t; m->act_obj = o; m->act_left = 0;
}
enum { FC_PLANT = 100, FC_HARV = 104, FC_SPRAY, FC_WATER, FC_EGGS = 110, FC_HEN, FC_FEEDH, FC_MILK, FC_COW, FC_FEEDC, FC_SELL = 120, FC_ORDER, FC_FAIR, FC_FERT, FC_UP, FC_EAT, FC_LEDGER, FC_NOORDER };
static char fm_lab[8][28];
static int farm_acts(int c, const char **lab, int *code) {   // the PS1's choices for the crop bed, the hen coop, the cow and the farm stand (0: not a farm thing)
    int n = 0;
    #define FA(k, ...) do { sprintf(fm_lab[n], __VA_ARGS__); lab[n] = fm_lab[n]; code[n] = (k); n++; } while (0)
    if (c == 0xDB) { static const char *const cn[4] = { "Wheat $2", "Corn $4", "Tomatoes $5", "Pumpkin $8" }; int any = 0, rdy = 0;
        for (int k = 0; k < 4; k++) if (fm_n[k]) { any = 1; if (fm_g[k] >= fm_need(k)) rdy = 1; }
        if (rdy) FA(FC_HARV, "Harvest"); if (fm_pest) FA(FC_SPRAY, "Spray Pests $3"); if (any) FA(FC_WATER, "Water the Crops");
        for (int k = 0; k < 4 && n < 8; k++) FA(FC_PLANT + k, "Plant %s", cn[k]); }
    else if (c == 0xDC) { if (fm_pe) FA(FC_EGGS, "Collect %d Eggs", fm_pe); if (fm_hens < 6) FA(FC_HEN, "Buy a Hen $40"); if (fm_hens && !(fm_fed & 1)) FA(FC_FEEDH, "Feed the Hens $2"); }
    else if (c == 0xDD) { if (fm_pm) FA(FC_MILK, "Milk the Cows (%d)", fm_pm); if (fm_cows < 3) FA(FC_COW, "Buy a Cow $250"); if (fm_cows && !(fm_fed & 2)) FA(FC_FEEDC, "Feed the Cows $5"); }
    else if (c == 0xDE) { static const char *const upn[4] = { "Sprinkler $400", "Scarecrow $120", "Greenhouse $900", "Tractor $1500" };
        int tot = fm_stock[0] + fm_stock[1] + fm_stock[2] + fm_stock[3] + fm_egg + fm_milk;
        if (tot) FA(FC_SELL, "Sell Produce (%d)", tot);
        if (fm_ordq) FA(fm_have(fm_ordk) >= fm_ordq ? FC_ORDER : FC_NOORDER, "Order: %d %s", fm_ordq, FMN[fm_ordk]);
        if (fm_fest() && !fm_fair && fm_stock[3]) FA(FC_FAIR, "Enter the Fair");
        FA(FC_FERT, "Fertilizer $6");
        for (int k = 0; k < 4; k++) if (!((fm_up >> k) & 1)) { FA(FC_UP, "%s", upn[k]); break; }
        if (fm_stock[1] + fm_stock[2] + fm_stock[3] + fm_egg + fm_milk >= 2 && n < 7) FA(FC_EAT, "Eat a Fresh Meal");
        if (n < 8) FA(FC_LEDGER, "Farm Ledger"); }
    else return 0;
    if (!n) FA(-1, "Look");
    #undef FA
    return n;
}
/* A refused physical request must leave the entire farm transaction intact.
 * Check the actor, matching equipment and its approach before any handler
 * spends money, rolls yield, consumes stock or grants skill. Information-only
 * choices may still be read from the panel without beginning physical work. */
static int farm_approach(int code, int i, int o) {
    int want = code >= FC_PLANT && code <= FC_WATER ? 0xDB :
               code >= FC_EGGS && code <= FC_FEEDH ? 0xDC :
               code >= FC_MILK && code <= FC_FEEDC ? 0xDD :
               code >= FC_SELL && code <= FC_NOORDER ? 0xDE : 0;
    if (!want || i < 0 || i >= nsim || o < 0 || o >= nobj ||
        OBJ_ID(&objs[o]) >= NITEM || ID2CH[OBJ_ID(&objs[o])] != want ||
        OBJ_LV(&objs[o]) != slv[i]) {
        say("That farm equipment is not available"); return 0;
    }
    if (!(IT_OF(&objs[o])->mask & (1 << stage_of(sims[i].age)))) {
        say("Too young to use that"); return 0;
    }
    if (code == FC_LEDGER || code == FC_NOORDER) return 1;
    int tx, ty;
    if (!act_stand(&sims[i], o, &tx, &ty, 0)) {
        say("No clear way to use that"); return 0;
    }
    return 1;
}
static void farm_do(int code, int i, int o) {   // the PS1's PC_F... codes
    if (!farm_approach(code, i, o)) return;
    Sim *s = &sims[i]; static char b[48];
    if (code >= FC_PLANT && code < FC_PLANT + 4) { static const u8 cost[4] = { 2, 4, 5, 8 }; int k = code - FC_PLANT;
        if (fm_n[k] >= 8) { say("That field is full"); return; }
        if (fm_n[k] && fm_g[k] >= fm_need(k)) { say("Harvest those first"); return; }
        if (!fm_pay(cost[k])) return; fm_work(i, o, 150, 1, 3);
        if (!fm_n[k]) { fm_g[k] = 0; fm_dry[k] = 0; fm_fz &= ~(1 << k); }
        if (fm_fert && !((fm_fz >> k) & 1)) { fm_fert--; fm_fz |= (u8)(1 << k); fm_n[k]++; fm_sk(i, 12); say("Fertilized: a bigger harvest"); return; }
        fm_n[k]++; fm_sk(i, 12); say("Planted. Now water it"); return; }
    switch (code) {
    case FC_WATER: { int any = 0, soaked = 1; for (int k = 0; k < 4; k++) if (fm_n[k]) { any = 1; if (!((fm_wet >> k) & 1) && fm_g[k] < fm_need(k)) soaked = 0; }
        if (!any) { say("Nothing is planted"); return; }
        for (int k = 0; k < 4; k++) if (fm_n[k] && fm_g[k] < fm_need(k)) fm_wet |= (u8)(1 << k);
        fm_work(i, o, 200, 1, 3); s->need[2] = cl100(s->need[2] - 2);
        if (soaked) { fm_wc += 2; say("Soaked already. Too much water?"); } else { fm_wc++; fm_sk(i, 10); say("Watered. They grow at night"); } return; }
    case FC_HARV: { int lv = fm_skl(i), got = 0;
        for (int k = 0; k < 4; k++) if (fm_n[k] && fm_g[k] >= fm_need(k)) { int y = fm_n[k] * (2 + lv / 3) + (int)(fm_rand() % (u32)(fm_n[k] + 1)); if ((fm_fz >> k) & 1) y = y * 3 / 2; if (fm_up & 8) y = y * 3 / 2;
            fm_fz &= ~(1 << k); fm_stock[k] = (u16)(fm_stock[k] + y > 999 ? 999 : fm_stock[k] + y); got += y; sprintf(b, "%d %s picked", y, FMN[k]); say(b); fm_n[k] = 0; fm_g[k] = 0; fm_dry[k] = 0; }
        if (!got) { say("Nothing is ready"); return; }
        fm_work(i, o, 260, 1, 4); fm_sk(i, 30 + got * 3); s->need[2] = cl100(s->need[2] - 4); life_ev(i, WN_HARVEST, 0); if (got >= 12) life_ev(i, WN_FUN, 0); return; }
    case FC_SPRAY: if (!fm_pest) { say("No pests"); return; } if (!fm_pay(3)) return; fm_pest = 0; fm_work(i, o, 120, 1, 2); fm_sk(i, 15); say("Sprayed: the pests are gone"); return;
    case FC_HEN: if (fm_hens >= 6) return; if (!fm_pay(40)) return; fm_hens++; say("A new hen! Feed it daily"); fm_sk(i, 15); return;
    case FC_COW: if (fm_cows >= 3) return; if (!fm_pay(250)) return; fm_cows++; say("A new cow! Moo"); fm_sk(i, 25); return;
    case FC_FEEDH: if (!fm_pay(2)) return; fm_fed |= 1; fm_work(i, o, 120, 1, 3); fm_sk(i, 8); say("The hens are fed: eggs by morning"); life_ev(i, WN_ANIMALS, 0); return;
    case FC_FEEDC: if (!fm_pay(5)) return; fm_fed |= 2; fm_work(i, o, 120, 1, 3); fm_sk(i, 10); say("The cows are fed: milk by morning"); life_ev(i, WN_ANIMALS, 0); return;
    case FC_EGGS: fm_egg = (u16)(fm_egg + fm_pe > 999 ? 999 : fm_egg + fm_pe); fm_say("%d eggs collected", fm_pe); fm_pe = 0; fm_sk(i, 15); return;
    case FC_MILK: fm_milk = (u16)(fm_milk + fm_pm > 999 ? 999 : fm_milk + fm_pm); fm_say("%d milked", fm_pm); fm_pm = 0; fm_work(i, o, 200, 1, 6); fm_sk(i, 20); return;
    case FC_SELL: { int tot = 0; for (int k = 0; k < 6; k++) tot += fm_have(k) * FM_PR[k] * (k == 3 && fm_season() == 2 ? 3 : 2) / 2; if (!tot) { say("Nothing to sell"); return; }
        tot = trf_farm_pay(&dtr[i], tot * (100 + fm_skl(i) * 4) / 100); funds += tot; memset(fm_stock, 0, sizeof fm_stock); fm_egg = fm_milk = 0; fm_say("Sold the produce: +$%d", tot); sfx(3); life_ev(i, WN_FARMSELL, 0); return; }   // (the PS1 adds charisma too: the DS has no such skill)
    case FC_NOORDER: say("Not enough for the order"); return;
    case FC_ORDER: { if (!fm_ordq || fm_have(fm_ordk) < fm_ordq) { say("Not enough for the order"); return; }
        int v = trf_farm_pay(&dtr[ctl], fm_ordq * FM_PR[fm_ordk] * 2); fm_take(fm_ordk, fm_ordq); funds += v; fm_ordq = 0; fm_ordt = 0; fm_sk(i, 25); fm_say("Order filled: +$%d", v); sfx(3); life_ev(i, WN_FARMSELL, 0); return; }
    case FC_FAIR: { if (!fm_stock[3] || fm_fair) { say("You have already entered"); return; } fm_stock[3]--; fm_fair = 1;
        int sc = 20 + fm_skl(i) * 8 + (fm_up & 8 ? 8 : 0) + (int)(fm_rand() % 40u), pz = sc >= 85 ? 500 : sc >= 60 ? 200 : 40; funds += pz; fm_sk(i, 40);
        fm_say(sc >= 85 ? "Best in show! +$%d" : sc >= 60 ? "Second prize! +$%d" : "A ribbon for trying +$%d", pz); if (sc >= 85) { life_ev(i, WN_FUN, 0); sfx(5); } return; }
    case FC_FERT: if (fm_fert >= 9) { say("The shed is full"); return; } if (!fm_pay(6)) return; fm_fert++; say("A bag of fertilizer"); return;
    case FC_UP: { static const int uc[4] = { 400, 120, 900, 1500 }; static const char *const un[4] = { "Sprinkler: auto water", "Scarecrow: no pests", "Greenhouse: no frost", "Tractor: bigger harvests" };
        int k = 0; while (k < 4 && ((fm_up >> k) & 1)) k++; if (k >= 4) return; if (!fm_pay(uc[k])) return; fm_up |= (u8)(1 << k); say(un[k]); return; }
    case FC_EAT: { int left = 2; for (int k = 3; k >= 1 && left; k--) while (left && fm_stock[k]) { fm_stock[k]--; left--; } while (left && fm_egg) { fm_egg--; left--; } while (left && fm_milk) { fm_milk--; left--; }
        fm_work(i, o, 150, 0, 40); say("Fresh from the farm!"); return; }
    case FC_LEDGER: service_open(SERVICE_FARM); if (fm_cday != (u8)st_days) { fm_cdone = 0; fm_cday = (u8)st_days; } if (!fm_built && !fm_last) fm_last = (u16)st_days; return;
    }
}
// ---- the farm ledger (farm_ui.c, FARM LIFE): build, market, contracts ----
#define FB_N 6
static const char *const FBNM[FB_N] = { "Barn", "Silo", "Orchard", "Beehives", "Farm Stand", "Windmill" };
static const char *const FBHINT[FB_N] = { "A roof for the animals. They thrive.", "Grain keeps. A steady income.", "Apples and pears every year.", "Honey, and the crops like the bees.", "Sell at better prices, and earn.", "The farm runs itself a little." };
static const int FBCOST[FB_N] = { 1500, 3000, 5000, 2000, 4000, 8000 }, FBINC[FB_N] = { 60, 110, 180, 80, 120, 300 }, FGPR[6] = { 4, 7, 9, 16, 5, 10 };
static int fl_rate(void) { int r = 0; for (int k = 0; k < FB_N; k++) if ((fm_built >> k) & 1) r += FBINC[k]; return r * (100 + fm_skl(ctl) * 8) / 100; }
static int fl_stand(void) { return (fm_built >> 4) & 1 ? 25 : 0; }
static int fl_days(void) { int d = st_days - fm_last; return d < 0 ? 0 : d > 30 ? 30 : d; }
static void fl_settle(void) { if (fm_built && st_days > fm_last) funds += fl_rate() * fl_days(); fm_last = (u16)st_days; }
static void fl_contract(int r, int *k, int *q) { u32 h = ((u32)st_days * 2654435761u + (u32)r * 40503u + 17u) >> 8; *k = (int)(h % 6u); *q = 3 + (int)((h >> 4) % 6u) + fm_skl(ctl) / 3; }
static int fl_rows(void) { return farm_tab == 0 ? FB_N + 1 : farm_tab == 1 ? 6 : 3; }
static int fl_sel = -1;
static void backdrop(void);
static int service_count(int which) { return which==SERVICE_TRAVEL?5:which==SERVICE_CRAFT?6:fl_rows(); }
static int *service_cursor(int which) { return which==SERVICE_TRAVEL?&travel_sel:which==SERVICE_CRAFT?&craft_sel:&fl_sel; }
static void service_clamp(int which) {
    if(which==SERVICE_FARM)farm_tab=CLAMP(farm_tab,0,2);
    int *sel=service_cursor(which);*sel=CLAMP(*sel,0,service_count(which)-1);
}
static void service_open(int which) {
    travel_ui=which==SERVICE_TRAVEL;craft_ui=which==SERVICE_CRAFT;farm_ui=which==SERVICE_FARM;
    if(which==SERVICE_FARM)farm_tab=0;
    *service_cursor(which)=0;msg_t=0;
}
static void service_page(int which,int delta) {
    service_clamp(which);int n=service_count(which),*sel=service_cursor(which),pages=(n+4)/5;
    *sel=(((*sel/5)+pages+delta)%pages)*5;msg_t=0;
}
static void service_row(int row,const char *label,const char *detail,int selected,int available) {
    int y=38+row*24;
    rect(8,y,240,23,selected?C15(1,13,13):PANB);
    if(selected)rect(8,y,3,23,C15(31,31,12));
    text_fit(16,y+2,FS_BODY,224,available?TXT:C15(21,23,25),label);
    text_fit(16,y+13,FS_SMALL,224,available?C15(25,28,31):C15(31,21,16),detail);
}
static void service_footer(int which,const char *hint) {
    const char *line=msg_t>0&&msg?msg:hint;
    text_fit(8,158,FS_SMALL,240,msg_t>0?C15(31,23,12):C15(25,28,31),line);
    int n=service_count(which),sel=*service_cursor(which);
    if(n>5){
        chip(8,168,48,24,"Prev",0);chip(60,168,48,24,"Next",0);
        char p[32];snprintf(p,sizeof p,"%d / %d",sel/5+1,(n+4)/5);
        text_box(112,168,64,12,FS_SMALL,TXT,AL_C,"A: choose");text_box(112,180,64,12,FS_SMALL,TXT,AL_C,p);
    } else {
        text_fit(8,172,FS_SMALL,168,TXT,"Up/Down: select  A: choose");
        text_fit(8,183,FS_SMALL,168,TXT,which==SERVICE_FARM?"L/R: tab  B/Start: back":"B/Start: back");
    }
    chip(184,168,64,24,"Back",0);
}
static unsigned service_sig(void) {
    if(!travel_ui&&!craft_ui&&!farm_ui&&popup!=6)return 0;
    unsigned h=(unsigned)travel_sel+(unsigned)craft_sel*7u+(unsigned)fl_sel*43u+(unsigned)farm_tab*307u+(unsigned)(minutes/60)*1237u;
    /* say() can reuse the same static buffer; hash the visible contents, not
     * its address, so a second rejection/result is painted immediately. */
    if(msg_t>0&&msg)for(const unsigned char *p=(const unsigned char *)msg;*p;p++)h=h*33u+*p;
    return h;
}
static void fl_act(int r) {
    static char b[48]; fl_sel = r;
    if (farm_tab == 0) {
        if (r == FB_N) { int d = fl_days(); if (!fm_built) { say("Build something first."); return; } if (!d) { say("Nothing new today."); return; } int pay = fl_rate() * d; fl_settle(); sprintf(b, "%d days of the farm: +$%d", d, pay); say(b); sfx(3); return; }
        if ((fm_built >> r) & 1) { say("Already built."); return; }
        if (funds < FBCOST[r]) { say("Not enough cash."); return; }
        fl_settle(); funds -= FBCOST[r]; fm_built |= (u16)(1 << r); fm_sk(ctl, 40); sprintf(b, "Built: %s", FBNM[r]); say(b); sfx(3); return; }
    if (farm_tab == 1) { int n = fm_have(r); if (!n) { say("None to sell."); return; }
        int pay = trf_farm_pay(&dtr[ctl], n * FGPR[r] * (100 + fl_stand()) / 100); fm_take(r, n); funds += pay; fm_sk(ctl, n); sprintf(b, "Sold %d %s: +$%d", n, FMN[r], pay); say(b); sfx(3); return; }
    { int k, q; fl_contract(r, &k, &q); if ((fm_cdone >> r) & 1) { say("Done today."); return; }
      if (fm_have(k) < q) { sprintf(b, "Need %d %s (have %d)", q, FMN[k], fm_have(k)); say(b); return; }
      int pay = trf_farm_pay(&dtr[ctl], q * FGPR[k] * 18 / 10); fm_take(k, q); funds += pay; fm_cdone |= (u8)(1 << r); fm_sk(ctl, q * 2); sims[ctl].need[1] = cl100(sims[ctl].need[1] + 10); sprintf(b, "Contract filled: +$%d", pay); say(b); sfx(3); }
}
static void farm_draw(void) {
    static const char *const tabs[3]={"Build","Market","Contracts"};char title[48],detail[64];
    service_clamp(SERVICE_FARM);backdrop();text_box(8,0,156,14,FS_HEAD,TXT,AL_L,"Farm Life");
    snprintf(title,sizeof title,"$%d",funds);text_box(164,0,84,14,FS_NUM,C15(16,31,16),AL_R,title);
    for(int k=0;k<3;k++)chip(8+k*80,14,80,24,tabs[k],farm_tab==k);
    int base=(fl_sel/5)*5,n=fl_rows();
    for(int r=base;r<n&&r<base+5;r++){
        int ready=1;
        if(farm_tab==0){
            if(r==FB_N){strcpy(title,"Collect farm income");snprintf(detail,sizeof detail,"%d days: $%d  ($%d/day)",fl_days(),fl_rate()*fl_days(),fl_rate());ready=fm_built&&fl_days()>0;}
            else {snprintf(title,sizeof title,"%s%s",FBNM[r],((fm_built>>r)&1)?" (built)":"");
                snprintf(detail,sizeof detail,"$%d: %s",FBCOST[r],FBHINT[r]);ready=!((fm_built>>r)&1)&&funds>=FBCOST[r];}
        } else if(farm_tab==1){
            int have=fm_have(r),pay=trf_farm_pay(&dtr[ctl],have*FGPR[r]*(100+fl_stand())/100);
            snprintf(title,sizeof title,"Sell %s",FMN[r]);snprintf(detail,sizeof detail,"Have %d: sell all for $%d",have,pay);ready=have>0;
        } else {int k,q;fl_contract(r,&k,&q);int done=(fm_cdone>>r)&1;
            snprintf(title,sizeof title,"%d %s%s",q,FMN[k],done?" (done)":"");
            snprintf(detail,sizeof detail,"Have %d: pays $%d",fm_have(k),trf_farm_pay(&dtr[ctl],q*FGPR[k]*18/10));ready=!done&&fm_have(k)>=q;
        }
        service_row(r-base,title,detail,r==fl_sel,ready);
    }
    service_footer(SERVICE_FARM,farm_tab==1?"A/tap sells all. L/R changes tab.":farm_tab==2?"New buyers daily. L/R changes tab.":"A/tap builds or collects. L/R: tab.");
}
static void service_touch(int which,int tx,int ty);
static void farm_touch(int tx,int ty) { service_touch(SERVICE_FARM,tx,ty); }
static int fm_sig(void) { int a = fm_wet + fm_hens * 3 + fm_cows * 5 + fm_fed * 7 + fm_fert * 11 + fm_pest * 13 + fm_up * 17 + fm_ordq * 19 + fm_fair * 23 + fm_pe * 29 + fm_pm * 31 + fm_built * 37 + fm_cdone * 41 + farm_tab * 43 + fl_sel * 47 + fm_egg * 53 + fm_milk * 59;
    for (int k = 0; k < 4; k++) a = a * 7 + fm_n[k] * 3 + fm_g[k] + fm_stock[k] * 5; return a; }
static u8 ID2CH[NITEM];   // an item's PS1 letter (0: the DS's own)
static int popup_n, popup_code[8]; static const char *popup_lab[8];   // (D38: up to eight, the farm stand has that many)
static int in_shop(void); static int gtoy_of_(int si); static void gt_furn(int cd);   // (D53, ds_games.c)
static void ensure_world_marker_ds(int lot,int terrain){
    if(!world_marker_needed(lot,terrain))return;
    int found=0;
    for(int i=0;i<nobj;i++)if(!OBJ_LV(&objs[i])&&ID2CH[OBJ_ID(&objs[i])]=='a'){found=1;break;}
    // Use an existing flag beside the entrance; retrofit visited lots.
    if(!found)for(int y=0;y<3&&!found;y++){int yy=lot_dn>0?12-y:y;for(int x=1;x<=11;x++){
        if(abs(x-door_cx)<3||obj_at(x,yy)>=0)continue;
        if(z_put(x,yy,'a',0)>=0){found=1;break;}
    }}
}
static int obj_acts(int o, const char **lab, int *code) {   // what a tap on a thing offers: the PS1's choices on the island, else the item's own action
    int c = ID2CH[OBJ_ID(&objs[o])], n = 0, isl = zone == Z_ISLAND;
    #define AC(l, k) do { lab[n] = (l); code[n] = (k); n++; } while (0)
    int lot=zone==Z_CITY&&nb_ok?nb[1][1].lot:-1,terrain=nb_ok?nb[1][1].terrain:BT_GRASS;
    static char local_labels[2][32];
    if(c=='a'&&world_outing_anchor(lot,(unsigned char)c)){
        int g=outing_group(lot,0);
        for(int k=0;k<2;k++){const Outing *a=outing_get(living_outing_index(g,k,(minutes/1440)%7));if(outing_is_open(a,minutes%1440))snprintf(local_labels[k],sizeof local_labels[k],"%s $%d",a->title,a->fee);else snprintf(local_labels[k],sizeof local_labels[k],"%.20s %02d-%02d",a->title,a->from,a->to);AC(local_labels[k],WORLD_OUT_0+k);}
    }
    if(world_trip_anchor(lot,(unsigned char)c))AC("Book a trip",WORLD_TRIP);
    if(world_heist_anchor(lot,terrain,(unsigned char)c)!=SITE_NONE&&stage_of(sims[ctl].age)>=3)AC("Grand theft (risk)",WORLD_HEIST);
    if(n&&(c=='a'||c=='+'||c=='@'))return n;
    if (isl && c == 'g') { AC("A Coconut", 60 + G_COCONUT); AC("Chop Wood", 60 + G_WOOD); AC("Gather Leaves", 60 + G_LEAVES); }
    else if (isl && (c == '3' || c == '6')) { AC("Chop Wood", 60 + G_WOOD); AC("Gather Leaves", 60 + G_LEAVES); }
    else if (isl && c == '*') AC("Gather Stone", 60 + G_STONE);
    else if (c == 0x89) { AC("Pick Berries", 60 + G_BERRIES); AC("Gather Leaves", 60 + G_LEAVES); }
    else if (c == 0x8A) AC("Fish", 60 + G_FISH);
    else if (c == 0x85) AC("Dig", 60 + G_DIG); else if (c == 0x87) AC("Search It", 60 + G_WRECK); else if (c == 0x84) AC("Read It", 60 + G_BOTTLE);
    else if (c == 0x8D) AC("Read It", 60 + G_JOURNAL); else if (c == 0x86) AC("Listen", 60 + G_IDOL); else if (c == 0x88) AC("Pick It Up", 60 + G_SHELL); else if (c == 0x8C) AC("Take It", 60 + G_GOLD);
    else if (isl && c == 's') { if (isl_food > 0) AC("Cook and Eat", 80); AC("Craft", 81); }
    else if (c >= 0xDB && c <= 0xDE) n=farm_acts(c, lab, code);
    else if (c == 0x8B) { AC("Sail Across", 82); AC("Not Now", 84); }
    else if (c == '@' || c == '+') AC("Book a trip", WORLD_TRIP);
    else if (c == 'B') AC("Ride the Board", 85);   // (D44)
    else if (c == '!' && in_arcade()) { static char pl[28]; int g_ = arcade_game_at(objs[o].x, objs[o].y); snprintf(pl, sizeof pl, "%s $%d", ag_title(g_), ag_price(g_)); AC(pl, 86); }   // (D46: a cabinet)
    else if (c == 'y' && in_arcade()) { static char pz[28]; snprintf(pz, sizeof pz, "Prizes (%d tickets)", arcade_tix); AC(pz, 87); }   // (D46: the prize counter)
    else if (c >= 0xBE && c <= 0xC5 && c != 0xC1 && c != 0xC2) {   // (D53) the Boreagotchi things (the PS1's pie choices)
        if (c == 0xBE && in_shop() && !gtoy_of_(ctl)) AC("Boreagotchi $5000", 96);
        if (c == 0xBE) { AC("Open the Basket", 90); AC("The Toy Box", 91); } else if (c == 0xBF) { AC("The Toy Box", 91); AC("Open the Basket", 90); } else if (c == 0xC0) { AC("View the Blobdex", 92); AC("The Toy Box", 91); }
        else if (c == 0xC3) AC("Tuck Them In", 93); else if (c == 0xC4) AC("Feed Them All $5", 94); else if (c == 0xC5) AC("Lights For Them", 95); else AC(IT_OF(&objs[o])->lab, -1); }
    else AC(IT_OF(&objs[o])->lab, -1);
    if(c!='a'&&world_outing_anchor(lot,(unsigned char)c)){
        int g=outing_group(lot,0);
        for(int k=0;k<2&&n<8;k++){const Outing *a=outing_get(living_outing_index(g,k,(minutes/1440)%7));if(outing_is_open(a,minutes%1440))snprintf(local_labels[k],sizeof local_labels[k],"%s $%d",a->title,a->fee);else snprintf(local_labels[k],sizeof local_labels[k],"%.20s %02d-%02d",a->title,a->from,a->to);AC(local_labels[k],WORLD_OUT_0+k);}
    }
    #undef AC
    return n;
}
static int gather_len(int k) { switch (k) { case G_WOOD: return 150; case G_STONE: return 120; case G_LEAVES: return 75; case G_BERRIES: return 60; case G_COCONUT: return 90; case G_FISH: return isl_spear ? 120 : 210; case G_DIG: return 180; case G_WRECK: return 150; case G_SHELL: return 15; default: return 100; } }   // (the PS1's, halved as the DS's actions are)
static void isl_done(int i, int k, int o) {   // a gathering finished (the PS1's gather_done)
    Sim *m = &sims[i]; static char t[48]; int here = 0, me = i == ctl;
    if (o >= 0 && o < nobj && OBJ_LV(&objs[o]) == slv[i]) {
        int w, h; obj_fp(&objs[o], &w, &h);
        here = ds_action_reached(objs[o].x, objs[o].y, w, h,
                                 fdiv(m->x + 8, 16), fdiv(m->y + 8, 16));
    }
    #define GONE() do { if (here) obj_delete(o); } while (0)
    if (me) trg_ev(EV_GATHERS, 1);
    switch (k) {
        case G_WOOD: isl_wood++; if (me) say("+1 Wood"); break;
        case G_STONE: isl_stone++; if (me) say("+1 Stone"); break;
        case G_LEAVES: isl_leaves += 2; if (me) say("+2 Leaves"); break;
        case G_BERRIES: isl_food++; m->need[0] = cl100(m->need[0] + 10); if (me) say("+1 Food: berries"); break;
        case G_COCONUT: isl_food++; m->need[0] = cl100(m->need[0] + 10); if (me) say("+1 Food: a coconut"); break;
        case G_FISH: { int n = isl_spear ? 3 : 2; isl_food += n; sprintf(t, "+%d Food: fish!", n); if (me) say(t); life_ev(i, WN_FUN, 0); break; }
        case G_DIG: if (here) { int lv = trf_loot(&dtr[i], 2500); GONE(); funds += lv; sprintf(t, "Treasure! A chest of $%d", lv); say(t); isl_found(SEC_TREASURE); } break;
        case G_WRECK: if (!((isl_secrets >> SEC_WRECK) & 1)) { { int lv = trf_loot(&dtr[i], 500); funds += lv; sprintf(t, "In the wreck: $%d and a map. It shows an islet", lv); say(t); } isl_found(SEC_WRECK); } else say("Nothing more in the wreck"); break;
        case G_BOTTLE: GONE(); say("A note: dig by the big rock"); isl_found(SEC_BOTTLE); break;
        case G_JOURNAL: say("The hermit: a raft reaches the islet. The gold is there"); isl_found(SEC_JOURNAL); break;
        case G_IDOL: say("The idol hums. You feel lucky"); m->need[1] = cl100(m->need[1] + 20); isl_found(SEC_IDOL); break;
        case G_SHELL: if (here) { GONE(); isl_shells++; sprintf(t, "Seashell %d of %d", isl_shells, ISL_SHELLS); say(t); if (isl_shells >= ISL_SHELLS) isl_found(SEC_SHELLS); } break;
        case G_GOLD: if (here) { { int lv = trf_loot(&dtr[i], 10000); GONE(); funds += lv; sprintf(t, "The golden idol! $%d", lv); say(t); } isl_found(SEC_GOLD); } break;
    }
    #undef GONE
    life_ver++;
}
typedef struct { const char *nm; u8 wood, stone, leaves; const char *blurb; } Craft;
static const Craft CRAFTS[6] = { { "Tent", 3, 0, 4, "A dry place to sleep" }, { "Log Bench", 2, 0, 0, "Sit by the fire" }, { "Outhouse", 5, 0, 0, "A little privacy" },
    { "Spear", 2, 1, 0, "Fish faster, catch more" }, { "Shelter", 12, 2, 8, "A wooden hut with a bed" }, { "Raft", 10, 0, 6, "Sail out to the islet" } };
static int has_ch(int ch) { for (int i = 0; i < nobj; i++) if (ID2CH[OBJ_ID(&objs[i])] == ch) return i; return -1; }
static int isl_can(int k) { const Craft *c = &CRAFTS[k]; if (k == 3 && isl_spear) return 0; if (k == 5 && has_ch(0x8B) >= 0) return 0; return isl_wood >= c->wood && isl_stone >= c->stone && isl_leaves >= c->leaves; }
static int wild_ch(int ch) { return ch == 'g' || ch == '3' || ch == '6' || ch == 0x89; }   // (trees and bushes: cleared to build, and the wood is yours)
static int spot_near(int cx, int cy, int w, int hh, int *ox, int *oy) {   // a w x h patch near (cx, cy) with nothing on it but trees and bushes: the fewest to clear, and close
    int best = 1 << 30; LV = 0;
    for (int y0 = 0; y0 + hh <= GN; y0++) for (int x0 = 0; x0 + w <= GN; x0++) { int cost = abs(x0 + w / 2 - cx) + abs(y0 + hh / 2 - cy), ok = 1;
        for (int y = y0; y < y0 + hh && ok; y++) for (int x = x0; x < x0 + w && ok; x++) { int o = obj_at(x, y); if (o >= 0) { if (!wild_ch(ID2CH[OBJ_ID(&objs[o])])) ok = 0; else cost += 5; } if (flr[y][x]) ok = 0; }
        for (int q = 0; q < nsim && ok; q++) { int sx = fdiv(sims[q].x + 8, 16), sy = fdiv(sims[q].y + 8, 16); if (sx >= x0 && sx < x0 + w && sy >= y0 && sy < y0 + hh) ok = 0; }
        if (ok && cost < best) { best = cost; *ox = x0; *oy = y0; } }
    return best < (1 << 30);
}
static void clear_ground(int x0, int y0, int w, int hh) { int n = 0; for (int y = y0; y < y0 + hh; y++) for (int x = x0; x < x0 + w; x++) { int o = obj_at(x, y); if (o >= 0 && wild_ch(ID2CH[OBJ_ID(&objs[o])])) { obj_delete(o); n++; } }
    if (n) { static char t[40]; isl_wood += n; sprintf(t, "Cleared the ground: +%d wood", n); say(t); } }
static void isl_make(int k) {   // the PS1's isl_make: the thing goes near the camp's fire (a hut is built round its bed; the raft goes on the shore)
    if (!isl_can(k)) { say("Not enough to make that"); return; }
    int f = has_ch('s'), fx = f >= 0 ? objs[f].x : 6, fy = f >= 0 ? objs[f].y : 6, x, y, ok = 1; const Craft *c = &CRAFTS[k];
    switch (k) {
        case 0: case 1: case 2: ok = spot_near(fx, fy, 1, 1, &x, &y); if (ok) { clear_ground(x, y, 1, 1); z_put(x, y, k == 0 ? 'z' : k == 1 ? '%' : '&', 0); } break;
        case 3: isl_spear = 1; break;
        case 4: ok = spot_near(fx, fy, 5, 5, &x, &y); if (ok) { clear_ground(x, y, 5, 5); z_room(x, y, x + 5, y + 5, 1, 2); hwl[y + 5][x + 2] = 5; vwl[y + 2][x] = 0; z_put(x + 1, y + 1, 'z', 0); z_put(x + 3, y + 1, '%', 0); } break;   // (planks, wood walls, a door to the south)
        case 5: ok = 0; for (int xx = GN - 1; xx >= 0 && !ok; xx--) for (int yy = GN - 1; yy >= GN - 3 && !ok; yy--) if (obj_at(xx, yy) < 0) { z_put(xx, yy, 0x8B, 1); ok = 1; } break;   // (on the shore)
    }
    if (!ok) { say("No room near the fire"); return; }
    isl_wood -= c->wood; isl_stone -= c->stone; isl_leaves -= c->leaves; static char t[40]; sprintf(t, k == 5 ? "Made: Raft! It is on the shore" : "Made: %s!", c->nm); say(t); sfx(3); life_ver++; ui_ver++;
}
static void raft_sail(void) {   // across to the islet, or back to the camp: everyone comes (and a raft waits at each end)
    if (lot_bx == zbx(Z_ISLAND, 4)) { lot_go(zbx(Z_ISLAND, 1), ZB + 1); say("Back at the camp"); return; }
    lot_go(zbx(Z_ISLAND, 4), ZB + 1); say("Sailed to the islet"); isl_found(SEC_ISLET);
}
static const char *travel_reason(int row) {
    if(row<0||row>=5)return "Choose a destination";
    if(row==4)return 0;
    int z=row==0?Z_CITY:row;
    if(!zone_open(z))return z==Z_ISLAND?"Earn your first paycheck":"Get promoted twice";
    if(!row&&home_bx<0)return "No home yet: pick one on the Map";
    if(z==zone&&(z!=Z_CITY||(lot_bx==home_bx&&lot_by==home_by)))return "You are here";
    int fare=world_trip_fare(z==Z_ISLAND,z==Z_TOWN);
    if(fare&&hs_travel_blocked())return "Travel restricted while heat is high";
    if(funds<fare){
        /* Per-destination storage keeps say()'s selected reason intact while
         * drawing other unaffordable destinations. */
        static char ticket[4][40];
        snprintf(ticket[row],sizeof ticket[row],"$%d ticket: not enough money",fare);
        return ticket[row];
    }
    return 0;
}
static void travel_choose(int row) {
    if(row<0||row>=5)return;
    travel_sel=row;const char *reason=travel_reason(row);
    if(reason){say(reason);return;}
    if(row==4){travel_ui=0;set_mode(M_MAP);return;}
    int z=row==0?Z_CITY:row;
    funds-=world_trip_fare(z==Z_ISLAND,z==Z_TOWN);travel_ui=0;travel_go(z);
}
static void travel_draw(void) {
    static const char *const blurb[4]={"Your house in San Boreas","House, factory and rail park","Survive, build and find secrets","Diner, trailer and the lab"};
    char detail[64];service_clamp(SERVICE_TRAVEL);backdrop();
    text_box(8,0,240,16,FS_HEAD,TXT,AL_L,"Where to?");
    snprintf(detail,sizeof detail,"Household funds: $%d",funds);text_box(8,17,240,17,FS_BODY,TXT,AL_L,detail);
    for(int r=0;r<5;r++){
        const char *reason=travel_reason(r),*line=reason;
        if(!line){if(r==4){snprintf(detail,sizeof detail,"%d towns: choose a place on the Map",bm_nset());line=detail;}
            else if(r>=2){snprintf(detail,sizeof detail,"$%d ticket: %s",world_trip_fare(r==Z_ISLAND,r==Z_TOWN),blurb[r]);line=detail;}
            else line=blurb[r];}
        service_row(r,r==0?"Home":r==4?"San Boreas map":ZNAME[r],line,r==travel_sel,!reason);
    }
    service_footer(SERVICE_TRAVEL,"Choose a destination for your household.");
}
static void travel_touch(int tx,int ty) { service_touch(SERVICE_TRAVEL,tx,ty); }
static const char *craft_reason(int row) {
    if(row<0||row>=6)return "Choose a recipe";
    if(row==3&&isl_spear)return "You already have a spear";
    if(row==5&&has_ch(0x8B)>=0)return "A raft is already on the shore";
    if(!isl_can(row))return "Not enough materials for this recipe";
    return 0;
}
static void craft_choose(int row) {
    if(row<0||row>=6)return;
    craft_sel=row;const char *reason=craft_reason(row);
    if(reason){say(reason);return;}
    isl_make(row);
}
static void farm_choose(int row) {
    if(row<0||row>=fl_rows())return;
    fl_sel=row;fl_act(row);
}
static void service_keys(int which,int held,int down) {
    service_clamp(which);int *sel=service_cursor(which),old=*sel,r=ui_rep(held,down,vbl_n);
    if(which==SERVICE_FARM&&(down&(KEY_L|KEY_R))){farm_tab=(farm_tab+((down&KEY_R)?1:2))%3;*sel=0;msg_t=0;return;}
    int n=service_count(which);
    if(r&KEY_UP)*sel=(*sel+n-1)%n;
    if(r&KEY_DOWN)*sel=(*sel+1)%n;
    if(r&KEY_LEFT)service_page(which,-1);
    if(r&KEY_RIGHT)service_page(which,1);
    if(*sel!=old){msg_t=0;ui_snd(UI_MOVE);}
    if(down&KEY_A){if(which==SERVICE_TRAVEL)travel_choose(*sel);else if(which==SERVICE_CRAFT)craft_choose(*sel);else farm_choose(*sel);}
}
static void service_touch(int which,int tx,int ty) {
    service_clamp(which);
    if(hit(184,168,64,24,tx,ty)){travel_ui=craft_ui=farm_ui=0;return;}
    if(which==SERVICE_FARM)for(int k=0;k<3;k++)if(hit(8+k*80,14,80,24,tx,ty)){farm_tab=k;fl_sel=0;msg_t=0;return;}
    int n=service_count(which),base=(*service_cursor(which)/5)*5;
    if(n>5){if(hit(8,168,48,24,tx,ty)){service_page(which,-1);return;}if(hit(60,168,48,24,tx,ty)){service_page(which,1);return;}}
    int row=ds_row_hit(tx,ty,38,MIN(5,n-base));if(row<0)return;
    row+=base;
    if(which==SERVICE_TRAVEL)travel_choose(row);else if(which==SERVICE_CRAFT)craft_choose(row);else farm_choose(row);
}
static void craft_draw(void) {
    char detail[64];service_clamp(SERVICE_CRAFT);backdrop();
    text_box(8,0,240,16,FS_HEAD,TXT,AL_L,"Craft at the campfire");
    snprintf(detail,sizeof detail,"Wood %d  Stone %d  Leaves %d",isl_wood,isl_stone,isl_leaves);text_fit(8,20,FS_BODY,240,TXT,detail);
    int base=(craft_sel/5)*5;
    for(int r=base;r<6&&r<base+5;r++){
        const Craft *c=&CRAFTS[r];const char *reason=craft_reason(r);
        snprintf(detail,sizeof detail,"%d wood  %d stone  %d leaves",c->wood,c->stone,c->leaves);
        service_row(r-base,c->nm,(r==3&&isl_spear)||(r==5&&has_ch(0x8B)>=0)?reason:detail,r==craft_sel,!reason);
    }
    service_footer(SERVICE_CRAFT,CRAFTS[craft_sel].blurb);
}
static void craft_touch(int tx,int ty) { service_touch(SERVICE_CRAFT,tx,ty); }
static void panel(int x, int y, int w, int h, const char *title) {
    rect(x + 1, y, w - 2, 2, PANB); rect(x + 1, y + h - 2, w - 2, 2, PANB); rect(x, y + 1, 2, h - 2, PANB); rect(x + w - 2, y + 1, 2, h - 2, PANB); rect(x + 2, y + 2, w - 4, h - 4, PAN);   // (D70) no pixel is drawn twice: it was 3 times the memory writes
    if (title) { rect(x + 2, y + 2, w - 4, 16, PANH); text_box(x + 5, y + 2, w - 40, 16, FS_HEAD, TXT, AL_L, title); }   // (D65) centred up and down in the header
}
static void backdrop_y(int y0, int y1);
static void backdrop(void) { backdrop_y(0, 192); }
static void backdrop_y(int y0, int y1) {
    // Small captions sit directly on the background. Keep the whole area
    // clear, including when settings redraw just the message strip.
    rect(0, y0, 256, y1 - y0, C15(2, 4, 11));
}
int isq(int v); u16 lit(u16 c, int k);
static void ellf(int cx, int cy, int rx, int ry, u16 c) {   // a filled oval
    if (rx < 1 || ry < 1) return;
    for (int y = -ry; y <= ry; y++) { int hw = isq(rx * rx * (ry * ry - y * y) / (ry * ry)); rect(cx - hw, cy + y, 2 * hw + 1, 1, c); }
}
enum { EX_NEU, EX_HAPPY, EX_SAD, EX_ANGRY, EX_TIRED, EX_BORED, EX_SCARED, EX_LOVE, EX_SLEEP, EX_N };   // (D55) the faces' moods
static inline u16 br0(u16 hc) { return shade(hc, 6); }
#ifdef DSTEST
volatile int test_ex;   // (test builds only: 1..9 forces every face's mood (0 is the game's own), 101 draws the contact sheet of all of them)
#endif
static int expr_of(const Sim *m) {   // the face's mood from what the sim does and how its needs stand (portraits and the 3D model agree)
#ifdef DSTEST
    if (test_ex >= 1 && test_ex <= EX_N) return test_ex - 1;
#endif
    int i = (int)(m - sims); if (i < 0 || i >= nsim) return EX_NEU;
    if (m->act == 2 && m->tx == m->x && m->ty == m->y) return EX_SLEEP;
    if (m->act >= 100 && m->soc >= 0) { if (m->soc == 2 || m->soc == 6 || m->soc == 7 || m->soc == 8) return EX_LOVE; if (m->soc == 5) return EX_ANGRY; }
    int s = 0; for (int n = 0; n < 6; n++) s += m->need[n]; s /= 6;
    if (m->need[0] < 16) return EX_ANGRY; if (m->need[4] < 14) return EX_SCARED; if (m->need[2] < 22) return EX_TIRED; if (m->need[1] < 22) return EX_BORED;
    return s < 38 ? EX_SAD : s > 64 ? EX_HAPPY : EX_NEU;
}
static int face_hat = -1, face_bg = -1;   // (D67) Create-a-Sim's tiles: a hat of their own, and a mid-blue ground so white hair and black hair both show   // (D67) Create-a-Sim's tiles draw a copy of the sim with a hat of their own: -1 = the sim's own
static void draw_portrait(int x, int y, int sz, const Sim *m, int hat, int ex) {
    int u = sz / 16; if (u < 1) u = 1; int cx = x + sz / 2;
    u16 sk = skin_of(m), hc = hair_of(m), sh = shirt_of(m), skd = shade(sk, 6);
    rect(x, y, sz, sz, face_bg >= 0 ? (u16)face_bg : C15(22, 22, 24));
    rect(x + u, y + 13 * u, 14 * u, sz - 13 * u, sh); rect(x + u, y + 13 * u, 14 * u, u, shade(sh, 6));          // shoulders
    rect(cx - 2 * u, y + 11 * u, 4 * u, 3 * u, skd);                                                            // neck
    int hw = (m->fc == 1 ? 5 : 4) * u, ht = (m->fc == 2 ? 10 : 9) * u, hx = cx - hw, hy = y + 2 * u + (m->fc == 2 ? 0 : u);
    int st = hair2d(m->hair);
    if (st == 8) rect(cx - 7 * u, hy - 2 * u, 14 * u, 9 * u, shade(hc, 7));                                     // afro, behind
    if (st == 3 || st == 1 || st == 11) rect(hx - u, hy + u, 2 * hw + 2 * u, ht - u * (st == 1 ? 3 : 0) + (st == 3 ? 4 * u : 0), shade(hc, 7));
    if (st == 9) rect(cx - u, hy + 2 * u, 2 * u, 9 * u, shade(hc, 7));
    rect(hx, hy, 2 * hw, ht, sk); rect(hx, hy + ht - u, 2 * hw, u, skd); rect(hx - u, hy + 3 * u, u, 2 * u, skd); rect(hx + 2 * hw, hy + 3 * u, u, 2 * u, skd);   // head and ears
    if (m->hair != 5) {
        if (m->hair == 14 || m->hair == 23) rect(cx - 2 * u, hy - 3 * u, 4 * u, 3 * u, hc);   // bun, top knot
        if (st == 7) { rect(cx - u, hy - 2 * u, 2 * u, 4 * u, hc); rect(hx, hy, 2 * hw, u, shade(hc, 8)); }
        else if (st == 6) rect(hx, hy, 2 * hw, u + u / 2, hc);
        else { rect(hx - (st == 8 ? u : 0), hy - u, 2 * hw + (st == 8 ? 2 * u : 0), 3 * u, hc); rect(hx, hy + 2 * u, u, 3 * u, hc); rect(hx + 2 * hw - u, hy + 2 * u, u, 3 * u, hc); }
        if (st == 2) for (int k = 0; k < 5; k++) rect(hx + k * (2 * hw - u) / 4, hy - 3 * u, u, 2 * u, hc);
        if (st == 4) { for (int k = 0; k < 5; k++) rect(hx + k * (2 * hw - u) / 4, hy - 2 * u, u, 2 * u, shade(hc, 7)); rect(hx - u, hy + 3 * u, u, 6 * u, hc); rect(hx + 2 * hw, hy + 3 * u, u, 6 * u, hc); }
        if (st == 10) rect(hx, hy + 2 * u, 2 * hw, u, hc);
        if (st == 11) { rect(hx - 3 * u, hy + 3 * u, 3 * u, 7 * u, hc); rect(hx + 2 * hw, hy + 3 * u, 3 * u, 7 * u, hc); }
        if (st == 3) { rect(hx - u, hy + 3 * u, 2 * u, 9 * u, hc); rect(hx + 2 * hw - u, hy + 3 * u, 2 * u, 9 * u, hc); } }
    { int w2 = 2 * hw;   // (D67) the hat
      switch (hat) {
        case 1: rect(hx - u, hy - 2 * u, w2 + 2 * u, 4 * u, C15(26, 6, 6)); rect(hx - u, hy + 2 * u, w2 + 4 * u, u, C15(18, 3, 4)); break;
        case 2: rect(hx - u, hy - 3 * u, w2 + 2 * u, 5 * u, C15(8, 12, 28)); rect(hx - u, hy + u, w2 + 2 * u, u, C15(5, 8, 22)); rect(cx - u, hy - 4 * u + (u > 1 ? 0 : 1), 2 * u, u, C15(31, 31, 31)); break;
        case 3: rect(hx - 2 * u, hy, w2 + 4 * u, u, C15(3, 3, 5)); rect(hx, hy - 3 * u, w2, 3 * u, C15(3, 3, 5)); rect(hx, hy - u, w2, u, C15(24, 4, 6)); break;
        case 4: rect(cx - 2 * u, hy - 2 * u, 4 * u, 2 * u, C15(31, 12, 22)); rect(cx - u, hy - 3 * u, 2 * u, u, C15(31, 26, 6)); break;
        case 5: rect(hx, hy - u, w2, 2 * u, C15(31, 25, 4)); rect(hx, hy - 2 * u, u, u, C15(31, 25, 4)); rect(cx - u / 2, hy - 2 * u, u, u, C15(31, 25, 4)); rect(hx + w2 - u, hy - 2 * u, u, u, C15(31, 25, 4)); break;
        default: break; } }
    int ey = hy + (m->fc == 2 ? 4 : 3) * u + u + (m->pm[3] - 50) * u / 40, er = m->fc == 3 ? 2 : 1; if (ex == EX_SCARED) er++;
    const u16 EW = C15(31, 31, 31), EP = C15(5, 3, 2), LP = C15(22, 7, 8), PK = C15(31, 11, 16); const int th = u > 1 ? u / 2 : 1;
    int bt = (m->pm[6] - 50) / 30, rise = 0; if (ex == EX_SAD || ex == EX_TIRED) bt += u; else if (ex == EX_ANGRY) bt -= u; else if (ex == EX_SCARED) { bt += u; rise = u; } else if (ex == EX_HAPPY || ex == EX_LOVE) rise = u > 1 ? u / 2 : 0;
    for (int sd = 0; sd < 2; sd++) { int x0 = sd ? cx + u : cx - 3 * u, pxx = sd ? x0 : x0 + u;   // the eyes (pupils look to the middle), the brow over each
        if (ex == EX_SLEEP) { rect(x0, ey + er * u - th, 2 * u, th, C15(5, 3, 3)); if (u > 1) { px(x0, ey + er * u - th - 1, C15(5, 3, 3)); px(x0 + 2 * u - 1, ey + er * u - th - 1, C15(5, 3, 3)); } }
        else { if (ex == EX_TIRED || ex == EX_BORED) { if (u > 1) { rect(x0, ey, 2 * u, u * er, EW); rect(x0, ey, 2 * u, (u * er + 1) / 2 + (ex == EX_TIRED ? 1 : 0), skd); } rect(pxx, ey + (u > 1 ? u * er / 2 : 0), u, u > 1 ? (u * er + 1) / 2 : 1, EP); if (ex == EX_TIRED) rect(x0, ey + u * er + 1, 2 * u, 1, shade(skd, 6)); }
            else { rect(x0, ey, 2 * u, u * er, EW); u16 pc = ex == EX_LOVE ? C15(30, 5, 10) : EP; int pw = ex == EX_SCARED && u > 1 ? u / 2 + 1 : u, ph = er > 1 && ex != EX_SCARED ? 2 * u : pw; rect(sd ? x0 : x0 + 2 * u - pw, ey + (er * u - ph) / 2, pw, ph, pc);
                if (ex == EX_LOVE && u > 1) px(sd ? x0 : x0 + 2 * u - 1, ey + (er * u - ph) / 2, EW);
                if (ex == EX_ANGRY && u > 1) rect(x0, ey, 2 * u, 1, skd); }
            if (m->fc == 4 && ex != EX_TIRED && ex != EX_BORED) rect(x0, ey, 2 * u, u / 2 + 1, skd); }
        int by = ey - u - rise - (u > 1 ? (m->pm[7] - 50) / 25 : 0), yo = by, yi = by - bt; rect(sd ? x0 + u : x0, yo, u, th, br0(hc)); rect(sd ? x0 : x0 + u, yi, u, th, br0(hc));
        if (ex == EX_LOVE || (ex == EX_HAPPY && u > 1)) rect(sd ? x0 + u : x0 - u / 2, ey + 2 * u, u + (u > 1 ? u / 2 : 0), u > 1 ? u / 2 + 1 : 1, PK); }
    rect(cx - u / 2, ey + 2 * u, u, 2 * u, skd);
    if (m->fc == 5) for (int k = 0; k < 3; k++) { px(cx - 3 * u + k * u, ey + 3 * u, shade(sk, 5)); px(cx + u + k * u, ey + 3 * u, shade(sk, 5)); }
    int my = ey + 5 * u;
    if (m->beard == 1) rect(hx, my - u, 2 * hw, hy + ht - my + u, lit(sk, 11));
    if (m->beard >= 4) rect(hx, my - 2 * u, 2 * hw, hy + ht - my + 2 * u + (m->beard == 5 ? 3 * u : 0), shade(hc, 8));
    if (m->beard == 2 || m->beard == 3) rect(cx - 3 * u, my - u, 6 * u, u, shade(hc, 8));
    if (m->beard == 3) rect(cx - u, my + u, 2 * u, 2 * u, shade(hc, 8));
    { int mw = 3 * u * (50 + m->pm[0]) / 100, my2 = my + (50 - m->pm[1]) * u / 40; if (mw < 3) mw = 3; if (ex == EX_HAPPY || ex == EX_LOVE || ex == EX_SAD) { if (mw < 4 * u) mw = 4 * u; }   // the mouth by mood
        int x0 = cx - mw / 2;
        switch (ex) {
        case EX_HAPPY: case EX_LOVE: rect(x0 + u, my2, mw - 2 * u, u, LP); rect(x0, my2 - u, u, u, LP); rect(x0 + mw - u, my2 - u, u, u, LP); if (u > 1 && mw >= 4 * u) rect(x0 + u, my2 - th, mw - 2 * u, th, EW); break;
        case EX_SAD: rect(x0 + u, my2, mw - 2 * u, u, LP); rect(x0, my2 + u, u, u, LP); rect(x0 + mw - u, my2 + u, u, u, LP); if (u > 1) px(hx + u + 1, ey + 3 * u + u / 2, C15(14, 22, 31)); break;
        case EX_ANGRY: rect(x0, my2, mw, u, C15(14, 3, 5)); rect(x0, my2 + (u > 1 ? u : 0), u, 1, C15(14, 3, 5)); rect(x0 + mw - u, my2 + (u > 1 ? u : 0), u, 1, C15(14, 3, 5)); break;
        case EX_TIRED: rect(cx - u, my2, 2 * u, 2 * u, C15(8, 1, 2)); rect(cx - u, my2, 2 * u, 1, LP); if (u > 1) rect(cx - u, my2 + 2 * u - 1, 2 * u, 1, LP); break;
        case EX_BORED: rect(x0 + u, my2, mw * 2 / 3, u, LP); break;
        case EX_SCARED: rect(cx - u, my2 - u / 2, 2 * u + (u > 1 ? 0 : 1), 2 * u, C15(8, 1, 2)); if (u > 1) { rect(cx - u, my2 - u / 2, 2 * u, 1, LP); rect(cx - u, my2 + 3 * u / 2 - 1, 2 * u, 1, LP); } break;
        case EX_SLEEP: rect(cx - u, my2, 2 * u, u, shade(LP, 6)); if (u > 1) { int zx = hx + 2 * hw + u, zy = hy - u; rect(zx, zy, 3, 1, EW); px(zx + 2, zy + 1, EW); px(zx + 1, zy + 2, EW); rect(zx, zy + 3, 3, 1, EW); } break;
        default: rect(x0 + (mw > 3 ? u / 2 : 0), my2, mw, u, LP); } }
}
static void face(int x, int y, int sz, const Sim *m) {
    // Creator tiles and other portraits may be copies outside the household.
    int hat = face_hat >= 0 ? face_hat : 0, ex = EX_NEU;
    for (int i = 0; i < SIM_MAX; i++) if (m == &sims[i]) {
        if (face_hat < 0) hat = csx[i].hat;
        ex = expr_of(m);
        break;
    }
#ifdef DSTEST
    if (test_ex >= 1 && test_ex <= EX_N) ex = test_ex - 1;
#endif
    draw_portrait(x, y, sz, m, hat, ex);
}
static int mood(const Sim *m) { int s = 0; for (int n = 0; n < 6; n++) s += m->need[n]; s /= 6; int i = (int)(m - sims); if (i >= 0 && i < SIM_MAX) { s += trg_mp[i]; if (s < trg_mf[i]) s = trg_mf[i]; } return s < 0 ? 0 : s > 100 ? 100 : s; }   // (D73) + the traits' mood points
static u16 need_col(int v) { return v > 55 ? C15(8, 26, 8) : v > 28 ? C15(28, 24, 6) : C15(30, 8, 6); }
static const char *DAYN[7] = { "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun" };
static const char *relname(int r) { return r < 3 ? "Acquaintance" : r < 6 ? "Friend" : "Best Friend"; }
// ---- LIFE: jobs, wants and fears, the jukebox screen (D31) ----
static const char *const JOBNM[JOBN] = { "Line Cook", "Shop Clerk", "Lifeguard", "Barista", "Teacher", "Office Temp" };
static const char *const JOBLV[JOBN][5] = {
    { "Dishwasher", "Prep Cook", "Line Cook", "Sous Chef", "Head Chef" }, { "Stock Boy", "Cashier", "Sales Rep", "Supervisor", "Manager" },
    { "Pool Boy", "Lifeguard", "Swim Coach", "Head Guard", "Pool Boss" }, { "Cup Washer", "Barista", "Latte Artist", "Shift Lead", "Cafe Owner" },
    { "Aide", "Tutor", "Teacher", "Dept Head", "Principal" }, { "Intern", "Temp", "Analyst", "Manager", "Director" } };
static const u8 JOBPAY[JOBN] = { 8, 7, 9, 7, 10, 12 };
static const char *const WNM[WN_N] = { "", "Eat a meal", "Sleep in a bed", "Take a shower", "Have some fun", "Chat with someone", "Make a friend", "Get a job", "Go to work", "Get paid", "Get promoted", "Have $", "Buy something", "Visit another lot", "Have a baby", "Pet the dog", "Pick a song", "Feed the dog", "Harvest a crop", "Sell farm food", "Care for livestock", "Find an island secret", "Chat with a townie", "Make a town friend", "Call a friend", "Share a snack", "Help a neighbor", "Tell a story", "Go on a local outing", "Attend a workshop", "Help the community" };
static const u16 WPT[WN_N] = { 0, 300, 300, 300, 300, 400, 900, 800, 500, 500, 1500, 1200, 400, 500, 3000, 400, 300, 400, 600, 800, 500, 1000, 500, 1200, 500, 450, 650, 400, 600, 900, 1000 };
static const char *const FNM[FR_N] = { "", "Pass out", "Wet myself", "A bad day at work", "Get demoted", "Meet a ghost" };
static const u16 FPT[FR_N] = { 0, 600, 500, 700, 1000, 400 };
static int want_ok(int i, int w) {   // may this sim want that, now?
    const Sim *m = &sims[i]; const Life *L = &life[i]; int st = stage_of(m->age);
    if (st == 0 || w <= WN_NONE || w >= WN_N) return 0;
    switch (w) {
        case WN_JOB: return st >= 3 && !L->job; case WN_WORK: case WN_PAID: return st >= 3 && L->job; case WN_PROMO: return L->job && L->lvl < 4;
        case WN_CASH: case WN_BUY: return st >= 3; case WN_BABY: return st == 4 && nsim < SIM_MAX;
        case WN_PET: return dog_have;
        case WN_PETFEED: return dog_have && dog.hun < 100 && funds >= 5;
        case WN_HARVEST: return fm_n[0] | fm_n[1] | fm_n[2] | fm_n[3];
        case WN_FARMSELL: return fm_have(0) || fm_have(1) || fm_have(2) || fm_have(3) || fm_have(4) || fm_have(5) || fm_n[0] || fm_n[1] || fm_n[2] || fm_n[3] || fm_hens || fm_cows;
        case WN_ANIMALS: return fm_hens || fm_cows;
        case WN_SECRET: return zone == Z_ISLAND && (isl_secrets & ((1u << SEC_N) - 1)) != ((1u << SEC_N) - 1);
        case WN_NEIGHBOR: case WN_TOWNFRIEND: return st >= 2 && o_trf > 0;
        case WN_CALL: return st >= 2 && contact_count(1) > 0;
        case WN_SHARE: return st >= 2 && funds >= 5 && (nsim > 1 || o_trf > 0);
        case WN_HELP: return st >= 3 && o_trf > 0;
        case WN_STORYTIME: return st >= 2 && (nsim > 1 || o_trf > 0);
        case WN_OUTING: case WN_CLASS: case WN_COMMUNITY: return st>=2&&i==ctl;
        case WN_FRIEND: case WN_VISIT: return st >= 2; case WN_SONG: return mus_ok == 1 && mus_n > 0;
        default: return 1; }
}
static void want_roll(int i, int k) {
    Life *L = &life[i]; L->wk[k] = 0; L->wa[k] = 0; life_ver++;
    for (int t = 0; t < 24; t++) {
        int w = 1 + (int)(hsh((u32)(minutes * 31 + i * 977 + k * 131 + t * 17 + life_ver)) % (WN_N - 1)); if (!want_ok(i, w)) continue;
        int dup = 0; for (int q = 0; q < 3; q++) if (L->wk[q] == w) dup = 1; if (dup) continue;
        int arg = 0; if (w == WN_CASH) { if (funds < 0 || funds >= 30000) continue; arg = (funds / 1000 + 1) * 1000; }
        L->wk[k] = (u8)w; L->wa[k] = (s16)arg; life_ver++; return; }
    for (int w = WN_EAT; w <= WN_FUN; w++) { int dup = 0; for (int q = 0; q < 3; q++) if (L->wk[q] == w) dup = 1; if (!dup && want_ok(i,w)) { L->wk[k] = (u8)w; life_ver++; return; } }
}
static void fear_roll(int i) {
    Life *L = &life[i];
    for (int t = 0; t < 8; t++) { int f = 1 + (int)(hsh((u32)(minutes * 13 + i * 71 + t * 5 + life_ver)) % (FR_N - 1)); if ((f == FR_DEMOTE || f == FR_BAD) && !L->job) continue; if (f != L->fear) { L->fear = (u8)f; life_ver++; return; } }
}
static void life_gain(int i, int k) {
    Life *L = &life[i]; int w = L->wk[k], pts = trf_asp_gain(&dtr[i], WPT[w]), old = L->pts / 1500; L->pts = (u16)(L->pts + pts > 60000 ? 60000 : L->pts + pts); L->wk[k] = 0; life_ver++;
    if (i == ctl) { static char b[40]; if (L->pts / 1500 > old) { int bonus = 250 * (L->pts / 1500 - old); funds += bonus; sprintf(b, "Aspiration up! +$%d", bonus); } else sprintf(b, "Want done! +%d", pts); say(b); sfx(3); }
}
static void life_ev(int i, int ev, int arg) {
    (void)arg; if (i < 0 || i >= nsim || ev <= WN_NONE || ev >= WN_N) return;
    if (i == ctl) {
        int goal = 0;
        switch (ev) {
            case WN_SLEEP: if (is_home(lot_bx, lot_by)) goal = GOAL_SLEEP; break;
            case WN_VISIT: goal = GOAL_VISIT; break;
            case WN_OUTING: goal = GOAL_OUTING; break;
            case WN_PAID: goal = GOAL_PAY; break;
            case WN_TOWNFRIEND: goal = GOAL_FRIEND; break;
        }
        if (goal && !(life_goal_flags & goal)) { life_goal_flags |= goal; life_ver++; }
    }
    Life *L = &life[i]; int paid = 0;
    for (int k = 0; k < 3; k++) if (L->wk[k] == ev) {
        if (ev == WN_CASH && (L->wa[k] <= 0 || funds < L->wa[k])) continue;
        if (!paid) { life_gain(i, k); paid = 1; }
        else { L->wk[k] = 0; L->wa[k] = 0; life_ver++; }
    }
}
static void life_fear(int i, int fr) {
    if (i < 0 || i >= nsim || fr <= FR_NONE || fr >= FR_N) return;
    Life *L = &life[i]; if (L->fear != fr) return;
    { int fp = trf_asp_loss(&dtr[i], FPT[fr]); L->pts = L->pts > fp ? (u16)(L->pts - fp) : 0; } if (i == ctl) say("A fear came true..."); fear_roll(i); life_ver++;
}
static void life_tick(void) {
    for (int i = 0; i < nsim; i++) { Life *L = &life[i]; if (stage_of(sims[i].age) == 0) { if (L->wk[0] || L->wk[1] || L->wk[2] || L->fear) { memset(L->wk, 0, sizeof L->wk); memset(L->wa, 0, sizeof L->wa); L->fear = 0; life_ver++; } continue; }
        for (int k = 0; k < 3; k++) { if (!L->wk[k]) want_roll(i, k); else if (L->wk[k] == WN_CASH && L->wa[k] > 0 && funds >= L->wa[k]) life_ev(i, WN_CASH, 0); else if (!want_ok(i, L->wk[k]) || (L->wk[k] == WN_CASH && L->wa[k] <= 0)) { L->wk[k] = 0; L->wa[k] = 0; life_ver++; } }
        if (L->fear >= FR_N || (!L->job && (L->fear == FR_BAD || L->fear == FR_DEMOTE))) { L->fear = 0; life_ver++; }
        if (!L->fear) fear_roll(i); }
}
static void life_reset(void) { memset(crt, 0, sizeof crt); memset(cits, 0, sizeof cits); popup = contact_sel = 0; memset(life, 0, sizeof life); memset(gh, 0, sizeof gh); ngh = gh_next = 0; life_goal_flags = 0; pet_assign(pet_roster[0]); pet_page=pet_is_cas=pet_typing=0; dog_have = 0; dog.hun = 80; life_ver++; roof_st = up_st = 0; jobui = juke = 0; info_pg = 0; }
static void flow_row(int y, const char *label, int selected);
static void flow_back_button(void);

/* The listing, Life page and paycheck all quote the same trait-adjusted rate. */
static int job_rate(int i, int career, int level) {
    if (career < 0 || career >= JOBN || level < 0 || level > 4) return 0;
    return trf_pay(&dtr[i], career, JOBPAY[career] * 10 * (level + 1));
}
// A day stamp fits in the existing save byte. Retire it at midnight
// so a long hiatus cannot collide with the next 250-day cycle.
static void job_new_day(void) {
    for (int i=0; i<nsim; i++) life[i].worked=0;
}
static const char *job_blocked(void) {
    const Life *L = &life[ctl];
    if (stage_of(sims[ctl].age) < 3) return "Teens and older can work.";
    if (!L->job) return "Choose a career first.";
    if (sims[ctl].act>=0 || sims[ctl].act_left>0) return "Finish or cancel your action first.";
    if ((minutes / 1440) % 7 >= 5) return "Weekend off. Come back Monday.";
    if (L->worked == (minutes / 1440) % 250 + 1) return "Shift complete for today.";
    int hr = (minutes / 60) % 24;
    return hr < 6 || hr > 15 ? "Start between 6 am and 3:59 pm." : NULL;
}
static int job_good_shift(void) {
    const Sim *m = &sims[ctl];
    int mood = (m->need[0] + m->need[1] + m->need[2] + m->need[5]) / 4;
    return trf_perf(&dtr[ctl], mood + trg_mp[ctl]) >= 45;
}
static void job_take(int j) {
    if (j < 0 || j >= JOBN || life[ctl].job) return;
    Life *L = &life[ctl]; if (stage_of(sims[ctl].age) < 3) { say("Too young to work"); return; }
    L->job = (u8)(j + 1); L->lvl = L->prog = L->strike = 0; life_ver++; static char b[40]; sprintf(b, "Hired: %s", JOBLV[j][0]); life_ev(ctl, WN_JOB, 0); say(b);
}
static void job_work(void) {
    const char *reason=job_blocked();
    if (reason) { say(reason); return; }
    Life *L=&life[ctl]; static char b[64];
    int good=job_good_shift(),pay=job_rate(ctl,L->job-1,L->lvl),old=minutes;
    int dn=(minutes/1440)%250+1;
    jobui=0;
    Sim *worker=&sims[ctl];
    worker->wx=worker->tx=worker->x;
    worker->wy=worker->ty=worker->y;
    L->worked = (u8)dn; if (L->shifts<65535) L->shifts++; if (!o_rt) minutes += 360;   // (Real time: the shift goes by in a blink, the clock stays real)
    static const u8 NPCT[4] = { 0, 25, 50, 100 };   // (a shift tires them as the Needs speed says)
    static const u8 cost[6] = { 35, 20, 30, 0, 30, 20 };
    for (int q=0; q<nsim; q++) {
        if (q!=ctl && o_rt) continue;  // nobody else skipped six hours
        for (int n=0; n<6; n++) {
            int *need=&sims[q].need[n];
            if (*need<=4) continue;
            *need-=(q==ctl ? cost[n] : 12)*NPCT[o_need & 3]/100;
            if (*need<4) *need=4;
        }
    }
    if (minutes / 1440 != old / 1440) day_roll();
    trg_ev(EV_PAYDAYS, 1); if (good) { funds += pay; if (L->lvl<4) L->prog += (u8)trf_promo(&dtr[ctl]); else L->prog=0; L->strike = 0; sprintf(b, "Good shift! +$%d", pay); }
    else { funds += pay / 2; L->strike += (u8)trf_strike(&dtr[ctl]); sprintf(b, "Bad day... +$%d", pay / 2); life_fear(ctl, FR_BAD); }
    life_ev(ctl, WN_WORK, 0); life_ev(ctl, WN_PAID, 0);
    if (L->prog >= 3 && L->lvl < 4) { L->lvl++; L->prog = 0; funds += 100 * L->lvl; sprintf(b, "Promoted: %s! +$%d", JOBLV[L->job - 1][L->lvl], pay + 100 * L->lvl); life_ev(ctl, WN_PROMO, 0); trg_ev(EV_PROMOS, 1); }
    else if (L->strike >= 2) { L->strike = 0; L->prog = 0; if (L->lvl > 0) { L->lvl--; sprintf(b, "Demoted to %s", JOBLV[L->job - 1][L->lvl]); } else { L->job = 0; strcpy(b, "You were fired"); } life_fear(ctl, FR_DEMOTE); }
    say(b); life_ver++;
}
/* jobui 1 is Career. 2 asks before discarding a career. Keep owns focus
 * initially and Quit moves to a different touch target on confirmation. */
static void job_choose(int row) {
    Life *L = &life[ctl];
    if (stage_of(sims[ctl].age) < 3 || row < 0 || row >= (L->job ? 2 : JOBN)) return;
    action_sel = row;
    if (!L->job) { job_take(row); jobui = 0; return; }
    if (jobui == 2) {
        if (!row) { jobui = 1; action_sel = 0; return; }
        L->job = L->lvl = L->prog = L->strike = 0;
        life_ver++; say("You quit your job"); jobui = 0; return;
    }
    if (row) { jobui = 2; action_sel = 0; return; }
    job_work();
}
static void job_draw(void) {
    const Life *L = &life[ctl];
    char t[64];
    backdrop();
    text_fit(8,5,FS_HEAD,102,TXT,jobui==2 ? "Leave job?" : "Career");
    text_box(108,2,140,16,FS_SMALL,C15(25,28,31),AL_R,"Mon-Fri  6 am - 3:59 pm");
    if (stage_of(sims[ctl].age) < 3) {
        text_fit(12,52,FS_BODY,232,TXT,job_blocked());
    } else if (!L->job) {
        for (int k=0;k<JOBN;k++) {
            int y=20+k*24;
            flow_row(y,"",action_sel==k);
            text_fit(16,y+2,FS_BODY,164,TXT,JOBNM[k]);
            text_fit(16,y+13,FS_SMALL,164,C15(25,28,31),JOBLV[k][0]);
            snprintf(t,sizeof t,"$%d",job_rate(ctl,k,0));
            text_box(180,y,60,23,FS_NUM,C15(31,31,19),AL_R,t);
        }
    } else {
        int pay=job_rate(ctl,L->job-1,L->lvl);
        snprintf(t,sizeof t,"%s  /  %s",JOBLV[L->job-1][L->lvl],JOBNM[L->job-1]);
        text_fit(8,27,FS_HEAD,240,TXT,t);
        snprintf(t,sizeof t,"Level %d of 5    $%d per good shift",L->lvl+1,pay);
        text_fit(8,44,FS_BODY,240,TXT,t);
        if (jobui==2) {
            text_fit(8,63,FS_BODY,240,C15(31,24,12),"You will lose your rank and progress.");
            flow_row(82,"Keep this job",action_sel==0);
            flow_row(106,"Confirm resignation",action_sel==1);
        } else {
            if (L->lvl==4) strcpy(t,"Highest rank");
            else snprintf(t,sizeof t,"Promotion %d/3",L->prog);
            text_fit(8,61,FS_BODY,105,TXT,t);
            snprintf(t,sizeof t,"Strikes %d/2   Shifts %d",L->strike,L->shifts);
            text_box(113,59,135,14,FS_BODY,TXT,AL_R,t);
            const char *reason=job_blocked();
            if (reason) text_fit(8,82,FS_BODY,240,C15(31,23,12),reason);
            else {
                int good=job_good_shift();
                snprintf(t,sizeof t,"%s    $%d%s",o_rt?"DS clock stays on":"Advances 6 hours",good?pay:pay/2,
                         good?" pay":"  Low mood");
                text_fit(8,82,FS_BODY,240,good?C15(20,31,22):C15(31,23,12),t);
            }
            flow_row(108,reason?"Shift unavailable":"Go to work",action_sel==0);
            flow_row(132,"Quit job...",action_sel==1);
        }
    }
    text_fit(8,172,FS_SMALL,168,TXT,!L->job?"A: take job   Pay per good shift":"Up/Down: select   A: choose");
    text_fit(8,183,FS_SMALL,168,TXT,jobui==2?"B: keep job   Start: close":"B/Start: close");
    flow_back_button();
}
static void job_keys(int held,int down) {
    int n=life[ctl].job?2:JOBN, r=ui_rep(held,down,vbl_n);
    if (stage_of(sims[ctl].age)<3) return;
    action_sel=CLAMP(action_sel,0,n-1);
    if (r&(KEY_UP|KEY_LEFT)) action_sel=(action_sel+n-1)%n;
    else if (r&(KEY_DOWN|KEY_RIGHT)) action_sel=(action_sel+1)%n;
    else if (down&KEY_A) job_choose(action_sel);
}
static void job_touch(int tx,int ty) {
    if (hit(DS_BACK_X,DS_BACK_Y,DS_BACK_W,DS_BACK_H,tx,ty)) {
        if (jobui==2) job_choose(0);
        else jobui=0;
        return;
    }
    int has_job=life[ctl].job!=0;
    int row=ds_row_hit(tx,ty,!has_job?20:jobui==2?82:108,has_job?2:JOBN);
    if (row>=0) job_choose(row);
}

/* action_sel indexes the visible library, never a raw bank slot. */
static int juke_count(void) {
    return mus_ok==1 ? music_library_size(mus_n,juke_archive) : 0;
}
static void juke_archive_toggle(void) {
    if (mus_ok==1 && music_library_size(mus_n,1)) {
        juke_archive^=1; action_sel=0;
    }
}
static void juke_play(int pos) {
    if (pos<0 || pos>=juke_count()) return;
    int id=music_library_index(mus_n,juke_archive,pos);
    if (id<0) return;
    action_sel=pos; o_song=id+1; life_ev(ctl,WN_SONG,0);
}
static void juke_skip(int dir) {
    int id=music_library_skip(mus_n,juke_archive,o_song?o_song-1:mus_cur,dir);
    juke_play(music_library_position(mus_n,juke_archive,id));
}
static void juke_page(int dir) {
    int n=juke_count();
    if (!n) return;
    int pages=(n+4)/5;
    action_sel=((action_sel/5+pages+dir)%pages)*5;
}
static void juke_keys(int held,int down) {
    if (down&KEY_SELECT) juke_archive_toggle();
    int n=juke_count();
    if (!n) return;
    int r=ui_rep(held,down,vbl_n);
    if (down&KEY_RIGHT) juke_skip(1);
    else if (down&KEY_LEFT) juke_skip(-1);
    else if (down&KEY_L) juke_page(-1);
    else if (down&KEY_R) juke_page(1);
    else if (r&KEY_UP) action_sel=(action_sel+n-1)%n;
    else if (r&KEY_DOWN) action_sel=(action_sel+1)%n;
    else if (down&KEY_X) { o_song=0; area_context=juke_archive; }
    else if (down&KEY_A) juke_play(action_sel);
}
static void juke_draw(void) {
    char t[80];
    backdrop();
    int n=juke_count(),pages=(n+4)/5;
    if (action_sel<0 || action_sel>=n) action_sel=0;
    text_fit(8,5,FS_HEAD,116,TXT,juke_archive?"Music archive":"Jukebox");
    if (n && music_library_size(mus_n,1))
        chip(172,0,76,24,juke_archive?"Classics":"Archive",0);
    flow_back_button();
    if (!n) { text_fit(8,52,FS_BODY,240,TXT,"Songs unavailable."); return; }
    snprintf(t,sizeof t,"%d/%d",action_sel/5+1,pages);
    text_box(122,1,46,20,FS_NUM,TXT,AL_C,t);
    if (o_msrc) strcpy(t,"Select Songs in Music source to listen.");
    else if (!o_mus || !o_vol) strcpy(t,"Check master and music volume.");
    else snprintf(t,sizeof t,"Playing  %.55s",mus_cur>=0?mus_name(mus_cur):"-");
    text_fit(8,26,FS_SMALL,240,C15(31,31,19),t);
    int base=action_sel/5*5;
    for (int k=0;k<5 && base+k<n;k++) {
        int id=music_library_index(mus_n,juke_archive,base+k),y=38+24*k;
        flow_row(y,"",base+k==action_sel);
        snprintf(t,sizeof t,"%d",id+1);
        text_box(13,y,24,23,FS_NUM,id==mus_cur?C15(31,31,12):TXT,AL_C,t);
        text_fit(42,y+7,FS_BODY,200,TXT,mus_name(id));
    }
    text_fit(8,158,FS_SMALL,240,TXT,"A: play   L/R: page   Left/Right: skip");
    chip(8,168,38,24,"<",0); chip(48,168,38,24,">",0);
    chip(88,168,40,24,"Skip",0);
    chip(130,168,50,24,juke_archive?"Area":"Auto",!o_song&&area_context==juke_archive);
}
static void juke_touch(int tx,int ty) {
    if (hit(DS_BACK_X,DS_BACK_Y,DS_BACK_W,DS_BACK_H,tx,ty)) { juke=0; return; }
    int n=juke_count();
    if (!n) return;
    if (hit(172,0,76,24,tx,ty)) { juke_archive_toggle(); return; }
    int row=ds_row_hit(tx,ty,38,5);
    if (row>=0) { juke_play(action_sel/5*5+row); return; }
    if (hit(8,168,38,24,tx,ty)) juke_page(-1);
    else if (hit(48,168,38,24,tx,ty)) juke_page(1);
    else if (hit(88,168,40,24,tx,ty)) juke_skip(1);
    else if (hit(130,168,50,24,tx,ty)) { o_song=0; area_context=juke_archive; }
}
static void life_panel(void) {   // the top screen's second page: job, aspiration, wants, fear, the dog
    const Life *L = &life[cur_sim]; char t[56]; panel(6, 72, 244, 114, "Life");
    if (L->job) sprintf(t, "Job: %.14s  L%d  $%d", JOBLV[L->job - 1][L->lvl], L->lvl + 1, job_rate(cur_sim,L->job-1,L->lvl)); else strcpy(t, "Job: none (Activities > Career)");
    text_box(11, 88, 236, 12, FS_BODY, TXT, AL_L, t);
    sprintf(t, "Aspiration: %d stars", L->pts / 1500); text_box(11, 101, 146, 12, FS_BODY, C15(31, 31, 20), AL_L, t); rect(158, 102, 84, 8, C15(2, 6, 14)); rect(159, 103, 82 * (L->pts % 1500) / 1500, 6, C15(31, 26, 6));
    for (int k = 0; k < 3; k++) { if (!L->wk[k] || L->wk[k] >= WN_N) continue; if (L->wk[k] == WN_CASH) sprintf(t, "Have $%d", L->wa[k]); else strcpy(t, WNM[L->wk[k]]);
        rect(14, 118 + k * 13, 8, 8, C15(8, 22, 8)); text_box(23, 116 + k * 13, 160, 12, FS_BODY, TXT, AL_L, t); sprintf(t, "+%d", WPT[L->wk[k]]); text_box(190, 116 + k * 13, 56, 12, FS_NUM, C15(31, 31, 20), AL_R, t); }
    if (L->fear && L->fear < FR_N) { text_box(11, 152, 40, 12, FS_BODY, C15(31, 14, 12), AL_L, "Fear:"); text_box(48, 152, 150, 12, FS_BODY, TXT, AL_L, FNM[L->fear]); }
    if (dog_have) { sprintf(t, "%s: %s", dog_name, dog.hun > 50 ? "happy" : dog.hun > 20 ? "peckish" : "hungry!"); text_fit(150, 163, FS_BODY, 98, TXT, t); }
    { const TrState *tt = &dtr[cur_sim]; if (tt->wish) { char n[26]; trg_title(n, tr_wish_name[tt->wish], 26); sprintf(t, "Wish: %s", n); text_box(11, 163, 138, 12, FS_BODY, TXT, AL_L, t); }   // (D73) the wish and the first traits
      { char u[60]; u[0] = 0; for (int k = 0, c = 0; k < TR_SLOTS && c < 3; k++) if (tt->tid[k]) { char n[20]; trg_title(n, trg_tname(tt->tid[k]), 20); if (c) strcat(u, ", "); strcat(u, n); c++; } text_box(11, 174, 236, 9, FS_SMALL, C15(24, 28, 31), AL_L, u); } }
}
static const char *const days_names[DAYS_N]={"Move into a home", "Sleep at home", "Earn a paycheck",
    "Visit another lot", "Make a town friend", "Join a local activity"};
static int life_goals_mask(void){
    int paid = !!(life_goal_flags & GOAL_PAY);
    for (int i = 0; i < nsim; i++) if (life[i].shifts) paid = 1;
    int friend = (life_goal_flags & GOAL_FRIEND) || contact_count(1) > 0;
    return ((home_bx>=0)<<DAYS_HOME)|((!!(life_goal_flags&GOAL_SLEEP))<<DAYS_SLEEP)|(paid<<DAYS_PAY)|
        ((!!(life_goal_flags&GOAL_VISIT))<<DAYS_VISIT)|(friend<<DAYS_FRIEND)|((!!(life_goal_flags&GOAL_OUTING))<<DAYS_OUTING);
}
static void life_goals_panel(void) {
    int mask=life_goals_mask(),done=0;
    panel(6,72,244,114,"Life goals");
    for (int i = 0; i < DAYS_N; i++) {
        int y = 89 + i * 12;
        int complete=(mask>>i)&1;
        rect(12,y+2,7,7,complete?C15(9,27,14):C15(15,18,22));
        text_box(24,y,214,11,FS_BODY,TXT,AL_L,days_names[i]); done+=complete;
    }
    char text[25]; snprintf(text,sizeof text,"%d of 6 complete",done);
    text_box(12,164,232,16,FS_BODY,TXT,AL_L,text);
    rect(132,169,103,5,PANB); rect(132,169,103*done/6,5,C15(9,27,14));
}
static u16 offbuf[256 * 192] __attribute__((aligned(32)));   // (D37) a 2D screen is drawn here and copied over in one go: no half-drawn screen is ever shown
static int ob_owner;   // 1: offbuf holds the Live HUD (so only the bands it used need clearing); anything else that shows a whole screen sets it to 0
static void off_show(u16 *dst) { DC_FlushRange(offbuf, sizeof offbuf); dmaCopy(offbuf, dst, sizeof offbuf); scr = dst; ob_owner = 0; }
static void off_show_bands(u16 *dst, u32 mask) {   // (D70) only the bands of 16 rows in mask
    for (int b = 0; b < 12; b++) if (mask >> b & 1) { int n = b; while (n < 12 && (mask >> n & 1)) n++; u16 *src = offbuf + b * 16 * 256; u32 len = (u32)(n - b) * 16 * 256 * 2; DC_FlushRange(src, len); dmaCopy(src, dst + b * 16 * 256, len); b = n; }
    scr = dst;
}
static const char *mood_word(int v) { return v >= 85 ? "Ecstatic" : v >= 65 ? "Happy" : v >= 45 ? "Fine" : v >= 30 ? "Cranky" : v >= 15 ? "Gloomy" : "Miserable"; }   // (D65) the Sims' mood words
static void thought_bubble(const Sim *m, int feeling) {   // (D65) the sim's thought, in the Needs header: a bubble with a plumbob: what it wants most (the lowest need), or that life is good
    int lo = 0; for (int k = 1; k < 6; k++) if (m->need[k] < m->need[lo]) lo = k;
    static const char *const WANT[6] = { "I'm starving!", "So bored...", "I need a nap", "Let's chat!", "Gotta go!", "I need a bath" };
    int low = m->need[lo] < 40; const char *ph = low ? WANT[lo] : feeling >= 75 ? "Life is good!" : "Just chilling";
    int w = tw(FS_BODY, ph) + 24, x = 246 - w; rect(66, 75, 181, 14, PANH);
    rect(x + 1, 75, w - 2, 14, 0xFFFF); rect(x, 76, w, 12, 0xFFFF); rect(x + 1, 75, w - 2, 1, C15(2, 5, 14)); rect(x + 1, 88, w - 2, 1, C15(2, 5, 14)); rect(x - 1, 77, 1, 10, C15(2, 5, 14)); rect(x + w, 77, 1, 10, C15(2, 5, 14));
    rect(x - 4, 83, 3, 3, 0xFFFF); rect(x - 7, 86, 2, 2, 0xFFFF);   // the thought's little dots
    plumbob(x + 4, 79); text_box(x + 10, 75, w - 12, 14, FS_BODY, low ? C15(20, 3, 3) : C15(2, 8, 4), AL_C, ph);
}
static void status_vals(int clear) {   // (D39) what changes by the minute on the Live top screen (mood, clock, funds, needs): redrawn on its own, straight on the screen, not the whole screen
    if ((on_board || mg_ui) && cur_sim == ctl) return;   // (D44: the skate screen is up; D46: a game)
    const Sim *m = &sims[cur_sim]; char t[48];
    int feeling = mood(m);
    rect(112, 26, 70, 9, C15(24, 28, 31)); rect(113, 27, 68 * feeling / 100, 7, need_col(feeling)); text_box(112, 26, 70, 9, FS_SMALL, C15(1, 4, 10), AL_C, mood_word(feeling));
    if (clear) { rect(78, 41, 170, 10, PAN); rect(78, 53, 170, 10, PAN); }
    int mn = minutes % 1440, h12 = (mn / 60) % 12 ? (mn / 60) % 12 : 12;
    { char tm[12], rest[24]; const char *dn = DAYN[(minutes / 1440) % 7]; sprintf(tm, "%d:%02d", h12, mn % 60); sprintf(rest, "%s  %s", mn / 60 >= 12 ? "PM" : "AM", SEASN[fm_season()]);   // (D65: the day, the clock in the NUMBER font, then AM/PM and the season)
      int x = 79, y = box_mid(41, 10, FS_BODY) - 1; text(x, y, FS_BODY, C15(24, 28, 31), dn); x += tw(FS_BODY, dn) + 6; text(x, y, FS_NUM, TXT, tm); x += tw(FS_NUM, tm) + 5; text(x, y, FS_BODY, C15(24, 28, 31), rest); }
    text_box(76, 53, 40, 10, FS_BODY, C15(31, 31, 20), AL_L, "Funds"); sprintf(t, "%d", funds); text_box(112, 53, 64, 10, FS_NUM, C15(31, 31, 20), AL_L, t); if (o_pm) { sprintf(t, "%dfps %dq", fps_now, polys_last / 2); text_box(176, 53, 72, 10, FS_SMALL, polys_last > 2900 ? C15(31, 12, 8) : C15(24, 28, 31), AL_R, t); }
    if (info_pg >= 1) return;
    if (zone != Z_ISLAND) thought_bubble(m, feeling);
    for (int k = 0; k < 6; k++) { int cx = 14 + (k & 1) * 120, cy = 94 + (k >> 1) * 30;
        rect(cx + 3, cy + 3, 8, 8, need_col(m->need[k])); rect(cx + 18, cy + 7, 84, 8, C15(2, 6, 14)); rect(cx + 19, cy + 8, 82 * m->need[k] / 100, 6, need_col(m->need[k])); }
}
static void draw_top_status(void) {   // the top screen while you live: the sim's mood, the time and money, and the needs (or the bio of another sim)
    if (mg_ui) { mg_top(); return; }   // (D46) a mini-game: its screen
    if (on_board && cur_sim == ctl) { skate_top(); return; }   // (D44) riding: the score and the combo
    scr = offbuf; backdrop(); const Sim *m = &sims[cur_sim];
    char t[48];
    if (info_pg == 3) { face(8, 8, 56, m); panel(70, 6, 180, 60, sname[cur_sim]); text_box(76, 26, 36, 9, FS_BODY, TXT, AL_L, "Mood"); sprintf(t, "%s %d", STGN[stage_of(m->age)], m->age); text_box(184, 26, 64, 9, FS_BODY, C15(31, 31, 20), AL_R, t); status_vals(0); trg_wishpage(cur_sim); return; }   // (D76) the wish page: any housemate
    if (info_pg == 2) { face(8, 8, 56, m); panel(70, 6, 180, 60, sname[cur_sim]); text_box(76, 26, 36, 9, FS_BODY, TXT, AL_L, "Mood"); sprintf(t, "%s %d", STGN[stage_of(m->age)], m->age); text_box(184, 26, 64, 9, FS_BODY, C15(31, 31, 20), AL_R, t); status_vals(0); trg_page(cur_sim); return; }   // (D73) the traits page: any housemate
    {
        face(8, 8, 56, m);
        panel(70, 6, 180, 60, sname[cur_sim]);
        text_box(76, 26, 36, 9, FS_BODY, TXT, AL_L, "Mood"); sprintf(t, "%s %d", STGN[stage_of(m->age)], m->age); text_box(184, 26, 64, 9, FS_BODY, C15(31, 31, 20), AL_R, t);
        if (info_pg == 1 || info_pg == 4) { status_vals(0); if (info_pg == 1) life_panel(); else life_goals_panel(); return; }
        panel(6, 72, 244, 114, "Needs");
        if (zone == Z_ISLAND) { int n = 0; for (int k = 0; k < SEC_N; k++) n += (isl_secrets >> k) & 1; sprintf(t, "W%d S%d L%d Food %d  %d/8", isl_wood, isl_stone, isl_leaves, isl_food, n); text_box(66, 74, 180, 14, FS_BODY, C15(31, 31, 20), AL_R, t); }   // (D37: wood, stone, leaves, food, secrets)
        static const int order[6] = { 0, 1, 2, 3, 4, 5 };
        for (int k = 0; k < 6; k++) { int n = order[k], cx = 14 + (k & 1) * 120, cy = 94 + (k >> 1) * 30;
            rect(cx, cy, 14, 14, C15(18, 24, 31)); text_box(cx + 17, cy - 4, 86, 10, FS_BODY, TXT, AL_L, NEEDN[n]); }
        status_vals(0);
    }
}
static void hud_clear(void) { u32 *q = (u32 *)hud; for (int i = 0; i < 256 * 192 / 2; i++) q[i] = 0; ob_owner = 0; }
enum { S_CHAT, S_PLAY, S_HUG, S_JOKE, S_TEASE, S_ARGUE, S_FLIRT, S_KISS, S_BABY, S_FEED, S_TEACH, S_TUCK, S_ADVICE, S_INVITE, S_DAY, S_SHARE, S_HELP, S_STORY, S_GAME, S_N };
static const char *const SOCN[S_N] = { "Chat", "Play", "Hug", "Joke", "Tease", "Argue", "Flirt", "Kiss", "Try for Baby", "Feed", "Teach", "Tuck In", "Advice", "Invite Home", "Ask about day", "Share snack $5", "Offer help", "Tell a story", "Friendly game" };
static const signed char SREL[S_N] = { 1, 1, 1, 1, -1, -2, 1, 2, 1, 0, 1, 0, 1, 0, 1, 2, 2, 1, 1 };
static const u8 SSOC[S_N] = { 25, 10, 20, 10, 0, 0, 15, 25, 10, 0, 5, 0, 15, 0, 15, 18, 15, 18, SA_GAME_SOCIAL }, SFUN[S_N] = { 0, 30, 0, 20, 10, 0, 10, 0, 30, 0, 15, 0, 0, 0, 0, 4, 0, SA_STORY_FUN, 0 };
static int rom_ok(int sa, int sb) { return (sa == 3 && sb == 3) || (sa >= 4 && sb >= 4); }   // romance: teens with teens, adults and elders with each other; never across the line
static int soc_ok(int id, int sa, int sb, int rel, int cit) {
    switch (id) {
        case S_CHAT: return sa >= 1 && sb >= 1; case S_PLAY: return sa >= 1 && (sa <= 2 || sb <= 2); case S_HUG: return sa >= 1; case S_JOKE: return sa >= 2 && sb >= 2;
        case S_TEASE: return sa >= 2 && sb >= 2; case S_ARGUE: return sa >= 3 && sb >= 2; case S_FLIRT: return sa >= 3 && sb >= 3 && rom_ok(sa, sb);
        case S_KISS: return sa >= 3 && sb >= 3 && rom_ok(sa, sb) && rel >= 4; case S_BABY: return !cit && sa == 4 && sb == 4 && rel >= 6;
        case S_FEED: return !cit && sa >= 2 && sb <= 1; case S_TEACH: return sa >= 3 && sb >= 1 && sb <= 2; case S_TUCK: return !cit && sa >= 2 && sb <= 1;
        case S_ADVICE: return sa >= 2 && sb == 5; case S_INVITE: return cit && sa >= 3 && sb >= 3 && rel >= 3; case S_DAY: return cit && sa >= 2 && sb >= 2;
        case S_SHARE: case S_STORY: case S_GAME: return sa >= 2 && sb >= 2;
        case S_HELP: return cit && sa >= 3 && sb >= 2; }
    return 0;
}
static int soc_pick[S_N];
static int soc_list(int tgt) { int sa = stage_of(sims[ctl].age), sb, rel, cit = tgt <= -2, n = 0;
    if (cit) { int k = -2 - tgt; if (k < 0 || k >= CITN || !cit_vis(&cits[k])) return 0; const Cit *c = &cits[k]; sb = c->stage; rel = crel_peek(c->id); } else { if (tgt < 0 || tgt >= nsim || tgt == ctl) return 0; sb = stage_of(sims[tgt].age); rel = sims[tgt].rel; }
    // Keep progress actions reachable instead of truncating them behind arguments and teasing.
    static const u8 order[S_N] = { S_CHAT, S_PLAY, S_HUG, S_JOKE, S_INVITE, S_BABY, S_KISS, S_FLIRT, S_DAY, S_SHARE, S_HELP, S_STORY, S_GAME, S_FEED, S_TEACH, S_TUCK, S_ADVICE, S_TEASE, S_ARGUE };
    for (int k = 0; k < S_N; k++) { int id = order[k]; if (soc_ok(id, sa, sb, rel, cit)) soc_pick[n++] = id; } return n; }
static void contacts_clamp(void) {
    int n = contact_count(0);
    if (contact_sel < 0) contact_sel = 0;
    if (contact_sel >= n) contact_sel = n > 0 ? n - 1 : 0;
}
static int contact_stage(u16 id) {
    // A home roster identity is stable across patch changes and cold loads.
    // Older worlds used a block and an actor slot, recoverable only nearby.
    if(town_resident&&!town_legacy)
        return ds_cit_stage(ds_home_hash((u32)seed^(unsigned)id*0x9e3779b9u));
    for(int k=0;k<NCIT;k++)if(cits[k].on&&cits[k].id==id)return cits[k].stage;
    return -1;
}
static int contacts_status(int slot) {
    if(slot<0||slot>=DS_CONTACT_CAP)return DS_CALL_UNKNOWN;
    if(ctl<0||ctl>=nsim||stage_of(sims[ctl].age)<2)return 6;
    const CRel *c=&crt[slot];
    int hour=(minutes/60)%24,result=ds_contact_can_call(c,hour);
    if(result!=DS_CALL_OK)return result;
    int stage=contact_stage(c->id);
    if(stage<0)return DS_CALL_OK;
    int a=ds_cit_activity(c->id,stage,hour,(minutes/1440)%7);
    return a==DS_CIT_HOME||a==DS_CIT_OUT?DS_CALL_OK:DS_CALL_BUSY;
}
static const char *contacts_reason(int slot,int status) {
    if(status==DS_CALL_BUSY&&slot>=0&&slot<DS_CONTACT_CAP){
        const CRel *c=&crt[slot];
        if((c->talks&DS_CONTACT_TALK_MASK)>=4)return "Talked enough today";
        int stage=contact_stage(c->id),day=(minutes/1440)%7,hour=minutes/60%24;
        if(stage>=0){
            int now=ds_cit_activity(c->id,stage,hour,day);
            for(int h=hour+1;h<21;h++){
                int a=ds_cit_activity(c->id,stage,h,day);
                if(a==DS_CIT_HOME||a==DS_CIT_OUT){
                    static char hint[36];
                    const char *why=now==DS_CIT_SCHOOL?"At school":now==DS_CIT_WORK?"Working":"Asleep";
                    snprintf(hint,sizeof hint,"%s - call at %02d:00",why,h);
                    return hint;
                }
            }
            return "Busy until tomorrow";
        }
    }
    static const char *const reason[]={"Ready to call","Meet someone in town first","Make friends in person first","Already called today","Busy: try later or another friend","Call between 8am and 9pm","Too young to call"};
    return reason[status>=0&&status<7?status:DS_CALL_UNKNOWN];
}
static void contacts_call(void) {
    contacts_clamp();int slot=ds_contact_slot(crt,contact_sel),result=contacts_status(slot);
    if(result!=DS_CALL_OK){say(contacts_reason(slot,result));return;}
    CRel *c=&crt[slot];ds_contact_call(c,(minutes/60)%24);
    sims[ctl].need[3]=cl100(sims[ctl].need[3]+18);
    life_ev(ctl,WN_CALL,0);life_ev(ctl,WN_CHAT,0);trg_ev(EV_CHATS,1);life_ver++;
    static char line[48];snprintf(line,sizeof line,"Called %s %s",FNAMES[c->id%12],LNAMES[(c->id/12)%8]);
    popup=0;say(line);sfx(3);
}
static void contacts_keys(int held,int down) {
    int old=contact_sel,r=ui_rep(held,down,vbl_n);
    if(r&KEY_UP)contact_sel--;if(r&KEY_DOWN)contact_sel++;
    if(r&KEY_LEFT)contact_sel-=5;if(r&KEY_RIGHT)contact_sel+=5;
    contacts_clamp();if(contact_sel!=old)msg_t=0;
    if(down&KEY_A)contacts_call();
}
static void contacts_draw(void) {
    char name[48],line[48];contacts_clamp();int n=contact_count(0),base=(contact_sel/5)*5;
    backdrop();text_box(8,0,240,16,FS_HEAD,TXT,AL_L,"Contacts");
    text_fit(8,20,FS_BODY,240,TXT,"Up/Down: select  A: call  B: back");
    if(!n){text_box(8,56,240,18,FS_BODY,TXT,AL_C,"No contacts yet.");text_box(8,80,240,18,FS_BODY,TXT,AL_C,"Meet people and chat in town.");}
    for(int k=0;k<5;k++){
        int slot=ds_contact_slot(crt,base+k);if(slot<0)break;const CRel *c=&crt[slot];
        snprintf(name,sizeof name,"%s %s",FNAMES[c->id%12],LNAMES[(c->id/12)%8]);
        int status=contacts_status(slot);snprintf(line,sizeof line,"%s - %s",relname(c->rel),status==DS_CALL_OK?"Ready":status==DS_CALL_ALREADY?"Called today":status==DS_CALL_BUSY?"Busy":"Unavailable");
        service_row(k,name,line,base+k==contact_sel,status==DS_CALL_OK);
    }
    int slot=ds_contact_slot(crt,contact_sel),status=contacts_status(slot);
    text_fit(8,158,FS_SMALL,240,msg_t>0?C15(31,23,12):C15(25,28,31),msg_t>0&&msg?msg:contacts_reason(slot,status));
    chip(8,168,48,24,"Prev",0);chip(60,168,48,24,"Next",0);chip(112,168,64,24,"Call",status==DS_CALL_OK);chip(184,168,64,24,"Back",0);
    snprintf(line,sizeof line,"%d / %d",n?base/5+1:0,(n+4)/5);text_box(184,0,64,16,FS_SMALL,TXT,AL_R,line);
}
static void contacts_touch(int tx,int ty) {
    if(hit(184,168,64,24,tx,ty)){popup=0;return;}
    contacts_clamp();int n=contact_count(0),base=(contact_sel/5)*5,old=contact_sel;
    int row=ds_row_hit(tx,ty,38,MIN(5,n-base));
    if(row>=0)contact_sel=base+row;
    else if(hit(8,168,48,24,tx,ty))contact_sel=MAX(0,base-5);
    else if(hit(60,168,48,24,tx,ty)){if(base+5<n)contact_sel=base+5;}
    else if(hit(112,168,64,24,tx,ty)){contacts_call();return;}
    contacts_clamp();if(contact_sel!=old)msg_t=0;
}
static int outing_group_ds(int i){
    if(i<0||i>=nsim||zone!=Z_CITY||!nb_ok||lot_bx<0)return -1;
    const Sim *m=&sims[i];
    return outing_group(nb[1][1].lot,m->x<0||m->y<0||m->x>=13*16||m->y>=13*16);
}
static int outing_check_ds(int id){
    const Sim *m=&sims[ctl];int st=stage_of(m->age);
    return outing_check(id,outing_group_ds(ctl),st>=4?2:st>=3?1:st>=2?0:-1,minutes%1440,
        funds,m->need[2],on_board||m->act_left>0||m->act>=0);
}
static void outing_start_ds(int id){
    int ck=outing_check_ds(id);
    if(ck!=OUT_OK){say(outing_reason[ck]);return;}
    const Outing *o=outing_get(id);Sim *m=&sims[ctl];
    funds-=o->fee;m->need[2]=cl100(m->need[2]-o->energy);
    m->act=OUT_DS_ACTION;m->act_amt=id;m->act_left=m->face=o->duration;m->act_obj=-1;m->tgt=m->soc=-1;
    m->tx=m->wx=m->x;m->ty=m->wy=m->y;
    popup=0;life_ver++;say(o->title);
}
// Handheld contacts use the existing persistent table and daily talk budget.
static int outing_pick_ds(const Sim *m,const Cit *host,int *existing){
    // A new guest may not fit in a protected contact list. Keep the
    // closest existing guest too, without acquiring any speculative slots.
    int dist[2]={68,68},rel[2]={0,0},id[2]={0,0},slot[2]={-1,-1};
    for(int k=0;k<CITN;k++){
        const Cit *c=&cits[k];if(!cit_vis(c)||!c->id||c==host||c->stage<2||c->x<0||c->y<0)continue;
        int d=outing_link_distance(m->x/16,m->y/16,c->x/16,c->y/16,SLC);
        if(d<0||cit_activity(c)!=DS_CIT_OUT)continue;
        const CRel *old=ds_contact_find(crt,c->id);
        if(old&&(old->taken||(!host&&(old->rel>=10||(old->talks&DS_CONTACT_TALK_MASK)>=4))))continue;
        if(host){
            unsigned a=host->ps?host->ps:host->id,b=c->ps?c->ps:c->id;
            int known=bore_peer_recent(peer_meetings,a,b,live_pacing.ticks>>5);
            if(a==b||known<0)continue;
            d=outing_companion_cost(d,known);
        }
        int group=old!=NULL,r=old?old->rel:0;
        if(outing_link_prefer(d,r,c->id,dist[group],rel[group],id[group])){
            dist[group]=d;rel[group]=r;id[group]=c->id;slot[group]=k;
        }
    }
    if(existing)*existing=slot[1];
    return slot[dist[0]<dist[1]?0:1];
}
static const char *outing_contact_ds(int i,int community){
    const Sim *m=&sims[i];if(i!=ctl||slv[i]||m->x<0||m->y<0)return NULL;
    int existing,first=outing_pick_ds(m,0,&existing);
    if(first<0)return NULL;
    CRel *cr=crel(cits[first].id);
    if(!cr&&existing>=0){first=existing;cr=crel(cits[first].id);}
    if(!cr)return NULL;
    cr->rel++;cr->talks++;
    life_ev(i,WN_NEIGHBOR,0);
    if(cr->rel==3){life_ev(i,WN_FRIEND,0);life_ev(i,WN_TOWNFRIEND,0);}
    // say retains the pointer until the toast expires.
    static char line[40];
    snprintf(line,sizeof line,cr->rel==3?"New friend %s %s +1":"Joined by %s %s +1",
             FNAMES[cr->id%12],LNAMES[(cr->id/12)%8]);
    if(community){
        int second=outing_pick_ds(m,&cits[first],NULL);
        if(second>=0){
            const Cit *a=&cits[first],*b=&cits[second];
            int meeting=bore_peer_outing(peer_meetings,a->ps?a->ps:a->id,b->ps?b->ps:b->id,live_pacing.ticks>>5);
            if(meeting)snprintf(line,sizeof line,"%s%s +1 met %s%s",cr->rel==3?"New friend ":"",
                FNAMES[a->id%12],FNAMES[b->id%12],meeting==BORE_PEER_REUNION?" again":"");
        }
    }
    return line;
}
static void outing_done_ds(int i,int id){
    if(!outing_complete(id,outing_group_ds(i),0))return;
    const Outing *o=outing_get(id);Sim *m=&sims[i];
    m->need[0]=cl100(m->need[0]+o->food);m->need[1]=cl100(m->need[1]+o->fun);
    m->need[2]=cl100(m->need[2]+o->rest);m->need[3]=cl100(m->need[3]+o->social);
    if(o->skill==OUT_SK_FARM)fm_sk(i,o->gain);
    if(i==ctl){
        if(o->kind==OUT_COMMUNITY)trg_ev(EV_KIND,1);
        const char *guest=outing_link_social_gain(o->kind==OUT_COMMUNITY,o->social)?outing_contact_ds(i,o->kind==OUT_COMMUNITY):NULL;
        say(guest?guest:o->done);
        sfx(3);
    }
    life_ev(i,WN_OUTING,0);if(o->kind==OUT_LEARN)life_ev(i,WN_CLASS,0);if(o->kind==OUT_COMMUNITY)life_ev(i,WN_COMMUNITY,0);
    life_ver++;
}
static void menu_do(int k);
static void popup_pick(int k);
static void live_touch(int tx, int ty);
static void start_soc(int ai, int tgt, int id);
static void menu_clamp(void) {
    if (menu_tab < 0 || menu_tab > 3) menu_tab=0;
    if (menu_sel < 0) menu_sel=0;
    if (menu_sel >= DS_MENU_COUNT[menu_tab]) menu_sel=DS_MENU_COUNT[menu_tab]-1;
}
static void menu_tab_change(int tab) {
    menu_tab=(tab+4)%4; menu_clamp(); ui_snd(UI_MOVE);
}
static void menu_touch(int tx, int ty) {
    menu_clamp();
    if (hit(DS_BACK_X,DS_BACK_Y,DS_BACK_W,DS_BACK_H,tx,ty)) { menu_open=0; return; }
    for (int i=0;i<4;i++) if(hit(8+i*60,14,60,24,tx,ty)) { menu_tab_change(i); return; }
    int row=ds_row_hit(tx,ty,DS_ROW_Y,DS_MENU_COUNT[menu_tab]);
    if(row>=0){menu_sel=row;ui_snd(UI_OK);menu_do(ds_menu_action(menu_tab,row));}
}
static void flow_back_button(void) { chip(DS_BACK_X,DS_BACK_Y,DS_BACK_W,DS_BACK_H,"Back",0); }
static void flow_row(int y, const char *label, int selected) {
    rect(8,y,240,23,selected ? C15(1,13,13) : PANB);
    if(selected)rect(8,y,3,23,C15(31,31,12));
    text_fit(16,y+7,FS_BODY,224,TXT,label);
}
static void days_draw(void){
    static const char *const how[DAYS_N]={"Choose a home on the map.","Tap a bed at home to sleep.",
        "See shift times in Career.","Visit a new block on the map.","Talk to a neighbor more than once.","Use the activity sign at a venue."};
    panel(2,2,252,188,"Your first days");
    int mask=life_goals_mask();
    for(int i=0;i<DAYS_N;i++){
        int y=22+i*22,done=(mask>>i)&1;
        rect(8,y,240,20,action_sel==i?C15(1,13,13):PANB);
        rect(13,y+6,8,8,done?C15(9,27,14):C15(15,18,22));
        text_fit(28,y+5,FS_BODY,210,TXT,days_names[i]);
    }
    text_fit(8,156,FS_SMALL,240,C15(25,28,31),how[action_sel]);
    flow_back_button();
}
static void days_open_venue(void){
    const Settle *town=bm_set(bm_capital());if(!town)return;
    int x=lot_bx>=0&&lot_bx<BM_N?lot_bx:town->x,y=lot_by>=0&&lot_by<BM_N?lot_by:town->y;
    int age=stage_of(sims[ctl].age),day=(minutes/1440)%7,minute=minutes%1440,best=1000;
    age=age>=4?2:age>=3?1:age>=2?0:-1;
    menu_do(DM_MAP);
    for(int by=MAX(0,y-8);by<=MIN(BM_N-1,y+8);by++)for(int bx=MAX(0,x-8);bx<=MIN(BM_N-1,x+8);bx++){
        BInfo b;bm_block(bx,by,&b);int group=outing_group(b.lot,0);
        if(group<0||b.terrain==BT_SEA)continue;
        int distance=ABS(bx-x)+ABS(by-y);
        for(int j=0;j<2;j++){
            const Outing *o=outing_get(living_outing_index(group,j,day));
            if(!o||age<o->age)continue;
            int score=distance+(!outing_is_open(o,minute)?40:0)+(funds<o->fee?80:0);
            if(score<best){best=score;sel_x=bx;sel_y=by;}
        }
    }
    if(best<1000)say("Venue selected. A visits.");
}
static void days_choose(int goal){
    popup=0;
    switch(goal){
        case DAYS_HOME:case DAYS_SLEEP:
            if(home_bx>=0&&is_home(lot_bx,lot_by))say(goal==DAYS_SLEEP?"Tap a bed, then Sleep.":"This household has a home.");
            else{menu_do(DM_MAP);if(home_bx>=0){sel_x=home_bx;sel_y=home_by;}}
            break;
        case DAYS_PAY:menu_do(DM_CAREER);break;
        case DAYS_VISIT:menu_do(DM_MAP);break;
        case DAYS_FRIEND:
            if(contact_count(0)>0)menu_do(DM_CONTACTS);else say("Tap a neighbor to chat.");
            break;
        case DAYS_OUTING:days_open_venue();break;
    }
}
static void live_menu_draw(void) {
    menu_clamp(); backdrop(); text_box(8,0,240,14,FS_HEAD,TXT,AL_L,"Life menu");
    for(int i=0;i<4;i++){chip(8+i*60,14,60,24,"",menu_tab==i);text_fit(12+i*60,22,FS_BODY,52,TXT,DS_MENU_TABS[i]);}
    for(int i=0;i<DS_MENU_COUNT[menu_tab];i++){
        const DsMenuRow *entry=&DS_MENU_ROWS[menu_tab][i];
        char pet_label[30];
        const char *label=entry->label;
        if(entry->action==DM_ADOPT&&dog_have){snprintf(pet_label,sizeof pet_label,"Dog care   %s",dog_name);label=pet_label;}
        flow_row(DS_ROW_Y+24*i,label,i==menu_sel);
    }
    text_fit(8,159,FS_SMALL,240,C15(25,28,31),dog_have&&ds_menu_action(menu_tab,menu_sel)==DM_ADOPT?"Pet, play fetch or feed your dog.":DS_MENU_ROWS[menu_tab][menu_sel].help);
    text_fit(8,173,FS_SMALL,168,TXT,"Pad: select  L/R: section");
    text_fit(8,184,FS_SMALL,168,TXT,"A: open  B/Start: resume");flow_back_button();
}
static void pet_open(void) {
    if (!dog_have) { pet_begin(0); return; }
    popup=4; action_sel=0; msg_t=0;
}
static void pet_choose(int row) {
    if (!dog_have || row<0 || row>2) return;
    Sim *m=&sims[ctl];
    action_sel=row;
    if (row==2) {
        if (dog.hun>=100) { pet_message(""," is already full."); return; }
        if (funds<5) { say("You need $5 for food."); return; }
        funds-=5; dog.hun=100;
        pet_message(""," is fed. Yum!"); life_ev(ctl,WN_PETFEED,0);
    } else {
        if (!row) {
            m->need[1]=cl100(m->need[1]+(dog.hun>20?25:8));
            m->need[3]=cl100(m->need[3]+8);
            pet_message(""," wags a happy tail!");
        } else {
            m->need[1]=cl100(m->need[1]+35);
            m->need[2]=cl100(m->need[2]-8);
            say("Playing fetch");
        }
        life_ev(ctl,WN_PET,0); life_ev(ctl,WN_FUN,0);
    }
    trg_ev(EV_CARES,1); popup=0; life_ver++;
}
static void pet_draw(void) {
    char t[52]; backdrop();
    draw_dog_portrait(4,-2,dog_coat,dog_ears,dog_size);
    text_fit(72,5,FS_HEAD,107,TXT,dog_name);
    snprintf(t,sizeof t,"$%d",funds);
    text_box(178,2,70,18,FS_NUM,TXT,AL_R,t);
    snprintf(t,sizeof t,"Food %d",dog.hun);
    text_fit(72,26,FS_BODY,68,TXT,t);
    bar(140,28,108,CLAMP(dog.hun,0,100),need_col(dog.hun));
    text_fit(72,44,FS_BODY,176,dog.hun<=20?C15(31,23,12):C15(25,28,31),
             dog.hun<=20?"Hungry! Fill the bowl.":dog.hun<=50?"Ready for a snack.":"Ready to play.");
    snprintf(t,sizeof t,"Pet %s",dog_name);
    service_row(1,t,"Fun and company",action_sel==0,1);
    service_row(2,"Play fetch","More fun, costs 8 energy",action_sel==1,1);
    snprintf(t,sizeof t,"Feed %s   $5",dog_name);
    service_row(3,t,dog.hun>=100?"Already full":funds<5?"You need $5 for food":"Fill the food bowl",action_sel==2,dog.hun<100&&funds>=5);
    if(msg_t>0)text_fit(8,143,FS_BODY,240,C15(31,25,12),msg);
    text_fit(8,172,FS_SMALL,168,TXT,"Up/Down: select   A: choose");
    text_fit(8,183,FS_SMALL,168,TXT,"B/Start: close");
    flow_back_button();
}
static void pet_touch(int tx,int ty) {
    if (hit(DS_BACK_X,DS_BACK_Y,DS_BACK_W,DS_BACK_H,tx,ty)) { popup=0; return; }
    int row=ds_row_hit(tx,ty,62,3);
    if (row>=0) pet_choose(row);
}
static void household_choose(void) {
    if(!nsim){popup=0;return;}
    household_sel=CLAMP(household_sel,0,nsim-1);cur_sim=household_sel;
    if(stage_of(sims[cur_sim].age)>0)ctl=cur_sim;
    else say("Inspecting baby. Choose an older Bore to play.");
    info_pg=0;popup=0;life_ver++;ui_ver++;
}
static void household_draw(void) {
    if(!nsim){popup=0;return;}
    household_sel=CLAMP(household_sel,0,nsim-1);backdrop();
    text_box(8,0,240,18,FS_HEAD,TXT,AL_L,"Household");
    for(int i=0;i<nsim;i++){int y=20+i*24;flow_row(y,"",i==household_sel);face(13,y+2,19,&sims[i]);
        text_fit(38,y+3,FS_BODY,204,TXT,sname[i]);
        text_fit(38,y+14,FS_SMALL,204,C15(25,28,31),i==ctl?"Playing now":stage_of(sims[i].age)==0?"Baby - inspect needs":"Choose to play as this Bore");}
    char entry[24];
    if(dog_have)snprintf(entry,sizeof entry,"Y: %s",dog_name);
    else strcpy(entry,"Y: Adopt dog");
    chip(8,168,102,24,entry,0);
    text_fit(114,175,FS_SMALL,66,TXT,"A: choose");
    flow_back_button();
}
static void household_touch(int tx, int ty) {
    if (hit(8,168,102,24,tx,ty)) { pet_open(); return; }
    if(hit(DS_BACK_X,DS_BACK_Y,DS_BACK_W,DS_BACK_H,tx,ty)){popup=0;return;}
    int k=ds_row_hit(tx,ty,20,nsim);if(k>=0){household_sel=k;household_choose();}
}
static const char *const HELP_TITLE[DS_HELP_PAGES]={"Everyday life","People and activities","Time and saving","Starting a career","Dogs and the jukebox"};
static const char *const HELP_TEXT[DS_HELP_PAGES][4]={
 {"Tap ground to walk or turn. Tap your walking Bore to stop. Tap objects for actions.",
  "Actions: pad selects, A chooses, B goes back. Touch a named action to do it.",
  "Start opens Menu. Furnish: L/R categories, Left/Right pages. A chooses; A again places.",
  "Cam lets you drag the view. L/R turn; X/Y zoom. Done returns to walking."},
 {"People > Household lets you choose a Bore. Babies can be inspected, but not controlled.",
  "People has Needs, Life goals, Traits and Lifetime wish. Read them on the upper screen.",
  "Activities has Career, Contacts, Games and Jukebox. Visit town lots for other activities.",
  "Map: A visits a place. B/Start returns. In Buy, B cancels placing before leaving."},
 {"Settings > Time changes day length, need decay and game speed. Times assume 1x speed.",
  "Pause in menus lets you read and choose without the life running ahead.",
  "Game > Save keeps progress. Save and title leaves only after saving succeeds.",
  "Continue resumes your saved lot. Keep the same save file when updating the ROM."},
 {"Open Activities > Career. Teens and adults can pick a job. The list shows starting pay.",
  "Start one shift each weekday from 6 am to 3:59 pm. Real time keeps the DS clock.",
  "Check the pay before working. Eat, rest and have fun to avoid half pay for low mood.",
  "Good shifts earn promotions. Quitting loses your rank. Choose Keep to stay."},
 {"Home > Adoption Center has six dogs. Or use Y in Create a Bore to add one.",
  "Press Y in Household to adopt or care for a dog. Food costs $5 when hungry.",
  "In Activities > Jukebox, press A to play a song. L/R turns pages without skipping.",
  "Select switches lists. Left/Right skips a track. X returns to automatic music."}
};
static void help_draw(void) {
    help_page=ds_help_page(help_page,0);backdrop();
    text_box(8,3,240,18,FS_HEAD,TXT,AL_L,HELP_TITLE[help_page]);
    for(int i=0;i<4;i++)ui_wrap(12,29+i*33,232,10,3,FS_BODY,TXT,HELP_TEXT[help_page][i]);
    chip(8,168,48,24,"Prev",0);chip(60,168,48,24,"Next",0);flow_back_button();
    char b[12];snprintf(b,sizeof b,"%d / %d",help_page+1,DS_HELP_PAGES);text_box(114,168,64,24,FS_BODY,TXT,AL_C,b);
}
static void help_touch(int tx,int ty) {
    if(hit(DS_BACK_X,DS_BACK_Y,DS_BACK_W,DS_BACK_H,tx,ty))popup=0;
    else if(hit(8,168,48,24,tx,ty))help_page=ds_help_page(help_page,-1);
    else if(hit(60,168,48,24,tx,ty))help_page=ds_help_page(help_page,1);
}
static int interaction_count(void) {
    if(popup==1){if(popup_i<0||popup_i>=nobj){popup=0;say("That item is no longer here");return 0;}return CLAMP(popup_n,0,8);}
    if(popup==2||popup==3){int n=soc_list(popup==2?popup_i:-2-popup_i);if(!n){popup=0;say("That person is not available");}return n;}
    return 0;
}
static void interaction_clamp(void) {
    int n=interaction_count();action_sel=n?CLAMP(action_sel,0,n-1):0;soc_page=action_sel/5;
}
static void interaction_choose(int k) {
    int n=interaction_count();if(k<0||k>=n)return;
    action_sel=k;
    if(popup==1)popup_pick(k);
    else {int target=popup==2?popup_i:-2-popup_i;start_soc(ctl,target,soc_pick[k]);popup=0;}
}
static void interaction_page(int dir) {
    int n=interaction_count();if(!n)return;int pages=(n+4)/5;
    action_sel=((action_sel/5+dir+pages)%pages)*5;interaction_clamp();
}
static void interaction_touch(int tx,int ty) {
    interaction_clamp();if(!popup)return;
    if(hit(DS_BACK_X,DS_BACK_Y,DS_BACK_W,DS_BACK_H,tx,ty)){popup=0;return;}
    if(hit(8,168,48,24,tx,ty)){interaction_page(-1);return;}
    if(hit(60,168,48,24,tx,ty)){interaction_page(1);return;}
    int row=ds_row_hit(tx,ty,38,5),base=action_sel/5*5;
    if(row>=0)interaction_choose(base+row);
}
static void interaction_draw(void) {
    interaction_clamp();if(!popup)return;backdrop();char name[48];
    if(popup==1)snprintf(name,sizeof name,"%s",IT_OF(&objs[popup_i])->name);
    else if(popup==2)snprintf(name,sizeof name,"%s",sname[popup_i]);
    else cit_name(&cits[popup_i],name);
    text_fit(8,5,FS_HEAD,240,TXT,name);
    if(popup==1)text_fit(8,23,FS_SMALL,240,C15(25,28,31),"Choose an action");
    else if(popup==2){
        char context[64]; const Sim *m=&sims[popup_i];
        snprintf(context,sizeof context,"%s %d | %s",STGN[stage_of(m->age)],m->age,relname(m->rel));
        text_fit(8,23,FS_SMALL,240,C15(25,28,31),context);
    }else{
        const Cit *c=&cits[popup_i]; char context[64],first[16],last[16];
        snprintf(context,sizeof context,"%s | %s",STGN[CLAMP(c->stage,0,5)],relname(crel_peek(c->id)));
        text_fit(8,19,FS_SMALL,240,C15(25,28,31),context);
        const char *space=strchr(name,' '); int len=space?(int)(space-name):(int)strlen(name);
        snprintf(first,sizeof first,"%.*s",MIN(len,15),name); snprintf(last,sizeof last,"%s",space?space+1:"");
        TrPers personality;
        if(c->ps)trf_pers_from_seed(c->ps,c->stage,&personality);
        else trf_pers_from_name(first,last,c->stage,&personality);
        int strongest=0;for(int q=1;q<5;q++)if(personality.bar[q]>personality.bar[strongest])strongest=q;
        const PopB *home=town_resident&&!town_legacy?ds_home_of(popb,pop_nb,c->id):0;
        if(home)snprintf(context,sizeof context,"%s | %s | Home %u,%u",TRG_SIGN[personality.sign%12],TRG_BAR[strongest],(unsigned)home->bx,(unsigned)home->by);
        else snprintf(context,sizeof context,"%s | Most %s | No traits yet",TRG_SIGN[personality.sign%12],TRG_BAR[strongest]);
        text_fit(8,29,FS_SMALL,240,C15(31,24,10),context);
    }
    int n=interaction_count(),base=action_sel/5*5;
    for(int i=0;i<5&&base+i<n;i++)flow_row(38+i*24,popup==1?popup_lab[base+i]:SOCN[soc_pick[base+i]],base+i==action_sel);
    text_fit(8,159,FS_SMALL,240,TXT,"Pad: select  A: do  B/Start: back");
    chip(8,168,48,24,"Prev",0);chip(60,168,48,24,"Next",0);flow_back_button();
    snprintf(name,sizeof name,"%d / %d",base/5+1,(n+4)/5);text_box(114,168,64,24,FS_BODY,TXT,AL_C,name);
}

static int live_modal_open(void) {
    return menu_open || popup || jobui || juke || travel_ui || craft_ui || farm_ui || mg_ui || opt_on;
}
static void draw_hud_i(void) {
    scr=offbuf;
    if(mg_ui){mg_bottom();return;}
    if(menu_open){live_menu_draw();if(msg_t>0)toast(128,8,msg);return;}
    if(jobui){job_draw();return;}
    if(juke){juke_draw();return;}
    if(popup==9){pet_center_draw();return;}
    if(popup==10){days_draw();return;}
    if(popup==4){pet_draw();return;}
    if(popup==7){household_draw();return;}
    if(popup==8){help_draw();return;}
    if(popup>=1&&popup<=3){interaction_draw();return;}
    if(popup==6){contacts_draw();return;}
    if(travel_ui){travel_draw();return;}if(craft_ui){craft_draw();return;}if(farm_ui){farm_draw();return;}
    rect(2, 2, 26, 26, PANB); rect(3, 3, 24, 24, C15(14, 22, 28)); rect(8, 12, 14, 10, C15(26, 14, 10)); rect(6, 8, 18, 5, C15(24, 6, 6)); rect(13, 16, 4, 6, C15(8, 8, 10));   // MAP: a little house
    for (int i = 0; i < nsim; i++) { int x = 132 + i * 21; rect(x, 2, 20, 27, i == ctl ? C15(31, 31, 12) : PANB); rect(x + 1, 3, 18, 25, C15(14, 22, 28)); face(x + 2, 4, 16, &sims[i]); rect(x + 1, 24, 18, 4, C15(2, 6, 14)); int feeling = mood(&sims[i]); rect(x + 1, 24, 18 * feeling / 100, 4, need_col(feeling)); }   // the household
    rect(0, 158, 34, 34, PANB); face(2, 160, 30, &sims[ctl]);
    rect(36, 168, 24, 22, PANB); rect(37, 169, 22, 20, PAN); text_box(37, 169, 22, 20, FS_HEAD, TXT, AL_C, speed == 1 ? ">" : speed == 2 ? ">>" : ">>>");
    rect(62, 168, 30, 22, PANB); rect(63, 169, 28, 20, cam_on ? C15(8, 26, 8) : PAN); text_box(63, 169, 28, 20, FS_BODY, TXT, AL_C, "Cam");
    if (cam_on && !live_modal_open()) { const char *cb[6] = { cam_pan ? "Pan" : "Turn", "In", "Out", cam_free ? "Free" : "Follow", "Reset", "Done" }; for (int k = 0; k < 6; k++) { rect(216, 36 + k * 22, 38, 20, PANB); rect(217, 37 + k * 22, 36, 18, k == 0 && cam_pan ? C15(8, 26, 8) : PANH); text_box(217, 37 + k * 22, 36, 18, FS_BODY, TXT, AL_C, cb[k]); } text_box(30, 34, 180, 14, FS_BODY, TXT, AL_C, "Drag to look round"); }
    chip(104,168,48,24,"Menu",0);
    if(!popup&&!menu_open&&!on_board&&sims[ctl].act==OUT_DS_ACTION&&sims[ctl].act_left>0){const Outing *o=outing_get(sims[ctl].act_amt);if(o){int progress=outing_progress(sims[ctl].act_amt,sims[ctl].act_left);rect(36,30,184,18,PANB);text_box(38,31,180,12,FS_SMALL,TXT,AL_C,o->title);rect(40,44,176,3,PAN);rect(40,44,176*MAX(0,progress)/100,3,C15(9,27,12));}}
    if (on_board) { rect(196, 168, 58, 22, PANB); rect(197, 169, 56, 20, C15(24, 8, 8)); text_box(197, 169, 56, 20, FS_BODY, TXT, AL_C, "Get Off"); }   // (D44)
    if (popup == 5) {   // (D36) at the top of a flight
        rect(36, 100, 184, 56, PANB); rect(37, 101, 182, 54, PAN); text_box(38, 101, 180, 22, FS_HEAD, TXT, AL_L, "Stairs");
        rect(42, 126, 116, 24, C15(8, 20, 8)); text_box(42, 126, 116, 24, FS_BODY, TXT, AL_C, "Go Down"); rect(162, 126, 52, 24, C15(24, 8, 8)); text_box(162, 126, 52, 24, FS_BODY, TXT, AL_C, "Cancel");
    }
    if(msg_t>0&&!jobui&&!juke&&!travel_ui&&!craft_ui&&!farm_ui)toast(128,40,msg);
}
static void ob_zero(u16 *p, u32 n) { DC_InvalidateRange(p, n); dmaFillWords(0, p, n); }   // (D70) clear by DMA: about three times quicker than the CPU, which is slow on main memory
static u32 hud_prev, hud_show_m = 0xFFF; static int ui_heavy;   // ui_heavy: this pass drew a screen of 2D: the 3D frame waits for the next pass, so the pass still fits in a frame (D70)
static void draw_hud(void) {   // (D70) clears and copies only the bands of rows the HUD uses (now and last time): the HUD is mostly empty, and a whole screen cost more than a frame
    int full = mg_ui || ob_owner != 1; scr = offbuf;
    u32 clr = full ? 0xFFFu : hud_prev;
    DBGT(2, for (int b = 0; b < 12; b++) if (clr >> b & 1) { int n = b; while (n < 12 && (clr >> n & 1)) n++; ob_zero(offbuf + b * 16 * 256, (u32)(n - b) * 16 * 256 * 2); b = n; });
    dr_mask = 0; DBGT(3, draw_hud_i());
    hud_show_m = full ? 0xFFFu : (hud_prev | dr_mask); hud_prev = mg_ui ? 0xFFFu : dr_mask; if (mg_ui) hud_show_m = 0xFFFu;
}
static void hud_show(void) { off_show_bands(hud, hud_show_m); ob_owner = 1; }
// ---- picking: a stylus tap on the 3D lot -> the cell under it (the view is a camera we know, so we undo it) ----
static int pick_cell_h(int sx, int sy, int hgt, int *cx, int *cy) {   // the cell where the stylus ray meets the plane hgt world units above the ground
    float c = cosLerp(live_yaw) / 4096.0f, s = sinLerp(live_yaw) / 4096.0f, cp = cosLerp(pitch) / 4096.0f, sp = sinLerp(pitch) / 4096.0f;
    float nx = (sx - 128) / 128.0f, ny = (96 - sy) / 96.0f, dx = nx * 0.3640f * 1.3333f, dy = ny * 0.3640f, dz = -1.0f;
    float ox = 0, oy = 0, oz = (float)cam_deff;
    float ay = dy * cp + dz * sp, az = -dy * sp + dz * cp, by = oy * cp + oz * sp, bz = -oy * sp + oz * cp;
    float ddx = dx * c - az * s, ddz = dx * s + az * c, oox = ox * c - bz * s + camx, ooz = ox * s + bz * c + camz;
    int plane=hgt+cam_y*(ds_relief_active()!=0);
    for(int k=0;k<(ds_relief_active()?3:1);k++){
        float t;
        if (!ds_touch_plane_hit(by, ay, (float)(plane - cam_y), &t)) return 0;
        float hx = oox + t * ddx, hz = ooz + t * ddz;
        *cx = (int)((hx / T + GN) / 2.0f + 200) - 200; *cy = (int)((hz / T + GN) / 2.0f + 200) - 200;
        plane=hgt+ds_relief_grade(*cx,*cy);
    }
    return 1;
}

static int pick_cell(int sx, int sy, int *cx, int *cy) { return pick_cell_h(sx, sy, 0, cx, cy); }
static int obj_height(int o) {   // how tall an item stands, in world units: the top of its own boxes (worked out once per item)
    static s16 hg[NITEM]; int id = OBJ_ID(&objs[o]); if (id >= NITEM) return 0;
    if (!hg[id]) { pv_cap = 1; npv = 0; obj3d(0, 0, &ITEMS[id], 0, 0); pv_cap = 0; int m = 1; for (int k = 0; k < npv; k++) if (pv[k].h1 > m) m = pv[k].h1; hg[id] = (s16)(m * 82 / 10 + 1); }
    return hg[id];
}
static int pick_obj(int sx, int sy) {   // (D35) the item under the stylus, nearest first: each item's box is projected with the 3D view's own camera (a tall or thin thing is caught by its top too)
    float c = cosLerp(live_yaw) / 4096.0f, s = sinLerp(live_yaw) / 4096.0f, cp = cosLerp(pitch) / 4096.0f, sp = sinLerp(pitch) / 4096.0f, best = 1e30f; int bi = -1;
    for (int i = 0; i < nobj; i++) { if (OBJ_LV(&objs[i]) != LV) continue; int w, h; obj_fp(&objs[i], &w, &h); float fy = 40.0f + (float)(LV * WHF - cam_y), x0 = (float)tl(objs[i].x * 2), x1 = (float)tl((objs[i].x + w) * 2), z0 = (float)tl(objs[i].y * 2), z1 = (float)tl((objs[i].y + h) * 2), y1 = fy + (float)obj_height(i);
        float u0 = 1e9f, u1 = -1e9f, v0 = 1e9f, v1 = -1e9f, zc = 0; int ok = 1;
        for (int k = 0; k < 8; k++) { float X = ((k & 1) ? x1 : x0) - camx, Y = (k & 2) ? y1 : fy, Z = ((k & 4) ? z1 : z0) - camz;
            float xa = X * c + Z * s, za = -X * s + Z * c, yb = Y * cp - za * sp, zb = Y * sp + za * cp - (float)cam_deff;
            if (zb > -100.0f) { ok = 0; break; } float u = 128.0f + xa / -zb / (0.3640f * 1.3333f) * 128.0f, v = 96.0f - yb / -zb / 0.3640f * 96.0f;
            if (u < u0) u0 = u; if (u > u1) u1 = u; if (v < v0) v0 = v; if (v > v1) v1 = v; zc += zb; }
        if (!ok || sx < u0 - 2 || sx > u1 + 2 || sy < v0 - 2 || sy > v1 + 2) continue;
        if (-zc < best) { best = -zc; bi = i; } }
    return bi;
}
// ---- interactions: what each life stage may do with whom (and how often) ----
static int cl100(int v) { return v < 0 ? 0 : v > 100 ? 100 : v; }
static void new_sim(int age, u8 skin, u8 hair, u8 hcol, u8 shirt, const char *nm, int x, int y) {
    if (nsim >= SIM_MAX) return; Sim *m = &sims[nsim]; memset(m, 0, sizeof *m); m->x = m->tx = m->wx = x; m->y = m->ty = m->wy = y; m->act = -1; m->soc = -1; m->age = age; m->skin = skin; m->hair = hair; m->hcol = hcol; m->shirt = shirt; m->fc = (u8)(nsim % 6);
    memset(&life[nsim], 0, sizeof(Life)); memset(&csx[nsim], 0, sizeof(Cx)); slv[nsim] = (u8)LV; for (int n = 0; n < 6; n++) m->need[n] = 70; for (int q = 0; q < PMN; q++) m->pm[q] = 50; strncpy(sname[nsim], nm, 19); sname[nsim][19] = 0; psd[nsim] = 0; nsim++; ui_ver++; trg_newsim(nsim - 1);
}
// Contacts survive street slot changes. Legacy worlds recorded raw IDs.
static int cit_mutual(const Cit *c){
    unsigned who=c->ps?c->ps:c->id;
    int best=0,strongest=0;
    for(int i=0;i<DS_CONTACT_CAP;i++){
        const CRel *other=&crt[i];
        if(!other->id||!other->rel||other->taken||other->id==c->id)continue;
        unsigned key=c->ps?persona_town_seed((u32)seed,other->id):other->id;
        int strength=bore_peer_bond(peer_meetings,who,key);
        if(strength>strongest||(strength==strongest&&other->id<best)){
            strongest=strength;best=other->id;
        }
    }
    return best;
}
// Each resident tracks their own milestones, including the listener.
// A town contact instead keeps its score in the shared address book.
static void social_progress(int i, int id, int before, int after, int town) {
    if (SREL[id] <= 0) return;
    life_ev(i, WN_CHAT, 0);
    trg_evi(i, EV_CHATS, 1);
    if (town) life_ev(i, WN_NEIGHBOR, 0);
    if (before < 3 && after >= 3) {
        life_ev(i, WN_FRIEND, 0);
        if (town) life_ev(i, WN_TOWNFRIEND, 0);
    }
}
static void household_social(int i, int id, int delta) {
    int before = sims[i].rel, r = before + delta;
    sims[i].rel = r < 0 ? 0 : r > 10 ? 10 : r;
    social_progress(i,id,before,sims[i].rel,0);
}
static int apply_soc(int ai, int tgt, int id) {
    if (ai < 0 || ai >= nsim || id < 0 || id >= S_N || (tgt > -2 && (tgt < 0 || tgt >= nsim || tgt == ai))) return 0;
    Sim *a = &sims[ai]; int cit = tgt <= -2, sb, rel; Sim *o = 0; CRel *cr = 0; Cit *ct = 0;
    int game_result = -1, first_chat = 0;
    if ((id == S_INVITE || id == S_BABY) && nsim >= SIM_MAX) { if (ai == ctl) say("Household is full"); return 0; }
    if (id == S_BABY && pop_per + pop_born >= DS_POP_MAX) { if (ai == ctl) say("City is full (2000)"); return 0; }
    if (id == S_SHARE || id == S_HELP || id == S_STORY || id == S_GAME) { int ck = social_activity_check(id == S_SHARE ? SA_SHARE : id == S_HELP ? SA_HELP : id == S_GAME ? SA_GAME : SA_STORY, funds, a->need[2]); if (ck != SA_OK) { if (ai == ctl) say(ck == SA_NO_MONEY ? "A shared snack costs $5" : id == S_GAME ? "Rest before playing" : "Rest before helping out"); return 0; } }
    if (cit) { int k = -2 - tgt; if (k < 0 || k >= CITN || !cit_vis(&cits[k])) return 0; ct = &cits[k]; if (!soc_ok(id, stage_of(a->age), ct->stage, crel_peek(ct->id), 1)) return 0; first_chat=ai==ctl&&id==S_CHAT&&!ds_contact_find(crt,ct->id);
        cr = crel(ct->id); if (!cr) { if (ai == ctl) say("Contact list is full"); return 0; } sb = ct->stage; rel = cr->rel; if ((cr->talks & DS_CONTACT_TALK_MASK) >= 4) { if (ai == ctl) say("Busy right now. Try later"); return 0; } cr->talks++; ct->stop = 100; }
    else { o = &sims[tgt]; sb = stage_of(o->age); rel = o->rel; if (!soc_ok(id, stage_of(a->age), sb, rel, 0)) return 0; if (id == S_GAME && social_activity_check(SA_GAME, 0, o->need[2]) != SA_OK) { if (ai == ctl) say("They need a rest first"); return 0; } if (ilim[ai][tgt] >= 6) { if (ai == ctl) say("Not feeling chatty today"); return 0; } ilim[ai][tgt]++; ilim[tgt][ai]++; }
    if (!soc_ok(id, stage_of(a->age), sb, rel, cit)) return 0;
    if (id == S_CHAT || id == S_JOKE || id == S_FLIRT || id == S_HUG) { int eh = id == S_CHAT ? E_CHAT_OK : id == S_JOKE ? E_JOKE_OK : id == S_FLIRT ? E_FLIRT_OK : E_HUG_OK, eb = id == S_JOKE || id == S_FLIRT ? 70 : 85;   // (D73) a talk can fall flat: the traits' chances
        if (!trf_works(&dtr[ai], eh, eb, trg_rnd())) { if (ai == ctl) say("Awkward... it did not land"); return 0; } }
    int mutual=first_chat?cit_mutual(ct):0;
    int d = trf_rel(&dtr[ai], SREL[id], id == S_FLIRT || id == S_KISS)+(mutual!=0); a->need[3] = cl100(a->need[3] + SSOC[id]); a->need[1] = cl100(a->need[1] + SFUN[id]);
    if (o && SREL[id] >= 0) { o->need[3] = cl100(o->need[3] + SSOC[id]); o->need[1] = cl100(o->need[1] + SFUN[id]); }
    if (id == S_SHARE) { funds -= SA_SNACK_PRICE; a->need[0] = cl100(a->need[0] + SA_SNACK_FOOD); if (o) o->need[0] = cl100(o->need[0] + SA_SNACK_FOOD); life_ev(ai, WN_SHARE, 0); }
    if (id == S_HELP) { a->need[2] -= SA_HELP_REST; life_ev(ai, WN_HELP, 0); }
    if (id == S_STORY) life_ev(ai, WN_STORYTIME, 0);
    if (id == S_GAME) {
        game_result = social_game_result(a->need[2], trg_rnd());
        int reward = social_game_fun(game_result);
        a->need[2] -= SA_GAME_REST; a->need[1] = cl100(a->need[1] + reward);
        if (o) { o->need[2] -= SA_GAME_REST; o->need[1] = cl100(o->need[1] + reward); }
        life_ev(ai, WN_FUN, 0);
    }
    if (id == S_FEED) o->need[0] = cl100(o->need[0] + 60); if (id == S_TUCK) o->need[2] = cl100(o->need[2] + 60);
    if (id == S_KISS && o && !fpt[ai] && !fpt[tgt] && ai != tgt && trf_works(&dtr[ai], E_ENGAGE, 75, trg_rnd())) { int fa = fam_id(ai), fo = fam_id(tgt); fpt[ai] = (u8)fo; fpt[tgt] = (u8)fa; if (ai == ctl) say("Ooh, a new partner!"); }   // (D62) a kiss makes a pair (the family tree shows them)
    if (id == S_BABY) {
        int bx2 = a->x + 16, by2 = a->y; for (int k = 0; k < nobj; k++) if (objs[k].c == 5 && objs[k].i == 0) { bx2 = objs[k].x * 16; by2 = objs[k].y * 16; break; }
        static const char *const BN[8] = { "Bo", "Remy", "Pip", "Juno", "Tate", "Wren", "Otis", "Fern" }; char nm[20]; sprintf(nm, "%s %s", BN[(minutes / 7 + nsim) % 8], strrchr(sname[ai], ' ') ? strrchr(sname[ai], ' ') + 1 : "B");
        new_sim(0, (minutes & 1) ? a->skin : o->skin, (u8)((minutes + nsim) % 12), (minutes & 2) ? a->hcol : o->hcol, (u8)(minutes % 6), nm, bx2, by2); pop_born++; st_born++; { int bi = nsim - 1, fa = fam_id(ai), fo = fam_id(tgt); fam_id(bi); psd[bi] = persona_mix(trg_seed_of(ai), trg_seed_of(tgt) + (u32)minutes * 2u + 1u) | 1u; fpar[bi][0] = (u8)fa; fpar[bi][1] = (u8)fo; if (!fpt[ai] && !fpt[tgt]) { fpt[ai] = (u8)fo; fpt[tgt] = (u8)fa; } } life_ev(ai, WN_BABY, 0); if (ai == ctl) say("It is a baby! Congrats!"); }
    if (id == S_INVITE) { char nm[20]; cit_name(ct, nm);
        new_sim(sb == 3 ? 15 : sb == 4 ? 28 : 65, ct->skin, (u8)((ct->id >> 3) % NHAIRD), ct->hair, ct->shirt, nm, a->x, a->y); psd[nsim - 1] = ct->ps; cr->taken = 1; ct->on = 0; if (ai == ctl) say("Moved in! Say hello"); return 1; }
    if (cit) {
        int r = cr->rel + d;
        cr->rel = (u8)(r < 0 ? 0 : r > 10 ? 10 : r);
        social_progress(ai,id,rel,cr->rel,1);
    } else {
        household_social(ai,id,d);
        household_social(tgt,id,d);
    }
    if (ai == ctl) { if (id == S_JOKE) trg_ev(EV_JOKES, 1); if (id == S_HUG) trg_ev(EV_HUGS, 1); if (id == S_FLIRT || id == S_KISS) trg_ev(EV_FLIRTS, 1); if (id == S_FEED || id == S_TUCK || id == S_TEACH) trg_ev(EV_CARES, 1); if (id == S_ADVICE || id == S_HUG || id == S_FEED || id == S_TUCK || id == S_HELP || id == S_SHARE) trg_ev(EV_KIND, 1); }
    if(mutual){
        static char intro[32];
        snprintf(intro,sizeof intro,"You know %s %s too?",FNAMES[mutual%12],LNAMES[(mutual/12)%8]);
        say(intro);
    }
    else if (ai == ctl && ct && (id == S_DAY || id == S_CHAT)) say(cit_context_reply(ct,rel,id==S_DAY));
    else if (ai == ctl && id == S_SHARE) say("Thanks for sharing!");
    else if (ai == ctl && id == S_HELP) say("You made their day easier.");
    else if (ai == ctl && id == S_STORY) say("Tell me another one!");
    else if (ai == ctl && id == S_GAME) say(game_result == SA_GAME_WIN ? "You won this round!" : game_result == SA_GAME_DRAW ? "It is a tie!" : "They won this round!");
    else if (ai == ctl && id != S_BABY) say(SOCN[id]);
    return 1;
}
/* The destination is a reachable CELL, not the exact fractional location
 * of a moving person. Validate citizen IDs, world bounds and storeys before
 * dereferencing; a later update can safely cancel if someone disappears. */
static int social_goal(int ai, int tgt, int *tx, int *ty) {
    int px, py;
    if (ai < 0 || ai >= nsim) return 0;
    if (tgt <= -2) {
        int k = -2 - tgt;
        if (k < 0 || k >= CITN || !cit_vis(&cits[k]) || slv[ai] != 0) return 0;
        px = cits[k].x; py = cits[k].y;
    } else {
        if (tgt < 0 || tgt >= nsim || tgt == ai || slv[tgt] != slv[ai]) return 0;
        px = sims[tgt].x; py = sims[tgt].y;
    }
    int cx = fdiv(px + 8, 16), cy = fdiv(py + 8, 16);
    if (cx < -SLC || cy < -SLC || cx >= SLC * 2 || cy >= SLC * 2) return 0;
    *tx = cx * 16; *ty = cy * 16;
    return 1;
}
static void start_soc(int ai, int tgt, int id) {
    int tx, ty;
    if (!social_goal(ai, tgt, &tx, &ty)) {
        if (ai == ctl) say("That person isn't here");
        return;
    }
    Sim *m = &sims[ai]; m->tx = tx; m->ty = ty; m->act = 3 + 100;
    m->tgt = tgt; m->soc = id; m->act_amt = 0;
    m->face = 120; m->act_left = 0; m->act_obj = -1;
}
static void sim_die(int k) {
    if (k < 0 || k >= nsim || nsim <= 1) return;
    st_died++;   // an elder passes away: a statue marks the spot and the household closes up
    Sim *m = &sims[k]; int cx = fdiv(m->x + 8, 16), cy = fdiv(m->y + 8, 16); static char bf[40]; sprintf(bf, "%s passed away", sname[k]); say(bf); ghost_add(m);
    if (cx >= 0 && cy >= 0 && cx < GN && cy < GN && nobj < 400) { objs[nobj].x = (u8)cx; objs[nobj].y = (u8)cy; objs[nobj].c = (u8)((PS1ID[0x83] - 1) >> 2); objs[nobj].i = (u8)((PS1ID[0x83] - 1) & 3); objs[nobj].rot = (u8)(slv[k] << 2); nobj++; occ_ok = 0; }
    for (int i = k; i < nsim - 1; i++) { sims[i] = sims[i + 1]; life[i] = life[i + 1]; slv[i] = slv[i + 1]; memcpy(sname[i], sname[i + 1], 20); fid[i] = fid[i + 1]; psd[i] = psd[i + 1]; fpar[i][0] = fpar[i + 1][0]; fpar[i][1] = fpar[i + 1][1]; fpt[i] = fpt[i + 1]; csx[i] = csx[i + 1]; dtr[i] = dtr[i + 1]; } memset(&csx[nsim - 1], 0, sizeof(Cx)); memset(&dtr[nsim - 1], 0, sizeof dtr[0]); nsim--; trg_died(k);
    /* Remove the deceased from all queued conversations before the
     * compacted household array can make the old target index refer
     * to somebody else. Already-completed conversations can finish
     * their duration without looking up an obsolete target. */
    for (int i = 0; i < nsim; i++) {
        Sim *a = &sims[i];
        if (a->act < 100 || a->act_left > 0) continue;
        int next = ds_social_target_after_remove(a->tgt, k, nsim + 1);
        if (next == -1 && a->tgt >= 0) {
            a->act = -1; a->act_left = 0; a->tgt = -1;
            a->tx = a->wx = a->x; a->ty = a->wy = a->y;
        } else a->tgt = next;
    }
    psd[nsim] = 0; fid[nsim] = fpt[nsim] = fpar[nsim][0] = fpar[nsim][1] = 0; life_ver++;
    if (ctl == k) ctl = 0; else if (ctl > k) ctl--; if (stage_of(sims[ctl].age) == 0) for (int i = 0; i < nsim; i++) if (stage_of(sims[i].age) > 0) { ctl = i; break; }
    cur_sim = ctl; memset(ilim, 0, sizeof ilim); ui_ver++; }

// ---- saving: independent worlds, each with its own A/B journal when space permits.
// World 1 keeps both legacy offsets on a 64 KiB EEPROM.
enum { DS_WORLDS = 3, DS_WORLD_EEPROM = 10880 };
static int SAV_STRIDE = 4096, sav_worlds = 1, sav_active;
static u32 sav_order;
#define SAV_MAGIC 0x53325242u   // "BR2S"
typedef struct { u32 magic, seq, crc, clen, rawlen; } SavHdr;
typedef struct { int seed, minutes, funds, nsim, ctl, cur_sim, cur_set, lot_bx, lot_by; u8 opt[40]; int nlots, days, born, died; } SavCore;
typedef struct { s16 bx, by, pcx, pcy, dcx, dcy; u16 nobj; } SavLot;
#define SAV_MAX 65536
static u8 sav_sh[2][SAV_MAX], sav_raw[LSV_N * 4300 + 4096], sav_buf[SAV_MAX]; static int sav_type = -2, sav_have = -1, sav_seq;
static u32 crc32b(const u8 *p, int n) { u32 c = 0xFFFFFFFFu; while (n--) { c ^= *p++; for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1))); } return ~c; }
static int rle(const u8 *p, int n, u8 *o, int mx) { int w = 0; for (int i = 0; i < n;) { if (w + 2 > mx) return -1; if (p[i]) { o[w++] = p[i++]; } else { int r = 0; while (i < n && !p[i] && r < 255) { i++; r++; } o[w++] = 0; o[w++] = (u8)r; } } return w; }
static int unrle(const u8 *p, int n, u8 *o, int mx) { int w = 0; for (int i = 0; i < n;) { if (p[i]) { if (w >= mx) return -1; o[w++] = p[i++]; } else { if (i + 1 >= n) return -1; int r = p[i + 1]; if (w + r > mx) return -1; while (r--) o[w++] = 0; i += 2; } } return w; }
static int sav_ok(void) { if (sav_type == -2) { sysSetCardOwner(true); int t = cardEepromGetType(); sav_type = (t == 2 || t == 3) ? t : -1; } return sav_type > 0; }
static int sav_copies(void) { return sav_type == 3 && sav_worlds == 1 ? 1 : 2; }
static int sav_bytes(int k) {
    if (sav_worlds > 1) return sav_type == 3 ? SAV_MAX : DS_WORLD_EEPROM;
    return k == 0 ? 2 * SAV_STRIDE : SAV_STRIDE;
}
static u32 sav_addr(int k) {
    if (sav_worlds > 1 && sav_type == 3) return (u32)(k * DS_WORLDS + sav_active) * SAV_MAX;
    return (u32)(k * SAV_STRIDE + sav_active * DS_WORLD_EEPROM);
}
static int sav_valid(int k) { SavHdr h; memcpy(&h, sav_sh[k], sizeof h); return h.magic == SAV_MAGIC && h.clen > 0 && h.clen <= (u32)sav_bytes(k) - sizeof h && h.rawlen <= sizeof sav_raw && crc32b(sav_sh[k] + sizeof h, h.clen) == h.crc; }
static void sav_read_journal(void) {
    sav_have = -1; sav_seq = 0;
    for (int k = 0; k < sav_copies(); k++) {
        cardReadEeprom(sav_addr(k), sav_sh[k], (u32)sav_bytes(k), sav_type);
        if (!sav_valid(k)) continue;
        SavHdr h; memcpy(&h, sav_sh[k], sizeof h);
        if (sav_have < 0 || (int)(h.seq - (u32)sav_seq) > 0) { sav_have = k; sav_seq = (int)h.seq; }
    }
}
static void sav_size(void) {
    static int done;
    if (done) return;
    done = 1;
    if (sav_type == 3) {
        SAV_STRIDE = 32768;
        if (cardEepromGetSize() >= 6 * SAV_MAX) sav_worlds = DS_WORLDS;
        return;
    }
    // An 8 KiB EEPROM mirrors every 8 KiB. Probe the header only when both
    // addresses agree and neither is the start of a valid journal entry.
    SavHdr first, mirror;
    cardReadEeprom(0, (u8 *)&first, sizeof first, sav_type);
    cardReadEeprom(32768, (u8 *)&mirror, sizeof mirror, sav_type);
    if (!memcmp(&first, &mirror, sizeof first)) {
        if (first.magic == SAV_MAGIC) return;
        u8 first_byte = (u8)first.magic, marker = first_byte ^ 0x5A, r;
        cardWriteEeprom(32768, &marker, 1, sav_type);
        cardReadEeprom(0, &r, 1, sav_type);
        cardWriteEeprom(32768, &first_byte, 1, sav_type);
        if (r != first_byte) return;
    }
    SAV_STRIDE = 32768;
    sav_read_journal();
    // Also recognize a former 8 KiB save expanded by an emulator. Its B copy
    // lives at 4096. Move it to the new B location before using the other slots.
    SavHdr small;
    cardReadEeprom(4096, sav_buf, 4096, sav_type);
    memcpy(&small, sav_buf, sizeof small);
    if (small.magic == SAV_MAGIC && small.clen && small.clen <= 4096 - sizeof small &&
        small.rawlen <= sizeof sav_raw && crc32b(sav_buf + sizeof small, small.clen) == small.crc &&
        (sav_have < 0 || (int)(small.seq - (u32)sav_seq) > 0)) {
        int n = (int)sizeof small + small.clen;
        for (int o = (int)sizeof small; o < n;) {
            int len = 64 - (o & 63); if (len > n - o) len = n - o;
            cardWriteEeprom(32768 + (u32)o, sav_buf + o, (u32)len, sav_type); o += len;
        }
        cardWriteEeprom(32768, sav_buf, sizeof small, sav_type);
        cardReadEeprom(32768, sav_sh[1], (u32)n, sav_type);
        if (memcmp(sav_sh[1], sav_buf, (size_t)n)) { SAV_STRIDE = 4096; return; }
        sav_have = 1; sav_seq = (int)small.seq;
    }
    if (sav_have >= 0) {
        SavHdr h; memcpy(&h, sav_sh[sav_have], sizeof h);
        if (h.clen > DS_WORLD_EEPROM - sizeof h) return; // keep a large legacy world at full size
    }
    sav_worlds = DS_WORLDS;
}
static void sav_probe(void) {
    sav_have = -1; sav_seq = 0;
    if (!sav_ok()) return;
    sav_size(); sav_read_journal();
}
typedef struct { Life life[SIM_MAX]; Ghost gh[GH_MAX]; u8 ngh, dog, hun, pad; } LifeSave;
typedef struct { u8 b[28]; u16 w[10]; u16 sk[SIM_MAX]; } FarmSave;   // (D38) the farm: 'FM' block
static void fm_pack(FarmSave *f) { memset(f, 0, sizeof *f); memcpy(f->b, fm_n, 4); memcpy(f->b + 4, fm_g, 4); memcpy(f->b + 8, fm_dry, 4);
    u8 v[15] = { fm_wet, fm_hens, fm_cows, fm_fed, fm_fert, fm_fz, fm_pest, fm_up, fm_wc, fm_ordk, fm_ordq, fm_ordt, fm_fair, fm_cdone, fm_cday }; memcpy(f->b + 12, v, 15);
    u16 w[10] = { fm_stock[0], fm_stock[1], fm_stock[2], fm_stock[3], fm_egg, fm_milk, fm_pe, fm_pm, fm_built, fm_last }; memcpy(f->w, w, sizeof w); memcpy(f->sk, fsk, sizeof fsk); }
static void fm_unpack(const FarmSave *f) { memcpy(fm_n, f->b, 4); memcpy(fm_g, f->b + 4, 4); memcpy(fm_dry, f->b + 8, 4); const u8 *v = f->b + 12;
    fm_wet = v[0]; fm_hens = v[1] > 6 ? 6 : v[1]; fm_cows = v[2] > 3 ? 3 : v[2]; fm_fed = v[3]; fm_fert = v[4]; fm_fz = v[5]; fm_pest = v[6]; fm_up = v[7]; fm_wc = v[8]; fm_ordk = v[9] % 6; fm_ordq = v[10]; fm_ordt = v[11]; fm_fair = v[12]; fm_cdone = v[13]; fm_cday = v[14];
    for (int k = 0; k < 4; k++) { if (fm_n[k] > 8) fm_n[k] = 8; fm_stock[k] = f->w[k]; } fm_egg = f->w[4]; fm_milk = f->w[5]; fm_pe = f->w[6]; fm_pm = f->w[7]; fm_built = f->w[8]; fm_last = f->w[9]; memcpy(fsk, f->sk, sizeof fsk); }
#define MGBUF_N 4096   // (D64) the mini-games' save blocks (the Boreagotchi's v48 extras need the room)
static int sav_pack(int big) {   // returns the packed size in sav_buf (header included), or 0 if even the basics do not fit
    if (lot_bx >= 0) lot_save();
    SavCore c; memset(&c, 0, sizeof c); c.opt[39] = 0x5E; c.opt[38] = bm_gen >= 7 ? bm_gen : 0;
    c.opt[37] = 0x4C; c.opt[36] = (u8)(life_goal_flags | ((town_resident&&!town_legacy)?0x80:0));
#ifdef DS_OLDSAVE
    c.opt[38] = 0; c.opt[36]&=0x7f;   // historical D78 fixture keeps its original citizen identities
#endif
 c.seed = seed;   // (D79: opt[38] 7: a world of the town plan (a d78 save has 0 there and keeps its old towns, bm_gen 3))   // (D75: opt[36..39] were never used: 0x5E says the townies are made from the world seed too)
     c.minutes = minutes; c.funds = funds; c.nsim = nsim; c.ctl = ctl; c.cur_sim = cur_sim; c.cur_set = cur_set; c.lot_bx = lot_bx; c.lot_by = lot_by; c.days = st_days; c.born = st_born; c.died = st_died;
    for (int i = 0; i < NOPT && i < OPT_OLD; i++) if (OPT[i].v) c.opt[i] = (u8)*OPT[i].v;
    int n = 0; u8 *r = sav_raw; memset(r, 0, sizeof sav_raw);
    #define PUT(p, l) do { memcpy(r + n, (p), (size_t)(l)); n += (l); } while (0)
    PUT(&c, (int)sizeof c); PUT(sname, (int)sizeof sname); PUT(sims, (int)sizeof sims); PUT(crt, (int)sizeof crt);
    static u8 mgbuf[MGBUF_N]; int mgsz = mg_pack(mgbuf);   // (D48: the mini-games' blocks, as big as they are)
    int pet_space=dog_have?PET_SAVE_BYTES+2:0;
    int capacity = sav_worlds > 1 ? sav_bytes(0) : big ? 2 * SAV_STRIDE : SAV_STRIDE;
    int budget = capacity - (int)sizeof(SavHdr) - (4 + nown * 4) - (4 + (int)sizeof(LifeSave)) - (4 + NOPT - OPT_OLD) - 8 - (4 + SIM_MAX) - 20 - (4 + (int)sizeof(FarmSave)) - mgsz - DS_PACING_SAVE_SIZE - pet_space, base = n, best = n, nl = 0, cl = rle(r, n, sav_buf + sizeof(SavHdr), budget); if (cl < 0) return 0;
    int order[LSV_N], no = 0; for (int i = 0; i < lsv_n; i++) if (lsv[i].bx == lot_bx && lsv[i].by == lot_by) order[no++] = i; for (int i = 0; i < lsv_n; i++) if (!(lsv[i].bx == lot_bx && lsv[i].by == lot_by)) order[no++] = i;
    for (int q = 0; q < no; q++) { const LotSave *L = &lsv[order[q]]; int m = n; SavLot h = { (s16)L->bx, (s16)L->by, (s16)L->pcx, (s16)L->pcy, (s16)L->dcx, (s16)L->dcy, (u16)(L->nobj | (L->roof << 12) | (L->up << 14)) };
        int nup = L->hasup ? L->up : 0; if (nup > UPN) nup = UPN; if (nup) h.nobj |= 0x800;   // (D36) its upper storeys follow
        if (m + (int)sizeof h + 533 + L->nobj * 5 + 1 + nup * 533 > (int)sizeof sav_raw) break;
        memcpy(r + m, &h, sizeof h); m += (int)sizeof h; memcpy(r + m, L->flr, sizeof L->flr); m += (int)sizeof L->flr; memcpy(r + m, L->hwl, sizeof L->hwl); m += (int)sizeof L->hwl; memcpy(r + m, L->vwl, sizeof L->vwl); m += (int)sizeof L->vwl; memcpy(r + m, L->objs, (size_t)L->nobj * 5); m += L->nobj * 5;
        if (nup) { r[m++] = (u8)nup; for (int u = 0; u < nup; u++) { memcpy(r + m, L->ufl[u], sizeof L->ufl[u]); m += (int)sizeof L->ufl[u]; memcpy(r + m, L->uhw[u], sizeof L->uhw[u]); m += (int)sizeof L->uhw[u]; memcpy(r + m, L->uvw[u], sizeof L->uvw[u]); m += (int)sizeof L->uvw[u]; } }
        ((SavCore *)r)->nlots = nl + 1; int t = rle(r, m, sav_buf + sizeof(SavHdr), budget); if (t < 0) { ((SavCore *)r)->nlots = nl; break; } n = m; nl++; best = m; cl = t; }
    #undef PUT
    (void)base; ((SavCore *)r)->nlots = nl;
    { u16 th[2] = { 0x504F, (u16)nown }; memcpy(r + best, th, 4); memcpy(r + best + 4, own, (size_t)nown * 4); best += 4 + nown * 4; }   // the lots you own, after the lots
    { LifeSave ls; memset(&ls, 0, sizeof ls); memcpy(ls.life, life, sizeof life); memcpy(ls.gh, gh, sizeof gh); ls.ngh = (u8)ngh; ls.dog = (u8)dog_have; ls.hun = (u8)dog.hun; u16 th[2] = { 0x4C46, (u16)sizeof ls }; memcpy(r + best, th, 4); memcpy(r + best + 4, &ls, sizeof ls); best += 4 + (int)sizeof ls; }   // wants, jobs, the dog, ghosts
    { u16 th[2] = { 0x584F, (u16)(NOPT - OPT_OLD) }; memcpy(r + best, th, 4); for (int i = OPT_OLD; i < NOPT; i++) r[best + 4 + i - OPT_OLD] = OPT[i].v ? (u8)*OPT[i].v : 0; best += 4 + NOPT - OPT_OLD; }   // the options added at D33
    { s16 th[4] = { 0x4D48, 4, (s16)home_bx, (s16)home_by }; memcpy(r + best, th, 8); best += 8; }   // the home you live in (D33)
    { u16 th[2] = { 0x4C53, SIM_MAX }; memcpy(r + best, th, 4); memcpy(r + best + 4, slv, SIM_MAX); best += 4 + SIM_MAX; }   // the storey each sim is on (D36)
    { s16 zs[10] = { 0x4E5A, 16, (s16)zone, (s16)isl_wood, (s16)isl_stone, (s16)isl_leaves, (s16)isl_food, (s16)isl_spear, (s16)isl_shells, (s16)isl_secrets }; memcpy(r + best, zs, 20); best += 20; }   // the zone and the island (D37)
    { u16 th[2] = { 0x4D46, (u16)sizeof(FarmSave) }; FarmSave f; fm_pack(&f); memcpy(r + best, th, 4); memcpy(r + best + 4, &f, sizeof f); best += 4 + (int)sizeof f; }   // the farm (D38)
    memcpy(r + best, mgbuf, (size_t)mgsz); best += mgsz;   // (D44 on) the mini-games: the board, the scores
    ds_pacing_normalize(&live_pacing, o_day);
    int pacing_size = ds_pacing_pack(&live_pacing, r + best, (int)sizeof sav_raw - best);
    if (!pacing_size) return 0; best += pacing_size;
    if(dog_have){
        DsPet profile=pet_current();
        int nbytes=pet_pack(&profile,r+best,(int)sizeof sav_raw-best);
        if(!nbytes)return 0;
        best+=nbytes;
    }
    cl = rle(r, best, sav_buf + sizeof(SavHdr), budget + 4 + nown * 4 + 4 + (int)sizeof(LifeSave) + 4 + NOPT - OPT_OLD + 8 + 4 + SIM_MAX + 20 + 4 + (int)sizeof(FarmSave) + mgsz + DS_PACING_SAVE_SIZE + pet_space); if (cl < 0) return 0;
    // Acquaintance history is optional on a nearly full cartridge. Try it
    // after the complete original payload: never sacrifice an edited lot,
    // minigame, household, or pet just to save a townie's memory.
    int peers=0;
    for(int i=0;i<BORE_PEER_SLOTS;i++)peers|=peer_meetings[i].stamp!=0;
    if(peers&&best+BORE_PEER_SAVE_BYTES<=(int)sizeof sav_raw){
        bore_peer_pack(peer_meetings,live_pacing.ticks>>5,r+best);
        int extra=rle(r,best+BORE_PEER_SAVE_BYTES,sav_buf+sizeof(SavHdr),capacity-(int)sizeof(SavHdr));
        if(extra>=0){best+=BORE_PEER_SAVE_BYTES;cl=extra;}
        else{
            cl=rle(r,best,sav_buf+sizeof(SavHdr),capacity-(int)sizeof(SavHdr));
            if(cl<0)return 0;
        }
    }
    SavHdr h = { SAV_MAGIC, (sav_worlds > 1 ? sav_order : (u32)sav_seq) + 1, crc32b(sav_buf + sizeof(SavHdr), cl), (u32)cl, (u32)best }; memcpy(sav_buf, &h, sizeof h); return (int)sizeof h + cl;
}
static int sav_write(void) {
    if (!sav_ok()) return 0;
    int big = o_smax || sav_type == 3, oldbig = 0; if (sav_have == 0) { SavHdr o; memcpy(&o, sav_sh[0], sizeof o); oldbig = o.clen > (u32)SAV_STRIDE - sizeof o; }
    int n = sav_pack(big); if (!n) return 0;
    int k = sav_worlds == 1 && (big || oldbig) ? 0 : sav_have == 0 ? 1 : 0, hs = (int)sizeof(SavHdr);
    u32 addr = sav_addr(k);
    if (sav_type == 3) { cardEepromSectorErase(addr); memset(sav_sh[k], 0xFF, (size_t)sav_bytes(k)); }
    for (int o = hs; o < n;) {
        int len = 64 - (o & 63); if (len > n - o) len = n - o;
        if (memcmp(sav_buf + o, sav_sh[k] + o, (size_t)len)) cardWriteEeprom(addr + (u32)o, sav_buf + o, (u32)len, sav_type);
        o += len;
    }
    cardWriteEeprom(addr, sav_buf, (u32)hs, sav_type);   // the other copy remains valid until this header lands
    memcpy(sav_sh[k], sav_buf, (size_t)n);
    static u8 chk[SAV_MAX]; cardReadEeprom(addr, chk, (u32)n, sav_type);
    if (memcmp(chk, sav_buf, (size_t)n)) {
        sav_probe();
        return 0;
    }
    SavHdr saved; memcpy(&saved, sav_buf, sizeof saved);
    sav_have = k; sav_seq = (int)saved.seq; sav_order = saved.seq; return 1;
}
/* Old default pacing migrates once; deliberate old short/long choices stay. */
static void pacing_load_options(const unsigned char *old, const unsigned char *extra, int extra_n) {
    int version = extra && extra_n > OPT_PACING_VERSION - OPT_OLD ? extra[OPT_PACING_VERSION - OPT_OLD] : 0;
    for (int i = 0; i < NOPT; i++) if (OPT[i].v) {
        int v = i < OPT_OLD ? old[i] : extra && i - OPT_OLD < extra_n ? extra[i - OPT_OLD] : -1;
        *OPT[i].v = v >= 0 && v < opt_cnt(i) ? v : OPT[i].def;
    }
    if (version != DS_PACING_VERSION && o_day == 1) o_day = DS_DAY_DEFAULT;
    o_pacing = DS_PACING_VERSION; o_day = ds_day_index(o_day);
}
static int sav_apply(void) {   // 1 = loaded
    if (sav_have < 0) return 0; SavHdr h; memcpy(&h, sav_sh[sav_have], sizeof h);
    int rl = unrle(sav_sh[sav_have] + sizeof h, h.clen, sav_raw, sizeof sav_raw); if (rl != h.rawlen || rl < (int)(sizeof(SavCore) + sizeof sname + sizeof sims + sizeof crt)) return 0;
    SavCore c; int n = 0; memcpy(&c, sav_raw, sizeof c); n = (int)sizeof c;
    if (c.nsim < 1 || c.nsim > SIM_MAX || c.ctl < 0 || c.ctl >= c.nsim || c.nlots < 0 || c.nlots > LSV_N || c.lot_bx < -1 || (c.lot_bx >= BM_N && c.lot_bx < 2000) || c.lot_bx >= 2040 || c.lot_by < -1 || (c.lot_by >= BM_N && c.lot_by < 2000) || c.lot_by >= 2040) return 0;
    static Sim ts[SIM_MAX]; static char tn[SIM_MAX][20]; static CRel tc[64]; static LotSave tl[LSV_N]; int tn_l = 0;
    memcpy(tn, sav_raw + n, sizeof tn); n += (int)sizeof tn; memcpy(ts, sav_raw + n, sizeof ts); n += (int)sizeof ts; memcpy(tc, sav_raw + n, sizeof tc); n += (int)sizeof tc;
    for (int i = 0; i < c.nlots; i++) { SavLot sl; if (n + (int)sizeof sl + 533 > rl) return 0; memcpy(&sl, sav_raw + n, sizeof sl); n += (int)sizeof sl; int rf = (sl.nobj >> 12) & 3, upv = (sl.nobj >> 14) & 3, hu = (sl.nobj >> 11) & 1; sl.nobj &= 0x7FF; if (sl.nobj > 400) return 0; LotSave *L = &tl[tn_l]; L->roof = (u8)rf; L->up = (u8)upv; L->hasup = 0; memset(L->ufl, 0, sizeof L->ufl); memset(L->uhw, 0, sizeof L->uhw); memset(L->uvw, 0, sizeof L->uvw);
        L->bx = sl.bx; L->by = sl.by; L->pcx = sl.pcx; L->pcy = sl.pcy; L->dcx = sl.dcx; L->dcy = sl.dcy; L->nobj = sl.nobj;
        memcpy(L->flr, sav_raw + n, sizeof L->flr); n += (int)sizeof L->flr; memcpy(L->hwl, sav_raw + n, sizeof L->hwl); n += (int)sizeof L->hwl; memcpy(L->vwl, sav_raw + n, sizeof L->vwl); n += (int)sizeof L->vwl;
        if (n + sl.nobj * 5 > rl) return 0; memset(L->objs, 0, sizeof L->objs); memcpy(L->objs, sav_raw + n, (size_t)sl.nobj * 5); n += sl.nobj * 5; { int k2 = 0; for (int q = 0; q < L->nobj; q++) if (L->objs[q].c * 4 + L->objs[q].i < NITEM) L->objs[k2++] = L->objs[q]; L->nobj = k2; }
        if (hu) { if (n + 1 > rl) return 0; int nu = sav_raw[n++]; if (nu > UPN || n + nu * 533 > rl) return 0; L->hasup = 1;   // (D36) the upper storeys (a save from before: none, so the old shell is turned into floors on entering)
            for (int u = 0; u < nu; u++) { memcpy(L->ufl[u], sav_raw + n, sizeof L->ufl[u]); n += (int)sizeof L->ufl[u]; memcpy(L->uhw[u], sav_raw + n, sizeof L->uhw[u]); n += (int)sizeof L->uhw[u]; memcpy(L->uvw[u], sav_raw + n, sizeof L->uvw[u]); n += (int)sizeof L->uvw[u]; } }
        tn_l++; }
    nown = 0; memset(life, 0, sizeof life); memset(gh, 0, sizeof gh); ngh = 0; dog_have = 0; dog.hun = 80; life_ver++;
    if (n + 4 <= rl) { u16 th[2]; memcpy(th, sav_raw + n, 4); if (th[0] == 0x504F && th[1] <= OWN_MAX && n + 4 + th[1] * 4 <= rl) { memcpy(own, sav_raw + n + 4, (size_t)th[1] * 4); nown = th[1]; n += 4 + th[1] * 4; } }
    if (n + 4 <= rl) { u16 th[2]; memcpy(th, sav_raw + n, 4); if (th[0] == 0x4C46 && th[1] == sizeof(LifeSave) && n + 4 + (int)sizeof(LifeSave) <= rl) { LifeSave ls; memcpy(&ls, sav_raw + n + 4, sizeof ls); memcpy(life, ls.life, sizeof life); memcpy(gh, ls.gh, sizeof gh); ngh = ls.ngh > GH_MAX ? GH_MAX : ls.ngh; dog_have = !!ls.dog; dog.hun = cl100(ls.hun);
        for (int i=0;i<SIM_MAX;i++) {
            Life *L=&life[i];
            if (L->job>JOBN || L->lvl>4) L->job=L->lvl=L->prog=L->strike=0;
        } n += 4 + (int)sizeof(LifeSave); } }
    u8 ox[32]; int ox_have = 0, ox_n = 0; if (n + 4 <= rl) { u16 th[2]; memcpy(th, sav_raw + n, 4); if (th[0] == 0x584F && th[1] <= 32 && n + 4 + th[1] <= rl) { ox_n = th[1]; memcpy(ox, sav_raw + n + 4, (size_t)ox_n); ox_have = 1; n += 4 + ox_n; } }
    int hm_x = -1, hm_y = -1; if (n + 8 <= rl) { s16 th[4]; memcpy(th, sav_raw + n, 8); if (th[0] == 0x4D48 && th[1] == 4) { hm_x = th[2]; hm_y = th[3]; n += 8; } }
    zone = 0; isl_wood = isl_stone = isl_leaves = isl_spear = isl_shells = 0; isl_food = 3; isl_secrets = 0;
    u8 lvs[SIM_MAX]; memset(lvs, 0, sizeof lvs); if (n + 4 + SIM_MAX <= rl) { u16 th[2]; memcpy(th, sav_raw + n, 4); if (th[0] == 0x4C53 && th[1] == SIM_MAX) { memcpy(lvs, sav_raw + n + 4, SIM_MAX); n += 4 + SIM_MAX; } }   // (D36; before: everyone on the ground)
    if (n + 20 <= rl) { s16 zs[10]; memcpy(zs, sav_raw + n, 20); if (zs[0] == 0x4E5A && zs[1] == 16 && zs[2] >= 0 && zs[2] < Z_N) { zone = zs[2]; isl_wood = zs[3]; isl_stone = zs[4]; isl_leaves = zs[5]; isl_food = zs[6]; isl_spear = zs[7]; isl_shells = zs[8]; isl_secrets = (u16)zs[9]; n += 20; } }   // (D37)
    farm_reset(); if (n + 4 <= rl) { u16 th[2]; memcpy(th, sav_raw + n, 4); if (th[0] == 0x4D46 && th[1] == sizeof(FarmSave) && n + 4 + (int)sizeof(FarmSave) <= rl) { FarmSave f; memcpy(&f, sav_raw + n + 4, sizeof f); fm_unpack(&f); n += 4 + (int)sizeof f; } }   // (D38; before: no farm)
    n += mg_unpack(sav_raw + n, rl - n);   // (D44 on; before: none of it)
    memset(peer_meetings,0,sizeof peer_meetings);
    town_legacy = c.opt[39] != 0x5E;
    town_resident=(u8)(!town_legacy&&c.opt[37]==0x4C&&(c.opt[36]&0x80)!=0);
    seed = c.seed; bm_gen = c.opt[38]>=7&&c.opt[38]<=BM_GEN_CURRENT ? c.opt[38] : 3; bm_new((u32)seed); pop_build(); cur_set = c.cur_set >= 0 && c.cur_set < BM_N * BM_N ? c.cur_set : bm_capital();
    st_days = c.days; st_born = c.born; st_died = c.died; minutes = c.minutes; funds = c.funds; nsim = c.nsim; ctl = c.ctl; cur_sim = c.cur_sim >= 0 && c.cur_sim < nsim ? c.cur_sim : ctl;
    life_goal_flags = c.opt[37] == 0x4C ? c.opt[36] & (GOAL_SLEEP | GOAL_VISIT | GOAL_OUTING | GOAL_PAY | GOAL_FRIEND) : 0;
    pacing_load_options(c.opt, ox_have ? ox : 0, ox_n);
    pacing_reset(); n+=ds_pacing_restore(&live_pacing, sav_raw + n, rl - n, o_day);
    pet_assign(dog_have?pet_read(sav_raw+n,rl-n):pet_roster[0]);
    // The previous optional dog profile stays exactly where old readers
    // expect it. Read the new record only at the end of a recognized tail.
    int peer_at=n;
    if(dog_have&&rl-n>=PET_SAVE_BYTES&&sav_raw[n]=='D'&&sav_raw[n+1]=='1'&&sav_raw[n+2]==12&&!sav_raw[n+3])
        peer_at+=PET_SAVE_BYTES;
    if(rl-peer_at==BORE_PEER_SAVE_BYTES)
        bore_peer_unpack(peer_meetings,live_pacing.ticks>>5,sav_raw+peer_at,rl-peer_at);
    pet_page=pet_is_cas=pet_typing=0;
    speed = o_spd + 1;
    o_dirty = 1; memcpy(sname, tn, sizeof sname); memcpy(sims, ts, sizeof sims); memcpy(crt, tc, sizeof crt); popup = contact_sel = 0; for (int i = 0; i < tn_l; i++) lsv[i] = tl[i]; lsv_n = tn_l; lsv_next = 0; trg_after_load();
    for (int i = 0; i < nsim; i++) { Sim *m = &sims[i]; m->act = -1; m->act_left = 0; m->soc = -1; m->tgt = 0; m->tx = m->wx = m->x; m->ty = m->wy = m->y; }
    memset(ilim, 0, sizeof ilim); memset(flr, 0, sizeof flr); memset(hwl, 0, sizeof hwl); memset(vwl, 0, sizeof vwl); nobj = 0; pick = -1; lot_bx = -1; lot_by = -1; nb_ok = 0;
    if (!nown) { for (int i = 0; i < lsv_n; i++) own_add(lsv[i].bx, lsv[i].by); if (c.lot_bx >= 0) own_add(c.lot_bx, c.lot_by); }   // (a save from before lots could be bought: everything you had is yours)
    home_bx = hm_x; home_by = hm_y; if (!lot_owned(home_bx, home_by)) { home_bx = home_by = -1; if (c.lot_bx >= 0 && lot_owned(c.lot_bx, c.lot_by)) { home_bx = c.lot_bx; home_by = c.lot_by; } else if (nown) { home_bx = own[0].bx; home_by = own[0].by; } }   // (a save from before D33: home is where you were, or your first lot)
    if (c.lot_bx >= 0) { lot_enter(c.lot_bx, c.lot_by); sel_x = c.lot_bx < 2000 ? c.lot_bx : home_bx; sel_y = c.lot_bx < 2000 ? c.lot_by : home_by; for (int i = 0; i < SIM_MAX; i++) slv[i] = lvs[i] <= UPN ? lvs[i] : 0; }
    /* The save stores ownership and food, not the previous lot's walking target. */
    if (dog_have && c.lot_bx>=0) dog_reset();
    return 1;
}
static void gt_day(void);
static void day_roll(void) {
    job_new_day();
    st_days++; hs_day_roll(); memset(ilim, 0, sizeof ilim); farm_midnight(); gt_day(); for (int k = 0; k < 64; k++) crt[k].talks = 0;
    for (int i = 0; i < nsim; i++) { Sim *m = &sims[i]; int s0 = stage_of(m->age); if (m->age < 99) { m->age += trf_age(&dtr[i]); if (m->age > 99) m->age = 99; } int s1 = stage_of(m->age); if (s0 != s1) { static char bf[40]; sprintf(bf, "%s is now a %s", sname[i], STGN[s1]); say(bf); } }
    for (int i = 0; i < nsim; i++) if (sims[i].age >= 80 && nsim > 1) { int alive = 0; for (int q = 0; q < nsim; q++) if (q != i && stage_of(sims[q].age) > 0) alive++; if (alive && (int)(hsh((u32)(minutes + i * 77)) % 100) < (sims[i].age - 79) * 7) { sim_die(i); break; } }
    if (o_auto && mode == M_LIVE && sav_ok() && lot_bx >= 0) { if (sav_write()) say("Saved. Sweet dreams!"); }
    sfx(4);
}
/* Failed stair commands must release their action, or an actor standing
 * at the foot/landing retries forever and never updates their needs. */
static void stairs_cancel(int i, const char *why) {
    Sim *m = &sims[i];
    m->act = -1; m->act_left = 0;
    m->tx = m->wx = m->x; m->ty = m->wy = m->y;
    if (i == ctl) say(why);
}
static void stairs_go(int i, int o, int down) {   // move between the stair's actual approach and landing cells
    Sim *m = &sims[i];
    if (o < 0 || o >= nobj || OBJ_ID(&objs[o]) != ID_STAIRS) {
        stairs_cancel(i, "Stairs are no longer there"); return;
    }
    const Obj *st = &objs[o];
    int L = OBJ_LV(st), from_x, from_y, dest_x, dest_y, to_lv;
    if (!ds_stairs_points(st->x, st->y, st->rot & 3,
                          L, UPN, down, GN,
                          &from_x, &from_y, &dest_x, &dest_y, &to_lv) ||
        slv[i] != (down ? L + 1 : L)) {
        stairs_cancel(i, "Those stairs don't reach this floor"); return;
    }
    if (m->x != from_x * 16 || m->y != from_y * 16) {
        stairs_cancel(i, "Stand by the stairs to use them"); return;
    }
    int prev = LV; LV = to_lv;
    int open = !obj_solid(dest_x, dest_y);
    LV = prev;
    if (!open) {
        stairs_cancel(i, down ? "Something blocks the stairs below" :
                                "Build a clear landing upstairs");
        return;
    }
    slv[i] = (u8)to_lv;
    m->x = m->tx = m->wx = dest_x * 16;
    m->y = m->ty = m->wy = dest_y * 16;
    m->act = -1; m->act_left = 0; sfx(0);
}
/* start_act checks the stair doorway before accepting an interaction;
 * the complete wall collision implementation appears below. */
static int edge_open(int ax, int ay, int bx2, int by);
static void start_act(Sim *m, int obj, int sim) {   // do the action beside furniture, not through it
    if (sim >= 0) { start_soc((int)(m - sims), sim, S_CHAT); return; }
    if (obj < 0 || obj >= nobj) return;
    const Obj *o = &objs[obj]; int tx, ty;
    if (OBJ_ID(o) == ID_STAIRS) {
        int actor = (int)(m - sims);
        int fx, fy, gx, gy, to_lv;
        int old_lv = LV;
        LV = slv[actor];
        int accessible = OBJ_LV(o) == LV &&
                         ds_stairs_points(o->x, o->y, o->rot & 3,
                                          OBJ_LV(o), UPN, 0, GN,
                                          &fx, &fy, &gx, &gy, &to_lv);
        if (accessible)
            accessible = !obj_solid(fx, fy) && edge_open(fx, fy, o->x, o->y);
        LV = old_lv;
        if (!accessible) {
            if (m == &sims[ctl]) say("No open path to these stairs");
            return;
        }
        m->tx = fx * 16; m->ty = fy * 16; m->act = 50;
        m->act_amt = 0; m->face = 1; m->act_obj = obj; m->act_left = 0;
        return;
    }
    const Item *a = IT_OF(o);
    if (!((a->mask >> stage_of(m->age)) & 1)) {
        if (m == &sims[ctl]) say(stage_of(m->age) < 3 ? "Too young for that" : "Not for your age");
        return;
    }
    if (!act_stand(m, obj, &tx, &ty, 0)) {
        if (m == &sims[ctl]) say("No clear way to use that");
        return;
    }
    m->tx = tx; m->ty = ty; m->act = a->need; m->act_amt = a->amt;
    m->face = a->dur > 0 ? a->dur : 1; m->act_obj = obj; m->act_left = 0;
}
static int pcar_solid(int cx, int cy);
static int obj_solid(int cx, int cy) { if(!LV&&ds_water_at(cx,cy))return 1; if (cx < 0 || cy < 0 || cx >= GN || cy >= GN) return LV ? 1 : far_solid(cx, cy) || pcar_solid(cx, cy); if (LV && !uflr[LV - 1][cy][cx]) return 1; if (!occ_ok) occ_build(); return (occ[LV][cy][cx] >> 15) || (!LV && pcar_solid(cx, cy)); }   // (upstairs: only the floor there is; d83: a parked car is solid)
static int edge_open(int ax, int ay, int bx2, int by) {   // can a sim step between two neighbouring cells? walls block, doors do not
    int ina = ax >= 0 && ay >= 0 && ax < GN && ay < GN, inb = bx2 >= 0 && by >= 0 && bx2 < GN && by < GN;
    if (LV && (!ina || !inb)) return 0;   // (upstairs: the plot is all there is)
    if (!ina || !inb) {
        if (ina == inb) return 1;
        /* A Gen 7/8 lot is not a portal through its exterior wall.
         * Check the actual boundary, including doors, before stepping
         * outside. Previously all planned-world boundary walls were ignored. */
        if (!ds_plot_boundary_open(&HWv(LV)[0][0], &VWv(LV)[0][0],
                                   GN, ax, ay, bx2, by)) return 0;
        if (zone || bm_gen >= 7) return 1;
        return !(by != ay && (ay == GN - 1 || by == GN - 1) && bx2 != door_cx && ax != door_cx) ? 1 : 0;
    }
    int w; u8 (*hw)[GN] = HWv(LV); u8 (*vw)[GN + 1] = VWv(LV);
    if (bx2 > ax) w = vw[ay][ax + 1]; else if (bx2 < ax) w = vw[ay][ax]; else if (by > ay) w = hw[ay + 1][ax]; else w = hw[ay][ax];
    return w == 0 || w == 5;
}
static int next_cell(int sx, int sy, int gx, int gy, int *nx, int *ny) {   // breadth-first search from the goal over the whole 3x3 patch; returns the neighbour of (sx,sy) that is one step closer
    #define WO SLC
    #define WN (SLC * 3)
    static short dd[WN][WN]; static u16 qq[WN * WN]; static const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 };
    #define CL(v) ((v) < -WO ? -WO : (v) >= WN - WO ? WN - WO - 1 : (v))
    gx = CL(gx); gy = CL(gy); sx = CL(sx); sy = CL(sy);
    /* A Sim moves one cell at a time toward the same command. The previous
     * search already visited every cell closer to its goal, so reuse those
     * distances on subsequent steps. No extra 54x54 grid or heap memory. */
    if (!occ_ok) occ_build();
    static int cached_gx = 9999, cached_gy, cached_lv, cached_bx, cached_by;
    static u32 cached_sig;
    u32 sig = (u32)ui_ver * 2654435761u ^ occ_sum ^
              (u32)nobj * 2246822519u ^ lot_seed ^ occ_epoch * 3266489917u ^
              (u32)bm_gen * 17u ^ (u32)bm_edit_stamp * 37u;
    int reuse = cached_gx == gx && cached_gy == gy &&
                cached_lv == LV && cached_bx == lot_bx &&
                cached_by == lot_by && cached_sig == sig &&
                dd[sy + WO][sx + WO] >= 0;
    if (!reuse) {
        int go = gx >= 0 && gy >= 0 && gx < GN && gy < GN ? obj_at(gx, gy) : -1;
        memset(dd, -1, sizeof dd);
        int head = 0, tail = 0;
        qq[tail++] = (u16)((gy + WO) * WN + gx + WO);
        dd[gy + WO][gx + WO] = 0;
        while (head < tail && dd[sy + WO][sx + WO] < 0) {
            int cx = (int)(qq[head] % WN) - WO, cy = (int)(qq[head] / WN) - WO;
            head++;
            for (int k = 0; k < 4; k++) {
                int ax = cx + DX[k], ay = cy + DY[k];
                if (ax < -WO || ay < -WO || ax >= WN - WO || ay >= WN - WO ||
                    dd[ay + WO][ax + WO] >= 0 ||
                    !edge_open(cx, cy, ax, ay)) continue;
                if (obj_solid(ax, ay) && !(ax == sx && ay == sy) &&
                    !(go >= 0 && ax >= 0 && ay >= 0 && ax < GN && ay < GN &&
                      obj_at(ax, ay) == go)) continue;
                dd[ay + WO][ax + WO] = (short)(dd[cy + WO][cx + WO] + 1);
                qq[tail++] = (u16)((ay + WO) * WN + ax + WO);
            }
        }
        cached_gx = gx; cached_gy = gy; cached_lv = LV;
        cached_bx = lot_bx; cached_by = lot_by; cached_sig = sig;
    }
    if (dd[sy + WO][sx + WO] < 0) return 0;
    for (int k = 0; k < 4; k++) { int ax = sx + DX[k], ay = sy + DY[k]; if (ax < -WO || ay < -WO || ax >= WN - WO || ay >= WN - WO) continue; if (dd[ay + WO][ax + WO] >= 0 && dd[ay + WO][ax + WO] < dd[sy + WO][sx + WO] && edge_open(sx, sy, ax, ay)) { *nx = ax; *ny = ay; return 1; } }
    return 0;
    #undef CL
}
/* A single interaction target is a reachable FREE tile beside a solid
 * item's footprint. Do not walk through a bed, fridge, crop bed or counter
 * to perform its action. The route checker uses the same collision and wall
 * rules as normal Sims. Old saves and the item catalog are unchanged. */
static int act_stand(const Sim *m, int obj, int *tx, int *ty, int inside_plot) {
    if (obj < 0 || obj >= nobj) return 0;
    int actor = (int)(m - sims);
    if (actor < 0 || actor >= nsim) return 0;
    const Obj *o = &objs[obj];
    if (OBJ_LV(o) != slv[actor]) return 0;
    int prev = LV, sx = fdiv(m->x + 8, 16), sy = fdiv(m->y + 8, 16);
    LV = slv[actor];
    int w, h; obj_fp(o, &w, &h);
    if (w < 1 || h < 1) { LV = prev; return 0; }
    int best = 0x7fffffff, bx = 0, by = 0, nx, ny;
    /* Rugs and other walkable floor decorations can be used on their tile. */
    if (IT_OF(o)->kind == 1 && !obj_solid(o->x, o->y)) {
        if ((sx == o->x && sy == o->y) ||
            next_cell(sx, sy, o->x, o->y, &nx, &ny)) {
            *tx = o->x * 16; *ty = o->y * 16; LV = prev; return 1;
        }
    }
    /* Outings start on the venue plot. A sidewalk cell can be closer to
     * its flag but would fail the venue check on arrival. */
    for (int y = (int)o->y - 1; y <= (int)o->y + h; y++)
    for (int x = (int)o->x - 1; x <= (int)o->x + w; x++) {
        int fx, fy;
        if (!ds_action_neighbor(o->x, o->y, w, h, x, y, &fx, &fy)) continue;
        if (inside_plot && ((unsigned)x >= GN || (unsigned)y >= GN)) continue;
        if (x < -SLC || y < -SLC || x >= SLC * 2 || y >= SLC * 2) continue;
        if (!edge_open(fx, fy, x, y) || obj_solid(x, y)) continue;
        int score = abs(sx - x) + abs(sy - y);
        if (score >= best) continue;
        if ((sx != x || sy != y) && !next_cell(sx, sy, x, y, &nx, &ny)) continue;
        best = score; bx = x; by = y;
    }
    LV = prev;
    if (best == 0x7fffffff) return 0;
    *tx = bx * 16; *ty = by * 16;
    return 1;
}
// ---- the dog and the ghosts (D31) ----
static void dog_reset(void) {
    int keep=LV; LV=0;
    int anchor=ctl;
    if (slv[anchor]) for (int i=0;i<nsim;i++) if (!slv[i]) { anchor=i; break; }
    const Sim *m=&sims[anchor];
    int x=fdiv(m->x+8,16),y=fdiv(m->y+8,16);
    static const int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
    for (int k=0;k<4;k++) {
        int nx=x+dx[k],ny=y+dy[k];
        if (!obj_solid(nx,ny) && edge_open(x,y,nx,ny)) { x=nx; y=ny; break; }
    }
    dog.x=dog.wx=dog.tx=x*16; dog.y=dog.wy=dog.ty=y*16;
    dog.fx=1; dog.fz=0; LV=keep;
}
static void dog_step(int frames) {
    if (!dog_have) return;
    int interval=ds_need_interval(o_need,o_rt);
    if (interval && frames%interval==0 && dog.hun>0) { int h0 = dog.hun; dog.hun -= trf_dog_fall(&dtr[ctl]); if (dog.hun < 0) dog.hun = 0; if (h0 > 20 && dog.hun <= 20) pet_message(""," is hungry! Woof!"); }
    if (dog.x == dog.tx && dog.y == dog.ty && ((frames * 7 + 3) % 90) == 0) { const Sim *m = &sims[ctl]; int cx = fdiv(m->x + 8, 16) + (int)(hsh((u32)frames) % 7) - 3, cy = fdiv(m->y + 8, 16) + (int)(hsh((u32)frames * 3 + 1) % 7) - 3; if (!obj_solid(cx, cy)) { dog.tx = cx * 16; dog.ty = cy * 16; } }
    if (dog.x != dog.tx || dog.y != dog.ty) {
        if ((dog.x & 15) == 0 && (dog.y & 15) == 0 && dog.wx == dog.x && dog.wy == dog.y) { int nx, ny; if (next_cell(fdiv(dog.x + 8, 16), fdiv(dog.y + 8, 16), fdiv(dog.tx + 8, 16), fdiv(dog.ty + 8, 16), &nx, &ny)) { dog.wx = nx * 16; dog.wy = ny * 16; } else { dog.tx = dog.x; dog.ty = dog.y; return; } }
        if (dog.x < dog.wx) { dog.x += 2; dog.fx = 1; dog.fz = 0; } else if (dog.x > dog.wx) { dog.x -= 2; dog.fx = -1; dog.fz = 0; } else if (dog.y < dog.wy) { dog.y += 2; dog.fx = 0; dog.fz = 1; } else if (dog.y > dog.wy) { dog.y -= 2; dog.fx = 0; dog.fz = -1; }
    }
}
static int ground_lift(int cx, int cy, int L);
#include "ds_dog_look.h"
static void dog_draw(void) {
    if (!dog_have) return;
    gy_off = -actor_lift(dog.x,dog.y,0);
    const DsDogPose pose = {
        dog.x * 2 * T / 16 - GN * T + T, dog.y * 2 * T / 16 - GN * T + T,
        dog.fx, dog.fz, dog_size == 0 ? 6 : dog_size == 2 ? 10 : 8
    };
    const DsDogFur *f = &ds_dog_furs[(unsigned)dog_coat < 6 ? dog_coat : 0];
    const u16 ink = C15(3,2,5), cream = C15(31,29,24);
    int patched = dog_coat == 5;
    /* The diagonal pairs trot in opposite phases. Tie their stride to
     * travel so they plant when the dog stops, at any game speed. */
    int moving = dog.x != dog.wx || dog.y != dog.wy;
    int phase = (unsigned)(dog.x * dog.fx + dog.y * dog.fz) & 15;
    int stride = moving ? 16 - 4 * abs(phase - 8) : 0;
    int lift = moving ? 3 * (4 - abs((phase & 7) - 4)) : 0;
    for (int a = -1; a <= 1; a += 2) for (int b = -1; b <= 1; b += 2) {
        int leg = 64 * a + stride * a * b;
        int up = (a == b) == (phase < 8) ? lift : 0;
        ds_dog_box(&pose, leg - 17, leg + 17, b * 33 - 16, b * 33 + 16, up, 62, f->shade);
    }
    if (patched) ds_dog_box(&pose, -98, -30, -54, 54, 62, 146, f->ear);
    ds_dog_box(&pose, patched ? -30 : -98, 92, -54, 54, 62, 146, f->fur);
    int wag = 16 - 2 * abs(((gframes >> 1) & 31) - 16);
    ds_dog_box(&pose, -126, -96, wag - 15, wag + 15, 112, 192, f->ear);
    ds_dog_box(&pose, 44, 70, -58, 58, 80, 154, C15(4,25,26)); /* collar */
    ds_dog_box(&pose, 70, 162, patched ? 0 : -60, 60, 103, 205, f->fur);
    if (patched) ds_dog_box(&pose, 70, 162, -60, 0, 103, 205, f->fold);
    ds_dog_box(&pose, 162, 198, -32, 32, 110, 149, cream);
    ds_dog_box(&pose, 186, 207, -16, 16, 136, 158, ink);
    for (int side = -1; side <= 1; side += 2) {
        ds_dog_eye(&pose, side, 183, ink);
        if (dog_ears == 1) { /* Floppy */
            ds_dog_box(&pose, 74, 129, 58 * side, 84 * side, 101, 211, f->ear);
        } else if (dog_ears == 2) { /* Button */
            ds_dog_box(&pose, 97, 147, 26 * side, 76 * side, 184, 221, f->ear);
        } else { /* Pointy */
            ds_dog_box(&pose, 84, 118, 20 * side, 56 * side, 205, 237, f->ear);
            ds_dog_box(&pose, 88, 114, 35 * side, 55 * side, 237, 260, f->ear);
        }
    }
    gy_off = 0;
}
static int night_now(void) { int hr = (minutes / 60) % 24; return hr >= 20 || hr < 5; }
static void ghost_add(const Sim *m) { Ghost *g = &gh[gh_next++ % GH_MAX]; if (ngh < GH_MAX) ngh++; g->bx = (s16)lot_bx; g->by = (s16)lot_by; g->x = g->tx = m->x; g->y = g->ty = m->y; g->skin = m->skin; g->hair = m->hair; g->shirt = m->shirt; g->on = 1; }
static void ghost_step(int frames) {
    if (!ngh || !night_now()) return;
    for (int k = 0; k < GH_MAX; k++) { Ghost *g = &gh[k]; if (!g->on || g->bx != lot_bx || g->by != lot_by) continue;
        if ((frames & 1) == 0) { if (g->x < g->tx) g->x++; else if (g->x > g->tx) g->x--; if (g->y < g->ty) g->y++; else if (g->y > g->ty) g->y--; }
        if (g->x == g->tx && g->y == g->ty && ((frames + k * 31) % 60) == 0) { g->tx = (int)(hsh((u32)(frames * 5 + k)) % (GN * 16)); g->ty = (int)(hsh((u32)(frames * 9 + k + 7)) % (GN * 16)); }
        if (((frames + k * 17) % 240) == 0) for (int i = 0; i < nsim; i++) if (abs(sims[i].x - g->x) < 48 && abs(sims[i].y - g->y) < 48) { sims[i].need[1] = cl100(sims[i].need[1] - 15); sims[i].need[3] = cl100(sims[i].need[3] - 5); if (i == ctl) say("Boo! A ghost!"); life_fear(i, FR_GHOST); break; } }
}
static void ghost_draw(void) {
    if (!ngh || !night_now()) return; int any = 0; for (int k = 0; k < GH_MAX; k++) if (gh[k].on && gh[k].bx == lot_bx && gh[k].by == lot_by) any = 1; if (!any) return;
    gx_fmt((gx_base & ~(u32)0x3F1F0000) | POLY_ALPHA(18) | POLY_ID(2));   // (D39: recorded with the rest)
    for (int k = 0; k < GH_MAX; k++) { const Ghost *g = &gh[k]; if (!g->on || g->bx != lot_bx || g->by != lot_by) continue;
        int x = g->x * 2 * T / 16 - GN * T + T, z = g->y * 2 * T / 16 - GN * T + T, bob = sinLerp(gframes * 300 + k * 900) * 40 / 4096; u16 c = C15(27, 29, 31), e = C15(2, 2, 5);
        block(x - 120, z - 120, x + 120, z + 120, -100 - bob, -560 - bob, c, c); block(x - 100, z - 100, x + 100, z + 100, -560 - bob, -760 - bob, c, c);
        block(x - 60, z + 100, x - 20, z + 106, -640 - bob, -690 - bob, e, e); block(x + 20, z + 100, x + 60, z + 106, -640 - bob, -690 - bob, e, e);
        block(x - 60, z - 106, x - 20, z - 100, -640 - bob, -690 - bob, e, e); block(x + 20, z - 106, x + 60, z - 100, -640 - bob, -690 - bob, e, e); }
    gx_fmt(gx_base);
}
static int arrive(int i) {   // at the thing: start doing it (0: nothing to do after all)
    Sim *m = &sims[i];
    if (m->act >= 100) {
        int tx, ty;
        if (!social_goal(i, m->tgt, &tx, &ty)) {
            m->act = -1; m->act_left = 0;
            m->tx = m->wx = m->x; m->ty = m->wy = m->y;
            if (i == ctl) say("They've gone");
            return 0;
        }
        int near = ds_social_close(m->x, m->y, tx, ty);
        if (near) {
            int sx = fdiv(m->x + 8, 16), sy = fdiv(m->y + 8, 16);
            int gx = fdiv(tx + 8, 16), gy = fdiv(ty + 8, 16);
            int dx = abs(sx - gx), dy = abs(sy - gy);
            if (dx + dy == 1) near = edge_open(sx, sy, gx, gy);
            else if (dx == 1 && dy == 1) {
                /* Close in screen space isn't close through a solid wall.
                 * One of the two cardinal routes around the corner must
                 * really be open, with no furniture in the middle. */
                near = (edge_open(sx, sy, gx, sy) &&
                        edge_open(gx, sy, gx, gy) &&
                        !obj_solid(gx, sy)) ||
                       (edge_open(sx, sy, sx, gy) &&
                        edge_open(sx, gy, gx, gy) &&
                        !obj_solid(sx, gy));
            }
        }
        if (!near) {
            /* Follow the person instead of chatting through walls or
             * across the neighborhood. Normal pathfinding handles doors. */
            m->tx = tx; m->ty = ty; m->act_left = 0;
            return 0;
        }
    }
    /* Commands can outlive an object removal, relocation or wall edit.
     * Validate the CURRENT object and that we can reach its footprint
     * before awarding needs, farm resources or scavenged treasures. */
    if (m->act >= 0 && m->act < 100 && m->act != 50 && m->act != 51) {
        int o = m->act_obj, reachable = 0;
        if (o >= 0 && o < nobj && OBJ_LV(&objs[o]) == slv[i]) {
            const Obj *ob = &objs[o]; int w, h, fx, fy;
            int cx = fdiv(m->x + 8, 16), cy = fdiv(m->y + 8, 16);
            obj_fp(ob, &w, &h);
            if (ds_action_reached(ob->x, ob->y, w, h, cx, cy)) {
                reachable = 1;
                if (ds_action_neighbor(ob->x, ob->y, w, h, cx, cy, &fx, &fy))
                    reachable = edge_open(cx, cy, fx, fy);
            }
        }
        if (!reachable) {
            m->act = -1; m->act_left = 0;
            m->tx = m->wx = m->x; m->ty = m->wy = m->y;
            if (i == ctl) say("That item moved or is unreachable");
            return 0;
        }
    }
    if(m->act==WORLD_DS_PENDING){
        int cd=m->act_amt,o=m->act_obj;m->act=-1;m->act_left=0;
        if(i!=ctl||o<0||o>=nobj)return 0;
        int c=ID2CH[OBJ_ID(&objs[o])],lot=zone==Z_CITY&&nb_ok?nb[1][1].lot:-1,terrain=nb_ok?nb[1][1].terrain:BT_GRASS;
        if((cd==WORLD_OUT_0||cd==WORLD_OUT_1||(cd>=128&&cd<128+OUT_N))&&world_outing_anchor(lot,(unsigned char)c)){
            int g=outing_group_ds(i),day=(minutes/1440)%7;
            int id=cd>=128?cd-128:living_outing_index(g,cd-WORLD_OUT_0,day);
            if(g<0||living_outing_group(id)!=g)say("Step onto the venue lot");
            else if(id!=living_outing_index(g,id%2,day))say("Schedule changed. Choose again.");
            else outing_start_ds(id);
            return 0;
        }
        if(cd==WORLD_TRIP&&world_trip_anchor(lot,(unsigned char)c)){service_open(SERVICE_TRAVEL);return 0;}
        if(cd==WORLD_HEIST){int site=world_heist_anchor(lot,terrain,(unsigned char)c);if(site!=SITE_NONE&&stage_of(m->age)>=3){hs_open_site(site);return 0;}}
        say("This service is not available here");return 0;
    }
    /* The bowl opens care without granting free Fun or spending money.
     * A jukebox still provides Fun when used by an autonomous housemate. */
    if (m->act==1 && m->act_obj>=0 && m->act_obj<nobj) {
        int id=OBJ_ID(&objs[m->act_obj]);
        int player=i==ctl && mode==M_LIVE && !live_modal_open();
        if (id==ID_DOG_BOWL) {
            m->act=m->act_obj=-1; m->act_left=0;
            if (player) {
                if (dog_have) { pet_open(); action_sel=2; }
                else pet_open();
            }
            return 0;
        }
        if (player && id<NITEM && ID2CH[id]=='j') { juke=1; action_sel=0; }
    }
    if (m->act == 80) { if (isl_food > 0) { isl_food--; m->act = 0; m->act_amt = 70; m->face = 150; life_ver++; } else { if (i == ctl) say("Tummy rumbles... try berries or fish"); m->act = -1; return 0; } }   // (the castaway's meal: from what was gathered)
    // Settle the request before interrupting a reader or sleeper. A
    // declined invitation must not start a timed Social refill either.
    if (m->act >= 100) {
        if (!apply_soc(i, m->tgt, m->soc)) {
            m->act = m->tgt = m->soc = -1;
            m->act_left = m->act_amt = 0;
            m->tx = m->wx = m->x; m->ty = m->wy = m->y;
            return 0;
        }
        m->act_amt = SREL[m->soc] > 0 ? 50 : 0;
    }
    m->act_left = m->face; trg_arrive(i);
    if (m->act >= 100) {
        if (m->tgt >= 0) {
            Sim *o = &sims[m->tgt];
            o->act_left = o->face = m->face; o->act = 3 + 100;
            o->act_amt = 0; o->act_obj = -1; o->tgt = i; o->soc = m->soc;
            o->tx = o->wx = o->x; o->ty = o->wy = o->y;
            trg_arrive(m->tgt);   // canceled sleep/read work cannot complete as a chat
        }
        m->act = 3;
    }
    return 1;
}
// ---- (D44) Real time: the DS's own clock (the ARM7 reads the clock chip into the transfer region every second: tools/dsbuild/arm7/main7.c).
// Local time as seconds since 1 Jan 1970; the game's clock is put to its weekday and minute. Minutes gone by since the last look (the DS
// was off, a save loaded) are played through, a day at most (bills, pay, birthdays at midnight); the rest is skipped.
static void rt_sync(void) {
    u32 t = *(volatile u32 *)0x02FFF010; if (t < 946684800u) return;   // (libnds' __transferRegion()->unixTime; before 2000: the clock is not set)
    u32 dn = t / 86400u; int mn = (int)(t % 86400u / 60u), y = 1970, m = 0, d = (int)dn;
    while (d >= 365 + (!(y & 3) && (y % 100 || !(y % 400)))) d -= 365 + (!(y & 3) && (y % 100 || !(y % 400))), y++;
    for (;; m++) { int ml = m == 1 ? 28 + (!(y & 3) && (y % 100 || !(y % 400))) : 31 - ((m + (m >= 7)) & 1); if (d < ml) break; d -= ml; }
    rt_mon = m; rt_md = d + 1;
    int want = (int)((dn + 3) % 7) * 1440 + mn, cur = ((minutes / 1440) % 7) * 1440 + minutes % 1440, gap = (want - cur + 10080) % 10080;   // (1 Jan 1970 was a Thursday)
    if (rt_jump) { rt_jump = 0; minutes += gap; return; }
    if (gap > 10080 - 1440) { minutes -= 10080 - gap; return; }   // (the clock went back: straight there)
    if (gap > 1440) { minutes += gap - 1440; gap = 1440; }
    while (gap-- > 0) { minutes++; gt_minute(); if (minutes % 1440 == 0) day_roll(); }
}
/* Idle housemates use the same age masks, approach planner and timed actions
 * as an explicit furniture order. Side-effectful/paid object overrides never
 * enter this ordinary-care path. No new per-member or saved state is needed. */
static int care_rank(int i, int o) {
    const Obj *ob = &objs[o]; int id = OBJ_ID(ob);
    if (id >= NITEM || id == ID_STAIRS || id == ID_DOG_BOWL || OBJ_LV(ob) != slv[i]) return -1;
    const Item *a = &ITEMS[id]; int n = a->need, c = ID2CH[id];
    static const u8 priority[6] = { 0, 4, 1, 5, 2, 3 };
    if (n > 5 || n == 3 || !a->amt || !a->dur || sims[i].need[n] >= 45 ||
        !(a->mask & (1 << stage_of(sims[i].age)))) return -1;
    if (c == 'a' || c == '@' || c == '+' || c == 'B' ||
        (c >= 0xDB && c <= 0xDE) || (c >= 0x84 && c <= 0x8D) ||
        (c >= 0xBE && c <= 0xC5 && c != 0xC1 && c != 0xC2) ||
        (zone == Z_ISLAND && (c == 'g' || c == '3' || c == '6' || c == '*' || c == 's')) ||
        ((c == '!' || c == 'y') && in_arcade())) return -1;
    for (int j = 0; j < nsim; j++) if (j != i && slv[j] == slv[i] &&
        sims[j].act_obj == o && (sims[j].act >= 0 || sims[j].act_left > 0)) return -1;
    // Give urgent physical needs the same 24-point head start over fun
    // as console households. A mild appetite can still wait for a game.
    return (cl100(sims[i].need[n]) + (n == 1 ? 24 : 0)) * 5 + priority[n];
}
static int care_start(int i, int frames) {
    Sim *m = &sims[i];
    if (i == ctl || !stage_of(m->age) || m->act >= 0 || m->act_left > 0 ||
        m->x != m->tx || m->y != m->ty || m->wx != m->x || m->wy != m->y) return 0;
    int best = -1, rank = 501, distance = 0x7fffffff, count = 0;
    int x = fdiv(m->x + 8, 16), y = fdiv(m->y + 8, 16);
    for (int o = 0; o < nobj; o++) {
        int r = care_rank(i, o); if (r < 0) continue;
        int d = abs(x - objs[o].x) + abs(y - objs[o].y); count++;
        if (r < rank || (r == rank && d < distance)) { best = o; rank = r; distance = d; }
    }
    if (best < 0) return 0;
    start_act(m, best, -1);
    if (m->act >= 0) return 1;
    if (--count == 0) return 0;
    /* The saved active tick rotates the other low-need candidates, including
     * farther furniture and another need when the first one is sealed. The
     * extra full-turn offset breaks simple aliases with skipped idle turns. */
    unsigned turn = ((unsigned)frames + (unsigned)i * 37u) >> 7;
    unsigned pick = (turn + turn / (unsigned)count) % (unsigned)count;
    for (int o = 0; o < nobj; o++) if (o != best && care_rank(i, o) >= 0) {
        if (pick) { pick--; continue; }
        start_act(m, o, -1); return m->act >= 0;
    }
    return 0;
}
static void sims_step(int frames) {
    int keep_lv = LV;
    for (int i = 0; i < nsim; i++) { Sim *m = &sims[i]; LV = slv[i];   // (D36: each walks on its own storey)
        if (m->act >= 100 && !m->act_left && ((frames + i * 13) & 7) == 0) {
            int tx, ty;
            if (!social_goal(i, m->tgt, &tx, &ty)) {
                m->act = -1; m->tx = m->wx = m->x; m->ty = m->wy = m->y;
                if (i == ctl) say("They've gone");
            } else if (!ds_social_close(m->tx, m->ty, tx, ty)) {
                m->tx = tx; m->ty = ty;
            }
        }
        if ((m->act == 50 || m->act == 51) && !m->act_left && m->x == m->tx && m->y == m->ty) { stairs_go(i, m->act_obj, m->act == 51); continue; }   // (already at the foot, or on the landing)
        if (m->act_left > 0) {
            for (int n = 0; n < 6; n++) if (n == (m->act >= 100 ? m->act - 100 : m->act)) {
                ds_action_progress(&m->acc[n], &m->need[n], m->face,
                                   trf_gain(&dtr[i], n, trg_ah[i], m->act_amt));
            }
            m->act_left--; if (m->act_left == 0) { int an = m->act; m->act = -1; if(an==OUT_DS_ACTION){outing_done_ds(i,m->act_amt);continue;} trg_act_end(i, an); if (i == ctl) say("Done"); if (an >= 60 && an < 80) isl_done(i, an - 60, m->act_obj); if (an == 0) life_ev(i, WN_EAT, 0); else if (an == 1) life_ev(i, WN_FUN, 0); else if (an == 2 && m->act_amt >= 80) life_ev(i, WN_SLEEP, 0); else if (an == 5 && m->act_amt >= 70) life_ev(i, WN_SHOWER, 0); }
        } else if (m->x != m->tx || m->y != m->ty) {
            if (m->wx == m->x && m->wy == m->y) {
                int sx = fdiv(m->x + 8, 16), sy = fdiv(m->y + 8, 16);
                int gx = fdiv(m->tx + 8, 16), gy = fdiv(m->ty + 8, 16);
                int nx = sx, ny = sy, ok;
                if ((m->x & 15) || (m->y & 15)) {
                    /* Continue and canceled actions can stop between centers.
                     * Walk to this cell's center before replanning. If an edit
                     * blocked it, only the open end of the same step is safe. */
                    ok = !obj_solid(gx, gy);
                    if (ok && obj_solid(sx, sy)) {
                        int dx = m->x - sx * 16, dy = m->y - sy * 16;
                        nx += (dx > 0) - (dx < 0);
                        ny += (dy > 0) - (dy < 0);
                        ok = (!dx || !dy) && edge_open(sx, sy, nx, ny) && !obj_solid(nx, ny);
                    }
                } else ok = next_cell(sx, sy, gx, gy, &nx, &ny);
                if (!ok) {
                    m->tx = m->x; m->ty = m->y; m->act = -1;
                    if (i == ctl) say("Cannot get there");
                    continue;
                }
                m->wx = nx * 16; m->wy = ny * 16;
            }
            { int ws = trf_walk(&dtr[i]), pace = 4;
              if(!LV&&ds_relief_active()){
                  int tx=m->wx/16,ty=m->wy/16;
                  int ox=tx+(m->x<m->wx?-1:m->x>m->wx?1:0);
                  int oy=ty+(m->y<m->wy?-1:m->y>m->wy?1:0);
                  pace=bore_land_walk_pace(ds_relief_grade(tx,ty)-ds_relief_grade(ox,oy),2*T);
              }
              for (int rp = 0; rp < (ws < 0 || !bore_land_walk_tick(pace,(unsigned)(frames+i*13)) ? 0 : 1 + ws); rp++) {   // (D73: E_WALK_SPEED, a step more or one skipped)
            if (m->x < m->wx) { m->x++; m->dirn = 8192; } else if (m->x > m->wx) { m->x--; m->dirn = 24576; } else if (m->y < m->wy) { m->y++; m->dirn = 0; } else if (m->y > m->wy) { m->y--; m->dirn = 16384; } } }
            if (m->x == m->tx && m->y == m->ty && (m->act == 50 || m->act == 51)) { stairs_go(i, m->act_obj, m->act == 51); continue; }
            if (m->x == m->tx && m->y == m->ty && m->act >= 0) { if (!arrive(i)) continue; }
        } else if (m->act >= 0 && m->act != 50 && m->act != 51) { if (!arrive(i)) continue;   // (already there)
        } else if (i != ctl && stage_of(m->age) > 0 && m->wx == m->x && m->wy == m->y &&
                   ((frames + i * 37) & 127) == 0 && !care_start(i, frames)) {
            m->tx = (1 + (frames * 7 + i * 5) % 11) * 16;
            m->ty = (1 + (frames * 3 + i * 9) % 12) * 16; m->act = -1;
        }
        // At 1x a neutral point lasts 200/100/50 seconds. Social falls
        // on alternate pulses, so it needs no second division on quiet ticks.
        int np = ds_need_interval(o_need, o_rt), phase = frames + i * 9;
        if (np && phase % np == 0) {
            int night = night_now();
            for (int n = 0; n < 6; n++) if (n != 3 && m->need[n] > 4) {
                m->need[n] -= trf_fall(&dtr[i], n, night);
                if (m->need[n] < 4) m->need[n] = 4;
            }
            if (m->need[3] > 4 && phase % (2 * np) == 0) {
                m->need[3] -= trf_fall(&dtr[i], 3, 0);
                if (m->need[3] < 4) m->need[3] = 4;
            }
        }
        if (((frames + i * 9) % 70) == 5 && !m->act_left) {
            if (m->need[2] <= 6) { m->need[2] = 35; m->need[1] = cl100(m->need[1] - 15); if (i == ctl) say("Zzz... passed out!"); life_fear(i, FR_PASS); }
            if (m->need[4] <= 6) { m->need[4] = 60; m->need[5] = cl100(m->need[5] - 25); m->need[1] = cl100(m->need[1] - 10); if (i == ctl) say("Oh no, an accident!"); life_fear(i, FR_WET); } }
    }
    LV = 0; dog_step(frames); ghost_step(frames); LV = keep_lv; if ((frames & 63) == 0) life_tick(); trg_funds(); if ((frames & 7) == 0) trg_tick(frames);
    if (o_rt && !pacing_rt_was) rt_jump = 1;
    pacing_rt_was = o_rt;
    if (o_rt) { if (rt_jump || (frames & 63) == 0) rt_sync(); }
    else if (ds_pacing_minute(&live_pacing, o_day)) {
        minutes++; gt_minute(); if (minutes % 1440 == 0) day_roll();
    }
}
/* Input owns a complete frame, including the frame a screen closes.
 * The editor can opt into simulation, but uses the same active tick and speed. */
static void simulation_advance(int steps, int mode_before, int modal_before) {
    int live = mode_before == M_LIVE && mode == M_LIVE;
    int editor = (mode_before == M_BUY || mode_before == M_BUILD) && mode == mode_before;
    if ((!live && !editor) || mg_ui || (o_pause && (editor || modal_before || live_modal_open()))) return;
    for (int t = 0; t < steps; t++) {
        for (int k = 0; k < speed; k++) {
            int tick = ds_pacing_next(&live_pacing);
            sims_step(tick); if (live) city_step(tick);
        }
        if (live) lot_cross();
    }
}
// ---- smooth shaded 3D: ellipsoids with a colour on every vertex, so a head is round and lit instead of a box ----
static int gox, goy, goz, gcs = 4096, gsn, gres_r = 8, gres_s = 12;   // the model's place and facing (yaw), and how finely to cut a ball
int isq(int v) { if (v <= 0) return 0; int r = v, q = (r + 1) / 2; while (q < r) { r = q; q = (r + v / r) / 2; } return r; }
u16 lit(u16 c, int k) {   // k/16 of the colour (above 16 is brighter)
    int r = (c & 31) * k / 16, g = ((c >> 5) & 31) * k / 16, b = ((c >> 10) & 31) * k / 16;
    return (u16)(RGB15(r > 31 ? 31 : r, g > 31 ? 31 : g, b > 31 ? 31 : b) | BIT(15));
}
static inline void gv(int x, int u, int z) { glVertex3v16(gox + ((x * gcs + z * gsn) >> 12), goy + u, goz + ((z * gcs - x * gsn) >> 12)); }
static int shade_n(int nx, int ny, int nz) {   // light from the front, top and left: 0..16+
    int k = (nx * -1434 + ny * 2253 + nz * 3072) >> 12;   // -4096..4096
    return 8 + (k > 0 ? k * 9 / 4096 : k * 5 / 4096);
}
// an ellipsoid (centre cx,cu,cz; radii; phi p0..p1 from -8192 (bottom) to 8192 (top); around a0..a1: 0 is +x, 8192 is the front +z); taper narrows the lower half
static void ell3(int cx, int cu, int cz, int rx, int ru, int rz, u16 col, int p0, int p1, int a0, int a1, int taper) {
    int R = gres_r, S = gres_s;
    for (int i = 0; i < R; i++) for (int j = 0; j < S; j++) {
        int pp[2] = { p0 + (p1 - p0) * i / R, p0 + (p1 - p0) * (i + 1) / R }, aa[2] = { a0 + (a1 - a0) * j / S, a0 + (a1 - a0) * (j + 1) / S };
        int vx[4], vu[4], vz[4], vk[4];
        for (int k = 0; k < 4; k++) {
            int p = pp[(k == 2 || k == 3) ? 1 : 0], a = aa[(k == 1 || k == 2) ? 1 : 0];
            int cph = cosLerp(p), sph = sinLerp(p), ca = cosLerp(a), sa = sinLerp(a);
            int f = 4096 - (sph < 0 ? taper * (-sph) / 4096 : 0);
            int nx = (cph * ca) >> 12, nz = (cph * sa) >> 12;
            vx[k] = cx + (((rx * nx) >> 12) * f >> 12); vz[k] = cz + (((rz * nz) >> 12) * f >> 12); vu[k] = cu + ((ru * sph) >> 12); vk[k] = shade_n(nx, sph, nz);
        }
        for (int k = 0; k < 4; k++) { glColor(lit(col, vk[k] < 2 ? 2 : vk[k])); gv(vx[k], vu[k], vz[k]); }
        polys += 2;
    }
}
static void disc(int cx, int cu, int cz, int rx, int ru, u16 col, int k) {   // a flat oval facing front (+z), drawn as a fan of quads
    for (int i = 0; i < 6; i++) {
        int a0 = i * 32768 / 6, a1 = (i + 1) * 32768 / 6;
        glColor(lit(col, k)); gv(cx, cu, cz);
        gv(cx + ((rx * cosLerp(a0)) >> 12), cu + ((ru * sinLerp(a0)) >> 12), cz);
        gv(cx + ((rx * cosLerp(a1)) >> 12), cu + ((ru * sinLerp(a1)) >> 12), cz);
        gv(cx + ((rx * cosLerp(a1)) >> 12), cu + ((ru * sinLerp(a1)) >> 12), cz); polys++;
    }
}
static int head_z(int cu, int ru, int rz, int rx, int x, int u) {   // the head's front surface at (x, u)
    int a = x * 1024 / rx, b = (u - cu) * 1024 / ru, v = 1024 * 1024 - a * a - b * b; if (v < 0) v = 0; return rz * isq(v) / 1024;
}
static void hair_do(const Sim *m, int cu, int rx, int ru, int rz, u16 hc) {   // the hair, by style
    int st = hair2d(m->hair); if (st == 5) return;
    ell3(0, cu, 0, rx * 107 / 100, ru * 107 / 100, rz * 107 / 100, hc, 3200, 8192, 0, 32768, 0);               // the cap
    if (st == 0) ell3(0, cu, 0, rx * 108 / 100, ru * 108 / 100, rz * 108 / 100, hc, -800, 3300, 13400, 35900, 0);
    if (st == 1) ell3(0, cu, 0, rx * 112 / 100, ru * 108 / 100, rz * 112 / 100, hc, -5200, 3300, 12400, 36900, 0);
    if (st == 2) for (int k = 0; k < 9; k++) {   // spikes: cones round the crown
        int a = k * 32768 / 9, p = 5200 + (k & 1) * 1400, ca = cosLerp(a), sa = sinLerp(a), cp = cosLerp(p), sp = sinLerp(p);
        int bx = rx * cp / 4096 * ca / 4096, bz = rz * cp / 4096 * sa / 4096, bu = cu + ru * sp / 4096, tx = bx * 13 / 10, tz = bz * 13 / 10, tu = bu + 520;
        for (int q = 0; q < 4; q++) { int a0 = q * 8192, a1 = (q + 1) * 8192; int x0 = bx + 130 * cosLerp(a0) / 4096, z0 = bz + 130 * sinLerp(a0) / 4096, x1 = bx + 130 * cosLerp(a1) / 4096, z1 = bz + 130 * sinLerp(a1) / 4096;
            glColor(lit(hc, 10 + q * 2)); gv(x0, bu, z0); gv(x1, bu, z1); gv(tx, tu, tz); gv(tx, tu, tz); polys++; } }
    if (st == 3) {   // long: a curtain behind and down to the shoulders
        ell3(0, cu, 0, rx * 112 / 100, ru * 108 / 100, rz * 112 / 100, hc, -3800, 3300, 11400, 37900, 0);
        for (int j = 0; j < 12; j++) { int a0 = 13400 + j * (35900 - 13400) / 12, a1 = 13400 + (j + 1) * (35900 - 13400) / 12;
            int rr = rx * 112 / 100, rz2 = rz * 112 / 100, lo = cu - ru * 100 / 100 - 600;
            int x0 = rr * cosLerp(a0) / 4096, z0 = rz2 * sinLerp(a0) / 4096, x1 = rr * cosLerp(a1) / 4096, z1 = rz2 * sinLerp(a1) / 4096;
            glColor(lit(hc, 7 + (j & 1))); gv(x0, cu - ru * 30 / 100, z0); gv(x1, cu - ru * 30 / 100, z1); gv(x1 * 12 / 10, lo, z1 * 12 / 10); gv(x0 * 12 / 10, lo, z0 * 12 / 10); polys += 2; } }
    if (st == 4) {   // braids: strings of beads hanging round the head
        int sr = gres_r, ss = gres_s; gres_r = 4; gres_s = 6;
        for (int k = 0; k < 9; k++) { int a = 11000 + k * (40000 - 11000) / 9, ca = cosLerp(a), sa = sinLerp(a);
            for (int b = 0; b < 6; b++) { int bx = rx * 106 / 100 * ca / 4096, bz = rz * 106 / 100 * sa / 4096; ell3(bx * (100 + b * 3) / 100, cu - ru * 15 / 100 - b * 190, bz * (100 + b * 3) / 100, 95 - b * 7, 120, 95 - b * 7, lit(hc, 11 - b / 2), -8192, 8192, 0, 32768, 0); } }
        gres_r = sr; gres_s = ss; }
}
static void draw_person_model(const Sim *m, int sc, int hat) {   // the sim, as a rounded model, at the current place and facing. sc: size in 1/16 of the portrait size
    (void)hat; u16 sk = skin_of(m), hc = hair_of(m), sh = shirt_of(m);
    int rx = 760, ru = 900, rz = 800, cu = 1250; (void)sc;
    ell3(0, -250, 0, 1300, 560, 640, sh, -8192, 8192, 0, 32768, 0);          // shoulders and chest
    ell3(0, 120, 0, 300, 480, 300, lit(sk, 13), -8192, 8192, 0, 32768, 0);    // neck
    ell3(0, cu, 0, rx, ru, rz, sk, -8192, 8192, 0, 32768, 760);              // head
    ell3(-rx * 97 / 100, cu - 20, -60, 90, 200, 130, lit(sk, 13), -8192, 8192, 0, 32768, 0); ell3(rx * 97 / 100, cu - 20, -60, 90, 200, 130, lit(sk, 13), -8192, 8192, 0, 32768, 0);   // ears
    hair_do(m, cu, rx, ru, rz, hc);
    int zf, ey = cu + 150;
    for (int sd = -1; sd <= 1; sd += 2) {   // eyes
        int ex = sd * 290; zf = head_z(cu, ru, rz, rx, ex, ey) + 14;
        disc(ex, ey, zf, 175, 120, C15(31, 31, 31), 15); disc(ex, ey - 6, zf + 4, 92, 92, m->hcol == 5 ? C15(8, 14, 28) : C15(9, 6, 3), 13); disc(ex, ey - 6, zf + 8, 46, 46, C15(1, 1, 2), 16);
        disc(ex - 30, ey + 28, zf + 12, 22, 22, C15(31, 31, 31), 16);
        disc(ex, ey + 128, zf + 6, 190, 30, lit(hc, 9), 14); disc(ex, ey + 300, zf - 2, 210, 36, lit(hc, 11), 14); }   // lid line and brow
    zf = head_z(cu, ru, rz, rx, 0, cu - 280) + 30; ell3(0, cu - 260, zf - 20, 100, 170, 120, lit(sk, 14), -8192, 8192, 8192 - 9000, 8192 + 9000, 0);   // nose
    zf = head_z(cu, ru, rz, rx, 0, cu - 520) + 10;
    disc(0, cu - 560, zf, 200, 62, C15(22, 7, 8), 14); disc(0, cu - 500, zf + 2, 205, 46, C15(26, 10, 10), 15); disc(0, cu - 528, zf + 4, 170, 10, C15(6, 1, 2), 12);   // lips and the line between
}
// ---- a refined blocky look: boxes with bevelled tops, a light from the front-top and a gradient on every face (still chunky, just richer) ----
static void gq(int x0, int u0, int z0, int x1, int u1, int z1, int x2, int u2, int z2, int x3, int u3, int z3, u16 c, int k0, int k1) {   // k0 at the first two corners, k1 at the last two
    glColor(lit(c, k0)); glVertex3v16(x0, u0, z0); glVertex3v16(x1, u1, z1); glColor(lit(c, k1)); glVertex3v16(x2, u2, z2); glVertex3v16(x3, u3, z3); polys += 2;
}
// a box from (x0,u0,z0) to (x1,u1,z1) (u is up); ti insets the top face (a bevel/taper), bi the bottom
static void gbox(int x0, int u0, int z0, int x1, int u1, int z1, u16 c, int ti, int bi) {
    int bx0 = x0 + bi, bx1 = x1 - bi, bz0 = z0 + bi, bz1 = z1 - bi, tx0 = x0 + ti, tx1 = x1 - ti, tz0 = z0 + ti, tz1 = z1 - ti;
    gq(bx0, u0, bz1, bx1, u0, bz1, tx1, u1, tz1, tx0, u1, tz1, c, 11, 14);   // front
    gq(bx1, u0, bz0, bx0, u0, bz0, tx0, u1, tz0, tx1, u1, tz0, c, 7, 9);     // back
    gq(bx1, u0, bz1, bx1, u0, bz0, tx1, u1, tz0, tx1, u1, tz1, c, 7, 10);    // right
    gq(bx0, u0, bz0, bx0, u0, bz1, tx0, u1, tz1, tx0, u1, tz0, c, 9, 12);    // left (the light side)
    gq(tx0, u1, tz1, tx1, u1, tz1, tx1, u1, tz0, tx0, u1, tz0, c, 16, 16);   // top
}
static void flat(int x0, int u0, int x1, int u1, int z, u16 c, int k) { gq(x0, u0, z, x1, u0, z, x1, u1, z, x0, u1, z, c, k, k); }   // a quad on the front
// flat-coloured chunky models (u is up): bx a box, fq a quad on the front
static void bx(int x0, int u0, int z0, int x1, int u1, int z1, u16 c) { block(x0, z0, x1, z1, -u0, -u1, c, shade(c, 10)); }
static void fq(int x0, int u0, int x1, int u1, int z, u16 c) { qd(x0, -u0, z, x1, -u0, z, x1, -u1, z, x0, -u1, z, c); }
static void beard3d(int bd, u16 hc, u16 sk, int hw, int hz) {
    if (bd == 1) fq(-hw + 60, 60, hw - 60, 560, hz + 4, lit(sk, 10));
    if (bd >= 4) {   // (D61) a full beard in pieces: the jaw, sideburns up to the ears, a moustache over the lip, and a chin that narrows (long: three steps)
        bx(-hw - 20, -60, -hz + 40, hw + 20, 470, hz + 70, hc);
        bx(-hw - 20, 330, -hz + 40, -hw + 150, 760, hz - 160, hc); bx(hw - 150, 330, -hz + 40, hw + 20, 760, hz - 160, hc);
        fq(-300, 470, 300, 580, hz + 78, shade(hc, 5)); fq(-hw + 120, 140, hw - 120, 470, hz + 76, hc);
        if (bd == 5) { bx(-hw + 60, -420, -hz + 120, hw - 60, -60, hz + 90, hc); bx(-hw + 260, -700, -hz + 220, hw - 260, -420, hz + 100, hc); bx(-hw + 440, -900, -hz + 340, hw - 440, -700, hz + 110, hc); }
        else bx(-hw + 200, -240, -hz + 120, hw - 200, -60, hz + 90, hc);
    }
    if (bd == 2 || bd == 3) { fq(-260, 540, 260, 650, hz + 8, hc); fq(-320, 470, -200, 650, hz + 9, hc); fq(200, 470, 320, 650, hz + 9, hc); fq(-90, 500, 90, 560, hz + 10, shade(hc, 6)); }
    if (bd == 3) { bx(-170, 20, hz - 80, 170, 480, hz + 70, hc); bx(-100, -140, hz - 40, 100, 20, hz + 80, hc); }
}
static int sq_q, fq4[SIM_MAX], sb_sc = 100;
ITCM_CODE static void sb(int ox, int oz, int lx0, int lu0, int lz0, int lx1, int lu1, int lz1, u16 c) {   // a part in the sim's own frame (z = front), turned to face where it walks
    int ax, az, bx2, bz; lx0 = lx0 * sb_sc / 100; lx1 = lx1 * sb_sc / 100; lu0 = lu0 * sb_sc / 100; lu1 = lu1 * sb_sc / 100; lz0 = lz0 * sb_sc / 100; lz1 = lz1 * sb_sc / 100;
    switch (sq_q & 3) { case 1: ax = lz0; az = -lx0; bx2 = lz1; bz = -lx1; break; case 2: ax = -lx0; az = -lz0; bx2 = -lx1; bz = -lz1; break; case 3: ax = -lz0; az = lx0; bx2 = -lz1; bz = lx1; break; default: ax = lx0; az = lz0; bx2 = lx1; bz = lz1; }
    bx(ox + (ax < bx2 ? ax : bx2), lu0, oz + (az < bz ? az : bz), ox + (ax < bx2 ? bx2 : ax), lu1, oz + (az < bz ? bz : az), c);
}
// (D62) HAIR FROM THE PS1'S PIECES: each piece of a style (ds_hair.h) is a box that may narrow towards the top and the bottom, drawn as five shaded faces.
// (ox, oz, q, sc place it like sb(); hwx/hwz/ht size the head; hu is the crown's height.) Hanging ends (F_HTP) narrow to points, a bun or knot is just another piece.
static void hp_emit(const HP *p, int mir, int ox, int oz, int q, int sc, int hwx, int hwz, int hu, int ht, u16 hc) {
    int x0 = p->x0, x1 = p->x1, y0 = p->y0, y1 = p->y1, z0 = p->z0, z1 = p->z1, fl = p->fl, ti = p->in >> 4, bi = (p->in & 15) + ((fl & F_HTP) ? 4 : 0);
    if (mir) { int t = x0; x0 = -x1; x1 = -t; }
    { int lim = ((x1 - x0 < z1 - z0 ? x1 - x0 : z1 - z0) - 1) / 2; if (lim < 0) lim = 0; if (ti > lim) ti = lim; if (bi > lim) bi = lim; }
    int X[8], U[8], Z[8];
    for (int k = 0; k < 4; k++) {
        int tx = (k & 1) ? x1 - ti : x0 + ti, tz = (k & 2) ? z1 - ti : z0 + ti, bx_ = (k & 1) ? x1 - bi : x0 + bi, bz_ = (k & 2) ? z1 - bi : z0 + bi;
        int lx[2] = { tx * hwx / 32, bx_ * hwx / 32 }, lz[2] = { tz * hwz / 32, bz_ * hwz / 32 }, lu[2] = { hu - y0 * ht / 64, hu - y1 * ht / 64 };
        for (int h = 0; h < 2; h++) { int a = lx[h] * sc / 100, c = lz[h] * sc / 100, rx, rz;
            switch (q & 3) { case 1: rx = c; rz = -a; break; case 2: rx = -a; rz = -c; break; case 3: rx = -c; rz = a; break; default: rx = a; rz = c; }
            X[h * 4 + k] = ox + rx; Z[h * 4 + k] = oz + rz; U[h * 4 + k] = lu[h] * sc / 100; } }
    u16 tc = (fl & F_HDK) ? shade(hc, 6) : (fl & F_HLT) ? shade(hc, 11) : hc;
    #define HV(k) X[k], -U[k], Z[k]
    #define HQ(a, b, c, d, col) qd(HV(a), HV(b), HV(c), HV(d), col)
    if (!(fl & F_HNB)) HQ(4, 5, 1, 0, shade(tc, 7));          // back -z
    if (!(fl & F_HNS)) { HQ(5, 7, 3, 1, shade(tc, 6)); HQ(6, 4, 0, 2, shade(tc, 6)); }   // +x, -x
    if (!(fl & F_HNF)) HQ(7, 6, 2, 3, tc);                    // front +z
    if (!(fl & F_HNT)) HQ(0, 1, 3, 2, shade(tc, 10));         // top
    if (fl & F_HBO) HQ(6, 7, 5, 4, shade(tc, 5));             // underneath
    #undef HQ
    #undef HV
}
static void hair_pieces(int h, int stg, int ox, int oz, int q, int sc, int hwx, int hwz, int hu, int ht, u16 hc) {   // a whole style (stage 0: the baby's tuft)
    if (h % NHAIRD == 5) return;
    const HP *pc; int n;
    if (stg == 0) { pc = hp_baby; n = (int)(sizeof hp_baby / sizeof(HP)); hc = shade(hc, 11); } else { const HStyleD *hs = &hdstyle[DS2PS[h % NHAIRD]]; pc = hs->p; n = hs->n; }
    for (int i = 0; i < n; i++) { hp_emit(&pc[i], 0, ox, oz, q, sc, hwx, hwz, hu, ht, hc); if (pc[i].fl & F_HM) hp_emit(&pc[i], 1, ox, oz, q, sc, hwx, hwz, hu, ht, hc); }
}
// (D67) HATS (Create-a-Sim's Hair > Hat): a few boxes on the crown. mode 0 draws in a sim's own frame (sb), mode 1 on the Create-a-Sim figure (bx); hw, hz: half width and depth of the head, top: its top, ht: its height
static void hat_box(int m, int ox, int oz, int x0, int u0, int z0, int x1, int u1, int z1, u16 c) { if (m) bx(x0, u0, z0, x1, u1, z1, c); else sb(ox, oz, x0, u0, z0, x1, u1, z1, c); }
static void hat_draw(int h, int m, int ox, int oz, int hw, int hz, int top, int ht) {
    const u16 RD = C15(26, 6, 6), BL = C15(8, 12, 28), BK = C15(3, 3, 5), WH = C15(31, 31, 31), PK = C15(31, 12, 22), YL = C15(31, 26, 6), GD = C15(31, 25, 4);
    #define HB(a, b, c, d, e, f, g) hat_box(m, ox, oz, a, b, c, d, e, f, g)
    switch (h) {
    case 1: HB(-hw - hw / 14, top - ht * 22 / 100, -hz - hz / 14, hw + hw / 14, top + ht * 10 / 100, hz + hz / 14, RD); HB(-hw, top - ht * 20 / 100, hz, hw, top - ht * 13 / 100, hz + hz * 9 / 10, C15(18, 3, 4)); break;
    case 2: HB(-hw - hw / 12, top - ht * 36 / 100, -hz - hz / 12, hw + hw / 12, top + ht * 14 / 100, hz + hz / 12, BL); HB(-hw - hw / 8, top - ht * 38 / 100, -hz - hz / 8, hw + hw / 8, top - ht * 26 / 100, hz + hz / 8, C15(5, 8, 22)); HB(-hw / 6, top + ht * 14 / 100, -hz / 6, hw / 6, top + ht * 30 / 100, hz / 6, WH); break;
    case 3: HB(-hw - hw * 3 / 10, top - ht * 6 / 100, -hz - hz * 3 / 10, hw + hw * 3 / 10, top + ht * 4 / 100, hz + hz * 3 / 10, BK); HB(-hw * 8 / 10, top, -hz * 8 / 10, hw * 8 / 10, top + ht * 80 / 100, hz * 8 / 10, BK); HB(-hw * 82 / 100, top + ht * 4 / 100, -hz * 82 / 100, hw * 82 / 100, top + ht * 14 / 100, hz * 82 / 100, C15(24, 4, 6)); break;
    case 4: HB(-hw * 6 / 10, top - ht * 4 / 100, -hz * 6 / 10, hw * 6 / 10, top + ht * 22 / 100, hz * 6 / 10, PK); HB(-hw * 4 / 10, top + ht * 22 / 100, -hz * 4 / 10, hw * 4 / 10, top + ht * 42 / 100, hz * 4 / 10, YL); HB(-hw * 2 / 10, top + ht * 42 / 100, -hz * 2 / 10, hw * 2 / 10, top + ht * 62 / 100, hz * 2 / 10, PK); HB(-hw / 10, top + ht * 62 / 100, -hz / 10, hw / 10, top + ht * 72 / 100, hz / 10, WH); break;
    case 5: HB(-hw - hw / 20, top - ht * 2 / 100, -hz - hz / 20, hw + hw / 20, top + ht * 16 / 100, hz + hz / 20, GD);
        for (int s = -1; s <= 1; s++) HB(s * hw * 7 / 10 - hw / 8, top + ht * 16 / 100, -hz / 8, s * hw * 7 / 10 + hw / 8, top + ht * 32 / 100, hz / 8, GD);
        HB(-hw / 12, top + ht * 4 / 100, hz + hz / 20, hw / 12, top + ht * 12 / 100, hz + hz / 20 + hz / 14, RD); break;
    default: break; }
    #undef HB
}
// (D39) A SIM'S MODEL IS RECORDED ONCE (for its looks, its stride and its detail) round its own feet, facing +z, and each frame placed and turned by one matrix (lighting turns with it)
#define SML_N 24
#define SML_W 3200
/* Both fields fit in 16 bits (the list has at most SML_W words). Keep the
 * existing cache footprint while storing its actual emitted geometry cost. */
typedef struct { u32 key, used; u16 n, triangles; u32 w[SML_W]; } SimL;
static SimL sml[SML_N] __attribute__((aligned(32))); static int sml_next; static volatile int sml_miss, sml_maxn, sml_full; static u32 gf_serial = 8;
static void sim_emit(const SimL *e, int x, int y, int z, int q) {   // into the list being recorded: push, turn by q quarters and move to x,y,z, the model, pop
    static const s8 RC[4][4] = { { 1, 0, 0, 1 }, { 0, -1, 1, 0 }, { -1, 0, 0, -1 }, { 0, 1, -1, 0 } };   // (m00 m02 m20 m22: as sb() turns a part)
    if (gxn + (gf_rec?0:e->n) + 40 > gx_cap) { gx_full = 1; return; }
    gx_c0(0x11); gx_c1(0x10, 2); gx_id(0x19); const s8 *r = RC[q & 3];
    u32 *o = &gxb[gxn]; o[0] = (u32)(r[0] * 4096); o[1] = 0; o[2] = (u32)(r[1] * 4096); o[3] = 0; o[4] = 4096; o[5] = 0; o[6] = (u32)(r[2] * 4096); o[7] = 0; o[8] = (u32)(r[3] * 4096); o[9] = (u32)x; o[10] = (u32)y; o[11] = (u32)z;
    if (em_R) for (int k = 0; k < 9; k++) o[k] = (u32)em_R[k];   // (D44: the rider on the board turns freely)
    gxn += 12;
    gx_c1(0x10, 1); if (gf_rec) { gf_cut(); gf_add(e->w, e->n); } else { gxk = 4; memcpy(&gxb[gxn], e->w, (size_t)e->n * 4); gxn += e->n; }   // (the model goes as a piece of its own: no copying)
    polys += e->triangles;
    gxk = 4; gx_lv = 0; gx_mat = gx_nrm = gx_col = ~0u;gx_txp=-2; gx_c1(0x12, 1);
}
/* A requested action becomes a gesture only after its actual arrival.
 * Catalog action labels are the same ones displayed to the player. */
static int sim_task_pose(const Sim *m,int lod,int moving,int ride) {
    if(lod||moving||ride||m->act_left<=0)return BT_IDLE;
    if(m->act==OUT_DS_ACTION)return outing_task(m->act_amt);
    const char *lab=m->act_obj>=0&&m->act_obj<nobj?IT_OF(&objs[m->act_obj])->lab:0;
    if(m->act==0)return lab&&(!strcmp(lab,"Cook")||!strcmp(lab,"Bake"))?BT_COOK:BT_EAT;
    if(m->act==3||m->act==103)return BT_TALK;
    if(m->act==1&&lab){if(!strcmp(lab,"Read"))return BT_READ;if(!strcmp(lab,"Use Computer"))return BT_WORK;}
    if(m->act==5&&lab&&(!strcmp(lab,"Wash Hands")||!strcmp(lab,"Wash")))return BT_WASH;
    return BT_IDLE;
}
static void sim3d(int i, int yaw) {
#ifdef HAIRALL
    sims[i].hair = (u8)HAIRALL;   // (test builds: -DHAIRALL=n gives every sim that style)
#endif
    const Sim *m = &sims[i]; (void)yaw; int P[PMN]; eff_pm(m->pm, P); int stg = stage_of(m->age); sb_sc = STSC[stg]; int lod = i != ctl && (abs(m->x * 2 * T / 16 - GN * T + T - camx) + abs(m->y * 2 * T / 16 - GN * T + T - camz) > 2400); if (stg < 3) { P[8] += (3 - stg) * 24; P[9] += (3 - stg) * 24; }
    if (o_sty == 1) { P[14] -= 8; P[15] -= 6; P[24] -= 8; P[25] -= 6; P[20] += 8; P[22] += 10; P[23] -= 4; P[16] += 14; P[9] -= 10; P[26] += 4; } else if (o_sty == 2) { P[14] += 12; P[15] += 10; P[24] += 12; P[22] -= 8; P[8] += 10; }
    int mv = m->tx != m->x || m->ty != m->y, ride = i == ctl && on_board; if (ride) mv = 0;
    if (mv) { int dx = (m->wx != m->x || m->wy != m->y) ? m->wx - m->x : m->tx - m->x, dy = (m->wx != m->x || m->wy != m->y) ? m->wy - m->y : m->ty - m->y; fq4[i] = (dx * dx >= dy * dy) ? (dx > 0 ? 1 : 3) : (dy > 0 ? 0 : 2); }
    sq_q = fq4[i];
    int x = ride ? sk_x3 : m->x * 2 * T / 16 - GN * T + T, z = ride ? sk_z3 : m->y * 2 * T / 16 - GN * T + T;
    u16 sk = skin_of(m), hc = stg == 5 ? C15(25, 25, 26) : hair_of(m), sh = shirt_of(m), pants = stg < 2 ? C15(24, 24, 28) : stg == 2 ? C15(8, 12, 22) : PANTC[csx[i].pants % 6], skd = shade(sk, 7);
    int hw = 100 + (P[8] - 50) / 2, ht = 200 + (P[9] - 50) / 2, lh = 320 + (P[22] - 50) * 2 + (P[26] - 50) * 3, base = 630 + (P[15] - 50) * 2 + (P[22] - 50) * 2 + (P[26] - 50) * 5,
        sw = 135 + (P[14] - 50), at = 50 + (P[21] - 50) / 2, lt = 90 + (P[23] - 50) / 2, bz = 85 + (P[24] - 50) * 2, al = 250 + (P[20] - 50) * 2, hb = base + 30;
    DsStride step = ds_stride(m->x, m->y, sq_q, mv);
    int sw_l = step.swing, rise = abs(step.lift) / 3;
    lh += rise; base += rise; hb += rise;
    unsigned pose_tick = mode == M_LIVE ? live_pacing.ticks : (unsigned)gframes;
    int fx_e = lod ? 0 : expr_of(m), fx_b = lod || fx_e == EX_SLEEP ? 0 : (pose_tick + i * 41) % 130 < 5, fx_t = !lod && (m->act >= 100 || m->act == 3) && ((pose_tick >> 3) & 1);   // (D55) mood, blink, talking: part of the cached model's key
    int task=sim_task_pose(m,lod,mv,ride);unsigned task_phase=task?bore_task_phase(pose_tick,(unsigned)i):0;
    if(task==BT_TALK && m->act_left>0 && m->tgt>=0 && m->tgt<nsim &&
       sims[m->tgt].tgt==i && sims[m->tgt].act_left>0 &&
       ((m->act==3 && sims[m->tgt].act==103) || (m->act==103 && sims[m->tgt].act==3))){
        // Share the native speaking beat without adding DS sprite variants.
        int speaking=bore_chat_gesture(pose_tick,i<m->tgt?CHAT_FIRST:CHAT_SECOND)>0;
        fx_t=fx_t && speaking;
        task_phase=speaking;
    }
    SimL *se = 0; int cached = 0, ox = x, oz = z, oq = sq_q, ogy = gy_off, model_start = polys; u32 *sb_ = 0; int sn_ = 0, sh_ = 0, sk_ = 0, sc_ = 0;
    int saved_full=gx_full,saved_tx=tx_want,saved_tp=gx_txp;
    u32 sm_ = 0, snm_ = 0, scl_ = 0;
    if (gxb && dpass == 2) {   // (D39) the cached model: the key is everything its shape and colours come from
        u32 key = 2166136261u; for (int q = 0; q < PMN; q++) key = (key ^ (u32)P[q]) * 16777619u;
        key = (key ^ (u32)(fx_e | fx_b << 4 | fx_t << 5 | 1 << 6)) * 16777619u; key = (key ^ (u32)(stg | lod << 3 | (u32)m->hair << 4 | (u32)m->beard << 9 | (u32)lit_on << 13 | (u32)csx[i].hat << 14)) * 16777619u; key = (key ^ ((u32)sk | (u32)hc << 16)) * 16777619u; key = (key ^ ((u32)sh | (u32)pants << 16)) * 16777619u; key = (key ^ (u32)step.pose) * 16777619u; key = (key ^ ((u32)task*2u+task_phase)) * 16777619u;
        for (int q = 0; q < SML_N; q++) if (sml[q].key == key && sml[q].n) { se = &sml[q]; cached = 1; break; }
        if(!se){for(int t=0;t<SML_N;t++){SimL *candidate=&sml[sml_next];sml_next=(sml_next+1)%SML_N;if(!candidate->n||gf_serial-candidate->used>2){se=candidate;break;}}}
        if(se&&!cached){ // no free entry: draw directly rather than overwrite a queued model
            se->key = key; se->n = 0; sml_miss++;
            sb_ = gxb; sn_ = gxn; sh_ = gxh; sk_ = gxk; sc_ = gx_cap; sm_ = gx_mat; snm_ = gx_nrm; scl_ = gx_col; gx_begin(se->w, SML_W); x = 0; z = 0; sq_q = 0; gy_off = 0; } }
    // Cache models at the origin. Apply the same terrain offset exactly
    // once for display lists, direct draws and the low-budget silhouette.
    int lift=mode==M_CAS?0:actor_lift(m->x,m->y,slv[i]);
    if(!se)gy_off=ogy-lift;
    if (!cached) {
    // legs, shoes, belt
    for (int sd = -1; sd <= 1; sd += 2) { int lx0 = sd > 0 ? 8 : -8 - lt, lx1 = sd > 0 ? 8 + lt : -8, o = sd * sw_l;
        int up = sd * step.lift > 0 ? sd * step.lift : 0;
        sb(x, z, lx0, up, -60 + o, lx1, 55 + up, 110 + o, C15(5, 4, 4));
        sb(x, z, lx0, 55 + up, -50 + o / 2, lx1, lh, 60 + o / 2, pants); }
    sb(x, z, -sw - 4, lh - 10, -89, sw + 4, lh + 40, bz + 4, C15(6, 4, 2)); sb(x, z, -18, lh - 6, bz + 4, 18, lh + 34, bz + 9, C15(30, 26, 8));
    // torso with a collar, neck, shoulders
    sb(x, z, -sw, lh + 40, -85, sw, base, bz, sh); sb(x, z, -sw - 6, base - 70, -90, sw + 6, base, bz + 6, shade(sh, 9));
    sb(x, z, -42, base - 55, bz + 2, 42, base + 2, bz + 8, skd); sb(x, z, -40, base, -40, 40, base + 40, 40, skd);
    // arms: same three boxes per arm; raise the forearm/hand for active tasks.
    for (int sd = -1; sd <= 1; sd += 2) { int ax0 = sd > 0 ? sw : -sw - at, ax1 = sd > 0 ? sw + at : -sw, o = -sd * sw_l;
        BoreArm hand=bore_task_arm(task,task_phase,sd>0);
        int lift=hand.lift*al/250 + abs(o)/4, reach=hand.reach*al/250;
        o = o / 2;
        sb(x,z,ax0,base-al*45/100,-at+o,ax1,base-10,at+o,sh);
        sb(x,z,ax0+4,base-al+lift,-at+4+o,ax1-4,base-al*45/100,at-4+o+reach,sk);
        sb(x,z,ax0+2,base-al-45+lift,-at+2+o+reach,ax1-2,base-al+lift,at+4+o+reach,sk);
    }
    // head
    sb(x, z, -hw, hb, -hw, hw, hb + ht, hw, sk); sb(x, z, -hw - 16, hb + ht * 35 / 100, -22, -hw, hb + ht * 65 / 100, 40, skd); sb(x, z, hw, hb + ht * 35 / 100, -22, hw + 16, hb + ht * 65 / 100, 40, skd);
    hair_pieces(m->hair, stg, x, z, sq_q, sb_sc, hw, hw, hb + ht, ht, hc);   // (D62) the PS1's hair pieces
    if (csx[i].hat) hat_draw(csx[i].hat, 0, x, z, hw, hw, hb + ht, ht);   // (D67) the hat
    if (!lod) { int ex = 40 + (P[2] - 50) / 2, ey = hb + ht * 55 / 100, es = 28 + (P[16] - 50) / 4, f = hw, xe = fx_e, shut = xe == EX_SLEEP || fx_b;   // (D55) the face: mood, blink, talking
      const u16 WH = C15(31, 31, 31), DK = C15(8, 1, 2), LPc = C15(21, 7, 8), LPh = C15(26, 12, 12); int eh = xe == EX_SCARED ? 12 : 0, bt = (P[6] - 50) / 4, rise = 0;
      if (xe == EX_SAD || xe == EX_TIRED) bt += 14; else if (xe == EX_ANGRY) bt -= 16; else if (xe == EX_SCARED) { bt += 12; rise = 14; } else if (xe == EX_HAPPY || xe == EX_LOVE) rise = 8;
      for (int sd = -1; sd <= 1; sd += 2) { int c0 = sd * ex, xi0 = sd < 0 ? c0 : c0 - es - 6, xi1 = sd < 0 ? c0 + es + 6 : c0, xo0 = sd < 0 ? c0 - es - 6 : c0, xo1 = sd < 0 ? c0 : c0 + es + 6;   // (inner and outer halves of the brow)
        if (shut) { sb(x, z, c0 - es - 4, ey - 6, f, c0 + es + 4, ey + 8, f + 6, shade(sk, 7)); sb(x, z, c0 - es - 2, ey - 6, f + 6, c0 + es + 2, ey + 2, f + 8, C15(3, 2, 2)); }
        else { sb(x, z, c0 - es - 4, ey - 24 - eh, f, c0 + es + 4, ey + 26 + eh, f + 6, WH);
            u16 ic = xe == EX_LOVE ? C15(30, 5, 10) : m->hcol == 5 ? C15(8, 14, 28) : C15(7, 5, 3);
            sb(x, z, c0 - 14, ey - 22, f + 4, c0 + 14, ey + 24, f + 10, ic); sb(x, z, c0 - (xe == EX_SCARED ? 4 : 6), ey - (xe == EX_SCARED ? 6 : 12), f + 8, c0 + (xe == EX_SCARED ? 4 : 6), ey + (xe == EX_SCARED ? 6 : 12), f + 12, C15(1, 1, 2));
            sb(x, z, c0 - 14, ey + 6, f + 10, c0 - 6, ey + 14, f + 13, WH);   // the glint
            if (xe == EX_TIRED || xe == EX_BORED) sb(x, z, c0 - es - 5, ey + 2, f, c0 + es + 5, ey + 28, f + 15, shade(sk, 8));   // the lid, half down
            else if (xe == EX_ANGRY) { sb(x, z, xi0 - (sd < 0 ? 4 : 0), ey + 2, f, xi1 + (sd < 0 ? 0 : 4), ey + 30, f + 15, shade(sk, 8)); sb(x, z, xo0, ey + 14, f, xo1, ey + 28, f + 15, shade(sk, 8)); }
            if (xe == EX_TIRED) sb(x, z, c0 - es, ey - 38, f, c0 + es, ey - 28, f + 3, shade(sk, 6));   // a bag under the eye
            if (xe == EX_SAD) sb(x, z, c0 + sd * (es - 6), ey - 66, f, c0 + sd * (es - 6) + 8, ey - 30, f + 4, C15(14, 22, 31)); }   // a tear
        { int by = ey + 36 + (P[7] - 50) / 3 + rise; sb(x, z, xo0, by, f, xo1, by + 14, f + 7, shade(hc, 7)); sb(x, z, xi0, by + bt, f, xi1, by + bt + 14, f + 7, shade(hc, 7)); }
        if (xe == EX_LOVE) sb(x, z, c0 - es, ey - 62, f, c0 + es, ey - 40, f + 3, C15(31, 14, 17)); }   // blush
      sb(x, z, -16 - (P[4] - 50) / 4, ey - 70, f, 16 + (P[4] - 50) / 4, ey - 6, f + 28 + (P[5] - 50) / 4, shade(sk, 8));
      int mw = 36 + (P[0] - 50) / 2, my = ey - 100 + (50 - P[1]) / 3, lp = 16 + (P[17] - 50) / 6;   // the mouth by mood (talking opens it)
      if (fx_t && xe != EX_SLEEP && xe != EX_SCARED && xe != EX_TIRED) { sb(x, z, -mw * 2 / 3, my - 14, f, mw * 2 / 3, my + lp, f + 5, DK); sb(x, z, -mw * 2 / 3, my + lp - 2, f, mw * 2 / 3, my + lp + 4, f + 7, LPc); sb(x, z, -mw * 2 / 3, my - 18, f, mw * 2 / 3, my - 12, f + 7, LPc); }
      else switch (xe) {
        case EX_HAPPY: case EX_LOVE: sb(x, z, -mw, my + 8, f, mw, my + 24, f + 4, DK); sb(x, z, -mw + 10, my + 10, f + 4, mw - 10, my + 24, f + 7, WH); sb(x, z, -mw + 10, my, f, mw - 10, my + 10, f + 6, LPc); sb(x, z, -mw - 6, my + 8, f, -mw + 12, my + 26, f + 6, LPc); sb(x, z, mw - 12, my + 8, f, mw + 6, my + 26, f + 6, LPc); break;
        case EX_SAD: sb(x, z, -mw + 8, my + 4, f, mw - 8, my + 4 + lp, f + 6, LPc); sb(x, z, -mw, my - 10, f, -mw + 14, my + 12, f + 6, LPc); sb(x, z, mw - 14, my - 10, f, mw, my + 12, f + 6, LPc); break;
        case EX_ANGRY: sb(x, z, -mw, my + 2, f, mw, my + 14, f + 6, C15(14, 3, 5)); sb(x, z, -mw + 6, my + 8, f + 6, mw - 6, my + 12, f + 8, WH); sb(x, z, -mw, my - 6, f, -mw + 10, my + 4, f + 6, C15(14, 3, 5)); sb(x, z, mw - 10, my - 6, f, mw, my + 4, f + 6, C15(14, 3, 5)); break;
        case EX_TIRED: case EX_SCARED: { int ww = xe == EX_SCARED ? mw * 2 / 3 : mw / 2, hh = xe == EX_SCARED ? 22 : 26; sb(x, z, -ww, my - hh, f, ww, my + 20, f + 5, DK); sb(x, z, -ww - 6, my - hh - 4, f, ww + 6, my - hh + 4, f + 7, LPc); sb(x, z, -ww - 6, my + 16, f, ww + 6, my + 24, f + 7, LPc); sb(x, z, -ww - 6, my - hh, f, -ww, my + 20, f + 7, LPc); sb(x, z, ww, my - hh, f, ww + 6, my + 20, f + 7, LPc); break; }
        case EX_BORED: sb(x, z, -mw / 3 + 8, my, f, mw * 2 / 3 + 8, my + lp - 4, f + 6, LPc); break;
        case EX_SLEEP: sb(x, z, -mw / 2, my + 2, f, mw / 2, my + 14, f + 5, C15(17, 6, 7)); break;
        default: sb(x, z, -mw, my, f, mw, my + lp, f + 6, LPc); sb(x, z, -mw + 6, my + 15, f, mw - 6, my + 22, f + 5, LPh); }
      if (m->beard == 1) sb(x, z, -hw + 8, hb, f - 4, hw - 8, ey - 60, f + 8, lit(sk, 10));   // stubble
      else if (m->beard) {   // (D61) real beards in pieces round the mouth: moustache with drooping ends, goatee chin, full jaw with cheeks, long beard in steps
        u16 bc = shade(hc, 8); int bd = m->beard, my2 = ey - 100 + (50 - P[1]) / 3;
        sb(x, z, -mw - 18, my2 + 20, f, mw + 18, my2 + 46, f + 9, bc);   // the moustache
        sb(x, z, -mw - 26, my2 - 4, f, -mw - 12, my2 + 24, f + 8, bc); sb(x, z, mw + 12, my2 - 4, f, mw + 26, my2 + 24, f + 8, bc);   // its ends droop
        if (bd == 3) { sb(x, z, -mw / 2, hb, f - 4, mw / 2, my2 - 6, f + 10, bc); sb(x, z, -mw / 4, hb - 30, f - 2, mw / 4, hb, f + 8, bc); }   // goatee
        if (bd >= 4) {
            sb(x, z, -hw + 6, hb, f - 4, hw - 6, my2 - 12, f + 8, bc);   // the jaw under the mouth
            sb(x, z, -hw + 4, my2 - 12, f - 4, -mw - 26, ey + 10, f + 8, bc); sb(x, z, mw + 26, my2 - 12, f - 4, hw - 4, ey + 10, f + 8, bc);   // the cheeks, up to the ears
            sb(x, z, -mw - 26, my2 - 12, f, -mw + 4, my2 + 4, f + 9, bc); sb(x, z, mw - 4, my2 - 12, f, mw + 26, my2 + 4, f + 9, bc);   // round the corners of the mouth
            if (bd == 5) { sb(x, z, -hw + 30, hb - 70, f - 6, hw - 30, hb, f + 10, bc); sb(x, z, -hw + 80, hb - 140, f - 8, hw - 80, hb - 70, f + 10, bc); sb(x, z, -hw + 130, hb - 200, f - 10, hw - 130, hb - 140, f + 10, bc); } } } }
    }
    if (se) { se->used = gf_serial; if (!cached) { se->n = gx_full ? 0 : gxn;
        se->triangles = se->n ? (u16)(polys - model_start) : 0;
        /* Recording is not a second draw. Charge exactly once when the
         * cached list is submitted, on both misses and subsequent hits. */
        polys = model_start;
        if (gx_full) sml_full++; if (se->n > sml_maxn) sml_maxn = se->n; DC_FlushRange(se->w, (u32)se->n * 4); gxb = sb_; gxn = sn_; gxh = sh_; gxk = sk_; gx_cap = sc_; gx_mat = sm_; gx_nrm = snm_; gx_col = scl_; gx_full=saved_full;tx_want=saved_tx;gx_txp=saved_tp;gx_lv=0;gy_off = ogy; x = ox; z = oz; sq_q = oq; }
        if (ride) em_R = sk_Rm;   // (D44) side on to the board (skate_frame turns it)
        if(se->n)sim_emit(se,ox,-ogy+lift-(ride?board_lift*12/5+80-sk_cr:0),oz,oq);
        else { // valid low-cost silhouette on a cache miss that exceeds its slot
            gy_off=ogy-lift;tx_want=-1;gx_lv=0;
            sb(ox,oz,-100,0,-65,100,lh,65,pants);
            sb(ox,oz,-sw,lh,-bz,sw,base,bz,sh);
            sb(ox,oz,-hw,base,-hw,hw,base+ht,hw,sk);
            tx_want=saved_tx;
        }
        em_R=0;
        gy_off=ogy;
        if (ride) skate_draw_board(-ogy+lift); }
    gy_off=ogy-lift;
    if (i == ctl) { int py = (hb + ht + 190) * sb_sc / 100; sb_sc = 100; sq_q = 0; bx(x - 40, py, z - 40, x + 40, py + 120, z + 40, C15(6, 30, 6)); bx(x - 30, py - 90, z - 30, x + 30, py, z + 30, C15(5, 22, 5)); }
    gy_off=ogy;
}
// ---- Create-a-Sim: the head on the top screen, the choices on the bottom ----
static int cas_body, cas_ex_hold;   // 1 when the Body sliders are showing: the camera pulls back to show the whole figure
static void draw_head(int yaw) {
    (void)yaw; const Sim *m = &sims[0]; u16 sk = skin_of(m), hc = hair_of(m), sh = shirt_of(m); int p[PMN]; eff_pm(m->pm, p);
    int hw = (m->fc == 1 ? 780 : 700) + (p[8] - 50) * 4, ht = (m->fc == 2 ? 1700 : 1500) + (p[9] - 50) * 6, hz = 700;
    int nl = (p[18] - 50) * 6, nw = 300 + (p[19] - 50) * 4, sw = 1150 + (p[14] - 50) * 8, th = 2200 + (p[15] - 50) * 20 + (p[26] - 50) * 12, bz = 450 + (p[24] - 50) * 6;
    int at = 350 + (p[21] - 50) * 4, al = 2200 + (p[20] - 50) * 20 + (p[26] - 50) * 8, hp = sw * 8 / 10 + (p[25] - 50) * 6, lh = 2800 + (p[22] - 50) * 25 + (p[26] - 50) * 20, lt = 300 + (p[23] - 50) * 4;
    int yt = -1000 - nl, yb = yt - th; u16 pants = PANTC[csx[0].pants % 6];
    bx(-sw, yt, -520, sw, -300 - nl, 520, sh);                                    // shoulders
    bx(-sw * 8 / 10, yb, -450, sw * 8 / 10, yt, bz, sh);                          // torso (belly pushes the front out)
    bx(-sw - at, yt - al, -at, -sw, -300 - nl, at, sh); bx(sw, yt - al, -at, sw + at, -300 - nl, at, sh);   // arms
    bx(-sw - at, yt - al - 300, -at, -sw, yt - al, at, sk); bx(sw, yt - al - 300, -at, sw + at, yt - al, at, sk);   // hands
    bx(-hp, yb - 400, -430, hp, yb, bz, pants);                                   // hips
    bx(-hp, yb - 400 - lh, -lt, -40, yb - 400, lt, pants); bx(40, yb - 400 - lh, -lt, hp, yb - 400, lt, pants);   // legs
    bx(-hp, yb - 560 - lh, -lt, -40, yb - 400 - lh, lt + 250, C15(4, 4, 6)); bx(40, yb - 560 - lh, -lt, hp, yb - 400 - lh, lt + 250, C15(4, 4, 6));   // shoes
    { int fy = yb - 560 - lh; bx(-1700, fy - 160, -1700, 1700, fy, 1700, C15(27, 29, 31)); bx(-1900, fy - 340, -1900, 1900, fy - 160, 1900, C15(19, 23, 29)); }   // (D67) the round white stand of the 3DS's creator
    bx(-nw, -330 - nl, -nw, nw, 20, nw, shade(sk, 7));                            // neck
    int hwj = hw + (p[10] - 50) * 3, ch = (p[11] - 50) * 6;
    bx(-hw, 0, -hz, hw, ht, hz, sk);                                              // head
    if (hwj > hw) bx(-hwj, 0, -hz * 9 / 10, hwj, ht * 3 / 10, hz * 9 / 10, sk);   // wide jaw
    if (ch > 0) bx(-hwj * 8 / 10, -ch, -hz * 8 / 10, hwj * 8 / 10, 40, hz * 8 / 10, sk);   // long chin
    { int es = 100 + (p[12] - 50) * 2, eh = ht * 4 / 10 + (p[13] - 50) * 4, ez = ht * 15 / 100 + (p[12] - 50) * 3;
      bx(-hw - es, eh - ez, -90, -hw, eh + ez, 160, shade(sk, 7)); bx(hw, eh - ez, -90, hw + es, eh + ez, 160, shade(sk, 7)); }   // ears
    int xe = ((cas_step == CS_LOOKS && cas_sub > 0) || cas_ex_hold) ? EX_NEU : (int)((vbl_n / 200) % EX_N); if (xe == EX_SLEEP) xe = EX_HAPPY;   // (D55) the head shows the moods in turn while you pick, and stays neutral while you edit a feature (D67: never asleep)
#ifdef DSTEST
    if (test_ex >= 1 && test_ex <= EX_N) xe = test_ex - 1;
#endif
    int blink = xe != EX_SLEEP && (vbl_n % 170) < 7;
    int eu = ht * 6 / 10 + (p[3] - 50) * 5, er = (m->fc == 3 ? 125 : 88) + (p[16] - 50), ew = 185 + (p[16] - 50) * 2, zb = m->beard >= 4 ? 80 : 0;   // eyes
    if (xe == EX_SCARED) er += 40;
    int btl = (p[6] - 50) * 2, brise = 0; if (xe == EX_SAD || xe == EX_TIRED) btl -= 130; else if (xe == EX_ANGRY) btl += 150; else if (xe == EX_SCARED) { btl -= 110; brise = 110; } else if (xe == EX_HAPPY || xe == EX_LOVE) brise = 40;
    for (int sd = -1; sd <= 1; sd += 2) { int c = sd * (280 + (p[2] - 50) * 3), xo = c + sd * 170, xi = c - sd * 170;
        fq(c - ew, eu - er, c + ew, eu + er, hz + 2, C15(31, 31, 31)); fq(c - 70, eu - er, c + 70, eu + er, hz + 4, xe == EX_LOVE ? C15(30, 5, 10) : C15(9, 6, 3)); fq(c - 36, eu - er + 18, c + 36, eu + er - 18, hz + 6, C15(2, 1, 2));
        fq(c - 40, eu + er - 45, c - 8, eu + er - 12, hz + 8, C15(31, 31, 31));
        if (m->fc == 4 && xe != EX_TIRED) fq(c - ew, eu, c + ew, eu + er, hz + 8, shade(sk, 7));                    // sleepy lids
        if (xe == EX_TIRED || xe == EX_BORED) { fq(c - ew - 6, eu, c + ew + 6, eu + er + 6, hz + 9, shade(sk, 7)); fq(c - ew, eu - 6, c + ew, eu + 6, hz + 10, shade(sk, 5)); fq(c - ew, eu - er - 40, c + ew, eu - er - 10, hz + 3, shade(sk, 6)); }   // the lid half down, a bag under the eye
        else if (xe == EX_ANGRY) { qd(xo + sd * 6, -(eu + er + 6), hz + 9, xi, -(eu - er / 2), hz + 9, xi, -(eu + er + 6), hz + 9, xo + sd * 6, -(eu + er + 6), hz + 9, shade(sk, 7)); }   // the lid slanted, low at the inside
        if (blink || xe == EX_SLEEP) { fq(c - ew - 8, eu - er - 8, c + ew + 8, eu + er + 8, hz + 11, sk); fq(c - ew, eu - 8, c + ew, eu + 8, hz + 12, C15(3, 2, 2)); }
        if (xe == EX_SAD) fq(c + sd * 110 - 12, eu - er - 190, c + sd * 110 + 12, eu - er - 60, hz + 5, C15(14, 22, 31));   // a tear
        if (xe == EX_LOVE) fq(c - 130, eu - er - 230, c + 130, eu - er - 130, hz + 3, C15(31, 14, 17));   // the blush
        { int ub = eu + er + 90 + (p[7] - 50) * 3 + brise, tl2 = btl; qd(xi, -(ub - tl2), hz + 3, xo, -(ub + tl2), hz + 3, xo, -(ub + 70 + tl2), hz + 3, xi, -(ub + 70 - tl2), hz + 3, shade(hc, 7)); }   // brow (tilt and height)
        if (m->fc == 5) for (int k = 0; k < 5; k++) fq(c - 130 + k * 55, eu - 250 - (k & 1) * 50, c - 100 + k * 55, eu - 220 - (k & 1) * 50, hz + 3, shade(sk, 5)); }
    { int nw2 = 90 + (p[4] - 50) * 2, np = 110 + (p[5] - 50) * 3; bx(-nw2, eu - 380, hz - 20, nw2, eu - 60, hz + np, shade(sk, 8)); }   // nose
    beard3d(m->beard, shade(hc, 9), sk, hw, hz);
    { int mw = 200 + (p[0] - 50) * 3, mv = ht * 2 / 10 + (p[1] - 50) * 5, lp = 70 + (p[17] - 50), z = hz + 3 + zb; const u16 LP = C15(21, 7, 8), LH = C15(26, 11, 11), DK = C15(8, 1, 2), WH = C15(31, 31, 31);   // the mouth by mood
      switch (xe) {
      case EX_HAPPY: case EX_LOVE: fq(-mw, mv - 30, mw, mv + lp, z, DK); fq(-mw + 40, mv + lp - 80, mw - 40, mv + lp, z + 1, WH); fq(-mw, mv + lp, mw, mv + lp + 45, z + 2, LP); fq(-mw - 50, mv + 40, -mw + 50, mv + lp + 80, z + 2, LP); fq(mw - 50, mv + 40, mw + 50, mv + lp + 80, z + 2, LP); fq(-mw + 40, mv - 60, mw - 40, mv - 30, z + 2, LH); break;
      case EX_SAD: fq(-mw + 30, mv + 20, mw - 30, mv + 20 + lp, z, LP); fq(-mw - 40, mv - 70, -mw + 60, mv + 40, z, LP); fq(mw - 60, mv - 70, mw + 40, mv + 40, z, LP); break;
      case EX_ANGRY: fq(-mw, mv, mw, mv + 50, z, C15(14, 3, 5)); fq(-mw + 40, mv + 25, mw - 40, mv + 50, z + 1, WH); fq(-mw - 20, mv - 50, -mw + 50, mv + 20, z, C15(14, 3, 5)); fq(mw - 50, mv - 50, mw + 20, mv + 20, z, C15(14, 3, 5)); break;
      case EX_TIRED: case EX_SCARED: { int ww = xe == EX_SCARED ? mw * 55 / 100 : mw * 40 / 100, hh = xe == EX_SCARED ? 110 : 130; fq(-ww, mv - hh, ww, mv + hh / 2, z, DK); fq(-ww - 25, mv + hh / 2, ww + 25, mv + hh / 2 + 30, z + 1, LP); fq(-ww - 25, mv - hh - 30, ww + 25, mv - hh, z + 1, LP); fq(-ww - 25, mv - hh, -ww, mv + hh / 2, z + 1, LP); fq(ww, mv - hh, ww + 25, mv + hh / 2, z + 1, LP); break; }
      case EX_BORED: fq(-mw / 3 + 40, mv, mw * 2 / 3 + 40, mv + lp - 20, z, LP); break;
      case EX_SLEEP: fq(-mw / 2, mv + 10, mw / 2, mv + 50, z, C15(17, 6, 7)); break;
      default: fq(-mw, mv, mw, mv + lp, z, LP); fq(-mw + 20, mv - lp * 7 / 10, mw - 20, mv, z, LH); fq(-mw, mv + 10, mw, mv + 25, z + 2, C15(5, 1, 2)); } }
    hair_pieces(m->hair, 4, 0, 0, 0, 100, hw, hz, ht, ht, hc);   // (D62) the PS1's hair pieces
    if (csx[0].hat) hat_draw(csx[0].hat, 1, 0, 0, hw, hz, ht, ht);   // (D67) the hat
}
// ---- (D67) CREATE-A-SIM, in the way of The Sims 3 for the 3DS (docs/CAS_SIMS3DS_DS_NOTES.md) ----
// Bottom screen: six steps down the left (Basics, Looks, Hair, Outfit, Traits, Done), tabs inside a step, Back and Next at the foot, a welcome pop-up,
// a keyboard for the name (first, then last), a summary to confirm. Top screen: the Sim, its camera moving to the part you are working on.
static void plumb_icon(int x, int y, int sz, u16 c);
static int cas_feat, cas_tgt, cas_rgb[3], cas_drag, cas_sp, cas_sg;
static const struct { const char *n; u8 i; } SLF[16] = { {"Mouth W",0},{"Mouth Y",1},{"Lips",17},{"Eye gap",2},{"Eye Y",3},{"Eye size",16},{"Nose W",4},{"Nose L",5},{"Brow tilt",6},{"Brow Y",7},{"Head W",8},{"Head H",9},{"Jaw W",10},{"Chin",11},{"Ear size",12},{"Ear Y",13} },
  SLB[11] = { {"Shldrs",14},{"Torso",15},{"Neck L",18},{"Neck W",19},{"Arm L",20},{"Arm W",21},{"Leg L",22},{"Leg W",23},{"Belly",24},{"Hips",25},{"Height",26} };
static int sl_n(void) { return cas_sg ? 11 : 16; }
static int sl_idx(int k) { int j = cas_sp * 6 + k; return j >= sl_n() ? -1 : (cas_sg ? SLB[j].i : SLF[j].i); }
static const char *sl_name(int k) { int j = cas_sp * 6 + k; return cas_sg ? SLB[j].n : SLF[j].n; }
static const char *const FEATN[8] = { "Mouth", "Eyes", "Nose", "Brows", "Head", "Jaw", "Ears", "Body" };
static const char *const FEATX[8] = { "Width", "Spacing", "Width", "Tilt", "Width", "Width", "Size", "Shoulders" }, *const FEATY[8] = { "Height", "Height", "Length", "Height", "Height", "Chin", "Height", "Torso" };
static const char *const SHIRTN[6] = { "White", "Red", "Blue", "Green", "Yellow", "Purple" };
static const char *const CSN[CS_N] = { "Basics", "Looks", "Hair", "Outfit", "Traits", "Done" };
static const char *const NMF[12] = { "Ashley", "Juno", "Wren", "Fern", "Mabel", "Sage", "Ivy", "Nell", "Zoe", "June", "Lola", "Opal" };
static const char *const NMM[12] = { "Remy", "Pip", "Tate", "Otis", "Kit", "Ronan", "Bo", "Dash", "Rex", "Milo", "Hugo", "Finn" };
static const char *const CLN[12] = { "Newbie", "Bacon", "Farlow", "Pickle", "Marsh", "Quill", "Dunmore", "Fenn", "Hollow", "Tinker", "Vance", "Wick" };
static char cas_first[12], cas_last[12], cas_draft[2][12];
static int cas_row, cas_col, cas_choice;
static int cas_pop, cas_kb, cas_shift, cas_mixo, cas_note, cas_notei, cas_cd = 13500, cas_cy = -2750;   // pop-up (1 welcome, 2 leave, 3 play); keyboard (1 first, 2 last name), chained; shift; the skin mixer; the note on the top screen (1 trait, 2 wish); the camera
static u32 cas_rn = 7;
#define PADX 112
#define PADY 44
#define PADW 92
#define PADH 86
#define CPX 41
#define CPW 213
static u32 cas_rand(void) { cas_rn = cas_rn * 1664525u + 1013904223u + (u32)vbl_n; return cas_rn >> 8; }
static void cas_format_name(char *name,const char *first,const char *last) {
    snprintf(name,sizeof sname[0],"%.9s%s%.9s",*first?first:"Sim",*last?" ":"",last);
}
static void cas_name(void) { cas_format_name(sname[0],cas_first,cas_last); }
static void cas_rname(void) { strcpy(cas_first, (csx[0].gen ? NMM : NMF)[cas_rand() % 12]); strcpy(cas_last, CLN[cas_rand() % 12]); cas_name(); }
static void cas_load_rgb(void) { const Sim *m = &sims[0]; u16 c = cas_tgt == 0 ? skin_of(m) : cas_tgt == 1 ? hair_of(m) : shirt_of(m); cas_rgb[0] = c & 31; cas_rgb[1] = (c >> 5) & 31; cas_rgb[2] = (c >> 10) & 31; }
static void cas_apply_rgb(void) { sims[0].cc[cas_tgt] = C15(cas_rgb[0], cas_rgb[1], cas_rgb[2]) | BIT(15); }
static void cas_fit(int f) { static const u8 BL[3] = { 26, 50, 82 }, TO[3] = { 44, 50, 58 }, HP[3] = { 42, 50, 64 }; Sim *m = &sims[0]; m->pm[24] = BL[f]; m->pm[15] = TO[f]; m->pm[25] = HP[f]; }
static int cas_fit_of(void) { int b = sims[0].pm[24]; return b < 38 ? 0 : b >= 66 ? 2 : 1; }
static void cas_gender(int g) {   // the other kind of name goes with it (same place in the list); the shoulders follow
    int old = csx[0].gen; csx[0].gen = (u8)g; sims[0].pm[14] = (u8)(g ? 56 : 44);
    if (old != g) for (int i = 0; i < 12; i++) if (!strcmp(cas_first, (old ? NMM : NMF)[i])) { strcpy(cas_first, (g ? NMM : NMF)[i]); break; }
    cas_name(); }
static int cas_tr_at(int t) { for (int k = 0; k < 3; k++) if (csx[0].tr[k] == t) return k + 1; return 0; }
static int cas_tr_n(void) { int n = 0; for (int k = 0; k < 3; k++) n += csx[0].tr[k] != 0; return n; }
static int cas_tr_ok(int t) { return cas_tr_at(t) || (cas_tr_n() < 3 && !cas_tr_at(((t - 1) ^ 1) + 1)); }   // free slot and not the opposite of a chosen one (as the 3DS greys them)
static void cas_tr_tap(int t) {
    int a = cas_tr_at(t); u8 *tr = csx[0].tr;
    if (a) { for (int k = a - 1; k < 2; k++) tr[k] = tr[k + 1]; tr[2] = 0; } else if (cas_tr_ok(t)) tr[cas_tr_n()] = (u8)t; }
static void cas_tr_random(void) { memset(csx[0].tr, 0, 3); for (int n = 0; n < 3;) { int t = 1 + (int)(cas_rand() % 12); if (cas_tr_ok(t) && !cas_tr_at(t)) csx[0].tr[n++] = (u8)t; } }
static void cas_random(void) {   // "Create a random Sim": everything the creator has
    Sim *m = &sims[0]; csx[0].gen = (u8)(cas_rand() & 1);
    m->skin = (u8)(cas_rand() % 6); m->hair = (u8)(cas_rand() % NHAIRD); m->hcol = (u8)(cas_rand() % 6); m->shirt = (u8)(cas_rand() % 6); m->fc = (u8)(cas_rand() % 6); m->cc[0] = m->cc[1] = m->cc[2] = 0;
    m->beard = (u8)(csx[0].gen && cas_rand() % 3 == 0 ? 1 + cas_rand() % 5 : 0); csx[0].hat = (u8)(cas_rand() % 4 == 0 ? 1 + cas_rand() % 5 : 0); csx[0].pants = (u8)(cas_rand() % 6);
    for (int q = 0; q < PMN; q++) m->pm[q] = (u8)(50 + (int)(cas_rand() % 25) - 12);
    cas_fit((int)(cas_rand() % 3)); m->pm[14] = (u8)(csx[0].gen ? 56 : 44); tp_random(); tp_random_wish(); cas_rname(); cas_note = 0; }
static void cas_enter(void) {   // a new Sim: Basics, with the welcome pop-up
    memset(csx, 0, sizeof csx); cas_rn = (u32)minutes * 2654435761u + 12345u; csx[0].gen = (u8)(cas_rand() & 1); sims[0].pm[14] = (u8)(csx[0].gen ? 56 : 44); cas_rname();
    cas_step = CS_BASICS; cas_sub = 0; cas_page = 0; cas_sp = 0; cas_sg = 0; cas_feat = 0; cas_mult = 1; cas_pop = 1; cas_choice = cas_drag = cas_kb = 0; cas_mixo = 0; cas_note = 0; cas_tgt = 0; cas_done = 0; cas_cd = 13500; cas_cy = -2750; tp_begin(); }
static void cas_setsub(int s) {
    cas_sub = s; cas_page = 0; cas_sp = 0; cas_mixo = 0;
    if (cas_step == CS_HAIR && s == 1) { cas_tgt = 1; cas_load_rgb(); } if (cas_step == CS_OUTFIT && s == 2) { cas_tgt = 2; cas_load_rgb(); }
    if (cas_step == CS_TRAITS) cas_note = 0; }
static void cas_goto(int s) { if (s < 0) s = 0; if (s >= CS_N) s = CS_N - 1; cas_step = s; cas_setsub(0); cas_kb = 0; if (s == CS_DONE) cas_note = 0; }
static void cas_cam(int *d, int *y) {   // where the top camera wants to be: the head for faces and hair, the chest or the legs for clothes, the whole Sim otherwise
    int full = 0, dd = 13500, yy = -2750;
    if (cas_step == CS_LOOKS) { full = (cas_sub == 1 && cas_feat == 7) || (cas_sub == 2 && cas_sg); if (!full) { dd = 4700; yy = 650; } }
    else if (cas_step == CS_HAIR) { dd = 5400; yy = cas_sub == 3 ? 900 : 700; }
    else if (cas_step == CS_OUTFIT) { if (cas_sub == 1) { dd = 11500; yy = -4400; } else { dd = 10000; yy = -1500; } }
    else if (cas_step == CS_BASICS && cas_mixo) { dd = 4700; yy = 650; }
    *d = dd; *y = yy; }
static void cas_icon(int x, int y, int i, int on) {   // a 12x12 pictogram for each step
    u16 sk = C15(30, 22, 16), hr = C15(14, 8, 4), wh = on ? C15(31, 31, 31) : C15(24, 28, 31);
    switch (i) {
        case 0: rect(x, y + 2, 4, 8, C15(31, 24, 18)); rect(x + 4, y + 2, 4, 8, C15(24, 16, 10)); rect(x + 8, y + 2, 4, 8, C15(12, 7, 4)); break;                              // skin tones (Basics)
        case 1: rect(x + 1, y + 1, 10, 10, sk); rect(x + 3, y + 4, 2, 2, C15(2, 2, 6)); rect(x + 7, y + 4, 2, 2, C15(2, 2, 6)); rect(x + 4, y + 8, 4, 1, C15(20, 6, 6)); break;   // a face (Looks)
        case 2: rect(x + 1, y, 10, 5, hr); rect(x, y + 3, 3, 7, hr); rect(x + 9, y + 3, 3, 7, hr); rect(x + 3, y + 5, 6, 6, sk); break;                                          // hair
        case 3: rect(x, y + 1, 4, 4, C15(10, 20, 31)); rect(x + 8, y + 1, 4, 4, C15(10, 20, 31)); rect(x + 2, y + 1, 8, 10, C15(10, 20, 31)); break;                            // a shirt (Outfit)
        case 4: plumb_icon(x, y, 12, C15(14, 31, 14)); break;                                                                                                                        // the plumbob (Traits)
        default: rect(x + 1, y + 6, 3, 2, wh); rect(x + 3, y + 8, 3, 2, wh); rect(x + 5, y + 6, 3, 2, wh); rect(x + 7, y + 4, 3, 2, wh); rect(x + 9, y + 2, 3, 2, wh); break;      // a tick (Done)
    }
}
static void cbtn(int x, int y, int w, int h, const char *t, int on, int fs) {   // a button: green when it is the one chosen, grey when it can't be used
    u16 bd = on == 1 ? C15(31, 31, 31) : C15(2, 5, 14), fl = on == 1 ? C15(1, 13, 13) : on < 0 ? C15(9, 11, 16) : C15(6, 12, 26), hi = on == 1 ? C15(18, 31, 18) : on < 0 ? C15(12, 14, 19) : C15(10, 18, 31);
    rect(x, y, w, h, bd); rect(x + 1, y + 1, w - 2, h - 2, fl); rect(x + 1, y + 1, w - 2, 1, hi); text_box(x, y, w, h, fs, on < 0 ? C15(17, 19, 24) : TXT, AL_C, t); }
static void cas_field(int x, int y, int w, int h, const char *t, int on, int cur) {   // a text box (light, dark letters), a cursor bar when it is being typed in
    rect(x, y, w, h, on ? C15(31, 31, 20) : C15(2, 5, 14)); rect(x + 1, y + 1, w - 2, h - 2, C15(29, 31, 31)); text_box(x + 1, y + 1, w - 2, h - 2, FS_HEAD, C15(2, 4, 12), AL_C, t);
    if (cur) { int cxp = x + (w - tw(FS_HEAD, t)) / 2 + tw(FS_HEAD, t) + 2; if (cxp > x + w - 4) cxp = x + w - 4; rect(cxp, y + 3, 1, h - 6, C15(2, 4, 12)); } }
static void cas_tile(int x, int y, int w, int h, int on) {   // a pick: light blue, a green frame and a tick when it is the one chosen
    rect(x + 1, y + 2, w, h, C15(4, 9, 20)); rect(x, y, w, h, on ? C15(31, 31, 31) : C15(2, 5, 14)); rect(x + 1, y + 1, w - 2, h - 2, on ? C15(10, 28, 8) : C15(10, 14, 24)); rect(x + 3, y + 3, w - 6, h - 6, on ? C15(24, 31, 22) : C15(20, 26, 31));
    if (on) { rect(x + w - 15, y + 2, 12, 12, C15(31, 31, 31)); rect(x + w - 14, y + 3, 10, 10, C15(8, 22, 8)); rect(x + w - 12, y + 8, 2, 2, C15(31, 31, 31)); rect(x + w - 10, y + 9, 2, 2, C15(31, 31, 31)); rect(x + w - 8, y + 6, 2, 4, C15(31, 31, 31)); } }
static void cas_hdr(const char *t) { panel(CPX, 2, CPW, 160, 0); rect(CPX + 2, 4, CPW - 4, 16, PANH); text_box(CPX + 26, 4, CPW - 52, 16, FS_HEAD, TXT, AL_C, t); }
static void cas_pager(int page,int pages) {
    if(pages<2)return;
    cbtn(CPX+3,5,20,14,"<",page>0?0:-1,FS_BODY);
    cbtn(CPX+CPW-23,5,20,14,">",page+1<pages?0:-1,FS_BODY);
}
static void cas_subtabs(int n, const char *const *nm) { int w = (CPW - 8 - (n - 1) * 2) / n; for (int i = 0; i < n; i++) cbtn(CPX + 4 + i * (w + 2), 23, w, 15, nm[i], cas_sub == i, FS_BODY); }
static int cas_subhit(int n, int tx, int ty) { int w = (CPW - 8 - (n - 1) * 2) / n; for (int i = 0; i < n; i++) if (hit(CPX + 4 + i * (w + 2), 23, w, 15, tx, ty)) return i; return -1; }
static void cas_swatch(int x, int y, int w, int h, u16 c, int on) { rect(x, y, w, h, on ? C15(31, 31, 31) : C15(2, 5, 14)); rect(x + 1, y + 1, w - 2, h - 2, on ? C15(31, 31, 31) : C15(2, 5, 14)); rect(x + 2, y + 2, w - 4, h - 4, c); }
static void cas_pants_pic(int x, int y, int w, int h, u16 c) { rect(x, y, w, 7, shade(c, 9)); rect(x, y + 7, w / 2 - 1, h - 7, c); rect(x + w / 2 + 1, y + 7, w - w / 2 - 1, h - 7, c); }
// (the colour page: six colours of the thing, then three bars to mix any other; used for hair, the top and, from Basics, the skin)
static void cas_colpage(int ok) {
    const u16 *pal = cas_tgt == 0 ? SKINC : cas_tgt == 1 ? HAIRC : SHIRTC; const Sim *m = &sims[0]; int cur = cas_tgt == 0 ? m->skin : cas_tgt == 1 ? m->hcol : m->shirt, own = m->cc[cas_tgt] != 0;
    for (int i = 0; i < 6; i++) cas_swatch(45 + i * 34, 42, 32, 26, pal[i], !own && cur == i);
    static const u16 col[3] = { C15(31, 8, 8), C15(8, 28, 8), C15(10, 14, 31) }; static const char *const cn[3] = { "R", "G", "B" };
    for (int k = 0; k < 3; k++) { int y = 74 + k * 18; text_box(45, y, 14, 14, FS_HEAD, TXT, AL_C, cn[k]); rect(61, y, 126, 14, PANB); rect(62, y + 1, 124, 12, C15(2, 5, 12)); rect(62, y + 1, cas_rgb[k] * 124 / 31, 12, col[k]); rect(60 + cas_rgb[k] * 124 / 31, y - 2, 5, 18, C15(31, 31, 31)); }
    rect(197, 74, 54, 54, PANB); rect(199, 76, 50, 50, C15(cas_rgb[0], cas_rgb[1], cas_rgb[2]) | BIT(15));
    text_box(45, 126, 142, 10, FS_SMALL, C15(22, 28, 31), AL_L, "Drag a bar to mix a colour");
    cbtn(197, 134, 54, 20, "Reset", 0, FS_BODY); if (ok) cbtn(45, 138, 142, 20, "OK", 1, FS_HEAD); }
static int cas_coltouch(int ok, int tx, int ty) {   // 1 when the page is closed
    const Sim *m = &sims[0]; (void)m;
    for (int i = 0; i < 6; i++) if (hit(45 + i * 34, 42, 32, 26, tx, ty)) { if (cas_tgt == 0) sims[0].skin = (u8)i; else if (cas_tgt == 1) sims[0].hcol = (u8)i; else sims[0].shirt = (u8)i; sims[0].cc[cas_tgt] = 0; cas_load_rgb(); }
    for (int k = 0; k < 3; k++) if (hit(52, 72 + k * 18, 140, 18, tx, ty)) { cas_drag = 10 + k; }
    if (hit(197, 134, 54, 20, tx, ty)) { sims[0].cc[cas_tgt] = 0; cas_load_rgb(); }
    if (ok && hit(45, 138, 142, 20, tx, ty)) return 1;
    return 0; }
static void cas_drag_at(int tx, int ty) {   // a stylus drag on the pad, a slider or a colour bar
    Sim *m = &sims[0];
    if (cas_drag == 1) { int a = cas_feat * 2, vx = (tx - PADX) * 100 / PADW, vy = 100 - (ty - PADY) * 100 / PADH; m->pm[a] = (u8)(vx < 0 ? 0 : vx > 100 ? 100 : vx); m->pm[a + 1] = (u8)(vy < 0 ? 0 : vy > 100 ? 100 : vy); }
    if (cas_drag >= 20) { int q = sl_idx(cas_drag - 20), v = (tx - 106) * 100 / 96; if (q >= 0) m->pm[q] = (u8)(v < 0 ? 0 : v > 100 ? 100 : v); }
    if (cas_drag >= 10 && cas_drag < 20) { int k = cas_drag - 10, v = (tx - 62) * 31 / 124; cas_rgb[k] = v < 0 ? 0 : v > 31 ? 31 : v; cas_apply_rgb(); }
}
// ---- the six steps ----
static void cas_tiles3(int cur, const char *const *names, int n, int kind) {   // six picks, 3 x 2, each a portrait (kind 0 face / 1 beard / 2 hat / 3 shirt) or trousers (4)
    for (int k = 0; k < 6 && k < n; k++) { int x = 45 + (k % 3) * 69, y = 42 + (k / 3) * 58; cas_tile(x, y, 66, 56, cur == k);
        Sim v = sims[0]; face_hat = csx[0].hat; face_bg = C15(13, 17, 26);
        if (kind == 0) v.fc = (u8)k; else if (kind == 1) v.beard = (u8)k; else if (kind == 2) face_hat = k; else if (kind == 3) { v.shirt = (u8)k; v.cc[2] = 0; }
        if (kind == 4) cas_pants_pic(x + 18, y + 6, 30, 32, PANTC[k]); else face(x + 15, y + 3, 36, &v);
        face_hat = -1; face_bg = -1; text_box(x + 3, y + 41, 60, 13, FS_BODY, PANB, AL_C, names[k]); } }
static int cas_tiles3_hit(int tx, int ty) { for (int k = 0; k < 6; k++) if (hit(45 + (k % 3) * 69, 42 + (k / 3) * 58, 66, 56, tx, ty)) return k; return -1; }
static void cas_draw_step(void) {
    Sim *m = &sims[0];
    if (cas_step == CS_BASICS) {
        if (cas_mixo) { cas_hdr("Skin colour"); cas_colpage(1); return; }
        cas_hdr("Basics     X  Edit name");
        cas_field(45, 24, 92, 18, cas_first, cas_kb == 1, cas_kb == 1); cas_field(139, 24, 92, 18, cas_last, cas_kb == 2, cas_kb == 2);
        cbtn(233, 24, 18, 18, "", 0, FS_BODY); rect(237, 28, 10, 10, C15(31, 31, 31)); rect(239, 30, 2, 2, C15(2, 5, 14)); rect(243, 30, 2, 2, C15(2, 5, 14)); rect(241, 33, 2, 2, C15(2, 5, 14)); rect(239, 35, 2, 2, C15(2, 5, 14)); rect(243, 35, 2, 2, C15(2, 5, 14));
        text_box(45, 44, 100, 11, FS_SMALL, C15(22, 28, 31), AL_L, "Gender"); text_box(153, 44, 98, 11, FS_SMALL, C15(22, 28, 31), AL_L, "Body");
        cbtn(45, 56, 48, 24, "Girl", csx[0].gen == 0, FS_HEAD); cbtn(95, 56, 48, 24, "Boy", csx[0].gen == 1, FS_HEAD);
        { static const char *const fn[3] = { "Slim", "Mid", "Big" }; int f = cas_fit_of(); for (int i = 0; i < 3; i++) cbtn(153 + i * 34, 56, 31, 24, fn[i], f == i, FS_BODY); }
        text_box(45, 84, 100, 11, FS_SMALL, C15(22, 28, 31), AL_L, "Skin");
        for (int i = 0; i < 6; i++) cas_swatch(45 + i * 27, 96, 25, 24, SKINC[i], !m->cc[0] && m->skin == i);
        cbtn(209, 96, 42, 24, "Mix", 0, FS_HEAD);
        cbtn(45,128,97,28,"Random",0,FS_HEAD);
        cbtn(144,128,107,28,dog_have?"Y: Edit dog":"Y: Add dog",dog_have,FS_HEAD);
    } else if (cas_step == CS_LOOKS) {
        static const char *const sn[3] = { "Face", "Features", "Sliders" };
        if (cas_sub == 2) { char pg[16]; sprintf(pg, "Sliders %d/%d", cas_sp + 1, (sl_n() + 5) / 6); cas_hdr(pg); cas_pager(cas_sp,(sl_n() + 5) / 6); } else cas_hdr("Looks");
        cas_subtabs(3, sn);
        if (cas_sub == 0) cas_tiles3(m->fc, FACEN, 6, 0);
        else if (cas_sub == 1) {
            for (int i = 0; i < 8; i++) cbtn(45, 42 + i * 14, 58, 13, FEATN[i], cas_feat == i, FS_BODY);
            rect(PADX - 2, PADY - 2, PADW + 4, PADH + 4, PANB); rect(PADX, PADY, PADW, PADH, C15(30, 31, 31)); rect(PADX + PADW / 2, PADY, 1, PADH, C15(22, 26, 30)); rect(PADX, PADY + PADH / 2, PADW, 1, C15(22, 26, 30));
            int a = cas_feat * 2, dx = PADX + m->pm[a] * PADW / 100, dy = PADY + (100 - m->pm[a + 1]) * PADH / 100;
            rect(dx - 5, dy - 5, 11, 11, C15(3, 8, 24)); rect(dx - 3, dy - 3, 7, 7, C15(10, 18, 31));
            cbtn(209, 44, 42, 20, "Reset", 0, FS_BODY);
            { char t[24]; sprintf(t, "Left-right: %s", FEATX[cas_feat]); text_box(106, 134, 146, 12, FS_SMALL, C15(22, 28, 31), AL_L, t); sprintf(t, "Up-down: %s", FEATY[cas_feat]); text_box(106, 146, 146, 12, FS_SMALL, C15(22, 28, 31), AL_L, t); }
        } else {
            for (int i = 0; i < 2; i++) cbtn(45 + i * 48, 41, 46, 15, i ? "Body" : "Face", cas_sg == i, FS_BODY);
            cbtn(141, 41, 52, 15, "Reset", 0, FS_BODY); { char cb[8] = "Max x1"; cb[5] = (char)('0' + cas_mult); cbtn(195, 41, 56, 15, cb, cas_mult > 1, FS_BODY); }
            for (int k = 0; k < 6; k++) { int q = sl_idx(k); if (q < 0) continue; int y = 60 + k * 16, v = m->pm[q];
                text_box(45, y, 58, 13, FS_BODY, TXT, AL_L, sl_name(k)); rect(105, y, 98, 13, PANB); rect(106, y + 1, 96, 11, C15(2, 5, 12)); rect(106, y + 1, v * 96 / 100, 11, C15(6, 18, 28)); rect(105 + 48, y + 1, 1, 11, C15(10, 14, 22));
                rect(102 + v * 96 / 100, y - 1, 6, 15, C15(31, 31, 31)); rect(103 + v * 96 / 100, y, 4, 13, C15(10, 26, 10));
                char nb[8]; int nn = v - 50; nb[0] = nn < 0 ? '-' : '+'; nn = nn < 0 ? -nn : nn; nb[1] = (char)('0' + nn / 10); nb[2] = (char)('0' + nn % 10); nb[3] = 0; text_box(204, y, 46, 13, FS_NUM, C15(22, 28, 31), AL_C, nb); }
        }
    } else if (cas_step == CS_HAIR) {
        static const char *const sn[4] = { "Style", "Colour", "Beard", "Hat" }; char t[24];
        if (cas_sub == 0) { sprintf(t, "Hair %d/%d", cas_page + 1, (NHAIRD + 7) / 8); cas_hdr(t); cas_pager(cas_page,(NHAIRD + 7) / 8); } else cas_hdr("Hair"); cas_subtabs(4, sn);
        if (cas_sub == 0) { face_hat = csx[0].hat; face_bg = C15(13, 17, 26);
            for (int k = 0; k < 8; k++) { int idx = cas_page * 8 + k; if (idx >= NHAIRD) break; int x = 45 + (k % 4) * 52, y = 42 + (k / 4) * 57; cas_tile(x, y, 50, 55, m->hair == idx); Sim v = *m; v.hair = (u8)idx; face(x + 7, y + 3, 36, &v); text_box(x + 2, y + 41, 46, 12, FS_SMALL, PANB, AL_C, HAIRN[idx]); }
            face_hat = -1; face_bg = -1; }
        else if (cas_sub == 1) cas_colpage(0);
        else if (cas_sub == 2) cas_tiles3(m->beard, BEARDN, 6, 1);
        else cas_tiles3(csx[0].hat, HATN, 6, 2);
    } else if (cas_step == CS_OUTFIT) {
        static const char *const sn[3] = { "Top", "Bottom", "Mix" }; cas_hdr("Outfit"); cas_subtabs(3, sn);
        if (cas_sub == 0) cas_tiles3(m->cc[2] ? -1 : m->shirt, SHIRTN, 6, 3); else if (cas_sub == 1) cas_tiles3(csx[0].pants, PANTN, 6, 4); else cas_colpage(0);
    } else if (cas_step == CS_TRAITS) {
        static const char *const sn[2] = { "Traits", "Life wish" }; cas_hdr("Traits"); cas_subtabs(2, sn);
        if (cas_sub == 0) tp_slots_draw(); else tp_wishpage_draw();
    } else {   // Done: the summary to look over
        cas_hdr("Your Bore"); text_box(45, 24, 206, 20, FS_TITLE, TXT, AL_C, sname[0]);
        rect(47, 50, 60, 60, PANB); face_hat = csx[0].hat; face_bg = C15(13, 17, 26); face(49, 52, 56, m); face_hat = face_bg = -1;
        text_box(112, 46, 138, 11, FS_SMALL, C15(22, 28, 31), AL_L, "Traits");
        for (int k = 0, c = 0; k < TR_SLOTS && c < 6; k++) { int id = dtr[0].tid[k]; if (!id) continue; char n[22]; trg_title(n, trg_tname(id), 22); text_box(112 + (c & 1) * 70, 57 + (c >> 1) * 13, 70, 13, FS_SMALL, TXT, AL_L, n); c++; }
        text_box(112, 98, 138, 11, FS_SMALL, C15(22, 28, 31), AL_L, "Life wish"); { char n[26]; if (dtr[0].wish) trg_title(n, tr_wish_name[dtr[0].wish], 26); else strcpy(n, "-"); text_box(112, 109, 138, 13, FS_BODY, dtr[0].wish ? TXT : C15(18, 22, 28), AL_L, n); }
        text_box(45, 114, 62, 11, FS_SMALL, C15(22, 28, 31), AL_C, HAIRN[m->hair % NHAIRD]);
        char pet_label[40];
        if(dog_have)snprintf(pet_label,sizeof pet_label,"Y: Edit dog   %s",dog_name);
        else strcpy(pet_label,"Y: Add a dog to your family");
        cbtn(45,130,206,28,pet_label,dog_have,FS_BODY);
    }
}
static const char KB_R[4][11] = { "1234567890", "QWERTYUIOP", "ASDFGHJKL-", "ZXCVBNM'" };
static void cas_kb_begin(int field) {
    strcpy(cas_draft[0],cas_first);
    strcpy(cas_draft[1],cas_last);
    cas_kb=field;
    cas_row=2; cas_col=0;
    cas_shift=!cas_draft[field-1][0];
}
static void cas_draw_kb(void) {
    const char *b=cas_draft[cas_kb-1];
    char title[32];
    snprintf(title,sizeof title,"%s name    %d / 9",pet_typing?"Dog":cas_kb==1?"First":"Last",(int)strlen(b));
    rect(0,0,256,192,BG_L); panel(2,2,252,188,0); rect(4,4,248,16,PANH);
    text_box(28,4,200,16,FS_HEAD,TXT,AL_C,title);
    cas_field(8,24,196,20,b,1,1); cbtn(208,24,40,20,"X Del",*b?0:-1,FS_BODY);
    for(int r=0;r<4;r++){
        int n=(int)strlen(KB_R[r]),x0=8+(10-n)*12;
        for(int c=0;c<n;c++){
            char s[2]={KB_R[r][c],0};
            if(s[0]>='A'&&s[0]<='Z'&&!cas_shift)s[0]=(char)(s[0]+32);
            cbtn(x0+c*24,50+r*23,22,21,s,r==cas_row&&c==cas_col,FS_HEAD);
        }
    }
    cbtn(8,146,48,22,"Y Shift",cas_shift,FS_BODY);
    cbtn(58,146,96,22,pet_typing?"Select  Clear":"Select  Space",cas_kb==2?0:-1,FS_BODY);
    cbtn(156,146,44,22,"Cancel",0,FS_BODY);
    cbtn(202,146,46,22,cas_kb==1?"Next":"Save",0,FS_HEAD);
    text_box(8,170,240,14,FS_SMALL,C15(22,28,31),AL_C,
        pet_typing&&!b[0]?"Type a name or press B to cancel":cas_kb==1?"A type   B cancel   Start next":"A type   B cancel   Start save name");
}
static void cas_kb_add(char ch) {
    char *b=cas_draft[cas_kb-1]; int n=(int)strlen(b);
    if(n>=9)return;
    if(ch==' '&&(cas_kb!=2||!n||b[n-1]==' '))return;
    if(ch>='A'&&ch<='Z'&&!cas_shift)ch=(char)(ch+32);
    b[n]=ch; b[n+1]=0; cas_shift=ch==' ';
}
// The two fields form one draft. Neither runs cas_name() until the final Save.
static void cas_kb_command(int key) {
    char *b=cas_draft[cas_kb-1]; int n=(int)strlen(b);
    if(key==KEY_B){cas_kb=pet_typing=0;return;}
    if(pet_typing&&key==KEY_SELECT){b[0]=0;cas_shift=1;return;}
    if(pet_typing&&key==KEY_START){
        if(!pet_name_ok(b))return;
        strcpy(pet_draft.name,b);pet_typing=cas_kb=0;return;
    }
    if(key==KEY_X){
        if(n){b[--n]=0;cas_shift=!n||b[n-1]==' ';}
    }else if(key==KEY_Y)cas_shift^=1;
    else if(key==KEY_SELECT)cas_kb_add(' ');
    else if(key==KEY_A)cas_kb_add(KB_R[cas_row][cas_col]);
    else if(key==KEY_START){
        while(n&&b[n-1]==' ')b[--n]=0;
        if(cas_kb==1){
            cas_kb=2; cas_shift=!cas_draft[1][0];
            cas_row=2; cas_col=0;
        }else{
            strcpy(cas_first,cas_draft[0]);
            strcpy(cas_last,cas_draft[1]);
            cas_kb=0; cas_name();
        }
    }
}
static int cas_kb_keys(int held,int down) {
    int r=ui_rep(held,down,vbl_n);
    if(down&KEY_B)cas_kb_command(KEY_B);
    else if(down&KEY_START)cas_kb_command(KEY_START);
    else if(down&KEY_X)cas_kb_command(KEY_X);
    else if(down&KEY_Y)cas_kb_command(KEY_Y);
    else if(down&KEY_SELECT)cas_kb_command(KEY_SELECT);
    else if(down&KEY_A)cas_kb_command(KEY_A);
    else if(r&(KEY_UP|KEY_DOWN)){
        // Bottom row is centered one key to the right of the longer rows.
        int col=cas_col+(cas_row==3);
        cas_row=(cas_row+((r&KEY_UP)?3:1))%4;
        cas_col=CLAMP(col-(cas_row==3),0,(int)strlen(KB_R[cas_row])-1);
    }else if(r&(KEY_LEFT|KEY_RIGHT)){
        int n=(int)strlen(KB_R[cas_row]);
        cas_col=(cas_col+((r&KEY_LEFT)?n-1:1))%n;
    }else return 0;
    return 1;
}
static int cas_kb_touch(int tx,int ty) {
    for(int r=0;r<4;r++){
        int n=(int)strlen(KB_R[r]),x0=8+(10-n)*12;
        for(int c=0;c<n;c++)if(hit(x0+c*24,50+r*23,22,21,tx,ty)){
            cas_row=r; cas_col=c; cas_kb_command(KEY_A); return 1;
        }
    }
    if(hit(208,24,40,20,tx,ty))cas_kb_command(KEY_X);
    else if(hit(8,146,48,22,tx,ty))cas_kb_command(KEY_Y);
    else if(hit(58,146,96,22,tx,ty))cas_kb_command(KEY_SELECT);
    else if(hit(156,146,44,22,tx,ty))cas_kb_command(KEY_B);
    else if(hit(202,146,46,22,tx,ty))cas_kb_command(KEY_START);
    else return 0;
    return 1;
}
#include "ds_pet_center.inc"
static void cas_pop_show(int kind) {
    cas_pop=kind; cas_choice=kind==2;   // Leave defaults to Stay.
}
static void cas_pop_apply(int choice) {
    if(!choice&&cas_pop!=1)cas_done=cas_pop==2?2:1;
    cas_pop=0;
}
static void cas_draw_pop(void) {
    int w = 208, h = 110, x = 24, y = 41; rect(x - 2, y - 2, w + 4, h + 4, PANB); rect(x, y, w, h, C15(26, 29, 31)); rect(x, y, w, 20, PANH);
    text_box(x, y, w, 20, FS_HEAD, TXT, AL_C, cas_pop == 1 ? "Create a Bore" : cas_pop == 2 ? "Leave?" : "Ready?");
    if (cas_pop == 1) { text_box(x, y + 24, w, 14, FS_BODY, C15(2, 4, 12), AL_C, "Choose a look in six steps."); text_box(x, y + 38, w, 14, FS_BODY, C15(2, 4, 12), AL_C, "Tap a step or use L / R."); text_box(x, y + 52, w, 14, FS_BODY, C15(2, 4, 12), AL_C, "X edits names. A next, B back."); cbtn(x + 64, y + 76, 80, 28, "OK", 1, FS_HEAD); }
    else if (cas_pop == 2) { text_box(x, y + 28, w, 14, FS_BODY, C15(2, 4, 12), AL_C, "Discard these edits and leave?"); cbtn(x + 12, y + 70, 86, 30, "Leave", cas_choice == 0, FS_HEAD); cbtn(x + 110, y + 70, 86, 30, "Stay", cas_choice == 1, FS_HEAD); }
    else { text_box(x, y + 28, w, 14, FS_HEAD, C15(2, 4, 12), AL_C, sname[0]); text_box(x, y + 46, w, 14, FS_BODY, C15(2, 4, 12), AL_C, "Start playing with this Bore?"); cbtn(x + 12, y + 70, 86, 30, "Play!", cas_choice == 0, FS_HEAD); cbtn(x + 110, y + 70, 86, 30, "Edit", cas_choice == 1, FS_HEAD); }
}
static int cas_pop_touch(int tx,int ty) {
    if(cas_pop==1){if(hit(88,117,80,28,tx,ty))cas_pop_apply(0);}
    else if(hit(36,111,86,30,tx,ty))cas_pop_apply(0);
    else if(hit(134,111,86,30,tx,ty))cas_pop_apply(1);
    return 1;
}
static void cas_back(void) {
    if(cas_mixo)cas_mixo=0;
    else if(cas_step)cas_goto(cas_step-1);
    else cas_pop_show(2);
}
static void cas_next(void) {
    if(cas_mixo)cas_mixo=0;
    else if(cas_step==CS_DONE)cas_pop_show(3);
    else cas_goto(cas_step+1);
}
static void draw_cas(void) {
    scr = scr_sub;
    if (pet_page) { pet_center_draw(); return; }
    if (cas_kb) { cas_draw_kb(); if (cas_pop) cas_draw_pop(); return; }
    if (tp_open) { tp_draw(); return; }
    backdrop();
    for (int i = 0; i < CS_N; i++) { int on = cas_step == i, y = 2 + i * 31; rect(2, y, 36, 29, on ? C15(31, 31, 31) : C15(2, 5, 14)); rect(3, y + 1, 34, 27, on ? C15(8, 26, 8) : C15(4, 10, 24)); rect(3, y + 1, 34, 1, on ? C15(18, 31, 18) : C15(9, 16, 30)); cas_icon(14, y + 3, i, on); text_box(2, y + 16, 36, 11, FS_BODY, on ? C15(2, 6, 2) : TXT, AL_C, CSN[i]); }
    cas_draw_step();
    cbtn(41, 165, 70, 24, cas_step||cas_mixo ? "< Back" : "< Title", 0, FS_HEAD); cbtn(184, 165, 70, 24, cas_step == CS_DONE ? "Play!" : cas_mixo ? "OK" : "Next >", cas_step == CS_DONE ? 1 : 0, FS_HEAD);
    { char t[12]; sprintf(t, "%d / %d", cas_step + 1, CS_N); text_box(112, 165, 70, 24, FS_NUM, TXT, AL_C, t); }
    if (cas_pop) cas_draw_pop();
}
static void cas_touch(int tx, int ty) {
    if (cas_pop) { cas_pop_touch(tx, ty); return; }
    if (cas_kb) { cas_kb_touch(tx, ty); return; }
    if (tp_open) { tp_touch(tx, ty); return; }
    Sim *m = &sims[0]; cas_drag = 0;
    for (int i = 0; i < CS_N; i++) if (hit(2, 2 + i * 31, 36, 29, tx, ty)) { if (i != cas_step) cas_goto(i); return; }
    if (hit(41, 165, 70, 24, tx, ty)) { cas_back(); return; }
    if (hit(184, 165, 70, 24, tx, ty)) { cas_next(); return; }
    if (cas_step == CS_BASICS) {
        if (cas_mixo) { if (cas_coltouch(1, tx, ty)) cas_mixo = 0; if (cas_drag) cas_drag_at(tx, ty); return; }
        if (hit(45, 24, 92, 18, tx, ty)) cas_kb_begin(1);
        else if (hit(139, 24, 92, 18, tx, ty)) cas_kb_begin(2);
        else if (hit(233, 24, 18, 18, tx, ty)) cas_rname();
        else if (hit(45, 56, 48, 24, tx, ty)) cas_gender(0); else if (hit(95, 56, 48, 24, tx, ty)) cas_gender(1);
        else if (hit(153, 56, 100, 24, tx, ty)) { int f = (tx - 153) / 34; if (f >= 0 && f < 3) cas_fit(f); }
        else if (hit(45, 96, 162, 24, tx, ty)) { int i = (tx - 45) / 27; if (i < 6) { m->skin = (u8)i; m->cc[0] = 0; } }
        else if (hit(209, 96, 42, 24, tx, ty)) { cas_mixo = 1; cas_tgt = 0; cas_load_rgb(); }
        else if (hit(45,128,97,28,tx,ty)) cas_random();
        else if (hit(144,128,107,28,tx,ty)) pet_begin(1);
        return; }
    if (cas_step==CS_DONE&&hit(45,130,206,28,tx,ty)){pet_begin(1);return;}
    if (cas_step == CS_LOOKS) {
        int s = cas_subhit(3, tx, ty); if (s >= 0) { if (s != cas_sub) cas_setsub(s); return; }
        if (cas_sub == 0) { int k = cas_tiles3_hit(tx, ty); if (k >= 0) m->fc = (u8)k; }
        else if (cas_sub == 1) {
            for (int i = 0; i < 8; i++) if (hit(45, 42 + i * 14, 58, 13, tx, ty)) cas_feat = i;
            if (hit(PADX - 6, PADY - 6, PADW + 12, PADH + 12, tx, ty)) { cas_drag = 1; cas_drag_at(tx, ty); }
            if (hit(209, 44, 42, 20, tx, ty)) { m->pm[cas_feat * 2] = 50; m->pm[cas_feat * 2 + 1] = 50; }
        } else {
            int pg = (sl_n() + 5) / 6; if (hit(CPX + 3, 5, 20, 14, tx, ty) && cas_sp > 0) cas_sp--; if (hit(CPX + CPW - 23, 5, 20, 14, tx, ty) && cas_sp + 1 < pg) cas_sp++;
            for (int i = 0; i < 2; i++) if (hit(45 + i * 48, 41, 46, 15, tx, ty)) { cas_sg = i; cas_sp = 0; }
            if (hit(195, 41, 56, 15, tx, ty)) cas_mult = cas_mult % 3 + 1;
            if (hit(141, 41, 52, 15, tx, ty)) for (int j = 0; j < sl_n(); j++) m->pm[cas_sg ? SLB[j].i : SLF[j].i] = 50;
            for (int k = 0; k < 6; k++) if (sl_idx(k) >= 0 && hit(100, 59 + k * 16, 108, 16, tx, ty)) { cas_drag = 20 + k; cas_drag_at(tx, ty); } }
        return; }
    if (cas_step == CS_HAIR) {
        int s = cas_subhit(4, tx, ty); if (s >= 0) { if (s != cas_sub) cas_setsub(s); return; }
        if (cas_sub == 0) { int pg = (NHAIRD + 7) / 8; if (hit(CPX + 3, 5, 20, 14, tx, ty) && cas_page > 0) cas_page--; if (hit(CPX + CPW - 23, 5, 20, 14, tx, ty) && cas_page + 1 < pg) cas_page++;
            for (int k = 0; k < 8; k++) if (hit(45 + (k % 4) * 52, 42 + (k / 4) * 57, 50, 55, tx, ty) && cas_page * 8 + k < NHAIRD) m->hair = (u8)(cas_page * 8 + k); }
        else if (cas_sub == 1) { cas_coltouch(0, tx, ty); if (cas_drag) cas_drag_at(tx, ty); }
        else if (cas_sub == 2) { int k = cas_tiles3_hit(tx, ty); if (k >= 0) m->beard = (u8)k; }
        else { int k = cas_tiles3_hit(tx, ty); if (k >= 0) csx[0].hat = (u8)k; }
        return; }
    if (cas_step == CS_OUTFIT) {
        int s = cas_subhit(3, tx, ty); if (s >= 0) { if (s != cas_sub) cas_setsub(s); return; }
        if (cas_sub == 0) { int k = cas_tiles3_hit(tx, ty); if (k >= 0) { m->shirt = (u8)k; m->cc[2] = 0; } } else if (cas_sub == 1) { int k = cas_tiles3_hit(tx, ty); if (k >= 0) csx[0].pants = (u8)k; }
        else { cas_coltouch(0, tx, ty); if (cas_drag) cas_drag_at(tx, ty); }
        return; }
    if (cas_step == CS_TRAITS) {
        int s = cas_subhit(2, tx, ty); if (s >= 0) { if (s != cas_sub) cas_setsub(s); return; }
        if (cas_sub == 0) tp_slots_touch(tx, ty); else tp_wishpage_touch(tx, ty);
        return; }
}
static int cas_controls(int held,int down,int tx,int ty) {
    if(pet_page){
        if(down){pet_center_input(held,down,tx,ty);return 1;}
        return 0;
    }
    // Back owns conflicting confirmations, including a tap on Play or Leave.
    if(down&KEY_B){
        cas_drag=0;
        if(cas_pop)cas_pop_apply(1);
        else if(cas_kb)cas_kb_command(KEY_B);
        else if(tp_open)tp_keys(KEY_B);
        else cas_back();
        return 1;
    }
    if(down&KEY_TOUCH){cas_touch(tx,ty);return 1;}
    if(held&KEY_TOUCH){
        if(cas_drag)cas_drag_at(tx,ty);
        return cas_drag!=0;
    }
    cas_drag=0;
    if(cas_pop){
        if(cas_pop!=1&&(down&(KEY_LEFT|KEY_RIGHT)))cas_choice=(down&KEY_LEFT)?0:1;
        else if(down&(KEY_A|KEY_START))cas_pop_apply(cas_choice);
        else return 0;
        return 1;
    }
    if(cas_kb)return cas_kb_keys(held,down);
    if(tp_open){
        int key=down&(KEY_A|KEY_L|KEY_R|KEY_UP|KEY_DOWN);
        if(!key)return 0;
        tp_keys((u32)(key&-key));
        return 1;
    }
    if((cas_step==CS_BASICS||cas_step==CS_DONE)&&!cas_mixo&&(down&KEY_Y))pet_begin(1);
    else if(cas_step==CS_BASICS&&!cas_mixo&&(down&KEY_X))cas_kb_begin(1);
    else if(down&KEY_L){if(cas_step)cas_goto(cas_step-1);else if(cas_mixo)cas_mixo=0;}
    else if(down&KEY_R){if(cas_step<CS_DONE)cas_goto(cas_step+1);}
    else if(down&KEY_START){cas_goto(CS_DONE);cas_next();}
    else if(down&KEY_A)cas_next();
    else return 0;
    return 1;
}
static void cas_top(void) {   // the top screen's overlay: the name, and (Traits) what the trait or the wish is
    char preview[sizeof sname[0]];
    const char *name=sname[0];
    if(cas_kb&&!pet_typing){cas_format_name(preview,cas_draft[0],cas_draft[1]);name=preview;}
    hud_clear(); int w=tw(FS_HEAD,name)+16;
    panel(4,4,w,20,0); text_box(4,4,w,20,FS_HEAD,TXT,AL_C,name);
    if (cas_step == CS_TRAITS) tp_top();
}
static int slot_sel = 1, title_help, title_new_kind, title_confirm_sel;
static int title_worlds, title_row, title_setup = -1, title_generated;
typedef struct { char name[20]; int funds, days; u32 seed; u8 saved; } WorldCard;
static WorldCard title_cards[DS_WORLDS];
static int title_latest = -1;
static unsigned int title_del_stamp;
static unsigned char title_del_armed;
#define TITLE_DELETE_CONFIRM_FRAMES 180u
static void house_icon(int x, int y, int sz, u16 c) {
    for (int i = 0; i < sz / 2; i++) rect(x + sz / 2 - i - 1, y + i, 2 * i + 2, 1, c);
    rect(x + sz / 8, y + sz / 2, sz * 3 / 4, sz / 2 - sz / 8, c); rect(x + sz * 2 / 5, y + sz * 3 / 4 - 1, sz / 5, sz / 4, C15(10, 22, 8));
}
static void plumb_icon(int x, int y, int sz, u16 c) {
    int cx = x + sz / 2, cy = y + sz / 2;
    for (int i = -sz / 3; i <= sz / 3; i++) { int w = (sz / 3 - (i < 0 ? -i : i)) * 2 / 3 + 1; rect(cx - w, cy + i, 2 * w + 1, 1, c); }
    for (int k = 0; k < 8; k++) { int dx = k < 4 ? (k & 1 ? 1 : -1) * (sz / 2 - 2) : 0, dy = k >= 4 ? ((k & 1) ? 1 : -1) * (sz / 2 - 2) : 0; rect(cx + dx - 1, cy + dy - 1, 3, 3, c); }
    rect(cx - sz / 2 + 2, cy, sz - 4, 1, c); rect(cx, cy - sz / 2 + 2, 1, sz - 4, c);
}
static int sky_now(void) {
    DsSky s = ds_sky(minutes, o_sky, o_rt);
    return s.weight < 128 ? s.from : s.to;
}
static void snd_apply(void);
// ---- (D40) THE LOOK: a sky drawn by the 2D engine behind the 3D (one colour a scanline, changed in each hblank by DMA, graded to the camera's horizon), haze that
// fades the far land into it (the GPU's fog on alpha only), highlights from a shininess table, and in Toon outlines round every thing (edge marking by polygon id).
static u16 sky_tbl[194] __attribute__((aligned(32))); static int sky_on; static u16 sky_hz, sky_zn;
static void sky_vbl(void) {   // (vblank) restart the hblank DMA (channel 1) on the main engine's backdrop colour
    DMA_CR(1) = 0; if (!sky_on) return; BG_PALETTE[0] = sky_tbl[0]; DMA_SRC(1) = (u32)(sky_tbl + 1); DMA_DEST(1) = (u32)BG_PALETTE;
    DMA_CR(1) = DMA_ENABLE | DMA_REPEAT | DMA_START_HBL | DMA_16_BIT | DMA_SRC_INC | DMA_DST_FIX | 1; }
static u16 mix15(u16 a, u16 b, int t) { int r = (a & 31) + (((b & 31) - (a & 31)) * t >> 8), g = ((a >> 5) & 31) + ((((b >> 5) & 31) - ((a >> 5) & 31)) * t >> 8), bl = ((a >> 10) & 31) + ((((b >> 10) & 31) - ((a >> 10) & 31)) * t >> 8); return (u16)RGB15(r, g, bl); }
static void sky_update(int pitch) {   // the sky for this camera: the horizon's line on the screen follows the tilt (40 degrees of view: 20 each side of the middle)
    static int last_pd = -999;
    static u16 last_hz, last_zn;
    int pd = pitch * 360 / 32768;   // degrees down
    if (pd == last_pd && sky_hz == last_hz && sky_zn == last_zn) return;
    last_pd = pd; last_hz = sky_hz; last_zn = sky_zn;
    for (int y = 0; y < 193; y++) { int e = -pd * 16 + (96 - y) * 20 * 16 / 96, t = e <= 0 ? 0 : e >= 40 * 16 ? 256 : e * 256 / (40 * 16); t = t * (512 - t) >> 8;   // (elevation in 1/16 degrees; eased)
        sky_tbl[y] = e < 0 ? mix15(sky_hz, C15(31, 31, 31), (-e > 64 ? 64 : -e) / 4) : mix15(sky_hz, sky_zn, t); }
    DC_FlushRange(sky_tbl, sizeof sky_tbl);
}
static int fog_dep(int d, int f) { int n = 3072; s64 z = ((s64)(f + n) << 12) / (f - n) - ((((s64)2 * f * n) << 12) / ((s64)(f - n) * d)); return (int)((z * 0x4000 >> 12) + 0x3FFF); }   // the 15-bit depth the fog reads at a distance d (4.12)
static void fog_setup(int d0, int d1, int alpha) {   // haze from d0 to d1 (4.12 units from the eye): the GPU's fog table over the z-buffer's depth
    int f = gx_far * 4096, a = fog_dep(d0, f), b = fog_dep(d1, f), sh = 0; while (sh < 10 && 32 * (0x400 >> (sh + 1)) >= b - a) sh++; int step = 0x400 >> sh;
    glFogShift(sh); glFogOffset(a);
    for (int q = 0; q < 32; q++) { int dep = a + q * step, lo = 0, hi = f;   // the distance at this depth (by halving), then the haze there
        if (dep >= 0x7FFF) { glFogDensity(q, 127); continue; } for (int it = 0; it < 16; it++) { int m = (lo + hi) / 2; if (fog_dep(m < 3100 ? 3100 : m, f) < dep) lo = m; else hi = m; }
        int t = (lo - d0) * 128 / (d1 - d0); if (t < 0) t = 0; if (t > 127) t = 127; glFogDensity(q, t * t / 127); }
    GFX_CONTROL = (GFX_CONTROL & ~(u16)GL_FOG_ONLY_ALPHA) | (alpha ? GL_FOG_ONLY_ALPHA : 0); glEnable(GL_FOG);
}
static int cpu_ticks;   // (D40) bus ticks of a fixed loop at start: about half on a DSi's 134 MHz CPU
ITCM_CODE static void cpu_probe(void) {   // a register-only loop in the ITCM (no memory waits): its time is the CPU clock's alone
    TIMER_CR(2) = 0; TIMER_DATA(2) = 0; TIMER_CR(2) = TIMER_ENABLE | TIMER_DIV_64; __asm__ volatile("mov r0, #65536\n1: subs r0, r0, #1\n bne 1b" ::: "r0", "cc"); cpu_ticks = TIMER_DATA(2); TIMER_CR(2) = 0;
    fast_cpu = cpu_ticks > 0 && cpu_ticks < 1536; }   // (65536 turns of about 4 cycles: 2048 ticks at 67 MHz, 1024 at 134 MHz)
static int sky_minute = -1;
static void sky_colors(int rich) {
    static const u16 clear[] = { RGB15(14,20,31), RGB15(31,18,12), RGB15(3,4,10), RGB15(14,28,22) };
    static const u16 zenith[] = { RGB15(7,13,28), RGB15(9,7,19), RGB15(1,2,6), RGB15(8,20,19) };
    static const u16 horizon[] = { RGB15(21,26,31), RGB15(31,21,13), RGB15(6,8,16), RGB15(22,30,26) };
    static const u16 key[] = { RGB15(27,25,21), RGB15(28,19,13), RGB15(14,16,22), RGB15(27,25,21) };
    static const u16 fill[] = { RGB15(7,10,17), RGB15(9,9,17), RGB15(7,9,15), RGB15(7,10,17) };
    DsSky s = ds_sky(minutes, o_sky, o_rt);
    int a = s.from, b = s.to, t = s.weight;
    sky_minute = minutes;
    sky_zn = mix15(zenith[a], zenith[b], t);
    sky_hz = mix15(horizon[a], horizon[b], t);
    sky_key_light = mix15(key[a], key[b], t);
    sky_fill_light = mix15(fill[a], fill[b], t);
    u16 c = mix15(clear[a], clear[b], t);
    glClearColor(c & 31, (c >> 5) & 31, c >> 10, rich ? 0 : 31);
    if (o_fog) glFogColor(c & 31, (c >> 5) & 31, c >> 10, rich ? 0 : 31);
}
static void apply_opts(void) {
    if (o_aa) glEnable(GL_ANTIALIAS); else glDisable(GL_ANTIALIAS);
    { static const u16 oc[4] = { RGB15(2, 2, 5), RGB15(0, 0, 0), RGB15(31, 31, 31), RGB15(31, 12, 20) }; int on = o_out || o_look == 2; u16 c = o_out ? oc[o_ocol] : RGB15(3, 3, 6);
      if (on) { glEnable(GL_OUTLINE); for (int k = 0; k < 8; k++) glSetOutlineColor(k, c); } else glDisable(GL_OUTLINE); }
    setBrightness(3, (o_bri - 4) * 3);
    if (isDSiMode() && o_turbo != 2) setCpuClock(true); else if (isDSiMode()) setCpuClock(false);
    prof_full = o_detl == 2 || (o_detl == 0 && (fast_cpu || isDSiMode()));
    { static const u8 RR[2][3] = { { 1, 2, 2 }, { 2, 3, 3 } }; ring_r = RR[prof_full][o_dd]; gx_far = 10 + ring_r * 4; if (o_look == 0) { ring_r = 1; gx_far = 12; } }   // (Classic: the D38 view)
    int rich = o_look > 0 && mode != M_TITLE && mode != M_CAS;
    sky_colors(rich);
    if (rich) { REG_BLDCNT = BLEND_ALPHA | BLEND_SRC_BG0 | BLEND_DST_BACKDROP; sky_on = 1; }
    else { REG_BLDCNT = 0; sky_on = 0; }
    { static const int fn[3] = { 10, 20, 30 }, ff[3] = { 45, 60, 80 }; int F = gx_far * 4096;   // (Fog on: thick, from close; Rich and Toon: a haze at the end of the view only)
      if (o_fog) { fog_setup(F / 100 * fn[o_fogd], F / 100 * ff[o_fogd], rich); }
      else if (rich) { glFogColor(0, 0, 0, 0); fog_setup(F / 100 * 50, F / 100 * 94, 1); } else glDisable(GL_FOG); }
    { int sp = o_look == 0 ? 0 : o_look == 1 ? 1 : 2; static u8 shin[128] __attribute__((aligned(4)));   // highlights: a soft curve (Rich), two hard bands (Toon)
      for (int q = 0; q < 128; q++) { int t = q * 2; shin[q] = (u8)(sp == 2 ? (t > 200 ? 255 : t > 150 ? 110 : 0) : (t * t / 255) * t / 255); }
      for (int q = 0; q < 32; q++) GFX_SHININESS = (u32)shin[q * 4] | (u32)shin[q * 4 + 1] << 8 | (u32)shin[q * 4 + 2] << 16 | (u32)shin[q * 4 + 3] << 24;
      gx_spec = sp == 0 ? 0 : sp == 1 ? (RGB15(6, 6, 5) | BIT(15)) : (RGB15(9, 9, 8) | BIT(15)); }
    speed = o_spd + 1; snd_apply(); o_dirty = 0; if (tr_cheat_opt != (u8)o_cheat) trg_cheat_set(o_cheat);   // (D73)
}
// ---- (D70) OPTIONS: eight pages as touch tabs down the left of the bottom screen, big rows, the help for the chosen row on the top screen.
// Pages: GAME SCREEN SOUND CONTROLS TIME SAVE EXTRAS ABOUT. To add a row: add it to OPT above (at the end) and put its name in OPL below. Rows starting with @ are buttons.
typedef struct { const char *n, *d; } OpD;
static const OpD OPD[] = {
    { "Sim style", "How people look: Classic, Sims 3 or Chunky." }, { "Roofs", "Cutaway shows the room you are in. Always keeps roofs on. Hide takes them off." },
    { "Traffic", "How many cars drive on the streets." }, { "Needs speed", "At 1x with Real time Off: Slow 40s, Normal 20s, Fast 10s per neutral need point. Social is half rate. Includes Rex. Off stops passive loss." }, { "Message time", "How long a message stays on the screen." },
    { "Ground check", "Checks the ground under things. Best left on." }, { "3D look", "Classic is plain. Rich adds a sky and haze. Toon adds outlines." },
    { "Brightness", "Makes both screens lighter or darker." }, { "Sky", "The colour of the sky. Auto follows the time of day." }, { "Anti-alias", "Smooths rough edges. Off is a little faster." },
    { "Outlines", "Draws a dark line round things." }, { "Outline color", "The colour of those lines." }, { "Shadows", "Soft shadows under things." }, { "Lighting", "Light and shade on things." },
    { "Textures", "Patterns on the ground, walls and roofs." }, { "Item detail", "Detailed things look nicer but need more speed." }, { "Fog", "A thick haze in the distance." },
    { "Fog range", "How near the haze starts." }, { "Draw distance", "How far you can see. Near is faster." },
    { "Master volume", "How loud everything is." }, { "Music volume", "How loud the music is." }, { "Effects volume", "How loud clicks and sounds are." },
    { "Music source", "Songs plays the real tunes. Synth plays small beeps." }, { "Music track", "Pick a synth tune, or Auto." }, { "Song", "Pick a song, or Auto." },
    { "Shuffle songs", "Play songs in order, or at random." }, { "Title music", "Music on the title screen." }, { "Game music", "Music while you play." },
    { "Tap clicks", "A click when you touch the screen." }, { "Chimes", "Little tunes for good and bad news." }, { "Stereo", "Spread puts sounds to the left and right." },
    { "Hold repeat", "How fast a held button repeats. Hold LEFT or RIGHT to change fast." }, { "Hints bar", "Shows which buttons do what." },
    { "Camera", "How close the camera sits." }, { "Map spin", "How fast the map turns." },
    { "Clock", "Show the time with 12 or 24 hours." }, { "Game speed", "Fast-forward: speeds up walking, actions, the game clock and need decay together." }, { "Day length", "Real minutes per game day at 1x. Default 96; 384 and 768 are slower. DS clock overrides this. Needs speed is separate." },
    { "Real time", "Follows the DS date and clock. Resumes at the real time after menus; need loss is much slower." },
    { "Pause in menus", "On pauses Live panels and building. Off lets them run. Settings always pauses. DS clock catches up on resume." }, { "Boreagotchi time", "Game clock. LIVE keeps real time. Off pauses the pets." },
    { "Autosave", "Saves the world when a day ends." }, { "Save space", "Max uses more room on single-world chips only." },
    { "@Save now", "Writes your game to the save chip right now." }, { "@Reset all", "Puts every option back how it was. Tap twice." },
    { "Cheat traits", "Very strong traits for slots 7 to 10. No medals or high scores while one is on." },
    { "Frame rate", "Steady 30 is smooth. Up to 60 is faster when it can be." }, { "Turbo CPU", "Auto uses the fast processor of a DSi." },
    { "Detail", "Auto picks the detail from your DS." }, { "Poly meter", "Shows frames a second on the screen." },
};
static const char *const OPN[8] = { "GAME", "SCREEN", "SOUND", "CONTROLS", "TIME", "SAVE", "EXTRAS", "ABOUT" };
static const char *const OPL[8] = {
    "Sim style|Roofs|Traffic|Message time|Ground check|Cheat traits",
    "3D look|Brightness|Sky|Anti-alias|Outlines|Outline color|Shadows|Lighting|Textures|Item detail|Fog|Fog range|Draw distance",
    "Master volume|Music volume|Effects volume|Music source|Music track|Song|Shuffle songs|Title music|Game music|Tap clicks|Chimes|Stereo",
    "Hold repeat|Hints bar|Camera|Map spin",
    "Day length|Game speed|Needs speed|Pause in menus|Clock|Real time|Boreagotchi time",
    "Autosave|Save space|@Save now|@Reset all",
    "Frame rate|Turbo CPU|Detail|Poly meter",
    "" };
#define OP_ROWS 6   // rows on view
static int op_sel, op_top, op_n, op_ix[32], op_conf, op_hdir, op_hrow, op_hcnt, op_rd = 1, title_rd;
static u32 op_hnext, op_sg[24]; static int op_full;   // op_full: 1 bottom screen from scratch, 2 top screen from scratch
static const char *op_nm[32];
static int opt_find(const char *n, int len) { for (int i = 0; i < NOPT; i++) if ((int)strlen(OPT[i].name) == len && !strncmp(OPT[i].name, n, (size_t)len)) return i; return -1; }
static void op_build(void) {
    op_n = 0; const char *p = OPL[o_tab];
    while (*p && op_n < 32) { const char *e = p; while (*e && *e != '|') e++; int len = (int)(e - p);
        if (*p == '@') { op_ix[op_n] = -1 - (p[1] == 'R'); op_nm[op_n++] = p + 1; }   // -1 Save now, -2 Reset all
        else { int i = opt_find(p, len); if (i >= 0) { op_ix[op_n] = i; op_nm[op_n++] = OPT[i].name; } }
        p = *e ? e + 1 : e; }
    if (op_sel >= op_n) op_sel = op_n ? op_n - 1 : 0;
    if (op_sel < 0) op_sel = 0;
    if (op_top > op_sel) op_top = op_sel;
    if (op_sel >= op_top + OP_ROWS) op_top = op_sel - OP_ROWS + 1;
    if (op_top < 0) op_top = 0;
}
static const char *op_rname(int q, char *b) { if (op_ix[q] >= 0) return OPT[op_ix[q]].name; const char *s = op_nm[q]; int k = 0; while (s[k] && s[k] != '|' && k < 20) { b[k] = s[k]; k++; } b[k] = 0; return b; }
static const char *op_desc(int q) {
    char b[24], key[26]; const char *nm = op_rname(q, b); if (op_ix[q] < 0) { key[0] = '@'; strcpy(key + 1, nm); nm = key; }
    for (unsigned k = 0; k < sizeof OPD / sizeof OPD[0]; k++) if (!strcmp(OPD[k].n, nm)) return OPD[k].d;
    return ""; }
static int op_clamp_type(int i) { int c = opt_cnt(i); return c >= 9 && c <= 20; }   // volumes and brightness stop at the ends; the rest wrap round
static int op_change(int i, int dir) {   // dir -1 / +1 (d-pad, arrows), 2 a tap on the row (always forward and round); returns 1 if the value moved
    int c = opt_cnt(i), v = *OPT[i].v, nv = v;
    if (dir == 2) nv = (v + 1) % c; else if (op_clamp_type(i)) { nv = v + dir; if (nv < 0 || nv >= c) return 0; } else nv = (v + dir + c) % c;
    if (nv == v) return 0;
    if (OPT[i].v == &o_cheat && nv == 1 && !tr_cheat_ok) { if (op_cc > 0) { tr_cheat_ok = 1; op_cc = 0; } else { op_cc = 150; say("No medals or high scores. Tap again to turn on"); return 0; } }   // (D73: asked once)
    *OPT[i].v = nv;
    if (OPT[i].v == &o_day) ds_pacing_retime(&live_pacing, v, nv);
    if (OPT[i].v == &o_rt) live_pacing.minute_ticks = 0;
    o_dirty = 1; return 1;
}
static void op_reset(int all) {
    int prior_day = o_day, prior_rt = o_rt;
    if (!all) { for (int q = 0; q < op_n; q++) if (op_ix[q] >= 0 && OPT[op_ix[q]].v) *OPT[op_ix[q]].v = OPT[op_ix[q]].def; }
    else for (int i = 0; i < NOPT; i++) if (OPT[i].v && OPT[i].v != &o_smax && OPT[i].v != &o_tab) *OPT[i].v = OPT[i].def;
    o_pacing = DS_PACING_VERSION;
    if (prior_rt != o_rt) live_pacing.minute_ticks = 0;
    ds_pacing_retime(&live_pacing, prior_day, o_day);
    o_dirty = 1; snd_apply();
}
static int op_changed(int *tot) { int n = 0, t = 0; for (int q = 0; q < op_n; q++) if (op_ix[q] >= 0 && OPT[op_ix[q]].v) { t++; if (*OPT[op_ix[q]].v != OPT[op_ix[q]].def) n++; } *tot = t; return n; }
static void opt_enter(void) { opt_on = 1; if (o_tab < 0 || o_tab > 7) o_tab = 0; op_sel = op_top = 0; op_conf = op_hdir = 0; op_build(); op_full = 3; op_rd = 1; }
static void op_back(void) { opt_on = 0; op_hdir = 0; ui_snd(UI_BACK); if (opt_ret >= 0) { int m = opt_ret; opt_ret = -1; set_mode(m); } else title_rd = 1; }
static void op_page(int k) { k = (k + 8) % 8; if (k == o_tab) return; o_tab = k; op_sel = op_top = 0; op_conf = op_hdir = 0; op_build(); memset(op_sg + 1, 0, sizeof(u32) * 9); if (op_n < OP_ROWS) op_full |= 1; op_rd = 1; ui_snd(UI_MOVE); }
static void op_select(int q) { if (q < 0 || q >= op_n) return; if (q != op_sel) { op_sel = q; ui_snd(UI_MOVE); } if (op_sel < op_top) op_top = op_sel; if (op_sel >= op_top + OP_ROWS) op_top = op_sel - OP_ROWS + 1; op_rd = 1; }
static int op_can_save(void) { return sav_ok() && opt_ret >= 0 && lot_bx >= 0; }
static void op_action(int q) {
    if (op_ix[q] == -1) { if (!sav_ok()) say("No save chip found"); else if (!op_can_save()) say("Start a game first"); else { say(sav_write() ? "Game saved" : "Save failed"); ui_snd(UI_OK); } }
    else if (op_conf > 0) { op_reset(1); op_conf = 0; say("All options reset"); ui_snd(UI_OK); }
    else { op_conf = 90; ui_snd(UI_MOVE); say("Tap again to reset all"); }
    op_rd = 1;
}
static void op_use(int q, int dir) {   // A, a tap, or an arrow on row q
    if (op_ix[q] < 0) { if (dir == 2) op_action(q); return; }
    if (op_change(op_ix[q], dir)) { ui_snd(dir == 2 ? UI_OK : UI_MOVE); if (OPT[op_ix[q]].v == &o_sfx || OPT[op_ix[q]].v == &o_vol) sfx(1); }
    op_rd = 1;
}
static int op_rep_iv(int n) { int sc = o_rep == 0 ? 3 : o_rep == 1 ? 2 : 1; int iv = n < 4 ? 8 : n < 10 ? 4 : n < 24 ? 2 : 1; iv = (iv * sc + 1) / 2; return iv < 1 ? 1 : iv; }
static void op_reset_page(void) {
    if (op_conf > 0) { op_reset(0); op_conf = 0; say("Page reset"); ui_snd(UI_OK); } else { op_conf = 90; ui_snd(UI_MOVE); say("Tap again to reset this page"); }
    op_rd = 1;
}
static void op_touch(int tx, int ty) {
    if (ui_back_hit(tx, ty)) { op_back(); return; }
    if (tx < 50) { int k = ty / 24; if (k < 8) op_page(k); return; }
    if (o_tab == 7) return;
    if (hit(52, 162, 76, 24, tx, ty)) { op_reset_page(); return; }
    if (hit(130, 162, 24, 24, tx, ty)) { int t = op_top - 3; if (t < 0) t = 0; op_top = t; if (op_sel >= op_top + OP_ROWS) op_sel = op_top + OP_ROWS - 1; ui_snd(UI_MOVE); op_rd = 1; return; }
    if (hit(156, 162, 24, 24, tx, ty)) { int t = op_top + 3, mx = op_n - OP_ROWS; if (mx < 0) mx = 0; if (t > mx) t = mx; op_top = t; if (op_sel < op_top) op_sel = op_top; ui_snd(UI_MOVE); op_rd = 1; return; }
    for (int k = 0; k < OP_ROWS; k++) { int q = op_top + k; if (q >= op_n || !hit(52, 3 + k * 26, 196, 24, tx, ty)) continue;
        op_select(q); int dir = 2; if (op_ix[q] >= 0) { if (tx < 164 && tx >= 140) dir = -1; else if (tx >= 224) dir = 1; }
        if (op_ix[q] >= 0 && dir != 2) { op_hdir = dir; op_hrow = q; op_hcnt = 0; op_hnext = vbl_n + 20; }
        op_use(q, dir); return; }
}
static void op_keys(int held, int down) {   // d-pad with hold-to-repeat, A change, B back, L R pages, SELECT reset page
    int r = ui_rep(held, down, vbl_n);
    if (down & (KEY_B | KEY_START)) { op_back(); return; }
    if (down & KEY_L) { op_page(o_tab - 1); return; }
    if (down & KEY_R) { op_page(o_tab + 1); return; }
    if (o_tab == 7) return;
    if (down & (KEY_SELECT | KEY_X)) op_reset_page();
    if (r & KEY_UP) op_select(op_sel - 1);
    if (r & KEY_DOWN) op_select(op_sel + 1);
    if (op_sel < op_n) { if (r & KEY_LEFT) op_use(op_sel, -1); if (r & KEY_RIGHT) op_use(op_sel, 1); if (down & KEY_A) op_use(op_sel, 2); }
}
static void op_tick(int held) {   // a stylus held on an arrow repeats it; the reset question times out; a toast that ends is wiped
    if (op_hdir) { if (!(held & KEY_TOUCH)) op_hdir = 0; else if ((int)(vbl_n - op_hnext) >= 0 && op_hrow < op_n && op_ix[op_hrow] >= 0) { op_hcnt++; op_hnext = vbl_n + (u32)op_rep_iv(op_hcnt); if (op_change(op_ix[op_hrow], op_hdir)) { ui_snd(UI_MOVE); op_rd = 1; } } }
    if (op_conf > 0) { op_conf--; if (!op_conf) op_rd = 1; } if (op_cc > 0) op_cc--;
    static int lm; if ((msg_t > 0) != lm) { lm = msg_t > 0; op_rd = 1; }
}
static void op_arrow(int cx, int cy, int dir, u16 c) { for (int k = 0; k < 5; k++) rect(dir < 0 ? cx - 2 + k : cx + 2 - k, cy - k, 1, 2 * k + 1, c); }   // a small triangle pointing left (dir<0) or right
// The two screens are drawn straight into video memory, one part at a time: a part is drawn again only when what it shows has changed (op_sg keeps a number for each),
// so a key press redraws one or two rows, not 192 lines. (A whole 96 KB screen in main memory plus a copy took 17 ms: more than a frame.)
// op_sg, op_full: 1 bottom screen from scratch, 2 top screen from scratch
static void op_row(int k) {
    int q = op_top + k, y = 3 + k * 26, sel = q == op_sel; char nb[24], vb[16];
    rect(52, y, 196, 24, C15(2, 4, 12)); rect(53, y + 1, 194, 22, sel ? C15(12, 22, 31) : C15(6, 12, 26)); rect(53, y + 1, 194, 1, sel ? C15(20, 28, 31) : C15(9, 16, 29));
    if (op_ix[q] >= 0) { int i = op_ix[q], v = *OPT[i].v, c = opt_cnt(i), cl = op_clamp_type(i), ch = v != OPT[i].def; u16 dim = C15(4, 7, 14), on = C15(3, 7, 16);
        text_box(54, y, 86, 24, FS_BODY, TXT, AL_L, OPT[i].name);
        rect(140, y + 2, 24, 20, cl && v == 0 ? dim : on); op_arrow(152, y + 12, -1, cl && v == 0 ? C15(10, 12, 16) : C15(28, 30, 31));
        rect(164, y + 2, 58, 20, ch ? C15(5, 17, 8) : C15(2, 5, 13)); text_box(164, y + 2, 58, 20, FS_BODY, TXT, AL_C, opt_tok(i, v, vb));
        rect(224, y + 2, 24, 20, cl && v == c - 1 ? dim : on); op_arrow(236, y + 12, 1, cl && v == c - 1 ? C15(10, 12, 16) : C15(28, 30, 31)); }
    else ui_button(54, y + 2, 192, 20, op_rname(q, nb), op_ix[q] == -1 ? (op_can_save() ? 0 : 3) : (op_conf > 0 ? 2 : 0));
    if (sel) ui_focus(52, y, 196, 24);
}
static void op_draw_sub(void) {
    scr = scr_sub;
    if (op_full & 1) { backdrop(); memset(op_sg, 0, sizeof op_sg); ui_back_btn(); op_full &= ~1; }
    if (op_sg[0] != 1u + (u32)o_tab) { op_sg[0] = 1u + (u32)o_tab; for (int k = 0; k < 8; k++) { int y = k * 24, on = k == o_tab; rect(0, y, 50, 24, on ? C15(31, 31, 31) : C15(2, 4, 12)); rect(1, y + 1, on ? 52 : 48, 22, on ? C15(8, 18, 31) : C15(6, 10, 22)); text_box(0, y, on ? 52 : 50, 24, FS_BODY, TXT, AL_C, OPN[k]); } }
    if (o_tab == 7) {
        static const char *const L[] = { "BORE 2 for Nintendo DS", "Settings", "", "Touch and buttons both work.", "A change    B back", "L R switch pages", "Hold a key to repeat it.", "Tap an arrow and hold it too.", "SELECT resets the page." };
        if (!op_sg[1]) { op_sg[1] = 1; rect(54, 3, 194, 156, PANB); rect(56, 5, 190, 152, PAN); rect(52, 162, 128, 24, C15(18, 25, 31));
            for (int i = 0; i < 9; i++) if (L[i][0]) text(62, 12 + i * 16, i == 0 ? FS_HEAD : FS_BODY, i < 2 ? C15(31, 31, 20) : C15(26, 29, 31), L[i]); }
        return;
    }
    for (int k = 0; k < OP_ROWS; k++) { int q = op_top + k; if (q >= op_n) break; u32 sg = 0x80000000u | (u32)q << 20 | (q == op_sel) << 19 | (u32)(op_ix[q] >= 0 ? *OPT[op_ix[q]].v : op_ix[q] == -1 ? op_can_save() : op_conf > 0) << 8 | (u32)op_ix[q] & 0xFF;
        if (op_sg[1 + k] != sg) { op_sg[1 + k] = sg; op_row(k); } }
    { u32 sg = 0x80000000u | (u32)op_top << 8 | (u32)op_n; if (op_sg[8] != sg) { op_sg[8] = sg; rect(250, 3, 4, 156, C15(2, 4, 12));
        if (op_n > OP_ROWS) { int th_ = 156 * OP_ROWS / op_n; if (th_ < 10) th_ = 10; int ty_ = 3 + (156 - th_) * op_top / (op_n - OP_ROWS); rect(250, ty_, 4, th_, C15(24, 28, 31)); } } }
    { int tl = op_top > 0, bt = op_top + OP_ROWS < op_n; u32 sg = 0x80000000u | (u32)tl | (u32)bt << 1 | (u32)(op_conf > 0) << 2; if (op_sg[9] != sg) { op_sg[9] = sg;
        rect(52, 162, 128, 24, C15(18, 25, 31)); ui_button(52, 162, 76, 24, op_conf > 0 ? "Sure? Tap" : "Reset page", op_conf > 0 ? 2 : 3);
        ui_button(130, 162, 24, 24, "", tl ? 0 : 3); ui_button(156, 162, 24, 24, "", bt ? 0 : 3);
        for (int k = 0; k < 5; k++) { rect(142 - k, 170 + k, 2 * k + 1, 1, tl ? C15(31, 31, 31) : C15(18, 20, 24)); rect(168 - (4 - k), 170 + k, 2 * (4 - k) + 1, 1, bt ? C15(31, 31, 31) : C15(18, 20, 24)); } } }
}
static u32 op_psig(void) {   // what the preview shows: its own numbers
    if (o_tab == 1) return (u32)sky_now() | (u32)o_out << 3 | (u32)o_ocol << 4 | (u32)o_look << 7 | (u32)o_bri << 10 | 1u << 20;
    if (o_tab == 2) return (u32)o_vol | (u32)o_mus << 4 | (u32)o_sfx << 8 | 2u << 20;
    if (o_tab == 4) return (u32)(minutes % 1440) | (u32)ds_day_index(o_day) << 11 | (u32)o_spd << 14 | (u32)o_need << 16 | (u32)o_pause << 18 | (u32)o_rt << 19 | (u32)o_c24 << 20 | 4u << 24;
    if (o_tab == 7) return 7u << 20;
    int tot, n = op_changed(&tot); return (u32)n | (u32)tot << 8 | (u32)o_tab << 16 | 1u << 24;
}
static void op_draw_top(void) {
    scr = hud; char t[48], b[24];
    if (op_full & 2) { backdrop(); memset(op_sg + 10, 0, sizeof(u32) * 12); op_full &= ~2; ui_hints(179, "A:Change|B:Back|L R:Page|SEL:Reset"); }
    { u32 sg = 0x80000000u | (u32)o_tab << 8 | (u32)op_sel << 2 | (op_n > 0); if (op_sg[10] != sg) { op_sg[10] = sg;
        rect(4, 4, 248, 22, PANB); rect(6, 6, 244, 18, PANH); sprintf(t, "OPTIONS  >  %s", OPN[o_tab]); text_box(8, 6, 190, 18, FS_HEAD, TXT, AL_L, t);
        if (o_tab != 7 && op_n > 0) { sprintf(t, "%d / %d", op_sel + 1, op_n); text_box(196, 6, 52, 18, FS_BODY, C15(24, 28, 31), AL_R, t); } } }
    { int q = op_sel; u32 sg = 0x80000000u | (u32)o_tab << 8 | (u32)q | (u32)(o_tab != 7 && q < op_n && op_ix[q] >= 0 ? *OPT[op_ix[q]].v + 1 : 0) << 16; if (op_sg[11] != sg) { op_sg[11] = sg;
        rect(4, 30, 248, 72, PANB); rect(6, 32, 244, 68, PAN);
        if (o_tab == 7) { text(12, 38, FS_HEAD, TXT, "About"); ui_wrap(12, 58, 232, 13, 3, FS_BODY, C15(25, 28, 31), "Pick a page on the left. Each page has rows. Tap a row or use the arrows to change it."); }
        else if (q < op_n) { text(12, 37, FS_HEAD, TXT, op_rname(q, b));
            if (op_ix[q] >= 0) { char vb[16], db[16]; const Opt *o = &OPT[op_ix[q]]; sprintf(t, "Now: %s", opt_tok(op_ix[q], *o->v, vb)); text(12, 52, FS_BODY, C15(31, 31, 18), t);
                if (*o->v != o->def) { sprintf(t, "Normal: %s", opt_tok(op_ix[q], o->def, db)); text_box(130, 44, 116, 14, FS_SMALL, C15(22, 27, 31), AL_R, t); } }
            ui_wrap(12, 68, 232, 13, 3, FS_BODY, C15(25, 28, 31), op_desc(q)); } } }
    { u32 sg = op_psig(); if (op_sg[12] != sg) { op_sg[12] = sg; rect(4, 106, 248, 52, PANB); rect(6, 108, 244, 48, C15(5, 11, 22));   // the preview box: what the page is doing, shown live
        if (o_tab == 1) { static const u16 SKY[4] = { C15(14, 20, 31), C15(31, 18, 12), C15(3, 4, 10), C15(14, 28, 22) }; static const char *const SKN[4] = { "Day", "Sunset", "Night", "Mint" }, *const LKN[3] = { "Classic", "Rich", "Toon" };
            int sn = sky_now(); rect(8, 110, 110, 44, SKY[sn]); rect(8, 140, 110, 14, C15(10, 22, 8));
            if (o_out || o_look == 2) { static const u16 OC[4] = { C15(2, 2, 5), C15(0, 0, 0), C15(31, 31, 31), C15(31, 12, 20) }; rect(49, 113, 36, 36, o_out ? OC[o_ocol & 3] : C15(3, 3, 6)); }
            rect(51, 115, 32, 32, C15(14, 22, 28)); face(51, 115, 32, &sims[0]);
            sprintf(t, "Sky: %s", SKN[sn & 3]); text(124, 114, FS_BODY, TXT, t); sprintf(t, "Look: %s", LKN[o_look % 3]); text(124, 128, FS_BODY, TXT, t);
            sprintf(t, "Light: %+d", o_bri - 4); text(124, 142, FS_BODY, TXT, t); }
        else if (o_tab == 2) { static const char *const nm[3] = { "Master", "Music", "Effects" }; const int *vv[3] = { &o_vol, &o_mus, &o_sfx };
            for (int k = 0; k < 3; k++) { text(12, 114 + k * 14, FS_BODY, TXT, nm[k]); for (int j = 0; j < 10; j++) rect(80 + j * 16, 112 + k * 14, 13, 10, j < *vv[k] ? (k == 0 ? C15(10, 26, 10) : k == 1 ? C15(10, 20, 31) : C15(31, 24, 8)) : C15(3, 6, 14)); } }
        else if (o_tab == 4) {
            if (o_rt) snprintf(t, sizeof t, "DS clock (resumes at real time)");
            else snprintf(t, sizeof t, "Day: %d min at 1x  /  %dx now", ds_day_minutes(o_day), o_spd + 1);
            text_box(12, 110, 232, 13, FS_BODY, TXT, AL_L, t);
            if (!o_need) snprintf(t, sizeof t, "Needs: passive loss off");
            else snprintf(t, sizeof t, "Needs: ~%ds/point at 1x", (ds_need_interval(o_need, o_rt) + 30) / 60);
            text_box(12, 125, 232, 13, FS_BODY, TXT, AL_L, t);
            snprintf(t, sizeof t, "Live panels: %s", o_pause ? "paused" : "continue");
            text_box(12, 140, 232, 13, FS_BODY, TXT, AL_L, t);
        }
        else if (o_tab == 7) { text(12, 114, FS_BODY, TXT, "BORE 2 on DS"); text(12, 132, FS_BODY, C15(25, 28, 31), "Made for touch and buttons."); }
        else { int tot, n = op_changed(&tot); sprintf(t, "%d of %d changed from normal", n, tot); text(12, 114, FS_BODY, TXT, t); text(12, 132, FS_BODY, C15(25, 28, 31), n ? "Green values are changed." : "All rows are at normal."); } } }
    { u32 sg = msg_t > 0 ? (u32)(uintptr_t)msg | 1u : 0; if (op_sg[13] != sg) { op_sg[13] = sg; backdrop_y(159, 178); if (msg_t > 0) toast(128, 162, msg); } }
}
#ifdef DSTEST
volatile int dbg_op[2];   // dbg_ui: ticks of the last draw_hud, draw_top_status, draw_ui (+ off_show)   // ticks (33.5 MHz) of the last Options draw: bottom screen, top screen
static void op_draw(void) { u32 a = prof_now(); op_draw_sub(); u32 b = prof_now(); op_draw_top(); u32 c = prof_now(); dbg_op[0] = (int)(b - a); dbg_op[1] = (int)(c - b); op_rd = 0; }
#else
static void op_draw(void) { op_draw_sub(); op_draw_top(); op_rd = 0; }
#endif
#include "logo_rects.h"
static void draw_logo(int x0, int y0, int num, int den) {   // the BORE 2 logo, scaled num/den
    for (int i = 0; i < LOGO_N; i++) { int x = x0 + LOGO_R[i].x * num / den, y = y0 + LOGO_R[i].y * num / den;
        int w = x0 + (LOGO_R[i].x + LOGO_R[i].w) * num / den - x, h = y0 + (LOGO_R[i].y + LOGO_R[i].h) * num / den - y; if (w < 1) w = 1; if (h < 1) h = 1;
        rect(x, y, w, h, LOGO_P[LOGO_R[i].c] | BIT(15)); }
}
// Use the journal copy selected by Continue, even after leaving a new
// creator or backing out of the first map. Never load a world to preview it.
typedef struct { Sim resident; char name[20]; int funds, days, minutes; u32 seed; } TitlePreview;
static const TitlePreview *title_preview(void) {
    static TitlePreview saved;
    static SavHdr last;
    static int slot = -1, world = -1;
    if (sav_have < 0 || sav_have > 1) { slot = -1; return NULL; }
    SavHdr h;
    memcpy(&h, sav_sh[sav_have], sizeof h);
    // Navigation redraws the title repeatedly. Decode once per journal entry.
    if (world == sav_active && slot == sav_have && !memcmp(&last, &h, sizeof h)) return &saved;
    slot = -1;
    if (!sav_valid(sav_have) ||
        h.rawlen < sizeof(SavCore) + sizeof sname + sizeof sims + sizeof crt ||
        unrle(sav_sh[sav_have] + sizeof h, (int)h.clen, sav_raw, sizeof sav_raw) != (int)h.rawlen)
        return NULL;
    SavCore c;
    memcpy(&c, sav_raw, sizeof c);
    if (c.nsim < 1 || c.nsim > SIM_MAX || c.ctl < 0 || c.ctl >= c.nsim ||
        c.minutes < 0 || c.days < 0) return NULL;
    const u8 *names = sav_raw + sizeof c;
    memcpy(saved.name, names + c.ctl * sizeof sname[0], sizeof saved.name);
    saved.name[sizeof saved.name - 1] = 0;
    Sim *m = &saved.resident;
    memcpy(m, names + sizeof sname + c.ctl * sizeof *m, sizeof *m);
    if (m->skin >= 6 || m->hcol >= 6 || m->shirt >= 6) return NULL;
    saved.funds = c.funds; saved.days = c.days; saved.minutes = c.minutes; saved.seed = (u32)c.seed;
    last = h; slot = sav_have; world = sav_active;
    return &saved;
}
static void title_scan(void) {
    title_latest = -1; sav_order = 0; sav_active = 0;
    memset(title_cards, 0, sizeof title_cards);
    for (int i = 0; i < sav_worlds; i++) {
        sav_active = i; sav_probe();
        if (sav_have < 0) continue;
        WorldCard *card = &title_cards[i]; card->saved = 1;
        const TitlePreview *p = title_preview();
        if (p) {
            memcpy(card->name, p->name, sizeof card->name);
            card->days = p->days; card->funds = p->funds; card->seed = p->seed;
        }
        if (title_latest < 0 || (int)((u32)sav_seq - sav_order) > 0) {
            title_latest = i; sav_order = (u32)sav_seq;
        }
    }
    sav_active = title_latest >= 0 ? title_latest : 0; sav_probe();
    title_worlds = 0; title_setup = -1;
    slot_sel = title_latest >= 0 ? 0 : 1; title_rd = 1;
}
static void draw_title_preview(void) {
    const TitlePreview *p = title_preview();
    if (!p) {
        if (sav_have >= 0) {
            panel(8, 64, 240, 120, "Saved life");
            text_box(16, 108, 224, 18, FS_HEAD, TXT, AL_C, "Preview unavailable");
            text_box(16, 128, 224, 16, FS_BODY, TXT, AL_C, "Choose Continue to try loading.");
        } else {
            panel(8, 64, 240, 120, "Start your first life");
            text_box(16, 103, 224, 16, FS_HEAD, TXT, AL_C, "Create a Bore");
            text_box(16, 125, 224, 14, FS_BODY, TXT, AL_C, "Buy your first home in Bore City.");
        }
        return;
    }
    char t[40];
    panel(8, 64, 240, 120, "Saved life");
    rect(110, 86, 36, 36, C15(31, 31, 31));
    draw_portrait(112, 88, 32, &p->resident, 0, EX_NEU);
    text_box(14, 124, 228, 18, FS_HEAD, TXT, AL_C, p->name);
    house_icon(34, 146, 20, C15(30, 18, 12));
    snprintf(t, sizeof t, "$%d", p->funds);
    text_box(12, 165, 70, 16, FS_NUM, TXT, AL_C, t);
    rect(112, 146, 20, 18, C15(31, 31, 31)); rect(114, 148, 16, 3, C15(28, 8, 8));
    snprintf(t, sizeof t, "Day %u", (unsigned)p->days + 1u);
    text_box(82, 165, 80, 16, FS_BODY, TXT, AL_C, t);
    rect(194, 146, 20, 20, C15(31, 31, 31)); rect(196, 148, 16, 16, C15(22, 26, 31));
    rect(204, 150, 1, 7, C15(2, 4, 12)); rect(204, 157, 5, 1, C15(2, 4, 12));
    clk(t, p->minutes % 1440);
    text_box(162, 165, 82, 16, FS_NUM, TXT, AL_C, t);
}
static void draw_title(void) {
    scr = offbuf; backdrop(); draw_logo(78, 3, 2, 3); draw_title_preview();
    off_show(hud); scr = offbuf;
    if(title_help){help_draw();off_show(scr_sub);return;}
    backdrop();text_box(8,3,240,20,FS_HEAD,TXT,AL_L,"Your life in BORE 2");
    if (title_setup >= 0) {
        text_box(8,3,240,20,FS_HEAD,TXT,AL_L,"Create world");
        static const char *const options[] = {"San Boreas", "New map", "Create a Bore"};
        for (int i = 0; i < 3; i++) flow_row(28 + 25*i, options[i], title_row == i);
        text_box(200, 31 + title_generated*25, 36, 17, FS_BODY, TXT, AL_C, "Set");
        chip(8,162,112,24,"Back",title_row == 3);
    } else if (title_worlds) {
        text_box(8,3,240,20,FS_HEAD,TXT,AL_L,"Worlds");
        for (int i = 0; i < sav_worlds; i++) {
            char name[32]; WorldCard *card = &title_cards[i];
            snprintf(name,sizeof name,"World %d   %.19s",i+1,card->saved ? card->name : "Empty");
            flow_row(28+25*i,name,title_row==i);
            chip(192,30+25*i,54,20,card->saved ? "Play" : "Create",0);
        }
        if (sav_worlds == 1) text_fit(12,119,FS_BODY,232,TXT,"One world on this save chip.");
        if (title_row < sav_worlds && title_cards[title_row].saved) {
            char details[36]; WorldCard *card = &title_cards[title_row];
            snprintf(details,sizeof details,"Day %d   $%d",card->days+1,card->funds);
            text_fit(12,140,FS_BODY,232,TXT,details);
        }
        chip(8,162,112,24,title_del_armed?"Confirm delete":"Delete world",title_del_armed);
        chip(136,162,112,24,"Back",title_row == sav_worlds);
    } else if(title_new_kind){
        text_box(12,28,232,20,FS_HEAD,TXT,AL_L,"Start a new life?");
        ui_wrap(12,55,232,11,4,FS_BODY,TXT,"Your saved life stays for now. Saving or autosaving the new life will replace it.");
        chip(12,112,232,28,"Keep saved life",title_confirm_sel==0);
        chip(12,148,232,28,"Start new life",title_confirm_sel==1);
    }else{
        static const char *const names[]={"Continue","Create a Bore","Settings","How to play"};
        int first = title_latest < 0;
        for(int i=first;i<4;i++) flow_row(28+25*(i-first),names[i],slot_sel==i);
        if (!first) chip(8,162,112,24,title_del_armed?"Confirm delete":"Delete save",title_del_armed);
        chip(136,162,112,24,"Worlds",slot_sel == 4);
    }
    if(msg_t>0)toast(128,16,msg);
    off_show(scr_sub);
}
#include "ds_games.c"   // (D44) the PS1's mini-games
#include "ds_trgame.h"  // (D73) the traits: who has which, the counters, the save block
#include "ds_trui.h"    // (D73) the trait and wish pickers, the traits page
static void new_household(u32 new_seed) {
    town_resident=1;town_legacy=0;
    memset(peer_meetings,0,sizeof peer_meetings);
    pacing_reset();
    zone = 0; isl_wood = isl_stone = isl_leaves = isl_spear = isl_shells = 0; isl_food = 3; isl_secrets = 0; farm_reset();
    if (bm_gen != BM_GEN_CURRENT || (u32)seed != new_seed) {
        bm_gen = BM_GEN_CURRENT; seed = (int)new_seed; town_legacy = 0;
        bm_new(new_seed); pop_build();
    }
    minutes = 11 * 60 + 40; lsv_n = lsv_next = 0; live_clear_panels();
    st_days = st_born = st_died = 0; nown = 0; home_bx = home_by = -1; funds = 6500; life_reset(); rt_jump = 1; mg_reset();
    lot_seed = (u32)minutes * 7919u + 17; memset(sims, 0, sizeof sims); memset(sname, 0, sizeof sname);
    lot_reset(); lot_bx = -1; lot_by = -1; Sim *m = &sims[0]; m->skin = (u8)(minutes % 6); m->hair = (u8)(minutes % NHAIRD); m->hcol = (u8)(minutes % 6); m->shirt = (u8)(minutes % 6); m->beard = BEARDV; m->fc = 0;
    for (int q = 0; q < PMN; q++) m->pm[q] = 50; m->cc[0] = m->cc[1] = m->cc[2] = 0; memset(csx, 0, sizeof csx); trg_begin();
    cur_set = bm_capital(); town_pick(cur_set); map_x0 = map_y0 = -1;
}
static void live_clear_panels(void) {
    menu_open = popup = jobui = juke = travel_ui = craft_ui = farm_ui = mg_ui = 0;
    cam_drag = action_sel = soc_page = 0;
}
static int map_navigation_back(int down) {
    if (!(down & (KEY_B | KEY_START))) return 0;
    if (ne_on) { ne_on = 0; return 1; }
    live_clear_panels();
    if (lot_bx >= 0) set_mode(M_LIVE);
    else { set_mode(M_TITLE); title_scan(); }
    ui_snd(UI_BACK);
    return 1;
}
static void map_visit(void) {
    BInfo b; bm_block(sel_x, sel_y, &b);
    if (b.terrain == BT_SEA) { say("Cannot visit the sea"); return; }
    if (!nown) {
        int price = starter_price(&b, sel_x, sel_y);
        if (!price || funds < price) { say(price ? "That home is over budget" : "Choose a vacant home"); return; }
        funds -= price; own_add(sel_x, sel_y); say("Welcome home!");
    }
    if (home_bx < 0 && lot_owned(sel_x, sel_y)) { home_bx = sel_x; home_by = sel_y; }
    zone = Z_CITY;
    if (lot_bx != sel_x || lot_by != sel_y) lot_go(sel_x, sel_y);
    else { if (!nb_ok) { nb_load(); city_spawn(); } nb_ok = 1; live_clear_panels(); set_mode(M_LIVE); }
    life_ver++;
}
static int title_continue(void) {
    if (sav_have < 0) return 0;
    if (!sav_apply()) { say("Could not load. Your save is kept."); return 0; }
    live_clear_panels();
    if (lot_bx >= 0) { city_spawn(); nb_ok = 1; set_mode(M_LIVE); }
    else set_mode(M_MAP);
    say("Welcome back!"); life_ver++;
    return 1;
}
static int menu_save_title(void) {
    if (!sav_ok()) { menu_open = 1; say("No save chip. Your life is still open."); return 0; }
    if (lot_bx < 0 || !sav_write()) { menu_open = 1; say("Save failed. Your life is still open."); return 0; }
    live_clear_panels(); set_mode(M_TITLE); title_scan();
    return 1;
}
static int editor_controls(int down) {
    if (down & (KEY_B | KEY_START)) {
        int cancel = !(down & KEY_START) && (down & KEY_B) && (pick >= 0 || drag || buy_categories);
        drag = 0; move_obj = pick = -1; cam_drag = 0; ui_ver++;
        buy_categories = 0;
        if (!cancel) set_mode(M_LIVE);
        return 0;
    }
    if (mode == M_BUILD && (down & KEY_A) && (tool == 0 || tool == 2)) {
        LV = ed_lv; build_apply(pcy * GN + pcx); down &= ~KEY_A;
    }
    return down;
}
static void title_begin(int slot, u32 new_seed) {
    title_new_kind = title_help = 0; title_del_armed = 0;
    sav_active = slot; sav_probe();
    title_worlds = 0; title_setup = -1;
    new_household(new_seed);
    cas_enter(); set_mode(M_CAS);
    slot_sel = title_latest >= 0 ? 0 : 1;
}
static void title_open_worlds(void) {
    title_worlds = 1; title_setup = -1;
    title_row = title_latest >= 0 ? title_latest : 0; title_rd = 1;
}
static void title_open_world(int slot) {
    title_del_armed = 0;
    if (title_cards[slot].saved) {
        sav_active = slot; sav_probe();
        if (title_continue()) title_worlds = 0;
        else { sav_active = title_latest >= 0 ? title_latest : 0; sav_probe(); }
    } else { title_setup = slot; title_generated = title_row = 0; }
    title_rd = 1;
}
static void title_setup_choose(int row) {
    if (row < 2) title_generated = row;
    else if (row == 3) { title_row = title_setup; title_setup = -1; }
    else {
        u32 next = 1234;
        if (title_generated) {
            next = hsh((u32)seed ^ (u32)vbl_n ^ (sav_order * 40503u));
            for (int i = 0; i < sav_worlds; i++) if (next == title_cards[i].seed || next == 1234) { next++; i = -1; }
        }
        title_begin(title_setup, next);
    }
    title_rd = 1;
}
static void title_choose(int choice) {
    title_del_armed = 0;
    if (choice == 0) { sav_active = title_latest >= 0 ? title_latest : 0; sav_probe(); title_continue(); return; }
    if (choice == 1) {
        for (int i = 0; i < sav_worlds; i++) if (!title_cards[i].saved) { title_begin(i, 1234); return; }
        if (sav_worlds == 1) { title_new_kind = 1; title_confirm_sel = 0; title_rd = 1; }
        else title_open_worlds();
    } else if (choice == 2) opt_enter();
    else if (choice == 3) { title_help = 1; help_page = 0; title_rd = 1; }
    else title_open_worlds();
}

static void title_delete(int slot) {
    if (slot < 0 || slot >= sav_worlds || !title_cards[slot].saved || !sav_ok()) {
        title_del_armed = 0; say("No saved life to delete"); return;
    }
    if (!ds_confirm_twice((u32)vbl_n, &title_del_stamp, &title_del_armed, TITLE_DELETE_CONFIRM_FRAMES)) {
        say("Tap Delete again to confirm"); title_rd = 1; return;
    }
    int library = title_worlds;
    sav_active = slot;
    u8 zero[sizeof(SavHdr)] = {0};
    for (int k = 0; k < sav_copies(); k++) cardWriteEeprom(sav_addr(k),zero,sizeof zero,sav_type);
    // The old 8 KiB B header may remain inside a migrated large EEPROM.
    if (!slot && sav_type == 2 && SAV_STRIDE == 32768) cardWriteEeprom(4096,zero,sizeof zero,sav_type);
    title_del_armed = 0; title_scan();
    if (library) title_open_worlds();
    say(title_cards[slot].saved ? "Delete failed" : "Saved life deleted");
}

static void title_touch(int tx, int ty) {
    if (title_help) {
        if (hit(DS_BACK_X,DS_BACK_Y,DS_BACK_W,DS_BACK_H,tx,ty)) title_help = 0;
        else if (hit(8,168,48,24,tx,ty)) help_page = ds_help_page(help_page,-1);
        else if (hit(60,168,48,24,tx,ty)) help_page = ds_help_page(help_page,1);
        title_rd = 1; return;
    }
    if (title_new_kind) {
        if (hit(12,112,232,28,tx,ty)) { title_new_kind = 0; title_rd = 1; }
        else if (hit(12,148,232,28,tx,ty)) title_begin(0, 1234);
        return;
    }
    if (title_setup >= 0) {
        for (int i = 0; i < 3; i++) if (hit(8,28+25*i,240,24,tx,ty)) { title_row=i; title_setup_choose(i); return; }
        if (hit(8,162,112,24,tx,ty)) title_setup_choose(3);
        return;
    }
    if (hit(8,162,112,24,tx,ty)) {
        title_delete(title_worlds ? title_row : title_latest); return;
    }
    title_del_armed = 0;
    if (hit(136,162,112,24,tx,ty)) {
        if (title_worlds) { title_worlds = 0; title_rd = 1; } else title_open_worlds();
        return;
    }
    if (title_worlds) {
        for (int i = 0; i < sav_worlds; i++) if (hit(8,28+25*i,240,24,tx,ty)) {
            title_row = i; title_rd = 1;
            if (tx >= 192) title_open_world(i);
            return;
        }
        return;
    }
    int first = title_latest < 0;
    for (int i=first;i<4;i++) if (hit(8,28+25*(i-first),240,24,tx,ty)) { slot_sel=i; title_choose(i); return; }
}
static void open_opts(void) { opt_ret = mode; set_mode(M_TITLE); opt_enter(); }
static void set_mode(int m) {
    if ((m == M_BUY || m == M_BUILD) && lot_bx >= 0 && !lot_owned(lot_bx, lot_by)) { say("Not your lot: buy it on the Map"); return; }
    if ((m == M_BUY || m == M_BUILD) && mode == M_LIVE) ed_lv = slv[ctl];   // (D36) Buy and Build start on your sim's storey
    if (m != M_LIVE && on_board) skate_off();
    if (m != M_LIVE) mg_ui = 0;
    if (m != M_TITLE) title_del_armed = 0;
    mode = m;
    if (m == M_LIVE) { lcdMainOnBottom(); } else { lcdMainOnTop(); scr = hud; hud_clear(); bub_hide(); }
}
static void menu_do(int k) {
    menu_open = 0; action_sel = 0;
    if (k == DM_CONTACTS) { popup = 6; contact_sel = 0; msg_t = 0; return; }
    if (k == DM_GAMES || k == 10) { gm_open(); return; }
    if (k == DM_FURNISH) { set_mode(M_BUY); pick = -1; buy_categories = 0; catalog_clamp(); }
    else if (k == DM_BUILD) set_mode(M_BUILD);
    else if (k == DM_MAP) { if (lot_bx >= 0 && lot_bx < 2000) { sel_x=lot_bx; sel_y=lot_by; } set_mode(M_MAP); }
    else if (k == DM_SAVE) { if (!sav_ok()) say("No save chip found"); else say(sav_write() ? "Game saved" : "Save failed. Your life is still open."); }
    else if (k == DM_SETTINGS) open_opts();
    else if (k == DM_TITLE) menu_save_title();
    else if (k == DM_ADOPT) pet_open();
    else if (k == DM_CAREER) jobui = 1;
    else if (k == DM_MUSIC) juke = 1;
    else if (k == DM_HOUSEHOLD) { household_sel = cur_sim >= 0 && cur_sim < nsim ? cur_sim : ctl; popup=7; }
    else if (k == DM_HELP) { help_page=0; popup=8; }
    else if (k == DM_GOALS) {
        int known=life_goals_mask();
        while(action_sel<DAYS_N-1&&(known&(1<<action_sel)))action_sel++;
        info_pg=4;popup=10;life_ver++;
    }
    else if (k == DM_LIFE || k == DM_NEEDS || k == DM_TRAITS || k == DM_WISH) {
        info_pg = k==DM_NEEDS ? 0 : k==DM_LIFE ? 1 : k==DM_TRAITS ? 2 : 3; life_ver++;
    }
}
static void popup_pick(int k) {   // (D82) a button of the thing's popup (touch, and the island test): what it offers, done
    if (k < 0 || k >= popup_n || k >= 8 || popup_i < 0 ||
        popup_i >= nobj) {
        popup = 0; say("That item is no longer here"); return;
    }
    int cd = popup_code[k]; Sim *m = &sims[ctl]; const Obj *ob = &objs[popup_i]; popup = 0;
                if(cd==WORLD_OUT_0||cd==WORLD_OUT_1||cd==WORLD_TRIP||cd==WORLD_HEIST){
                    int tx,ty;
                    int outing = cd == WORLD_OUT_0 || cd == WORLD_OUT_1;
                    if(!act_stand(m,popup_i,&tx,&ty,outing)){say("No clear way to reach that");return;}
                    if(outing){
                        int g=outing_group(nb[1][1].lot,0),id=living_outing_index(g,cd-WORLD_OUT_0,(minutes/1440)%7);
                        if(id<0){say("No session here");return;}
                        cd=128+id;
                    }
                    m->tx=tx;m->ty=ty;m->act=WORLD_DS_PENDING;m->act_amt=cd;m->face=1;m->act_obj=popup_i;m->act_left=0;
                }
                else if (cd < 0) start_act(m, popup_i, -1);
                else if (cd >= 100) farm_do(cd, ctl, popup_i);   // (D38) the farm
                else if (cd < 81) {
                    int tx, ty;
                    if (!act_stand(m, popup_i, &tx, &ty, 0)) say("No clear way to reach that");
                    else {
                        m->tx = tx; m->ty = ty; m->act = cd; m->act_amt = 0;
                        m->face = cd < 80 ? gather_len(cd - 60) : 1;
                        m->act_obj = popup_i; m->act_left = 0;
                    }
                }
                else if (cd == 81) service_open(SERVICE_CRAFT); else if (cd == 82) raft_sail(); else if (cd == 83) service_open(SERVICE_TRAVEL);
                else if (cd == 86) { int g_ = arcade_game_at(ob->x, ob->y), pr_ = ag_price(g_); if (funds < pr_) say("Your wallet says no!"); else { funds -= pr_; ag_open(g_); } }   // (D46)
                else if (cd == 87) ag_open(99);
                else if (cd >= 90 && cd <= 96) gt_furn(cd);   // (D53) the Boreagotchi things
                else if (cd == 85) { obj_delete(popup_i); has_board = 1; say("A skateboard! Menu > Board rides it"); skate_on(); }   // (D44: the PS1's PICKBOARD)
}
static void live_touch(int tx, int ty) {
    if(popup==10){
        if(hit(DS_BACK_X,DS_BACK_Y,DS_BACK_W,DS_BACK_H,tx,ty))popup=0;
        else if(hit(8,22,240,22*DAYS_N,tx,ty))days_choose((ty-22)/22);
        return;
    }
    if (popup==7){household_touch(tx,ty);return;}
    if (popup==8){help_touch(tx,ty);return;}
    if (popup>=1&&popup<=3){interaction_touch(tx,ty);return;}
    if (mg_ui) return;   // (D46: the mini-game reads the stylus itself)
    if (popup == 6) { contacts_touch(tx, ty); return; }
    if (jobui) { job_touch(tx, ty); return; }
    if (travel_ui) { travel_touch(tx, ty); return; }
    if (craft_ui) { craft_touch(tx, ty); return; }
    if (farm_ui) { farm_touch(tx, ty); return; }
    if (juke) { juke_touch(tx, ty); return; }
    if (popup==4) { pet_touch(tx,ty); return; }
    if (popup) {
        if (popup == 5) {
            if (hit(42, 126, 116, 24, tx, ty)) {
                int idx = popup_i; popup = 0;
                if (idx < 0 || idx >= nobj || OBJ_ID(&objs[idx]) != ID_STAIRS) {
                    say("Stairs are no longer there"); return;
                }
                Sim *m = &sims[ctl]; const Obj *st = &objs[idx];
                int fx, fy, gx, gy, to_lv;
                int prev = LV; LV = slv[ctl];
                int accessible = LV == OBJ_LV(st) + 1 &&
                                 ds_stairs_points(st->x, st->y, st->rot & 3,
                                                  OBJ_LV(st), UPN, 1, GN,
                                                  &fx, &fy, &gx, &gy, &to_lv);
                if (accessible) accessible = !obj_solid(fx, fy);
                LV = prev;
                if (!accessible) { say("No clear upper stair landing"); return; }
                m->tx = fx * 16; m->ty = fy * 16; m->act = 51;
                m->act_amt = 0; m->face = 1; m->act_obj = idx; m->act_left = 0;
            } else if (hit(162, 126, 52, 24, tx, ty)) popup = 0;
            return;
        }
        return; }
    if (menu_open) { menu_touch(tx,ty); return; }
    if (hit(2, 2, 26, 26, tx, ty)) { set_mode(M_MAP); return; }
    if (hit(104, 168, 48, 24, tx, ty)) { menu_open = 1; return; }
    if (on_board) { if (hit(196, 168, 58, 22, tx, ty)) { skate_off(); say("Off the board"); } return; }   // (D44: riding, the lot takes no taps)
    if (hit(62, 168, 30, 22, tx, ty)) { cam_on ^= 1; return; }
    if (hit(36, 168, 24, 22, tx, ty)) { speed = speed == 1 ? 2 : speed == 2 ? 3 : 1; o_spd = speed - 1; return; }
    if (hit(0, 158, 34, 34, tx, ty)) { cur_sim = ctl; return; }
    for (int i = 0; i < nsim; i++) if (hit(132 + i * 21, 2, 20, 27, tx, ty)) { cur_sim = i; if (stage_of(sims[i].age) > 0) ctl = i; return; }
    int vl = slv[ctl], cx, cy; LV = vl; if (!pick_cell_h(tx, ty, 40 + vl * WHF, &cx, &cy)) return;
    Sim *walker = &sims[ctl];
    if (free_walk(walker) && fdiv(walker->x + 8, 16) == cx && fdiv(walker->y + 8, 16) == cy) {
        // Stop at the current position. The next walk uses the normal
        // between-centres recovery and rechecks any edited walls.
        walker->tx = walker->wx = walker->x;
        walker->ty = walker->wy = walker->y;
        cur_sim = ctl;
        return;
    }
    for (int i = 0; i < nsim; i++) { int sx = fdiv(sims[i].x + 8, 16), sy = fdiv(sims[i].y + 8, 16); if (slv[i] == vl && sx == cx && sy == cy) { cur_sim = i; if (i != ctl) { popup = 2; popup_i = i; soc_page = action_sel = 0; } return; } }
    if (!vl && dog_have && fdiv(dog.x + 8, 16) == cx && fdiv(dog.y + 8, 16) == cy) { pet_open(); return; }
    for (int k = 0; k < CITN && !vl; k++) { const Cit *c = &cits[k]; if (!cit_vis(c)) continue; int sx = fdiv(c->x + 8, 16), sy = fdiv(c->y + 8, 16); if (sx == cx && sy == cy) { popup = 3; popup_i = k; soc_page = action_sel = 0; return; } }
    int o = pick_obj(tx, ty); if (o < 0) o = obj_at(cx, cy); if (o >= 0) { popup = 1; popup_i = o; action_sel = 0; popup_n = obj_acts(o, popup_lab, popup_code); return; }
    if (vl && cx >= 0 && cy >= 0 && cx < GN && cy < GN && !uflr[vl - 1][cy][cx]) { int st = stairs_below(vl, cx, cy); if (st >= 0) { popup = 5; popup_i = st; } return; }   // (D36) the top of a flight: Go Down; open air elsewhere
    if (cx >= -SLC && cy >= -SLC && cx < SLC * 2 && cy < SLC * 2) {
        int sx = fdiv(sims[ctl].x + 8, 16), sy = fdiv(sims[ctl].y + 8, 16);
        int nx, ny;
        if (obj_solid(cx, cy) ||
            ((cx != sx || cy != sy) && !next_cell(sx, sy, cx, cy, &nx, &ny))) {
            say("Can't walk there"); return;
        }
        cur_sim = ctl; sims[ctl].tx = cx * 16; sims[ctl].ty = cy * 16;
        sims[ctl].act = -1; sims[ctl].act_left = 0;
    }
}

/* One owner for the whole input pass, including the frame a modal closes.
 * Follow/smoothing and simulation stay in the main loop; only user camera
 * changes are suspended. A new press is required after a suspended drag. */
static int live_hud_hit(int tx, int ty) {
    return hit(2,2,26,26,tx,ty) || hit(132,2,nsim*21,27,tx,ty) ||
           hit(0,158,34,34,tx,ty) || hit(36,168,24,22,tx,ty) ||
           hit(62,168,30,22,tx,ty) || hit(104,168,48,24,tx,ty) ||
           (on_board && hit(196,168,58,22,tx,ty));
}
static int live_controls(int held, int down, int steps, int tx, int ty, int *forced) {
    int modal_at_entry = live_modal_open();
    if (modal_at_entry) cam_drag = 0;
    if (mode != M_LIVE || opt_on) { cam_drag = 0; return down; }
    if(popup==9){
        if(down)pet_center_input(held,down,tx,ty);
        return 0;
    }
    if (jobui==2 && (down&KEY_B) && !(down&KEY_START)) {
        jobui=1; action_sel=0; ui_snd(UI_BACK); return down&~(KEY_A|KEY_B|KEY_TOUCH);
    }
    if ((down & (KEY_B | KEY_START)) && (menu_open || popup || jobui || juke || travel_ui || craft_ui || farm_ui)) {
        menu_open = popup = jobui = juke = travel_ui = craft_ui = farm_ui = 0;
        cam_drag = 0; down &= ~(KEY_B | KEY_START); ui_snd(UI_BACK); return down;
    }
    if ((down & KEY_START) && !jobui && !juke && !popup && !mg_ui && !travel_ui && !craft_ui && !farm_ui) {
        menu_open ^= 1; cam_drag = 0; ui_snd(menu_open ? UI_OK : UI_BACK); return down;
    }
    if (mg_ui) { mg_frame(held, down, steps, tx, ty); cam_drag = 0; return down; }
    if ((down & KEY_TOUCH) && (modal_at_entry || !cam_on || live_hud_hit(tx,ty))) {
        live_touch(tx, ty);
        if (modal_at_entry || live_modal_open() || mode != M_LIVE) { cam_drag = 0; return down; }
    } else if (cam_on && !modal_at_entry) {   // stylus camera: orbit/tilt, pan, zoom, follow, reset, done
        if (down & KEY_TOUCH) {
            cam_drag = 0;
            if (hit(216, 36, 38, 20, tx, ty)) { cam_pan ^= 1; *forced = 1; }
            else if (hit(216, 58, 38, 20, tx, ty)) cam_drag = 1;
            else if (hit(216, 80, 38, 20, tx, ty)) cam_drag = 2;
            else if (hit(216, 102, 38, 20, tx, ty)) { cam_free ^= 1; *forced = 1; }
            else if (hit(216, 124, 38, 20, tx, ty)) { live_yaw = yaw_t = 4096; live_pitch = 4300; live_dist = 12000; cam_free = 0; *forced = 1; }
            else if (hit(216, 146, 38, 20, tx, ty)) { cam_on = 0; *forced = 1; }
            else cam_drag = 3;
            cam_lx = tx; cam_ly = ty;
        } else if (held & KEY_TOUCH) {
            int ddx = tx - cam_lx, ddy = ty - cam_ly; cam_lx = tx; cam_ly = ty;
            if (cam_drag == 1) { if (live_dist > 3500) live_dist -= 70; }
            else if (cam_drag == 2) { if (live_dist < 16000) live_dist += 70; }
            else if (cam_drag == 3) {
                if (cam_pan) { int c = cosLerp(live_yaw), sn = sinLerp(live_yaw); cam_free = 1; camx += (-ddx * c + ddy * sn) * cam_deff / 4096 / 160; camz += (-ddx * sn - ddy * c) * cam_deff / 4096 / 160; }
                else { live_yaw += ddx * 60; yaw_t = live_yaw; live_pitch += ddy * 30; if (live_pitch < 1800) live_pitch = 1800; if (live_pitch > 7600) live_pitch = 7600; }
            }
        }
    }
    if (modal_at_entry) {
        if(popup==10){
            int r=ui_rep(held,down,vbl_n);
            if(r&KEY_UP)action_sel=(action_sel+DAYS_N-1)%DAYS_N;
            if(r&KEY_DOWN)action_sel=(action_sel+1)%DAYS_N;
            if(down&KEY_A)days_choose(action_sel);
            return down&~KEY_A;
        }
        if (jobui) { job_keys(held,down); down&=~KEY_A; }
        if (juke) { juke_keys(held,down); return down&~KEY_A; }
        if (popup==4) {
            int r=ui_rep(held,down,vbl_n);
            if (r&KEY_UP) action_sel=(action_sel+2)%3;
            else if (r&KEY_DOWN) action_sel=(action_sel+1)%3;
            else if (down&KEY_A) pet_choose(action_sel);
            return down&~KEY_A;
        }
        if(travel_ui||craft_ui||farm_ui){service_keys(travel_ui?SERVICE_TRAVEL:craft_ui?SERVICE_CRAFT:SERVICE_FARM,held,down);return down&~KEY_A;}
        if (popup == 6) { contacts_keys(held,down);down&=~KEY_A; }
        else if (popup==7) {
            if (down&KEY_Y) { pet_open(); return down&~KEY_A; }
            int r=ui_rep(held,down,vbl_n);
            if(nsim){if(r&KEY_UP)household_sel=(household_sel+nsim-1)%nsim;if(r&KEY_DOWN)household_sel=(household_sel+1)%nsim;}
            if(down&KEY_A){household_choose();down&=~KEY_A;}
        } else if(popup==8) {
            if(down&(KEY_LEFT|KEY_L))help_page=ds_help_page(help_page,-1);
            if(down&(KEY_RIGHT|KEY_R|KEY_A))help_page=ds_help_page(help_page,1);
            down&=~KEY_A;
        } else if(popup>=1&&popup<=3) {
            int n=interaction_count(),r=ui_rep(held,down,vbl_n);interaction_clamp();
            if(n){if(r&KEY_UP)action_sel=(action_sel+n-1)%n;if(r&KEY_DOWN)action_sel=(action_sel+1)%n;
                if(r&KEY_LEFT)interaction_page(-1);if(r&KEY_RIGHT)interaction_page(1);
                if(down&KEY_A){interaction_choose(action_sel);down&=~KEY_A;}}
        } else if(popup==5 && (down&KEY_A)) {live_touch(100,138);down&=~KEY_A;}
        else if(menu_open) {
            menu_clamp();int r=ui_rep(held,down,vbl_n);
            if(r&KEY_UP)menu_sel=(menu_sel+DS_MENU_COUNT[menu_tab]-1)%DS_MENU_COUNT[menu_tab];
            if(r&KEY_DOWN)menu_sel=(menu_sel+1)%DS_MENU_COUNT[menu_tab];
            if((r&KEY_LEFT)||(down&KEY_L))menu_tab_change(menu_tab-1);
            if((r&KEY_RIGHT)||(down&KEY_R))menu_tab_change(menu_tab+1);
            if(down&KEY_A){ui_snd(UI_OK);menu_do(ds_menu_action(menu_tab,menu_sel));down&=~KEY_A;}
        }
        return down;
    }
    if (on_board) skate_frame(held, down, steps);
    else {
        if (down & KEY_L) yaw_t -= 4096; if (down & KEY_R) yaw_t += 4096;
        if (info_pg >= 2) { int dl = ((down & KEY_RIGHT) ? 1 : 0) - ((down & KEY_LEFT) ? 1 : 0); if (dl) { cur_sim = (cur_sim + dl + nsim) % nsim; life_ver++; ui_ver++; ui_snd(UI_MOVE); } }
        else { if (held & KEY_LEFT) { yaw_t -= 120; live_yaw = yaw_t; } if (held & KEY_RIGHT) { yaw_t += 120; live_yaw = yaw_t; } }
        if (held & KEY_UP) { if (live_pitch < 7600) live_pitch += 50; } if (held & KEY_DOWN) { if (live_pitch > 1800) live_pitch -= 50; }
#ifdef DSTEST
        if (held & KEY_X) { if (live_dist > 3500) live_dist -= 40; }   // test builds: close-up zoom also belongs to the live camera
#endif
        if (held & KEY_X) { if (live_dist > 3500) live_dist -= 80; } if (held & KEY_Y) { if (live_dist < 16000) live_dist += 80; }
    }
    if (down & KEY_SELECT) { cam_free ^= 1; if (!cam_free) { live_yaw = yaw_t = 4096; live_pitch = 4300; } }   // riding also retains its follow toggle
    return down;
}

void systemMsgHandler(int bytes, void *user_data);
static volatile u32 lat_down; static volatile int lat_tx, lat_ty, lat_press, lat_got; static u32 lat_prev; static volatile u32 vbl_n;
#ifdef DSTEST
// (D70) responsiveness meter, test builds only (tools/dsemu/uibench.py): every fresh press seen at a vblank (ui_seen), the ones the main loop acted on (ui_proc),
// the vblanks from the press to the end of the pass that answered it (ui_lat_*), and how many vblanks each pass took (ui_stp[1..4]: 1 = a smooth 60, 2+ = a hitch)
#define UI_MASK (KEY_A | KEY_B | KEY_X | KEY_Y | KEY_L | KEY_R | KEY_START | KEY_SELECT | KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT | KEY_TOUCH)
volatile int ui_seen, ui_proc, ui_lat_sum, ui_lat_max, ui_lat_n, ui_stp[5]; static volatile u32 ui_t0; static u32 ui_cur;
#endif
// ---- (D85) thought bubbles: the picture, the rules and the place.
// WHAT: a sim's lowest need while it is under 26 (kept till 34, so it does not flicker at the line), as the PS1's think (need < 20 of 100, the most urgent one). The icons are the PS1's own 12 x 12
// ones (src/ui.c: food, smile, zz, chat, drop, bubbles, heart), in their need's colour. Under 12 the bubble is red-edged and bobs. A kiss or a flirt shows a heart. A townsperson you have just
// talked to shows a chat bubble; a friend (rel 3+) passing within 4 cells says hi with a heart, once in a while.
// WHEN (not cluttering): a bubble pops up when the need falls under the line, stays a few seconds, then rests: the player's sim 5 s in 15 (urgent: 8 s in 12), the housemates 4 s in 30 (urgent 5 s
// in 15), each house-mate a little later than the last. Nothing while it sleeps, talks or is busy with that very need. At most four on the screen (the player's first, then the nearest), none
// over the HUD, the menu, a pop-up, a mini-game or another screen.
static const char *const BIC[7][12] = {
    { ".#..#..#....", ".#.#.#.#....", ".#####.###..", "..###..###..", "...#...###..", "...#....#...", "...#....#...", "...#....#...", "...#....#...", "............", "............", "............" },   // hunger: the PS1's food
    { "...######...", "..#......#..", ".#..#..#..#.", ".#........#.", ".#.#....#.#.", ".#..####..#.", "..#......#..", "...######...", "............", "............", "............", "............" },   // fun: smile
    { ".######.....", ".....##.....", "....##......", "...##.......", "..##..####..", ".######..#..", "........#...", ".......####.", "............", "............", "............", "............" },   // energy: zz
    { ".##########.", "############", "##.#.#.#..##", "############", ".##########.", "..##........", ".##.........", "............", "............", "............", "............", "............" },   // social: chat
    { ".....#......", "....###.....", "....###.....", "...#####....", "..##+####...", "..#+#####...", "..#######...", "...#####....", "....###.....", "............", "............", "............" },   // bladder: drop
    { "....##......", "...#..#.....", "...#..#..##.", "....##..#..#", ".##......##.", "#..#........", "#..#...##...", ".##...#..#..", ".......##...", "............", "............", "............" },   // hygiene: bubbles
    { "............", ".###....###.", "#####..#####", "############", "############", "############", ".##########.", "..########..", "...######...", "....####....", ".....##.....", "............" } };   // heart
static const u16 BIK[7][2] = { { RGB15(26, 12, 3), RGB15(26, 12, 3) }, { RGB15(27, 17, 0), RGB15(27, 17, 0) }, { RGB15(7, 9, 26), RGB15(7, 9, 26) }, { RGB15(2, 21, 7), RGB15(2, 21, 7) },
    { RGB15(26, 20, 0), RGB15(31, 29, 12) }, { RGB15(1, 21, 27), RGB15(1, 21, 27) }, { RGB15(30, 4, 9), RGB15(30, 4, 9) } };   // '#' and '+' of each: hunger orange, fun amber, energy blue, social green, bladder gold, hygiene cyan, heart red
static void bub_init(void) {   // the sprites: 16 x 32 (a 16 x 16 bubble, two thought dots under it), 4 bits, 8 tiles each, kind k at tile 8k; palette k (and 8 + k: the red edge)
    vramSetBankE(VRAM_E_MAIN_SPRITE);
    volatile u16 *oam = (volatile u16 *)0x07000000; for (int k = 0; k < 128; k++) oam[k * 4] = 0x200;   // (all hidden)
    volatile u16 *pal = (volatile u16 *)0x05000200; volatile u16 *gfx = (volatile u16 *)0x06400000;
    for (int k = 0; k < 7; k++) for (int u = 0; u < 2; u++) { volatile u16 *p = pal + (u * 8 + k) * 16; p[0] = 0; p[1] = u ? RGB15(26, 3, 3) : RGB15(7, 9, 13); p[2] = u ? RGB15(31, 27, 27) : RGB15(31, 31, 31); p[3] = BIK[k][0]; p[4] = BIK[k][1]; }
    for (int k = 0; k < 7; k++) {
        u8 px[32][16]; memset(px, 0, sizeof px);
        for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) { int dx = x < 15 - x ? x : 15 - x, dy = y < 15 - y ? y : 15 - y, v;
            if (dx < 3 && dy < 3) { int q = dx + dy; v = q < 2 ? 0 : q == 2 ? 1 : 2; }   // (a round corner)
            else v = (dx == 0 || dy == 0) ? 1 : 2;
            px[y][x] = (u8)v; }
        for (int y = 0; y < 12; y++) for (int x = 0; x < 12; x++) { char c = BIC[k][y][x]; if (c == '#') px[2 + y][2 + x] = 3; else if (c == '+') px[2 + y][2 + x] = 4; }
        static const char *const TL[8] = { "..##..", ".#22#.", ".#22#.", "..##..", "", "......", ".##...", ".##..." };   // the thought dots: a round one under the bubble, a small one lower and to the side
        for (int y = 0; y < 8; y++) for (int x = 0; TL[y][x]; x++) { char c = TL[y][x]; int X = 5 + x, Y = 16 + y; if (y >= 5) X = 3 + x; if (c == '#') px[Y][X] = 1; else if (c == '2') px[Y][X] = 2; }
        u8 buf[256]; memset(buf, 0, sizeof buf);   // 2 tiles across, 4 down; a tile is 8 rows of 4 bytes
        for (int y = 0; y < 32; y++) for (int x = 0; x < 16; x++) { int t = (y >> 3) * 2 + (x >> 3), o = t * 32 + (y & 7) * 4 + ((x & 7) >> 1); if (x & 1) buf[o] |= (u8)(px[y][x] << 4); else buf[o] |= px[y][x]; }
        for (int i = 0; i < 128; i++) gfx[k * 128 + i] = (u16)(buf[i * 2] | buf[i * 2 + 1] << 8); }
    REG_DISPCNT |= DISPLAY_SPR_ACTIVE | DISPLAY_SPR_1D_LAYOUT;
}
typedef struct { int wx, wz, y; int pr; s8 kind, urg; } BubC;
static s8 bb_need[SIM_MAX]; static u32 bb_t0[SIM_MAX]; static u32 bb_cit0[NCIT], bb_citend[NCIT];

static int bub_blocked(int x, int y) {   // a bubble at x, y (16 x 25) over the HUD or a pop-up would hide it: where the HUD has something, none
    int x1 = x + 16, y1 = y + 25;
    if (x < 30 && y < 30) return 1;                                   // the Map button
    if (x1 > 130 && y < 31 && x < 132 + nsim * 21) return 1;          // the household
    if (x < 36 && y1 > 158) return 1; if (x < 94 && x1 > 36 && y1 > 168) return 1; if (x1 > 104 && x < 154 && y1 > 178) return 1;   // the player's face, the speed and camera buttons, the menu button
    if (cam_on && x1 > 214) return 1; if (msg_t > 0 && y < 56 && y1 > 38) return 1;   // the camera's buttons, a toast
    return 0; }
static int bub_proj(int wx, int wz, int Y, int *sx, int *sy) {   // the stylus picking's camera (pick_obj), run the other way: a point of the lot to the screen
    float c = cosLerp(live_yaw) / 4096.0f, s = sinLerp(live_yaw) / 4096.0f, cp = cosLerp(pitch) / 4096.0f, sp = sinLerp(pitch) / 4096.0f;
    float X = (float)(wx - camx), Z = (float)(wz - camz), xa = X * c + Z * s, za = -X * s + Z * c, yb = (float)Y * cp - za * sp, zb = (float)Y * sp + za * cp - (float)cam_deff;
    if (zb > -100.0f) return 0; *sx = (int)(128.0f + xa / -zb / (0.3640f * 1.3333f) * 128.0f); *sy = (int)(96.0f - yb / -zb / 0.3640f * 96.0f); return 1; }
static void bub_calc(int b) {   // (every 3D frame in Live) which bubbles this frame, and where
    BubC cand[24]; int nc = 0; bub_n[b] = 0;
#ifdef NOBUB
    return;   // (test builds: -DNOBUB is the d84 picture, for a before / after)
#endif
    if (mode != M_LIVE || mg_ui || on_board || menu_open || popup || jobui || juke || travel_ui || craft_ui || farm_ui || !nsim) return;
    u32 now = vbl_n >> 1;   // (30 a second)
    int top = show_lv();
    for (int i = 0; i < nsim && i < SIM_MAX; i++) { const Sim *m = &sims[i]; if (slv[i] > top || !storey_cell_visible(slv[i], fdiv(m->x + 8, 16), fdiv(m->y + 8, 16))) continue;
        int kind = -1, urg = 0, per, dur;
        if (m->act >= 100 && (m->soc == 2 || m->soc == 6 || m->soc == 7 || m->soc == 8) ) { kind = 6; bb_need[i] = -2; per = 1; dur = 1; }   // a kiss, a hug, a flirt: a heart as long as it lasts
        else { int lo = 0; for (int n = 1; n < 6; n++) if (m->need[n] < m->need[lo]) lo = n;
            int line = bb_need[i] == lo ? 34 : 26, w = m->need[lo] < line ? lo : -1;
            if (w < 0 || (m->act == 2 && m->tx == m->x && m->ty == m->y) || m->act >= 100 || (m->act_left > 0 && (m->act == w))) { bb_need[i] = -1; continue; }   // (fine, asleep, talking, or already seeing to it)
            if (bb_need[i] != w) { bb_need[i] = (s8)w; bb_t0[i] = now + (i == ctl ? 0u : 40u + 70u * (u32)i); }   // a new thought: it pops up now (a housemate's a little later, each at its own time)
            urg = m->need[w] < 12; per = i == ctl ? (urg ? 360 : 450) : (urg ? 450 : 900); dur = i == ctl ? (urg ? 240 : 150) : (urg ? 150 : 120);
            if ((int)(now - bb_t0[i]) < 0 || (int)((now - bb_t0[i]) % (u32)per) >= dur) continue; kind = w; }
        int sc = STSC[stage_of(m->age)], x = m->x * 2 * T / 16 - GN * T + T, z = m->y * 2 * T / 16 - GN * T + T;
        cand[nc].wx = x; cand[nc].wz = z; cand[nc].y = actor_lift(m->x,m->y,slv[i]) + slv[i] * WHF - cam_y + 860 * sc / 100 + 70 + (urg && ((now >> 2) & 1) ? 12 : 0);
        cand[nc].pr = i == ctl ? -1 : (x - camx) / 8 * ((x - camx) / 8) + (z - camz) / 8 * ((z - camz) / 8); cand[nc].kind = (s8)kind; cand[nc].urg = (s8)urg; nc++; }
    for (int k = 0; k < CITN && nc < 22; k++) { const Cit *c = &cits[k]; if (!cit_vis(c)) continue;   // the townspeople
        int kind = -1; int dx = c->x - sims[ctl].x, dy = c->y - sims[ctl].y;
        if (c->stop > 0) kind = 3;
        else if (dx > -64 && dx < 64 && dy > -64 && dy < 64 && crel_peek(c->id) >= 3) { if ((int)(now - bb_citend[k]) >= 0 && bb_cit0[k] + 90 <= now) { bb_cit0[k] = now; bb_citend[k] = now + 600; } if ((int)(now - bb_cit0[k]) < 90) kind = 6; }
        if (kind < 0) continue;
        int sc = STSC[c->stage], x = c->x * 2 * T / 16 - GN * T + T, z = c->y * 2 * T / 16 - GN * T + T;
        cand[nc].wx = x; cand[nc].wz = z; cand[nc].y = actor_lift(c->x,c->y,0) - cam_y + 800 * sc / 100 + 70; cand[nc].pr = (x - camx) / 8 * ((x - camx) / 8) + (z - camz) / 8 * ((z - camz) / 8) + 4000; cand[nc].kind = (s8)kind; cand[nc].urg = 0; nc++; }
    int n = 0; u8 used[24]; memset(used, 0, sizeof used);
    while (n < BUB_MAX) { int bi = -1; for (int k = 0; k < nc; k++) if (!used[k] && (bi < 0 || cand[k].pr < cand[bi].pr)) bi = k; if (bi < 0) break; used[bi] = 1;
        int sx, sy; if (!bub_proj(cand[bi].wx, cand[bi].wz, cand[bi].y, &sx, &sy)) continue;
        int x = sx - 8, y = sy - 25; if (x < 0 || x > 240 || y < 0 || y > 166 || bub_blocked(x, y)) continue;
        for (int q = 0; q < n; q++) { int px = bub_oam[b][q][1] & 511, py = bub_oam[b][q][0] & 255; if (x > px - 16 && x < px + 16 && y > py - 16 && y < py + 16) { x = x < px ? px - 17 : px + 17; break; } }   // (two sims side by side: the second bubble moves aside, not over the first)
        if (x < 0 || x > 240 || bub_blocked(x, y)) continue;
        bub_oam[b][n][0] = (u16)((y & 255) | (2 << 14)); bub_oam[b][n][1] = (u16)((x & 511) | (2 << 14)); bub_oam[b][n][2] = (u16)(cand[bi].kind * 8 | (1 << 10) | ((cand[bi].kind + (cand[bi].urg ? 8 : 0)) << 12)); n++; }
    bub_n[b] = (u8)n;
}
static void vb_latch(void) {   // every vblank, remember fresh presses, so a quick tap is never lost while a slow frame is being drawn
    vbl_n++; sky_vbl(); gf_kick(vbl_n); u32 k = keysCurrent(), n = k & ~lat_prev; lat_prev = k;
#ifdef DSTEST
    if (n & UI_MASK) { if (!ui_t0) ui_t0 = vbl_n; ui_seen += __builtin_popcount(n & UI_MASK); }
#endif
    lat_down |= n & ~(u32)KEY_TOUCH;
    if (n & KEY_TOUCH) { lat_press = 1; lat_got = 0; }
    if ((k & KEY_TOUCH) && lat_press && !lat_got) { touchPosition t; touchRead(&t); if (t.px || t.py) { lat_tx = t.px; lat_ty = t.py; lat_got = 1; } }   // (D35: was touchReadXY(&t), which in libnds 1.8.2 takes no argument and returns the struct: t stayed garbage, so a tap shorter than one pass of the main loop landed at a random place)
}

#ifdef DS_ROAD_AUDIT
// A test build (XTRA=-DDS_ROAD_AUDIT): when the first lot goes live, every lot of every town and city is made and its things checked against the plot
// (13 x 13 cells; the street and its pavement are outside it, in draw_world). ds_chk: 0 lots, 1 things, 2 things off the plot, 3 done.
int ds_chk[4];
static void ds_road_audit(void) {
    for (int i = 0; i < bm_nset(); i++) { const Settle *st = bm_set(i); int r = st->r + 1;
        for (int by = st->y - r; by <= st->y + r; by++) for (int bx = st->x - r; bx <= st->x + r; bx++) {
            if (bx < 0 || by < 0 || bx >= BM_N || by >= BM_N) continue;
            lot_enter(bx, by); ds_chk[0]++; ds_chk[1] += nobj;
            for (int k = 0; k < nobj; k++) if (objs[k].x >= GN || objs[k].y >= GN) ds_chk[2]++; } }
    ds_chk[3] = 1;
}
#endif
#ifdef DS_ACT_HOMES
#ifndef DS_ACT_HOMES_LIMIT
#define DS_ACT_HOMES_LIMIT 0 /* 0 means the full 90x90 map; CI uses a sample */
#endif
// (D80) test build -DDS_ACT_HOMES: in every plan home of a stretch of the map (both facings), sim 0 is sent to use each thing indoors, from the hall by the front door; it must get there.
// ah[0] homes, [1] things tried, [2] never reached, [3] reached but not used, [4] refused (age), [5] done; ah_at[k] the first lot and the item of failure k as bx, by, id; ah_id[id] failures by item
int ah[8], ah_at[3][3], ah_id[256];
static void ds_act_homes(void) {
    static int stage; if (mode != M_LIVE || stage) return; stage = 1;
    for (int by = 380; by < 470 && (!DS_ACT_HOMES_LIMIT || ah[0] < DS_ACT_HOMES_LIMIT); by++)
    for (int bx = 480; bx < 570 && (!DS_ACT_HOMES_LIMIT || ah[0] < DS_ACT_HOMES_LIMIT); bx++) {
        BInfo b; bm_block(bx, by, &b); LotPlan pl; bm_lot_plan(bx, by, &b, &pl); if (!pl.type) continue;
        lot_enter(bx, by); LV = 0; ah[0]++;
        int n = nobj;
        for (int k = 0; k < n; k++) { const Obj *o = &objs[k]; int id = OBJ_ID(o); if ((o->rot >> 2) & 3 || IT_OF(o)->kind == 1 || o->x >= GN || o->y >= GN || flr[o->y][o->x] < 1 || flr[o->y][o->x] > 4 || id == ID_STAIRS) continue;
            for (int q = 0; q < nsim; q++) { Sim *m = &sims[q]; m->x = m->tx = m->wx = spawn_x[q] * 16; m->y = m->ty = m->wy = spawn_y[q] * 16; m->act = -1; m->act_left = 0; for (int nn = 0; nn < 6; nn++) { m->need[nn] = 30; m->acc[nn] = 0; } m->age = 24; slv[q] = 0; }
            Sim *m = &sims[0]; ctl = 0; ah[1]++; start_act(m, k, -1); if (m->act < 0) { ah[4]++; continue; }
            int reached = 0, t; for (t = 0; t < 900; t++) { sims_step(t); if (m->act_left > 0) { reached = 1; break; } if (m->act < 0) break; }
            if (!reached) { ah[2]++; ah_id[id & 255]++; if (!ah_at[0][0]) { ah_at[0][0] = bx; ah_at[0][1] = by; ah_at[0][2] = id; } } } }
    ah[5] = 1; }
#endif
#ifdef DS_ACT_TEST
// (D80) test build -DDS_ACT_TEST: every item of the item table is put in a clear room and sim 0 is told to use it, as the popup's button does (start_act); sims_step runs until it is done.
// act_res[id]: 1 used (it reached the thing and the need rose), 2 never reached it ("Cannot get there"), 3 reached it but nothing rose, 4 refused by age, 5 timed out walking, 9 not tried (island things, stairs); act_t[id] the steps it took.
int act_res[256], act_t[256], act_done, act_n;
static void ds_act_test(void) {
    static int stage; if (mode != M_LIVE || stage) return; stage = 1; lot_enter(495, 414); LV = 0; act_n = NITEM;
    for (int id = 0; id < NITEM && id < 256; id++) {
        if (id == ID_STAIRS || id >= 190) { act_res[id] = 9; continue; }
        memset(flr, 0, sizeof flr); memset(hwl, 0, sizeof hwl); memset(vwl, 0, sizeof vwl); ups_clear(); for (int y = 0; y < GN; y++) for (int x = 0; x < GN; x++) flr[y][x] = 2;
        nobj = 0; objs[0].x = 6; objs[0].y = 6; objs[0].c = (u8)(id >> 2); objs[0].i = (u8)(id & 3); objs[0].rot = 0; nobj = 1; occ_ok = 0;
        // (against the back wall like a bed: walls round the 2 cells above it, so the thing has a wall on one side and neighbours as in a room)
        for (int k = 0; k < nsim; k++) { Sim *m = &sims[k]; m->x = m->tx = m->wx = (1 + k) * 16; m->y = m->ty = m->wy = 1 * 16; m->act = -1; m->act_left = 0; for (int n = 0; n < 6; n++) { m->need[n] = 30; m->acc[n] = 0; } m->age = 24; slv[k] = 0; }
        Sim *m = &sims[0]; ctl = 0; start_act(m, 0, -1);
        if (m->act < 0) { act_res[id] = 4; continue; }
        int need = m->act, reached = 0, t = 0; if (need >= 6) { act_res[id] = 3; }
        for (t = 0; t < 1500; t++) { sims_step(t); if (m->act_left > 0) reached = 1; if (reached && m->act < 0) break; if (m->act < 0 && !reached) break; }
        act_t[id] = t;
        if (!reached) act_res[id] = m->act < 0 ? 2 : 5; else if (need < 6 && m->need[need] <= 30) act_res[id] = 3; else act_res[id] = 1; }
    act_done = 1; lot_enter(495, 414); }
#endif
#ifdef DS_ISL_TEST
// (D82) test build -DDS_ISL_TEST: the 16 stairs and island things (ids 189 .. 204) each put in a clear room and used as a tap does it: obj_acts says what it offers, popup_pick does the first choice, the stairs are climbed (start_act);
// sims_step runs; the state (funds, needs, stock, zone, screens, a message, the storey) must differ afterwards. isl_res[id - 189]: 1 did something, 2 offered nothing, 3 offered something that changed nothing, 0 not run; isl_n the choices offered.
int isl_res[16], isl_n[16], isl_tdone;
static unsigned isl_sig(void) { unsigned h = (unsigned)funds * 31u + (unsigned)nobj * 7u + (unsigned)(isl_wood * 3 + isl_stone * 5 + isl_leaves * 11 + isl_food * 13 + isl_spear * 17 + isl_shells * 19 + isl_secrets * 23) + (unsigned)zone * 29u + (unsigned)(travel_ui * 101 + craft_ui * 103) + (msg_t > 0 ? 977u : 0) + (unsigned)slv[0] * 313u;
    for (int k = 0; k < 6; k++) h = h * 33u + (unsigned)sims[0].need[k]; return h; }
static void ds_isl_test(void) {
    static int stage; if (mode != M_LIVE || stage) return; stage = 1; lot_enter(495, 414); LV = 0;
    for (int id = 189; id <= 204; id++) {
        memset(flr, 0, sizeof flr); memset(hwl, 0, sizeof hwl); memset(vwl, 0, sizeof vwl); ups_clear(); for (int y = 0; y < GN; y++) for (int x = 0; x < GN; x++) flr[y][x] = 2;
        travel_ui = craft_ui = popup = 0; msg_t = 0; isl_food = 3; isl_wood = 10; isl_leaves = 10; isl_stone = 5;
        nobj = 0; objs[0].x = 6; objs[0].y = 6; objs[0].c = (u8)(id >> 2); objs[0].i = (u8)(id & 3); objs[0].rot = 0; nobj = 1; occ_ok = 0;
        if (id == ID_STAIRS) for (int y = 4; y < 8; y++) for (int x = 4; x < 9; x++) uflr[0][y][x] = 2;
        for (int k = 0; k < nsim; k++) { Sim *m = &sims[k]; m->x = m->tx = m->wx = (1 + k) * 16; m->y = m->ty = m->wy = 1 * 16; m->act = -1; m->act_left = 0; for (int n = 0; n < 6; n++) { m->need[n] = 30; m->acc[n] = 0; } m->age = 24; slv[k] = 0; }
        ctl = 0; unsigned s0 = isl_sig(); int n = id == ID_STAIRS ? 1 : obj_acts(0, popup_lab, popup_code); isl_n[id - 189] = n;
        if (!n) { isl_res[id - 189] = 2; continue; }
        if (id == ID_STAIRS) start_act(&sims[0], 0, -1); else { popup = 1; popup_i = 0; popup_n = n; popup_pick(0); }
        for (int t = 0; t < 900; t++) { sims_step(t); }
        isl_res[id - 189] = isl_sig() != s0 ? 1 : 3; }
    isl_tdone = 1; zone = 0; lot_enter(495, 414); }
#endif
#ifdef DS_OUTING_TEST
/* The default seed has real café flags on opposite plot edges. Choose the
 * ordinary popup action from the sidewalk and let the normal Sim step run. */
volatile int ds_outing_result[5][8], ds_outing_done;
static void ds_outing_test(void) {
    if (mode != M_LIVE || ds_outing_done) return;
    static const s16 cafes[2][2] = { {497,418}, {501,414} };
    nsim = 1; ctl = cur_sim = LV = 0;
    zone = Z_CITY; nb_ok = 1; on_board = 0; o_need = o_rt = 0;
    memset(&dtr[0], 0, sizeof dtr[0]);
    for (int scenario = 0; scenario < 5; scenario++) {
        int north=scenario&1;
        volatile int *result = ds_outing_result[scenario];
        lot_enter(cafes[north][0], cafes[north][1]);
        if (nb[1][1].lot != LOT_CAFE || lot_dn != (north ? -1 : 1)) continue;
        popup_i = -1;
        for (int i = 0; i < nobj; i++) {
            if (!OBJ_LV(&objs[i]) && ID2CH[OBJ_ID(&objs[i])] == 'a') { popup_i = i; break; }
        }
        if (popup_i < 0) continue;
        const Obj *flag = &objs[popup_i];
        int sidewalk = north ? -1 : GN;
        if (flag->y != (north ? 0 : GN - 1) || obj_solid(flag->x, sidewalk) ||
            !edge_open(flag->x, sidewalk, flag->x, flag->y)) continue;
        result[0] = 1;
        Sim *m = &sims[0];
        m->x = m->tx = m->wx = flag->x * 16;
        m->y = m->ty = m->wy = sidewalk * 16;
        m->age = 24; m->act = -1; m->act_left = 0;
        for (int i = 0; i < 6; i++) m->need[i] = 50;
        funds = 100; minutes = scenario==4?3*1440+9*60:scenario==3?1440+11*60:(scenario==2?2*1440:0)+9*60;
        popup_n = obj_acts(popup_i, popup_lab, popup_code);
        if (popup_n != 2 || popup_code[1] != WORLD_OUT_1) continue;
        popup = 1;
        popup_pick(1);
        result[1] = m->act == WORLD_DS_PENDING;
        result[2] = funds;
        for (int t = 0; t < 900 && m->act >= 0; t++) {
            sims_step(t);
            if (!result[3] && m->act == OUT_DS_ACTION) {
                result[3] = m->y != sidewalk * 16 && outing_group_ds(0) == 0;
                result[4] = funds;
                result[5] = m->act_left;
            }
        }
        result[6] = funds;
        result[7] = m->act == -1 ? m->need[1] : 0;
    }
    ds_outing_done = 1;
    DC_FlushRange((void *)ds_outing_result, sizeof ds_outing_result);
    DC_FlushRange((void *)&ds_outing_done, sizeof ds_outing_done);
}
#endif
#if defined(DSTEST) && defined(DS_CUTAWAY_TEST)
#include "../test/ds_cutaway_fixture.inc"
#endif
#if defined(DSTEST) && defined(DS_ROOF_STAIRS_TEST)
/* A fixed initial Man Base lot exposes the roof over its actual stairs.
 * The clock and street traffic continue; the replay rotates the regular
 * gameplay camera with R to exercise static-list invalidation too. */
static void ds_roof_stairs_test(void) {
    static int ready;
    if (ready || mode != M_LIVE) return;
    ready = 1; travel_go(Z_BASE); speed = 0; minutes = 12 * 60;
    o_rt = 0; o_roof = 1; o_pm = 1; o_dirty = 1;
    ctl = cur_sim = 0;
    for (int q = 0; q < nsim; ++q) {
        Sim *m = &sims[q];
        m->x = m->tx = m->wx = (6 + q) * 16;
        m->y = m->ty = m->wy = 8 * 16;
        m->act = -1; m->act_left = 0; slv[q] = 0;
    }
    live_pitch = 6000; live_dist = 14000;
    live_yaw = yaw_t = 8192; cam_free = 1; camx = camz = 0;
}
#endif
#ifdef DS_TOUR
#ifndef DS_TOUR_CAM
#define DS_TOUR_CAM 7000
#endif
#ifndef DS_TOUR_DIST
#define DS_TOUR_DIST 15800
#endif
#ifndef DS_TOUR_YAW
#define DS_TOUR_YAW (4096 * 2)
#endif
#ifndef DS_TOUR_SY
#define DS_TOUR_SY 6
#endif
#ifndef DS_TOUR_ONE
#define DS_TOUR_ONE 10
#endif
// (D80) test build -DDS_TOUR: from the first live frame a new lot every 40 vblanks, one per (house type, facing, neighbourhood kind); the camera is high over it and every sim stands in its middle.
// tour_bx/by/ty/face/kind list them (DBGMEM); shoot at frame 60 + 40 k + 30. DS_TOUR_CAM = pitch (default 7000).
int tour_n, tour_k, tour_bx[64], tour_by[64], tour_ty[64], tour_face[64], tour_kind[64];
static void ds_tour(void) {
    static int built; static u32 last;
    if (mode != M_LIVE) return;
    if (!built) { built = 1; static u8 seen[10][3][10];
#ifdef DS_TOUR_PUB
        { for (int q = 0; q < 30 && DS_TOUR_PUB + q < LOT_N; q++) { tour_bx[tour_n] = 495; tour_by[tour_n] = 414; tour_n++; } last = vbl_n; return; }
#endif
#ifdef DS_TOUR_BX
        { static const int LB[][2] = { DS_TOUR_BX }; for (unsigned q = 0; q < sizeof LB / sizeof LB[0]; q++) { tour_bx[tour_n] = LB[q][0]; tour_by[tour_n] = LB[q][1]; tour_n++; } last = vbl_n; return; }
#endif
        for (int by = 380; by < 470 && tour_n < 64; by++) for (int bx = 480; bx < 570 && tour_n < 64; bx++) { BInfo b; bm_block(bx, by, &b); LotPlan pl; bm_lot_plan(bx, by, &b, &pl); if (!pl.type) continue; int kd = bm_nb(bx, by); if (kd > 9 || pl.type > 9 || pl.face > 2) continue;
            if (seen[pl.type][pl.face][DS_TOUR_ONE == 10 ? kd : 0]) continue; seen[pl.type][pl.face][DS_TOUR_ONE == 10 ? kd : 0] = 1; tour_bx[tour_n] = bx; tour_by[tour_n] = by; tour_ty[tour_n] = pl.type; tour_face[tour_n] = pl.face; tour_kind[tour_n] = kd; tour_n++; }
        last = vbl_n; return; }
#ifdef DS_TOUR_KEY
    if (tour_k < tour_n && (keysDown() & KEY_R)) { last = vbl_n; int k = tour_k++;   // (DS_TOUR_KEY: the next lot on a press of R, so a script decides when each is shot)
#else
    if (tour_k < tour_n && vbl_n - last >= 40) { last = vbl_n; int k = tour_k++;
#endif
#ifdef DS_TOUR_PUB
        tour_ovr = DS_TOUR_PUB + k;
#endif
#ifdef DS_TOUR_ROOF
        o_roof = 1;   // (roofs always: the lot is shown from outside)
#endif
        lot_enter(tour_bx[k], tour_by[k]); LV = 0;
        { int tcx = 6, tcy = DS_TOUR_SY;
#ifdef DS_TOUR_MID
          { int a, c, e, f; if (lv_box(0, &a, &c, &e, &f)) { tcx = (a + e) / 2; tcy = (c + f) / 2 + DS_TOUR_MID; } }   // (DS_TOUR_MID: every sim in the middle of the house, so the camera looks at it; the number moves them along the lot)
#endif
          for (int i = 0; i < nsim; i++) { Sim *m = &sims[i]; m->x = m->tx = m->wx = tcx * 16; m->y = m->ty = m->wy = tcy * 16; m->act = -1; } }
#ifdef DS_TOUR_ACT
        { int pk = -1; for (int q = 0; q < nobj && pk < 0; q++) { int id = OBJ_ID(&objs[q]); if (!((objs[q].rot >> 2) & 3) && (id == DS_TOUR_ACT || (DS_TOUR_ACT == 16 && (id == 178 || id == 188 || id == 177)))) pk = q; }
          if (pk >= 0) { for (int i = 0; i < nsim; i++) { Sim *m = &sims[i]; m->need[2] = 10; m->need[0] = 10; m->need[4] = 10; m->need[5] = 10; if (i) { m->x = m->tx = m->wx = 0; m->y = m->ty = m->wy = 0; } } sims[0].x = sims[0].tx = sims[0].wx = objs[pk].x * 16; sims[0].y = sims[0].ty = sims[0].wy = objs[pk].y * 16; start_act(&sims[0], pk, -1); } }
#endif
        live_pitch = DS_TOUR_CAM; live_dist = DS_TOUR_DIST; yaw_t = live_yaw = DS_TOUR_YAW; cam_free = 0; }
#ifdef DS_TOUR_SWEEP
    /* Test-only native camera sweep, not an alteration to ordinary play.
     * Exercise rendering/cache updates THROUGH each 40-vblank house tour,
     * rather than only photographing three stationary camera positions. */
    if (tour_k) {
        int phase = (int)(vbl_n - last);
        if (phase > 39) phase = 39;
        yaw_t = live_yaw = (s16)(DS_TOUR_YAW + phase * 96);
    }
#endif
}
#endif
#ifdef DS_T7_AUDIT
// A test build (XTRA=-DDS_T7_AUDIT): when the first lot goes live, the plan homes of a stretch of the map are made (as lot_enter makes them, both facings) and checked:
// t7a[0] homes, [1] missing a bed, [2] a toilet, [3] a fridge, [4] two things on one cell, [5] a thing off the plot, [6] the street not reachable from the front door,
// [7] a thing with no reachable cell beside it, [8] done; t7a_n[type][face] the homes of each kind; t7a_at[k][2] the first lot that failed check k.
int t7a[9], t7a_n[10][3], t7a_at[8][2], t7a_dbg[8], t7a_map[GN * GN], t7a_hw[(GN + 1) * GN], t7a_vw[GN * (GN + 1)];
static void t7a_fail(int k, int bx, int by) { if (t7a_at[k][0] == 0) { t7a_at[k][0] = bx; t7a_at[k][1] = by; } }
// (D80) the stricter audit: t7b[k] counts the homes failing check k, t7b_at[k] the first lot that did.
// [0] a house thing with no floor under it (floating), [1] a room (free floor) the front door cannot reach, [2] a door with a thing on either side, [3] a thing across an inner wall,
// [4] a room of 4+ cells with nothing in it, [5] a room under a sixth furnished (3+ cells of 12+), [6] the straight walk from the door to the street blocked, [7] stairs with no free landing up there,
// [8] a loft thing with no loft floor, [9] five of one thing in a row, [10] fewer beds than the home has (or none), [11] (D82) the loft: a free cell of the upper floor, or a thing up there, the landing cannot reach
int t7b[12], t7b_at[12][2], t7b_fill[8], t7b_fn;   // t7b_fill: the furnished share of each home's rooms, in tenths, summed (and t7b_fn the rooms counted), for a look
int t7h[5], t7l[8];
int t7b_fam[8][4], t7b_fam_n;
static void t7b_fail(int k, int bx, int by) { t7b[k]++; if (t7b_at[k][0] == 0) { t7b_at[k][0] = bx; t7b_at[k][1] = by; } }
static int t7b_house_id(int id) { return (id >= 0 && id <= 11) || id == 13 || (id >= 15 && id <= 23) || id == 28 || id == 29 || id == 30 || id == 33 || id == 35 || id == 36 || id == 40 || id == 51 || id == 72 || id == 73 || id == 95 || id == 96 || id == 100 || id == 101 || id == 104 || id == 106 || id == 107 || id == 117 || (id >= 120 && id <= 123) || (id >= 177 && id <= 189); }
static int t7b_bed_id(int id) { return id == 16 || id == 20 || id == 177 || id == 178 || id == 179 || id == 188; }
static void ds_t7_audit2(int bx, int by) {
    static u8 sol[GN][GN], seen[GN][GN], rm[GN][GN], lsol[GN][GN]; static int qx[GN * GN], qy[GN * GN];
    memset(sol, 0, sizeof sol); memset(lsol, 0, sizeof lsol); int beds = 0, bedcells = 0;
    for (int k = 0; k < nobj; k++) { const Obj *o = &objs[k]; int id = OBJ_ID(o), w, h; obj_fp(o, &w, &h); int lv = (o->rot >> 2) & 3, flat = IT_OF(o)->kind == 1;
        if (t7b_bed_id(id)) { beds++; bedcells += w * h; }
        if (id == 178 && !lv && t7b_fam_n < 8) { t7b_fam[t7b_fam_n][0] = bx; t7b_fam[t7b_fam_n][1] = by; t7b_fam[t7b_fam_n][2] = o->x; t7b_fam[t7b_fam_n][3] = o->y; t7b_fam_n++; }   // (d83: the first double beds, for a shot)
        for (int y = o->y; y < o->y + h; y++) for (int x = o->x; x < o->x + w; x++) { if (x >= GN || y >= GN) continue;
            if (lv) { lsol[y][x] = 1; if (!uflr[0][y][x]) t7b_fail(8, bx, by); } else if (!flat) sol[y][x] = 1;
            if (!lv && t7b_house_id(id) && (flr[y][x] < 1 || flr[y][x] > 4)) t7b_fail(0, bx, by);
            if (!lv) { if (x + 1 < o->x + w && vwl[y][x + 1]) t7b_fail(3, bx, by); if (y + 1 < o->y + h && hwl[y + 1][x]) t7b_fail(3, bx, by); } } }
    if (!beds) t7b_fail(10, bx, by);
    // doors: nothing solid on either side
    for (int y = 0; y < GN; y++) for (int x = 0; x < GN; x++) { if (hwl[y][x] == 5) { if ((y < GN && sol[y][x]) || (y > 0 && sol[y - 1][x])) t7b_fail(2, bx, by); } if (vwl[y][x] == 5) { if ((x < GN && sol[y][x]) || (x > 0 && sol[y][x - 1])) t7b_fail(2, bx, by); } }
    for (int x = 0; x < GN; x++) if (hwl[GN][x] == 5 && sol[GN - 1][x]) t7b_fail(2, bx, by);
    // every free floor cell of the home reachable from the front doors
    memset(seen, 0, sizeof seen); int h = 0, t = 0; static const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 };
    { int wy = hwl[door_cy][door_cx] == 5 ? door_cy : door_cy + 1; for (int x = 0; x < GN; x++) if (wy > 0 && wy < GN && hwl[wy][x] == 5) for (int q = 0; q < 2; q++) { int iy = wy - q; if (!seen[iy][x] && !sol[iy][x]) { seen[iy][x] = 1; qx[t] = x; qy[t++] = iy; } } }
    while (h < t) { int x = qx[h], y = qy[h++]; for (int d = 0; d < 4; d++) { int nx = x + DX[d], ny = y + DY[d]; if (nx < 0 || ny < 0 || nx >= GN || ny >= GN || seen[ny][nx] || sol[ny][nx]) continue;
        int w = nx > x ? vwl[y][nx] : nx < x ? vwl[y][x] : ny > y ? hwl[ny][x] : hwl[y][x]; if (w && w != 5) continue; seen[ny][nx] = 1; qx[t] = nx; qy[t++] = ny; } }
    memset(rm, 0, sizeof rm); int nr = 0, bare = 0, lost = 0;
    for (int y0 = 0; y0 < GN; y0++) for (int x0 = 0; x0 < GN; x0++) { if (rm[y0][x0] || flr[y0][x0] < 1 || flr[y0][x0] > 4) continue; nr++; int a = 0, cells = 0, th = 0, tt = 0, open = 0, unr = 0; qx[tt] = x0; qy[tt++] = y0; rm[y0][x0] = (u8)nr;
        while (th < tt) { int x = qx[th], y = qy[th++]; a++; if (sol[y][x]) cells++; else if (!seen[y][x]) unr++; for (int d = 0; d < 4; d++) { int nx = x + DX[d], ny = y + DY[d];
            int w = nx > x ? (nx <= GN ? vwl[y][nx] : 0) : nx < x ? vwl[y][x] : ny > y ? hwl[ny][x] : hwl[y][x]; if (!w && (nx < 0 || ny < 0 || nx >= GN || ny >= GN || !flr[ny][nx] || flr[ny][nx] == 5)) open = 1;
            if (nx < 0 || ny < 0 || nx >= GN || ny >= GN || rm[ny][nx] || flr[ny][nx] < 1 || flr[ny][nx] > 4 || w) continue; rm[ny][nx] = (u8)nr; qx[tt] = nx; qy[tt++] = ny; } }
        if (open) continue;   // (a patio in the back yard is no room: it is open to the lawn)
        if (unr) lost = 1; if (a >= 4 && !cells) t7b_fail(4, bx, by); if (a >= 12 && cells * 6 < a) bare++; if (a >= 4) { t7b_fill[0] += cells * 10 / a; t7b_fn++; } }
    if (lost) t7b_fail(1, bx, by);
    if (bare) t7b_fail(5, bx, by);
    // the walk from the front door to the street, straight
    { int dy = door_cy; if (dy < 0 || dy > GN || door_cx < 0 || door_cx >= GN) t7b_fail(6, bx, by);
      else { int north = dy < GN && flr[dy][door_cx] >= 1 && flr[dy][door_cx] <= 4, blocked = 0;   // (the house is south of its front wall: the yard and the street are north)
          if (north) { for (int y = dy - 1; y >= 0; y--) if (sol[y][door_cx]) blocked = 1; } else { for (int y = dy; y < GN; y++) if (sol[y][door_cx]) blocked = 1; }
          if (blocked) t7b_fail(6, bx, by); } }
    // five of one thing in a row
    { int hh = 0, pp = 0; for (int k = 0; k < nobj; k++) { int id = OBJ_ID(&objs[k]); hh += id == 205; pp += id == 206; } t7h[0] += hh; t7h[1] += pp; t7h[2] += hh > 0; if (hh > 4 && !t7h[3]) { t7h[3] = bx; t7h[4] = by; } }   // (D81) hedge pieces, piers, lots with a hedge
    for (int y = 0; y < GN; y++) for (int x = 0; x + 4 < GN; x++) { int id = -1, run = 0; for (int q = 0; q < 5; q++) { int found = -1; for (int k = 0; k < nobj; k++) if (!((objs[k].rot >> 2) & 3) && objs[k].x == x + q && objs[k].y == y && IT_OF(&objs[k])->kind != 1) found = OBJ_ID(&objs[k]); if (found < 0 || (q && found != id)) break; id = found; run++; } if (run == 5 && id != 26 && id != 165 && id != 205 && id != 14 && id != 167) { t7b_fail(9, bx, by); } }
    // stairs: a free cell in the loft beside them (the landing)
    for (int k = 0; k < nobj; k++) if (OBJ_ID(&objs[k]) == 189 && !((objs[k].rot >> 2) & 3)) { int ok = 0; for (int d = 0; d < 4; d++) { int nx = objs[k].x + DX[d], ny = objs[k].y + DY[d]; if (nx >= 0 && ny >= 0 && nx < GN && ny < GN && uflr[0][ny][nx] && !lsol[ny][nx]) ok = 1; } if (!ok) t7b_fail(7, bx, by); }
    { int fl = 0, st = 0; for (int y = 0; y < GN; y++) for (int x = 0; x < GN; x++) fl |= uflr[0][y][x]; for (int k = 0; k < nobj; k++) st |= OBJ_ID(&objs[k]) == 189; if (fl && !st) t7b_fail(7, bx, by); }   // (D82) a loft with no stairs up to it
    // (D82) the loft as a floor of its own: from the landing every free cell of the upper floor is reachable (walls cross only at doors), and every thing up there has a reachable free cell beside it
    { static u8 ls[GN][GN]; memset(ls, 0, sizeof ls); int t = 0, h = 0, any = 0, lost = 0;
      for (int k = 0; k < nobj; k++) if (OBJ_ID(&objs[k]) == 189 && !((objs[k].rot >> 2) & 3)) { int sw, sh; obj_fp(&objs[k], &sw, &sh); for (int yy = objs[k].y; yy < objs[k].y + sh; yy++) for (int xx = objs[k].x; xx < objs[k].x + sw; xx++) for (int d = 0; d < 4; d++) { int nx = xx + DX[d], ny = yy + DY[d]; if (nx >= 0 && ny >= 0 && nx < GN && ny < GN && uflr[0][ny][nx] && !lsol[ny][nx] && !ls[ny][nx]) { ls[ny][nx] = 1; qx[t] = nx; qy[t++] = ny; } } }   // (from any cell the flight stands on: a lot turned over has its stairs' origin at the other end)
      while (h < t) { int x = qx[h], y = qy[h++]; for (int d = 0; d < 4; d++) { int nx = x + DX[d], ny = y + DY[d]; if (nx < 0 || ny < 0 || nx >= GN || ny >= GN || ls[ny][nx] || !uflr[0][ny][nx] || lsol[ny][nx]) continue;
            int w = d == 0 ? uvwl[0][y][x + 1] : d == 1 ? uvwl[0][y][x] : d == 2 ? uhwl[0][y + 1][x] : uhwl[0][y][x]; if (w && w != 5) continue; ls[ny][nx] = 1; qx[t] = nx; qy[t++] = ny; } }
      for (int y = 0; y < GN; y++) for (int x = 0; x < GN; x++) { if (uflr[0][y][x]) any = 1; if (uflr[0][y][x] && !lsol[y][x] && !ls[y][x]) { lost = 1; if (!t7l[0]) { t7l[0] = 1; t7l[1] = x; t7l[2] = y; t7l[3] = bx; t7l[4] = by; } } }
      for (int k = 0; k < nobj; k++) if (((objs[k].rot >> 2) & 3) && t7b_bed_id(OBJ_ID(&objs[k]))) { int w, hh, ok = 0; obj_fp(&objs[k], &w, &hh);
            for (int y = objs[k].y - 1; y <= objs[k].y + hh && !ok; y++) for (int x = objs[k].x - 1; x <= objs[k].x + w && !ok; x++) { if (x < 0 || y < 0 || x >= GN || y >= GN) continue; if ((x < objs[k].x || x >= objs[k].x + w) && (y < objs[k].y || y >= objs[k].y + hh)) continue; if (ls[y][x]) ok = 1; }
            if (!ok) { lost = 1; if (!t7l[0]) { t7l[0] = 2; t7l[1] = objs[k].x; t7l[2] = objs[k].y; t7l[3] = bx; t7l[4] = by; t7l[5] = OBJ_ID(&objs[k]); } } }
      if (any && lost) t7b_fail(11, bx, by); }
}
static void ds_t7_audit(void) {
    static u8 seen[GN][GN]; static int qx[GN * GN], qy[GN * GN];
    for (int by = 380; by < 470; by++) for (int bx = 480; bx < 570; bx++) {
        BInfo b; bm_block(bx, by, &b); LotPlan pl; bm_lot_plan(bx, by, &b, &pl); if (!pl.type) continue;
        lot_enter(bx, by); LV = 0; t7a[0]++; ds_t7_audit2(bx, by); if (pl.type < 10) t7a_n[pl.type][pl.face & 3]++;
        int bed = 0, wc = 0, fr = 0; static u8 once[GN][GN][4]; memset(once, 0, sizeof once); int dup = 0, off = 0;
        for (int k = 0; k < nobj; k++) { const Obj *o = &objs[k]; int id = OBJ_ID(o); if (o->x >= GN || o->y >= GN) { off++; continue; } int st = (o->rot >> 2) & 3;
            if (id == 16 || id == 177 || id == 178 || id == 179 || id == 188 || id == 20) bed = 1; if (id == 18) wc = 1; if (id == 11) fr = 1; if (IT_OF(o)->kind != 1) { int fw, fh; obj_fp(o, &fw, &fh); for (int yy = o->y; yy < o->y + fh && yy < GN; yy++) for (int xx = o->x; xx < o->x + fw && xx < GN; xx++) { if (once[yy][xx][st]) dup++; once[yy][xx][st] = 1; } } }   // (D80: by footprint; a rug is flat and things stand on it)
        if (!bed) { t7a[1]++; t7a_fail(1, bx, by); } if (!wc) { t7a[2]++; t7a_fail(2, bx, by); } if (!fr) { t7a[3]++; t7a_fail(3, bx, by); } if (dup) { t7a[4]++; t7a_fail(4, bx, by); } if (off) { t7a[5]++; t7a_fail(5, bx, by); }
        memset(seen, 0, sizeof seen); occ_ok = 0; int h = 0, t = 0, sx = door_cx, sy = door_cy; if (sx < 0 || sy < 0 || sx >= GN || sy >= GN) { t7a[6]++; t7a_fail(6, bx, by); continue; }
        seen[sy][sx] = 1; qx[t] = sx; qy[t++] = sy; int street = 0;
        { int wy = hwl[door_cy][door_cx] == 5 ? door_cy : door_cy + 1; for (int x = 0; x < GN; x++) if (wy > 0 && wy < GN && hwl[wy][x] == 5) for (int q = 0; q < 2; q++) { int iy = wy - q; if (!seen[iy][x]) { seen[iy][x] = 1; qx[t] = x; qy[t++] = iy; } } }   // (a terrace pair has two front doors on the same wall line)
        while (h < t) { int x = qx[h], y = qy[h++]; static const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 };
            for (int d = 0; d < 4; d++) { int nx = x + DX[d], ny = y + DY[d]; if (!edge_open(x, y, nx, ny)) continue; if (nx < 0 || ny < 0 || nx >= GN || ny >= GN) { street = 1; continue; } if (seen[ny][nx] || obj_solid(nx, ny)) continue; seen[ny][nx] = 1; qx[t] = nx; qy[t++] = ny; } }
        if (!street) { t7a[6]++; t7a_fail(6, bx, by); }
        int bad = 0; for (int k = 0; k < nobj; k++) { const Obj *o = &objs[k]; if ((o->rot >> 2) & 3) continue; int id = OBJ_ID(o); if (!(id == 16 || id == 18 || id == 11 || id == 28 || id == 30 || id == 17) || o->x >= GN || o->y >= GN) continue; int ok = 0;
            for (int d = 0; d < 4; d++) { static const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 }; int nx = o->x + DX[d], ny = o->y + DY[d]; if (nx < 0 || ny < 0 || nx >= GN || ny >= GN) continue; if (seen[ny][nx] && edge_open(nx, ny, o->x, o->y)) ok = 1; }
            if (!ok) { if (!bad && !t7a_dbg[0]) { t7a_dbg[0] = id; t7a_dbg[1] = o->x; t7a_dbg[2] = o->y; t7a_dbg[3] = t; t7a_dbg[4] = o->rot; t7a_dbg[5] = door_cx; t7a_dbg[6] = door_cy; for (int yy = 0; yy < GN; yy++) for (int xx = 0; xx < GN; xx++) { int v = seen[yy][xx] | (obj_solid(xx, yy) << 1); for (int q = 0; q < nobj; q++) if (objs[q].x == xx && objs[q].y == yy && !((objs[q].rot >> 2) & 3)) v |= (OBJ_ID(&objs[q]) + 1) << 4; t7a_map[yy * GN + xx] = v; } for (int yy = 0; yy <= GN; yy++) for (int xx = 0; xx < GN; xx++) t7a_hw[yy * GN + xx] = hwl[yy][xx]; for (int yy = 0; yy < GN; yy++) for (int xx = 0; xx <= GN; xx++) t7a_vw[yy * (GN + 1) + xx] = vwl[yy][xx]; } bad++; } }
        if (bad) { t7a[7]++; t7a_fail(7, bx, by); } }
    t7a[8] = 1;
}
#endif
int main(void) {
    irqEnable(IRQ_VBLANK); irqSet(IRQ_VBLANK, vb_latch); powerOn(POWER_ALL_2D | POWER_3D_CORE | POWER_MATRIX);
    videoSetMode(MODE_5_3D | DISPLAY_BG3_ACTIVE);
    videoSetModeSub(MODE_5_2D | DISPLAY_BG3_ACTIVE);
    vramSetBankA(VRAM_A_TEXTURE); vramSetBankB(VRAM_B_TEXTURE); vramSetBankC(VRAM_C_SUB_BG); vramSetBankD(VRAM_D_MAIN_BG_0x06000000);
    int bg = bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0); scr_sub = scr = bgGetGfxPtr(bg);
    int bgm = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0); hud = bgGetGfxPtr(bgm); bgSetPriority(bgm, 0);
    if (isDSiMode()) setCpuClock(true); cpu_probe();   // (D40) is the CPU the DSi's fast one?
    glInit(); glEnable(GL_TEXTURE_2D); bub_init();   // (D85) the bubbles' sprites
    vramSetBankA(VRAM_A_LCD); for (int k = 0; k < NDSTEX; k++) for (int i = 0; i < 64; i++) VRAM_A[k * 64 + i] = DSTEX[k][i]; vramSetBankA(VRAM_A_TEXTURE);   // (D43) the textures, 128 bytes each at the start of bank A
    glEnable(GL_ANTIALIAS); glClearColor(14, 20, 31, 31); glClearPolyID(63); glClearDepth(0x7FFF); glViewport(0, 0, 255, 191); REG_BG0CNT = BG_PRIORITY(1);
    snd_init(); tabs_init(); for (int c = 0; c < 256; c++) if (PS1ID[c]) ID2CH[PS1ID[c] - 1] = (u8)c; bm_dials_default(); bm_gen = BM_GEN_CURRENT; bm_new(seed); pop_build();   // (D79: new lives are world version 7, the town plan; D84: version 8, with its street variety)
    cur_set = bm_capital(); town_pick(cur_set);
#ifdef DS_AT_BX
    sel_x = DS_AT_BX; sel_y = DS_AT_BY;   // (test builds: the lot the shot rig starts on)
#endif
    lot_reset(); funds = 3500; sims[0].skin = 2; sims[0].hair = 4; sims[0].hcol = 0; sims[0].shirt = 0; mode = M_TITLE; title_scan(); lcdMainOnTop(); hud_clear();
    int yaw = 0, dist = 13000, frames = 0, dirty = 1; unsigned lastsig = 0; int lastmode = -1;
#ifdef DSTEST
    TIMER_DATA(0) = 0; TIMER_DATA(1) = 0; TIMER_CR(1) = TIMER_ENABLE | TIMER_CASCADE; TIMER_CR(0) = TIMER_ENABLE | TIMER_DIV_1;
#endif
    while (1) {
        PROF(5);
#ifdef DS_ROAD_AUDIT
        { static int done; if (!done && mode == M_LIVE) { done = 1; ds_road_audit(); } }
#endif
#ifdef DS_MUSIC_TEST
        // (D79) test builds for ports/dsi/test/ds_music.sh: the POKE of the test runner does not reach the game (the emulated ARM9 data cache keeps its own copy), so the build
        // changes the song itself: DS_MUSIC_TEST=1 at vblanks 150, 300 ... 900 (songs 5, 12, 19 ...), DS_MUSIC_TEST=2 the synth tunes from the first vblank
        { static u8 mdone[7]; static const int MF[6] = { 150, 300, 450, 600, 750, 900 };
#if DS_MUSIC_TEST == 2
          if (!mdone[6] && vbl_n >= 1) { mdone[6] = 1; o_msrc = 1; }
#else
          for (int q = 0; q < 6; q++) if (!mdone[q] && (int)vbl_n >= MF[q]) { mdone[q] = 1; o_song = 5 + 7 * q; }
#endif
        }
#endif
#ifdef DS_TOUR
        ds_tour();
#endif
#ifdef DS_ACT_TEST
        ds_act_test();
#endif
#ifdef DS_ISL_TEST
        ds_isl_test();
#endif
#ifdef DS_OUTING_TEST
        ds_outing_test();
#endif
#if defined(DSTEST) && defined(DS_CUTAWAY_TEST)
        ds_cutaway_fixture();
#endif
#if defined(DSTEST) && defined(DS_ROOF_STAIRS_TEST)
        ds_roof_stairs_test();
#endif
#ifdef DS_ACT_HOMES
        ds_act_homes();
#endif
#ifdef DS_T7_AUDIT
        { static int done7; if (!done7 && mode == M_LIVE) { done7 = 1; ds_t7_audit(); } }
#endif
        int steps; { static u32 lastv; u32 v = vbl_n; steps = (int)(v - lastv); lastv = v; if (steps < 1) steps = 1; if (steps > 4) steps = 4; }   // (D39) game steps this pass: one a vblank
        ui_heavy = 0; scanKeys(); int held = keysHeld(), down = keysDown(); touchPosition tp = {0}; if (held & KEY_TOUCH) touchRead(&tp);
        { u32 ld = lat_down; lat_down = 0; down |= (int)ld; if (down & KEY_TOUCH) lat_press = 0; else if (lat_press && lat_got) { lat_press = 0; down |= KEY_TOUCH; tp.px = (u16)lat_tx; tp.py = (u16)lat_ty; } }
#ifdef DSTEST
        { static u32 pt_top, pt_mid, pt_end; extern u32 dbg_pt[3]; pt_top = dbg_pt[0]; pt_mid = dbg_pt[1]; pt_end = dbg_pt[2];
          if (steps >= 3 && dbg_logn < 48) { dbg_log[dbg_logn][0] = (int)vbl_n; dbg_log[dbg_logn][1] = steps; dbg_log[dbg_logn][2] = dbg_ui[0]; dbg_log[dbg_logn][3] = (int)(pt_mid - pt_top); dbg_log[dbg_logn][4] = (int)(pt_end - pt_mid); dbg_log[dbg_logn][5] = dbg_ui[1]; dbg_logn++; }
          dbg_pt[0] = prof_now(); }
        { int pc = __builtin_popcount((u32)down & UI_MASK); if (pc) { ui_proc += pc; ui_cur = ui_t0 ? ui_t0 : vbl_n; ui_t0 = 0; } ui_stp[steps > 4 ? 4 : steps]++; }
#endif
        { static int tb_mode = -1, tb_wait;   // (D34) a new screen takes no touch until the stylus that opened it is lifted: a tap held over the switch to the Map no longer picks the block under it
          if (mode != tb_mode) { tb_mode = mode; tb_wait = 1; }
          if (tb_wait) { if (!(held & KEY_TOUCH) || (down & KEY_TOUCH)) tb_wait = 0; else held &= ~KEY_TOUCH; } }
        const Settle *s = bm_set(cur_set); msg_t = msg_t > 0 ? msg_t - 1 : 0; occ_check();
        unsigned sig = 0; int forced = (mode != lastmode); lastmode = mode;
        if (mode == M_TITLE) {
            if (title_del_armed &&
                ds_confirm_expired((u32)vbl_n, title_del_stamp,
                                   TITLE_DELETE_CONFIRM_FRAMES)) {
                title_del_armed = 0; title_rd = 1;
            }
            if (opt_on) { op_tick(held); if (down & KEY_TOUCH) op_touch(tp.px, tp.py); if (opt_on) op_keys(held, down); }   // (D70) Options: touch and buttons both
            else {
                if(down&KEY_TOUCH)title_touch(tp.px,tp.py);
                else if(title_help){if(down&(KEY_B|KEY_START))title_help=0;else if(down&(KEY_LEFT|KEY_L))help_page=ds_help_page(help_page,-1);else if(down&(KEY_RIGHT|KEY_R|KEY_A))help_page=ds_help_page(help_page,1);if(down)title_rd=1;}
                else if(title_new_kind){
                    if(down&(KEY_B|KEY_START)){title_new_kind=0;title_rd=1;}
                    else {if(down&(KEY_UP|KEY_DOWN))title_confirm_sel^=1;
                        if(down&KEY_A){if(title_confirm_sel)title_begin(0,1234);else title_new_kind=0;}if(down)title_rd=1;}
                }else if(title_setup >= 0 || title_worlds){
                    int count = title_setup >= 0 ? 4 : sav_worlds + 1;
                    int r = ui_rep(held,down,vbl_n),ns = title_row;
                    if(r&KEY_UP)ns=(ns+count-1)%count;if(r&KEY_DOWN)ns=(ns+1)%count;
                    if(ns!=title_row){title_row=ns;title_del_armed=0;ui_snd(UI_MOVE);title_rd=1;}
                    if(down&(KEY_B|KEY_START)){
                        if(title_setup>=0)title_setup_choose(3);else title_worlds=0;
                        title_del_armed=0;title_rd=1;
                    }else if(down&KEY_A){
                        if(title_setup>=0)title_setup_choose(title_row);
                        else if(title_row<sav_worlds)title_open_world(title_row);else{title_worlds=0;title_rd=1;}
                    }else if((down&KEY_X)&&title_setup<0)title_delete(title_row);
                }else{
                    int r=ui_rep(held,down,vbl_n),ns=slot_sel;
                    int first = title_latest < 0;
                    if(r&KEY_UP)ns=ns<=first?4:ns-1;if(r&KEY_DOWN)ns=ns==4?first:ns+1;
                    if(ns!=slot_sel){slot_sel=ns;title_del_armed=0;ui_snd(UI_MOVE);title_rd=1;}
                    if(down&KEY_Y){title_del_armed=0;opt_enter();}
                    else if(down&KEY_A){ui_snd(UI_OK);title_choose(slot_sel);title_rd=1;}
                }
            }
            if (mode == M_TITLE && opt_on) { if (forced) op_full = 3; if (op_rd || forced) op_draw(); }
            else if (mode == M_TITLE) {
                static const char *shown_message; static int shown_message_on;
                int message_on = msg_t > 0;
                if (forced || (down & KEY_TOUCH) || title_rd || message_on != shown_message_on || (message_on && msg != shown_message)) {
                    title_rd = 0; draw_title(); shown_message = msg; shown_message_on = message_on;
                }
            }
#ifdef DSTEST
            static int sh_done; if ((held & KEY_SELECT) && !sh_done) { sh_done = 1; int sv = test_ex; scr = hud; rect(0, 0, 256, 192, C15(14, 20, 28)); Sim t = sims[0];
                for (int k = 0; k < EX_N; k++) { test_ex = k + 1; face(2 + k * 28, 2, 26, &t); face(2 + k * 28, 32, 16, &t); face(2 + (k % 5) * 50, 54 + (k / 5) * 68, 48, &t); }
                test_ex = sv; }
#endif
            yaw = 0; pitch = 0; dist = 6000;
        } else if (mode == M_CAS) {
            int redraw = cas_controls(held,down,tp.px,tp.py) || forced;
            if (redraw || cas_drag) { draw_cas(); scr = hud; cas_top(); }
            if (cas_done) { int dn = cas_done; cas_done = 0; if (dn == 2) { set_mode(M_TITLE); title_scan(); } else { cas_name(); tp_commit(); set_mode(M_MAP); } dirty = 1; }
            { int td, ty; cas_cam(&td, &ty); if (cas_step == CS_LOOKS && td > 10000) td += (cas_mult - 1) * 3000; int d1 = td - cas_cd, d2 = ty - cas_cy; cas_cd += d1 / 5 + (d1 > 0) - (d1 < 0); cas_cy += d2 / 5 + (d2 > 0) - (d2 < 0); }
            yaw = sinLerp(frames * 70) / 2; pitch = 0; dist = cas_cd;
        } else if (mode == M_MAP) {
            if (map_navigation_back(down)) { down = held = 0; forced = 1; }
            if (mode == M_MAP) {
            if (forced) { dist = 13000; ds_mapview_follow(&map_x0, &map_y0, sel_x, sel_y, MW, MH, BM_N, 1); }
            if (down & (KEY_L | KEY_R)) { cur_set = (cur_set + ((down & KEY_R) ? 1 : bm_nset() - 1)) % bm_nset(); town_pick(cur_set); ds_mapview_follow(&map_x0, &map_y0, sel_x, sel_y, MW, MH, BM_N, 1); dirty = 1; }
            /* Repeat after the first key press, as in the menus. A world can be
             * hundreds of blocks wide; walking one cell per press felt stuck. */
            int nav = ui_rep(held, down, vbl_n);
            if (nav & KEY_LEFT) { sel_x--; dirty = 1; } if (nav & KEY_RIGHT) { sel_x++; dirty = 1; }
            if (nav & KEY_UP) { sel_y--; dirty = 1; } if (nav & KEY_DOWN) { sel_y++; dirty = 1; }
            if (sel_x < 0) sel_x = 0; if (sel_y < 0) sel_y = 0;
            if (sel_x >= BM_N) sel_x = BM_N - 1; if (sel_y >= BM_N) sel_y = BM_N - 1;
            if (!(held & KEY_TOUCH)) ds_mapview_follow(&map_x0, &map_y0, sel_x, sel_y, MW, MH, BM_N, 0);
            if (held & KEY_X) { if (dist > 3000) dist -= 60; } if (held & KEY_Y) { if (dist < 16000) dist += 60; }
            int enter = down & KEY_A, inmap = tp.py < MH * 8 && tp.px < MW * 8;
            int nx = map_x0 + tp.px / 8, ny = map_y0 + tp.py / 8;
            if (down & KEY_TOUCH) {
                if (tp.py >= MH * 8) { map_chip(tp.px, tp.py); dirty = 1; }
                else if (inmap) {
                    if (ne_on) { sel_x = nx; sel_y = ny; ne_cell(nx, ny); ne_last_x = nx; ne_last_y = ny; dirty = 1; }
                    else if (nx == sel_x && ny == sel_y) enter = 1; else { sel_x = nx; sel_y = ny; dirty = 1; } }
            } else if ((held & KEY_TOUCH) && inmap) {
                if (ne_on) { if (nx != ne_last_x || ny != ne_last_y) { sel_x = nx; sel_y = ny; ne_cell(nx, ny); ne_last_x = nx; ne_last_y = ny; dirty = 1; } }
                else if (nx != sel_x || ny != sel_y) { sel_x = nx; sel_y = ny; dirty = 1; } }
            if (!(held & KEY_TOUCH)) ne_last_x = -1;
            /* Don't move the map underneath an in-progress stylus stroke.
             * Follow its final position once the stylus lifts. */
            if (!(held & KEY_TOUCH)) {
                int px0 = map_x0, py0 = map_y0;
                ds_mapview_follow(&map_x0, &map_y0, sel_x, sel_y, MW, MH, BM_N, 0);
                if (px0 != map_x0 || py0 != map_y0) dirty = 1;
            }
            if (map_enter) { enter = 1; map_enter = 0; }
            if (enter && !ne_on) { map_visit(); forced = 1; lastsig = ~lastsig; }
            if (forced) dirty = 1;
            if (dirty) { scr = offbuf; draw_map(); off_show(scr_sub); dirty = 0; }
            if (msg_t > 0) toast(128, 146, msg);
            yaw += (o_spin == 0 ? 0 : o_spin == 1 ? 40 : o_spin == 2 ? 80 : 170); pitch = 3200;
            }
        } else if (mode == M_LIVE) {
            LV = slv[ctl];
#ifdef DSTEST
#ifdef AUTO_SCENE
            { static int at_n, fired; if (!fired && ++at_n >= 10 && (held & (KEY_X | KEY_Y | KEY_L | KEY_R | KEY_SELECT))) { fired = 1; down &= ~(KEY_X | KEY_Y | KEY_L | KEY_R | KEY_SELECT); test_scene = AUTO_SCENE +((held & KEY_X) != 0) + 2 * ((held & KEY_Y) != 0) + 4 * ((held & KEY_L) != 0) + 8 * ((held & KEY_R) != 0); } }   // (the keys held then add 1 X, 2 Y, 4 L, 8 R)   // (when the emulator's poke does not reach: a build that opens that scene itself)
#endif
            if (test_scene) { int sc = test_scene; test_scene = 0;   // (test builds only: the emulator runner pokes a scene number here to measure it: 1 island, 2 farm, 3 busy street, 4 Strange Town)
                if (sc == 1) travel_go(Z_ISLAND); else if (sc == 4) travel_go(Z_TOWN);
                else if (sc == 2) { memset(flr, 0, sizeof flr); memset(hwl, 0, sizeof hwl); memset(vwl, 0, sizeof vwl); nobj = 0; gen_public(LOT_FARM, 1); occ_ok = 0; for (int q = 0; q < nsim; q++) { sims[q].x = sims[q].tx = sims[q].wx = (7 + q) * 16; sims[q].y = sims[q].ty = sims[q].wy = 11 * 16; sims[q].act = -1; } }
                else if (sc == 3) { for (int q = 0; q < nsim; q++) { sims[q].x = sims[q].tx = sims[q].wx = (door_cx + q) * 16; sims[q].y = sims[q].ty = sims[q].wy = 13 * 16; sims[q].act = -1; } live_pitch = 2200; yaw_t = live_yaw = 4096 * 2; live_dist = 14000; }
                else if (sc == 6) { live_pitch = 2600; live_dist = 4200; yaw_t = live_yaw = 4096 + 600; }   // (6: close up on the house, to see the patterns)
                else if (sc >= 170 && sc <= 175) { static const int PI_[6] = { 7000, 7000, 5200, 3600, 7000, 5200 }, DI_[6] = { 15800, 15800, 15800, 9000, 15800, 15800 }; live_pitch = PI_[sc - 170]; live_dist = DI_[sc - 170]; yaw_t = live_yaw = sc <= 173 ? 4096 * 2 : 4096; cam_free = 0; }   // (D79 shots: 170-172 looking north from the south, 173-175 the other way; high, middle and close)
                else if (sc >= 190 && sc <= 193) {   // (D85) the thought bubbles: 190 the player hungry (urgent), a housemate tired and one needing the loo; 191 the same in Strange Town; 192 a friend and a stopped townsperson beside the player; 193 everyone fine (no bubble)
                    if (sc == 191) travel_go(Z_TOWN);
                    if (sc == 193) { for (int q = 0; q < nsim; q++) for (int n = 0; n < 6; n++) sims[q].need[n] = 80; }
                    else if (sc != 192) { sims[ctl].need[0] = 8; if (nsim > 1) sims[1].need[2] = 18; if (nsim > 2) sims[2].need[4] = 20; }
                    if (sc == 192) { city_spawn(); int nn = 0; for (int k = 0; k < CITN && nn < 2; k++) { Cit *c = &cits[k]; c->on = 1; c->stage = 4; c->x = sims[ctl].x + (nn ? 48 : -40); c->y = sims[ctl].y + 24; c->id = (u16)(300 + k); { CRel *cr = crel(c->id); if (cr) cr->rel = 5; } if (nn) c->stop = 900; nn++; } minutes = 12 * 60; } }
                else if (sc == 5) { live_pitch = 1800; live_dist = 16000; yaw_t = live_yaw = 4096 * 2 + 1500; }   // (5: the horizon)
                else if (sc >= 10 && sc < 13) { o_look = sc - 10; o_dirty = 1; }   // (10-12: Classic, Rich, Toon)
                else if (sc >= 20 && sc < 23) { o_detl = sc - 20; o_dirty = 1; }
                else if (sc >= 30 && sc < 33) { o_roof = sc - 30; o_dirty = 1; }
                else if (sc >= 60 && sc < 70) { test_ex = sc == 69 ? 0 : sc - 59; life_ver++; }   // (60-68: every face in that mood, 69: as the game decides; 100: the sheet)
                else if (sc == 140) { for (int q = 1; q < nsim; q++) dtr[q].f = TF_AUTO | TF_PEND; info_pg = 2; cur_sim = 1; life_ver++; ui_ver++; }   // (D73: 140 the traits page of the second housemate, 141 the first, 142 a move-in with its toast)
                else if (sc == 141) { for (int q = 1; q < nsim; q++) dtr[q].f = TF_AUTO | TF_PEND; info_pg = 2; cur_sim = nsim > 2 ? 2 : 1; life_ver++; ui_ver++; }
                else if (sc == 142) { trg_quiet = 0; new_sim(26, 2, 3, 1, 2, "Morgan Vale", 9 * 16, 9 * 16); info_pg = 2; cur_sim = nsim - 1; life_ver++; ui_ver++; }
                else if (sc >= 156 && sc <= 158) {   // (D76) 156: the player's own traits page (info page 2, sim 0), 157: a housemate's wish page (info page 3), 158: the same with a wish done
                    trf_init(); if (sc == 156) { int k = 0; for (int id = 1; id <= TR_MAXID && k < 6; id += 37) if (trf_on(id)) dtr[0].tid[k++] = (u16)id; int w = 1; while (w < WISH_N && !trf_won(w)) w++; dtr[0].wish = (u8)w; tr_unl = 2; cur_sim = 0; info_pg = 2; }
                    else { trg_quiet = 0; if (nsim < 2) new_sim(26, 2, 3, 1, 2, "Morgan Vale", 9 * 16, 9 * 16); dtr[1].f = TF_AUTO | TF_PEND; trg_assign(1, 0); if (sc == 158) { int n = 0; for (int w = 1; w <= WISH_N && n < 3; w++) if (trf_won(w) && w != dtr[1].wish) { dtr[1].wd[w >> 3] |= (u8)(1 << (w & 7)); n++; } } cur_sim = 1; info_pg = 3; }
                    life_ver++; ui_ver++; }
                else if (sc == 149) { for (int k = 0; k < NCIT; k++) if (cits[k].on && cit_vis(&cits[k])) { popup = 3; popup_i = k; break; } if (!popup) for (int k = 0; k < NCIT; k++) if (cits[k].on) { popup = 3; popup_i = k; break; } life_ver++; ui_ver++; }   // (D75: 149 a townie's pop-up: name, sign, strongest bar)
                else if (sc >= 150 && sc <= 155) { static const char *const NM[5] = { "Ruby Hart", "Jonah Hart", "Ada Hart", "Ned Hart", "Opal Hart" }; static const u8 AG[5] = { 8, 15, 33, 47, 71 }; trg_quiet = 0; for (int q = nsim; q < 6; q++) new_sim(AG[q - 1], (u8)q % 6, (u8)q % 3, (u8)q % 4, (u8)q % 6, NM[q - 1], (9 + q) * 16, 9 * 16); for (int q = 1; q < nsim; q++) dtr[q].f = TF_AUTO | TF_PEND; info_pg = 2; cur_sim = sc - 149 < nsim ? sc - 149 : nsim - 1; life_ver++; ui_ver++; }   // (D75: 150..155 a household of six, the traits page of housemate 1..5 (X, Y, X+Y, L, L+X, L+Y with AUTO_SCENE=149))
                else if (sc == 160 || sc == 161) {   // (D76) 160: a townie moves in (as S_INVITE does) and the save is written, pers_sig = the Sim's personality (and test_sres 700 + 1 if it is the town card's one); 161: the save is read back, pers_sig = the same Sim's personality again
                    if (sc == 160) { city_spawn(); Cit *ct = 0; for (int k = 0; k < NCIT; k++) if (cits[k].on) { ct = &cits[k]; break; } char nm[20]; cit_name(ct, nm); new_sim(28, ct->skin, 1, ct->hair, ct->shirt, nm, 9 * 16, 9 * 16); psd[nsim - 1] = ct->ps; dtr[nsim - 1].f = TF_AUTO | TF_PEND; trg_assign(nsim - 1, 0);
                        TrPers a, b; trf_pers_from_seed(ct->ps, ct->stage, &a); trg_pers(nsim - 1, &b); int same = 1; for (int q = 0; q < 5; q++) if (a.bar[q] != b.bar[q]) same = 0; if (a.sign != b.sign) same = 0; u32 k = 0; for (int q = 0; q < 5; q++) k = k * 11 + b.bar[q]; pers_sig = (k * 12 + b.sign) * 6 + b.asp; test_sres = 700 + same; sav_write(); }
                    else { test_sres = 800 + sav_apply(); TrPers b; trg_pers(nsim - 1, &b); u32 k = 0; for (int q = 0; q < 5; q++) k = k * 11 + b.bar[q]; pers_sig = (k * 12 + b.sign) * 6 + b.asp; } }
                else if (sc == 159) {   // (D76) 24 townies with the SAME name (ids 5 + 96 z) and their personalities: pers_sig a checksum of all, pers_dist how many differ (a bar tuple, sign, aspiration), pers_dup how many share a name with the first
                    city_spawn(); static u32 seen[NCIT]; int nd = 0, dup = 0; u32 h = 2166136261u; char n0[24], n1[24];
                    for (int z = 0; z < NCIT; z++) { Cit *q = &cits[z]; q->id = (u16)(5 + 96 * z); q->ps = persona_town_seed((u32)seed, q->id); cit_name(&cits[0], n0); cit_name(q, n1); if (!strcmp(n0, n1)) dup++;
                        u32 k = pers_key(q); int f = 0; for (int y = 0; y < nd; y++) if (seen[y] == k) f = 1; if (!f) seen[nd++] = k; h = (h ^ k) * 16777619u; }
                    pers_sig = h; pers_dist = (unsigned)nd; pers_dup = (unsigned)dup; test_sres = 600 + (int)(sav_write() != 0); }
                else if (sc >= 145 && sc <= 148) {   // (D75: the townies are the same people. 145: spawn them and write the save; 146: read it back and spawn them again; 147: the same as 145 for an old save (their ids as before D75); 148: spawn them for the seed in town_sig_seed. town_sig is a checksum of their ids, looks and names)
                    if (sc == 146) test_sres = 500 + sav_apply();
                    if (sc == 147) town_legacy = 1; if (sc == 148) { seed = (int)town_sig_seed; bm_new((u32)seed); }
                    city_spawn(); { u32 h = 2166136261u; char nb[24]; for (int z = 0; z < NCIT; z++) { const Cit *q = &cits[z]; h = (h ^ q->id) * 16777619u; h = (h ^ (u32)(q->skin | q->shirt << 4 | q->hair << 8 | q->pants << 12 | q->stage << 16)) * 16777619u; cit_name(q, nb); for (const char *t = nb; *t; t++) h = (h ^ (u8)*t) * 16777619u; } town_sig = h; }
                    { static u32 seen2[NCIT]; int nd = 0; u32 h = 2166136261u; for (int z = 0; z < NCIT; z++) { u32 k = pers_key(&cits[z]); int f = 0; for (int y = 0; y < nd; y++) if (seen2[y] == k) f = 1; if (!f) seen2[nd++] = k; h = (h ^ k) * 16777619u; } pers_sig = h; pers_dist = (unsigned)nd; }
                    if (sc == 145) test_sres = 300 + sav_write(); }
                else if (sc == 143 || sc == 144) {   // (D73: 143 gives traits and wishes and writes the save, 144 reads it back; test_sres 300 + write/apply result, trg_sig the trait state's checksum: the two must match)
                    if (sc == 143) { trf_init(); { int k = 0, w = 1; for (int id = 1; id <= TR_MAXID && k < 6; id += 37) if (trf_on(id)) dtr[0].tid[k++] = (u16)id; while (w < WISH_N && !trf_won(w)) w++; dtr[0].wish = (u8)w; } tr_unl = 2; dtr[0].wd[0] = 6; tr_earned = 5; tr_recent[0] = dtr[0].tid[1]; test_sres = 300 + sav_write(); }
                    else test_sres = 400 + sav_apply();
                    { u32 h = 2166136261u; for (int z = 0; z < nsim && z < SIM_MAX; z++) { for (int k = 0; k < TR_SLOTS; k++) h = (h ^ dtr[z].tid[k]) * 16777619u; h = (h ^ dtr[z].wish) * 16777619u; } for (int z = 0; z < 8; z++) h = (h ^ dtr[0].wd[z]) * 16777619u; h = (h ^ tr_unl) * 16777619u; h = (h ^ tr_earned) * 16777619u; trg_sig = h; } }
                else if (sc == 71 || sc == 72) mg_test_save(sc);   // (D62: 71 writes a save with scores and family links, 72 loads it)
                else if (sc == 70) { live_pitch = 2000; live_dist = 1800; yaw_t = live_yaw = 4096 + 600; }   // (70: face height camera)
                else if ((sc >= 40 && sc < 60) || (sc >= 73 && sc < 80) || (sc >= 80 && sc < 116)) mg_test(sc); }   // (D45 on: the mini-games' test scenes, ds_games.c)   // (30-32: Roofs Cutaway, Always, Hide)   // (20-22: Detail Auto, DS, DSi)
#endif
            int modal_frame = live_modal_open();
            down = live_controls(held, down, steps, tp.px, tp.py, &forced);
            modal_frame |= live_modal_open() || mode != M_LIVE;
#ifdef DSTEST
            if (zone == Z_ISLAND && (down & KEY_SELECT) && (held & KEY_L) && (held & KEY_R)) { if (!modal_frame) cam_free ^= 1; isl_wood += 20; isl_stone += 10; isl_leaves += 20; }   // (test builds only: island stock)
            if (zone != Z_ISLAND && (down & KEY_SELECT) && (held & KEY_L) && (held & KEY_R)) { if (!modal_frame) cam_free ^= 1; int bed = -1; for (int q = 0; q < nobj; q++) if (ID2CH[OBJ_ID(&objs[q])] == 0xDB) bed = q;   // (test builds only: the first press makes this lot a farm, the next ones jump to the next morning)
                if (bed < 0) { memset(flr, 0, sizeof flr); memset(hwl, 0, sizeof hwl); memset(vwl, 0, sizeof vwl); nobj = 0; gen_public(LOT_FARM, 1); funds += 5000; occ_ok = 0; for (int q = 0; q < nsim; q++) { sims[q].x = sims[q].tx = sims[q].wx = (7 + q) * 16; sims[q].y = sims[q].ty = sims[q].wy = 11 * 16; sims[q].act = -1; } }
                else { minutes += 1440 - minutes % 1440 + 360; day_roll(); } }
            if ((down & KEY_START) && (held & KEY_L) && (held & KEY_R)) { static int fk; int want = 0xDB + (fk++ & 3); menu_open = 0;   // (test builds only: the popup of the next farm thing in turn: crop bed, coop, cow, stand)
                for (int q = 0; q < nobj; q++) if (ID2CH[OBJ_ID(&objs[q])] == want) { popup = 1; popup_i = q; popup_n = obj_acts(q, popup_lab, popup_code); break; } }
#endif
#ifdef DSTEST
            { if (down & KEY_SELECT) test_ex = test_ex % EX_N + 1; if (down & KEY_START) test_ex = 0; }   // (test builds: SELECT steps through the moods, START lets the game decide)
#endif
            live_yaw += (yaw_t - live_yaw) / 4; if (yaw_t - live_yaw > -4 && yaw_t - live_yaw < 4) live_yaw = yaw_t;
            simulation_advance(steps, M_LIVE, modal_frame); PROF(0);
            int tx = sims[cur_sim].x * 2 * T / 16 - GN * T + T, tz = sims[cur_sim].y * 2 * T / 16 - GN * T + T; if (!cam_free) { static int cxf, czf, lastv; int tk = (int)(vbl_n - (u32)lastv); lastv = (int)vbl_n; if (tk < 1) tk = 1; if (tk > 6) tk = 6;   // (D81, docs/WOBBLE.md) the follow goes by the ticks that passed, in 8.8: 18/256 of the gap a tick, snap when under 1.5 PS1 units (4 here)
            if ((cxf >> 8) != camx || (czf >> 8) != camz) { cxf = camx << 8; czf = camz << 8; }
            for (int k = 0; k < tk; k++) { int gx = (tx << 8) - cxf, gz = (tz << 8) - czf; if (abs(gx) < 4 * 256 && abs(gz) < 4 * 256) { cxf = tx << 8; czf = tz << 8; break; } cxf += (int)(((long long)gx * 18) >> 8); czf += (int)(((long long)gz * 18) >> 8); }
            camx = cxf >> 8; camz = czf >> 8; }
            yaw = live_yaw; dist = live_dist * (o_cam == 0 ? 85 : o_cam == 1 ? 100 : 125) / 100; cam_deff = dist; pitch = live_pitch;
            { int hd = dist * cosLerp(pitch) >> 12, r = (hd + (o_dd == 0 ? 2600 : o_dd == 1 ? 3800 : 6500)) >> 2; lod_ex = camx - (hd * sinLerp(yaw) >> 12); lod_ez = camz + (hd * cosLerp(yaw) >> 12); lod_r2 = on_board ? 0x3FFFFFFF : r * r; }   // (D51: riding the skate plaza, the lot is all drawn in full, so the lists are not recorded again as the camera follows the rider) (D38) the level of detail goes by the distance from the eye
            { static unsigned ts = 1, hs = 1; unsigned a = (unsigned)((on_board ? skate_sig() * 977 + 5 : 0) + (mg_ui ? mg_sig() * 983 + 3 : 0) + cur_sim * 7 + ctl * 3 + (minutes / 1440) * 13 + (isl_wood + isl_stone * 7 + isl_leaves * 13 + isl_food * 17 + isl_secrets * 23) * 31 * zone + o_pm * 977 + info_pg * 43 + life_ver * 53 + sims[cur_sim].age * 59 + (cur_sim != ctl ? minutes * 7 + funds : 0)); a = a * 31 + (unsigned)sims[cur_sim].rel;
              static unsigned tv; unsigned av = (unsigned)(minutes * 13 + funds + (o_pm ? polys_last / 64 + fps_now * 977 : 0) + mood(&sims[cur_sim]) * 5); for (int n = 0; n < 6; n++) av = av * 31 + (unsigned)sims[cur_sim].need[n];   // (D39: the values alone are redrawn on their own)
              unsigned b = (popup==9 ? pet_rev*937u+(unsigned)funds : 0u)+(unsigned)(cam_on * 3 + cam_pan * 5 + cam_free * 7 + cur_sim * 11 + popup * 17 + popup_i * 19 + action_sel * 281 + household_sel * 283 + help_page * 293 + menu_open * 23 + (menu_open ? menu_sel * 139 + menu_tab * 277 : 0) + (popup == 6 ? contact_sel * 149 + life_ver * 151 + minutes / 60 * 157 : 0) + ((popup == 2 || popup == 3) ? soc_page * 163 : 0) + (sims[ctl].act==OUT_DS_ACTION?179+sims[ctl].act_left/32*181:0) + speed * 29 + (msg_t > 0) * 31 + jobui * 37 + juke * 41 + travel_ui * 83 + craft_ui * 89 + farm_ui * 97 + (popup || farm_ui ? fm_sig() * 107 : 0) + (isl_wood + isl_stone * 7 + isl_leaves * 13 + isl_food * 17 + isl_shells * 19 + isl_secrets * 23 + isl_spear * 29) * 101 + nobj * 103 + (jobui ? minutes/60 * 47 + life_ver * 317 + job_good_shift() * 307 : 0) + (popup==4 ? (funds&65535) * 311 : 0) + juke_archive * 269 + area_context * 271 + on_board * 113 + (mg_ui ? mg_bsig() * 127 + 1 : 0) + o_song * 59 + mus_cur * 61 + nsim * 71 + dog.hun * 73 + (unsigned)(size_t)msg); b ^= service_sig()*313u; for (int q = 0; q < nsim; q++) b = b * 31 + (unsigned)(mood(&sims[q]) / 4);
              if (forced) { ts = ~a; hs = ~b; } if (mode == M_LIVE) { if (a != ts) { DBGT(1, draw_top_status(); off_show(scr_sub)); ts = a; tv = av; ui_heavy = 1; } else if (av != tv) { scr = scr_sub; status_vals(1); tv = av; } if (b != hs) { DBGT(0, draw_hud(); hud_show()); ui_heavy = 1; hs = b; } } }   // (D35: not after a menu chip has just left Live, or the Live icons stayed over Buy's 3D view)
        } else {   // BUY / BUILD: the live lot on the top screen, the catalogue or plan on the bottom (drag to place, paint, draw walls, move)
            int simulation_mode = mode;
            int catalog_frame = mode == M_BUY && pick < 0;
            LV = ed_lv;
            if (down & (KEY_B | KEY_START)) { down = editor_controls(down); held = 0; }
            if (mode == M_BUY || mode == M_BUILD) {
            int touch_mode = mode, touch_pick = pick;
            if (down & KEY_TOUCH) ui_down(tp.px, tp.py); else if (held & KEY_TOUCH) ui_hold(tp.px, tp.py);
            if (mode != touch_mode || pick != touch_pick) { down &= KEY_TOUCH; held = 0; }
            }
            if (mode == M_BUY || mode == M_BUILD) {
            if (keysUp() & KEY_TOUCH) ui_up();
            down = editor_controls(down);
            if (catalog_frame) {
                if (mode == M_BUY && pick < 0 && !drag && !(held & KEY_TOUCH) && !(keysUp() & KEY_TOUCH)) catalog_keys(down);
                down = held = 0;   // selecting a row owns this frame, including its release
            }
#ifdef DSTEST
            if (mode == M_BUY && (down & KEY_SELECT)) { memset(flr, 0, sizeof flr); memset(hwl, 0, sizeof hwl); memset(vwl, 0, sizeof vwl); nobj = 0;   // (test builds only: every item of the tab on a bare plot, two cells apart)
                for (int q = 0; q < tab_n[cat] && q < 49; q++) { int id = tab_id[cat][q]; objs[nobj].x = (u8)((q % 7) * 2); objs[nobj].y = (u8)((q / 7) * 2); objs[nobj].c = (u8)(id >> 2); objs[nobj].i = (u8)(id & 3); objs[nobj].rot = 0; nobj++; } occ_ok = 0; ui_ver++; }
#endif
            if (mode == M_BUY && pick >= 0) {
                if (down & KEY_LEFT) pcx = pcx > 0 ? pcx - 1 : 0; if (down & KEY_RIGHT) pcx = pcx < GN - 1 ? pcx + 1 : GN - 1;
                if (down & KEY_UP) pcy = pcy > 0 ? pcy - 1 : 0; if (down & KEY_DOWN) pcy = pcy < GN - 1 ? pcy + 1 : GN - 1;
                if (down & KEY_R) { prot = (prot + 1) & 3; down &= ~KEY_R; }
                if (down & KEY_A) place_here();
                if (down & KEY_B) pick = -1;
            } else if (mode == M_BUILD) {
                if (down & KEY_LEFT) pcx = pcx > 0 ? pcx - 1 : 0; if (down & KEY_RIGHT) pcx = pcx < GN - 1 ? pcx + 1 : GN - 1;
                if (down & KEY_UP) pcy = pcy > 0 ? pcy - 1 : 0; if (down & KEY_DOWN) pcy = pcy < GN - 1 ? pcy + 1 : GN - 1;

            }
            if (mode == M_BUY && pick < 0) down = held = 0;
            if (held & KEY_X) { if (bb_dist > 4500) bb_dist -= 120; } if (held & KEY_Y) { if (bb_dist < 24000) bb_dist += 120; }
            if (down & KEY_L) bb_yaw -= 4096; if (down & KEY_R) bb_yaw += 4096;
            if (held & KEY_TOUCH) { int px = tp.px, py = tp.py; for (int k = 0; k < 7; k++) { int cx = 164 + (k < 4 ? k * 22 : (k - 4) * 29), cy = k < 4 ? 164 : 178; if (hit(cx, cy, k < 4 ? 20 : 27, 12, px, py)) {
                if (k == 0) bb_yaw -= 90; else if (k == 1) bb_yaw += 90; else if (k == 2) { if (bb_pitch < 7200) bb_pitch += 50; } else if (k == 3) { if (bb_pitch > 2000) bb_pitch -= 50; }
                else if (k == 4) { if (bb_dist > 4500) bb_dist -= 120; } else if (k == 5) { if (bb_dist < 24000) bb_dist += 120; } else { bb_yaw = 3000; bb_pitch = 3900; bb_dist = 12500; } } } }
            simulation_advance(steps, simulation_mode, 1);
            if (mode != M_MAP) {
                sig = (unsigned)(mode * 7 + cat * 13 + pick * 17 + bpage * 19 + pcx * 31 + pcy * 37 + prot * 41 + tool * 43 + pal * 47 + funds * 59 + nobj * 61 + (msg_t > 0) * 71 + forced + ui_ver * 79 + drag * 83 + (unsigned)(size_t)msg);
                if (sig != lastsig) { DBGT(2, scr = offbuf; draw_ui(); off_show(scr_sub)); lastsig = sig; } }
            yaw = bb_yaw; pitch = bb_pitch; dist = bb_dist * (o_cam == 0 ? 85 : o_cam == 1 ? 100 : 125) / 100;
            }
        }
        if (down & KEY_TOUCH) sfx(0);
        snd_tick();
        { static int lm = -9; if (mus_cur != lm) { lm = mus_cur; if (mode == M_LIVE && mus_cur >= 0) { static char nb[48]; sprintf(nb, "Now playing: %.22s", mus_name(mus_cur)); say(nb); } } }
        PROF(1);
#ifdef DSTEST
        dbg_pt[1] = prof_now();
#endif
        { static int lm = -1; if ((mode == M_TITLE || mode == M_CAS) != lm) { lm = mode == M_TITLE || mode == M_CAS; o_dirty = 1; } }
        if(o_dirty){gf_stop();apply_opts();} // do not change global GPU settings beneath a queued frame
        else if ((o_sky == 4 || o_rt) && sky_minute != minutes) {
            // Keep the queued frame's lights intact. Do not reapply options
            // (including game speed, sound and fog tables) as time advances.
            DsSky before = ds_sky(sky_minute, o_sky, o_rt), now = ds_sky(minutes, o_sky, o_rt);
            if (before.from != now.from || before.to != now.to || before.weight != now.weight) {
                gf_stop(); sky_colors(sky_on);
            } else sky_minute = minutes;
        }
        if (sky_on) sky_update(pitch);
        // (D39) the 3D: a steady 30 frames a second (or up to 60, Options > System > Frame rate); the passes in between do the game and the 2D screens, so the touch screen answers at 60
        static u32 next3d; int fight_on = mode == M_LIVE && mg_ui == 6, is_lot = (mode == M_LIVE || mode == M_BUY || mode == M_BUILD) && !fight_on;
        if(!is_lot&&gf_on)gf_stop();
        { static int aa = 1; int want = !fight_on; if (want != aa) { gf_stop();aa = want; if (want) glEnable(GL_ANTIALIAS); else glDisable(GL_ANTIALIAS); } }   // (D59: BORTUA FIGHTER's ring has no edge blending: it showed the sky along the mat's seams)
        if (is_lot) {   // (D39) the lot: a new frame is written whenever the last one has been taken; the vblank interrupt sends it on the beat
            gf_on = 1;
            { int want = mode == M_LIVE ? slv[ctl] * WHF+(ds_relief_active()?ds_walk_grade(sims[ctl].x,sims[ctl].y):0) : (mode == M_BUY || mode == M_BUILD) ? ed_lv * WHF : 0; cam_y += (want - cam_y) / 6; if (want - cam_y > -8 && want - cam_y < 8) cam_y = want; }   // (D36) the camera rises to the storey
            if (gf_ready < 0 && !ui_heavy) {
                static u32 st_sig = 1, w_sig = 1; static int st_n, st_polys, st_k, w_n, w_polys, w_k; static u8 st_mode = 255, f_st[2], f_w[2];
                int b = gf_fly == 0 ? 1 : 0; GFrm *f = &gfr[b]; f->ns=f->bad=0; gf_serial++;
                polys = 0; lit_on = o_lit;
                bld_scan(); cutaway_building_id = o_roof == 1 ? 0 : camera_building();
                gx_base = POLY_ALPHA(31) | POLY_CULL_FRONT | POLY_ID(1) | POLY_FOG | (lit_on ? (POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1) : 0);
                gx_begin(gx_dlb[b], GXD_MAX); gf_rec = f; gf_ss = 0;
                gx_cam(dist, pitch, yaw, mode == M_LIVE ? camx : 0, cam_y, mode == M_LIVE ? camz : 0);
                dpass = 2; draw_build(yaw); int pd = polys; gf_cut(); gf_rec = 0; u32 *db = gxb; int dn = gxn, dh = gxh, dk = gxk; PROF(2);
                static u32 b_sig = 1; static int b_n, b_polys, b_k; static u8 f_b[2];
                // All pieces must describe the same snapshot. Rebuild every
                // invalid piece, not just one per frame (old origin flicker).
                { u32 bg=still_sig(yaw,0)^(u32)mode; if(render_piece_dirty(b_sig,bg,b_n,0)){int k=b_k^1; if (gf_busy && f_b[gf_fly] == k) while (gf_busy) {}   // (D41) the build and the things are recorded apart: turning the camera changes one or the other, rarely both
                    polys = pd; gx_begin(gx_blb[k], GXB_MAX);gx_fmt(gx_base);gx_c1(0x2A,0);gx_txp=-1; dpass = 1; draw_build(yaw); b_n = gx_end(); DC_FlushRange(gx_blb[k], (u32)b_n * 4); b_polys = polys - pd; b_sig = bg; b_k = k; st_rec++; } }
                /* Build a cached list against the TOP of its budget bucket.
                 * Animation changes within that bucket then remain safe on
                 * cache hits. Geometry growth must also invalidate items,
                 * whose old signature only tracked their looks/positions. */
                int item_base = (pd + b_polys + 127) & ~127;
                u32 sg = still_sig(yaw, 1) ^ (u32)mode ^ ((u32)(item_base / 128) * 2654435761u);
                int item_over = pd + b_polys + st_polys > DS_RENDER_FRAME_TRI_LIMIT - DS_RENDER_WORLD_RESERVE;
                if(render_piece_dirty(st_sig,sg,st_n,item_over)||st_mode!=mode){int k=st_k^1; if (gf_busy && f_st[gf_fly] == k) while (gf_busy) {}
                    polys = item_base; gx_begin(gx_slb[k], GXS_MAX);gx_fmt(gx_base);gx_c1(0x2A,0);gx_txp=-1; dpass = 4; draw_build(yaw); st_n = gx_end(); DC_FlushRange(gx_slb[k], (u32)st_n * 4); st_polys = polys - item_base; st_sig = sg; st_mode = (u8)mode; st_k = k; st_rec++; }
                { /* World LOD uses the COMBINED frame budget, not a
                   * fresh zero in each cached display list. */
                  int base_tris = pd + b_polys + st_polys;
                  int world_base = (base_tris + 255) & ~255;
                  u32 wg = world_sig() ^ ((u32)(world_base / 256) * 2654435761u);
                  int world_over = base_tris + w_polys > DS_RENDER_FRAME_TRI_LIMIT;
                  if(render_piece_dirty(w_sig,wg,w_n,world_over)){
                      int k = w_k ^ 1; if (gf_busy && f_w[gf_fly] == k) while (gf_busy) {}
                      polys = world_base; gx_begin(gx_wlb[k], GXW_MAX);gx_fmt(gx_base);gx_c1(0x2A,0);gx_txp=-1; dpass = 3;
                      draw_build(yaw); w_n = gx_end();
                      DC_FlushRange(gx_wlb[k], (u32)w_n * 4);
                      w_polys = polys - world_base; w_sig = wg; w_k = k; st_rec++;
                  }
                }
                PROF(3); dpass = 0;
                gxb = db; gxn = dn; gxh = dh; gxk = dk; gf_rec = f; gf_ss = gxn;
                gf_add(gx_blb[b_k], b_n); f_b[b] = (u8)b_k; gf_add(gx_slb[st_k], st_n); f_st[b] = (u8)st_k; gf_add(gx_wlb[w_k], w_n); f_w[b] = (u8)w_k; st_polys += 0;
                gx_c1(0x50, 0); gf_cut(); gf_rec = 0; DC_FlushRange(gx_dlb[b], (u32)gxn * 4); gx_end();
                polys=pd+b_polys+st_polys+w_polys;
                // An incomplete FIFO chain must never reach the geometry engine.
                if(!f->bad){polys_last=polys;bub_calc(b);__asm__ volatile("" ::: "memory");gf_ready=b;}
                PROF(4); }
        } else if ((int)(vbl_n - next3d) >= 0) {   // the title, Create-a-Sim and the Map: straight to the GPU, as before
        bub_hide();   // (D85: no sprite is left over from Live, a fight or a game)
        gf_stop(); u32 v3 = vbl_n; GFX_TEX_FORMAT = 0; imm_txp = -1;   // (D43: no texture left set by a list)
        polys = 0;
        glMatrixMode(GL_PROJECTION); glLoadIdentity(); if (fight_on) gluPerspectivef32(degreesToAngle(55), 256 * 4096 / 192, 450, 4096 * 4); else gluPerspectivef32(degreesToAngle(40), 256 * 4096 / 192, 4096 * 3 / 4, 4096 * 12);
        glMatrixMode(GL_POSITION); glLoadIdentity();
        if (fight_on) { int fd, fp, fy, fx, fyy, fz; fight_cam(&fd, &fp, &fy, &fx, &fyy, &fz); glTranslatef32(0, 0, -fd); glRotateXi(fp); glRotateYi(fy); glTranslatef32(-fx, -fyy, -fz); }
        else { glTranslatef32(0, 0, -dist); glRotateXi(pitch); glRotateYi(yaw); }
        if (mode == M_CAS) glTranslatef32(0, -cas_cy, 0);
        lit_on = o_lit && mode != M_TITLE && mode != M_MAP;
        gx_base = POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | (lit_on ? (POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1) : 0);
        glPolyFmt(gx_base);
        if (lit_on) { glMaterialf(GL_SPECULAR, RGB15(0, 0, 0)); glMaterialf(GL_EMISSION, RGB15(0, 0, 0));
            glLight(0, sky_key_light, floattov10(0.45f), floattov10(-0.55f), floattov10(-0.70f)); glLight(1, sky_fill_light, floattov10(-0.7f), floattov10(0.1f), floattov10(0.7f)); }
        glBegin(GL_QUADS);
        tx_want = -1; far_lod = 0;   // (D55: no pattern may be left over from the Map's lot: it came through as a big checker on the Create-a-Sim head)
#ifdef HAIRCYC
        if (mode == M_CAS) { sims[0].hair = (u8)((vbl_n / HAIRCYC) % NHAIRD); sims[0].hcol = 1; sims[0].skin = 0; sims[0].cc[1] = 0; sims[0].cc[0] = 0; }   // (test builds: -DHAIRCYC=n steps through every hair style, n frames each)
#endif
#ifdef DSTEST
        if (mode == M_CAS && (down & KEY_SELECT)) test_ex = test_ex % EX_N + 1;
        if (mode == M_CAS && (held & KEY_START)) {   // (test builds: hold START in Create-a-Sim to see Live's own sim model large; SELECT steps the moods)
            Sim *s0 = &sims[0]; s0->x = s0->tx = s0->wx = (GN - 1) * 8; s0->y = s0->ty = s0->wy = (GN - 1) * 8; fq4[0] = 0; s0->act = -1;
            glTranslatef32(0, 650, 0); glScalef32(4 * 4096, 4 * 4096, 4 * 4096); glTranslatef32(0, -713, 0); sim3d(0, 0); }
        else
#endif
        if (mode == M_CAS) draw_head(yaw);
        else if (fight_on) fight_3d();
        else if (mode == M_MAP) {
            static DsPreviewKey old;
            static BInfo b; static LotPlan pl;
            DsPreviewKey key={sel_x,sel_y,bm_gen,bm_edit_stamp,1,bm_seed()};
            if(!ds_preview_key_equal(old,key)){
                bm_block(sel_x,sel_y,&b);
                if(bm_gen>=7)bm_lot_plan(sel_x,sel_y,&b,&pl);
                old=key;
            }
            r7_bx=sel_x;r7_by=sel_y;draw_lot(&b,yaw,bm_gen>=7?&pl:0);r7_bx=-1;
        }
        glEnd();
        polys_last = polys; gf_shown++;
        glFlush(0);
        next3d = v3 + (o_fps30 ? 1 : 2);   // (o_fps30 is "Up to 60" since D39)
        }
        { static u32 v0; static int n0, ui0; if (vbl_n - v0 >= 60) { int dv = (int)(vbl_n - v0); fps_now = (gf_shown - n0) * 60 / dv; ui_fps = (ui_n - ui0) * 60 / dv; v0 = vbl_n; n0 = gf_shown; ui0 = ui_n;   // (D36) the frame rate (D39: 3D frames shown a second; ui_fps: passes of this loop)
#ifdef DSTEST
            for (int k = 0; k < 12; k++) { prof_ms[k] = (int)(prof_t[k] / 33514); prof_t[k] = 0; }
#endif
            if (o_pm && mode != M_LIVE && mode != M_TITLE && mode != M_CAS) { u16 *keep = scr; scr = hud; char t[32]; rect(0, 182, 92, 10, C15(2, 2, 4)); sprintf(t, "%d fps %d quads", fps_now, polys_last / 2); text_box(0, 182, 92, 10, FS_SMALL, TXT, AL_C, t); scr = keep; } } }
#ifdef DSTEST
        if (ui_cur) { int l = (int)(vbl_n - ui_cur); ui_lat_sum += l; ui_lat_n++; if (l > ui_lat_max) ui_lat_max = l; ui_cur = 0; }
#endif
#ifdef DSTEST
        dbg_pt[2] = prof_now();
#endif
        ui_n++; gframes = frames; swiWaitForVBlank(); frames += steps;
    }
    return 0;
}
