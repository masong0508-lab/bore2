// ui: see ui.h
#include "ui.h"
#include "life_feed.h"
#include "gfx.h"
#include "atlas.h"
#include "font.h"

// ---- the icons: 12 x 12, '#' ink, '+' a softer shade, '.' clear. Drawn white and tinted when shown ----
static const char *const icons[IC_N][12] = {
    { "............", "...#........", "...##.......", "...###......", "...####.....", "...#####....", "...######...", "...#####....", "...####.....", "...###......", "...##.......", "...#........" },   // play
    { "....####....", "....#++#....", "....#++#....", "....#++#....", "#####++#####", ".####++####.", "..###++###..", "...######...", "....####....", ".....##.....", "............", "............" },   // the marker: a down arrow (no plumbobs, ever: DESIGN.md)
    { "............", "##.....#....", "####.####...", "#..###..#...", "#+..#+..##..", "#+..#+..##..", "#+..#+..##..", "#+..#+..##..", "####.####...", ".##.#.##....", "....#.......", "............" },   // book
    { "............", "............", "...######...", "..#..#...#..", ".#...#....#.", "############", "############", "#..####..###", ".##....##...", ".##....##...", "............", "............" },   // car
    { "....####....", "...######...", "..###..###..", "..##....##..", "..##....##..", "..###..###..", "...######...", "....####....", ".....##.....", ".....##.....", "....#..#....", "...######..." },   // pin
    { "..##....##..", ".####..####.", ".####..####.", "..##....##..", "............", ".####..####.", "######.#####", "######.#####", "######.#####", "............", "............", "............" },   // people
    { ".....##.....", ".....##.....", "....####....", "############", ".##########.", "..########..", "...######...", "..###..###..", "..##....##..", ".##......##.", "............", "............" },   // star
    { "..##........", ".####.......", ".####....#..", "..##....###.", ".........#..", ".####.......", "######......", "######......", "######......", "............", "............", "............" },   // add a person
    { "...####.....", "..######....", ".###+####...", ".##+#####...", ".########...", "..######....", "...####.....", "....##......", ".....#......", "....#.......", ".....#......", "....#......." },   // balloon
    { ".#######....", ".########...", ".#######....", "....##......", "....##......", "....##......", "....##......", "....##......", "....##......", "....##......", "............", "............" },   // hammer
    { "......####..", "......#..#..", "......#..##.", "......#.....", "......#.....", "......#.....", "...####.....", "..#####.....", "..####......", "............", "............", "............" },   // note
    { "....#..#....", "..#.####.#..", "...######...", ".####..####.", "..##....##..", ".##......##.", ".##......##.", "..##....##..", ".####..####.", "...######...", "..#.####.#..", "....#..#...." },   // gear
    { "...######...", "..##....##..", "........##..", ".......##...", ".....##.....", ".....##.....", "............", ".....##.....", ".....##.....", "............", "............", "............" },   // ?
    { ".##.....##..", ".###...###..", "..###.###...", "...#####....", ".....#......", ".....#......", ".....#......", ".#########..", "..#######...", "............", "............", "............" },   // sprout
    { "..########..", "..#++++++#..", "..#++++++#..", "..#++++++#..", "..#+++++##..", "..#++++++#..", "..#++++++#..", "..#++++++#..", "..########..", "............", "............", "............" },   // door
    { "............", "....####....", "..##....##..", ".#...##...#.", "#...####...#", "#...####...#", ".#...##...#.", "..##....##..", "....####....", "............", "............", "............" },   // eye
    { "....####....", "..########..", ".####+#####.", ".###+######.", "..########..", "....####....", ".....##.....", ".....##.....", "....####....", "............", "............", "............" },   // tree
    { ".#...#...#..", "..#..#..#...", "....###.....", "#..#####..#.", ".#########..", "#..#####..#.", "....###.....", "..#..#..#...", ".#...#...#..", "............", "............", "............" },   // sun
    { "......###...", ".....###....", "....###.....", "...#######..", ".....###....", "....###.....", "...###......", "..##........", "............", "............", "............", "............" },   // bolt
    { "...###......", ".##########.", "##########.#", "###....###.#", "##..##..####", "##..##..####", "###....#####", "############", "............", "............", "............", "............" },   // camera
    { ".#.#.#..##..", ".#.#.#.###..", ".#####.###..", "..###..###..", "...#...###..", "...#....#...", "...#....#...", "...#....#...", "...#....#...", "............", "............", "............" },   // food
    { ".....#......", "....###.....", "....###.....", "...#####....", "..##+####...", "..#+#####...", "..#######...", "...#####....", "....###.....", "............", "............", "............" },   // drop
    { ".######.....", ".....##.....", "....##......", "...##.......", "..##..####..", ".######..#..", "........#...", ".......####.", "............", "............", "............", "............" },   // zz
    { "....##......", "...#..#.....", "...#..#..##.", "....##..#..#", ".##......##.", "#..#........", "#..#...##...", ".##...#..#..", ".......##...", "............", "............", "............" },   // bubbles
    { "............", "..########..", "..########..", "#.########.#", "############", "############", "#..........#", "##........##", "............", "............", "............", "............" },   // sofa
    { "...######...", "..#......#..", ".#..#..#..#.", ".#........#.", ".#.#....#.#.", ".#..####..#.", "..#......#..", "...######...", "............", "............", "............", "............" },   // smile
    { ".##########.", "############", "##.#.#.#..##", "############", ".##########.", "..##........", ".##.........", "............", "............", "............", "............", "............" },   // chat
    { ".....##.....", "....####....", "...######...", "..########..", ".##########.", "..########..", "..##.##.##..", "..##.##.##..", "..##....##..", "..##....##..", "............", "............" },   // house
    { "............", "..###..###..", "..###..###..", "..###..###..", "..###..###..", "..###..###..", "..###..###..", "..###..###..", "..###..###..", "............", "............", "............" },   // pause
    { "............", "#.....#.....", "##....##....", "###...###...", "####..####..", "#####.#####.", "####..####..", "###...###...", "##....##....", "#.....#.....", "............", "............" },   // fast
    { "....####....", "...#....#...", "..#..##..#..", "..#.#.....#.", "...#.##....", "....##.#...", "..#.....#..", "..#..##..#..", "...#....#...", "....####....", "............", "............" },   // money (S)
    { "............", "............", "..........##", ".........###", "........###.", "##.....###..", "###...###...", ".###.###....", "..#####.....", "...###......", "....#.......", "............" },   // tick
    { "....####....", "...##..##...", "..##....##..", "..##....##..", ".##########.", ".##########.", ".####..####.", ".####..####.", ".####..####.", ".##########.", ".##########.", "............" },   // lock
    { "............", ".###....###.", "#####..#####", "############", "############", "############", ".##########.", "..########..", "...######...", "....####....", ".....##.....", "............" },   // heart
    { "............", "....####....", "...#....#...", "############", "############", "############", "#####..#####", "############", "############", "############", "............", "............" },   // briefcase
    { "............", "#####.######", "#####.######", "............", "##.#####.###", "##.#####.###", "............", "#####.######", "#####.######", "............", "##.#####.###", "##.#####.###" },   // bricks
    { "#####.#####.", "#####.#####.", "#####.#####.", "#####.#####.", "#####.#####.", "............", "#####.#####.", "#####.#####.", "#####.#####.", "#####.#####.", "#####.#####.", "............" },   // floor tiles
    { "#########...", "##########..", "#########.#.", "..........#.", "......#####.", "......#.....", "......#.....", ".....###....", ".....###....", ".....###....", ".....###....", "............" },   // paint roller
    { ".##########.", "############", "##..####..##", "##..####..##", "############", "#####..#####", "#####..#####", "############", "##..####..##", "##..####..##", "############", ".##########." },   // dice
    { "...##..##...", ".####..####.", "############", "############", "###.####.###", "...######...", "...######...", "...######...", "...######...", "...######...", "...######...", "............" },   // shirt
    { "............", "............", "..##....##..", "..###..###..", "...######...", "....####....", "....####....", "...######...", "..###..###..", "..##....##..", "............", "............" },   // the pad's cross
    { "............", "............", "....####....", "...##..##...", "..##....##..", "..#......#..", "..#......#..", "..##....##..", "...##..##...", "....####....", "............", "............" },   // circle
    { "............", ".....##.....", "....####....", "....#..#....", "...##..##...", "...#....#...", "..##....##..", "..#......#..", ".##########.", ".##########.", "............", "............" },   // triangle
    { "............", "............", "..########..", "..########..", "..##....##..", "..##....##..", "..##....##..", "..##....##..", "..########..", "..########..", "............", "............" },   // square
    { ".....##.....", "....####....", ".....##.....", "....####....", "...######...", "...#++++#...", "...######...", "...#++++#...", "...######...", "...#++++#...", "...######...", "............" },   // a baby's bottle
    { "...+..+..+..", "...#..#..#..", "...#..#..#..", ".##########.", ".#+#+#+#+##.", ".##########.", ".##########.", ".#++++++++#.", ".##########.", "############", "............", "............" },   // a birthday cake
    { "............", "############", "##........##", "#.+......+.#", "#..........#", "#..........#", "#..........#", "#.+......+.#", "##........##", "####....####", "............", "............" },   // a room (walls round, a door gap)
    { "............", "............", "...#######..", "..#+++####..", ".#+###+####.", ".#+#+#+####.", ".#+###+####.", "..#+++####..", "...#######..", "............", "............", "............" },   // a log (its rings at the end)
    { "............", "............", "....####....", "...#++###...", "..#++#####..", "..#+######..", ".##########.", "############", "............", "............", "............", "............" },   // a stone
};
static TexRef ic_tex, disc_tex; static int ui_ok;
void ui_init(void) {
    if (ui_ok) return;
    u16 *px = atlas_scratch();                                    // (the scratch is free between uploads)
    memset(px, 0, 120 * 60 * 2);
    for (int k = 0; k < IC_N; k++) {
        int ox = (k % 10) * 12, oy = (k / 10) * 12;
        for (int y = 0; y < 12; y++) { const char *row = icons[k][y];
            for (int x = 0; x < 12 && row[x]; x++) {
                u16 c = row[x] == '#' ? RGB(31, 31, 31) : row[x] == '+' ? RGB(22, 23, 25) : 0;
                px[(oy + y) * 120 + ox + x] = c;
            } }
    }
    ic_tex = atlas_alloc_page(2, 120, 60); atlas_upload(&ic_tex, px);
    u16 *dp = atlas_scratch();
    for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {   // a disc with a little shading toward its foot
        int dx = x * 2 - 15, dy = y * 2 - 15, d2 = dx * dx + dy * dy;
        dp[y * 16 + x] = d2 <= 15 * 15 + 8 ? (u16)(y > 11 ? RGB(28, 28, 29) : RGB(31, 31, 31)) : 0;
    }
    disc_tex = atlas_alloc_page(2, 16, 16); atlas_upload(&disc_tex, dp);
    ui_ok = 1;
}

static inline int cr(u32 c) { return c & 255; }
static inline int cg(u32 c) { return (c >> 8) & 255; }
static inline int cb(u32 c) { return (c >> 16) & 255; }
static u32 mix(u32 a, u32 b, int t, int n) {   // a .. b at t of n
    if (n <= 0) return a;
    if (a == b || t == 0) return a & 0xffffff;   // (a card's edge and its shadow are one colour top to bottom: no divisions for them)
    if (t == n) return b & 0xffffff;
    return UI_RGB(cr(a) + (cr(b) - cr(a)) * t / n, cg(a) + (cg(b) - cg(a)) * t / n, cb(a) + (cb(b) - cb(a)) * t / n);
}
// the sizes: 1 the body type, 2 the heading type, 3 the big type, 4 the number type (money, the clock), 5 the fun title type (font.h)
static inline int ustyle(int size) { return size <= 1 ? font_style_of(1) : size == 2 ? (font_look == LOOK_READABLE ? FS_HEAD : FS_HEAD) : size == 3 ? FS_BIG : size == 4 ? FS_NUM : FS_FUN; }
int  ui_tw(int size, const char *s) { return gfx_text_ws(ustyle(size), s); }
int  ui_cap(int size) { return font_cap(ustyle(size)); }       // the capitals' height: the text's y is their top, its baseline is ui_cap below it
// ---- where text may go: the light panels drawn this frame (cards, windows, pale boxes). Dark ink only reads on one of them, so
// dark text that lands on the bare scene gets a pale pill of its own behind it, and text that runs out of its panel is noted
// (test builds: UI_LINT keeps a list, so the layouts can be fixed) ----
extern int gfx_frame_no;
static struct { s16 x, y, w, h; } pan[64]; static int npan, pan_frame = -1;
static void pan_add(int x, int y, int w, int h) {
    if (pan_frame != gfx_frame_no) { npan = 0; pan_frame = gfx_frame_no; }
    if (npan < 64) { pan[npan].x = (s16)x; pan[npan].y = (s16)y; pan[npan].w = (s16)w; pan[npan].h = (s16)h; npan++; }
}
static int lum(u32 c) { return (cr(c) * 3 + cg(c) * 6 + cb(c)) / 10; }
#ifdef UI_LINT
char ui_lint[24][28]; int ui_lint_kind[24], ui_lint_n;   // (test builds) text that left its panel: 1 on the bare scene, 2 past a panel's edge, 3 cut short by a wrap
void ui_lint_note(int kind, const char *s) {
    for (int i = 0; i < ui_lint_n; i++) if (!strncmp(ui_lint[i], s, 27)) return;
    if (ui_lint_n < 24) { strncpy(ui_lint[ui_lint_n], s, 27); ui_lint[ui_lint_n][27] = 0; ui_lint_kind[ui_lint_n++] = kind; }
}
#else
#define ui_lint_note(k, s) ((void)0)
#endif
static void text_place(int x, int y, int size, const char *s, u32 c) {
    if (lum(c) < 120 && size <= 1) {   // dark ink: on a panel, or given one
        int w = ui_tw(size, s), h = 8, in = 0, start = 0, best = -1, ba = 1 << 30;
        if (pan_frame == gfx_frame_no) for (int i = 0; i < npan; i++) {   // the smallest panel the text starts in: it should end in it too
            int px = pan[i].x, py = pan[i].y;
            if (x >= px - 1 && y >= py - 1 && x < px + pan[i].w && y < py + pan[i].h) { start = 1; int ar = pan[i].w * pan[i].h; if (ar < ba) { ba = ar; best = i; } }
        }
        if (best >= 0) { int px = pan[best].x, py = pan[best].y; in = x + w <= px + pan[best].w + 1 && y + h <= py + pan[best].h + 2;
            if (!in) for (int i = 0; i < npan; i++) if (x >= pan[i].x - 1 && y >= pan[i].y - 1 && x + w <= pan[i].x + pan[i].w + 1 && y + h <= pan[i].y + pan[i].h + 2) { ui_lint_note(2, s); in = 1; break; } }
        if (!in) {
            ui_lint_note(start ? 2 : 1, s);
            if (!start) { ui_round(x - 4, y - 2, w + 8, 12, 4, UI_CARD, UI_CARD2, 0); }   // (the bare scene: a pill to read it on)
        }
    }
    gfx_text_raw_s(ustyle(size), x, y, s, cr(c), cg(c), cb(c));
}
void ui_text(int x, int y, int size, const char *s, u32 c) { text_place(x, y, size, s, c); }
void ui_textfit(int x, int y, int w, const char *s, u32 c) {   // one line in at most w pixels: too long, it ends with ...
    char sb[160]; s = font_shaped(s, sb, sizeof sb);
    if (ui_tw(1, s) <= w) { text_place(x, y, 1, s, c); return; }
    ui_lint_note(2, s);
    char b[64]; int n = (int)strlen(s); if (n > 60) n = 60;
    do { n--; while (n > 0 && s[n - 1] == ' ') n--; memcpy(b, s, n); strcpy(b + n, "..."); } while (n > 0 && ui_tw(1, b) > w);
    text_place(x, y, 1, b, c);
}
void ui_textc(int cx, int y, int size, const char *s, u32 c) { text_place(cx - gfx_text_wi(ustyle(size), s) / 2, y, size, s, c); }
// the centring helpers: the text is measured, then placed. flags: TX_LEFT / TX_CENTER / TX_RIGHT with TX_TOP / TX_MID / TX_BOTTOM (gfx.h)
void ui_text_box(int x, int y, int w, int h, int flags, int size, const char *s, u32 c) {
    int st = ustyle(size), iw = gfx_text_wi(st, s), cap = font_cap(st);
    int tx = (flags & 3) == TX_CENTER ? x + (w - iw) / 2 : (flags & 3) == TX_RIGHT ? x + w - iw : x; if (iw > w) tx = x;
    int ty = (flags & 12) == TX_MID ? y + (h - cap) / 2 : (flags & 12) == TX_BOTTOM ? y + h - cap : y;
    text_place(tx, ty, size, s, c);
}
void ui_text_base(int x, int base, int size, const char *s, u32 c) { text_place(x, base - ui_cap(size), size, s, c); }   // y is the baseline: two sizes on one line sit on the same line this way
void ui_textr(int rx, int y, int size, const char *s, u32 c) { text_place(rx - gfx_text_wi(ustyle(size), s), y, size, s, c); }   // right edge at rx
void ui_fit_box(int x, int y, int w, int h, int flags, const char *s, u32 c) {   // the body type measured and placed in a box; too long for the box, it ends with ...
    char sb[160], b[64]; s = font_shaped(s, sb, sizeof sb);
    if (ui_tw(1, s) > w) { ui_lint_note(2, s); int n = (int)strlen(s); if (n > 60) n = 60;
        do { n--; while (n > 0 && s[n - 1] == ' ') n--; memcpy(b, s, n); strcpy(b + n, "..."); } while (n > 0 && ui_tw(1, b) > w); s = b; }
    ui_text_box(x, y, w, h, flags, 1, s, c);
}
void ui_row_lr(int x, int y, int w, int h, const char *s, u32 cl, u32 cr_) {   // "NAME  $PRICE": split at the double space, the name left and the figure right, each measured and centred in the line
    const char *g = strstr(s, "  "); char l[48]; if (!g) { ui_fit_box(x, y, w, h, TX_LEFT | TX_MID, s, cl); return; }
    int n = (int)(g - s); if (n > 47) n = 47; memcpy(l, s, n); l[n] = 0; while (*g == ' ') g++;
    int rw = ui_tw(1, g); ui_text_box(x + w - rw, y, rw, h, TX_RIGHT | TX_MID, 1, g, cr_); ui_fit_box(x, y, w - rw - 6, h, TX_LEFT | TX_MID, l, cl);
}
void ui_toast(int y, const char *msg) {   // a news line: a pale pill, measured, centred on the screen (UI_FLOW: one place for every screen)
    int w = MIN(ui_tw(1, msg) + 20, 296); ui_round(160 - w / 2, y, w, 16, 6, UI_WHITE, UI_PANEL, 0); ui_text_box(160 - w / 2, y, w, 16, TX_CENTER | TX_MID, 1, msg, UI_INK);
}
int ui_badge_r(int rx, int y, const char *s, u32 bg, u32 ink) { int w = gfx_text_wi(ustyle(1), s) + 10; ui_badge(rx - w, y, s, bg, ink); return w; }   // a badge whose right edge is at rx
void ui_item(int x, int y, int w, int h, int sel) { ui_round(x, y, w, h, 5, sel ? UI_HILITE : UI_WHITE, sel ? UI_HILITE : UI_PANEL, 0); if (sel) gfx_rect(x, y + 3, 2, h - 6, cr(UI_BLUE), cg(UI_BLUE), cb(UI_BLUE), 0); }   // a list line's backing; the chosen one lit with its blue edge (as OPTIONS)

static const u8 rin4[4] = { 2, 1, 0, 0 }, rin6[6] = { 4, 2, 1, 1, 0, 0 };
void ui_round(int x, int y, int w, int h, int r, u32 top, u32 bot, int semi) {
    const u8 *in = r >= 6 ? rin6 : rin4; int rr = r >= 6 ? 6 : r >= 4 ? 4 : 0;
    if (!semi && w >= 12 && h >= 10 && lum(top) >= 170 && lum(bot) >= 150) pan_add(x, y, w, h);   // (a pale box: dark text may sit on it)
    if (!rr || h < 2 * rr + 1 || w < 2 * rr + 1) { gfx_grad(x, y, w, h, top, top, bot, bot, semi); return; }
    for (int i = 0; i < rr; i++) {
        if (!in[i] && i + 1 < rr && !in[i + 1]) {   // the rest of the corner rows are full width: one box down to the gradient
            u32 c0 = mix(top, bot, i, h);
            gfx_grad(x, y + i, w, h - 2 * i, c0, c0, mix(top, bot, h - i, h), mix(top, bot, h - i, h), semi);
            break;
        }
        u32 ct = mix(top, bot, i, h), cbm = mix(top, bot, h - 1 - i, h);
        gfx_rect(x + in[i], y + i, w - 2 * in[i], 1, cr(ct), cg(ct), cb(ct), semi);
        gfx_rect(x + in[i], y + h - 1 - i, w - 2 * in[i], 1, cr(cbm), cg(cbm), cb(cbm), semi);
        if (i == rr - 1) { u32 c0 = mix(top, bot, rr, h), c1 = mix(top, bot, h - rr, h); gfx_grad(x, y + rr, w, h - 2 * rr, c0, c0, c1, c1, semi); }
    }
}
#ifdef SAFE_LINT
int safe_off;   // (a card's drop shadow may reach 2 pixels past the card: the lint does not count it)
#define SAFE_OFF(v) (safe_off = (v))
#else
#define SAFE_OFF(v)
#endif
int ui_still;   // 1 while a menu repaints over its kept backdrop: the shadows and the dimming were painted in already (they would pile up)
void ui_shadow(int x, int y, int w, int h, int r) {
    if (ui_still) return;
    SAFE_OFF(1);
    gfx_ui_blend(2);                                              // subtract: the scene darkens under it
    ui_round(x + 2, y + 3, w, h, r, UI_RGB(46, 46, 52), UI_RGB(46, 46, 52), 1);
    ui_round(x + 1, y + 1, w, h, r, UI_RGB(30, 30, 34), UI_RGB(30, 30, 34), 1);
    gfx_ui_blend(1);
    SAFE_OFF(0);
}
void ui_card(int x, int y, int w, int h) {
    ui_shadow(x, y, w, h, 6);
    ui_round(x, y, w, h, 6, UI_LINE, UI_LINE, 0);                 // the edge
    ui_round(x + 1, y + 1, w - 2, h - 2, 6, UI_CARD, UI_CARD2, 0);
}
// a white texel times the colour / 128: so the colour is halved going in, and white comes out as the colour itself
static inline int t8(int v) { return v >> 1; }
void ui_icon_s(int x, int y, int icon, int size, u32 c) {
    if (!ui_ok) ui_init();
    if (icon < 0 || icon >= IC_N) return;
    int u = ic_tex.u + (icon % 10) * 12, v = ic_tex.v + (icon / 10) * 12;
    gfx_sprite_c(x, y, size, size, ic_tex.tpage, u, v, 12, 12, t8(cr(c)) + 1, t8(cg(c)) + 1, t8(cb(c)) + 1);
}
void ui_icon(int x, int y, int icon, u32 c) { ui_icon_s(x, y, icon, 12, c); }
void ui_disc(int cx, int cy, int d, u32 c) {
    if (!ui_ok) ui_init();
    gfx_sprite_c(cx - d / 2, cy - d / 2, d, d, disc_tex.tpage, disc_tex.u, disc_tex.v, 16, 16, t8(cr(c)) + 1, t8(cg(c)) + 1, t8(cb(c)) + 1);
}
void ui_icon_disc(int cx, int cy, int d, int icon, u32 disc, u32 ink) {
    ui_disc(cx, cy, d, disc);
    if (icon >= 0) ui_icon(cx - 6, cy - 6, icon, ink);
}
// each kind of screen has its own colour across the top (main.c picks it): so the menus are not all one blue
int ui_accent;
static const u32 acc_top[8] = { UI_RGB(70, 176, 238), UI_RGB(56, 190, 170), UI_RGB(110, 196, 80), UI_RGB(244, 160, 60), UI_RGB(170, 120, 230), UI_RGB(240, 110, 160), UI_RGB(236, 190, 60), UI_RGB(120, 140, 170) };
static const u32 acc_bot[8] = { UI_BLUE2, UI_RGB(20, 130, 120), UI_RGB(50, 140, 40), UI_RGB(206, 106, 20), UI_RGB(110, 60, 180), UI_RGB(196, 50, 110), UI_RGB(186, 130, 10), UI_RGB(70, 86, 116) };
int ui_window(int x, int y, int w, int h, const char *title, int icon) {
    u32 at = acc_top[ui_accent & 7], ab = acc_bot[ui_accent & 7];
    { int x1 = x + w, y1 = y + h;   // (inside the safe area: a TV's overscan hides the outer 8 pixels, so a window is pulled in to 8 from every edge)
      if (x < 8) x = 8; if (y < 8) y = 8; if (x1 > 312) x1 = 312; if (y1 > 232) y1 = 232; w = x1 - x; h = y1 - y; }
    ui_card(x, y, w, h);
    // the header: a blue band across the top, round at its upper corners
    ui_round(x + 1, y + 1, w - 2, 18, 6, at, ab, 0);
    gfx_rect(x + 1, y + 13, w - 2, 6, cr(ab), cg(ab), cb(ab), 0);   // (square below: it meets the card)
    gfx_rect(x + 1, y + 19, w - 2, 1, 255, 255, 255, 0);
    int tx = x + 8;
    if (icon >= 0) { ui_icon_disc(x + 12, y + 10, 15, icon, UI_WHITE, ab); tx = x + 24; }
    if (title) { gfx_text_raw(tx + 1, y + 6, 2, title, cr(ab) / 2, cg(ab) / 2, cb(ab) / 2); gfx_text_raw(tx, y + 5, 2, title, 255, 255, 255); }
    return y + 24;
}
void ui_row(int x, int y, int w, int h, const char *label, int icon, int sel) {
    if (sel) {
        ui_round(x, y, w, h, 4, UI_RGB(226, 242, 254), UI_HILITE, 0);
        gfx_rect(x, y + 2, 2, h - 4, cr(UI_BLUE), cg(UI_BLUE), cb(UI_BLUE), 0);
    }
    int tx = x + 6;
    if (icon >= 0) { ui_icon(x + 5, y + (h - 12) / 2, icon, sel ? UI_BLUE : UI_SOFT); tx = x + 21; }
    ui_text(tx, y + (h - 7) / 2, 1, label, sel ? UI_BLUE2 : UI_INK);
}
void ui_button(int x, int y, int w, int h, const char *label, int icon, int sel) {
    if (sel) ui_round(x - 1, y - 1, w + 2, h + 2, 6, UI_RGB(120, 200, 245), UI_BLUE, 0);
    ui_round(x, y, w, h, 6, sel ? UI_RGB(70, 176, 238) : UI_WHITE, sel ? UI_BLUE2 : UI_RGB(232, 238, 246), 0);
    int tx = x + 8;
    if (icon >= 0) { ui_icon_disc(x + h / 2 + 2, y + h / 2, h - 4, icon, sel ? UI_WHITE : UI_BLUE, sel ? UI_BLUE : UI_WHITE); tx = x + h + 4; }
    ui_text(tx, y + (h - 7) / 2, 1, label, sel ? UI_WHITE : UI_INK);
}
void ui_bar(int x, int y, int w, int h, int pct, u32 c) {
    pct = CLAMP(pct, 0, 100);
    ui_round(x, y, w, h, h >= 9 ? 4 : 0, UI_RGB(210, 218, 228), UI_RGB(226, 232, 240), 0);
    int fw = (w - 2) * pct / 100;
    if (fw > 0) ui_round(x + 1, y + 1, fw, h - 2, h >= 11 ? 4 : 0, mix(c, UI_WHITE, 1, 3), c, 0);
}
void ui_toggle(int x, int y, int on, int sel) {
    u32 c = on ? UI_BLUE : UI_RGB(186, 194, 206);
    if (sel) ui_round(x - 1, y - 1, 24, 13, 4, UI_RGB(120, 200, 245), UI_RGB(120, 200, 245), 0);
    ui_round(x, y, 22, 11, 4, c, c, 0);
    ui_disc(on ? x + 16 : x + 5, y + 5, 9, UI_WHITE);
}
void ui_slider(int x, int y, int w, int v, int n, int sel) {
    if (n < 2) n = 2;
    int kx = x + 4 + (w - 8) * v / (n - 1);
    gfx_rect(x + 2, y + 3, w - 4, 3, 196, 204, 216, 0);
    gfx_rect(x + 2, y + 3, kx - x - 2, 3, cr(UI_BLUE), cg(UI_BLUE), cb(UI_BLUE), 0);
    for (int i = 0; i < n; i++) { int tx = x + 4 + (w - 8) * i / (n - 1); gfx_rect(tx, y + 2, 1, 5, i <= v ? 26 : 170, i <= v ? 112 : 178, i <= v ? 190 : 190, 0); }
    if (sel) ui_disc(kx, y + 4, 13, UI_RGB(120, 200, 245));
    ui_disc(kx, y + 4, 10, UI_BLUE2);
    ui_disc(kx, y + 4, 8, UI_WHITE);
}
void ui_badge(int x, int y, const char *s, u32 bg, u32 ink) {
    int w = gfx_text_wi(ustyle(1), s) + 10;
    ui_round(x, y, w, 12, 4, mix(bg, UI_WHITE, 1, 4), bg, 0);
    ui_text_box(x, y, w, 12, TX_CENTER | TX_MID, 1, s, ink);
}
static int wrap_do(int x, int y, int w, int lines, const char *s, u32 c, int draw) {   // (draw 2: each line centred on x + w / 2)   // the words, broken onto lines that fit w; the lines used
    char line[96], sb[256]; int n = 0;
    s = font_shaped(s, sb, sizeof sb);   // (the case is decided for the whole text, not line by line)
    while (*s && n < lines) {
        int len = 0, fit = 0;
        while (s[len] && len < 95) {   // the longest run of whole words that fits
            int e = len; while (s[e] && s[e] != ' ') e++;
            memcpy(line, s, e); line[e] = 0;
            if (ui_tw(1, line) > w && fit) break;
            fit = e; len = e; if (s[len] == ' ') len++; else break;
        }
        if (!fit) fit = len;
        if (draw) { memcpy(line, s, fit); line[fit] = 0;
            const char *rest = s + fit; while (*rest == ' ') rest++;
            if (n == lines - 1 && *rest) {   // the last line, and words left over: end it with ... (never cut off silently)
                ui_lint_note(3, s);
                int L = fit; strcpy(line + L, "..."); while (L > 0 && ui_tw(1, line) > w) { L--; while (L > 0 && line[L - 1] == ' ') L--; strcpy(line + L, "..."); } }
            if (draw == 2) ui_textc(x + w / 2, y + n * 10, 1, line, c); else ui_text(x, y + n * 10, 1, line, c); }
        s += fit; while (*s == ' ') s++;
        n++;
    }
    return n;
}
int ui_wrap(int x, int y, int w, int lines, const char *s, u32 c) { return wrap_do(x, y, w, lines, s, c, 1); }
int ui_wrap_n(int w, const char *s) { return wrap_do(0, 0, w, 9, s, 0, 0); }
int ui_wrapc(int x, int y, int w, int lines, const char *s, u32 c) { return wrap_do(x, y, w, lines, s, c, 2); }
void ui_dim(void) {
    if (ui_still) return;
    gfx_ui_blend(2);
    gfx_rect(0, 0, SCREEN_W, SCREEN_H, 70, 70, 76, 1);             // the scene, a good deal darker
    gfx_ui_blend(1);
}

void ui_backdrop(void) {
    pan_add(0, 0, SCREEN_W, SCREEN_H);
    gfx_grad(0, 0, SCREEN_W, SCREEN_H, UI_RGB(210, 224, 240), UI_RGB(210, 224, 240), UI_RGB(170, 190, 214), UI_RGB(170, 190, 214), 0);
}
int ui_badge_i(int x, int y, int icon, const char *s, u32 bg, u32 ink) {
    int w = gfx_text_wi(ustyle(1), s) + 23;
    ui_round(x, y, w, 12, 4, mix(bg, UI_WHITE, 1, 4), bg, 0);
    ui_icon(x + 4, y, icon, ink);
    ui_text_box(x + 18, y, w - 23, 12, TX_LEFT | TX_MID, 1, s, ink);
    return w;
}
// ---- the pad's buttons, the way the console shows them: the four shapes in their colours on a dark round button, the rest as
// dark pills with their names. A hint line is "X PLACE|O BACK": each part is its buttons, then what they do ----
static const char *const keyNm[] = {
    "X", "O", "TRI", "SQ", "L1", "R1", "L2", "R2", "L3", "R3", "START", "SEL", "DPAD", "RS",
#ifdef BORE_DC
    "L2/R2",
#endif
};
#ifdef BORE_DC
// Semantic PS1 tokens in hints are remapped to buttons actually present on
// a standard Dreamcast pad. 2T means hold BOTH triggers, then the direction.
// This remains a short legend even in the 304px-safe-area footer.
static const char *const keyShow[] = { "", "", "", "", "LT", "RT", "2T+U", "2T+D", "2T+L", "2T+R", "START", "2T+ST", "D-PAD", "R-STICK", "2T+U/D" };
#else
static const char *const keyShow[] = { "", "", "", "", "L1", "R1", "L2", "R2", "L3", "R3", "START", "SELECT", "D-PAD", "R-STICK" };
#endif
#define NKEY ((int)(sizeof keyNm / sizeof *keyNm))
static int key_of(const char *w, int n) {
    for (int i = 0; i < NKEY; i++) if ((int)strlen(keyNm[i]) == n && !memcmp(keyNm[i], w, n)) return i;
    return -1;
}
static int key_w(int k) { if (k < 4) return 13; font_raw = 1; int w = ui_tw(1, keyShow[k]) + 6; font_raw = 0; return w; }
static int key_draw(int x, int y, int k) {
#ifndef BORE_DC
    static const u32 kc[4] = { UI_RGB(130, 180, 250), UI_RGB(255, 112, 112), UI_RGB(80, 222, 172), UI_RGB(250, 136, 226) };
#endif
    if (k < 4) {
        ui_disc(x + 6, y + 6, 13, UI_RGB(52, 60, 76));
#ifdef BORE_DC
        // The font draws these semantic face keys as physical A/B/Y/X.
        static const u32 dc_col[4] = { UI_RGB(90, 232, 134), UI_RGB(248, 103, 103), UI_RGB(247, 218, 86), UI_RGB(111, 172, 253) };
        font_raw = 1; ui_textc(x + 6, y + 3, 1, keyNm[k], dc_col[k]); font_raw = 0;
#else
        ui_icon(x, y, IC_BX + k, kc[k]);
#endif
        return 13;
    }
    int w = key_w(k);
    ui_round(x, y + 1, w, 11, 4, UI_RGB(76, 86, 104), UI_RGB(46, 54, 70), 0);
    font_raw = 1; ui_text(x + 3, y + 3, 1, keyShow[k], UI_WHITE); font_raw = 0;
    return w;
}
int ui_key(int x, int y, const char *k) { int i = key_of(k, strlen(k)); return i < 0 ? 0 : key_draw(x, y, i); }
static int hgap = 10;   // (the space between two hints: squeezed when a line would not fit the safe area)
static int hints_do(int x, int y, const char *s, int draw) {
    int x0 = x; char w[32];
    while (*s) {
        for (;;) {                                     // the buttons
            const char *e = s; while (*e && *e != ' ' && *e != '|') e++;
            int k = key_of(s, e - s);
            if (k < 0) break;
            x += (draw ? key_draw(x, y, k) : key_w(k)) + 2;
            s = e; while (*s == ' ') s++;
        }
        const char *e = s; while (*e && *e != '|') e++;   // what they do
        int n = MIN((int)(e - s), 31); memcpy(w, s, n); w[n] = 0;
        if (n) { if (draw) ui_text(x + 1, y + 3, 1, w, UI_INK); x += ui_tw(1, w) + 1; }
        s = *e ? e + 1 : e;
        if (*s) x += hgap;
    }
    return x - x0;
}
int ui_hints(int x, int y, const char *spec, int align) {
    hgap = 10; int w = hints_do(0, 0, spec, 0);
    if (w > 304) { hgap = 5; w = hints_do(0, 0, spec, 0); }
    int x0 = align == 1 ? x - w / 2 : align == 2 ? x - w : x;
    if (x0 + w > 312) x0 = 312 - w;   // (inside the safe area: a TV's overscan hides the outer 8 pixels)
    if (x0 < 8) x0 = 8;
    hints_do(x0, y, spec, 1); hgap = 10;
    return w;
}
void ui_hintbar(int y, const char *spec) {
    hgap = 10; int w = hints_do(0, 0, spec, 0) + 14;
    if (w > 304) { hgap = 5; w = hints_do(0, 0, spec, 0) + 14; }
    ui_card(160 - w / 2, y, w, 17);
    hints_do(160 - w / 2 + 7, y + 2, spec, 1); hgap = 10;
}
int ui_window_s(int x, int y, int w, int h, const char *title) {
    { int x1 = x + w, y1 = y + h;   // (pulled in to the safe area, as ui_window)
      if (x < 8) x = 8; if (y < 8) y = 8; if (x1 > 312) x1 = 312; if (y1 > 232) y1 = 232; w = x1 - x; h = y1 - y; }
    ui_card(x, y, w, h);
    { u32 at = acc_top[ui_accent & 7], ab = acc_bot[ui_accent & 7];
    ui_round(x + 1, y + 1, w - 2, 15, 6, at, ab, 0);
    gfx_rect(x + 1, y + 10, w - 2, 6, cr(ab), cg(ab), cb(ab), 0); }
    gfx_rect(x + 1, y + 16, w - 2, 1, 255, 255, 255, 0);
    if (title) ui_text_box(x + 1, y + 1, w - 2, 15, TX_CENTER | TX_MID, 1, title, UI_WHITE);
    return y + 20;
}
void ui_pips(int x, int y, int v, int n, u32 c) {
    for (int k = 0; k < n; k++) {
        if (k < v) gfx_grad(x + k * 12, y, 10, 7, mix(c, UI_WHITE, 1, 3), mix(c, UI_WHITE, 1, 3), c, c, 0);
        else gfx_rect(x + k * 12, y, 10, 7, 212, 220, 230, 0);
    }
}
void ui_meter(int x, int y, int w, int m) {
    ui_round(x, y, w, 7, 0, UI_RGB(210, 218, 228), UI_RGB(226, 232, 240), 0);
    int half = (w - 2) / 2, mid = x + 1 + half, len = half * MIN(ABS(m), 100) / 100;
    if (len > 0) {
        u32 c = m >= 0 ? UI_GREEN : UI_RED, l = mix(c, UI_WHITE, 1, 3);
        gfx_grad(m >= 0 ? mid : mid - len, y + 1, len, 5, l, l, c, c, 0);
    }
    gfx_rect(mid, y - 1, 1, 9, 120, 132, 150, 0);
}
void ui_section(int x, int y, int w, const char *t) {
    ui_text(x, y, 1, t, UI_BLUE2);
    int tw = ui_tw(1, t) + 5;
    if (w > tw) gfx_rect(x + tw, y + 3, w - tw, 1, cr(UI_LINE), cg(UI_LINE), cb(UI_LINE), 0);
}
static LifeLabels live_labels;
void ui_labels_begin(int top,int bottom) {
    live_labels.count=0;
    live_labels.top=top;
    live_labels.bottom=bottom;
}
int ui_label_claim(int x,int y,int w,int h) {
    return life_label_claim(&live_labels,x,y,w,h);
}
static void bubble(int cx,int y,const char *s,u32 c,int live) {
    if (live && (cx < 14 || cx > 306 || y < live_labels.top+13 ||
                 y+3 > live_labels.bottom || live_labels.count >= LIFE_LABEL_CAP)) return;
    int w = gfx_text_wi(ustyle(1), s) + 10, x = cx - w / 2;
    if (x < 9) x = 9;
    if (x + w > 311) x = 311 - w;
    if (live && !ui_label_claim(x-1,y-13,w+2,16)) return;
    if (y < 21) y = 21;
    ui_round(x - 1, y - 13, w + 2, 14, 4, UI_RGB(150, 162, 180), UI_RGB(150, 162, 180), 0);   // a thin edge, so it reads on a white wall
    ui_round(x, y - 12, w, 12, 4, UI_WHITE, UI_RGB(234, 239, 246), 0);
    gfx_rect(cx - 3, y, 6, 1, 150, 162, 180, 0); gfx_rect(cx - 2, y, 4, 1, 234, 239, 246, 0);
    gfx_rect(cx - 2, y + 1, 4, 1, 150, 162, 180, 0); gfx_rect(cx - 1, y + 1, 2, 1, 234, 239, 246, 0);
    gfx_rect(cx - 1, y + 2, 2, 1, 150, 162, 180, 0);
    ui_text_box(x, y - 12, w, 12, TX_CENTER | TX_MID, 1, s, c);
}

void ui_bubble(int cx,int y,const char *s,u32 c) { bubble(cx,y,s,c,0); }
void ui_live_bubble(int cx,int y,const char *s,u32 c) { bubble(cx,y,s,c,1); }

// a scroll bar for a list: the track, and a thumb as long as the part shown (nothing when it all fits)
void ui_scrollbar(int x, int y, int h, int first, int shown, int total) {
    if (total <= shown) return;
    gfx_rect(x, y, 3, h, 214, 222, 232, 0);
    int th = MAX(10, h * shown / total), ty = y + (h - th) * first / MAX(1, total - shown);
    gfx_rect(x, ty, 3, th, cr(UI_BLUE), cg(UI_BLUE), cb(UI_BLUE), 0);
}

// ---- GRAPHIC PLATES: the film's look (docs/FILM_STYLE.md) for the rest of the game: pattern title plates, the red / black / white flash cut with speed lines and a halftone,
// light shafts and ring panels. All flat 2D pieces, a few dozen of them, each a pure function of the step counter it is given (so nothing flickers) ----
extern int font_sub;   // (font.c: 1 takes the glyph away from what is under it, 0 adds it)
static inline int pl_sin(int a) { return isin((a & 255) << 4) >> 4; }
static inline int pl_cos(int a) { return icos((a & 255) << 4) >> 4; }
static inline int pl_smooth(int u) { return (u * u * (3 * 1024 - 2 * u)) >> 20; }
void pl_swoosh(int in, int out, int y0, int y1, int skew, int r, int g, int b) {   // a leaning band of flat colour wipes in from the left (in: steps since it began) and out to the right (out: steps left), a white edge above, a gold one below
    int u0 = CLAMP(in * 1024 / 14, 0, 1024), u1 = out >= 0 && out < 14 ? CLAMP(1024 - out * 1024 / 14, 0, 1024) : 0;
    int xa = SCREEN_W * pl_smooth(u1) >> 10, xb = SCREEN_W * pl_smooth(u0) >> 10;
    if (xb - xa < 4) return;
    for (int y = y0; y < y1; y += 2) {
        int off = (y - (y0 + y1) / 2) * skew / 40, a = xa + off, bb = xb + off; a = MAX(a, 0); bb = MIN(bb, SCREEN_W); if (bb - a < 2) continue;
        int top = y < y0 + 4, bot = y >= y1 - 6;
        if (top) gfx_rect(a, y, bb - a, 2, 255, 255, 255, 0); else if (bot) gfx_rect(a, y, bb - a, 2, 255, 190, 50, 0); else gfx_rect(a, y, bb - a, 2, r, g, b, 0);
    }
}
void pl_otext(int x, int y, int zm, const char *s, int r, int g, int b, int th, int orr, int og, int ob) {   // type with a thick outline: ink (taken away) when orr < 0, else a coloured one (added)
    static const s8 d[4][2] = { { -1, -1 }, { 1, -1 }, { -1, 1 }, { 1, 1 } };
    int keep = font_sub;
    font_sub = orr < 0;
    for (int k = 0; k < 4; k++) font_text_zoom(x + d[k][0] * th, y + d[k][1] * th, zm, s, orr < 0 ? 255 : orr, orr < 0 ? 255 : og, orr < 0 ? 255 : ob);
    if (orr < 0) font_text_zoom(x, y, zm, s, 255, 255, 255);
    font_sub = 0; font_text_zoom(x, y, zm, s, r, g, b); font_sub = keep;
}
void pl_rays(int cx, int cy, int seed, int n, int r, int g, int b, int thick) {   // speed lines from a point, thick at the outer end
    for (int i = 0; i < n; i++) {
        u32 h = (u32)(seed + i * 2654435) * 2246822519u; h ^= h >> 15; h *= 3266489917u; h ^= h >> 13;
        int a = h & 255, r0 = 40 + ((h >> 8) & 63), ux = pl_cos(a), uy = pl_sin(a);
        int sx = cx + ux * r0 * 4 / 3 / 256, sy = cy + uy * r0 / 256, tx = cx + ux * 330 / 256 * 4 / 3, ty = cy + uy * 330 / 256;
        for (int k = -thick; k <= thick; k++) gfx_line(sx + k, sy, tx + k * 3, ty, r, g, b);
    }
}
void pl_dots(int x0, int y0, int w, int h, int step, int vert, int r, int g, int b) {   // a halftone field: dots that grow along the field (flat, clean, no noise)
    for (int y = y0; y < y0 + h; y += step) for (int x = x0; x < x0 + w; x += step) {
        int u = vert ? (y - y0) * 100 / h : (x - x0) * 100 / w, s = 1 + u * (step - 2) / 100;
        gfx_rect(x + (step - s) / 2, y + (step - s) / 2, s, s, r, g, b, 0);
    }
}
static int pl_zoom(int z, const char *s) { while (z > 1 && font_w_zoom(z, s) > SCREEN_W - 12) z--; return z; }
void pl_flash(int f, const char *w1, const char *w2, int inset) {
    // A quiet editorial cut instead of white/red strobes, rays, halftone and shake.
    // Preserve the 14-step beat and its text, so film timing and audio are unchanged.
    (void)inset;
    if (f < 0 || f >= 14) return;
    gfx_rect(0, 0, SCREEN_W, SCREEN_H, 12, 17, 25, 0);
    int z1 = pl_zoom(3, w1), z2 = pl_zoom(2, w2);
    font_text_zoom((SCREEN_W - font_w_zoom(z1, w1)) / 2, 78, z1, w1, 238, 240, 242);
    font_text_zoom((SCREEN_W - font_w_zoom(z2, w2)) / 2, 132, z2, w2, 190, 202, 214);
}
void pl_plate(int in, int out, const char *l1, const char *l2, const char *sub, int y0, int r, int g, int b) {
    // Compact, still title card: no full-width diagonal ribbon, stripes, bouncing
    // outlined letters or shiny accent bars. Keep story/pack text and timing intact.
    (void)r; (void)g; (void)b;
    if (in < 8 || (out >= 0 && out < 8)) return;
    int z1 = pl_zoom(2, l1), z2 = pl_zoom(2, l2);
    int w = MAX(font_w_zoom(z1, l1), font_w_zoom(z2, l2));
    if (sub && *sub) w = MAX(w, ui_tw(1, sub));
    w = CLAMP(w + 30, 130, SCREEN_W - 20);
    int x = (SCREEN_W - w) / 2, y = CLAMP(y0 + 12, 24, SCREEN_H - 68);
    gfx_rect(x, y, w, 64, 12, 17, 25, 0);
    font_text_zoom((SCREEN_W - font_w_zoom(z1, l1)) / 2, y + 6, z1, l1, 237, 240, 243);
    font_text_zoom((SCREEN_W - font_w_zoom(z2, l2)) / 2, y + 29, z2, l2, 237, 240, 243);
    if (sub && *sub) ui_textc(SCREEN_W / 2, y + 52, 1, sub, UI_SOFT);
}
void pl_shafts(int t) {   // light shafts from the top, slanted, additive: three wide pale ones with a bright core, drifting
    gfx_ui_blend(1);
    for (int k = 0; k < 3; k++) {
        int xt = 30 + k * 120 + pl_sin(t / 3 + k * 50) / 12, xb = xt - 70 + pl_sin(t / 4 + k * 70) / 10, tw = 14, bw = 46;
        for (int y = 0; y < 150; y += 6) { int u = y * 1024 / 150, x0 = xt + (xb - xt) * u / 1024, w = tw + (bw - tw) * u / 1024, c = 34 - 22 * u / 1024; gfx_rect(x0 - w, y, 2 * w, 6, c, c, c * 3 / 4, 1); }
    }
    gfx_ui_blend(1);
}
void pl_hexes(int t, int y, int h) {   // a row of white ring panels (hexagons drawn in lines), drifting one pixel every four steps
    int sc = (t / 4) % 80;
    for (int i = -1; i < 5; i++) {
        int cx = i * 80 + sc, cy = y + h / 2 + (i & 1) * 10, rr = h / 2;
        for (int k = 0; k < 6; k++) { int a0 = k * 43, a1 = (k + 1) * 43; gfx_line(cx + pl_cos(a0) * rr * 4 / 3 / 256, cy + pl_sin(a0) * rr / 256, cx + pl_cos(a1) * rr * 4 / 3 / 256, cy + pl_sin(a1) * rr / 256, 255, 255, 255); }
    }
}
