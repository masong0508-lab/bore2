// world.c - the lot: floors, walls (with the Sims cut-away), items, and BORE's default map.
#include "world.h"
#include "gfx.h"
#include "atlas.h"
#include "items.h"
#include "tex.h"
#include "wallart.h"
#ifdef WALLS_DISC
#include "audio.h"
#endif
#include "bigmap.h"
#include "world_access.h"
#include "traffic.h"
#include "mem8.h"
#include "pop.h"
#include "far.h"
#include "house_lod.h"
#include "house_shape.h"
#include "ground_patch.h"
#include "frame_render_policy.h"
#include "world_stream_models.h"
#include "world_surface.h"
#include "roof_height_cache.h"
#include "arrival_plan.h"
#include "roof_profile.h"
#include "nature.h"
#include "island.h"
#include "save.h"

// ---- the storeys above the ground (per zone, and one set for the creator's studio) ----
typedef struct { char map[MH][MW + 1]; u8 fl[MH][MW]; u8 wp[MH][MW]; } Level;
// Storage is a small shared pool: a storey takes a slot only once something is built on it (most zones have one loft at most),
// which keeps 15 empty 19 KB levels out of the PS1's 2 MB.
#define NLVPOOL 3                                   // a plain 2 MB machine: three storeys at once (was 5: 38 KB back for the stack and the world). 8 MB uses NLVPOOL8, below
#define NLVPOOL8 20                                 // with 8 MB: storeys for every zone at once
static Level lvpool_small[NLVPOOL]; static Level *lvpool = lvpool_small; static int nlvpool = NLVPOOL; static u8 lvbusy[NLVPOOL8];
static u8 lvown[ZONE_N + 1][NUP];                   // per zone (and the studio): 1 + the pool slot of each storey, 0 = empty
static u8 *UP = lvown[0];
static Level *lv_get(int k) { return (k >= 0 && k < NUP && UP[k]) ? &lvpool[UP[k] - 1] : 0; }
static Level *lv_need(int k) {                      // the storey, taking a pool slot for it if it has none (0 if the pool is full)
    if (k < 0 || k >= NUP) return 0;
    if (!UP[k]) {
        int s = 0; while (s < nlvpool && lvbusy[s]) s++;
        if (s == nlvpool) return 0;
        Level *L = &lvpool[s]; lvbusy[s] = 1; UP[k] = (u8)(s + 1);
        for (int y = 0; y < MH; y++) { memset(L->map[y], ' ', MW); L->map[y][MW] = 0; } memset(L->fl, 0, sizeof L->fl); memset(L->wp, 0, sizeof L->wp);
    }
    return &lvpool[UP[k] - 1];
}
int world_lvl, world_view_lvl, world_roof_show, world_fp;   // (world_fp: first person: the roof over you is your ceiling)
int world_roof_style, world_roof_col = 0, world_roof_pitch = 1;
static int roof_dirty = 1;
static Home homes[ZONE_N][MAXHOMES]; static int nhomes[ZONE_N];
int world_home_count(int zone) { return nhomes[zone % ZONE_N]; }
const Home *world_home(int zone, int i) { return (i >= 0 && i < nhomes[zone % ZONE_N]) ? &homes[zone % ZONE_N][i] : 0; }
static int blk_bx = 0xFFFF, blk_by = 0xFFFF, blk_unit;   // the open world's block being made (its homes are numbered 0, 1, ...)
static int reg_north;   // set by the generator while it builds a north-facing home (world version 7)
static int reg_home(int x0, int y0, int x1, int y1, int dx, int dy) {   // the generator that is building a home tells us where it is (in the zone being made)
    int z = world_zone % ZONE_N, u = blk_unit++;
    if (nhomes[z] >= MAXHOMES) return u;
    Home *h = &homes[z][nhomes[z]++]; h->x0 = (u8)x0; h->y0 = (u8)y0; h->x1 = (u8)x1; h->y1 = (u8)y1; h->dx = (u8)dx; h->dy = (u8)dy;
    h->bx = (u16)blk_bx; h->by = (u16)blk_by; h->unit = (u8)u; h->fn = (u8)reg_north;
    return u;
}
int world_home_find(int zone, int bx, int by, int unit) {
    zone %= ZONE_N;
    for (int i = 0; i < nhomes[zone]; i++) { const Home *h = &homes[zone][i]; if (h->bx == bx && h->by == by && h->unit == unit) return i; }
    return -1;
}
static void town_homes(int want); static void island_homes(int want); static int is_wall(char c);
static int world_zone_saved, world_wbx_saved, world_wby_saved;   // (world_load: where the save was; world_place goes there)
#define WB 4
#define CITY_TILES (WB*BM_BLK)
_Static_assert(CITY_TILES<=MW&&CITY_TILES<=MH,"city window fits backing map");
static u8 wdirty[WB][WB];
static inline int city_tile_valid(int x,int y){
    return world_zone!=ZONE_CITY||world_wbx<0||stream_tile_valid(x,y,WB,BM_BLK);
}
static u8 lvl_used[NLEVELS];
static void levels_clear(u8 *own) {                 // every storey of a zone back to empty air (their pool slots freed)
    for (int k = 0; k < NUP; k++) { if (own[k]) lvbusy[own[k] - 1] = 0; own[k] = 0; }
    roof_dirty = 1;
}
char world_at_l(int l, int mx, int my) {
    if(mx<0||my<0||mx>=MW||my>=MH||!city_tile_valid(mx,my))return l?' ':'W';
    if (l <= 0) return lifeMap[my][mx];
    const Level *L = lv_get(l - 1); return L ? L->map[my][mx] : ' ';
}
static char dummy_c; static u8 dummy_u;           // what a write lands on when no storey slot is left (it is lost)
static void mark_dirty(int l, int mx, int my);
char *world_cell(int l, int mx, int my) { if((unsigned)mx>=MW||(unsigned)my>=MH||!city_tile_valid(mx,my)){dummy_c=' ';return &dummy_c;}mark_dirty(l, mx, my); if (l <= 0) return &lifeMap[my][mx]; Level *L = lv_need(l - 1); if (!L) { dummy_c = ' '; return &dummy_c; } return &L->map[my][mx]; }
u8 *world_floor_cell(int l, int mx, int my) { if((unsigned)mx>=MW||(unsigned)my>=MH||!city_tile_valid(mx,my)){dummy_u=0;return &dummy_u;}mark_dirty(l, mx, my); if (l <= 0) return &floorMap[my][mx]; Level *L = lv_need(l - 1); if (!L) { dummy_u = 0; return &dummy_u; } return &L->fl[my][mx]; }
u8 *world_wall_cell(int l, int mx, int my) { if((unsigned)mx>=MW||(unsigned)my>=MH||!city_tile_valid(mx,my)){dummy_u=0;return &dummy_u;}mark_dirty(l, mx, my); if (l <= 0) return &wallMap[my][mx]; Level *L = lv_need(l - 1); if (!L) { dummy_u = 0; return &dummy_u; } return &L->wp[my][mx]; }
static VECTOR cam_keep_eye, cam_keep_at; static int cam_pushed;
void world_cam_push(int l) {
    if (cam_pushed || l <= 0) return;
    cam_keep_eye = cam.eye; cam_keep_at = cam.at; cam_pushed = 1;
    cam.eye.vy += l * WALL_FULL; cam.at.vy += l * WALL_FULL; gfx_camera_update(); gfx_set_identity();   // (the GTE too: the storey's walls and floors are drawn straight in world space)
}
void world_cam_pop(void) { if (!cam_pushed) return; cam.eye = cam_keep_eye; cam.at = cam_keep_at; gfx_camera_update(); gfx_set_identity(); cam_pushed = 0; }
static const char *const roofStyleNm[NROOF_STYLE] = { "HIP", "GABLE", "FLAT" };
static const char *const roofColNm[NROOF_COL] = { "CLAY RED", "SLATE", "CEDAR", "MOSS GREEN", "NAVY", "SANDSTONE" };
static const u8 roofCol[NROOF_COL][3] = { { 173, 97, 75 }, { 83, 96, 113 }, { 133, 94, 74 }, { 88, 115, 109 }, { 71, 87, 108 }, { 158, 137, 116 } };
static const char *const roofPitchNm[NROOF_PITCH] = { "LOW", "MEDIUM", "STEEP" };
static const s16 roofPitch[NROOF_PITCH] = { 110, 170, 250 };   // rise per tile run (a tile is 256: 250 is about 45 degrees)
const char *world_roof_style_name(int s) { return roofStyleNm[s % NROOF_STYLE]; }
const char *world_roof_col_name(int c) { return roofColNm[c % NROOF_COL]; }
const char *world_roof_pitch_name(int p) { return roofPitchNm[p % NROOF_PITCH]; }

char lifeMap[MH][MW + 1];
static int ao_dirty = 1;
int dbg_noao, dbg_nograd;   // the floor shading needs working out again (world_touched)
u8 floorMap[MH][MW], wallMap[MH][MW];

static TexRef fl_tex[NFLOORS];       // 8x8 (the water: 16x16, the pattern twice over, so it can scroll)
static TexRef fl_tex4[NFLOORS];      // 32x32: four tiles' worth (each tile's pattern 16 across, twice the texels, the same size as the single tile's), the checker shade of the odd tiles baked in (2x2 blocks of floor draw as one quad)
#define PN_NOISE "01000200","00020010","20001000","00100020","01000100","00200001","10002000","00010200"
// the outdoor floors BORE 2 adds: 16x16, 4 colours, hand drawn here
static const Tex outTex[19] = {
 {"GRASS",{RGB(10,19,8),RGB(12,21,8),RGB(7,16,8),RGB(16,24,9)},{"00110020","02200000","02000310","00100100","03100220","01000200","00001000","10001301"}},
 {"PAVING",{RGB(19,19,18),RGB(21,21,19),RGB(15,15,15),RGB(23,23,21)},{"22222222","31121111","10020000","00020000","22222222","11111112","00001002","01000002"}},
 {"SOIL",{RGB(12,8,5),RGB(14,10,6),RGB(9,6,4),RGB(16,11,7)},{"10022000","00120031","00000010","21001100","20031000","00000022","01220000","10000001"}},
 {"SAND",{RGB(28,24,14),RGB(30,26,17),RGB(26,22,12),RGB(31,28,20)},{"00000010","11001100","23110000","00000002","00220000","00000111","01113000","10000000"}},
 {"WATER",{RGB(5,15,23),RGB(6,18,25),RGB(11,21,27),RGB(19,26,30)},{"00011000","01123000","12000011","00000000","00100000","10000112","31112000","00000000"}},
 {"ROCK",{RGB(15,13,12),RGB(18,16,14),RGB(12,11,10),RGB(21,19,16)},{"00010000","01000200","00000001","00020000","10000100","00000000","00100010","02000000"}},
 {"ASPHALT",{RGB(8,8,9),RGB(9,9,10),RGB(7,7,8),RGB(11,11,12)},{"01000100","00020010","10000001","00200010","01000100","00010020","10002000","00100001"}},
 {"ROAD LINE",{RGB(8,8,9),RGB(9,9,10),RGB(7,7,8),RGB(27,23,9)},{"01000100","00020010","33333333","00200010","01000100","33333333","10002000","00100001"}},
 {"ROAD LINE",{RGB(8,8,9),RGB(9,9,10),RGB(7,7,8),RGB(27,23,9)},{"01300300","00320310","10300301","00300310","01300300","00310320","10302300","00300301"}},
 {"BRICK PATIO",{RGB(21,10,7),RGB(18,8,6),RGB(21,16,13),RGB(23,12,9)},{"22222222","00020000","01020010","11121111","22222222","00000002","10000102","11111112"}},
 {"WOOD DECK",{RGB(21,15,8),RGB(16,11,6),RGB(23,17,10),RGB(24,18,11)},{"11111111","23332112","20002000","00001200","11111111","21122333","20000020","00100000"}},
 {"POOL TILE",{RGB(18,25,29),RGB(21,27,30),RGB(14,21,26),RGB(27,30,31)},{"00000003","00000003","00000003","00000003","00000003","00000003","00000003","33333333"}},
 {"GRAVEL",{RGB(16,15,14),RGB(20,19,17),RGB(12,11,10),RGB(24,23,21)},{"01020010","30010201","02100320","10200103","01030210","20100302","03021001","10300210"}},
 {"CROSSWALK",{RGB(8,8,9),RGB(9,9,10),RGB(7,7,8),RGB(23,23,22)},{"01000100","33333333","33333333","00200010","01000100","33333333","33333333","00100001"}},
 {"CROSSWALK",{RGB(8,8,9),RGB(9,9,10),RGB(7,7,8),RGB(23,23,22)},{"03300330","03320330","13300331","03300330","03300330","03310330","13302330","03300331"}},
 {"ROAD EDGE",{RGB(8,8,9),RGB(9,9,10),RGB(7,7,8),RGB(23,23,22)},{"01000100","33333333","10000001","00200010","01000100","00010020","10002000","00100001"}},
 {"ROAD EDGE",{RGB(8,8,9),RGB(9,9,10),RGB(7,7,8),RGB(23,23,22)},{"01000100","00020010","10000001","00200010","01000100","00010020","33333333","00100001"}},
 {"ROAD EDGE",{RGB(8,8,9),RGB(9,9,10),RGB(7,7,8),RGB(23,23,22)},{"03000100","03020010","13000001","03200010","03000100","03010020","13002000","03100001"}},
 {"ROAD EDGE",{RGB(8,8,9),RGB(9,9,10),RGB(7,7,8),RGB(23,23,22)},{"01000130","00020030","10000031","00200030","01000130","00010030","10002030","00100031"}},
};
static TexRef wp_tex[NWALLS];        // 8x24
static u16 wp_top[NWALLS];
static u8 fl_odd[NFLOORS] = { 14, 15, 15, 16, 14, 15, 15, 15, 15, 15, 15, 15, 15, 15, 16, 15, 16, 16, 16, 15, 16, 16, 16, 15, 15, 15, 15, 16, 16, 16, 16, 16, 16 };
#define TB (atlas_scratch_hi())   // (32 x 32: the wall and floor textures are built in the upload scratch's upper half)
static TexRef glass_tex;

static const Tex newWp[6] = {   // the base game's newer walls (8x8, repeated down the wall)
 {"BRICK",{RGB(22,11,8),RGB(19,9,7),RGB(23,17,13),RGB(25,13,9)},{"22222222","33323333","10020001","01020010","22222222","33333332","00010002","10100102"}},
 {"CLAPBOARD",{RGB(29,28,24),RGB(26,25,21),RGB(22,21,18),RGB(30,30,27)},{"22222222","11111111","00000000","33333333","22222222","11111111","00000000","33333333"}},
 {"STUCCO",{RGB(27,23,17),RGB(25,21,15),RGB(29,25,19),RGB(23,19,13)},{"01000200","00020010","20001000","00100020","01000100","00200001","10002000","00010200"}},
 {"SHINGLE WALL",{RGB(16,12,8),RGB(19,14,10),RGB(12,9,7),RGB(21,16,11)},{"33321133","11020011","00020000","22222222","11333332","01100112","00000002","22222222"}},
 {"BEADBOARD",{RGB(28,27,24),RGB(24,23,20),RGB(30,30,28),RGB(20,19,17)},{"20212021","20212021","20212021","20212021","20212021","20212021","20212021","33333333"}},
 {"STONE WALL",{RGB(16,15,14),RGB(20,19,17),RGB(12,11,10),RGB(9,8,8)},{"11211111","10020010","01220000","33333333","11111112","01000012","00100122","33333333"}},
};
#define NWPNEW 6
const char *world_wall_name(int wp) { return wp < NWP ? look_wp_tex(wp)->nm : wp < NWP + NWX ? wxName[wp - NWP] : newWp[(wp - NWP - NWX) % NWPNEW].nm; }
static const Tex *floor_tex(int i) { return i < NFL ? look_fl_tex(i) : &outTex[(i - NFL) % 19]; }
const char *world_floor_name(int fl) { return floor_tex(fl % NFLOORS)->nm; }

static u16 fl_soft[NFLOORS][4];   // the floor colours, calmed: a GBA pattern blown up across a 3D floor shouts, so each colour leans toward the tile's average
static u16 fl_avg[NFLOORS];       // ... and the average itself (the ground far off)
static int ground_tint_key;
static void soften_floors(void) {
    ground_tint_key = 0;
    for (int i = 0; i < NFLOORS; i++) {
        const Tex *t = floor_tex(i);
        int r = 0, g = 0, b = 0, n = 0;
        for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) { u16 c = t->c[t->p[y][x] - '0']; r += C_R(c); g += C_G(c); b += C_B(c); n++; }
        r /= n; g /= n; b /= n; fl_avg[i] = RGB(r, g, b);
        for (int k = 0; k < 4; k++) { u16 c = t->c[k]; if (FL_IS_ROAD(i)) fl_soft[i][k] = c; else fl_soft[i][k] = RGB((C_R(c) * 9 + r * 7) / 16, (C_G(c) * 9 + g * 7) / 16, (C_B(c) * 9 + b * 7) / 16); }
    }
}
static int skin_key = -1;
static u16 skin_c(int i, u16 c, int season, int wet) {   // one floor colour as the season and weather make it
    int r = C_R(c), g = C_G(c), b = C_B(c), tr = r, tg = g, tb = b, f = 0;   // (f: how far toward the target, of 16)
    int snow = season == 3;
    if (i == FL_GRASS) { if (season == 0) { tr = 9; tg = 27; tb = 8; f = 8; } else if (season == 2) { tr = 24; tg = 15; tb = 6; f = 11; } else if (snow) { tr = 29; tg = 30; tb = 31; f = 15; } }
    else if (i == FL_WATER) { if (snow) { tr = 22; tg = 28; tb = 31; f = 9; } }
    else if (i == FL_LINE_H || i == FL_LINE_V || i >= FL_ZEB_A) { if (snow) { tr = 28; tg = 29; tb = 31; f = 9; } }
    else if (i >= FL_PAVING && i <= FL_ASPHALT && i != FL_WATER) { if (snow) { tr = 28; tg = 29; tb = 31; f = i == FL_ASPHALT ? 14 : 12; } }
    r += (tr - r) * f / 16; g += (tg - g) * f / 16; b += (tb - b) * f / 16;
    if (wet == 1 && i >= FL_GRASS && i != FL_WATER) { r = r * 11 / 16; g = g * 12 / 16; b = b * 13 / 16; }   // rain-dark
    return RGB(r, g, b);
}
// Build the ordinary and merged UV footprints from one material, both at
// startup and after a weather change. Reuse the atlas upload scratch only.
// Natural ground has four distinct patches, without a checkerboard seam.
static COLD void floor_pixels(int i, const u16 *palette, int size) {
    const Tex *t = floor_tex(i);
    u16 *dst = TB;
    int merged = size == 32;
    int organic = merged && (i == FL_GRASS || i == FL_SAND || i == FL_SOIL || i == FL_GRAVEL);
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            int u = x >> merged, v = y >> merged;
            if (organic) {
                // Offset the repeated motifs, keeping all row and column
                // indices inside the source swatch. No per-frame UV work.
                u += (y >> 4) * 3;
                v += (x >> 4) * 5;
            }
            u16 c = palette[t->p[v & 7][u & 7] - '0'];
            if (merged && ((x ^ y) & 16)) {
                int k = fl_odd[i];
                c = RGB(C_R(c)*k >> 4, C_G(c)*k >> 4, C_B(c)*k >> 4);
            }
            *dst++ = c ? c : 0x8000;
        }
    }
}
COLD void world_season_skin(int season, int wet) {
    int key = season * 4 + wet; if (key == skin_key) return; skin_key = key; ground_tint_key = 0;
    for (int i = FL_GRASS; i < NFLOORS; i++) {
        u16 sc[4]; int r = 0, g = 0, b = 0;
        for (int k = 0; k < 4; k++) sc[k] = skin_c(i, fl_soft[i][k], season, wet);
        floor_pixels(i, sc, i == FL_WATER ? 16 : 8);
        // Average one 8x8 period, even when the scrolling atlas has a 16-texel stride.
        int stride = i == FL_WATER ? 16 : 8;
        const u16 *px = TB;
        for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) {
            u16 c = px[y*stride+x]; r += C_R(c); g += C_G(c); b += C_B(c);
        }
        fl_avg[i] = RGB(r / 64, g / 64, b / 64);
        atlas_upload(&fl_tex[i], TB);
        if (!fl_tex4[i].tpage) continue;
        floor_pixels(i, sc, 32);
        atlas_upload(&fl_tex4[i], TB);
    }
}
#pragma GCC push_options
#pragma GCC optimize ("Os")   // (making the lots, rooms and the island: once a block, built small to leave memory for the world)
COLD void world_init(void) {
    nat_init();
    if (ram8) { Level *p = (Level *)xalloc(sizeof(Level) * NLVPOOL8); if (p) { lvpool = p; nlvpool = NLVPOOL8; xrelease(lvpool_small, sizeof lvpool_small); } }   // 8 MB: room for every storey anywhere (and the small pool goes back to the pot)
    for (int z = 0; z <= ZONE_N; z++) levels_clear(lvown[z]);
    soften_floors();
    for (int i = 0; i < NFLOORS; i++) {
        int sz = i == FL_WATER ? 16 : 8;
        floor_pixels(i, fl_soft[i], sz);
        fl_tex[i] = atlas_add(sz, sz, TB);
        if (FL_NO4(i)) { fl_tex4[i].tpage = 0; continue; }
        floor_pixels(i, fl_soft[i], 32);
        fl_tex4[i] = atlas_add(32, 32, TB);
    }
    for (int i = 0; i < NWP; i++) {
        const Tex *t = look_wp_tex(i);
        for (int y = 0; y < 24; y++) for (int x = 0; x < 8; x++) { u16 c = t->c[t->p[y & 7][x] - '0']; TB[y * 8 + x] = c ? c : 0x8000; }
        wp_tex[i] = atlas_add(8, 24, TB);
        wp_top[i] = look_wp_avg(i);
    }
    for (int i = 0; i < NWX; i++) {   // the KHLVH set is pre-shaded 12/16 for the left face: lift it back
#ifdef WALLS_DISC   // PS1: the finished 8 x 24 textures are the disc file WALLS.BIN (tools/make_walls.py, lift done): the indices and palettes (22.7 KB) are not in RAM
        if (i % 32 == 0) { int n = MIN(32, NWX - i); if (!audio_cd_part("WALLS.BIN", (u32)(i / 4), (n + 3) / 4, TB)) for (int k = 0; k < 32 * 256; k++) TB[k] = 0x4210; }   // (32 of them, 16 KB: the upper half exactly; a file that cannot be read leaves grey walls)
        wp_tex[NWP + i] = atlas_add(8, 24, TB + (i % 32) * 256);
#else
        for (int y = 0; y < 24; y++) for (int x = 0; x < 8; x++) {
            u16 c = wxPal[wxPalOff[i] + wxIdx[i][x][y]];
            int r = MIN(31, C_R(c) * 16 / 12), g = MIN(31, C_G(c) * 16 / 12), b = MIN(31, C_B(c) * 16 / 12);
            u16 o = RGB(r, g, b); TB[y * 8 + x] = o ? o : 0x8000;
        }
        wp_tex[NWP + i] = atlas_add(8, 24, TB);
#endif
        wp_top[NWP + i] = wxAvg[i];
    }
    for (int i = 0; i < NWPNEW; i++) {
        const Tex *t = &newWp[i]; u32 ar = 0, ag = 0, ab = 0;
        for (int y = 0; y < 24; y++) for (int x = 0; x < 8; x++) { u16 c = t->c[t->p[y & 7][x] - '0']; TB[y * 8 + x] = c ? c : 0x8000; }
        for (int k = 0; k < 4; k++) { ar += C_R(t->c[k]); ag += C_G(t->c[k]); ab += C_B(t->c[k]); }
        wp_tex[NWP + NWX + i] = atlas_add(8, 24, TB);
        wp_top[NWP + NWX + i] = RGB(ar / 4, ag / 4, ab / 4);
    }
    // Recessed pane, sky reflection, lower sill. Preserve the existing
    // eight-by-eight footprint and the separate clear/frosted window light.
    static const u16 pane[] = {
        RGB(8,13,18), RGB(12,19,24), RGB(15,23,28), RGB(22,28,31),
        RGB(25,24,21), RGB(17,16,16)
    };
    static const char glass[64] = "55555555" "50233210" "50332120" "53221230"
                                  "52212320" "51123210" "50122110" "44444444";
    for (int i = 0; i < 64; i++) TB[i] = pane[glass[i]-'0'];
    glass_tex = atlas_add(8, 8, TB);
}

// ---- BORE's map builders ----
__attribute__((noinline)) static void gBox(int x0, int y0, int x1, int y1, int fl) { for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) floorMap[y][x] = (u8)fl; }
__attribute__((noinline)) static void gRoom(int x0, int y0, int x1, int y1, int fl, int wp) {
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { floorMap[y][x] = (u8)fl;
        if (x == x0 || x == x1 || y == y0 || y == y1) { lifeMap[y][x] = 'W'; wallMap[y][x] = (u8)wp; } }
}
__attribute__((noinline)) static void gLine(int x0, int y0, int x1, int y1, char c, int wp) { for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { lifeMap[y][x] = c; wallMap[y][x] = (u8)wp; } }
// ---- ONE definition of road, kerb and plot (the generator, the clean-up, the test hooks and the ports all ask this) ----
// A block's street strip is its tiles 0..BM_LOT0-1 along the top (bit 0 of its road bits) and down the left (bit 1); in a town the pavement
// is the row and the column at BM_LOT0; everything else is the plot (a lot, a yard, open country). A river block's bridge is road too. The roads
// are the map's own bits (blk_roads, with the big places' inner streets gone), never read back from what was painted. Nothing stands on a road:
// street_purge takes off whatever a generator (or a kept tile) left on one, once, after every block.
typedef struct { u8 x0, y0, x1, y1; } RR;   // a rectangle of a block's tiles, inclusive
__attribute__((noinline)) static int road_rects(int rd, int rv, RR *r) {   // the street(s) of a block: its road bits' strips, and a river block's bridge (the lot_river asphalt)
    int n = 0;
    if (rd & 1) { r[n].x0 = 0; r[n].y0 = 0; r[n].x1 = BM_BLK - 1; r[n++].y1 = BM_LOT0 - 1; }
    if (rd & 2) { r[n].x0 = 0; r[n].y0 = 0; r[n].x1 = BM_LOT0 - 1; r[n++].y1 = BM_BLK - 1; }
    if (rd & 4) { r[n].x0 = 0; r[n].y0 = 0; r[n].x1 = BM_LOT0 - 1; r[n++].y1 = BM_LOT0 - 1; }   // (bit 4, version 7: the corner where the heart's last streets turn)
    if (rv == 1) { r[n].x0 = 0; r[n].y0 = BM_LOT0 + 2; r[n].x1 = BM_LOT0 - 1; r[n++].y1 = BM_LOT0 + 8; }
    if (rv == 2) { r[n].x0 = BM_LOT0 + 2; r[n].y0 = 0; r[n].x1 = BM_LOT0 + 8; r[n++].y1 = BM_LOT0 - 1; }
    return n;
}
#if defined(BORE_DC) || defined(ROAD_AUDIT)
static int tile_class(int rd, int town, int rv, int lx, int ly) {   // TC_ROAD, TC_KERB (the town's pavement row and column) or TC_PLOT
    RR r[4]; int n = road_rects(rd, rv, r);
    for (int i = 0; i < n; i++) if (lx >= r[i].x0 && lx <= r[i].x1 && ly >= r[i].y0 && ly <= r[i].y1) return TC_ROAD;
    if (town && ((ly == BM_LOT0 && lx >= BM_LOT0) || (lx == BM_LOT0 && ly >= BM_LOT0))) return TC_KERB;
    return TC_PLOT;
}
#endif
static int gcur_ox, gcur_oy, gcur_n; static RR gcur_r[4];   // the block being made (gen_block0): its origin and its street rectangles (none: outside a block)
static void gPut(int x, int y, char c) { lifeMap[y][x] = c; }
__attribute__((noinline)) static void gFree(int x, int y, char c) { if (x >= 0 && y >= 0 && x < MW && y < MH && lifeMap[y][x] == '.') lifeMap[y][x] = c; }

// THE MAN BASE gets an upstairs: stairs in the crate room rise to a bedroom over its north-east corner (shows off the storeys)
static void gUpstairs(void) {
    const int x0 = 10, y0 = 2, x1 = 17, y1 = 9, sx = 15, sy = 7;
    lifeMap[sy][sx] = '|';                                          // the stairs, rising to the north
    Level *U = lv_need(0); if (!U) return;
    for (int j = y0; j <= y1; j++) for (int i = x0; i <= x1; i++) {
        U->map[j][i] = (i == x0 || i == x1 || j == y0 || j == y1) ? 'W' : '.'; U->fl[j][i] = 6; U->wp[j][i] = (u8)(NWP + 12);
    }
    U->map[y0][13] = 'E'; U->map[y0][15] = 'E'; U->map[5][x1] = 'E'; U->map[y1][12] = 'E';
    U->map[sy][sx] = ' ';                                           // the stairwell
    U->map[4][12] = 'S'; U->map[3][16] = 'b'; U->map[7][11] = 'l'; U->map[3][11] = 'C';
    roof_dirty = 1;
}
COLD void world_gen(void) {
    ao_dirty = 1;   // THE MAN BASE, as the GBA game lays it out (mapGen)
    for (int y = 0; y < MH; y++) { for (int x = 0; x < MW; x++) { lifeMap[y][x] = '.'; floorMap[y][x] = FL_GRASS; wallMap[y][x] = 0; } lifeMap[y][MW] = 0; }
    gLine(0, 0, MW - 1, 0, 'w', 13); gLine(0, MH - 1, MW - 1, MH - 1, 'w', 13); gLine(0, 0, 0, MH - 1, 'w', 13); gLine(MW - 1, 0, MW - 1, MH - 1, 'w', 13);
    gBox(9, 18, 9, 21, FL_PAVING); gBox(9, 20, 21, 20, FL_PAVING); gBox(18, 10, 21, 10, FL_PAVING); gBox(18, 13, 21, 13, FL_PAVING);   // paths from the doors
    gBox(1, 18, 8, 19, FL_SOIL); gBox(19, 2, 21, 8, FL_SOIL);                                                                  // flower beds
    gFree(3, 19, 'p'); gFree(6, 19, 'p'); gFree(20, 4, 'p'); gFree(20, 7, 'p'); gFree(2, 18, 'Z'); gFree(7, 18, 'Z');
    // HOUSE: peach wallpaper, beige carpet, lino kitchen, pink-tile bathroom
    gRoom(2, 2, 17, 17, 1, NWP + 42); gBox(11, 11, 16, 16, 3);
    gRoom(2, 2, 9, 9, 5, NWP + 64); gPut(6, 9, 'D'); gPut(3, 3, 'T');
    gPut(9, 17, 'D'); gPut(17, 13, 'D');
    gPut(16, 11, 'F'); gPut(16, 12, 'F'); gPut(12, 4, '#'); gPut(13, 4, '#'); gPut(12, 5, '#'); gPut(13, 5, '#');
    gPut(5, 12, 'P'); gPut(7, 14, 'B');
    gPut(8, 3, 'H'); gPut(4, 16, 'S'); gPut(3, 11, 'C');
    gPut(3, 10, 'V'); gPut(5, 10, 'G'); gPut(3, 13, 'U'); gPut(6, 12, 'Q'); gPut(8, 12, 'I');
    gFree(9, 12, 'R'); gFree(9, 14, 'A');
    gFree(12, 14, 'v'); gFree(14, 16, 'h'); gFree(14, 15, 't'); gFree(15, 16, 'h'); gFree(11, 16, 'p'); gFree(16, 14, 'y'); gFree(16, 15, 'c');   // BORE 2: the home pack moves in
    // FACTORY
    gRoom(22, 2, 37, 19, 8, NWP + 53); gBox(23, 10, 36, 11, 10); gBox(23, 14, 27, 18, 9); gBox(30, 3, 36, 8, 12);
    gPut(29, 19, 'D'); gPut(22, 10, 'D'); gPut(37, 10, 'D');
    gLine(24, 13, 29, 13, '=', 8);
    gPut(25, 4, '#'); gPut(26, 4, '#'); gPut(25, 5, '#'); gPut(26, 5, '#'); gPut(31, 15, '#'); gPut(32, 15, '#'); gPut(31, 16, '#'); gPut(32, 16, '#'); gPut(34, 5, '#'); gPut(34, 6, '#');
    gPut(33, 17, 'x');
    // RAIL PARK
    gBox(2, 22, 37, 37, 7); gBox(2, 28, 37, 29, 12);   // the rail park stays concrete
    gLine(3, 24, 10, 24, '=', 0); gLine(3, 31, 10, 31, '=', 0); gLine(3, 35, 10, 35, '=', 0);
    gLine(29, 24, 36, 24, '=', 0); gLine(29, 31, 36, 31, '=', 0); gLine(29, 35, 36, 35, '=', 0);
    gLine(16, 28, 23, 28, '=', 0); gLine(16, 33, 23, 33, '=', 0);
    gPut(5, 26, '#'); gPut(6, 26, '#'); gPut(5, 27, '#'); gPut(6, 27, '#'); gPut(8, 33, '#'); gPut(9, 33, '#'); gPut(8, 34, '#'); gPut(9, 34, '#');
    gPut(31, 26, '#'); gPut(32, 26, '#'); gPut(31, 27, '#'); gPut(32, 27, '#'); gPut(34, 33, '#'); gPut(35, 33, '#'); gPut(34, 34, '#'); gPut(35, 34, '#');
    gPut(14, 24, '#'); gPut(15, 24, '#'); gPut(14, 25, '#'); gPut(15, 25, '#'); gPut(24, 25, '#'); gPut(25, 25, '#'); gPut(24, 26, '#'); gPut(25, 26, '#');
    gLine(12, 21, 27, 21, 'w', 13);
    gPut(16, 30, '4'); gPut(21, 30, '2');
    gPut(17, 22, '5'); gPut(18, 22, '5');
    gPut(13, 33, 'L'); gPut(14, 33, 'L'); gPut(15, 33, 'L'); gPut(25, 33, 'N'); gPut(26, 33, 'N');
    gFree(18, 30, 'X'); gFree(19, 30, 'X'); gFree(18, 31, '9'); gFree(19, 31, '9');
    gFree(13, 31, 'O'); gFree(13, 32, 'O'); gFree(14, 31, 'O'); gFree(26, 30, 'O'); gFree(26, 31, 'O');
    for (int x = 16; x <= 21; x++) gFree(x, 35, 'J');
    gFree(13, 22, 'Z'); gFree(14, 22, 'Z'); gFree(25, 22, 'Z'); gFree(26, 22, 'Z');
    gFree(21, 24, 'K'); gFree(13, 23, 'Y'); gFree(26, 23, 'Y');
    for (int x = 17; x <= 20; x++) gFree(x, 26, 'M');
    gFree(20, 37, 'a'); gFree(4, 36, 'k');
    gBox(9, 22, 9, 23, FL_PAVING); gPut(10, 23, '+');                                   // the bus stop at the end of the path
    levels_clear(UP); gUpstairs();
}

static int bk_on, bk_slot;   // the live lot, kept in a free storey slot while the creator's studio is shown (a storey is the same size as a lot)
int world_backup(void) {
    if (bk_on) return 1;
    int s = 0; while (s < nlvpool && lvbusy[s]) s++;
    if (s == nlvpool) return 0;                                  // (every slot holds a storey: no studio now)
    Level *L = &lvpool[s]; lvbusy[s] = 1; bk_slot = s;
    memcpy(L->map, lifeMap, sizeof L->map); memcpy(L->fl, floorMap, sizeof L->fl); memcpy(L->wp, wallMap, sizeof L->wp);
    bk_on = 1; UP = lvown[ZONE_N]; levels_clear(UP);
    return 1;
}
void world_restore(void) {
    ao_dirty = 1; roof_dirty = 1; if (!bk_on) return; levels_clear(lvown[ZONE_N]); UP = lvown[world_zone];
    const Level *L = &lvpool[bk_slot];
    memcpy(lifeMap, L->map, sizeof L->map); memcpy(floorMap, L->fl, sizeof L->fl); memcpy(wallMap, L->wp, sizeof L->wp);
    lvbusy[bk_slot] = 0; bk_on = 0; }
void world_gen_studio(void) {
    ao_dirty = 1;   // a 9x9 parlour: the creator's stage
    for (int y = 0; y < MH; y++) { for (int x = 0; x < MW; x++) { lifeMap[y][x] = '.'; floorMap[y][x] = 4; wallMap[y][x] = 0; } lifeMap[y][MW] = 0; }
    gRoom(0, 0, 8, 8, 1, NWP + 64);                                            // a light, airy room: beige carpet, pale walls
    gPut(2, 8, 'E'); gPut(6, 8, 'E'); gPut(0, 3, 'E'); gPut(8, 5, 'E');         // windows on the wall behind the Bore and the sides
    gPut(1, 1, 'i'); gPut(7, 1, 'l'); gPut(1, 7, 'p'); gPut(7, 7, 'p'); gPut(4, 1, 'b');
    gPut(4, 4, 'r'); gPut(4, 5, 'P'); gPut(6, 6, 'B');
    gPut(6, 1, 'V'); gPut(2, 1, 'c'); gPut(7, 4, 'C'); gPut(1, 4, 'l');
}
// ---- the zones ----
int world_zone = ZONE_HOME;
static const char *const zoneNm[ZONE_N] = { "THE MAN BASE", "CASTAWAY ISLAND", "STRANGE TOWN", "SAN BOREAS" };
const char *world_zone_name(int z) { return zoneNm[z % ZONE_N]; }
// ---- the places you are away from (THE MAN BASE, the island, the town), kept packed: the very bytes the save writes for them ----
// (SAN BOREAS needs no copy: its window is built from the generator.) A place that will not pack into what is left goes, as it is,
// into a free storey slot instead.
#define ZPACK (28 * 1024)
static u8 zpack[ZPACK]; static u16 zp_off[ZONE_CITY], zp_len[ZONE_CITY]; static u8 zp_made[ZONE_CITY]; static s8 zp_slot[ZONE_CITY] = { -1, -1, -1 };
int world_zone_lost;   // a place that could not be kept (no room at all): main says so
static int pb_zused(void);   // (the properties' tiles, kept at the top of zpack on a 2 MB machine: below)
static int zp_used(void) { int u = 0; for (int i = 0; i < ZONE_CITY; i++) if (zp_slot[i] < 0) u += zp_len[i]; return u; }
static void zone_drop(int z) {
    if (zp_slot[z] >= 0) { lvbusy[zp_slot[z]] = 0; zp_slot[z] = -1; }
    else if (zp_len[z]) {
        int o = zp_off[z], n = zp_len[z]; memmove(zpack + o, zpack + o + n, (size_t)(zp_used() - o - n));
        for (int i = 0; i < ZONE_CITY; i++) if (i != z && zp_slot[i] < 0 && zp_len[i] && zp_off[i] > o) zp_off[i] = (u16)(zp_off[i] - n);
    }
    zp_len[z] = 0; zp_made[z] = 0;
}
static void zone_keep(int z) {   // the live tiles into the keep
    zone_drop(z);
    int u = zp_used(), Z = ZPACK - pb_zused(), a = rle_pack(lifeMap, MH * (MW + 1), zpack + u, Z - u), b = -1, c = -1;   // (the properties' keep is at the top: below it)
    if (a >= 0) b = rle_pack(floorMap, MH * MW, zpack + u + a, Z - u - a);
    if (b >= 0) c = rle_pack(wallMap, MH * MW, zpack + u + a + b, Z - u - a - b);
    if (c >= 0) { zp_off[z] = (u16)u; zp_len[z] = (u16)(a + b + c); zp_made[z] = 1; return; }
    int sl = 0; while (sl < nlvpool && lvbusy[sl]) sl++;
    if (sl == nlvpool) { world_zone_lost = 1; return; }
    Level *L = &lvpool[sl]; lvbusy[sl] = 1; zp_slot[z] = (s8)sl; zp_made[z] = 1;
    memcpy(L->map, lifeMap, sizeof L->map); memcpy(L->fl, floorMap, sizeof L->fl); memcpy(L->wp, wallMap, sizeof L->wp);
}
static void zone_restore(int z) {
    if (zp_slot[z] >= 0) { const Level *L = &lvpool[zp_slot[z]]; memcpy(lifeMap, L->map, sizeof L->map); memcpy(floorMap, L->fl, sizeof L->fl); memcpy(wallMap, L->wp, sizeof L->wp); return; }
    const u8 *in = zpack + zp_off[z];
    in += rle_unpack(in, lifeMap, MH * (MW + 1)); in += rle_unpack(in, floorMap, MH * MW); rle_unpack(in, wallMap, MH * MW);
}

static void gCircle(int cx, int cy, int r, int fl) { for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r) floorMap[y][x] = (u8)fl; }
static u32 wsalt;                                     // (the save's seed: below)
// ---- CASTAWAY ISLAND: a new one every life, filling the sea: a coast that wanders, beaches, meadows, jungle, rocky hills, a pond,
// an islet out at sea that only a raft reaches, and eight secrets hidden round it (island.c) ----
static int isl_ang(int dy, int dx) {   // the angle of (dx, dy), 4096 a turn (rough, and smooth: enough for a coastline)
    if (!dx && !dy) return 0;
    int ax = ABS(dx), ay = ABS(dy), a = ax >= ay ? ay * 512 / ax : 1024 - ax * 512 / ay;
    if (dx < 0) a = 2048 - a;
    if (dy < 0) a = 4096 - a;
    return a & 4095;
}
static int isl_noise(int x, int y, u32 s) {   // 0..255: value noise on a 10-tile grid
    int gx = x / 10, gy = y / 10, fx = x % 10, fy = y % 10;
    int a = (int)(bm_hash(gx, gy, s) & 255), b = (int)(bm_hash(gx + 1, gy, s) & 255), c = (int)(bm_hash(gx, gy + 1, s) & 255), d = (int)(bm_hash(gx + 1, gy + 1, s) & 255);
    int top = a * (10 - fx) + b * fx, bot = c * (10 - fx) + d * fx;
    return (top * (10 - fy) + bot * fy) / 100;
}
static int isl_cx, isl_cy;                            // (the islet's middle)
static int isl_main(int x, int y) { return (x - isl_cx) * (x - isl_cx) + (y - isl_cy) * (y - isl_cy) > 81; }   // on the main island, not out on the islet
static int isl_by_water(int x, int y) { for (int k = 0; k < 4; k++) { int a = x + (k == 0) - (k == 1), b = y + (k == 2) - (k == 3); if (a < 0 || b < 0 || a >= MW || b >= MH || floorMap[b][a] == FL_WATER) return 1; } return 0; }
static int isl_open(int x, int y, int r) {   // dry land with nothing on it, nothing within r tiles either (and not on a path)
    if (x < 2 || y < 2 || x >= MW - 2 || y >= MH - 2) return 0;
    for (int j = y - r; j <= y + r; j++) for (int i = x - r; i <= x + r; i++) {
        if (i < 0 || j < 0 || i >= MW || j >= MH) return 0;
        if (lifeMap[j][i] != '.') return 0;
    }
    return floorMap[y][x] != FL_WATER && floorMap[y][x] != FL_PAVING;
}
static int isl_pick(u32 s, int want_sand, int far_x, int far_y, int mind, int *ox, int *oy) {   // somewhere open: on a beach (want_sand 1) or inland (0), far enough from (far_x, far_y)
    for (int t = 0; t < 600; t++) {
        u32 h = bm_hash(t, (int)s, wsalt ^ 0x15u); int x = 4 + (int)(h % (MW - 8)), y = 4 + (int)((h >> 12) % (MH - 8));
        if (!isl_open(x, y, 1) || (floorMap[y][x] == FL_SAND) != want_sand || !isl_main(x, y)) continue;
        if ((x - far_x) * (x - far_x) + (y - far_y) * (y - far_y) < mind * mind) continue;
        *ox = x; *oy = y; return 1;
    }
    return 0;
}
// CREATE A WORLD's island dials (1 1 1 1: the island as it always was)
int isl_size = 2, isl_wild = 1, isl_jungle = 1, isl_rocks = 1;
void isl_dials_default(void) { isl_size = 2; isl_wild = isl_jungle = isl_rocks = 1; }
static int isl_amp[3], isl_ph[3];
static void isl_coast_init(u32 S) {
    static const u8 wk[3] = { 6, 12, 20 };   // COAST: SMOOTH, WAVY, WILD (twelfths of the waves)
    for (int k = 0; k < 3; k++) { u32 h = bm_hash(k, 7, S); isl_amp[k] = ((int)(h % 40u) + (k ? 16 : 32)) * wk[isl_wild % 3] / 12; isl_ph[k] = (int)((h >> 10) & 4095); }
}
static int isl_land(int x, int y) {   // 0 sea, 1 sand, 2 inland (the main island's coast only)
    static const u8 r0[5] = { 15, 22, 29, 34, 37 }, rmin[5] = { 12, 16, 22, 27, 32 }, rmax[5] = { 19, 27, 35, 38, 39 };   // SIZE: VERY SMALL .. VERY BIG
    static const u8 frq[3] = { 2, 3, 5 };
    int z = isl_size % 5, dx = x - MW / 2, dy = y - MH / 2, a = isl_ang(dy, dx), d = 0;
    { int q = dx * dx + dy * dy; while ((d + 1) * (d + 1) <= q) d++; }
    int R = r0[z] * 16; for (int k = 0; k < 3; k++) R += (isl_amp[k] * isin((frq[k] * a + isl_ph[k]) & 4095)) >> 12;
    R = CLAMP(R, rmin[z] * 16, rmax[z] * 16);
    if (d * 16 >= R) return 0;
    return d * 16 >= R - 3 * 16 ? 1 : 2;
}
static const u8 isl_rock_at[3] = { 205, 178, 150 }, isl_jung_at[3] = { 160, 120, 80 };   // HILLS and JUNGLE: LESS, SOME, MORE
void world_isl_preview(u32 seed, u16 *px) {   // the castaway's island for that seed, from above, 128 x 128 (CREATE A WORLD's map)
    u32 S = seed * 2654435761u + 0x15ADu;
    isl_coast_init(S);
    int corner = (int)(S >> 5) & 3, ix = (corner & 1) ? MW - 12 : 11, iy = (corner & 2) ? MH - 12 : 11;
    for (int Y = 0; Y < 128; Y++) for (int X = 0; X < 128; X++) {
        int x = X * MW / 128, y = Y * MH / 128, q = (x - ix) * (x - ix) + (y - iy) * (y - iy);
        int l = (x < 1 || y < 1 || x >= MW - 1 || y >= MH - 1 || q < 100) ? 0 : isl_land(x, y);
        if (q <= 25) l = q <= 6 ? 2 : 1;
        u16 c = RGB(4, 12, 22);
        if (l == 1) c = RGB(27, 25, 17);
        else if (l == 2) c = isl_noise(x, y, S ^ 0xA11u) > isl_rock_at[isl_rocks % 3] ? RGB(16, 16, 15) : isl_noise(x, y, S ^ 0x77u) > isl_jung_at[isl_jungle % 3] ? RGB(4, 13, 5) : RGB(11, 20, 8);
        px[Y * 128 + X] = c | 0x8000;
    }
}
COLD void world_gen_island(void) {
    nhomes[ZONE_ISLAND] = 0;
    ao_dirty = 1;
    u32 S = wsalt * 2654435761u + 0x15ADu;
    for (int y = 0; y < MH; y++) { for (int x = 0; x < MW; x++) { lifeMap[y][x] = '.'; floorMap[y][x] = FL_WATER; wallMap[y][x] = 0; } lifeMap[y][MW] = 0; }
    // the islet's corner, and the main island's coast: a radius that wanders with the angle (three waves, of random size and phase)
    int corner = (int)(S >> 5) & 3, ix = (corner & 1) ? MW - 12 : 11, iy = (corner & 2) ? MH - 12 : 11;
    isl_cx = ix; isl_cy = iy;
    isl_coast_init(S);
    for (int y = 1; y < MH - 1; y++) for (int x = 1; x < MW - 1; x++) {
        int l = isl_land(x, y);
        if (!l) continue;
        if ((x - ix) * (x - ix) + (y - iy) * (y - iy) < 10 * 10) continue;   // (the sea round the islet)
        floorMap[y][x] = l == 1 ? FL_SAND : FL_GRASS;
    }
    for (int y = 1; y < MH - 1; y++) for (int x = 1; x < MW - 1; x++)   // what the land is: meadow, jungle, rocky hills
        if (floorMap[y][x] == FL_GRASS && isl_noise(x, y, S ^ 0xA11u) > isl_rock_at[isl_rocks % 3]) floorMap[y][x] = FL_ROCK;
    {   // the pond, inland: fresh water, and a spring beside it
        int px = MW / 2 + (int)(bm_hash(1, 2, S) % 17u) - 8, py = MH / 2 - 6 - (int)(bm_hash(3, 4, S) % 6u);
        for (int y = py - 3; y <= py + 3; y++) for (int x = px - 4; x <= px + 4; x++) if ((x - px) * (x - px) * 9 + (y - py) * (y - py) * 16 <= 144 && floorMap[y][x] != FL_SAND) floorMap[y][x] = FL_WATER;
        if (floorMap[py + 3][px] != FL_WATER) lifeMap[py + 3][px] = '0';
    }
    // the islet: sand round a little grass, palms, and the golden idol in the middle of it
    for (int y = iy - 5; y <= iy + 5; y++) for (int x = ix - 5; x <= ix + 5; x++) {
        int q = (x - ix) * (x - ix) + (y - iy) * (y - iy); if (q <= 25) floorMap[y][x] = q <= 6 ? FL_GRASS : FL_SAND; }
    lifeMap[iy][ix] = CH_GOLD; lifeMap[iy - 2][ix - 2] = 'g'; lifeMap[iy + 2][ix + 3] = 'g'; lifeMap[iy - 3][ix + 2] = 'g';
    {   // where a raft goes: from the island's beach nearest the islet, to the islet's beach nearest that
        int bd = 1 << 30, dx_ = MW / 2, dy_ = MH / 2;
        for (int y = 2; y < MH - 2; y++) for (int x = 2; x < MW - 2; x++) {
            if (floorMap[y][x] != FL_SAND || (x - ix) * (x - ix) + (y - iy) * (y - iy) <= 36) continue;
            int q = (x - ix) * (x - ix) + (y - iy) * (y - iy); if (q < bd) { bd = q; dx_ = x; dy_ = y; } }
        isl_dock_x = (u8)dx_; isl_dock_y = (u8)dy_; bd = 1 << 30;
        for (int y = iy - 5; y <= iy + 5; y++) for (int x = ix - 5; x <= ix + 5; x++) {
            if (floorMap[y][x] != FL_SAND || lifeMap[y][x] != '.') continue;
            int q = (x - dx_) * (x - dx_) + (y - dy_) * (y - dy_); if (q < bd) { bd = q; isl_islet_x = (u8)x; isl_islet_y = (u8)y; } }
    }
    // the way in: a jetty off the south shore, the boat at its end; the camp at its foot
    int jx = MW / 2, js = MH - 2; while (js > MH / 2 && floorMap[js][jx] == FL_WATER) js--;
    gBox(jx, js + 1, jx + 1, js + 4, FL_PAVING); gPut(jx, js + 5, '@'); gPut(jx, js + 6, '.'); floorMap[js + 5][jx] = FL_WATER;
    gPut(jx + 1, js + 4, CH_FISH);                                          // (fishing off the end of the jetty)
    int cx = jx, cy = js - 5; isl_fire_x = (u8)cx; isl_fire_y = (u8)cy;
    for (int y = cy - 3; y <= cy + 4; y++) for (int x = cx - 5; x <= cx + 5; x++) if (floorMap[y][x] == FL_WATER || floorMap[y][x] == FL_ROCK) floorMap[y][x] = FL_SAND;   // (dry ground for the camp)
    gBox(jx, cy + 2, jx, js, FL_PAVING);                                    // (a path down to the jetty)
    gPut(cx, cy, 's'); gPut(cx - 2, cy - 1, 'z'); gPut(cx + 3, cy - 2, '&'); gPut(cx - 1, cy + 1, '%'); gPut(cx + 1, cy + 1, '%');
    gPut(cx - 3, cy + 2, 'a'); gPut(jx + 1, cy + 3, 'P');
    island_homes(3);                                                        // the islanders' huts
    int sx, sy;                                                             // the secrets
    if (isl_pick(S ^ 1, 1, cx, cy, 30, &sx, &sy)) lifeMap[sy][sx] = CH_BOTTLE;
    if (isl_pick(S ^ 2, 0, cx, cy, 22, &sx, &sy) && lifeMap[sy][sx + 1] == '.') { lifeMap[sy][sx] = '*'; lifeMap[sy][sx + 1] = CH_DIG; }
    {   // the tiki idol: the thickest jungle
        int best = -1, bx = -1, by = -1;
        for (int y = 4; y < MH - 4; y++) for (int x = 4; x < MW - 4; x++) if (floorMap[y][x] == FL_GRASS && isl_open(x, y, 1) && isl_main(x, y)) {
            int n = isl_noise(x, y, S ^ 0x77u); if (n > best) { best = n; bx = x; by = y; } }
        if (bx >= 0) lifeMap[by][bx] = CH_IDOL;
    }
    {   // the wreck: on a beach by the water, as far east or west as the island goes
        int bx = -1, by = -1, bd = -1;
        for (int y = 6; y < MH - 6; y++) for (int x = 2; x < MW - 2; x++) if (floorMap[y][x] == FL_SAND && isl_by_water(x, y) && isl_open(x, y, 1) && ABS(y - cy) > 8 && isl_main(x, y)) {
            int d = ABS(x - MW / 2); if (d > bd) { bd = d; bx = x; by = y; } }
        if (bx >= 0) lifeMap[by][bx] = CH_WRECK;
    }
    for (int k = 0; k < ISL_SHELLS; k++) if (isl_pick(S ^ (0x50u + k), 1, cx, cy, 6, &sx, &sy)) lifeMap[sy][sx] = CH_SHELL;
    if (isl_pick(S ^ 3, 0, cx, cy, 24, &sx, &sy) && isl_open(sx + 1, sy, 1)) { lifeMap[sy][sx] = 'z'; lifeMap[sy][sx + 1] = CH_JOURNAL; }   // the hermit's old camp
    for (int k = 0; k < 2; k++) {   // two more fishing spots, on beaches
        for (int t = 0; t < 400; t++) { u32 h = bm_hash(t, 90 + k, S); int x = 3 + (int)(h % (MW - 6)), y = 3 + (int)((h >> 12) % (MH - 6));
            if (floorMap[y][x] == FL_SAND && isl_by_water(x, y) && isl_open(x, y, 1) && isl_main(x, y) && (x - cx) * (x - cx) + (y - cy) * (y - cy) > 64) { lifeMap[y][x] = CH_FISH; break; } }
    }
    // the jetty is planks; the paths (the camp's, the huts') are trodden earth
    for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) if (floorMap[y][x] == FL_PAVING) floorMap[y][x] = (x >= jx && x <= jx + 1 && y > js) ? 4 : FL_SOIL;
    // the trees, the bushes and the rocks, on the ground that is left (never touching anything built, or a path)
    for (int y = 2; y < MH - 2; y++) for (int x = 2; x < MW - 2; x++) {
        int f = floorMap[y][x];
        if (f == FL_WATER || f == FL_PAVING || f == FL_SOIL || f == 4 || !isl_open(x, y, 1)) continue;
        if (ABS(x - cx) <= 6 && y >= cy - 4 && y <= cy + 5) continue;        // (the camp)
        if (ABS(x - isl_dock_x) <= 1 && ABS(y - isl_dock_y) <= 1) continue; // (the raft's beach)
        int r = (int)(bm_hash(x, y, S ^ 0x7EEu) % 1000u), jungle = isl_noise(x, y, S ^ 0x77u) > isl_jung_at[isl_jungle % 3];
        char c = 0;
        if (f == FL_SAND) c = r < 60 ? 'g' : 0;
        else if (f == FL_ROCK) c = r < 110 ? '*' : r < 150 ? '6' : 0;
        else if (jungle) c = r < 80 ? 'g' : r < 170 ? '3' : r < 215 ? CH_BUSH : 0;
        else c = r < 30 ? '3' : r < 62 ? CH_BUSH : 0;
        if (c) lifeMap[y][x] = c;
    }
}
COLD void world_gen_town(void) {   // Strange Town: a desert main street with a diner, a trailer, the lab and work
    nhomes[ZONE_TOWN] = 0;
    for (int y = 0; y < MH; y++) { for (int x = 0; x < MW; x++) { lifeMap[y][x] = '.'; floorMap[y][x] = FL_SAND; wallMap[y][x] = 0; } lifeMap[y][MW] = 0; }
    gLine(0, 0, MW - 1, 0, 'w', 13); gLine(0, MH - 1, MW - 1, MH - 1, 'w', 13); gLine(0, 0, 0, MH - 1, 'w', 13); gLine(MW - 1, 0, MW - 1, MH - 1, 'w', 13);
    gBox(1, 18, 38, 21, FL_PAVING);                                         // main street
    gBox(5, 5, 12, 9, FL_ROCK); gBox(30, 28, 37, 35, FL_ROCK);
    // the DINER: lino floor, a counter, tables and chairs, a fridge, a toilet
    gRoom(4, 10, 15, 17, 3, NWP + 53); gPut(9, 17, 'D'); gPut(10, 17, 'D');
    gPut(5, 11, 'F'); gPut(6, 11, 'y'); gPut(7, 11, 'y'); gPut(8, 11, 'c'); gPut(14, 11, 'T'); gPut(13, 11, 'R');
    gPut(6, 14, 't'); gPut(5, 14, 'h'); gPut(7, 14, 'h'); gPut(11, 14, 't'); gPut(10, 14, 'h'); gPut(12, 14, 'h'); gPut(14, 15, 'q');
    // the TRAILER: a tiny home across the street
    gRoom(20, 23, 27, 27, 1, NWP + 57); gPut(23, 23, 'D');
    gPut(21, 26, 'S'); gPut(26, 26, 'T'); gPut(26, 24, 'H'); gPut(21, 24, 'C'); gPut(24, 26, 'v');
    // the LAB (work): hazard floor, crates, the work marker, a security camera
    gRoom(29, 8, 38, 16, 10, NWP + 61); gPut(33, 16, 'D'); gBox(30, 9, 37, 15, 12);
    gPut(31, 10, '#'); gPut(32, 10, '#'); gPut(36, 10, 'Q'); gPut(34, 12, 'x'); gPut(30, 14, 'd'); gPut(31, 14, 'h'); gPut(37, 14, 'n');
    // out and about: cacti, rocks, a bus stop, benches, a phone
    static const u8 cacti[][2] = { {2,3},{16,4},{22,6},{26,3},{3,25},{8,30},{14,33},{24,34},{37,24},{18,28},{35,4} };
    for (unsigned i = 0; i < sizeof cacti / sizeof cacti[0]; i++) gFree(cacti[i][0], cacti[i][1], 'u');
    gFree(7, 7, '*'); gFree(10, 6, '*'); gFree(33, 31, '*'); gFree(35, 33, '*'); gFree(31, 30, '*');
    gPut(17, 22, '+'); gFree(15, 22, 'N'); gFree(19, 22, 'I'); gFree(28, 22, 'Z'); gFree(30, 22, 'Z');
    gPut(18, 24, 'P'); gFree(3, 22, 'a'); gFree(36, 22, 'k');
    town_homes(16);
}
// ================================================================== THE BUILDINGS (SAN BOREAS, the town, the island)
// Homes come in four kinds: the HOUSE (size, door, floors and wallpaper vary), the COTTAGE (one small room), TOWNHOUSES (two
// narrow homes under one roof line) and the TWO-STOREY house (a loft up the stairs). Every home is furnished for whoever lives in
// it: a couple gets one bed, roommates a bed each, kids bunk beds and a toy box, an old man an armchair, a radio and a chess
// table; an empty home has nothing but a FOR SALE sign out front. Then the places: shops (five kinds), diners, gyms, offices,
// inns, community pools, schools, arcades, parks, squares, skate plazas, empty lots and farms. All of it comes from the lot's
// own dice with the save's seed mixed in: a new life is a new world.
static u32 wsalt;                                     // the save's seed
static char TREE = '3';                               // what grows in the yards here: oaks, pines, palms, cacti
static unsigned city_h(int a, int b) { unsigned h = (unsigned)a * 374761393u + (unsigned)b * 668265263u + 12345u + wsalt * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
static void city_path(int dx, int dy, int ly) { gBox(dx, dy + 1, dx, MIN(ly + 12, MH - 2), FL_PAVING); }   // the path from a door to the street

// ---- who lives in the home being built (from the people of SAN BOREAS; elsewhere, somebody) ----
typedef struct { u8 adults, kids, teens, elders, couple, vacant, babies; } Occ;
static Occ occ_blk[12]; static int occ_on;            // the households of the block being made
static const Occ occ_any = { 2, 0, 0, 0, 1, 0, 0 };
static const Occ *occ_of(int unit) { return occ_on ? &occ_blk[unit % 12] : &occ_any; }
#include "lots.inc"   // the lot designer: styles, rooms, yards, places (built Os like the rest of the generators; also built by the host simulator, ports/host/lotsim)
#include "lots7.inc"   // world version 7: homes built from the town plan, lots turned to face north

// what stands on lot (i,j): the landmarks are fixed, the rest of the 5x5 grid is a hand-placed mix of homes so no two neighbours match
// ---- homes for the island and the town: the same generators, on free ground ----
static int area_free(int x0, int y0, int x1, int y1, int sand_only) {
    if (x0 < 2 || y0 < 2 || x1 > MW - 3 || y1 > MH - 3) return 0;
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        char c = lifeMap[y][x]; int f = floorMap[y][x];
        if (c != '.' && c != 'u' && c != '*' && c != 'g') return 0;     // bare ground, or a cactus / rock / palm we may clear
        if (f == FL_WATER || (sand_only && f != FL_SAND)) return 0;
    }
    return 1;
}
static void area_clear(int x0, int y0, int x1, int y1) { for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) lifeMap[y][x] = '.'; }
static void town_homes(int want) {   // lots on the 14-tile grid wherever the desert is empty: a random house, cottage, townhouse pair or two-storey on each
    for (int j = 0; j < 5 && nhomes[ZONE_TOWN] < want; j++) for (int i = 0; i < 5 && nhomes[ZONE_TOWN] < want; i++) {
        int lx = 3 + 14 * i, ly = 3 + 14 * j;
        if (!area_free(lx, ly, lx + 12, ly + 12, 1)) continue;
        area_clear(lx, ly, lx + 12, ly + 12);
        unsigned h = city_h(i * 11 + 3, j * 17 + 1); int t = (int)(h % 10);
        if (t < 3) city_house(lx, ly, h); else if (t < 5) city_cottage(lx, ly, h); else if (t < 8) city_town(lx, ly, h); else city_two(lx, ly, h);
    }
}
static int ring_clear(int x0, int y0, int x1, int y1) {   // no home wall in the one-tile ring round the box (so two homes never touch)
    for (int y = y0 - 1; y <= y1 + 1; y++) for (int x = x0 - 1; x <= x1 + 1; x++) {
        if (x < 0 || y < 0 || x >= MW || y >= MH) return 0;
        char c = lifeMap[y][x]; if (c == 'W' || c == 'D' || c == 'E') return 0;
    }
    return 1;
}
static void island_homes(int want) {   // cottages (with a plank path) where the island has room, clear of the camp
    for (int ly = 4; ly <= MH - 16 && nhomes[ZONE_ISLAND] < want; ly += 2) for (int lx = 4; lx <= MW - 16 && nhomes[ZONE_ISLAND] < want; lx += 2) {
        unsigned h = city_h(lx * 7 + 1, ly * 13 + 5) & ~(1u << 7);
        int x0 = lx + 3, y0 = ly + 3, x1 = lx + 9, y1 = ly + 9;
        if (ABS(lx + 6 - isl_islet_x) < 16 && ABS(ly + 6 - isl_islet_y) < 16) continue;   // (not out on the islet)
        if (!area_free(x0, y0, x1, y1, 0) || !ring_clear(x0, y0, x1, y1)) continue;   // dry bare ground, no neighbour touching
        area_clear(x0, y0, x1, y1);
        city_cottage(lx, ly, h);
        {   // an islander's hut: plank walls and floor
            static int wp = -1; if (wp < 0) { wp = 0; for (int i = 0; i < NWALLS; i++) if (!strcmp(world_wall_name(i), "WOOD PANEL")) wp = i; }
            for (int y = ly; y < ly + 13 && y < MH; y++) for (int x = lx; x < lx + 13 && x < MW; x++) {
                if (is_wall(lifeMap[y][x]) || lifeMap[y][x] == 'D') wallMap[y][x] = (u8)wp;
                else if (floorMap[y][x] < NFL) floorMap[y][x] = 4;
            }
        }
    }
}

// ================================================================== SAN BOREAS: the window
// The 80x80 map is a window of 5x5 blocks onto the open world, the player always in its middle block. Walk into the next block
// and the window moves a block that way: everything slides over (the map, the storeys, the homes, the people), and the row of
// blocks coming into view is built from the generator. A block you built on is kept aside when it leaves, and comes back as you
// left it.
static u8 gen_pend[WB][WB]; static int gen_npend;
static void gen_one(int wx,int wy);
static void ground_cache_note_local(int wx,int wy);
int world_wbx = -1, world_wby = -1;                    // the window's top-left block in the open world (-1: not made yet)
typedef struct { u16 bx, by; char map[BM_BLK][BM_BLK]; u8 fl[BM_BLK][BM_BLK], wp[BM_BLK][BM_BLK]; } EditBlk;
static EditBlk edit_small[12]; static EditBlk *edits = edit_small; static int nedit_max = 12, nedit, edit_next;
// the family's own lot (home.c buys it): which block, and where its house is. Its tiles, every storey, are kept with the properties' (below)
typedef struct { u16 bx, by; u8 used, fresh, lv, home; u8 hx0, hy0, hx1, hy1, hdx, hdy; } OwnBlk;
static OwnBlk own; static Occ own_occ;                 // (fresh: bought, not yet built: the generator makes it, furnished for the family)
#pragma GCC pop_options
static void edit_init(void) {
    if (ram8 && edits == edit_small) { EditBlk *e = (EditBlk *)xalloc(sizeof(EditBlk) * 1024); if (e) { edits = e; nedit_max = 1024; } }
    nedit = 0; edit_next = 0;
}
static EditBlk *edit_find(int bx, int by) { for (int i = 0; i < nedit; i++) if (edits[i].bx == bx && edits[i].by == by) return &edits[i]; return 0; }
COLD static void edit_save(int wx, int wy) {
    int bx = world_wbx + wx, by = world_wby + wy, ox = wx * BM_BLK, oy = wy * BM_BLK;
    EditBlk *e = edit_find(bx, by);
    if (!e) { if (nedit < nedit_max) e = &edits[nedit++]; else { e = &edits[edit_next]; edit_next = (edit_next + 1) % nedit_max; } }
    e->bx = (u16)bx; e->by = (u16)by;
    for (int y = 0; y < BM_BLK; y++) { memcpy(e->map[y], &lifeMap[oy + y][ox], BM_BLK); memcpy(e->fl[y], &floorMap[oy + y][ox], BM_BLK); memcpy(e->wp[y], &wallMap[oy + y][ox], BM_BLK); }
}
static int edit_load(int wx, int wy) {
    EditBlk *e = edit_find(world_wbx + wx, world_wby + wy); if (!e) return 0;
    int ox = wx * BM_BLK, oy = wy * BM_BLK;
    for (int y = 0; y < BM_BLK; y++) { memcpy(&lifeMap[oy + y][ox], e->map[y], BM_BLK); memcpy(&floorMap[oy + y][ox], e->fl[y], BM_BLK); memcpy(&wallMap[oy + y][ox], e->wp[y], BM_BLK); }
    return 1;
}
extern int world_stamp;
static void pb_touch(int mx, int my);
static void mark_dirty(int l,int mx,int my){
    if(world_zone==ZONE_CITY&&world_wbx>=0&&stream_tile_valid(mx,my,WB,BM_BLK)){
        int wx=mx/BM_BLK,wy=my/BM_BLK;
        // Never write an edit into a temporary grass placeholder.
        if(gen_pend[wy][wx])gen_one(wx,wy);
        if(l<=0)wdirty[wy][wx]=1;
    }
    if(l<=0){
        world_stamp++;
        if(world_zone==ZONE_CITY&&world_wbx>=0&&stream_tile_valid(mx,my,WB,BM_BLK))
            ground_cache_note_local(mx/BM_BLK,my/BM_BLK);
    }
    pb_touch(mx,my);
}
static int own_in_window(int *wx, int *wy) {
    if (!own.used || world_zone != ZONE_CITY || world_wbx < 0) return 0;
    int x = own.bx - world_wbx, y = own.by - world_wby;
    if (x < 0 || y < 0 || x >= WB || y >= WB) return 0;
    *wx = x; *wy = y; return 1;
}
// ---- the blocks the family owns: their home and their properties (home.c buys them). Each is the generator's block (furnished for
// the family when it is their new home; emptied, no sign, when it is a property) until something on it changes; from then on its
// tiles, every storey, are kept, packed row by row: on a 2 MB machine at the top of the zone keep (zpack), with 8 MB in a store of
// its own. Made again, it is the generator's block with the kept tiles laid over it. (No room: its ground floor goes with the other
// built-on blocks instead.)
#define NPB (8 + 2)                                     // (home.c's 8 properties, the home, and one more while moving)
typedef struct { u16 bx, by, len; u8 kept, touched, lv, pad; } PropBlk;
static PropBlk pb[NPB]; static int npb, pb_used;
static u8 *pbx; static int pbx_cap;                    // (8 MB: the store)
static const u8 *pb_src;                               // (an old save's home: its tiles laid out [storey][y][x], map, floors, walls)
static u8 *pb_end(void) { return pbx ? pbx + pbx_cap : zpack + ZPACK; }
static int pb_zused(void) { return pbx ? 0 : pb_used; }
static u8 *pb_at(int i) { int s = 0; for (int k = 0; k <= i; k++) s += pb[k].len; return pb_end() - s; }
COLD __attribute__((noinline)) static int pb_find(int bx, int by) { for (int i = 0; i < npb; i++) if (pb[i].bx == bx && pb[i].by == by) return i; return -1; }
static int pb_in(int wx, int wy) { return npb ? pb_find(world_wbx + wx, world_wby + wy) : -1; }
COLD static void pb_reset(void) {
    npb = 0; pb_used = 0;
    if (ram8 && !pbx) { pbx = (u8 *)xalloc(64 * 1024); if (pbx) pbx_cap = 64 * 1024; }
}
COLD static int pb_add(int bx, int by) { if (npb >= NPB) return -1; PropBlk *b = &pb[npb]; memset(b, 0, sizeof *b); b->bx = (u16)bx; b->by = (u16)by; return npb++; }
COLD __attribute__((noinline)) static void pb_remove(int i, int all) {   // its kept tiles let go (the ones kept after it slide up); all: the record too
    u8 *p = pb_at(i), *lo = pb_end() - pb_used; int n = pb[i].len;
    memmove(lo + n, lo, (size_t)(p - lo)); pb_used -= n; pb[i].len = 0; pb[i].kept = 0;
    if (all) { for (int k = i; k < npb - 1; k++) pb[k] = pb[k + 1]; npb--; }
}
COLD static int pb_xfer(PropBlk *b, u8 *buf, int cap, int wx, int wy, int unpack) {   // a block's every storey, packed row by row into buf (wx < 0:
    static u8 junk[BM_BLK];                                                              // from pb_src), or unpacked into the window. The length (-1: no room)
    int o = 0, ox = wx * BM_BLK, oy = wy * BM_BLK, N = NLEVELS * BM_BLK * BM_BLK;
    if (!unpack && wx >= 0) b->lv = 0;
    for (int k = 0; k < NLEVELS; k++) {
        int bit = k ? 1 << (k - 1) : 0, sm = MW + 1, s = MW; u8 *m, *f, *w; Level *L = 0;
        if (wx < 0) { if (bit && !(b->lv & bit)) continue; m = (u8 *)pb_src + k * BM_BLK * BM_BLK; f = m + N; w = f + N; sm = s = BM_BLK; }
        else {
            if (k && !(b->lv & bit)) {   // (packing, every storey looked over; unpacking, a storey with nothing of theirs is cleared)
                if (!(L = lv_get(k - 1))) continue;
                int any = 0; for (int y = oy; y < oy + BM_BLK; y++) for (int x = ox; x < ox + BM_BLK; x++) { if (unpack) { L->map[y][x] = ' '; L->fl[y][x] = L->wp[y][x] = 0; } any |= L->map[y][x] != ' '; }
                if (unpack || !any) continue;
            } else if (k) L = lv_need(k - 1);
            m = k ? (L ? (u8 *)&L->map[oy][ox] : junk) : (u8 *)&lifeMap[oy][ox]; f = k ? (L ? &L->fl[oy][ox] : junk) : &floorMap[oy][ox]; w = k ? (L ? &L->wp[oy][ox] : junk) : &wallMap[oy][ox];
            if (k && !L) sm = s = 0;
        }
        if (!unpack) b->lv |= (u8)bit;
        for (int j = 0; j < 3; j++) for (int y = 0; y < BM_BLK; y++) {
            u8 *p = j == 0 ? m + y * sm : (j == 1 ? f : w) + y * s;
            if (unpack) o += rle_unpack(buf + o, p, BM_BLK);
            else { int n = rle_pack(p, BM_BLK, buf + o, cap - o); if (n < 0) return -1; o += n; }
        }
    }
    if (unpack) roof_dirty = 1;
    return o;
}
static void edit_forget(int bx, int by) { EditBlk *e = edit_find(bx, by); if (e) e->bx = e->by = 0xFFFF; }
COLD static void pb_keep(int i, int wx, int wy) {   // a block of theirs leaving the window (or the save): its tiles kept
    pb_remove(i, 0);
    PropBlk b = pb[i]; for (int k = i; k < npb - 1; k++) pb[k] = pb[k + 1]; i = npb - 1;   // (the newest keep goes at the bottom of the store)
    u8 *lo = pbx ? pbx : zpack + zp_used(), *top = pb_end() - pb_used;
    int n = top > lo ? pb_xfer(&b, lo, (int)(top - lo), wx, wy, 0) : -1;
    b.touched = 0;
    if (n >= 0) { memmove(top - n, lo, (size_t)n); pb_used += n; b.len = (u16)n; b.kept = 1; }
    else if (wx >= 0) edit_save(wx, wy);                  // (no room: the ground floor, the usual way)
    pb[i] = b;
}
COLD static void blk_keep(int wx, int wy) {   // a block of the window about to go
    if(gen_pend[wy][wx])return; // do not persist an unfinished placeholder
    int q = pb_in(wx, wy);
    if (q >= 0) { if (pb[q].touched) pb_keep(q, wx, wy); } else if (wdirty[wy][wx]) edit_save(wx, wy);
}
static void homes_drop(int bx, int by) {   // a block made again: its homes are registered afresh
    int z = ZONE_CITY, n = 0;
    for (int i = 0; i < nhomes[z]; i++) if (homes[z][i].bx != bx || homes[z][i].by != by) homes[z][n++] = homes[z][i];
    nhomes[z] = n;
}
static void gen_block(int wx, int wy);
COLD static void block_again(int wx,int wy){
    if(gen_pend[wy][wx]){gen_pend[wy][wx]=0;gen_npend--;}
    homes_drop(world_wbx+wx,world_wby+wy);gen_block(wx,wy);ao_dirty=roof_dirty=1;world_stamp++;ground_cache_note_local(wx,wy);
}
COLD static void own_rect(int wx, int wy) {   // where the home's house is, from the homes in the window (an empty lot: none)
    int hi = world_home_find(ZONE_CITY, own.bx, own.by, 0), ox = wx * BM_BLK, oy = wy * BM_BLK; own.home = hi >= 0;
    if (hi >= 0) { const Home *hm = &homes[ZONE_CITY][hi];
        own.hx0 = (u8)(hm->x0 - ox); own.hy0 = (u8)(hm->y0 - oy); own.hx1 = (u8)(hm->x1 - ox); own.hy1 = (u8)(hm->y1 - oy); own.hdx = (u8)(hm->dx - ox); own.hdy = (u8)(hm->dy - oy); }
}
COLD void world_own_set(int bx, int by, const u8 *occ) {   // the family's new lot (occ: adults, kids, teens, elders, a couple, babies). occ 0: a
    int i = pb_find(bx, by), wx, wy;                         // property of theirs, kept as it is
    if (i < 0) i = pb_add(bx, by); else if (occ) pb_remove(i, 0);
    own.used = 1; own.fresh = occ != 0; own.bx = (u16)bx; own.by = (u16)by; own.lv = 0; own.home = 0;
    memset(&own_occ, 0, sizeof own_occ); own_occ.vacant = !occ;
    if (occ) { own_occ.adults = occ[0]; own_occ.kids = occ[1]; own_occ.teens = occ[2]; own_occ.elders = occ[3]; own_occ.couple = occ[4]; own_occ.babies = occ[5]; }
    if (own_in_window(&wx, &wy)) { if (occ) block_again(wx, wy); else { own_rect(wx, wy); if (i >= 0) pb[i].touched = 1; } }   // (standing there: it is made for them now)
}
void world_own_clear(void) {   // sold: the block is the generator's again
    int wx, wy, in = own_in_window(&wx, &wy), i = pb_find(own.bx, own.by);
    own.used = 0; if (i >= 0) pb_remove(i, 1);
    if (in) block_again(wx, wy);
}
int world_own_lot(int tx, int ty) {   // that tile of the window is on the family's own lot (not the street round it)
    int wx, wy; if (!own_in_window(&wx, &wy)) return 0;
    int lx = tx - wx * BM_BLK, ly = ty - wy * BM_BLK;
    return lx >= BM_LOT0 && ly >= BM_LOT0 && lx < BM_BLK && ly < BM_BLK;
}
int world_own_door(int *tx, int *ty) {   // where to stand on getting home: by the front door (an empty lot: its middle). 0: not in the window
    int wx, wy; if (!own_in_window(&wx, &wy)) return 0;
    int ox = wx * BM_BLK, oy = wy * BM_BLK;
    if (own.home) { *tx = ox + own.hdx; { int hi_ = world_home_find(ZONE_CITY, own.bx, own.by, 0); *ty = oy + own.hdy + (hi_ >= 0 ? home_out(&homes[ZONE_CITY][hi_]) : 1); } } else { *tx = ox + BM_LOT0 + 6; *ty = oy + BM_LOT0 + 6; }
    return 1;
}
int world_own_block(int *wx, int *wy) { return own_in_window(wx, wy); }
COLD static int pb_win(int bx, int by, int *wx, int *wy) { *wx = bx - world_wbx; *wy = by - world_wby; return world_zone == ZONE_CITY && world_wbx >= 0 && *wx >= 0 && *wy >= 0 && *wx < WB && *wy < WB; }
COLD int world_prop_add(int bx, int by) {   // bought, to own and not live in: the generator's block, emptied (or sold, add again: the generator's)
    int i = pb_find(bx, by), wx, wy;
    if (i >= 0) pb_remove(i, 1); else if (pb_add(bx, by) < 0) return 0;
    edit_forget(bx, by);
    if (pb_win(bx, by, &wx, &wy)) block_again(wx, wy);
    return 1;
}
COLD int world_prop_from_home(void) {   // the family moves out of its lot: it stays theirs, a property now, just as they left it
    int wx, wy, i = own.used ? pb_find(own.bx, own.by) : -1; if (i < 0) return 0;
    if (own_in_window(&wx, &wy)) pb[i].touched = 1;          // (in view: its tiles are kept when it goes)
    own.used = 0;
    return 1;
}
COLD void world_prop_to_home(int bx, int by, const u8 *occ) {   // ... and moves into a property: if nothing on it was changed it is furnished for them now
    int i = pb_find(bx, by);
    world_own_set(bx, by, i >= 0 && (pb[i].kept || pb[i].touched) ? 0 : occ);
}
COLD __attribute__((noinline)) int world_prop_lot(int tx, int ty) {   // which block of theirs that tile of the window is on, + 1 (0: none; not the street round it)
    if (!npb || world_zone != ZONE_CITY || world_wbx < 0 || tx < 0 || ty < 0 || tx >= MW || ty >= MH || tx % BM_BLK < BM_LOT0 || ty % BM_BLK < BM_LOT0) return 0;
    return pb_in(tx / BM_BLK, ty / BM_BLK) + 1;
}
static void pb_touch(int mx, int my) { int i = world_prop_lot(mx, my); if (i) pb[i - 1].touched = 1; }
#ifdef AUTO_PROP
int world_dbg_oldsave(void) {   // (test builds) the home's tiles laid out as a save before version 42 held them, packed the way world_load does for one, made again: 1 if they match
    int wx, wy, i = pb_find(own.bx, own.by), N = NLEVELS * BM_BLK * BM_BLK, bad = 0, lv = 0; if (i < 0 || !own_in_window(&wx, &wy)) return -1;
    u8 *t = (u8 *)atlas_scratch(), *c = t + 3 * N; int ox = wx * BM_BLK, oy = wy * BM_BLK;
    for (int k = 0; k < NLEVELS; k++) { const Level *L = k ? lv_get(k - 1) : 0; int any = 0;
        for (int y = 0; y < BM_BLK; y++) for (int x = 0; x < BM_BLK; x++) { int o = (k * BM_BLK + y) * BM_BLK + x;
            t[o] = k ? (L ? L->map[oy + y][ox + x] : ' ') : lifeMap[oy + y][ox + x]; t[N + o] = k ? (L ? L->fl[oy + y][ox + x] : 0) : floorMap[oy + y][ox + x]; t[2 * N + o] = k ? (L ? L->wp[oy + y][ox + x] : 0) : wallMap[oy + y][ox + x];
            if (k && t[o] != ' ') any = 1; }
        if (any) lv |= 1 << (k - 1); }
    memcpy(c, t, 3 * N);
    pb_remove(i, 0); pb[i].lv = (u8)lv; pb_src = t; pb_keep(i, -1, -1);
    i = pb_find(own.bx, own.by); if (!pb[i].kept) return -2;
    block_again(wx, wy);
    for (int k = 0; k < NLEVELS; k++) { const Level *L = k ? lv_get(k - 1) : 0; if (k && !(lv & (1 << (k - 1)))) continue;
        for (int y = 0; y < BM_BLK; y++) for (int x = 0; x < BM_BLK; x++) { int o = (k * BM_BLK + y) * BM_BLK + x;
            bad += c[o] != (k ? (L ? (u8)L->map[oy + y][ox + x] : ' ') : (u8)lifeMap[oy + y][ox + x]); } }
    return bad ? -100 - bad : 1 + lv * 10;
}
#endif
   // something on a block of theirs changed: it is kept from now on

static int blk_roads(int bx, int by) {   // which streets a block has (bit 0 along x, bit 1 along y), as the block's own generator will paint them
    BInfo nb; bm_block(bx, by, &nb);
    int mg = nb.lot != LOT_RIVER && (nb.road & BR_MEGA), mpart = BR_PART(nb.road), rd = nb.road & 7;
    if (mg) { if (mpart & 1) rd &= ~2; if (mpart & 2) rd &= ~1; }
    return rd;
}
static void wild(int ox, int oy, const BInfo *b, int bx, int by) {   // the open country: trees, rocks, cacti, palms
    BoreTrail trail;bm_trail_plan(bx,by,b,&trail);
    for (int y = 0; y < BM_BLK; y++) for (int x = 0; x < BM_BLK; x++) {
        { u8 f = floorMap[oy + y][ox + x]; if (f == FL_PAVING || f == FL_WATER || f >= FL_ASPHALT || lifeMap[oy + y][ox + x] != '.') continue; }
        /* The working farm has a designed gate, crop aisles and barn access.
         * Do not scatter blocking wilderness props inside its plot. */
        if(b->lot==LOT_FARM&&b->set==255&&x>=BM_LOT0&&y>=BM_LOT0)continue;
        if(bore_trail_cell(&trail,x,y)){floorMap[oy+y][ox+x]=FL_SOIL;continue;}
        int r = (int)(bm_hash(bx * BM_BLK + x, by * BM_BLK + y, wsalt ^ 0x77u) % 1000u); char c = 0;
        switch (b->terrain) {
            case BT_GRASS:  c = r < 22 ? '3' : r < 40 ? '*' : r < 44 ? (char)0xE2 : r < 46 ? '6' : 0; break;
            case BT_FOREST: c = r < 70 ? '6' : r < 95 ? '3' : r < 100 ? '*' : 0; break;
            case BT_DESERT: c = r < 20 ? 'u' : r < 38 ? '*' : 0; break;
            case BT_BEACH:  c = r < 18 ? 'g' : r < 24 ? '*' : r < 27 ? (char)0xE8 : r < 29 ? (char)0xE9 : r < 30 ? (char)0xE7 : 0; break;
            case BT_ROCKY:  c = r < 80 ? '*' : r < 95 ? '6' : 0; break;
        }
        if (c) lifeMap[oy + y][ox + x] = c;
        else if (b->terrain == BT_GRASS || b->terrain == BT_FOREST) {   // bare earth in patches, so open ground is never one flat green
            u32 q = bm_hash((bx * BM_BLK + x) >> 1, (by * BM_BLK + y) >> 1, wsalt ^ 0x5017u) % 1000u;
            if (floorMap[oy + y][ox + x] == FL_GRASS && q < 28) floorMap[oy + y][ox + x] = FL_SOIL;
        }
    }
}
// ---- a river across a town, and the big shared places (a park, a mall, a downtown plaza: four blocks made one) ----
static int river_br(const BInfo *b) { return bm_gen < 7 || ((b->road & BR_MEGA) ? (b->road & 1) : (b->road & 2)); }   // a river block's bridge: version 7 has one only where the block has the street that crosses (else the water runs on)
COLD static void lot_river(int ox, int oy, int vert, unsigned h, int br) {   // the lot is a river with a walk down each bank; the street along the edge crosses it as a bridge
    int T = vert ? 0 : 1;   // (draw west-east, mirrored for north-south through x/y swap)
    const int SH = BM_LOT0 - 3, NB = BM_BLK - SH;   // (the river was drawn for a 16-tile block with a 3-tile street: slid over by the wider street)
    #define RX(a, b) (vert ? ox + (a) + SH : ox + (b) + SH)
    #define RY(a, b) (vert ? oy + (b) + SH : oy + (a) + SH)
    for (int d = 3; d < NB; d++) {                 // d: along the river's width (across), e: along its length
        int fl = d <= 4 ? FL_PAVING : d <= 11 ? FL_WATER : d <= 13 ? FL_PAVING : FL_GRASS;
        for (int e = 3; e < NB; e++) floorMap[RY(d, e)][RX(d, e)] = (u8)fl;
    }
    if (!br) { for (int d = 3; d < NB; d++) { int fl = d <= 4 ? FL_PAVING : d <= 11 ? FL_WATER : d <= 13 ? FL_PAVING : FL_GRASS; for (int e = -SH; e < 3; e++) floorMap[RY(d, e)][RX(d, e)] = (u8)fl; } }   // (no street over it: the river runs on to the block's edge)
    else for (int e = -SH; e < 3; e++) for (int d = 5; d <= 11; d++) floorMap[RY(d, e)][RX(d, e)] = FL_ASPHALT;   // (under the street: the bridge)
    for (int e = 4; e < NB; e += 4) {              // lamps and benches down both walks, planters, and trees on the far bank
        gFace(RX(3, e), RY(3, e), '"', vert ? 1 : 0); gFace(RX(13, e + 2), RY(13, e + 2), '"', vert ? 1 : 0);   // (the poles on the street's or the water's side)
        gFree(RX(4, e + 2), RY(4, e + 2), 'N'); gFree(RX(12, e), RY(12, e), 'N');
        gFree(RX(15, e), RY(15, e), TREE); if (e + 2 < NB) gFree(RX(14, e + 2), RY(14, e + 2), TREE);
    }
    if (h & 1) gFree(RX(12, 9), RY(12, 9), 'Z'); if (h & 2) gFree(RX(4, 6), RY(4, 6), 'Z');
    if (h & 4) { gPut(RX(7, 9), RY(7, 9), 'K'); }      // (a rock in the stream, if a rock is 'K': the item the park uses)
    if (br) { for (int d = 5; d <= 11; d++) floorMap[RY(d, 3)][RX(d, 3)] = FL_PAVING;   // (the pavement beside the street crosses on the bridge too)
    gFace(RX(4, 3), RY(4, 3), '"', vert ? 0 : 1); gFace(RX(12, 3), RY(12, 3), '"', vert ? 0 : 1); }   // a lamp at each end of the bridge, on the pavement by the street
    (void)T;
    #undef RX
    #undef RY
}
COLD static void mega_zone(int ox, int oy, int part, int kind, unsigned h) {   // the strips that were streets between the four blocks: a plaza (or a green) now
    int fl = kind == MK_PARK ? FL_GRASS : FL_PAVING, S = BM_LOT0, C = S / 2, E = S - 1;
    if (part & 1) gBox(ox, oy + ((part & 2) ? 0 : S), ox + E, oy + BM_BLK - 1, (u8)fl);       // the strip down the left
    if (part & 2) gBox(ox + ((part & 1) ? 0 : S), oy, ox + BM_BLK - 1, oy + E, (u8)fl);      // the strip along the top
    if (kind == MK_PARK) {
        if (part & 1) gBox(ox + C, oy + ((part & 2) ? 0 : S), ox + C, oy + BM_BLK - 1, FL_PAVING);
        if (part & 2) gBox(ox + ((part & 1) ? 0 : S), oy + C, ox + BM_BLK - 1, oy + C, FL_PAVING);
    }
    if (part & 1) for (int y = oy + ((part & 2) ? 2 : S + 1); y < oy + BM_BLK; y += 4) { gFree(ox, y, kind == MK_PARK ? TREE : 'Z'); gFree(ox + E, y, kind == MK_PARK ? TREE : 'Z'); gFree(ox + C, y + 2, 'N'); gFree(ox + E, y + 2, '"'); }
    if (part & 2) for (int x = ox + ((part & 1) ? 2 : S + 1); x < ox + BM_BLK; x += 4) { gFree(x, oy, kind == MK_PARK ? TREE : 'Z'); gFree(x, oy + E, kind == MK_PARK ? TREE : 'Z'); gFree(x + 2, oy + C, 'N'); gFree(x + 2, oy + E, '"'); }
    if (part == 3) {                                    // the middle of the four: a pond in a park, a fountain in a plaza, with the benches round it
        if (kind == MK_PARK) { gBox(ox, oy, ox + E, oy + E, FL_WATER); gFree(ox + C, oy + C, 'N'); }
        else { gBox(ox + C - 2, oy + C - 2, ox + C + 2, oy + C + 2, FL_ROCK); gBox(ox + C - 1, oy + C - 1, ox + C + 1, oy + C + 1, FL_WATER); gPut(ox + C, oy + C, '}'); gFree(ox, oy, 'N'); gFree(ox + E, oy, 'N'); gFree(ox, oy + E, 'N'); gFree(ox + E, oy + E, 'N'); }
    }
    (void)h;
}
// ---- the kerb: a town block's pavement runs along row BM_LOT0 (beside the street along x, south of it) and column BM_LOT0 (beside the
// street along y, east of it), one tile wide; the street itself is tiles 0..BM_LOT0-1 (two lanes of two and the line). Street lamps
// stand on the pavement at its kerb edge, turned to face the street (people walk past them on the same tile); a lamp is never within
// two tiles of another or of a bus stop. (They used to stand at block tiles 3 and 10: in the lanes and on the crossing, left from
// when the street was three tiles wide.)
COLD __attribute__((noinline)) static int kerb_near(int x, int y, int dx, int dy) {
    for (int k = -2; k <= 2; k++) { int ax = x + dx * k, ay = y + dy * k; if (ax < 0 || ay < 0 || ax >= MW || ay >= MH) continue;
        char c = lifeMap[ay][ax]; if (c == '"' || c == '+') return 1; }
    return 0;
}
COLD __attribute__((noinline)) static void kerb_lamp(int x, int y, int dir) {   // dir 0: the pavement of a street along x (the street to its north); 1: along y (to its west)
    if (x < 0 || y < 0 || x >= MW || y >= MH || floorMap[y][x] != FL_PAVING || kerb_near(x, y, dir ? 0 : 1, dir ? 1 : 0)) return;
    gFace(x, y, '"', dir);
}
COLD __attribute__((noinline)) static int open_ground(int x, int y) { if (x < 0 || y < 0 || x >= MW || y >= MH || lifeMap[y][x] != '.') return 0; int f = floorMap[y][x]; return f != FL_WATER && f != FL_PAVING && f != FL_PATIO && f != FL_GRAVEL && !FL_IS_ROAD(f); }
COLD __attribute__((noinline)) static void kerb_clear(int ox, int oy) {   // the pavement kept walkable: a lot's tree, plant or bin left standing on it is moved a tile in (or taken away)
    for (int k = BM_LOT0; k < BM_BLK; k++) for (int side = 0; side < 2; side++) {
        int x = side ? ox + BM_LOT0 : ox + k, y = side ? oy + k : oy + BM_LOT0; char c = lifeMap[y][x];
        if (c == '.' || c == '+' || c == '"' || c == 'D' || is_wall(c) || floorMap[y][x] != FL_PAVING || !items_is_item(c) || !items_blocking(c)) continue;
        int ix = side ? x + 1 : x, iy = side ? y : y + 1;
        if (open_ground(ix, iy)) { lifeMap[iy][ix] = c; wallMap[iy][ix] = wallMap[y][x]; }
        lifeMap[y][x] = '.'; wallMap[y][x] = 0;
    }
}
#if defined(BORE_DC) || defined(ROAD_AUDIT)
COLD static void blk_street(int bx, int by, int *rd, int *town, int *rv) {   // rv: a river block's bridge: 1 down the left edge, 2 along the top (it carries the street over the water whatever the block's road bits say)
    BInfo b; bm_block(bx, by, &b); *rd = blk_roads(bx, by); *town = b.set != 255 && b.terrain != BT_SEA; *rd = (*rd & 3) | ((bm_gen >= 7 && *town && (b.road & 4)) ? 4 : 0);
    *rv = b.lot == LOT_RIVER ? ((b.road & BR_MEGA) ? 2 : 1) : 0; if (*rv && !river_br(&b)) *rv = 0;
}
COLD int world_tile_class(int tx, int ty) {   // that tile of the city window: TC_ROAD (lanes, the line, crossings), TC_KERB (the pavement) or TC_PLOT
    if (world_zone != ZONE_CITY || world_wbx < 0 || tx < 0 || ty < 0 || tx >= MW || ty >= MH) return TC_PLOT;
    int rd, town, rv; blk_street(world_wbx + tx / BM_BLK, world_wby + ty / BM_BLK, &rd, &town, &rv);
    return tile_class(rd, town, rv, tx % BM_BLK, ty % BM_BLK);
}
#endif
#ifdef ROAD_AUDIT
// A test build (-DROAD_AUDIT=1): every block made is checked against that definition, and the window is swept over every town, highway
// and a grid of open country when the first one opens (ra_sweep). Counters in dbg_ra: 0 blocks, 1 props, 2 props on a road tile, 3 walls
// on one, 4 road floor on the street strip where the map has no street (the forecourts are in the plot: not counted), 5 street strip not
// painted road, 6 windows swept, 8 sweep finished, 9 props the generators left on a road that street_purge took off (-DROAD_NOPURGE=1 leaves them, to see the test catch them).
int dbg_ra[16], dbg_raw[16][8]; u8 dbg_rach[256], dbg_rapurge[256]; static int ra_busy, ra_shown, ra_nw;   // (dbg_raw: the first offenders: kind, block x, y, tile x, y, the lot, the floor, the letter)
static int ra_bed[16][4], ra_nbed;   // (the family beds found: block x, y and the tile in it; the picture tool puts its camera there)
static void ra_block(int wx, int wy) {
    int bx = world_wbx + wx, by = world_wby + wy, rd, town, rv; blk_street(bx, by, &rd, &town, &rv);
    dbg_ra[0]++;
    for (int y = 0; y < BM_BLK && ra_nbed < 16; y++) for (int x = 0; x < BM_BLK; x++) if ((u8)lifeMap[wy * BM_BLK + y][wx * BM_BLK + x] == 0xEC) { int *r = ra_bed[ra_nbed++]; r[0] = bx; r[1] = by; r[2] = x; r[3] = y; break; }
    for (int y = 0; y < BM_BLK; y++) for (int x = 0; x < BM_BLK; x++) {
        int mx = wx * BM_BLK + x, my = wy * BM_BLK + y, tc = tile_class(rd, town, rv, x, y); char c = lifeMap[my][mx]; int f = floorMap[my][mx];
        int strip = x < BM_LOT0 || y < BM_LOT0;
        if (strip && tc == TC_ROAD && !FL_IS_ROAD(f)) { dbg_ra[5]++; if (ra_nw < 16 && (dbg_ra[5] % 25) == 1) { int *r = dbg_raw[ra_nw++]; BInfo bi; bm_block(bx, by, &bi); r[0] = 3; r[1] = bx; r[2] = by; r[3] = x; r[4] = y; r[5] = bi.lot; r[6] = f; r[7] = bi.road; } }
        if (strip && tc != TC_ROAD && FL_IS_ROAD(f)) { dbg_ra[4]++; if (ra_nw < 16 && (dbg_ra[4] % 100) == 1) { int *r = dbg_raw[ra_nw++]; BInfo bi; bm_block(bx, by, &bi); r[0] = 1; r[1] = bx; r[2] = by; r[3] = x; r[4] = y; r[5] = bi.lot; r[6] = f; r[7] = c; } }
        if (c == '.' || c == ' ' || c == 0) continue;
        if (is_wall(c)) { if (tc == TC_ROAD) dbg_ra[3]++; continue; }
        dbg_ra[1]++;
        if (tc == TC_ROAD) {
            dbg_ra[2]++; if (dbg_rach[(u8)c] < 255) dbg_rach[(u8)c]++;
            if (ra_shown < 4 && ra_nw < 16) { ra_shown++; int *r = dbg_raw[ra_nw++]; BInfo bi; bm_block(bx, by, &bi); r[0] = 2; r[1] = bx; r[2] = by; r[3] = x; r[4] = y; r[5] = bi.lot; r[6] = f; r[7] = c; }
        }
    }
}
#ifndef RA_PARTS
#define RA_PARTS 1      /* -DRA_PARTS=4 -DRA_PART=n: the sweep in four runs (each does every fourth window), the counts add up */
#define RA_PART 0
#endif
static int ra_seq;
static void ra_win(int bx, int by) { if ((ra_seq++ % RA_PARTS) != RA_PART) return; world_open_at(bx + 2, by + 2); dbg_ra[6]++; }
static void ra_sweep(int hx, int hy) {
    ra_busy = 1;
    for (int i = 0; i < bm_nset(); i++) { const Settle *s = bm_set(i); int r = s->r + 1;
        for (int y = (s->y - r) & ~3; y <= s->y + r; y += 4) for (int x = (s->x - r) & ~3; x <= s->x + r; x += 4) if (x >= 0 && y >= 0 && x < BM_N && y < BM_N) ra_win(x, y); }
    for (int i = 0; i < bm_nseg(); i++) { int c, a, b, v; bm_seg(i, &c, &a, &b, &v); if (a > b) { int t = a; a = b; b = t; }
        for (int k = a & ~3; k <= b; k += 4) { int x = v ? c & ~3 : k, y = v ? k : c & ~3; if (x >= 0 && y >= 0 && x < BM_N && y < BM_N) ra_win(x, y); } }
    for (int y = 0; y < BM_N; y += 64) for (int x = 0; x < BM_N; x += 64) ra_win(x, y);   // (and the open country: one window in sixteen both ways)
    dbg_ra[8] = 1;
#ifdef BORE_DC
    {   // (the Dreamcast build has the RAM to say it: the PS1 test build has not, it is read from a RAM dump with tools/perf/roadaudit.py)
        extern void dc_logf(const char *f, ...);
        dc_logf("RA done: windows %d blocks %d props %d ON-ROAD %d walls-on-road %d roadfloor-off-strip %d strip-not-road %d | generators left on a road (purged) %d\n",
                dbg_ra[6], dbg_ra[0], dbg_ra[1], dbg_ra[2], dbg_ra[3], dbg_ra[4], dbg_ra[5], dbg_ra[9]);
        for (int i = 0; i < ra_nbed; i++) { BInfo bi; bm_block(ra_bed[i][0], ra_bed[i][1], &bi); dc_logf("RA   family bed block %d,%d tile %d,%d lot %d\n", ra_bed[i][0], ra_bed[i][1], ra_bed[i][2], ra_bed[i][3], bi.lot); }
        for (int i = 0; i < ra_nw; i++) dc_logf("RA   first offender kind %d: block %d,%d tile %d,%d lot %d floor %d letter %02x\n", dbg_raw[i][0], dbg_raw[i][1], dbg_raw[i][2], dbg_raw[i][3], dbg_raw[i][4], dbg_raw[i][5], dbg_raw[i][6], dbg_raw[i][7]);
        for (int c = 0; c < 256; c++) if (dbg_rapurge[c] || dbg_rach[c]) dc_logf("RA   letter %02x '%c': purged %d, still on a road %d\n", c, c >= 32 && c < 127 ? c : '?', dbg_rapurge[c], dbg_rach[c]);
    }
#endif
    ra_busy = 0; world_open_at(hx, hy);
}
#endif
static void gen_block0(int wx, int wy);
// What may stand on a street tile: nothing (the bus stop's pole is on the pavement). Whatever a generator, an older version's kept tiles or a
// save put there is taken off, once, after the block is made: the one rule that holds, instead of each generator keeping clear of the road.
COLD __attribute__((noinline)) static void street_purge(int wx, int wy) {   // (the street rectangles gen_block0 kept for the block just made)
    for (int i = 0; i < gcur_n; i++) for (int y = gcur_r[i].y0; y <= gcur_r[i].y1; y++) for (int x = gcur_r[i].x0; x <= gcur_r[i].x1; x++) {
        int mx = wx * BM_BLK + x, my = wy * BM_BLK + y; char c = lifeMap[my][mx]; if (c == '.' || c == ' ' || c == 0) continue;
#ifdef ROAD_AUDIT
        dbg_ra[9]++; if (dbg_rapurge[(u8)c] < 255) dbg_rapurge[(u8)c]++;   // (what the generators put on the road: the purge counts it)
#endif
#ifndef ROAD_NOPURGE
        lifeMap[my][mx] = '.'; wallMap[my][mx] = 0;
#endif
    }
}
COLD static void bed_fix(int wx, int wy) {   // a four-poster or double bed (2 x 2) whose far tiles meet a wall, a thing or another bed (a house saved when it was one tile): back to the one-tile bed
    static const signed char dx[4] = { 0, 1, 0, -1 }, dy[4] = { 1, 0, -1, 0 };
    int keep = world_lvl, ox = wx * BM_BLK, oy = wy * BM_BLK;
    for (int l = 0; l <= NUP; l++) {
        Level *Lv = l ? lv_get(l - 1) : 0; if (l && !Lv) continue;
        char (*m)[MW + 1] = l ? Lv->map : lifeMap; world_lvl = l;
        static u8 tx_[16], ty_[16]; int nt = 0;
        for (int y = oy; y < oy + BM_BLK; y++) for (int x = ox; x < ox + BM_BLK; x++) {
            if ((u8)m[y][x] != 0xEB && (u8)m[y][x] != 0xEC) continue;
            int r = world_item_facing(x, y) & 3, ok = nt <= 12;
            for (int da = 0; da < 2 && ok; da++) for (int db = 0; db < 2; db++) { if (!(da | db)) continue;
                int a = x + da * dy[r] + db * dx[r], b = y - da * dx[r] + db * dy[r];
                if (a < 0 || b < 0 || a >= MW || b >= MH || m[b][a] != '.') { ok = 0; break; } }
            if (!ok) { m[y][x] = 'S'; continue; }
            for (int da = 0; da < 2; da++) for (int db = 0; db < 2; db++) { if (!(da | db)) continue;
                int a = x + da * dy[r] + db * dx[r], b = y - da * dx[r] + db * dy[r]; m[b][a] = 0x7F; tx_[nt] = (u8)a; ty_[nt++] = (u8)b; } }
        while (nt--) m[ty_[nt]][tx_[nt]] = '.'; }
    world_lvl = keep;
}
COLD static void gen_block(int wx, int wy) {
    gen_block0(wx, wy); bed_fix(wx, wy); street_purge(wx, wy); gcur_n = 0;
#ifdef ROAD_AUDIT
    ra_block(wx, wy);
#endif
}
COLD static void gen_block0(int wx, int wy) {
    int bx = world_wbx + wx, by = world_wby + wy, ox = wx * BM_BLK, oy = wy * BM_BLK;
    BInfo b; bm_block(bx, by, &b);
    LotPlan pl; int g7 = bm_gen >= 7 && b.set != 255 && b.terrain != BT_SEA;
    int farm_plan=bm_gen>=9&&b.set==255&&b.lot==LOT_FARM;
    if (g7||farm_plan) bm_lot_plan(bx, by, &b, &pl); else pl.face = LF_SOUTH;   // (version 7: this lot's plan, and which way it faces)
    static const u8 tfl[6] = { FL_WATER, FL_SAND, FL_GRASS, FL_GRASS, FL_SAND, FL_ROCK };
    int ground = tfl[b.terrain];
    if (b.set != 255 && b.terrain != BT_SEA) ground = (b.terrain == BT_DESERT || b.terrain == BT_BEACH) ? FL_SAND : FL_GRASS;
    TREE = (b.terrain == BT_FOREST || b.terrain == BT_ROCKY) ? '6' : b.terrain == BT_DESERT ? 'u' : b.terrain == BT_BEACH ? 'g' : '3';
    for (int y = 0; y < BM_BLK; y++) for (int x = 0; x < BM_BLK; x++) { lifeMap[oy + y][ox + x] = '.'; floorMap[oy + y][ox + x] = (u8)ground; wallMap[oy + y][ox + x] = 0; }
    for (int k = 0; k < NUP; k++) { Level *L = lv_get(k); if (L) for (int y = 0; y < BM_BLK; y++) memset(&L->map[oy + y][ox], ' ', BM_BLK); }
    int mg = b.lot != LOT_RIVER && (b.road & BR_MEGA), mpart = BR_PART(b.road), mkind = BR_KIND(b.road);
    int rd = b.road & 7; if (mg) { if (mpart & 1) rd &= ~2; if (mpart & 2) rd &= ~1; }   // (inside a big place the streets between its blocks are gone)
    gcur_ox = ox; gcur_oy = oy; gcur_n = road_rects((rd & 3) | ((g7 && (b.road & 4)) ? 4 : 0), b.lot == LOT_RIVER && river_br(&b) ? ((b.road & BR_MEGA) ? 2 : 1) : 0, gcur_r);   // (from here the generators' props keep off the street)
    const int SW = BM_LOT0, SC = SW / 2;   // the street: five tiles wide, a lane of two each way and the line down the middle
    if (g7 && (b.road & 4)) gBox(ox, oy, ox + SW - 1, oy + SW - 1, FL_ASPHALT);   // (the corner where the heart's last streets turn)
    if (rd & 1) { gBox(ox, oy, ox + BM_BLK - 1, oy + SW - 1, FL_ASPHALT); gBox(ox + SW, oy + SC, ox + BM_BLK - 1, oy + SC, FL_LINE_H); }
    if (rd & 2) { gBox(ox, oy, ox + SW - 1, oy + BM_BLK - 1, FL_ASPHALT); gBox(ox + SC, oy + SW, ox + SC, oy + BM_BLK - 1, FL_LINE_V); }
    if ((rd & 3) == 1) gBox(ox, oy + SC, ox + SW - 1, oy + SC, FL_LINE_H);
    if ((rd & 3) == 2) gBox(ox + SC, oy, ox + SC, oy + SW - 1, FL_LINE_V);
    {   // the street furniture: a white line down each edge (none through a junction), and a crosswalk on each arm
        int east = (rd & 1) ? (blk_roads(bx + 1, by) & 2) : 0, south = (rd & 2) ? (blk_roads(bx, by + 1) & 1) : 0;
        if (rd & 1) {
            int xs = (rd & 2) ? 6 : 0, xe = east ? BM_BLK - 2 : BM_BLK - 1;
            gBox(ox + xs, oy, ox + xe, oy, FL_EDGE_N); gBox(ox + xs, oy + SW - 1, ox + xe, oy + SW - 1, FL_EDGE_S);
            if (rd & 2) gBox(ox + 5, oy, ox + 5, oy + SW - 1, FL_ZEB_A);
            if (east) gBox(ox + BM_BLK - 1, oy, ox + BM_BLK - 1, oy + SW - 1, FL_ZEB_A);
        }
        if (rd & 2) {
            int ys = (rd & 1) ? 6 : 0, ye = south ? BM_BLK - 2 : BM_BLK - 1;
            gBox(ox, oy + ys, ox, oy + ye, FL_EDGE_W); gBox(ox + SW - 1, oy + ys, ox + SW - 1, oy + ye, FL_EDGE_E);
            if (rd & 1) gBox(ox, oy + 5, ox + SW - 1, oy + 5, FL_ZEB_B);
            if (south) gBox(ox, oy + BM_BLK - 1, ox + SW - 1, oy + BM_BLK - 1, FL_ZEB_B);
        }
    }
    if (b.set != 255 && b.terrain != BT_SEA) {           // in town: a pavement along the street
        if (!g7 || (rd & 1)) gBox(ox + BM_LOT0, oy + BM_LOT0, ox + BM_BLK - 1, oy + BM_LOT0, FL_PAVING);   // (version 7: only where the block has the street)
        if (!g7 || (rd & 2)) gBox(ox + BM_LOT0, oy + BM_LOT0, ox + BM_LOT0, oy + BM_BLK - 1, FL_PAVING);
    }
    if (b.set != 255 && b.terrain != BT_SEA && !mg) {   // bus stops along the pavement: the bigger the place, the more of them (a city has two on every street side, a town one on most, a village one here and there)
        int k = bm_set(b.set)->kind, nr = k == ST_CITY ? 2 : k == ST_TOWN ? ((b.h & 3) != 0) : (((b.h >> 2) % 3) == 0), nc = k == ST_CITY ? 2 : k == ST_TOWN ? ((b.h & 12) != 0) : (((b.h >> 4) % 4) == 0);
        if (rd & 1) for (int i = 0; i < nr; i++) gFace(ox + 7 + i * 6 + (int)((b.h >> (6 + i * 3)) % 3), oy + BM_LOT0, '+', 0);   // (the pole on the street side)
        if (rd & 2) for (int i = 0; i < nc; i++) gFace(ox + BM_LOT0, oy + 7 + i * 6 + (int)((b.h >> (12 + i * 3)) % 3), '+', 1);
    }
    if (mg && mpart) mega_zone(ox, oy, mpart, mkind, b.h);
    int mine = own.used && bx == own.bx && by == own.by, prop = npb ? pb_in(wx, wy) : -1;   // (their home, or a block of theirs: kept tiles laid over the generator's, below)
    blk_bx = bx; blk_by = by; blk_unit = 0;
    int units = bm_units(&b), st = bm_storeys(&b);
    occ_on = 1;
    for (int u = 0; u < 12; u++) {
        Occ *o = &occ_blk[u]; memset(o, 0, sizeof *o); o->vacant = 1;
        if (u >= units) continue;
        int f = pop_family_at(bx, by, u); if (f < 0) continue;
        u8 a, k, t, e, c; pop_family_kinds(f, &a, &k, &t, &e, &c);
        o->vacant = 0; o->adults = a; o->kids = k; o->teens = t; o->elders = e; o->couple = c;
    }
    if (mine) occ_blk[0] = own_occ;                      // (just bought: furnished for the family)
    int lx = ox + BM_LOT0, ly = oy + BM_LOT0; unsigned h = b.h;
#ifdef AUTO_TOWERS
    if (b.lot != LOT_WILD && b.lot != LOT_SQUARE && b.lot != LOT_PARK && b.lot != LOT_RIVER) { b.lot = (by & 1) ? LOT_TOWER : LOT_HOTEL; st = 6; }   // (test builds: every lot a six-storey tower or hotel)
#endif
#ifdef AUTO_HOUSES
    if (b.lot != LOT_WILD && b.lot != LOT_SQUARE && b.lot != LOT_PARK && b.lot != LOT_RIVER) b.lot = LOT_HOUSE;   // (test builds: every lot a house)
#endif
    int hn0 = nhomes[world_zone % ZONE_N], pln = (g7||farm_plan) && pl.face == LF_NORTH && !mg && b.lot != LOT_WILD && b.lot != LOT_RIVER;   // (pln: the lot is built looking south and turned over after)
    if (g7 && (b.lot == LOT_HOUSE || b.lot == LOT_COTTAGE || b.lot == LOT_TOWN || b.lot == LOT_TWO)) house7(lx, ly, h, &b, &pl);
    else switch (b.lot) {
        case LOT_HOUSE:   city_house(lx, ly, h); break;
        case LOT_COTTAGE: city_cottage(lx, ly, h); break;
        case LOT_TOWN:    city_town(lx, ly, h); break;
        case LOT_TWO:     city_two(lx, ly, h); break;
        case LOT_SHOP:    lot_shop(lx, ly, h); break;
        case LOT_DINER:   city_diner(lx, ly, h); break;
        case LOT_GYM:     city_gym(lx, ly, h); break;
        case LOT_OFFICE:  city_office(lx, ly, h); break;
        case LOT_INN:     lot_inn(lx, ly, h); break;
        case LOT_POOL:    lot_pool(lx, ly, h); break;
        case LOT_SCHOOL:  lot_school(lx, ly, h); break;
        case LOT_ARCADE:  lot_arcade(lx, ly, h); break;
        case LOT_PARK:    lot_park(lx, ly, h); break;
        case LOT_SQUARE:  city_square(lx, ly); break;
        case LOT_SKATE:   city_skate(lx, ly); break;
        case LOT_EMPTY:   if (g7) empty7(lx, ly, h); else lot_empty(lx, ly, h); break;
        case LOT_FARM:    if ((g7||farm_plan) && pl.face == LF_NONE) field7(lx, ly, h); else lot_farm(lx, ly, h); break;
        case LOT_APART:   lot_apart(lx, ly, h, st); break;
        case LOT_TOWER:   lot_tower(lx, ly, h, st); break;
        case LOT_HOTEL:   lot_hotel(lx, ly, h, st); break;
        case LOT_CAFE:    lot_cafe(lx, ly, h); break;
        case LOT_BAR:     lot_bar(lx, ly, h); break;
        case LOT_CINEMA:  lot_cinema(lx, ly, h); break;
        case LOT_SALON:   lot_salon(lx, ly, h); break;
        case LOT_RESTAURANT: lot_restaurant(lx, ly, h); break;
        case LOT_CLINIC:  lot_clinic(lx, ly, h); break;
        case LOT_LIBRARY: lot_library(lx, ly, h); break;
        case LOT_SPA:     lot_spa(lx, ly, h); break;
        case LOT_GALLERY: lot_gallery(lx, ly, h); break;
        case LOT_GAS:     lot_gas(lx, ly, h); break;
        case LOT_CONV:    lot_conv(lx, ly, h); break;
        case LOT_SPACE:   lot_space(lx, ly, h); break;
        case LOT_OBS:     lot_obs(lx, ly, h); break;
        case LOT_RIVER:   lot_river(ox, oy, b.road & BR_MEGA, h, river_br(&b)); break;
        default: break;
    }
    // Use the real community flag as a physical service marker. Don't
    // overwrite any furniture, door, road or main entrance path.
    if (!mine && prop<0 && world_marker_needed(b.lot,b.terrain)) {
        int found=0;
        for(int y=ly;y<oy+BM_BLK&&!found;y++)for(int x=lx;x<ox+BM_BLK;x++)if(lifeMap[y][x]=='a'){found=1;break;}
        if(!found&&b.lot==LOT_FARM&&lifeMap[ly+11][lx+9]=='.'&&floorMap[ly+11][lx+9]!=FL_WATER&&!FL_IS_ROAD(floorMap[ly+11][lx+9])){
            gFree(lx+9,ly+11,'a');found=1; // beside the produce stand, inside the front gate
        }
        if(!found)for(int y=ly+11;y>=ly+8&&!found;y--)for(int x=lx+1;x<=lx+11;x++){
            if(x>=lx+4&&x<=lx+8)continue;
            if(x<ox+BM_BLK&&y<oy+BM_BLK&&lifeMap[y][x]=='.'&&floorMap[y][x]!=FL_WATER&&!FL_IS_ROAD(floorMap[y][x])){
                gFree(x,y,'a');found=1;break;
            }
        }
    }
    occ_on = 0; blk_bx = blk_by = 0xFFFF;
    if (pln) mirror7(ox, oy, hn0, ground);
    if(farm_plan&&pl.face==LF_NORTH){
        /* The street reaches the front gate, not the barn's back wall. */
        gBox(lx,ly,ox+BM_BLK-1,ly,FL_PAVING);
    }
    if (g7 && ground == FL_SAND && (b.lot == LOT_PARK || (!mg && b.lot >= LOT_HOUSE && b.lot <= LOT_TWO))) { int q = mg ? 0 : BM_LOT0; for (int y = oy + q; y < oy + BM_BLK; y++) for (int x = ox + q; x < ox + BM_BLK; x++) if (floorMap[y][x] == FL_SAND) floorMap[y][x] = FL_GRASS; }   // (version 7: a home's yard and a park are lawn even in a dry town: the town waters them)
    if (g7) { if (blk_roads(bx, by + 1) & 1) for (int x = ox + BM_LOT0; x < ox + BM_BLK; x++) { floorMap[oy + BM_BLK - 1][x] = FL_PAVING; if (lifeMap[oy + BM_BLK - 1][x] == '3' || lifeMap[oy + BM_BLK - 1][x] == '6') lifeMap[oy + BM_BLK - 1][x] = '.'; }   // (the far side's pavement, where the next block has its street)
              if (blk_roads(bx + 1, by) & 2) for (int y = oy + BM_LOT0; y < oy + BM_BLK; y++) floorMap[y][ox + BM_BLK - 1] = FL_PAVING; }
    if (g7 && b.lot == LOT_WILD && bm_nb(bx, by) == NK_ESTATE) estate7(ox, oy, h);
    else if (b.set == 255 || b.lot == LOT_WILD) wild(ox, oy, &b, bx, by);   // (open country, and the green gaps left in a town)
    if (b.set != 255 && b.terrain != BT_SEA && bm_gen >= 6 && !g7 && !mine && (b.lot == LOT_HOUSE || b.lot == LOT_COTTAGE || b.lot == LOT_TOWN || b.lot == LOT_TWO || b.lot == LOT_APART || b.lot == LOT_SCHOOL || b.lot == LOT_LIBRARY || b.lot == LOT_CLINIC || b.lot == LOT_GALLERY)) {
        for (int y = oy + BM_LOT0 + 1; y < oy + BM_BLK; y++) for (int x = ox + BM_LOT0 + 1; x < ox + BM_BLK; x++) {   // landscaping: trees along the pavement and one here and there in the yards, never against a wall (so doors and paths stay clear)
            if (floorMap[y][x] != FL_GRASS || lifeMap[y][x] != '.') continue;
            int busy = 0; for (int j = -1; j <= 1 && !busy; j++) for (int i = -1; i <= 1; i++) { char c = lifeMap[y + j][x + i]; if (c != '.' && c != '3' && c != '6') { busy = 1; break; } if (floorMap[y + j][x + i] == FL_PAVING && (j || i) && (x != ox + BM_LOT0 + 1 && y != oy + BM_LOT0 + 1)) { busy = 1; break; } }
            if (busy) continue;
            int edge = x == ox + BM_LOT0 + 1 || y == oy + BM_LOT0 + 1;
            unsigned r = bm_hash(x, y, wsalt ^ 0x1A4Du) % 1000u;
            if (edge ? (r < 140 && ((x + y) & 1) == 0) : r < 36) lifeMap[y][x] = r % 5 == 0 ? '6' : '3';
        }
    }
    if (g7 && !mg) trees7(ox, oy, rd);
    if (b.set != 255 && b.terrain != BT_SEA) {                      // the pavement kept clear; street lamps along it by the corner, half way and at the far crossing; a bin now and then
        kerb_clear(ox, oy);
        if (rd & 1) { kerb_lamp(ox + 6, oy + BM_LOT0, 0); kerb_lamp(ox + 11, oy + BM_LOT0, 0); kerb_lamp(ox + BM_BLK - 1, oy + BM_LOT0, 0); }
        if (rd & 2) { kerb_lamp(ox + BM_LOT0, oy + 6, 1); kerb_lamp(ox + BM_LOT0, oy + 11, 1); kerb_lamp(ox + BM_LOT0, oy + BM_BLK - 1, 1); }
        if ((h >> 24) % 3u == 0) {                                  // (a bin on the pavement only where people can step round it)
            if ((rd & 1) && lifeMap[oy + BM_LOT0][ox + 9] == '.' && open_ground(ox + 9, oy + BM_LOT0 + 1)) gPut(ox + 9, oy + BM_LOT0, 'Y');
            else if ((rd & 2) && lifeMap[oy + 9][ox + BM_LOT0] == '.' && open_ground(ox + BM_LOT0 + 1, oy + 9)) gPut(ox + BM_LOT0, oy + 9, 'Y');
        }
    }
    if (mine || prop >= 0) {                             // the family's lot (or a property of theirs), made for the first time: no sign now
        for (int y = oy; y < oy + BM_BLK; y++) for (int x = ox; x < ox + BM_BLK; x++) if (lifeMap[y][x] == '8') lifeMap[y][x] = '.';
        if (b.lot == LOT_EMPTY)                          // an empty lot: cleared for building (the junk carted off, the ground levelled; the trees round its edge stay)
            for (int y = ly + 1; y <= ly + 11; y++) for (int x = lx + 1; x <= lx + 11; x++) {
                lifeMap[y][x] = '.'; if (floorMap[y][x] == FL_SOIL || floorMap[y][x] == FL_ROCK) floorMap[y][x] = (u8)ground; }
    }
    if (prop >= 0 && pb[prop].kept) pb_xfer(&pb[prop], pb_at(prop), 0, wx, wy, 1);   // their home or a property: as they left it (the homes registered as made)
    if (mine) {                                          // (the family's lot: kept from here on)
        own_rect(wx, wy); own.fresh = 0; own_occ.vacant = 1; if (prop >= 0) pb[prop].touched = 1;
        if (prop < 0 || !pb[prop].kept) edit_load(wx, wy);   // (its tiles had no room in the store: the ground floor, kept the usual way)
        wdirty[wy][wx] = 0; return;
    }
    if (prop >= 0 && pb[prop].kept) { wdirty[wy][wx] = 0; return; }
    wdirty[wy][wx] = (u8)edit_load(wx, wy);
}
static void row_from(u8 *a, int stride, int w, int h, int y, int ys, int dx, u8 fill) {
    u8 *d = a + y * stride;
    if (ys < 0 || ys >= h) { memset(d, fill, w); return; }
    u8 *s = a + ys * stride;
    if (dx >= 0) { wmove(d, s + dx, w - dx); memset(d + w - dx, fill, dx); }
    else { wmove(d - dx, s, w + dx); memset(d, fill, -dx); }
}
COLD static void shift2d(u8 *a, int stride, int w, int h, int dx, int dy, u8 fill) {   // a[y][x] = a[y + dy][x + dx]
    if (dy >= 0) for (int y = 0; y < h; y++) row_from(a, stride, w, h, y, y + dy, dx, fill);
    else for (int y = h - 1; y >= 0; y--) row_from(a, stride, w, h, y, y + dy, dx, fill);
}
static void roof_shift(int dx, int dy); static void ao_region(int X0, int Y0, int X1, int Y1);
static u8 rq_dirty[WB][WB]; static int rq_n;                  // the blocks that have come into the window, their roofs still to work out
static u8 ao[MH + 1][MW + 1];
extern int dbg_ws[8];
// The window carries unfinished work across rebases. A proxy owns each
// ungenerated block; its local geometry and metadata publish together.
// Expose only whether an in-window block's planned far-house placeholder
// is still needed. Blocks leaving the window remain far-owned as before.
int world_stream_block_model_state(int bx, int by) {
    if (world_zone != ZONE_CITY || world_wbx < 0 || world_wby < 0) return STREAM_MODEL_READY;
    return stream_model_state(&gen_pend[0][0], &rq_dirty[0][0], WB,
                              bx - world_wbx, by - world_wby);
}
static void gen_one(int wx, int wy) {
    int keep_r = roof_dirty, keep_a = ao_dirty;
    if(!gen_pend[wy][wx])return;
    gen_pend[wy][wx]=0;gen_npend--;
    gen_block(wx,wy);
    roof_dirty = keep_r; ao_dirty = keep_a;                                       // (the lots' own builders flag the whole map)
    if (!rq_dirty[wy][wx]) { rq_dirty[wy][wx] = 1; rq_n++; }
    ao_region(wx * BM_BLK, wy * BM_BLK, wx * BM_BLK + BM_BLK, wy * BM_BLK + BM_BLK);
    for (int y = wy * BM_BLK; y < wy * BM_BLK + BM_BLK; y++) lifeMap[y][MW] = 0;
    world_stamp++;ground_cache_note_local(wx,wy);
}
static void window_shift(int sx,int sy){
    // Preserve unfinished work for blocks that stay; no burst of wasted generation.
    int T0 = gfx_hb(), T; world_stamp++;ground_cache_note_local(-1,-1);
    for (int wy = 0; wy < WB; wy++) for (int wx = 0; wx < WB; wx++) {          // the blocks leaving: keep what was built on
        int nx = wx - sx, ny = wy - sy;
        if (nx >= 0 && ny >= 0 && nx < WB && ny < WB) continue;
        blk_keep(wx, wy);
    }
    T = gfx_hb(); if (T - T0 > dbg_ws[4]) dbg_ws[4] = T - T0;
    int dx = sx * BM_BLK, dy = sy * BM_BLK;
    shift2d((u8 *)lifeMap,MW+1,CITY_TILES,CITY_TILES,dx,dy,'.');
    shift2d((u8 *)floorMap,MW,CITY_TILES,CITY_TILES,dx,dy,FL_GRASS);
    shift2d((u8 *)wallMap,MW,CITY_TILES,CITY_TILES,dx,dy,0);
    { int T2 = gfx_hb(); if (T2 - T > dbg_ws[5]) dbg_ws[5] = T2 - T; T = T2; }
    for (int k = 0; k < NUP; k++) { Level *L = lv_get(k); if (!L) continue;
        shift2d((u8 *)L->map,MW+1,CITY_TILES,CITY_TILES,dx,dy,' ');shift2d((u8 *)L->fl,MW,CITY_TILES,CITY_TILES,dx,dy,0);shift2d((u8 *)L->wp,MW,CITY_TILES,CITY_TILES,dx,dy,0); dbg_ws[7]++; }
    { int T2 = gfx_hb(); if (T2 - T > dbg_ws[6]) dbg_ws[6] = T2 - T; }
    shift2d((u8 *)wdirty,sizeof wdirty[0],WB,WB,sx,sy,0);
    world_wbx += sx; world_wby += sy;
    int z = ZONE_CITY, n = 0;                                                     // the homes that stay, moved over
    for (int i = 0; i < nhomes[z]; i++) {
        Home hm = homes[z][i];
        if (hm.bx < world_wbx || hm.by < world_wby || hm.bx >= world_wbx + WB || hm.by >= world_wby + WB) continue;
        hm.x0 = (u8)(hm.x0 - dx); hm.x1 = (u8)(hm.x1 - dx); hm.dx = (u8)(hm.dx - dx);
        hm.y0 = (u8)(hm.y0 - dy); hm.y1 = (u8)(hm.y1 - dy); hm.dy = (u8)(hm.dy - dy);
        homes[z][n++] = hm;
    }
    nhomes[z] = n;
    T = gfx_hb(); if (T - T0 > dbg_ws[0]) dbg_ws[0] = T - T0; T0 = T;
    // what was worked out for the blocks that stay moves with them: the shading by the walls, the roofs and buildings
    { int keep_r = roof_dirty, keep_a = ao_dirty;
      shift2d(&ao[0][0],MW+1,CITY_TILES+1,CITY_TILES+1,dx,dy,0);
      if (!keep_r) roof_shift(dx, dy);
      keep_r|=roof_dirty; // a partially clipped user-built structure needs a full metadata rebuild
      T = gfx_hb(); if (T - T0 > dbg_ws[1]) dbg_ws[1] = T - T0; T0 = T;
      shift2d(&rq_dirty[0][0], WB, WB, WB, sx, sy, 0);
      gen_npend=stream_shift_pending(&gen_pend[0][0],WB,sx,sy);
      for(int wy=0;wy<WB;wy++)for(int wx=0;wx<WB;wx++)
          if(gen_pend[wy][wx])rq_dirty[wy][wx]=0;
      T = gfx_hb(); if (T - T0 > dbg_ws[2]) dbg_ws[2] = T - T0; T0 = T;
      rq_n = 0; for (int wy = 0; wy < WB; wy++) for (int wx = 0; wx < WB; wx++) rq_n += rq_dirty[wy][wx];
      for (int wy = 0; wy < WB; wy++) for (int wx = 0; wx < WB; wx++) if (rq_dirty[wy][wx]) ao_region(wx * BM_BLK, wy * BM_BLK, wx * BM_BLK + BM_BLK, wy * BM_BLK + BM_BLK);
      T = gfx_hb(); if (T - T0 > dbg_ws[3]) dbg_ws[3] = T - T0; T0 = T;
      roof_dirty = keep_r; ao_dirty = keep_a; }                                  // (the lots' own builders flag the whole map)
    for (int y = 0; y < MH; y++) lifeMap[y][MW] = 0;
}
static void window_keep(void) {                  // what was built in the window, kept aside before it goes
    if (world_zone != ZONE_CITY || world_wbx < 0) return;
    for (int wy = 0; wy < WB; wy++) for (int wx = 0; wx < WB; wx++) blk_keep(wx, wy);
}
COLD void world_open_at(int cbx, int cby) {          // the window round block (cbx, cby): a new arrival, a taxi ride
    window_keep();
    world_stamp++;
    world_wbx = CLAMP(cbx - WB / 2, 0, BM_N - WB); world_wby = CLAMP(cby - WB / 2, 0, BM_N - WB);
    nhomes[ZONE_CITY] = 0;
    levels_clear(UP);
    memset(wdirty,0,sizeof wdirty);memset(gen_pend,0,sizeof gen_pend);gen_npend=0;
    // 80x80 is backing storage; only 4x18=72 tiles belong to this city.
    // Erase the unused fringe left behind by other zones or old layouts.
    for(int y=0;y<MH;y++){
        int x=y<CITY_TILES?CITY_TILES:0;
        memset(&lifeMap[y][x],'.',MW-x);memset(&floorMap[y][x],FL_GRASS,MW-x);
        memset(&wallMap[y][x],0,MW-x);lifeMap[y][MW]=0;
    }
    for (int wy = 0; wy < WB; wy++) for (int wx = 0; wx < WB; wx++) gen_block(wx, wy);
    ao_dirty = 1; roof_dirty = 1;
#ifdef ROAD_AUDIT
    if (!ra_busy && !dbg_ra[8]) ra_sweep(cbx, cby);
#endif
}
// The move can wait: as you step into an edge block the window's own edge is still 16 tiles off. It waits for a frame with the time to
// spare before its vblank (main: world_stream_spare, after the frame is drawn), and goes in the update anyway when you are within 5 tiles
// of the edge or it has waited 150 frames. A move costs about 250 hb: in a frame of its own it took a 3-vblank frame to 4.
int world_stream_want, world_stream_hb = 260, dbg_ws_spare;
static int ws_wait;
int world_stream_now(int ptx, int pty, int *dtx, int *dty, int now);
int world_stream(int ptx, int pty, int *dtx, int *dty) { return world_stream_now(ptx, pty, dtx, dty, 0); }
int world_stream_now(int ptx, int pty, int *dtx, int *dty, int now) {
    *dtx = *dty = 0; world_stream_want = 0;
    if(world_zone!=ZONE_CITY||world_wbx<0||!stream_tile_valid(ptx,pty,WB,BM_BLK))return 0;
    int bxp = ptx / BM_BLK, byp = pty / BM_BLK, sx = (bxp >= WB - 1) - (bxp <= 0), sy = (byp >= WB - 1) - (byp <= 0);   // (in one of the two middle blocks: the window stays; further out it moves)
    if (world_wbx + sx < 0 || world_wbx + sx > BM_N - WB) sx = 0;
    if (world_wby + sy < 0 || world_wby + sy > BM_N - WB) sy = 0;
    // Service one pending lot per ordinary update, even while a rebase is
    // waiting for spare time. The camera is still in the current origin.
    if(!now&&gen_npend>0){
        int next=stream_pick_generation(&gen_pend[0][0],WB,BM_BLK,
            ptx,pty,cam.eye.vx/TILE,-cam.eye.vz/TILE);
        if(next>=0)gen_one(next%WB,next/WB);else gen_npend=0;
    }
    if(!sx&&!sy){ws_wait=0;return 0;}
    if (!now) {
        int edge = 1 << 20;                                                       // tiles left to the window's edge, the way it would move
        if (sx > 0) edge = MIN(edge, WB * BM_BLK - 1 - ptx); if (sx < 0) edge = MIN(edge, ptx);
        if (sy > 0) edge = MIN(edge, WB * BM_BLK - 1 - pty); if (sy < 0) edge = MIN(edge, pty);
        if (edge > 5 && ws_wait < 150) { ws_wait++; world_stream_want = 1; return 0; }
    }
    { int t0 = gfx_hb(); window_shift(sx, sy); int t = gfx_hb() - t0;
      world_stream_hb = t > world_stream_hb ? t : world_stream_hb - ((world_stream_hb - t) >> 2); }   // (what a move costs: the most lately, easing down)
    ws_wait = 0;
    *dtx = sx * BM_BLK; *dty = sy * BM_BLK;
    return 1;
}
void world_arrival(int set, int *px, int *py) {  // where a bus or a taxi drops you in a town: the street by its square
    const Settle *s = bm_set(set); if (!s) s = bm_set(0);
    if (!s) { *px = MW / 2; *py = MH / 2; return; }
    world_open_at(s->x, s->y);
    *px = (s->x - world_wbx) * BM_BLK + 9; *py = (s->y - world_wby) * BM_BLK + BM_LOT0 / 2;
}
int world_block_info(int wx, int wy, BInfo *b) { if (world_wbx < 0) return 0; bm_block(world_wbx + wx, world_wby + wy, b); return 1; }
void world_gh_reset(void);
void world_new_seed(u32 seed) { wsalt = seed; world_wbx = world_wby = -1; edit_init(); own.used = 0; pb_reset(); world_gh_reset(); }
void world_gen_city(void) { nhomes[ZONE_CITY] = 0; world_wbx = world_wby = -1; }   // (the window is built where you arrive: world_arrival, world_open_at)

COLD void world_switch(int z) {
    ao_dirty = 1;
    if (z == world_zone) return;
    if (world_zone == ZONE_CITY) {                    // leaving SAN BOREAS: what you built is kept aside; the window (and its storeys) is let go
        window_keep();
        levels_clear(lvown[ZONE_CITY]); world_wbx = world_wby = -1; nhomes[ZONE_CITY] = 0;
    } else {
        zone_keep(world_zone);
    }
    world_zone = z; UP = lvown[z]; roof_dirty = 1; world_stamp++;
    if (z == ZONE_CITY) { world_gen_city(); return; }
    int made = zp_made[z];
    if (!made) levels_clear(UP);
    if (made) { zone_restore(z); zone_drop(z); }   // (back: the live tiles are the place now, its keep let go)
    else if (z == ZONE_ISLAND) world_gen_island();
    else if (z == ZONE_TOWN) world_gen_town();
    else if (z == ZONE_CITY) world_gen_city();
    else world_gen();
}
void world_reset_all(void) {
    for (int i = 0; i < ZONE_N; i++) nhomes[i] = 0;
    pb_reset();
    ao_dirty = 1; for (int i = 0; i < ZONE_N; i++) { if (i < ZONE_CITY) zone_drop(i); levels_clear(lvown[i]); } world_zone = ZONE_HOME; UP = lvown[0]; world_gen(); }
char world_at(int mx, int my) { return world_at_l(world_lvl, mx, my); }
static int is_wall(char c) { return c == 'W' || c == 'w' || c == 'E' || c == 'e' || c == 'f'; }
int world_chat_open(int level, int mx, int my) {
    char c = world_at_l(level, mx, my);
    return c != ' ' && !is_wall(c);
}
static int world_covered0(int mx, int my);
// (asked for every step by every walker for every tile it looks at: on the ground floor the answer is kept, bit by bit, until the world changes)
static u32 cov_known[MH][(MW + 31) / 32], cov_val[MH][(MW + 31) / 32]; static int cov_stamp = -1, cov_wx, cov_wy, cov_zone;
int world_covered(int mx, int my) {
    if (world_lvl > 0 || mx < 0 || my < 0 || mx >= MW || my >= MH) return world_covered0(mx, my);
    if (cov_stamp != world_stamp || cov_wx != world_wbx || cov_wy != world_wby || cov_zone != world_zone) {
        memset(cov_known, 0, sizeof cov_known); cov_stamp = world_stamp; cov_wx = world_wbx; cov_wy = world_wby; cov_zone = world_zone; }
    u32 bit = 1u << (mx & 31); int w = mx >> 5;
    if (!(cov_known[my][w] & bit)) { cov_known[my][w] |= bit; if (world_covered0(mx, my)) cov_val[my][w] |= bit; else cov_val[my][w] &= ~bit; }
    return (cov_val[my][w] & bit) != 0;
}
static int world_covered0(int mx, int my) {   // a tile under the far end of a long thing (a bed) from a neighbour's tile: the neighbour's tile owns it; or under a car parked on a drive
    if (world_lvl <= 0 && world_zone == ZONE_CITY && bm_gen >= 7 && traffic_pcar_tile(mx, my)) return 1;
    for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
        if (!(dx | dy)) continue;
        int x = mx + dx, y = my + dy; if (x < 0 || y < 0 || x >= MW || y >= MH) continue;
        char ch = world_lvl <= 0 ? lifeMap[y][x] : world_at(x, y);   // (most neighbours are bare floor: no call for them)
        if (ch == '.' || ch == ' ') continue;
        int fw, fl; if (!items_foot(ch, &fw, &fl)) continue;
        int r = world_item_facing(x, y) & 3;
        for (int da = 0; da < fw; da++) for (int db = 0; db < fl; db++) {
            if (!(da | db)) continue;
            int tx = r == 0 ? da : r == 1 ? db : r == 2 ? -da : -db, ty = r == 0 ? db : r == 1 ? -da : r == 2 ? -db : da;
            if (tx == -dx && ty == -dy) return 1;
        }
    }
    return 0;
}
static int world_walkable0(int mx, int my);
// (the walkers, the route searches and the straight-line checks ask this for every tile they look at, every step: on the ground floor
//  it reads the maps straight, and a bare floor tile's answer is world_covered's kept bit)
// world_walkable rejects ungenerated and out-of-window city cells.
int world_free_arrival(int x,int y,const u16 *used,int n){
    return bore_arrival_cell(x,y,MW,MH,used,n,world_walkable);
}
int world_walkable(int mx,int my){
    if(!city_tile_valid(mx,my))return 0;
    if(world_lvl!=0||(unsigned)mx>=MW||(unsigned)my>=MH)return world_walkable0(mx,my);
    // No actor may enter a lot before its real collision map exists.
    if(world_zone==ZONE_CITY&&world_wbx>=0&&gen_pend[my/BM_BLK][mx/BM_BLK])return 0;
    char c = lifeMap[my][mx];
    if (c == '.') return floorMap[my][mx] != FL_WATER && !world_covered(mx, my);
    if (is_wall(c) || c == ' ' || floorMap[my][mx] == FL_WATER) return 0;
    if (c == 'D' || c == 'P' || c == 'B') return 1;
    return !items_blocking(c);
}
static int world_walkable0(int mx, int my) {
    char c = world_at(mx, my);
    if (is_wall(c) || c == ' ') return 0;                       // (' ': open air on an upper storey)
    if (world_lvl == 0 && mx >= 0 && my >= 0 && mx < MW && my < MH && floorMap[my][mx] == FL_WATER) return 0;
    if (c == '.') return !world_covered(mx, my);
    if (c == 'D' || c == 'P' || c == 'B') return 1;
    return !items_blocking(c);
}
int world_floor_y(int mx, int my) { (void)mx; (void)my; return 0; }
void world_find(char ch, int *mx, int *my) {
    for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) if (lifeMap[y][x] == ch) { *mx = x; *my = y; return; }
    *mx = -1; *my = -1;
}
int world_count(char ch) { int n = 0; for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) if (lifeMap[y][x] == ch) n++; return n; }
static int item_open(int x, int y) { if (x < 0 || y < 0 || x >= MW || y >= MH) return 0; char c = world_at(x, y); return c == '.' || c == 'D' || c == 'B' || c == 'P' || c == 'r'; }
// the arrays the drawing reads: the ground's, or (while a storey above is drawn) that storey's - pointed at, never copied
static char (*dm)[MW + 1] = lifeMap; static u8 (*dfl)[MW] = floorMap, (*dwp)[MW] = wallMap;
int world_item_facing(int x, int y) {
    static const signed char dx[4] = { 0, 1, 0, -1 }, dy[4] = { 1, 0, -1, 0 };
    char c = world_at(x, y);
    if (items_rotates(c) && x >= 0 && y >= 0 && x < MW && y < MH) {   // a turn the player chose in build mode: bit 7 of the item's (otherwise unused) wall cell, bits 0-1 the facing
        u8 w; if (world_lvl <= 0) w = wallMap[y][x]; else { const Level *Lv = lv_get(world_lvl - 1); w = Lv ? Lv->wp[y][x] : 0; }
        if (w & 0x80) return w & 3;
    }
    if (c == 'h' || c == ';')                     // a seat at a table, a desk, a counter, a mirror or a computer faces it
        for (int d = 0; d < 4; d++) { char n = world_at(x + dx[d], y + dy[d]); if (n == 't' || n == 'd' || n == 'y' || n == '`' || n == '[' || n == '?') return d; }
    if (c == '[' || c == 'd' || c == '`')         // ... and the desk, the computer or the mirror faces its chair
        for (int d = 0; d < 4; d++) if (world_at(x + dx[d], y + dy[d]) == 'h') return d;
    for (int d = 0; d < 4; d++) if (item_open(x + dx[d], y + dy[d]) && !item_open(x + dx[(d + 2) & 3], y + dy[(d + 2) & 3])) return d;
    for (int d = 0; d < 4; d++) if (item_open(x + dx[d], y + dy[d])) return d;
    return 0;
}
int world_along(int x, int y, char ch) {
    int ax = (x > 0 && dm[y][x - 1] == ch) + (x < MW - 1 && dm[y][x + 1] == ch), ay = (y > 0 && dm[y - 1][x] == ch) + (y < MH - 1 && dm[y + 1][x] == ch);
    if (!ax && !ay && x > 0 && y > 0 && x < MW - 1 && y < MH - 1) {   // on its own: along the walk it stands on (a bench on a pavement along y runs along y, not across it)
        int f = dfl[y][x]; ax = (dfl[y][x - 1] == f) + (dfl[y][x + 1] == f); ay = (dfl[y - 1][x] == f) + (dfl[y + 1][x] == f);
        return !(ay == 2 && ax < 2);
    }
    return !(ay > 0 && ax == 0);
}
int world_room_score(int mx, int my) {
    int kinds = 0;
    for (int y = my - 2; y <= my + 2; y++) for (int x = mx - 2; x <= mx + 2; x++) {
        char c = world_at(x, y);
        if (c == 'F') kinds |= 1; if (c == 'T') kinds |= 2; if (c == 'S') kinds |= 4; if (c == 'H') kinds |= 8; if (c == 'C' || c == 'U' || c == 'h') kinds |= 16;
        if (c == 'v' || c == 'R' || c == 'A') kinds |= 32; if (c == 'p' || c == 'l' || c == 'r' || c == 'q' || c == 'V' || c == 'g' || c == '3' || c == '6' || c == CH_BUSH) kinds |= 64;
    }
    int n = 0; for (int i = 0; i < 7; i++) if (kinds >> i & 1) n++;
    if (world_zone == ZONE_ISLAND) return MIN(100, 65 + n * 10);   // (the island: the sea air, the palms, the quiet; nobody minds the lack of a sofa)
    if (world_lvl <= 0 && mx >= 0 && my >= 0 && mx < MW && my < MH && floorMap[my][mx] >= FL_GRASS) return MIN(100, 55 + n * 15);   // (out of doors: the street, a park; fine for now)
    return MIN(100, n * 20);
}

// ---- drawing ----
static int frame_t, nc_tick;   // (nc_tick: one a world_draw)
// the floor's contact shading: how many walls stand round each floor corner, worked out when the map changes
static u8 ao[MH + 1][MW + 1];
int world_stamp;
void world_touched(void) { ao_dirty = 1; roof_dirty = 1; world_stamp++; }
static u32 ao_gen;                                      // (bumped whenever the contact shading is worked out again: the floor's light cache keys on it)
static inline int wall0(int x, int y) { return (x < 0 || y < 0 || x >= MW || y >= MH) ? 1 : is_wall(lifeMap[y][x]); }   // (past the edge: a wall)
static void ao_region(int X0, int Y0, int X1, int Y1) {   // the corners [X0..X1] x [Y0..Y1]: how many of the four tiles round each are walls
    X1 = MIN(X1, MW); Y1 = MIN(Y1, MH); ao_gen++;
    for (int Y = Y0; Y <= Y1; Y++) for (int X = X0; X <= X1; X++) ao[Y][X] = (u8)(wall0(X - 1, Y - 1) + wall0(X, Y - 1) + wall0(X - 1, Y) + wall0(X, Y));
}
static void ao_update(void) {
    static u8 r0[MW + 2], r1[MW + 2]; ao_gen++;                     // two rows of wall flags (x = -1 .. MW), past the edge a wall
    memset(r0, 1, sizeof r0);
    for (int Y = 0; Y <= MH; Y++) {
        if (Y < MH) { const char *row = lifeMap[Y]; r1[0] = r1[MW + 1] = 1; for (int x = 0; x < MW; x++) r1[x + 1] = (u8)is_wall(row[x]); }
        else memset(r1, 1, sizeof r1);
        u8 *o = ao[Y]; for (int X = 0; X <= MW; X++) o[X] = (u8)(r0[X] + r0[X + 1] + r1[X] + r1[X + 1]);
        memcpy(r0, r1, sizeof r0);
    }
    ao_dirty = 0;
}
static inline int ao_corner(int X, int Y, int L) { int n = ao[Y][X]; return n ? L * (100 - 16 * n) / 100 : L; }
static inline int near_wall(int mx, int my) { return ao[my][mx] | ao[my][mx + 1] | ao[my + 1][mx] | ao[my + 1][mx + 1]; }
// ---- corner caches: a tile corner is shared by four tiles, so it is transformed once a frame (per layer) and kept here ----
#define CW 28                                        // the window the caches cover, in tiles (the draw range is 25)
// One bit per corner. Every change of layer, lift or roof profile
// starts an empty projection window, even after repeated same-frame changes.
_Static_assert(CW < 32, "roof validity mask must cover the inclusive edge");
typedef struct { XV v[CW + 1][CW + 1]; u32 valid[CW + 1]; int x0, y0; } CornerCache;
// roofs_draw runs after the last layer and before voxel preparation.
// Its projection cache is reset for each profile and never crosses passes.
// Share the same aligned workspace that those passes and pathfinding use.
extern s16 bfs_par[MH][MW] __attribute__((aligned(8)));
_Static_assert(sizeof(CornerCache) <= sizeof(bfs_par) && _Alignof(CornerCache) <= 8, "roof projection scratch");
#define cc_roof (*(CornerCache *)(void *)bfs_par)
static void cc_begin(CornerCache *c, int x0, int y0) {
    c->x0 = x0; c->y0 = y0;
    memset(c->valid, 0, sizeof c->valid);
}
static XV cc_tmp[8]; static int cc_tmpi;

// ---- the near plane. A quad with a corner behind the eye used to be thrown away whole, so a floor under you or a wall beside you simply
// vanished (and a close one that reached past the GPU's 1023x511 polygon size, or the GTE's +-1024 screen, came out bent or missing). Now such
// a quad is cut along a plane just in front of the eye and drawn from what is in front of it. In first person a quad near the eye is also
// split into pieces, so no piece is huge on the screen and the PlayStation's flat texture warp stays small. View space, whole numbers. ----
#define NC_Z 56                         // the cutting plane's depth (the GPU's own drop is Z_NEAR, 40)
#define NC_NEAR_FP 520                  // first person: a quad whose nearest corner is closer than this goes this way too
#define NC_NEAR_TP 2600                 // third person: close and running away from the eye goes this way too (the floor and walls near you)
#define NC_ROOM 6144                    // ...and none while the packet buffer has less than this left (a cut piece is 52 bytes: a frame near the limit stops cutting before it drops anything)
#define NC_BUDGET 400                   // pieces a frame may be split into past the first cut (keeps a crowded view from costing a frame)
#ifdef AB_CFG
extern volatile u8 ab_par[20];
#define AB_PAR(k, d) (ab_par[4 + (k)] ? ab_par[4 + (k)] : (d))
#else
#define AB_PAR(k, d) (d)
#endif
#ifndef NC_E2
#define NC_E2 AB_PAR(8, 12)               // a piece over NC_BIG px is cut until its px x (depth change / nearest depth) is under this (12: about 3 px at the worst place)
#endif
#ifndef NC_BIG
#define NC_BIG 90
#endif
#define NC_WDIV AB_PAR(0, 6)
#define NC_WW AB_PAR(1, 44)
#define NC_WH AB_PAR(2, 36)
int nc_loose;                           // 1 only on the speed helper's last step (set in main.c): far pieces are cut less
#ifndef NC_WW
#define NC_WW 44                        // ...and it is wider than this or taller than NC_WH on the screen (strict: the floor holds its texture as the camera moves)
#define NC_WH 36
#endif
#ifndef NC_WDIV
#define NC_WDIV 6
#endif
#define NC_LOOSE_Z 1100                 // the speed helper's very last step cuts less (1/4 deeper, 96 x 72 px), but only for pieces at least this far from the eye
#define NC_BIGW 880                     // a piece wider or taller than this (px) is cut in two
#define NC_BIGH 460
#ifndef NC_UVR
#define NC_UVR 128
#endif
#ifndef NC_DEPTH
#define NC_DEPTH 8                      // a quad is split at most this many times (a wall right in front of the camera needs more than five: the title room)
#endif
#define NXY(v) ((u32)(u16)(v)->x | ((u32)(u16)(v)->y << 16))
typedef struct { int x, y, z, u, v, r, g, b, sx, sy; } NV;   // a corner: view-space position, texel, colour; and where it lands on the screen
// (worked out once, when the corner is made, if it is in front of the cutting plane: a piece cut in two keeps its corners' places, so each is
// projected once however often the pieces round it are split; it used to be every piece, every corner, two divisions each)
static __attribute__((noinline)) void nc_proj(NV *o) {   // (the world GTE's active lens, including the third-person dolly: n = H / z in 16.16, then x * n rounded DOWN. A fixed 230 here made clipped walls/floors meet ordinary 260-focal geometry at different pixels. The impostor pass temporarily scales the GTE alone; it never uses this world-space path.)
    if (o->z >= NC_Z) { int n = ((gfx_focal << 17) / o->z + 1) >> 1; if (n > 0x1ffff) n = 0x1ffff; o->sx = CENTER_X + ((o->x * n) >> 16); o->sy = CENTER_Y + ((o->y * n) >> 16); } }
#ifdef NC_STAT
int dbg_nc[64];
#endif
static NV nq_c[4]; static int nq_tex, nq_cull; static u32 nq_tp, nq_cl;
#ifndef AB_SKIP
#define AB_SKIP 0   // (test builds: a bit mask that leaves prim types out, to find which one draws a flaw: 1 wall faces, 2 wall tops, 4 pieces from nc_put, 8 no cutting/splitting at all)
#endif
static __attribute__((noinline)) int nc_need_big(const XV *a, const XV *b, const XV *c, const XV *d, int z, int dz) {   // (a quad that is big on the screen and only a little slanted: kept out of the inline test)
    int ex = MAX(MAX(a->x, b->x), MAX(c->x, d->x)) - MIN(MIN(a->x, b->x), MIN(c->x, d->x));
    int ey = MAX(MAX(a->y, b->y), MAX(c->y, d->y)) - MIN(MIN(a->y, b->y), MIN(c->y, d->y));
    return MAX(ex, ey) > NC_BIG && dz * MAX(ex, ey) > NC_E2 * z;
}
static inline int nc_depth_ratio(int dz, int z, int divisor) {
    // Callers have 0 < z < NC_NEAR_TP, dz >= 0 and divisor in 1..255.
    // For positive integers dz > z/divisor iff dz*divisor > z. Short
    // circuit a large depth range before multiplying: the remaining
    // product is at most 2599*255, even for the configurable warp ratio.
    return dz > z || dz * divisor > z;
}
static inline int nc_need4(const XV *a, const XV *b, const XV *c, const XV *d) {   // 1: this quad goes the careful way
    if (AB_SKIP & 8) return 0;
    int z = MIN(MIN(a->z, b->z), MIN(c->z, d->z));
    if (z < Z_NEAR) return 1;
    if (world_fp) return z < NC_NEAR_FP;
    if (z >= NC_NEAR_TP) return 0;
    // third person: a quad that runs away from the eye swims; so does a big one that is only a little slanted (the flat warp's error is about its size on the screen
    // times how much its depth changes as a share of its nearest depth, over 4: past NC_E2 a big one is cut as well, the title room's wall)
    int dz = MAX(MAX(a->z, b->z), MAX(c->z, d->z)) - z;
    if (nc_depth_ratio(dz, z, 6)) return 1;
    return dz > 0 && nc_need_big(a, b, c, d, z, dz);
}
static void nc_lerp(NV *o, const NV *p, const NV *q, int t) {
    o->x = p->x + (((q->x - p->x) * t) >> 12); o->y = p->y + (((q->y - p->y) * t) >> 12); o->z = p->z + (((q->z - p->z) * t) >> 12);
    o->u = p->u + (((q->u - p->u) * t) >> 12); o->v = p->v + (((q->v - p->v) * t) >> 12);
    o->r = p->r + (((q->r - p->r) * t) >> 12); o->g = p->g + (((q->g - p->g) * t) >> 12); o->b = p->b + (((q->b - p->b) * t) >> 12);
}
static inline void nc_mid(NV *o, const NV *p, const NV *q) {   // the halfway corner (a piece is cut in two from its own corners: no work from the whole quad each time)
    o->x = (p->x + q->x) >> 1; o->y = (p->y + q->y) >> 1; o->z = (p->z + q->z) >> 1;
    o->u = (p->u + q->u) >> 1; o->v = (p->v + q->v) >> 1;
    o->r = (p->r + q->r) >> 1; o->g = (p->g + q->g) >> 1; o->b = (p->b + q->b) >> 1;
    nc_proj(o);
}
static int nc_clip(const NV *const *in, NV *out) {   // the polygon (4 corners round) cut to the front of the plane: 0 to 5 corners
    int n = 0;
    for (int i = 0; i < 4; i++) {
        const NV *p = in[i], *q = in[(i + 1) & 3];
        int pin = p->z >= NC_Z, qin = q->z >= NC_Z;
        if (pin) out[n++] = *p;
        if (pin != qin) { nc_lerp(&out[n], p, q, ((NC_Z - p->z) * 4096) / (q->z - p->z)); out[n].z = NC_Z; nc_proj(&out[n]); n++; }
    }
    return n;
}
// nc_quad starts with byte channels; midpoint and clipped-edge interpolation
// are convex, so every generated channel remains in 0..255.
static inline u32 nc_rgb(const NV *n) { return (u32)n->r | ((u32)n->g << 8) | ((u32)n->b << 16); }
static int nq_u0, nq_u1, nq_v0, nq_v1;   // (the quad's own texel range: a cut piece never reads past it, so it cannot pick up the next texture in the page)
static inline u32 nc_uv(const NV *n) {   // 8.8 texels retain fractional positions through subdivision.
#if NC_UVR >= 0 && NC_UVR < 256
    // Convex interpolation stays between the original integer texels.
    // Adding a fractional rounding bias cannot escape those endpoints.
    return (u32)((n->u + NC_UVR) >> 8) | ((u32)((n->v + NC_UVR) >> 8) << 8);
#else
    // Preserve nonstandard compile-time rounding experiments as well.
    return (u32)CLAMP((n->u + NC_UVR) >> 8, nq_u0, nq_u1) | ((u32)CLAMP((n->v + NC_UVR) >> 8, nq_v0, nq_v1) << 8);
#endif
}
// one primitive: a, b, c, d in the order the GPU strips them (a b / c d), the corners' view-space data alongside
static void nc_put(const XV *a, const XV *b, const XV *c, const XV *d, const NV *na, const NV *nb, const NV *nc, const NV *nd) {
    if (AB_SKIP & 4) return;
#ifdef NC_STAT
    { static int fr_ = -1, n_; if (fr_ != nc_tick) { fr_ = nc_tick; n_ = 0; dbg_nc[4]++; } if (++n_ > dbg_nc[3]) dbg_nc[3] = n_; dbg_nc[5]++; }
#endif
    if (nq_cull && (b->x - a->x) * (d->y - a->y) - (d->x - a->x) * (b->y - a->y) <= 0) return;   // facing away
    u32 c0 = nc_rgb(na), c1 = nc_rgb(nb), c2 = nc_rgb(nc), c3 = nc_rgb(nd);
    int tex_ = nq_tex;
    if (AB_SKIP & 32) { static u32 hh_; hh_ = hh_ * 1664525u + 1013904223u; c0 = c1 = c2 = c3 = (hh_ >> 8) | 0x606060u; tex_ = 0; }   // (test: every piece one colour of its own)
    int otz = (a->z + b->z + c->z + d->z) >> 4;
    if (gfx_fog_on) { c0 = gfx_fog_apply(c0, otz); c1 = gfx_fog_apply(c1, otz); c2 = gfx_fog_apply(c2, otz); c3 = gfx_fog_apply(c3, otz); }
    if (tex_) {
        u32 *q = xv_alloc(13); if (!q) return;
        q[1] = c0 | 0x3c000000u; q[2] = NXY(a); q[3] = nc_uv(na) | nq_cl;
        q[4] = c1;               q[5] = NXY(b); q[6] = nc_uv(nb) | nq_tp;
        q[7] = c2;               q[8] = NXY(c); q[9] = nc_uv(nc);
        q[10] = c3;              q[11] = NXY(d); q[12] = nc_uv(nd);
        xv_link(q, 12, otz);
    } else {
        u32 *q = xv_alloc(9); if (!q) return;
        q[1] = c0 | 0x38000000u; q[2] = NXY(a); q[3] = c1; q[4] = NXY(b); q[5] = c2; q[6] = NXY(c); q[7] = c3; q[8] = NXY(d);
        xv_link(q, 8, otz);
    }
}
/* Clip/project a piece and either emit it or choose its split axis. Keep
 * these temporary polygon buffers out of the recursive call chain: the
 * stock PS1's SDK CD heap shares the remaining RAM with the normal stack.
 * Return 0 when finished, 1 to split along s, or 2 to split along t. */
static __attribute__((noinline)) int nc_piece_action(const NV *p0, const NV *p1, const NV *p2, const NV *p3, int depth) {
    NV o_[5]; const NV *o[5];
    int n = 4, behind = (p0->z < NC_Z) + (p1->z < NC_Z) + (p2->z < NC_Z) + (p3->z < NC_Z);
    if (behind == 4) return 0;                                                                // all behind the plane
    int x0 = 1 << 20, x1 = -(1 << 20), y0 = 1 << 20, y1 = -(1 << 20), zlo = 1 << 30, zhi = 0;
    if (behind) {
        const NV *const P[4] = { p0, p1, p2, p3 };
        n = nc_clip(P, o_); if (n < 3) return 0;
        for (int i = 0; i < n; i++) {
            o[i] = &o_[i];
            int sx = o_[i].sx, sy = o_[i].sy, z = o_[i].z;
            if (sx < x0) x0 = sx; if (sx > x1) x1 = sx; if (sy < y0) y0 = sy; if (sy > y1) y1 = sy;
            if (z < zlo) zlo = z; if (z > zhi) zhi = z;
        }
    } else {
        // The common uncut quad has four known corners. Pairwise bounds
        // avoid the variable polygon's pointer traversal and loop control.
        // Retain the original sentinel limits for identical decisions.
        o[0] = p0; o[1] = p1; o[2] = p2; o[3] = p3;
        x0 = MIN(x0, MIN(MIN(p0->sx, p1->sx), MIN(p2->sx, p3->sx)));
        x1 = MAX(x1, MAX(MAX(p0->sx, p1->sx), MAX(p2->sx, p3->sx)));
        y0 = MIN(y0, MIN(MIN(p0->sy, p1->sy), MIN(p2->sy, p3->sy)));
        y1 = MAX(y1, MAX(MAX(p0->sy, p1->sy), MAX(p2->sy, p3->sy)));
        zlo = MIN(zlo, MIN(MIN(p0->z, p1->z), MIN(p2->z, p3->z)));
        zhi = MAX(zhi, MAX(MAX(p0->z, p1->z), MAX(p2->z, p3->z)));
    }
    if (x1 < 0 || x0 >= SCREEN_W || y1 < 0 || y0 >= SCREEN_H) return 0;                       // off the screen
    int sw = x1 - x0, sh = y1 - y0;
    int big = sw > NC_BIGW || sh > NC_BIGH || x0 < -1000 || x1 > 1000 || y0 < -1000 || y1 > 1000;   // too big for the GPU to draw (a polygon over 1023 wide or 511 tall is dropped; its corners must be inside +-1024)
    int warp = 0;   // a textured piece running away from the eye: it would swim (the PlayStation maps a quad flat, not in perspective)
    if (nq_tex) {
        if (world_fp) warp = zhi * 2 > zlo * 3 && zlo < NC_NEAR_FP && (sw > 64 || sh > 48);
        else if (nc_loose && zlo >= NC_LOOSE_Z) warp = zlo < NC_NEAR_TP && zhi - zlo > (zlo >> 2) && (sw > 96 || sh > 72);
        else warp = zlo < NC_NEAR_TP && ((nc_depth_ratio(zhi - zlo, zlo, NC_WDIV) && (sw > NC_WW || sh > NC_WH)) || (MAX(sw, sh) > NC_BIG && (zhi - zlo) * MAX(sw, sh) > NC_E2 * zlo));
    }
    if (warp && depth > 0) { static int fr_ = -1, cnt_; if (fr_ != nc_tick) { fr_ = nc_tick; cnt_ = 0; } if (++cnt_ > NC_BUDGET || gfx_room() < NC_ROOM) { warp = 0;
#ifdef NC_STAT
        dbg_nc[1]++;
#endif
    } }
#ifdef NC_STAT
    if (warp && depth >= NC_DEPTH) dbg_nc[2]++;
    if (!(big || warp) || depth >= NC_DEPTH) dbg_nc[0]++;
#endif
    if ((big || warp) && depth < NC_DEPTH) {
        int ls, lt;
        if (big) {   // (too big for the GPU: cut across the longer side)
            ls = MAX(ABS(p1->x - p0->x) + ABS(p1->y - p0->y) + ABS(p1->z - p0->z), ABS(p2->x - p3->x) + ABS(p2->y - p3->y) + ABS(p2->z - p3->z));
            lt = MAX(ABS(p3->x - p0->x) + ABS(p3->y - p0->y) + ABS(p3->z - p0->z), ABS(p2->x - p1->x) + ABS(p2->y - p1->y) + ABS(p2->z - p1->z));
        } else {     // (the texture warp: cut across the way the depth changes, so a piece's depth range shrinks fastest: fewer pieces for the same accuracy)
            ls = ABS(p1->z - p0->z) + ABS(p2->z - p3->z); lt = ABS(p3->z - p0->z) + ABS(p2->z - p1->z);
        }
        return ls >= lt ? 1 : 2;
    }
    if (sw > NC_BIGW + 100 || sh > NC_BIGH + 40) return 0;                                     // (split as far as it goes and still too big: leave it)
    if ((AB_SKIP & 16) && (x0 < -1024 || x1 > 1023 || y0 < -1024 || y1 > 1023)) return 0;
    XV v[5];
    for (int i = 0; i < n; i++) { v[i].x = (short)o[i]->sx; v[i].y = (short)o[i]->sy; v[i].z = o[i]->z; }
    if (n == 3) nc_put(&v[0], &v[1], &v[2], &v[2], o[0], o[1], o[2], o[2]);
    else {
        nc_put(&v[0], &v[1], &v[3], &v[2], o[0], o[1], o[3], o[2]);
        if (n == 5) nc_put(&v[0], &v[3], &v[4], &v[4], o[0], o[3], o[4], o[4]);
    }
    return 0;
}
static void nc_piece(const NV *p0, const NV *p1, const NV *p2, const NV *p3, int depth) {   // the piece with these corners, round: (0,0) (1,0) (1,1) (0,1)
    int split = nc_piece_action(p0, p1, p2, p3, depth);
    if (!split) return;
    /* Each parent retains only its own midpoint pair until both children
     * finish. No child references the action helper's expired scratch. */
    NV m0, m1;
    if (split == 1) { nc_mid(&m0, p0, p1); nc_mid(&m1, p3, p2); nc_piece(p0, &m0, &m1, p3, depth + 1); nc_piece(&m0, p1, p2, &m1, depth + 1); }
    else { nc_mid(&m0, p0, p3); nc_mid(&m1, p1, p2); nc_piece(p0, p1, &m1, &m0, depth + 1); nc_piece(&m0, &m1, p2, p3, depth + 1); }
}
// a quad given as its corners a b / c d (world space), a colour and a texel for each, cut and drawn by the above
static void nc_quad(const SVECTOR *a, const SVECTOR *b, const SVECTOR *c, const SVECTOR *d, const u32 *col, int tex, u16 tpage, u16 clut, const u32 *uv, int cull) {
    const SVECTOR *sv[4] = { a, b, c, d };
    const MATRIX *m=&cam.view;
    int tx=render_lift_translation(m->t[0],gfx_lift,m->m[0][1]);
    int ty=render_lift_translation(m->t[1],gfx_lift,m->m[1][1]);
    int tz=render_lift_translation(m->t[2],gfx_lift,m->m[2][1]);
    for(int i=0;i<4;i++){
        int x=sv[i]->vx,y=sv[i]->vy,z=sv[i]->vz;NV *n=&nq_c[i];
        n->x=((m->m[0][0]*x+m->m[0][1]*y+m->m[0][2]*z)>>12)+tx;
        n->y=((m->m[1][0]*x+m->m[1][1]*y+m->m[1][2]*z)>>12)+ty;
        n->z=((m->m[2][0]*x+m->m[2][1]*y+m->m[2][2]*z)>>12)+tz;
        n->u = (int)(uv[i] & 255) << 8; n->v = (int)((uv[i] >> 8) & 255) << 8;
        n->r = (int)(col[i] & 255); n->g = (int)((col[i] >> 8) & 255); n->b = (int)((col[i] >> 16) & 255);
        nc_proj(n);
    }
    nq_u0 = nq_v0 = 255; nq_u1 = nq_v1 = 0;
    for (int i = 0; i < 4; i++) { int u_ = nq_c[i].u >> 8, v_ = nq_c[i].v >> 8; if (u_ < nq_u0) nq_u0 = u_; if (u_ > nq_u1) nq_u1 = u_; if (v_ < nq_v0) nq_v0 = v_; if (v_ > nq_v1) nq_v1 = v_; }
    nq_tex = tex; nq_cull = cull; nq_tp = (u32)tpage << 16; nq_cl = (u32)clut << 16;
    if (nq_c[0].z < NC_Z && nq_c[1].z < NC_Z && nq_c[2].z < NC_Z && nq_c[3].z < NC_Z) return;
    nc_piece(&nq_c[0], &nq_c[1], &nq_c[3], &nq_c[2], 0);
}
// a flat quad (what gfx_quad_f drew), near-plane safe
static void wquad_f(const SVECTOR *a, const SVECTOR *b, const SVECTOR *c, const SVECTOR *d, int r, int g, int b8, int cull) {
    SVECTOR sv[4] SVEC_ALIGN; sv[0] = *a; sv[1] = *b; sv[2] = *c; sv[3] = *d;
    XV xv[4]; gfx_xform(sv, xv, 4);
    u32 col = gfx_grade_flat((u32)CLAMP(r, 0, 255) | ((u32)CLAMP(g, 0, 255) << 8) | ((u32)CLAMP(b8, 0, 255) << 16));
    if (nc_need4(&xv[0], &xv[1], &xv[2], &xv[3])) {
        const u32 cc[4] = { col, col, col, col }, uv0[4] = { 0, 0, 0, 0 };
        nc_quad(&sv[0], &sv[1], &sv[2], &sv[3], cc, 0, 0, 0, uv0, cull); return;
    }
    gfx_emit_f4(&xv[0], &xv[1], &xv[2], &xv[3], col, cull);
}
// for items.c: a prop's face (corners a b / c d, world space) cut at the near plane and split so it holds its perspective
int world_nc_need(const XV *a, const XV *b, const XV *c, const XV *d) { return nc_need4(a, b, c, d); }
void world_nc_quad(const SVECTOR *a, const SVECTOR *b, const SVECTOR *c, const SVECTOR *d, const u32 *col, int tex, u16 tpage, const u32 *uv, int cull) {
    nc_quad(a,b,c,d,col,tex,tpage,0,uv,cull); // nc_quad already applies the GTE's lift
}
// ---- the hills: the ground's height (units up) at a tile corner, from the land's block heights; towns are level ----
int world_hills_on(void) {
#if EXP==1
    return 0;
#endif
    return world_zone == ZONE_CITY && world_wbx >= 0 && world_lvl == 0; }
static int gh_raw0(int ax,int ay){return bm_ground_corner(ax,ay);}
// The land far past the window (the far view's ground quads, its roads, buildings and trees) asks for the same few hundred corners every
// frame, each a stack of noise: kept in a small table by the corner's world tile (the land never changes unless it is edited or remade).
// The stock PS1 must retain at least 16 KiB for the SDK heap and CPU stack.
// Reduce only this exact-key memoization table; misses still evaluate the
// same physical surface. Expanded RAM retains the existing 8192-entry path.
#ifdef WALLS_DISC
#define GHF_N 512
#define GHF_SHIFT 23
#else
#define GHF_N 1024
#define GHF_SHIFT 22
#endif
typedef struct { u16 x, y; s16 h; } GhF;
static GhF ghf_small[GHF_N], *ghf = ghf_small; static int ghf_ok, ghf_n = GHF_N, ghf_sh = GHF_SHIFT, ghf_up;   // (8 MB: 8192 of them)
static int gh_raw(int X, int Y) {
    if (world_zone != ZONE_CITY || world_wbx < 0) return 0;
    int ax = world_wbx * BM_BLK + X, ay = world_wby * BM_BLK + Y; if (ax < 0) ax = 0; if (ay < 0) ay = 0;
    if (!ghf_up) { ghf_up = 1; if (ram8) { GhF *p = (GhF *)xalloc(8192 * sizeof(GhF)); if (p) { ghf = p; ghf_n = 8192; ghf_sh = 19; ghf_ok = 0; } } }
    if (!ghf_ok) { memset(ghf, 0xff, (unsigned)ghf_n * sizeof(GhF)); ghf_ok = 1; }
    u32 k = (((u32)ax * 0x9E3779B1u) ^ ((u32)ay * 0x85EBCA6Bu)) >> ghf_sh;
    if (ghf[k].x == (u16)ax && ghf[k].y == (u16)ay) return ghf[k].h;
    { extern int dbg_miss[4]; dbg_miss[0]++; }
    int h = gh_raw0(ax, ay); ghf[k].x = (u16)ax; ghf[k].y = (u16)ay; ghf[k].h = (s16)h; return h;
}
// The ground's height at each corner of the window, kept (the land does not change while the window stays where it is: only a
// move of the window, or a new city, wipes it). It used to be rebuilt every frame, 20 to 30 hb of work for the same numbers.
// Only the 4x4 loaded city uses this cache. Queries beyond its inclusive
// edge still sample absolute terrain through gh_raw, including far roads.
static s16 gh_cache[CITY_TILES + 1][CITY_TILES + 1]; static int gh_cwx = -99, gh_cwy = -99, gh_cok; static u32 gh_gen;
static void gh_cache_clear(int fx, int fy) {
    (void)fx; (void)fy;
    if (!gh_cok || gh_cwx != world_wbx || gh_cwy != world_wby) { gh_cwx = world_wbx; gh_cwy = world_wby; memset(gh_cache, 0x7f, sizeof gh_cache); gh_cok = 1; gh_gen++; }
}
static int gh_live;   // (set through world_draw, when the cache is this window's: a corner is then a table read with no other checks)
static __attribute__((noinline)) int gh_c_slow(int X, int Y) {
    if (world_zone != ZONE_CITY || world_wbx < 0) return 0;
    if (!gh_cok || (unsigned)X > CITY_TILES || (unsigned)Y > CITY_TILES || gh_cwx != world_wbx || gh_cwy != world_wby) return gh_raw(X, Y);
    s16 *c = &gh_cache[Y][X]; if (*c == 0x7f7f) *c = (s16)gh_raw(X, Y);
    return *c;
}
static inline int gh_c(int X, int Y) {   // (inline: asked for a thousand times a frame, from every tile's corners)
    if (gh_live && (unsigned)X <= CITY_TILES && (unsigned)Y <= CITY_TILES) { int v = gh_cache[Y][X]; if (v != 0x7f7f) return v; }
    return gh_c_slow(X, Y);
}
int world_gh_c(int X, int Y) { return gh_c(X, Y); }
int world_gh_epoch;   // (bumped when the land is different: what keeps heights elsewhere keys on it)
void world_gh_reset(void) { gh_cok = 0; ghf_ok = 0; world_gh_epoch++; }   // (a new city: the land is different)
int world_gh(int x, int z);
int world_gh_lot(int x, int z) {   // world_gh, quicker for a point well inside a town's lot (a far building): the lot is a level pad at its block's height
    if (world_zone != ZONE_CITY || world_wbx < 0) return 0;
    int ax = world_wbx * BM_BLK + (x >> 8), ay = world_wby * BM_BLK + ((-z) >> 8);
    if (ax >= 0 && ay >= 0) { int lx = ax % BM_BLK, ly = ay % BM_BLK;
        if (lx >= BM_LOT0 && ly >= BM_LOT0 && lx <= BM_BLK - 2 && ly <= BM_BLK - 2) { int t; int h = bm_hill_t(ax / BM_BLK, ay / BM_BLK, &t); if (t) return h; } }   // (all four corners on the pad: the same height)
    return world_gh(x, z);
}
// After gh_cache_clear, read each row once. The right and bottom
// corners of the loaded window are inclusive.
// Keep the original clockwise fill order for cold or mixed cache entries.
static inline void ground_heights(int x, int y, int X, int Y, int h[4]) {
    if (x < 0 || y < 0 || X > CITY_TILES || Y > CITY_TILES) {
        h[0] = gh_c(x,y); h[1] = gh_c(X,y);
        h[2] = gh_c(X,Y); h[3] = gh_c(x,Y);
        return;
    }
    const s16 *top = gh_cache[y], *bottom = gh_cache[Y];
    h[0] = top[x]; h[1] = top[X]; h[2] = bottom[X]; h[3] = bottom[x];
    if (h[0] == 0x7f7f) h[0] = gh_c_slow(x,y);
    if (h[1] == 0x7f7f) h[1] = gh_c_slow(X,y);
    if (h[2] == 0x7f7f) h[2] = gh_c_slow(X,Y);
    if (h[3] == 0x7f7f) h[3] = gh_c_slow(x,Y);
}
int world_gh(int x, int z) {   // the ground under a point (world units): 0 where it is level
    if (world_zone != ZONE_CITY || world_wbx < 0) return 0;
    int tx = x >> 8, ty = (-z) >> 8, fx = x & 255, fy = (-z) & 255;
    int a = gh_c(tx, ty);
    if (!fx && !fy) return a;   // (on a tile corner, as the far ground's quads and roads are: the other three do not count)
    int b = fx ? gh_c(tx + 1, ty) : a, c = fy ? gh_c(tx, ty + 1) : a, d = fx && fy ? gh_c(tx + 1, ty + 1) : fx ? b : c;
    return render_ground_height(a,b,c,d,fx,fy);
}
static u8 gperm[256]; static int gperm_ok;
static inline int gh8(int x, int y, int k) { return gperm[(gperm[(x + k) & 255] + y) & 255]; }
#ifndef EXP
#define EXP 0
#endif
static inline int gvar(int x, int y) {
#if EXP==2
    return 256;
#endif   // the outdoor floors' patchiness: stains, wear, sun-bleached bits (per corner, so neighbours agree; table lookups, no multiplies)
    if (!gperm_ok) { u32 s = 12345; for (int i = 0; i < 256; i++) gperm[i] = (u8)i; for (int i = 255; i > 0; i--) { s = s * 1664525u + 1013904223u; int k = (int)((s >> 16) % (u32)(i + 1)); u8 t = gperm[i]; gperm[i] = gperm[k]; gperm[k] = t; } gperm_ok = 1; }
    return 214 + (gh8(x, y, 0) >> 4) + (gh8(x >> 2, y >> 2, 91) >> 3) + (gh8(x >> 4, y >> 4, 173) >> 4);   // about 214..291 (256 is plain)
}
// ---- the floor's light, baked. A ground tile's four corner shades (its slope's light, the checker, the contact shading by the walls,
// the grass's and the paving's wandering tint) are the same from frame to frame until the light steps (the time of day), the map or its
// shading changes, the ground's heights change or the window moves: kept here, so a tile seen again costs a table read. A square of
// tiles round wherever they are (a tile's slot is its map position mod the square; its tag says which of the map's squares it holds, if
// it is a 2x2 block's, and if it has four shades or one): 16 x 16 with 2 MB (1.25 KB: the town's draw range, 11 x 11, fits), 32 x 32
// with 8 MB (any range). Only the ground storey (the city's streets) is kept; the storeys above work it out as before ----
static u32 flc_small[16 * 16]; static u8 flc_tag_small[16 * 16];
static u32 *flc_sh = flc_small; static u8 *flc_tag = flc_tag_small; static int flc_b = 4, flc_up;
#define OI_ROW ((MW + 7) / 8)                                   // (draw_layer: the street's things past the range, a bit a tile: in the 1 KB scratchpad)
#ifdef BORE_DC
extern u8 dc_scratchpad[1024];   // (Dreamcast: the PS1 scratchpad is a plain array)
#define oi_bits ((volatile u8 *)dc_scratchpad)
#else
#define oi_bits ((volatile u8 *)0x1f800000u)
#endif
static int flc_on; static const u32 *flc_lut; static u32 flc_key[8] = { 0xffffffffu };
static void flc_frame(void) {   // (world_draw, each frame: throws the cache away when what it was worked out from has changed)
    if (!flc_up) { flc_up = 1; if (ram8) { u32 *p = (u32 *)xalloc(32 * 32 * 4); u8 *t = (u8 *)xalloc(32 * 32); if (p && t) { flc_sh = p; flc_tag = t; flc_b = 5; flc_key[0] = 0xffffffffu; } } }
    u32 k[8] = { (u32)gfx_light_key(), (u32)world_stamp, ao_gen, (u32)world_wbx, (u32)world_wby, (u32)world_zone, gh_gen, (u32)(dbg_noao != 0) | ((u32)gfx_cel << 1) };
    int same = 1; for (int i = 0; i < 8; i++) if (k[i] != flc_key[i]) { same = 0; flc_key[i] = k[i]; }
    if (!same) memset(flc_tag, 0, 1u << (2 * flc_b));
    flc_lut = gfx_grade_lut();
}
static inline int flc_want(int mx, int my, int blk) { return 1 + (mx >> flc_b) + 5 * (my >> flc_b) + (blk << 5); }   // (the square: 1..25, the map is 80 tiles; a block's: + 32)
static inline int flc_slot(int mx, int my) { int m = (1 << flc_b) - 1; return ((my & m) << flc_b) | (mx & m); }
// a tile's (or a 2x2 block's) quad, which shows (tested already), from its packed shades: four (a gouraud quad) or one (flat)
static __attribute__((noinline)) void flc_emit(u32 sh, int four, const XV *A, const XV *B, const XV *C, const XV *Dq, u32 tp, int u, int v, int w) {
    const u32 *G = flc_lut;
    if (four) gfx_put_gt4(A, B, C, Dq, G[sh & 255], G[(sh >> 8) & 255], G[(sh >> 16) & 255], G[sh >> 24], tp, 0, u, v, u + w, v + w);
    else gfx_put_ft4(A, B, C, Dq, G[sh & 255], tp, 0, (u32)u | ((u32)v << 8), (u32)(u + w) | ((u32)v << 8), (u32)u | ((u32)(v + w) << 8), (u32)(u + w) | ((u32)(v + w) << 8), 0);
}
static inline u32 flc_pack(int s0, int s1, int s2, int s3) { return (u32)(s0 & 255) | ((u32)(s1 & 255) << 8) | ((u32)(s2 & 255) << 16) | ((u32)(s3 & 255) << 24); }
static inline void flc_colors(u32 sh, int four, u32 col[4]) {
    col[0] = flc_lut[sh & 255];
    if (four) { col[1] = flc_lut[(sh >> 8) & 255]; col[2] = flc_lut[(sh >> 16) & 255]; col[3] = flc_lut[sh >> 24]; }
    else col[1] = col[2] = col[3] = col[0];
}
static int floor_Lup(void) { static int Lfr = -1, Lup; if (Lfr != frame_t) { Lfr = frame_t; Lup = gfx_light(0, -ONE, 0); } return Lup; }   // (the floor's light: once a frame)
// One period per rebased city block along x, two along y. Compute the
// displacement at shared corners so the surface cannot open between tiles.
// A symmetric integer triangle wave avoids four sine lookups per water tile.
static inline unsigned pool_phase(int x, int y, unsigned frame) {
    return (((frame * 40u) >> 8) + x + 2u * y) % BM_BLK;
}
static inline int pool_wave(unsigned phase) {
    if (phase >= BM_BLK) phase -= BM_BLK;
    return 10 + (int)(phase < BM_BLK / 2 ? phase : BM_BLK - phase);
}
static void floor_tile(int mx, int my) {
    int fl = dfl[my][mx] % NFLOORS;
    const TexRef *t = &fl_tex[fl];
    int x0 = mx * TILE, x1 = x0 + TILE, zN = -my * TILE, zS = zN - TILE;
    int hA = 0, hB = 0, hC = 0, hD = 0;
    if (world_hills_on()) {
        int corners[4];
        ground_heights(mx, my, mx+1, my+1, corners);
        hA = corners[0]; hB = corners[1]; hC = corners[3]; hD = corners[2];
    }
    #define FLOOR_L() int L; { int slope = (hB + hD - hA - hC) / 2 + (hC + hD - hA - hB) / 2; L = floor_Lup() + slope * 5 / 16; if ((mx + my) & 1) L = (L * fl_odd[fl]) >> 4; L = CLAMP(L, 40, 200); }
    int u = t->u, v = t->v;
    if (fl != FL_WATER) {   // the fast path (all but water)
        SVECTOR sv[4] SVEC_ALIGN; setVector(&sv[0], x0, -hA, zN); setVector(&sv[1], x1, -hB, zN); setVector(&sv[2], x0, -hC, zS); setVector(&sv[3], x1, -hD, zS);
        XV xv[4]; gfx_xform(sv, xv, 4);
        const XV *A = &xv[0], *B = &xv[1], *C = &xv[2], *Dd = &xv[3];
        int near = nc_need4(A, B, C, Dd);
        if (!near && !xv_vis4(A, B, C, Dd, 0)) return;
        int i = flc_slot(mx, my), want = flc_want(mx, my, 0);
        u32 sh; int four = 1;
        if (flc_on && (flc_tag[i] & 0x3f) == want) { sh = flc_sh[i]; four = flc_tag[i] >> 6; }
        else {
            FLOOR_L()
            if (!dbg_noao && !is_wall(dm[my][mx]) && near_wall(mx, my)) sh = flc_pack(ao_corner(mx, my, L), ao_corner(mx + 1, my, L), ao_corner(mx, my + 1, L), ao_corner(mx + 1, my + 1, L));
            else if (fl == FL_GRASS) {
                int Lc[4]; for (int k = 0; k < 4; k++) Lc[k] = CLAMP(L * gvar(mx + (k & 1), my + (k >> 1)) >> 8, 20, 250);
                sh = flc_pack(Lc[0], Lc[1], Lc[2], Lc[3]);
            } else { sh = (u32)L; four = 0; }
            if (flc_on) { flc_sh[i] = sh; flc_tag[i] = (u8)(want | (four << 6)); }
        }
        // Clipping changes the geometry, never the tile's lighting. Near
        // tiles share the same cached grass variation and contact shadows.
        if (near) {
            u32 cc[4], uv4[4] = { (u32)u | ((u32)v << 8), (u32)(u + 7) | ((u32)v << 8), (u32)u | ((u32)(v + 7) << 8), (u32)(u + 7) | ((u32)(v + 7) << 8) };
            flc_colors(sh, four, cc);
            nc_quad(&sv[0], &sv[1], &sv[2], &sv[3], cc, 1, t->tpage, 0, uv4, 0);
        } else flc_emit(sh, four, A, B, C, Dd, (u32)t->tpage << 16, u, v, 7);
        return;
    }
    unsigned phase = pool_phase(mx, my, frame_t);
    SVECTOR a, b, c, d;
    setVector(&a, x0, pool_wave(phase) - hA, zN);
    setVector(&b, x1, pool_wave(phase + 1) - hB, zN);
    setVector(&c, x0, pool_wave(phase + 2) - hC, zS);
    setVector(&d, x1, pool_wave(phase + 3) - hD, zS);
    FLOOR_L()
    #undef FLOOR_L
    u += (frame_t >> 3) & 7; v += (frame_t >> 4) & 7;   // (the 16x16 texture holds the 8x8 pattern twice: it tiles)
    if (!dbg_noao && !is_wall(dm[my][mx]) && near_wall(mx, my)) {   // next to a wall: the corners by it darken (contact shadow)
        int L0 = ao_corner(mx, my, L), L1 = ao_corner(mx + 1, my, L), L2 = ao_corner(mx, my + 1, L), L3 = ao_corner(mx + 1, my + 1, L);
        gfx_quad_gt(&a, &b, &c, &d, t->tpage, 0, u, v, u + 7, v, u, v + 7, u + 7, v + 7,
                    (u32)L0 * 0x010101u, (u32)L1 * 0x010101u, (u32)L2 * 0x010101u, (u32)L3 * 0x010101u, 0);
        return;
    }
    gfx_quad_ft(&a, &b, &c, &d, t->tpage, 0, u, v, u + 7, v, u, v + 7, u + 7, v + 7, L, 0, 0);
}

// ---- CASTAWAY ISLAND's ground: every corner coloured from the tiles round it (sand, meadow, jungle, rock, earth, sea), the waterline
// wet and foaming, the ground darker under the trees; over nature.c's fine grain. The sea heaves corner by corner ----
static int nat_on;                                      // (world_draw: the island, nature drawn)
int world_nature = 1;                                   // (the options: the island drawn as nature)
static inline int nat_floor(int f) { return f == FL_GRASS || f == FL_SAND || f == FL_ROCK || f == FL_WATER || f == FL_SOIL; }
static inline int nat_wet(int x, int y) { return x < 0 || y < 0 || x >= MW || y >= MH || floorMap[y][x] == FL_WATER; }
static u8 ngr_j[10][10], ngr_d[10][10]; static u32 ngr_for = 1;   // the island's noise on its 10-tile grid (the jungle; dry meadow), as the generator's
static int nat_noise(u8 (*g)[10], int x, int y) {   // (the generator's value noise, from its grid: no divisions)
    int gx = (x * 205) >> 11, gy = (y * 205) >> 11, fx = x - gx * 10, fy = y - gy * 10;
    if (gx > 8) { gx = 8; fx = 10; } if (gy > 8) { gy = 8; fy = 10; }
    int top = g[gy][gx] * (10 - fx) + g[gy][gx + 1] * fx, bot = g[gy + 1][gx] * (10 - fx) + g[gy + 1][gx + 1] * fx;
    return ((top * (10 - fy) + bot * fy) * 41) >> 12;
}
static inline int tri_wave(int a) { return 4096 - ABS(((a + 1024) & 4095) - 2048) * 4; }   // (a sine's shape, near enough, for waves: -4096..4096)
static inline int nat_height(int X, int Y, int t) {   // a corner's height: the sea's swell, the waterline, the land
    int wet = nat_wet(X - 1, Y - 1) + nat_wet(X, Y - 1) + nat_wet(X - 1, Y) + nat_wet(X, Y);
    return wet == 4 ? 20 + (tri_wave(t * 40 + X * 700 + Y * 460) >> 10) : wet ? 9 : 0;
}
u32 world_horizon = 0xBECDD7;                   // the sky's colour at the horizon (main sets it: the haze)
static u32 nat_haze(u32 c, int z) {   // a lit colour going into the haze with distance (the far sea and the sky meet it)
    int f = ((z - 3000) * 205) >> 13; if (f <= 0) return c; if (f > 230) f = 230;
    int hr = world_horizon & 255, hg = (world_horizon >> 8) & 255, hb = (world_horizon >> 16) & 255, r = c & 255, g = (c >> 8) & 255, b = (c >> 16) & 255;
    return (u32)(r + (((hr - r) * f) >> 8)) | ((u32)(g + (((hg - g) * f) >> 8)) << 8) | ((u32)(b + (((hb - b) * f) >> 8)) << 16);
}
static u16 nat_base(int X, int Y, int *kind) {   // a corner of the ground, as it stands: its colour (RGB555, before the light) and kind (0 land, 1 waterline, 2 shallows, 3 deep)
    int r = 0, g = 0, b = 0, n = 0, wet = 0, shade = 0, ng = 0;
    for (int k = 0; k < 4; k++) {
        int x = X - 1 + (k & 1), y = Y - 1 + (k >> 1);
        if (nat_wet(x, y)) { wet++; continue; }
        char c = lifeMap[y][x];
        if (c == 'g' || c == '3' || c == '6') shade += 2; else if (c == (char)CH_BUSH || c == '*') shade++;
        switch (floorMap[y][x]) {
            case FL_GRASS: ng++; break;
            case FL_SAND: r += 150; g += 136; b += 100; break;
            case FL_ROCK: r += 112; g += 104; b += 92; break;
            case FL_SOIL: r += 120; g += 96; b += 70; break;
            default: r += 130; g += 116; b += 92; break;
        }
        n++;
    }
    if (!n) {   // the sea: turquoise over the shallows, deep blue further out
        static const s8 ring[8][2] = { { -2, -1 }, { -2, 0 }, { 1, -1 }, { 1, 0 }, { -1, -2 }, { 0, -2 }, { -1, 1 }, { 0, 1 } };
        for (int k = 0; k < 8; k++) if (!nat_wet(X + ring[k][0], Y + ring[k][1])) { *kind = 2; return RGB(40 >> 3, 120 >> 3, 128 >> 3); }
        *kind = 3; return RGB(22 >> 3, 70 >> 3, 120 >> 3);
    }
    if (ng) {   // grass: meadow, deepening into jungle, drying in patches
        int gx = (X * 205) >> 11, gy = (Y * 205) >> 11, fx = X - gx * 10, fy = Y - gy * 10;
        if (gx > 8) { gx = 8; fx = 10; } if (gy > 8) { gy = 8; fy = 10; }
        int w00 = (10 - fx) * (10 - fy), w10 = fx * (10 - fy), w01 = (10 - fx) * fy, w11 = fx * fy;   // (both noises at once: the generator's, from their grids)
        int nj = ((ngr_j[gy][gx] * w00 + ngr_j[gy][gx + 1] * w10 + ngr_j[gy + 1][gx] * w01 + ngr_j[gy + 1][gx + 1] * w11) * 41) >> 12;
        int nd = ((ngr_d[gy][gx] * w00 + ngr_d[gy][gx + 1] * w10 + ngr_d[gy + 1][gx] * w01 + ngr_d[gy + 1][gx + 1] * w11) * 41) >> 12;
        int j = CLAMP((nj - 96) * 4, 0, 255), d = (CLAMP((nd - 140) * 3, 0, 255) * (255 - j)) >> 8;
        r += (76 - ((38 * j) >> 8) + ((40 * d) >> 8)) * ng; g += (124 - ((38 * j) >> 8) + ((4 * d) >> 8)) * ng; b += (46 - ((12 * j) >> 8) + ((8 * d) >> 8)) * ng;
    }
    static const u8 inv[5] = { 0, 255, 128, 85, 64 };   // (r / n, as a multiply)
    r = (r * inv[n]) >> 8; g = (g * inv[n]) >> 8; b = (b * inv[n]) >> 8;
    int v = 228 + (int)(((u32)(X * 73856093) ^ (u32)(Y * 19349663)) >> 27) + (int)(((u32)((X >> 1) * 83492791) ^ (u32)((Y >> 1) * 2971215073u)) >> 27) - (int)(((u32)((X >> 3) * 19349663) ^ (u32)((Y >> 3) * 73856093 + 77)) >> 28);   // (each corner a touch lighter or darker, in patches of three sizes)
    if (shade) v -= 22 * MIN(shade, 5);
    if (ao[Y][X] && !dbg_noao) v = (v * (256 - 41 * ao[Y][X])) >> 8;
    r = (r * v) >> 8; g = (g * v) >> 8; b = (b * v) >> 8;
    if (wet) { r = r * 3 >> 2; g = g * 3 >> 2; b = b * 3 >> 2; }   // (wet sand at the waterline)
    *kind = wet ? 1 : 0;
    return RGB(MIN(r, 255) >> 3, MIN(g, 255) >> 3, MIN(b, 255) >> 3);
}
_Static_assert(WB==4,"terrain cache covers the city window");
static TerrainRenderCache terrain_render_cache;
static int terrain_cache_owner;
#define nc_col (terrain_render_cache.island.col)
#define nc_tag (terrain_render_cache.island.tag)
static int nc_stamp = -1; static u32 nc_for;   // (the corners as they stand, kept while the map is unchanged)
static u32 nat_colour(int X, int Y, int t, int Lg, int z) {   // a corner of the ground in this frame: the sea's shimmer, the foam, the light, the haze
    u16 *tg = &nc_tag[Y & 31][X & 31]; int want = 1 + (Y << 7) + X, kind;
    u16 c;
    if ((*tg & 0x3fff) == want) { c = nc_col[Y & 31][X & 31]; kind = *tg >> 14; }
    else { c = nat_base(X, Y, &kind); nc_col[Y & 31][X & 31] = c; *tg = (u16)(want | (kind << 14)); }
    int r = C_R(c) << 3, g = C_G(c) << 3, b = C_B(c) << 3;
    if (kind >= 2) { int sh = 256 + (tri_wave(t * 40 + X * 700 + Y * 460) >> 7); r = (r * sh) >> 8; g = (g * sh) >> 8; b = (b * sh) >> 8; }
    else if (kind) {   // the foam the waves leave, coming and going
        int f = tri_wave(t * 56 + X * 900 + Y * 1300), fo = 56 + (f > 0 ? f >> 6 : 0);
        r = (r * (256 - fo) + 168 * fo) >> 8; g = (g * (256 - fo) + 176 * fo) >> 8; b = (b * (256 - fo) + 170 * fo) >> 8;
    }
    r = (r * Lg) >> 7; g = (g * Lg) >> 7; b = (b * Lg) >> 7;   // (the palette is warm already: no grade)
    return nat_haze((u32)MIN(r, 255) | ((u32)MIN(g, 255) << 8) | ((u32)MIN(b, 255) << 16), z);
}
static int ngx0, ngx1, ngy0, ngy1;                     // (the box the ground is drawn in, in full: the far cells do the rest)
static void nat_ground(u8 (*done)[MW], int x0, int x1, int y0, int y1) {   // the range's natural ground, row by row: each row of corners transformed once, coloured only where seen
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) if (nat_floor(floorMap[y][x])) done[y][x] = 1;   // (past the box: the far cells' ground)
    x0 = MAX(x0, ngx0); x1 = MIN(x1, ngx1); y0 = MAX(y0, ngy0); y1 = MIN(y1, ngy1);
    if (x1 < x0 || y1 < y0) return;
    u32 S = wsalt * 2654435761u + 0x15ADu;
    if (terrain_cache_claim(&terrain_cache_owner,TERRAIN_CACHE_ISLAND)||nc_stamp != world_stamp || nc_for != S) { memset(nc_tag, 0, sizeof nc_tag); nc_stamp = world_stamp; nc_for = S; }
    if (ngr_for != S) { for (int y = 0; y < 10; y++) for (int x = 0; x < 10; x++) { ngr_j[y][x] = (u8)(bm_hash(x, y, S ^ 0x77u) & 255); ngr_d[y][x] = (u8)(bm_hash(x, y, S ^ 0x3C1u) & 255); } ngr_for = S; }
    static SVECTOR rs[2][32] SVEC_ALIGN; static XV rv[2][32]; static u32 rc[2][32]; static u8 rk[2][32];
    x1 = MIN(x1, x0 + 29); int nx = x1 - x0 + 2, t = frame_t;
    int Lg = CLAMP(gfx_light(0, -ONE, 0), 40, 200);
    gfx_floor_pass = 1;
    for (int Y = y0, cur = 0; Y <= y1 + 1; Y++, cur ^= 1) {
        for (int i = 0; i < nx; i++) { setVector(&rs[cur][i], (x0 + i) * TILE, nat_height(x0 + i, Y, t), -Y * TILE); rk[cur][i] = 0; }
        gfx_xform(rs[cur], rv[cur], nx);
        if (Y == y0) continue;
        int my = Y - 1, up = cur ^ 1; const XV *T = rv[up], *B = rv[cur];
        for (int i = 0; i + 1 < nx; i++) {
            int mx = x0 + i, f = floorMap[my][mx];
            if (!nat_floor(f)) continue;
            if (!xv_vis4(&T[i], &T[i + 1], &B[i], &B[i + 1], 0)) continue;
            #define NCOL(row, k, Yc) if (!rk[row][k]) { rc[row][k] = nat_colour(x0 + (k), Yc, t, Lg, rv[row][k].z); rk[row][k] = 1; }
            NCOL(up, i, my) NCOL(up, i + 1, my) NCOL(cur, i, Y) NCOL(cur, i + 1, Y)
            #undef NCOL
            const TexRef *tx = f == FL_WATER ? &nat_tex_water : f == FL_GRASS ? &nat_tex_grass : &nat_tex_ground;
            int u, v;
            u = tx->u + (f == FL_WATER ? ((t >> 2) & 15) : 0); v = tx->v;   // (the sea's ripples slide)
            { int u1 = u + 15, v1 = v + 15;
              if (f != FL_WATER) { u32 hh = ((u32)mx * 73856093u ^ (u32)my * 19349663u) >> 13; if (hh & 1) { int q = u; u = u1; u1 = q; } if (hh & 2) { int q = v; v = v1; v1 = q; } }   // (each tile mirrored a different way: the pattern no longer repeats in a grid)
              gfx_put_gt4(&T[i], &T[i + 1], &B[i], &B[i + 1], rc[up][i], rc[up][i + 1], rc[cur][i], rc[cur][i + 1], (u32)tx->tpage << 16, 0, u, v, u1, v1); }
        }
    }
    gfx_floor_pass = 0;
}

static void floor_block(int mx, int my) {   // the 2x2 tiles at (mx,my) (even), all the same floor: one quad
    int fl = dfl[my][mx] % NFLOORS;
    const TexRef *t = &fl_tex4[fl];
    int x0 = mx * TILE, x1 = x0 + 2 * TILE, zN = -my * TILE, zS = zN - 2 * TILE;
    int hA = 0, hB = 0, hC = 0, hD = 0, slope = 0;
    if (world_hills_on()) {
        int corners[4];
        ground_heights(mx, my, mx+2, my+2, corners);
        hA = corners[0]; hB = corners[1]; hC = corners[3]; hD = corners[2];
        slope = (hD - hA) / 2;
    }
    SVECTOR sv[4] SVEC_ALIGN; setVector(&sv[0], x0, -hA, zN); setVector(&sv[1], x1, -hB, zN); setVector(&sv[2], x0, -hC, zS); setVector(&sv[3], x1, -hD, zS);
    XV xv[4]; gfx_xform(sv, xv, 4);
    const XV *A = &xv[0], *B = &xv[1], *C = &xv[2], *Dd = &xv[3];
    #define BLOCK_L() int L = CLAMP(CLAMP(floor_Lup(), 40, 200) + slope * 5 / 16, 40, 215);
    int near = nc_need4(A, B, C, Dd);
    if (!near && !xv_vis4(A, B, C, Dd, 0)) return;
    int i = flc_slot(mx, my), want = flc_want(mx, my, 1);
    u32 sh; int four = 1;
    if (flc_on && (flc_tag[i] & 0x3f) == want) { sh = flc_sh[i]; four = flc_tag[i] >> 6; }
    else {
        BLOCK_L()
        const int var = (fl >= FL_PAVING || fl == FL_GRASS) && fl != FL_WATER && fl != FL_ROCK && !FL_IS_ROAD(fl);
        if (!dbg_noao && (near_wall(mx, my) | near_wall(mx + 1, my) | near_wall(mx, my + 1) | near_wall(mx + 1, my + 1))) sh = flc_pack(ao_corner(mx, my, L), ao_corner(mx + 2, my, L), ao_corner(mx, my + 2, L), ao_corner(mx + 2, my + 2, L));
        else if (var) { int Lc[4]; for (int k = 0; k < 4; k++) Lc[k] = CLAMP(L * gvar(mx + 2 * (k & 1), my + 2 * (k >> 1)) >> 8, 20, 250); sh = flc_pack(Lc[0], Lc[1], Lc[2], Lc[3]); }
        else { sh = (u32)L; four = 0; }
        if (flc_on) { flc_sh[i] = sh; flc_tag[i] = (u8)(want | (four << 6)); }
    }
    #undef BLOCK_L
    if (near) {
        u32 cc[4], uv4[4] = { (u32)t->u | ((u32)t->v << 8), (u32)(t->u + 31) | ((u32)t->v << 8), (u32)t->u | ((u32)(t->v + 31) << 8), (u32)(t->u + 31) | ((u32)(t->v + 31) << 8) };
        flc_colors(sh, four, cc);
        nc_quad(&sv[0], &sv[1], &sv[2], &sv[3], cc, 1, t->tpage, 0, uv4, 0);
    } else flc_emit(sh, four, A, B, C, Dd, (u32)t->tpage << 16, t->u, t->v, 31);
}

// ---- thin walls: a wall tile is a slab 40 units thick running along the line its neighbours make, like a Sims wall ----
#define WT 20
// dm is already bound to the drawn storey. Preserve world_at_l's
// solid outside edge on the ground and open edge on upper floors.
static inline int wall_link(char c) { return is_wall(c) || c == 'D'; }
// a vertical face from (ax,az) to (bx,bz), from yTop (negative) down to yBot, textured with the wallpaper (u0..u1 of the tile's 8 columns)
static void wface(const TexRef *t, int ax, int az, int bx, int bz, int yTop, int yBot, int h, int u0, int u1, int nx, int nz, int cut) {
    SVECTOR sv[4] SVEC_ALIGN;
    if (AB_SKIP & 1) return;
    setVector(&sv[0], ax, yTop, az); setVector(&sv[1], bx, yTop, bz); setVector(&sv[2], ax, yBot, az); setVector(&sv[3], bx, yBot, bz);
    // the 24-row texture spans a full wall; a cut wall shows the bottom rows. The rows and the shading depend only on the face's
    // heights and direction: worked out once a frame for each kind (a few) instead of with six divisions per face
    static struct { int key, fr, dv0, dv1, Lt, Lb, L; } memo[16];
    int key = ((yTop & 0x3ff) | ((yBot & 0x3ff) << 10) | (cut << 20) | ((nx > 0) << 21) | ((nx < 0) << 22) | ((nz > 0) << 23) | ((nz < 0) << 24)) ^ (h << 6);
    // Include the face normal, otherwise all four orientations of a
    // given wall section evict one another's shading and UV calculations.
    int slot_ = (key ^ (key >> 7) ^ (key >> 13) ^ (key >> 21)) & 15;
    if (memo[slot_].key != key || memo[slot_].fr != frame_t) {
        int vspan = cut ? 23 * h / WALL_FULL : 23; if (vspan < 2) vspan = 2;
        int L = CLAMP(gfx_light(nx, 0, nz), 40, 200);
        int Lt = L + (L * (-yTop)) / (h * 6), Lb = L - (L * (-yBot - 0)) / (h * 3) - L * (h + yBot) / (h * 8);   // lighter up top, darker at the foot
        memo[slot_].key = key; memo[slot_].fr = frame_t; memo[slot_].L = L;
        memo[slot_].dv0 = (-(yTop) * vspan) / h; memo[slot_].dv1 = (-(yBot) * vspan) / h;
        memo[slot_].Lt = CLAMP(Lt, 30, 230); memo[slot_].Lb = CLAMP(Lb, 30, 230);
    }
    int vb = t->v + 23;
    int v0 = vb - memo[slot_].dv0, v1 = vb - memo[slot_].dv1;
    v0 = CLAMP(v0, t->v, vb); v1 = CLAMP(v1, t->v, vb);
    int L = memo[slot_].L, Lt = memo[slot_].Lt, Lb = memo[slot_].Lb;
    XV xv[4]; gfx_xform(sv, xv, 4);
    if (nc_need4(&xv[0], &xv[1], &xv[2], &xv[3])) {   // (the eye is close: cut at the near plane, split in first person)
        u32 ct_ = dbg_nograd ? flc_lut[L] : flc_lut[Lt], cb_ = dbg_nograd ? ct_ : flc_lut[Lb];
        const u32 cc[4] = { ct_, ct_, cb_, cb_ };
        const u32 uv4[4] = { (u32)(t->u + u0) | ((u32)v0 << 8), (u32)(t->u + u1) | ((u32)v0 << 8), (u32)(t->u + u0) | ((u32)v1 << 8), (u32)(t->u + u1) | ((u32)v1 << 8) };
        nc_quad(&sv[0], &sv[1], &sv[2], &sv[3], cc, 1, t->tpage, 0, uv4, 1);
        return;
    }
    if (dbg_nograd) { gfx_quad_ft(&sv[0], &sv[1], &sv[2], &sv[3], t->tpage, 0, t->u + u0, v0, t->u + u1, v0, t->u + u0, v1, t->u + u1, v1, L, 1, 0); return; }
    if (!xv_vis4(&xv[0], &xv[1], &xv[2], &xv[3], 1)) return;
    u32 ct = flc_lut[Lt], cb = flc_lut[Lb];
    gfx_put_gt4(&xv[0], &xv[1], &xv[2], &xv[3], ct, ct, cb, cb, (u32)t->tpage << 16, 0, t->u + u0, v0, t->u + u1, v1);
}
static void wtop(u16 tc, int xa, int xb, int za, int zb, int y) {   // the top of a slab: za > zb
    if (AB_SKIP & 2) return;
    SVECTOR a, b, c, d; int L = gfx_light(0, -ONE, 0);
    setVector(&a, xa, y, za); setVector(&b, xb, y, za); setVector(&c, xa, y, zb); setVector(&d, xb, y, zb);
    int r = (R8(tc) * L) >> 7, g = (G8(tc) * L) >> 7, bl = (B8(tc) * L) >> 7;
    wquad_f(&a, &b, &c, &d, MIN(r, 255), MIN(g, 255), MIN(bl, 255), 1);
}
static void skirt(int ax, int az, int bx, int bz, int nx, int nz) {   // a skirting board along a face's foot
    SVECTOR a, b, c, d; u16 bc = RGB(26, 25, 23); int L = CLAMP(gfx_light(nx, 0, nz), 40, 200);
    int ox = nx ? (nx > 0 ? 3 : -3) : 0, oz = nz ? (nz > 0 ? 3 : -3) : 0;
    setVector(&a, ax + ox, -22, az + oz); setVector(&b, bx + ox, -22, bz + oz); setVector(&c, ax + ox, 0, az + oz); setVector(&d, bx + ox, 0, bz + oz);
    wquad_f(&a, &b, &c, &d, (R8(bc) * L) >> 7, (G8(bc) * L) >> 7, (B8(bc) * L) >> 7, 1);
}
// a slab [xa..xb] x [zb..za] (za > zb) of height h: its four sides (those not flagged hidden) and its top
static int ws_lite;                                   // another building's wall (under its roof): no skirting, no top, only the pane on the near side
static void slab(const TexRef *t, u16 tc, int x0, int zN, int xa, int xb, int za, int zb, int h, int cut, int hideN, int hideS, int hideW, int hideE, char win) {
    int yT = -h;
    // faces that look away from the eye never show: skip them before the GTE
    if (cam.eye.vz <= za) hideN = 1; if (cam.eye.vz >= zb) hideS = 1; if (cam.eye.vx >= xa) hideW = 1; if (cam.eye.vx <= xb) hideE = 1;
    // window: the long faces are split round a pane
    int gy0 = -h * 3 / 4, gy1 = -h / 3; if (win == 'f') { gy0 = -h * 7 / 8; gy1 = -h * 5 / 8; }
    int ua = (xa - x0) * 8 / TILE, ub = (xb - x0) * 8 / TILE; if (ub <= ua) ub = ua + 1; ub = MIN(ub, 8); ua = MIN(ua, 7);
    int va = (zN - za) * 8 / TILE, vb2 = (zN - zb) * 8 / TILE; if (vb2 <= va) vb2 = va + 1; vb2 = MIN(vb2, 8); va = MIN(va, 7);
    #define LONGFACE(ax, az, bx, bz, nx, nz, uu0, uu1) \
        if (win && h == WALL_FULL) { wface(t, ax, az, bx, bz, gy1, 0, h, uu0, uu1, nx, nz, cut); wface(t, ax, az, bx, bz, yT, gy0, h, uu0, uu1, nx, nz, cut); } \
        else wface(t, ax, az, bx, bz, yT, 0, h, uu0, uu1, nx, nz, cut); \
        if (!cut && h == WALL_FULL && !ws_lite) skirt(ax, az, bx, bz, nx, nz);
    if (!hideN) { LONGFACE(xb, za, xa, za, 0, ONE, ua, ub - 1) }          // north side (+z), seen from the north: left = xb
    if (!hideS) { LONGFACE(xa, zb, xb, zb, 0, -ONE, ua, ub - 1) }
    if (!hideW) { LONGFACE(xa, za, xa, zb, -ONE, 0, va, vb2 - 1) }
    if (!hideE) { LONGFACE(xb, zb, xb, za, ONE, 0, va, vb2 - 1) }
    #undef LONGFACE
    if (!ws_lite || cut) wtop(tc, xa, xb, za, zb, yT);
    if (win && h == WALL_FULL) {   // the pane, both sides of the slab
        SVECTOR a, b, c, d; int gl = win == 'e' ? 60 : 150;
        if ((xb - xa) >= (za - zb)) {   // runs along x: panes on the north and south faces
            if (cam.eye.vz > za) { setVector(&a, xb, gy0, za + 1); setVector(&b, xa, gy0, za + 1); setVector(&c, xb, gy1, za + 1); setVector(&d, xa, gy1, za + 1);
            gfx_quad_ft(&a, &b, &c, &d, glass_tex.tpage, 0, glass_tex.u, glass_tex.v, glass_tex.u + 7, glass_tex.v, glass_tex.u, glass_tex.v + 7, glass_tex.u + 7, glass_tex.v + 7, gl, 1, 1); }
            if (cam.eye.vz < zb) { setVector(&a, xa, gy0, zb - 1); setVector(&b, xb, gy0, zb - 1); setVector(&c, xa, gy1, zb - 1); setVector(&d, xb, gy1, zb - 1);
            gfx_quad_ft(&a, &b, &c, &d, glass_tex.tpage, 0, glass_tex.u, glass_tex.v, glass_tex.u + 7, glass_tex.v, glass_tex.u, glass_tex.v + 7, glass_tex.u + 7, glass_tex.v + 7, gl, 1, 1); }
        } else {
            if (cam.eye.vx < xa) { setVector(&a, xa - 1, gy0, za); setVector(&b, xa - 1, gy0, zb); setVector(&c, xa - 1, gy1, za); setVector(&d, xa - 1, gy1, zb);
            gfx_quad_ft(&a, &b, &c, &d, glass_tex.tpage, 0, glass_tex.u, glass_tex.v, glass_tex.u + 7, glass_tex.v, glass_tex.u, glass_tex.v + 7, glass_tex.u + 7, glass_tex.v + 7, gl, 1, 1); }
            if (cam.eye.vx > xb) { setVector(&a, xb + 1, gy0, zb); setVector(&b, xb + 1, gy0, za); setVector(&c, xb + 1, gy1, zb); setVector(&d, xb + 1, gy1, za);
            gfx_quad_ft(&a, &b, &c, &d, glass_tex.tpage, 0, glass_tex.u, glass_tex.v, glass_tex.u + 7, glass_tex.v, glass_tex.u, glass_tex.v + 7, glass_tex.u + 7, glass_tex.v + 7, gl, 1, 1); }
        }
    }
}
static void wall_tile(int mx, int my, int h, int cut) {
    char c = dm[my][mx];
    int wp = dwp[my][mx] % NWALLS;
    const TexRef *t = &wp_tex[wp]; u16 tc = wp_top[wp];
    int x0 = mx * TILE, x1 = x0 + TILE, zN = -my * TILE, zS = zN - TILE;
    int cx = x0 + TILE / 2, cz = zN - TILE / 2;
    int city = world_zone == ZONE_CITY && world_wbx >= 0;
    int wN = my ? wall_link(dm[my - 1][mx]) : !world_lvl;
    int wS = my + 1 < (city ? CITY_TILES : MH) ? wall_link(dm[my + 1][mx]) : !world_lvl;
    int wW = mx ? wall_link(dm[my][mx - 1]) : !world_lvl;
    int wE = mx + 1 < (city ? CITY_TILES : MW) ? wall_link(dm[my][mx + 1]) : !world_lvl;
    char win = (c == 'E' || c == 'e' || c == 'f') ? c : 0;
    int runX = wW || wE, runZ = wN || wS;
    if (!runX && !runZ) { slab(t, tc, x0, zN, cx - WT, cx + WT, cz + WT, cz - WT, h, cut, 0, 0, 0, 0, 0); return; }   // a lone post
    if (runX) {   // the slab along x: from the west edge (or the centre) to the east edge (or the centre); end caps where the line stops
        int xa = wW ? x0 : cx - WT, xb = wE ? x1 : cx + WT;
        slab(t, tc, x0, zN, xa, xb, cz + WT, cz - WT, h, cut, 0, 0, wW, wE, win);
    }
    if (runZ) {
        int za = wN ? zN : cz + WT, zb = wS ? zS : cz - WT;
        // where an x-run already covers the centre, the z-run's faces inside it are hidden anyway: draw it whole
        slab(t, tc, x0, zN, cx - WT, cx + WT, za, zb, h, cut, wN, wS, 0, 0, runX ? 0 : win);
    }
}
// ---- DOORS: a real door in every doorway. It stands shut (a painted leaf with a brass knob) and slides open while anybody is at it ----
// Local tile coordinates fit in bytes, including the one-tile outside
// edge. Keep the original 160 marks and reserve 255 for irrelevant ones.
static u16 dpp[160];static int ndpp;
void world_doors_reset(void){ndpp=0;}
void world_door_mark(int tx,int ty){
    if(ndpp>=160)return;
    unsigned x=(unsigned)tx<=MW?(unsigned)tx:255u,y=(unsigned)ty<=MH?(unsigned)ty:255u;
    dpp[ndpp++]=(u16)(x|(y<<8));
}
static int door_busy(int mx,int my){
    for(int i=0;i<ndpp;i++){
        unsigned p=dpp[i];int x=(int)(p&255)-mx,y=(int)(p>>8)-my;
        if(x>=-1&&x<=1&&y>=-1&&y<=1)return 1;
    }
    return 0;
}
/* Five faces of the door post, lintel, leaf or knob share eight corners.
 * Retain exact face order, material shades and the near-plane fallback.
 * The old BOX projected twenty vertices (five separate quads). */
static void door_box(int xa,int xb,int ya,int yb,int za,int zb,int r,int g,int b){
    static const u8 face[5][4]={{1,0,3,2},{4,5,6,7},{0,4,2,6},{5,1,7,3},{0,1,4,5}};
    SVECTOR v[8] SVEC_ALIGN;XV p[8];
    for(int i=0;i<8;i++)setVector(&v[i],i&1?xb:xa,i&2?yb:ya,i&4?zb:za);
    gfx_xform(v,p,8);
    for(int k=0;k<5;k++){
        int rr=k<2?r:k<4?r*3/4:r*5/4,gg=k<2?g:k<4?g*3/4:g*5/4,bb=k<2?b:k<4?b*3/4:b*5/4;
        u32 col=gfx_grade_flat((u32)CLAMP(rr,0,255)|((u32)CLAMP(gg,0,255)<<8)|((u32)CLAMP(bb,0,255)<<16));
        const u8 *f=face[k];
        const XV *A=&p[f[0]],*B=&p[f[1]],*C=&p[f[2]],*DQ=&p[f[3]];
        if(nc_need4(A,B,C,DQ)){
            const u32 colors[4]={col,col,col,col},uv[4]={0,0,0,0};
            nc_quad(&v[f[0]],&v[f[1]],&v[f[2]],&v[f[3]],colors,0,0,0,uv,1);
        }else gfx_emit_f4(A,B,C,DQ,col,1);
    }
}
// a doorway: the wall line passes through the tile with an opening; posts at the sides and a lintel over the top
static void door_tile(int mx, int my, int h) {
    int x0 = mx * TILE, x1 = x0 + TILE, zN = -my * TILE, zS = zN - TILE, cx = x0 + TILE / 2, cz = zN - TILE / 2;
    int alongX = is_wall(world_at(mx - 1, my)) || is_wall(world_at(mx + 1, my));
    int alongZ = is_wall(world_at(mx, my - 1)) || is_wall(world_at(mx, my + 1));
    if (!alongX && !alongZ) return;
    u16 fc = RGB(24, 20, 14); int L = CLAMP(gfx_light(0, 0, -ONE), 60, 200);
    int r = (R8(fc) * L) >> 7, g = (G8(fc) * L) >> 7, b = (B8(fc) * L) >> 7;
    #define BOX(xa,xb,ya,yb,za,zb) door_box(xa,xb,ya,yb,za,zb,r,g,b);
    int P = 14;
    if (alongX) { BOX(x0, x0 + P, -h, 0, cz + WT, cz - WT) BOX(x1 - P, x1, -h, 0, cz + WT, cz - WT) BOX(x0, x1, -h, -h + 56, cz + WT, cz - WT) }
    else        { BOX(cx - WT, cx + WT, -h, 0, zN, zN - P) BOX(cx - WT, cx + WT, -h, 0, zS + P, zS) BOX(cx - WT, cx + WT, -h, -h + 56, zN, zS) }
    if (h > 90) {                                                        // the leaf: shut, or slid back into the wall beside its post
        static const u8 pal[6][3] = { { 150, 98, 58 }, { 112, 72, 46 }, { 74, 112, 150 }, { 150, 62, 56 }, { 226, 222, 210 }, { 70, 120, 84 } };
        unsigned hd = (unsigned)mx * 73856093u ^ (unsigned)my * 19349663u; const u8 *pc = pal[(hd >> 7) % 6u];
        int dr = (pc[0] * L) >> 7, dg = (pc[1] * L) >> 7, db = (pc[2] * L) >> 7; if (dr > 255) dr = 255; if (dg > 255) dg = 255; if (db > 255) db = 255;
        int open = door_busy(mx, my), ya = -h + 58, T = 7;
        int sr = r, sg = g, sb = b; r = dr; g = dg; b = db;              // (the box macro paints with r g b)
        if (alongX) {
            int xa = open ? x0 + P : x0 + P, xb = open ? x0 + P + 44 : x1 - P;
            BOX(xa, xb, ya, 0, cz + T, cz - T)
            if (!open && h > 118) { r = 235; g = 190; b = 70; BOX(x1 - P - 34, x1 - P - 20, ya / 2 - 7, ya / 2 + 7, cz + T + 6, cz - T - 6) }
        } else {
            int za = open ? zN - P : zN - P, zb = open ? zN - P - 44 : zS + P;
            BOX(cx - T, cx + T, ya, 0, za, zb)
            if (!open && h > 118) { r = 235; g = 190; b = 70; BOX(cx - T - 6, cx + T + 6, ya / 2 - 7, ya / 2 + 7, zS + P + 20, zS + P + 34) }
        }
        r = sr; g = sg; b = sb;
    }
    #undef BOX
}

// ---- RUGS: runs of rug tiles are one rug (a field, a border, a fringe), not a row of stuck-on mats ----
static void rug_tile(int mx, int my) {
    int ox = mx, oy = my;
    while (ox > 0 && world_at(ox - 1, oy) == 'r') ox--;
    while (oy > 0 && world_at(ox, oy - 1) == 'r') oy--;                  // the rug's top-left tile: its colours come from there
    unsigned hd = (unsigned)ox * 2654435761u ^ (unsigned)oy * 40503u; hd ^= hd >> 13;
    static const u8 pal[6][2][3] = { { { 150, 48, 52 }, { 214, 176, 96 } }, { { 56, 84, 138 }, { 226, 220, 200 } }, { { 70, 112, 78 }, { 200, 170, 110 } },
                                      { { 120, 74, 120 }, { 232, 206, 150 } }, { { 196, 160, 98 }, { 96, 60, 44 } }, { { 70, 70, 82 }, { 190, 190, 200 } } };
    const u8 *f = pal[(hd >> 4) % 6u][0], *bd = pal[(hd >> 4) % 6u][1];
    int L = CLAMP(gfx_light(0, 0, -ONE), 60, 200);
    int x0 = mx * TILE, x1 = x0 + TILE, zN = -my * TILE, zS = zN - TILE, B = 28, Y = -3;
    int nW = world_at(mx - 1, my) == 'r', nE = world_at(mx + 1, my) == 'r', nN = world_at(mx, my - 1) == 'r', nS = world_at(mx, my + 1) == 'r';
    SVECTOR a, bb, c, d;
    #define RQ(xa, xb, za, zb, col) { setVector(&a, xa, Y, za); setVector(&bb, xb, Y, za); setVector(&c, xa, Y, zb); setVector(&d, xb, Y, zb); \
        wquad_f(&a, &bb, &c, &d, MIN(255, ((col)[0] * L) >> 7), MIN(255, ((col)[1] * L) >> 7), MIN(255, ((col)[2] * L) >> 7), 1); }
    int ax0 = nW ? x0 : x0 + 10, ax1 = nE ? x1 : x1 - 10, az0 = nN ? zN : zN - 10, az1 = nS ? zS : zS + 10;   // (the rug stops short of the tile's edge: a hand's width of floor all round)
    int fx0 = nW ? ax0 : ax0 + B, fx1 = nE ? ax1 : ax1 - B, fz0 = nN ? az0 : az0 - B, fz1 = nS ? az1 : az1 + B;   // the field inside the border (the quads never overlap: no depth fights)
    RQ(fx0, fx1, fz0, fz1, f)
    if (!nN) RQ(ax0, ax1, az0, fz0, bd)                                  // the border: a strip along each free edge
    if (!nS) RQ(ax0, ax1, fz1, az1, bd)
    if (!nW) RQ(ax0, fx0, fz0, fz1, bd)
    if (!nE) RQ(fx1, ax1, fz0, fz1, bd)
    if (!nN) { static const u8 fr[3] = { 236, 228, 210 }; for (int k = 0; k < 5; k++) { int xa = ax0 + 8 + k * ((ax1 - ax0 - 16) / 5); RQ(xa, xa + 10, zN - 1, az0 + 1, fr) } }   // a fringe along the ends
    if (!nS) { static const u8 fr[3] = { 236, 228, 210 }; for (int k = 0; k < 5; k++) { int xa = ax0 + 8 + k * ((ax1 - ax0 - 16) / 5); RQ(xa, xa + 10, az1 - 1, zS + 1, fr) } }
    #undef RQ
}

int world_dbg_walls;
static inline int open_air(int x, int y) { return x < 0 || y < 0 || x >= MW || y >= MH || dm[y][x] == ' '; }
// a floor slab's edge where an upper storey stops (open air beside it): a plaster band, so floors read as solid
static void fascia(int mx, int my) {
    static const signed char ddx[4] = { 0, 1, 0, -1 }, ddy[4] = { 1, 0, -1, 0 };
    for (int k = 0; k < 4; k++) {
        if (!open_air(mx + ddx[k], my + ddy[k])) continue;
        int x0 = mx * TILE, x1 = x0 + TILE, zN = -my * TILE, zS = zN - TILE, T = 26;
        SVECTOR a, b, c, d;
        if (k == 0) { setVector(&a, x0, 0, zS); setVector(&b, x1, 0, zS); setVector(&c, x0, T, zS); setVector(&d, x1, T, zS); }
        else if (k == 1) { setVector(&a, x1, 0, zS); setVector(&b, x1, 0, zN); setVector(&c, x1, T, zS); setVector(&d, x1, T, zN); }
        else if (k == 2) { setVector(&a, x1, 0, zN); setVector(&b, x0, 0, zN); setVector(&c, x1, T, zN); setVector(&d, x0, T, zN); }
        else { setVector(&a, x0, 0, zN); setVector(&b, x0, 0, zS); setVector(&c, x0, T, zN); setVector(&d, x0, T, zS); }
        int L = gfx_light(ddx[k] * ONE, 0, -ddy[k] * ONE);
        wquad_f(&a, &b, &c, &d, MIN(255, (220 * L) >> 7), MIN(255, (212 * L) >> 7), MIN(255, (196 * L) >> 7), 1);
    }
}
// ---- the view-space position of tile centres, by adding steps (the camera is one matrix a frame, so the view position is linear
// in the tile coordinates): no matrix multiply per tile for the frustum tests ----
typedef struct { int bx, by, bz, xx, xy, xz, yx, yy, yz; } TileView;   // x16 fixed point
static void tile_view_init(TileView *tv, int wx0, int wy, int wz0) {   // (wx0, wy, wz0) = the world point that tile (0,0) stands for
    VECTOR d, v; setVector(&d, wx0 - cam.eye.vx, wy - cam.eye.vy, wz0 - cam.eye.vz);
    ApplyMatrixLV(&cam.view, &d, &v);
    tv->bx = v.vx << 4; tv->by = v.vy << 4; tv->bz = v.vz << 4;
    const MATRIX *m = &cam.view;
    tv->xx = (m->m[0][0] * TILE) >> 8; tv->xy = (m->m[1][0] * TILE) >> 8; tv->xz = (m->m[2][0] * TILE) >> 8;        // one tile east (+x)
    tv->yx = -(m->m[0][2] * TILE) >> 8; tv->yy = -(m->m[1][2] * TILE) >> 8; tv->yz = -(m->m[2][2] * TILE) >> 8;     // one tile south (world -z)
}
static inline void tile_view(const TileView *tv, int mx, int my, int *vx, int *vy, int *vz) {
    *vx = (tv->bx + mx * tv->xx + my * tv->yx) >> 4; *vy = (tv->by + mx * tv->xy + my * tv->yy) >> 4; *vz = (tv->bz + mx * tv->xz + my * tv->yz) >> 4;
}
// Fold the row's Y translation into the origin exactly once. Keep the
// original fixed-point rounding: no intermediate shift or loss of precision.
static inline TileView tile_view_row(const TileView *tv,int my){
    TileView r=*tv;
    r.bx+=my*tv->yx;r.by+=my*tv->yy;r.bz+=my*tv->yz;
    return r;
}
// does a wall tile (a ball of 340 round its centre, half a wall up) show? The view's edges lean out 0.696 (x) and 0.522 (y) a unit of depth
static inline int tile_seen(const TileView *tv, int mx, int my) {
    int vx, vy, vz; tile_view(tv, mx, my, &vx, &vy, &vz);
    if (vz < Z_NEAR - 340) return 0;
    if (ABS(vx) > ((vz * 89) >> 7) + 415) return 0;
    if (ABS(vy) > ((vz * 67) >> 7) + 384) return 0;
    return 1;
}
// the tiles of one row that can be on the screen. The view position is linear in the tile coordinates, so each edge of the view cuts a row at one
// place: no tile is looked at (no map byte read, no test) that the view could not show. A superset of the tests the loops make (a tile past the
// edge by a tile or two still passes here, and fails there): mx in [*lo, *hi] on the way in, narrowed on the way out (lo > hi: none)
static inline int fdiv_(int n, int d) { return n >= 0 ? n / d : -((-n + d - 1) / d); }    // (floor, d > 0)
static void tile_row_span(const TileView *tv, int my, int tz, int kx, int ky, int *lo, int *hi) {
    int Bx = tv->bx + my * tv->yx, By = tv->by + my * tv->yy, Bz = tv->bz + my * tv->yz;
    int l = *lo, h = *hi;
    // A linear plane reaches its maximum at one end of the remaining row.
    // Divide only when that end is outside: otherwise the entire interval
    // already passes. Stop on an empty interval before evaluating another
    // endpoint, so all products stay within the original map-column bounds.
    #define SPAN_LIM(A, C) { if (l > h) goto span_done; \
        int a_ = (A), c_ = (C);   /* a_ * mx + c_ <= 0 */ \
        if (a_ == 0) { if (c_ > 0) h = l - 1; } \
        else if (a_ > 0) { if (a_ * h + c_ > 0) h = fdiv_(-c_, a_); } \
        else { if (a_ * l + c_ > 0) l = -fdiv_(-c_, -a_); } }   /* mx >= ceil(c / -a) */
    SPAN_LIM(-tv->xz, -Bz - 16 * tz)                                           // in front of the eye (past the near edge by tz)
    SPAN_LIM(4 * tv->xx - 3 * tv->xz, 4 * Bx - 3 * Bz - 64 * kx)               // inside the right edge  (|vx| <= vz * 3/4 + kx)
    SPAN_LIM(-4 * tv->xx - 3 * tv->xz, -4 * Bx - 3 * Bz - 64 * kx)             // inside the left edge
    SPAN_LIM(8 * tv->xy - 5 * tv->xz, 8 * By - 5 * Bz - 128 * ky)              // inside the bottom edge (|vy| <= vz * 5/8 + ky)
    SPAN_LIM(-8 * tv->xy - 5 * tv->xz, -8 * By - 5 * Bz - 128 * ky)            // inside the top edge
    #undef SPAN_LIM
span_done:
    *lo = l; *hi = h;
}
static u8 bld[MH][MW];
#define NBLD 251
static u8 b_x0[NBLD], b_y0[NBLD], b_x1[NBLD], b_y1[NBLD];
static u8 b_lod[NBLD];                           // (version 7: a house or block of flats past 9 tiles keeps its upper storeys as one box: see lod_up)
// A rectangular box must NEVER cover an L-shaped house's open yard or court.
// Keep just 251 bits derived from the roof-region flood (about 32 bytes).
static u8 b_rect[(NBLD + 7) / 8];
static inline int b_rect_get(int b) { return (b_rect[b >> 3] >> (b & 7)) & 1; }
static inline void b_rect_set(int b, int yes) {
    u8 m = (u8)(1u << (b & 7));
    if (yes) b_rect[b >> 3] |= m; else b_rect[b >> 3] &= (u8)~m;
}
// 1..6 are open rooms and the doorway hold. A street obstruction only
// needs its lowered exterior. Leave the unseen furnishings out of the pass.
enum { STREET_CUT = 7 };
static u8 b_see[NBLD],b_str[NBLD],b_shape[NBLD]; // reveal hold, exact owner, validated L-shape
static int rx0, rx1, ry0, ry1, ex0, ex1, ey0, ey1;
static inline int in_range(int x, int y);
static u8 lvl_bb[NLEVELS][4];
// Only the upper storeys need a shell. Level zero uses its tile map.
static u32 lvl_edge[NLEVELS-1][MH][(MW + 31) / 32];
// shell: a storey above the one you are on (only other buildings' outside walls show); focus: the building you are in
static int cut_all;                                     // (this frame: the walls on the camera's side are cut low)
static u32 bld_gen;
static inline int cut_here(int mx, int my) { int b = bld[my][mx]; return !b || b_see[b]; }   // the walls cut are those of the buildings you are in or look into (and loose ones)
static inline void lift_to(int L) { if (gfx_lift != L) { gfx_lift = L; gfx_set_identity(); } }   // (the hills: walls and floors are set down on the pad under them)
// the one ground height a thing on a tile stands at: the middle of its tile (as world_gh gives people, cars and the crowd there); a
// lot is a level pad, so there it is the pad. Up a storey, the storey's floor (the pad, as its walls). Things used to be drawn at the
// flat's height whatever the hill: sunk into a rise or floating over a dip.
static __attribute__((noinline)) int item_lift(int mx, int my, int lvl) {
    if (lvl) return world_gh_c(mx, my);
    if (gh_live) {
        int h[4]; ground_heights(mx, my, mx+1, my+1, h);
        return render_ground_height(h[0],h[1],h[3],h[2],TILE/2,TILE/2);
    }
    return world_gh(mx * TILE + TILE / 2, -(my * TILE + TILE / 2));
}
static int defer_city_props;
static int dbg_prop_lite,dbg_prop_omitted;
// The PS1 has no count-trailing-zero instruction. One multiply and a
// 32-byte table locate the next occupied tile in a nonempty word.
static inline int prop_offset(u32 bits){
    static const u8 pos[32]={0,1,28,2,29,14,24,3,30,22,20,15,25,17,4,8,
                              31,27,13,23,21,19,16,7,26,12,18,6,11,5,10,9};
    return pos[((bits & (0u-bits))*0x077cb531u)>>27];
}
// Both masks cover exactly MW columns. Reject an empty row before the
// five view-plane tests, including their divisions. The roof ring must
// still rotate on empty rows so marks never survive into the next group.
static inline int render_row_empty(const u32 *row) {
    u32 bits = 0;
    for (int w = 0; w < (MW + 31) / 32; w++) bits |= row[w];
    return bits == 0;
}
// An entire run shares one detail decision, even for an L-shaped
// building. Stop at a change of owner, including courtyard tiles.
static inline int building_run_end(const u8 *row, int x, int limit, int id) {
    while (x < limit && row[x+1] == id) ++x;
    return x;
}
static void draw_layer(int fx, int fy, int t, int cutaway, int lvl, int shell, int focus) {
    // the camera's forward on the ground (unit, 4096), to decide which walls stand between it and the focus
    int cdx = cam.at.vx - cam.eye.vx, cdz = cam.at.vz - cam.eye.vz;
    int len=isqrt(cdx*cdx+cdz*cdz);if(len<1)len=1;
    int fdx=(cdx*4096)/len,fdz=(cdz*4096)/len;
    int focx = fx * TILE + TILE / 2, focz = -(fy * TILE + TILE / 2);
    int x0 = rx0, x1 = rx1, y0 = ry0, y1 = ry1;
    u8 (*done)[MW] = (u8 (*)[MW])bfs_par;   // (scratch for this draw: the route finder's parents, lent. The roofs that also borrow it
                                                                         // are rebuilt at the top of world_draw, before any layer is drawn, and a route is only looked for in the update)
    const int city = world_zone == ZONE_CITY && world_wbx >= 0;
    const int hm = city ? 1500 : 0;                      // (on the hills a tile stands up to this far above where the flat would put it)
    TileView tvT;
    tile_view_init(&tvT, TILE / 2, -WALL_FULL / 2, -TILE / 2);      // a tile's centre, half a wall up
    // Only the floor pass uses done. Exterior upper storeys never read it.
    if (!shell) { PROF_BEGIN();
    TileView tvF;
    tile_view_init(&tvF, TILE, 0, -TILE);
    for (int my = ey0; my <= ey1; my++) memset(&done[my][ex0], 0, ex1 - ex0 + 1);
    for (int my = y0; my <= y1; my += 2) {
      TileView row=tile_view_row(&tvF,my);
      int bx0 = x0, bx1 = x1; tile_row_span(&row, 0, TILE * 2 + 64, TILE * 3 + 64, TILE * 4 + hm + 64, &bx0, &bx1);
      if (((bx0 - x0) & 1) && bx0 <= bx1) bx0++;
      for (int mx = bx0; mx <= bx1; mx += 2) {
        // Never mark beyond the active rectangle or the allocated map.
        if(!render_group_fits(mx,my,x1,y1,MW,MH))continue;
        int ok=1;
        int f0 = dfl[my][mx];
        if (ok) ok = f0 != FL_WATER && !FL_NO4(f0) && dfl[my][mx + 1] == f0 && dfl[my + 1][mx] == f0 && dfl[my + 1][mx + 1] == f0 && !(nat_on && !lvl && nat_floor(f0));
        if (ok && lvl) ok = dm[my][mx] != ' ' && dm[my][mx + 1] != ' ' && dm[my + 1][mx] != ' ' && dm[my + 1][mx + 1] != ' ';
        int hidden=0;
        if(ok&&!world_roof_show)for(int j=0;j<2;j++)for(int i=0;i<2;i++){
            int b=bld[my+j][mx+i];if(b&&(!b_see[b]||b_see[b]==STREET_CUT))hidden|=1<<(j*2+i);
        }
        int group=render_floor_group(hidden);
        if(ok&&group==2){done[my][mx]=done[my][mx+1]=done[my+1][mx]=done[my+1][mx+1]=2;continue;}
        if(!group)ok=0;
        if (!ok) continue;
        int vx, vy, vz; tile_view(&row, mx, 0, &vx, &vy, &vz);
        if (vz < -TILE * 2) continue;
        if (ABS(vx) > (vz * 3) / 4 + TILE * 3) continue;
        if (ABS(vy) > (vz * 5) / 8 + TILE * 4 + hm) continue;
        lift_to(lvl && hm ? gh_c(mx, my) : 0); gfx_floor_pass = !lvl; floor_block(mx, my); gfx_floor_pass = 0;
        done[my][mx] = done[my][mx + 1] = done[my + 1][mx] = done[my + 1][mx + 1] = 1;
      }
    }
    if (nat_on && !lvl) { lift_to(0); nat_ground(done, x0, x1, y0, y1); }
    PROF_END(0); }
    int lx0 = ex0, lx1 = ex1, ly0 = ey0, ly1 = ey1;
    if (lvl) { lx0 = MAX(lx0, lvl_bb[lvl][0]); ly0 = MAX(ly0, lvl_bb[lvl][1]); lx1 = MIN(lx1, lvl_bb[lvl][2]); ly1 = MIN(ly1, lvl_bb[lvl][3]); }
    for (int my = ly0; my <= ly1; my++) { const u32 *em = shell ? lvl_edge[lvl-1][my] : 0;   // (a storey seen from outside: only its edge)
      if (em && render_row_empty(em)) continue;
      TileView row=tile_view_row(&tvT,my);
      int sx0 = lx0, sx1 = lx1; tile_row_span(&row, 0, TILE * 3, TILE * 4 + 64, TILE * 5 + hm + 64, &sx0, &sx1);
      for (int mx = sx0; mx <= sx1; mx++) {
        if (em) {
            u32 w = em[mx >> 5] >> (mx & 31);
            if (!w) { mx |= 31; continue; }
            if (!(w & 1)) { mx+=prop_offset(w); if (mx>sx1) break; }
        }
        int id=bld[my][mx];
        int inR=mx>=rx0&&mx<=rx1&&my>=ry0&&my<=ry1;
        // Detail bounds grow to include whole buildings. Outdoor cells
        // in the extension cannot pass in_range, even across courtyards.
        if (!id && !inR) {
            int last = (my>=ry0 && my<=ry1 && mx<rx0) ? MIN(sx1,rx0-1) : sx1;
            mx = building_run_end(bld[my],mx,last,0);
            continue;
        }
        int wx = mx * TILE + TILE / 2, wz = -(my * TILE + TILE / 2);
        char c = dm[my][mx];
        if (c == ' ') continue;
        if (id && b_see[id]) inR=1;
        if(city&&id){
            if (!b_str[id] || (shell && (b_see[id] || b_lod[id]))) {
                mx = building_run_end(bld[my],mx,sx1,id);
                continue;
            }
            if ((!b_see[id] || b_see[id]==STREET_CUT) && !world_roof_show) {
                // Every interior cell of a verified rectangle has four
                // same-owner neighbors. Leave both exterior edges intact.
                if (!lvl && b_rect_get(id) && my > b_y0[id] && my < b_y1[id] &&
                    mx > b_x0[id] && mx < b_x1[id]) {
                    mx = b_x1[id]-1;
                    continue;
                }
                inR=0;
            }
        }
        if(!inR&&!b_str[id])continue;                     // past the range (a building cut by it is drawn whole)
        if (shell || !inR) {                                         // a storey seen from outside, or a far part of a building: its outside walls only
            if (shell && bld[my][mx] && (b_see[bld[my][mx]] || b_lod[bld[my][mx]])) continue;
            if (shell && cut_all && cut_here(mx, my) && (((wx - focx) * fdx) >> 12) + (((wz - focz) * fdz) >> 12) < -TILE / 4) continue;   // (over walls cut low: it would float)
            if(!lvl&&!is_wall(c)&&c!='D')continue;
            if(city&&!lvl&&id&&mx>0&&my>0&&mx<MW-1&&my<MH-1&&
                bld[my][mx-1]==id&&bld[my][mx+1]==id&&bld[my-1][mx]==id&&bld[my+1][mx]==id)continue;
            if(!tile_seen(&row,mx,0))continue;
            lift_to(hm?gh_c(mx,my):0);
            int low = b_see[id] == STREET_CUT;
            if(c=='D'){door_tile(mx,my,low ? WALL_LOW : WALL_FULL);if(lvl)fascia(mx,my);continue;}
            if (!is_wall(c) || !(open_air(mx - 1, my) || open_air(mx + 1, my) || open_air(mx, my - 1) || open_air(mx, my + 1) || !lvl)) { if (lvl && shell) fascia(mx, my); continue; }
            if(!lvl&&!city){char n4=0; if (mx > 0 && mx < MW - 1 && my > 0 && my < MH - 1) n4 = (dm[my][mx - 1] != '.' && dm[my][mx + 1] != '.' && dm[my - 1][mx] != '.' && dm[my + 1][mx] != '.'); if (n4) continue; }
            { PROF_BEGIN(); ws_lite = bld[my][mx] != 0; wall_tile(mx, my, low || c == 'w' ? WALL_LOW : WALL_FULL, low); ws_lite = 0; world_dbg_walls++; PROF_END(1); }
            if (lvl) fascia(mx, my);
            continue;
        }
        if (done[my][mx] && c == '.' && !lvl) continue;              // floor already drawn, nothing on it
        { int b = bld[my][mx];                                       // inside a building you are not in: its roof hides the rooms (only its walls show)
          if (b && !b_see[b] && !is_wall(c) && c != 'D' && !world_roof_show) continue; }
        // frustum: the tile centre in view space (a wall tile fits a ball of 340 round it; things on a tile can stand taller)
        if (is_wall(c) || c == '.') { if (!tile_seen(&row, mx, 0)) continue; }
        else { int vx, vy, vz, pm = (nat_on && !lvl && nat_plant_char(c)) ? TILE * 2 : 0; tile_view(&row, mx, 0, &vx, &vy, &vz);   // (a plant reaches further)
          if (vz < -TILE - pm) continue;
          if (ABS(vx) > (vz * 3) / 4 + TILE * 2 + pm) continue;
          if (ABS(vy) > (vz * 5) / 8 + TILE * 3 + pm + hm) continue; }
        if (!done[my][mx]) { PROF_BEGIN(); lift_to(lvl && hm ? gh_c(mx, my) : 0); gfx_floor_pass = !lvl; floor_tile(mx, my); gfx_floor_pass = 0; PROF_END(0); }
        if (lvl) { lift_to(hm ? gh_c(mx, my) : 0); fascia(mx, my); if (c == '.') continue; }
        if (is_wall(c)) {
            lift_to(hm ? gh_c(mx, my) : 0);
            int h = (c == 'w') ? WALL_LOW : WALL_FULL, cut = 0;
            if (cutaway && c != 'w' && cut_here(mx, my)) {
                int along = (((wx - focx) * fdx) >> 12) + (((wz - focz) * fdz) >> 12);   // distance past the focus along the view
                if (along < -TILE / 4) { h = WALL_LOW; cut = 1; }
            }
            { PROF_BEGIN(); ws_lite = bld[my][mx] && !b_see[bld[my][mx]] && !world_roof_show; wall_tile(mx, my, h, cut); ws_lite = 0; world_dbg_walls++; PROF_END(1); }
        } else if (c != '.') {
            if (c == 'D') { lift_to(hm ? gh_c(mx, my) : 0); int along = (((wx - focx) * fdx) >> 12) + (((wz - focz) * fdz) >> 12); door_tile(mx, my, (cutaway && cut_here(mx, my) && along < -TILE / 4) ? WALL_LOW : WALL_FULL); continue; }   // (the doorway is its door: no mat on the floor)
            if(defer_city_props)continue; // roofs/structure first; props have their own pass
            if (c == 'r') { lift_to(hm ? gh_c(mx, my) : 0); rug_tile(mx, my); continue; }
            lift_to(0);
            if (nat_on && !lvl && nat_plant_char(c)) {
                if (ABS(mx - fx) > 10 || ABS(my - fy) > 10) continue;   // (further off, the far cells' woods stand for them)
                int al = (((wx - focx) * fdx) >> 12) + (((wz - focz) * fdz) >> 12), ac = (((wx - focx) * fdz) >> 12) - (((wz - focz) * fdx) >> 12);
                int fade = al < TILE / 2 && al > -TILE * 4 && ABS(ac) < TILE * 3 / 2;   // (between the camera and you: see-through)
                PROF_BEGIN(); nat_plant(c, mx, my, t, fade); PROF_END(2);
                continue;
            }
            if (hm) lift_to(item_lift(mx, my, lvl));
            int rot = items_rotates(c) ? world_item_facing(mx, my) : 0;
            int along = items_along(c) ? world_along(mx, my, c) : 0;
            { PROF_BEGIN(); items_draw(c, mx, my, rot, along, t); PROF_END(2); }
        }
      }
    }
    // the street's things past the full-detail range (benches, fountains, lamps, bins: outdoors, not in a building): they stay in their
    // places out to the FULL DETAIL you picked, even when the speed helper pulls the range in (they used to blink in and out at its edge)
    extern int world_item_r, world_detail_r;
    if (!defer_city_props&&!lvl&&!shell&&world_item_r>world_detail_r) {
        const int IR = world_item_r;
        int ix0 = MAX(0, fx - IR), ix1 = MIN(MW - 1, fx + IR), iy0 = MAX(0, fy - IR), iy1 = MIN(MH - 1, fy + IR);
        // (which tiles hold such a thing does not change from frame to frame: they are kept as a bit a tile, 800 bytes in the PlayStation's
        //  1 KB scratchpad, which nothing else uses; worked out again when the map, its buildings or the window change. The loop reads
        //  only those bits, eight tiles at a time, in the same order as before, not every tile of the 25 x 25 square)
        { static u32 key[6] = { 0xffffffffu }; u32 k[6] = { (u32)world_stamp, bld_gen, (u32)world_wbx, (u32)world_wby, (u32)world_zone, (u32)nat_on };
          int same = 1; for (int i = 0; i < 6; i++) if (k[i] != key[i]) { same = 0; key[i] = k[i]; }
          if (!same) {
              memset((void *)oi_bits, 0, OI_ROW * MH);
              for (int my = 0; my < MH; my++) for (int mx = 0; mx < MW; mx++) {
                  char c = lifeMap[my][mx];
                  if (c == '.' || c == ' ' || c == 'D' || c == 'r' || is_wall(c) || bld[my][mx]) continue;
                  if (nat_on && nat_plant_char(c)) continue;
                  oi_bits[my * OI_ROW + (mx >> 3)] |= (u8)(1 << (mx & 7));
              } } }
        for (int my = iy0; my <= iy1; my++) { const volatile u8 *row = &oi_bits[my * OI_ROW];
          for (int mx = ix0; mx <= ix1; mx++) {
            { int w = row[mx >> 3] >> (mx & 7); if (!w) { mx |= 7; continue; } if (!(w & 1)) continue; }   // (eight tiles with nothing at a time)
            if (mx >= rx0 && mx <= rx1 && my >= ry0 && my <= ry1) continue;   // (the range did these)
            char c = dm[my][mx];
            int vx, vy, vz; tile_view(&tvT, mx, my, &vx, &vy, &vz);
            if (vz < -TILE || ABS(vx) > (vz * 3) / 4 + TILE * 2 || ABS(vy) > (vz * 5) / 8 + TILE * 3 + hm) continue;
            lift_to(hm ? item_lift(mx, my, 0) : 0);
            int rot = items_rotates(c) ? world_item_facing(mx, my) : 0;
            int along = items_along(c) ? world_along(mx, my, c) : 0;
            { extern int getenv_noshadow; int ks_ = getenv_noshadow; getenv_noshadow = 1;   // (past the range: no contact shadow, a blur at that distance)
              PROF_BEGIN(); items_draw(c, mx, my, rot, along, t); PROF_END(2); getenv_noshadow = ks_; }
        } }
    }
    lift_to(0);
}


// ================================================================== ROOFS
// Every enclosed building gets a roof over its top storey, worked out from its footprint: the height at each grid corner is
// its distance in from the footprint's edge (chessboard distance for a HIP roof, across the short side for a GABLE, none
// for FLAT), capped so a big building levels off. Eaves overhang the walls; gable ends are filled with plaster walls.
// (packed: a corner's height is 0..3, a tile is under a roof or not; 5 storeys of each as bytes were 65 KB)
#define RHW BORE_ROOF_HEIGHT_BYTES(MW + 1)
static u8 roofH[NLEVELS][MH + 1][RHW];           // exact 0..3 pitch steps: two bits per corner, all storeys retained
static u32 roofM[NLEVELS][MH][(MW + 31) / 32];   // 1: this tile is under the roof of storey l (a bit each, as lvl_edge)

static inline void rh_set(int l, int X, int Y, int h) { bore_roof_height_set(roofH[l][Y], X, h); }
static inline int rm_get(int l, int x, int y) { return (roofM[l][y][x >> 5] >> (x & 31)) & 1; }
static inline void rm_set(int l, int x, int y) { roofM[l][y][x >> 5] |= 1u << (x & 31); }
static u8 bld[MH][MW];                             // the building each ground tile belongs to (0: outdoors)
static u8 roof_tex_ok; static TexRef roof_tex;
static int enclose(char c) { return c == 'W' || c == 'E' || c == 'e' || c == 'D'; }
// The buildings: every connected indoor area of the ground storey, its footprint (a box round it), how many storeys it has, its
// roof (in SAN BOREAS each building has its own: style, colour and pitch from its own dice; elsewhere the build-mode choice)
// and its wall colour (for the far skyline).
static u8 b_top[NBLD], b_sty[NBLD], b_col[NBLD], b_pit[NBLD];
static u16 b_wall[NBLD]; static int nbld;
extern u16 bfs_q[];   // (sim.c's route-finding buffers: the roof rebuild borrows them)
static u8 lvl_bb[NLEVELS][4];                     // each storey's built-on box (x0, y0, x1, y1)

// Buildings sit inside their own blocks (a street runs along every block's top and left), so when the SAN BOREAS window moves,
// what was worked out for the blocks that stay is moved with them and only the blocks coming in are worked out (a few a frame).
static int bld_alloc(void) { for (int b = 1; b < NBLD; b++) if (b_x0[b] == 255) { b_lod[b]=b_see[b]=b_str[b]=b_shape[b]=0;b_rect_set(b,0); if (b > nbld) nbld = b; return b; } return NBLD - 1; }
static u8 rbox[NLEVELS][4];
int dbg_rr_hb, dbg_rr_n, dbg_rr_blk, dbg_ws[8];
// the roofs and buildings of the box [x0..x1] x [y0..y1] (the whole map, or a block that has just come in)
static u32 bld_gen;                                    // (bumped whenever the buildings are worked out again: what keys on bld[][] knows)
// The roof a building gets: one rule for the map's roofs (roof_region), the far view and the town models. sty: 0 hip, 1 gable (the ridge along the longer side), 2 flat, 3 a gable turned
// to the street (the ridge along the depth); col: a roofCol; pit: 1 or 2 (roofPitch). x y: the building's north-west corner tile in the whole map, w d: its size in tiles, top: its storeys above the
// ground one; gx gy: the block it stands on (version 7: a home's roof comes from the town plan: its form, and its neighbourhood's two roof colours).
COLD static void roof_pick(int x, int y, int w, int d, int top, int gx, int gy, const LotPlan *known, u8 *sty, u8 *col, u8 *pit) {
    u32 h = bm_hash(x, y, wsalt ^ 0x500Fu);
    *sty = (u8)(bore_generated_roof(h,w,d,top));
    *col = (u8)((h >> 4) % NROOF_COL); *pit = (u8)(1 + ((h >> 8) & 1));
    if (bm_gen >= 7) {
        BInfo pb; LotPlan q; const LotPlan *pq = known; if (!pq) { bm_block(gx, gy, &pb); bm_lot_plan(gx, gy, &pb, &q); pq = &q; }
        const LotPlan pp = *pq;
        if (pp.type != HT_NONE) { *sty = (u8)(pp.roof == RF_HIP || pp.type == HT_MANSION ? 0 : pp.roof == RF_FRONT && (pp.type == HT_COMPACT || pp.type == HT_BOX || pp.type == HT_TWO) ? 3 : 1);
            *col = (u8)((pp.pal + pp.rcol * 3) % NROOF_COL); *pit = (u8)(pp.type <= HT_RANCH ? 1 : 2); }
    }
}
COLD void world_roof_of(int bx, int by, const BInfo *b, const u8 *ft, const LotPlan *pl, u8 *sty, u8 *col, u8 *pit) {   // (the building at ft on that block: bm_lot_foot's walls and plan)
    roof_pick(bx * BM_BLK + ft[0], by * BM_BLK + ft[1], ft[2] - ft[0] + 1, ft[3] - ft[1] + 1, bm_storeys(b) - 1, bx, by, pl && pl->pal != 255 ? pl : 0, sty, col, pit);   // (an old home's plan has no palette: the world looks the lot up itself)
}
int world_roof_rise(int pit, int half) { return half * roofPitch[(pit & 15) % NROOF_PITCH] / TILE; }   // how high a roof rises over half its width (world units; half in units)
const u8 *world_roof_rgb(int col) { return roofCol[col % NROOF_COL]; }
COLD void world_plan_wall_rgb(int k, u8 *rgb) { u16 c = wp_top[NWP + NWX + k % NWPNEW]; rgb[0] = (u8)R8(c); rgb[1] = (u8)G8(c); rgb[2] = (u8)B8(c); }   // the colour of a neighbourhood's wall material k (the plan's (pal * 2 + wall) % 6)
COLD static void roof_region(int x0, int y0, int x1, int y1) {
    bld_gen++;
    int t0 = gfx_hb(); dbg_rr_n++;
    u8 (*out)[MW] = (u8 (*)[MW])bfs_par; u16 *q = bfs_q;
    u8 (*Dd)[MW] = (u8 (*)[MW])((u8 *)bfs_par + MH * MW);
    typedef const char (*Row)[MW + 1];
    Row mp[NLEVELS + 1];
    mp[0] = (Row)lifeMap;
    for (int l = 1; l <= NLEVELS; l++) { const Level *L = l < NLEVELS ? lv_get(l - 1) : 0; mp[l] = L ? (Row)L->map : 0; }
    int full = x0 == 0 && y0 == 0 && x1 == MW - 1 && y1 == MH - 1;
    // what was worked out here before goes
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { int b = bld[y][x]; if (b) { b_x0[b] = 255; bld[y][x] = 0; } }
    for (int l = 0; l < NLEVELS; l++) {
        if (full) { memset(roofM[l], 0, sizeof roofM[l]); memset(roofH[l], 0, sizeof roofH[l]); }
        else { for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) roofM[l][y][x >> 5] &= ~(1u << (x & 31));
               for (int Y = y0; Y <= y1 + 1; Y++) for (int X = x0; X <= x1 + 1; X++) rh_set(l, X, Y, 0); }
        if (l) { if (full) memset(lvl_edge[l-1], 0, sizeof lvl_edge[l-1]);
                 else for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) lvl_edge[l-1][y][x >> 5] &= ~(1u << (x & 31)); }
    }
    for (int l = 0; l < NLEVELS; l++) {
        Row m = mp[l]; rbox[l][2] = 0; rbox[l][0] = 1;           // (empty)
        if (!m) continue;
        int bx0 = MW, by0 = MH, bx1 = -1, by1 = -1;
        if (l == 0) { bx0 = x0; by0 = y0; bx1 = x1; by1 = y1; }
        else for (int y = y0; y <= y1; y++) { const char *row = m[y];
            for (int x = x0; x <= x1; x++) if (row[x] != ' ') { if (x < bx0) bx0 = x; if (x > bx1) bx1 = x; if (y < by0) by0 = y; if (y > by1) by1 = y; } }
        if (bx1 < 0) continue;                                   // nothing built on this storey here
        if (l) {   // the storey's edge: what stands next to open air (all that shows of it from outside: its outside walls, the floor's edge)
            for (int y = by0; y <= by1; y++) for (int x = bx0; x <= bx1; x++) {
                if (m[y][x] == ' ') continue;
                int air = x == 0 || y == 0 || x == MW - 1 || y == MH - 1 || m[y][x - 1] == ' ' || m[y][x + 1] == ' ' || m[y - 1][x] == ' ' || m[y + 1][x] == ' ';
                if (air) lvl_edge[l-1][y][x >> 5] |= 1u << (x & 31);
            }
            if (!lvl_used[l]) { lvl_used[l] = 1; lvl_bb[l][0] = (u8)bx0; lvl_bb[l][1] = (u8)by0; lvl_bb[l][2] = (u8)bx1; lvl_bb[l][3] = (u8)by1; }
            else { if (bx0 < lvl_bb[l][0]) lvl_bb[l][0] = (u8)bx0; if (by0 < lvl_bb[l][1]) lvl_bb[l][1] = (u8)by0;
                   if (bx1 > lvl_bb[l][2]) lvl_bb[l][2] = (u8)bx1; if (by1 > lvl_bb[l][3]) lvl_bb[l][3] = (u8)by1; }
        }
        int X0 = MAX(x0, bx0 - 1), Y0 = MAX(y0, by0 - 1), X1 = MIN(x1, bx1 + 1), Y1 = MIN(y1, by1 + 1);
        rbox[l][0] = (u8)X0; rbox[l][1] = (u8)Y0; rbox[l][2] = (u8)X1; rbox[l][3] = (u8)Y1;
        // outdoors: everything the box's edge reaches without crossing a wall, a door or a window (past it a storey is all air)
        for (int y = Y0; y <= Y1; y++) memset(&out[y][X0], 0, X1 - X0 + 1);
        int qh = 0, qt = 0;
        #define SEED(x, y) if (!out[y][x] && !enclose(m[y][x])) { out[y][x] = 1; q[qt++] = (u16)(((y) << 8) | (x)); }
        for (int x = X0; x <= X1; x++) { SEED(x, Y0) SEED(x, Y1) }
        for (int y = Y0 + 1; y < Y1; y++) { SEED(X0, y) SEED(X1, y) }
        while (qh < qt) { int c = q[qh++], cx = c & 255, cy = c >> 8;
            if (cx > X0) SEED(cx - 1, cy)
            if (cx < X1) SEED(cx + 1, cy)
            if (cy > Y0) SEED(cx, cy - 1)
            if (cy < Y1) SEED(cx, cy + 1)
        }
        #undef SEED
        Row up = l < NUP ? mp[l + 1] : 0;                        // a storey above covers it: no roof there
        for (int y = Y0; y <= Y1; y++) for (int x = X0; x <= X1; x++) {
            if (out[y][x]) continue;
            if (up && up[y][x] != ' ') continue;
            rm_set(l, x, y);
        }
        if (l == 0) {                                            // the buildings: connected indoor areas of the ground storey
            for (int y = Y0; y <= Y1; y++) for (int x = X0; x <= X1; x++) {
                if (out[y][x] || bld[y][x]) continue;
                int id = bld_alloc();
                b_x0[id] = b_x1[id] = (u8)x; b_y0[id] = b_y1[id] = (u8)y; b_top[id] = 0; b_wall[id] = 0;
                qh = qt = 0; bld[y][x] = (u8)id; q[qt++] = (u16)((y << 8) | x);
                while (qh < qt) { int c = q[qh++], cx = c & 255, cy = c >> 8;
                    if (cx < b_x0[id]) b_x0[id] = (u8)cx; if (cx > b_x1[id]) b_x1[id] = (u8)cx; if (cy < b_y0[id]) b_y0[id] = (u8)cy; if (cy > b_y1[id]) b_y1[id] = (u8)cy;
                    if (!b_wall[id] && is_wall(lifeMap[cy][cx])) b_wall[id] = wp_top[wallMap[cy][cx] % NWALLS] | 0x8000;
                    #define NB(nx, ny) if (!out[ny][nx] && !bld[ny][nx]) { bld[ny][nx] = (u8)id; q[qt++] = (u16)(((ny) << 8) | (nx)); }
                    if (cx > X0) NB(cx - 1, cy)
                    if (cx < X1) NB(cx + 1, cy)
                    if (cy > Y0) NB(cx, cy - 1)
                    if (cy < Y1) NB(cx, cy + 1)
                    #undef NB
                }
                // qt is the exact number of connected indoor tiles, counted
                // as the region is generated; no per-frame shape scan needed.
                b_rect_set(id, house_lod_box_safe(qt, b_x0[id], b_y0[id], b_x1[id], b_y1[id]));
            }
        }
    }
    for (int l = 1; l < NLEVELS; l++) if (rbox[l][2] >= rbox[l][0])   // how tall each building is
        for (int y = rbox[l][1]; y <= rbox[l][3]; y++) for (int x = rbox[l][0]; x <= rbox[l][2]; x++) { int b = bld[y][x]; if (b && rm_get(l, x, y) && l > b_top[b]) b_top[b] = (u8)l; }
    // A simplified upper-storey box across the ground-floor bounds would
    // invent walls through a recessed upper terrace, missing wing or
    // courtyard. Reject that LOD when any upper floor lacks perimeter
    // support. Interior stairwell openings do NOT disqualify an otherwise
    // intact outer wall ring. Cached in b_rect, so there is no frame cost.
    for(int b=1;b<=nbld;b++)if(b_x0[b]!=255&&b_top[b]&&b_rect_get(b)){
        if(!full&&(b_x1[b]<x0||b_x0[b]>x1||b_y1[b]<y0||b_y0[b]>y1))continue;
        for (int l = 1; l <= b_top[b]; l++) {
            Row upper = mp[l];
            if (!upper || !house_lod_shell_ring(&upper[0][0], MW + 1,
                                                b_x0[b], b_y0[b], b_x1[b], b_y1[b])) {
                b_rect_set(b, 0); break;
            }
        }
    }
    for(int b=1;b<=nbld;b++){ // only rebuilt houses need a new roof plan
        if(b_x0[b]==255)continue;
        if(!full&&(b_x1[b]<x0||b_x0[b]>x1||b_y1[b]<y0||b_y0[b]>y1))continue;
        if (world_zone == ZONE_CITY && world_wbx >= 0) {
            u8 sty, col, pit; int gx = (world_wbx * BM_BLK + b_x0[b]) / BM_BLK, gy = (world_wby * BM_BLK + b_y0[b]) / BM_BLK;
            roof_pick(world_wbx * BM_BLK + b_x0[b], world_wby * BM_BLK + b_y0[b], b_x1[b] - b_x0[b] + 1, b_y1[b] - b_y0[b] + 1, b_top[b], gx, gy, 0, &sty, &col, &pit);
            b_sty[b] = sty == 3 ? 1 : sty; b_col[b] = col; b_pit[b] = (u8)(sty == 3 ? pit | 16 : pit);   // (16: the gable turned to the street: the ridge runs back from it)
        } else { b_sty[b] = (u8)world_roof_style; b_col[b] = (u8)world_roof_col; b_pit[b] = (u8)world_roof_pitch; }
    }
    // Validate common two-part homes against the actual tiles and storeys.
    for(int b=1;b<=nbld;b++){
        if(b_x0[b]==255)continue;
        if(!full&&(b_x1[b]<x0||b_x0[b]>x1||b_y1[b]<y0||b_y0[b]>y1))continue;
        b_shape[b]=0;if(b_rect_get(b))continue;
        HouseShapeRect a={b_x0[b],b_y0[b],b_x1[b]+1,b_y1[b]+1},body,wing;
        for(int code=1;code<=12;code++){
            if(!house_shape_decode(a,code,&body,&wing))continue;
            int ok=1;
            for(int y=a.z0;y<a.z1&&ok;y++)for(int x=a.x0;x<a.x1;x++){
                int in=house_shape_contains(body,x,y)||house_shape_contains(wing,x,y);
                if((bld[y][x]==b)!=in){ok=0;break;}
            }
            for(int l=1;l<=b_top[b]&&ok;l++){
                Row up=mp[l];
                if(!up||!house_lod_shell_ring(&up[0][0],MW+1,body.x0,body.z0,body.x1-1,body.z1-1)){ok=0;break;}
                for(int y=wing.z0;y<wing.z1&&ok;y++)for(int x=wing.x0;x<wing.x1;x++)
                    if(up[y][x]!=' '){ok=0;break;}
            }
            if(ok){b_shape[b]=(u8)code;break;}
        }
    }
    b_sty[0] = (u8)world_roof_style; b_col[0] = (u8)world_roof_col; b_pit[0] = (u8)world_roof_pitch;
    for (int l = 0; l < NLEVELS; l++) {
        if (rbox[l][2] < rbox[l][0]) continue;
        int X0 = rbox[l][0], Y0 = rbox[l][1], X1 = rbox[l][2], Y1 = rbox[l][3];
        #define M_(y, x) rm_get(l, x, y)
        // the distance in from the roof's edge (chessboard: a forward and a backward sweep), for the hip roofs
        for (int y = Y0; y <= Y1; y++) for (int x = X0; x <= X1; x++) {
            if (!M_(y, x)) { Dd[y][x] = 0; continue; }
            int v = x > X0 ? Dd[y][x - 1] : 0;
            if (y > Y0) { int a = Dd[y - 1][x]; if (a < v) v = a;
                          a = x > X0 ? Dd[y - 1][x - 1] : 0; if (a < v) v = a;
                          a = x < X1 ? Dd[y - 1][x + 1] : 0; if (a < v) v = a; }
            else v = 0;
            Dd[y][x] = (u8)MIN(v + 1, 250);
        }
        for (int y = Y1; y >= Y0; y--) for (int x = X1; x >= X0; x--) {
            if (!M_(y, x)) continue;
            int v = x < X1 ? Dd[y][x + 1] : 0;
            if (y < Y1) { int a = Dd[y + 1][x]; if (a < v) v = a;
                          a = x < X1 ? Dd[y + 1][x + 1] : 0; if (a < v) v = a;
                          a = x > X0 ? Dd[y + 1][x - 1] : 0; if (a < v) v = a; }
            else v = 0;
            if (v + 1 < Dd[y][x]) Dd[y][x] = (u8)(v + 1);
        }
        for (int y = Y0; y <= Y1; y++) for (int x = X0; x <= X1; x++) {
            if (!M_(y, x)) continue;
            int st = b_sty[bld[y][x]];
            if (st == 0) { if (Dd[y][x] > 4) Dd[y][x] = 4; }
            else if (st == 1) {                                  // GABLE: the ridge runs along each building's longer side
                int up = 0, dn = 0, lf = 0, rt = 0;
                while (y - up - 1 >= 0 && M_(y - up - 1, x)) up++;
                while (y + dn + 1 < MH && M_(y + dn + 1, x)) dn++;
                while (x - lf - 1 >= 0 && M_(y, x - lf - 1)) lf++;
                while (x + rt + 1 < MW && M_(y, x + rt + 1)) rt++;
                int across_y = MIN(up, dn) + 1, across_x = MIN(lf, rt) + 1;
                Dd[y][x] = (u8)(!(b_pit[bld[y][x]] & 16) && (up + dn) <= (lf + rt) ? across_y : across_x);   // (a front gable: always the ridge along the depth)
            } else Dd[y][x] = 0;                                  // FLAT
        }
        // the corners: the lowest of the four tiles round each (capped: wide buildings level off). On the box's edge: 0
        for (int Y = Y0 + 1; Y <= Y1; Y++) { const u8 *ra = Dd[Y - 1], *rb_ = Dd[Y];
            for (int X = X0 + 1; X <= X1; X++) {
                int mn = ra[X - 1]; if (ra[X] < mn) mn = ra[X]; if (rb_[X - 1] < mn) mn = rb_[X - 1]; if (rb_[X] < mn) mn = rb_[X];
                rh_set(l, X, Y, MIN(mn, 3));
            } }
        #undef M_
    }
    int t = gfx_hb() - t0; if (t > dbg_rr_hb) dbg_rr_hb = t; if (!full && t > dbg_rr_blk) dbg_rr_blk = t;
}
static void roof_rebuild(void) {
    for (int b = 0; b < NBLD; b++) b_x0[b] = 255;
    nbld = 0;
    memset(b_rect, 0, sizeof b_rect);
    memset(b_see,0,sizeof b_see);memset(b_str,0,sizeof b_str);memset(b_shape,0,sizeof b_shape);
    memset(bld,0,sizeof bld);
    for (int l = 0; l < NLEVELS; l++) lvl_used[l] = 0;
    lvl_used[0] = 1; lvl_bb[0][0] = 0; lvl_bb[0][1] = 0; lvl_bb[0][2] = MW - 1; lvl_bb[0][3] = MH - 1;
    roof_region(0, 0, MW - 1, MH - 1);
    roof_dirty = 0; memset(rq_dirty, 0, sizeof rq_dirty); rq_n = 0;
}
// the window moved dx, dy tiles (whole blocks): the roofs, the buildings and the storeys' edges move with it
// a bit a tile: the map slid by (dx, dy) tiles. A row is three words, slid as words (it went a bit at a time: 6400 tests a map, eleven maps,
// most of the 870 hb the window's move cost in one frame)
_Static_assert((MW + 31) / 32 == 3 && MW > 64, "bits_shift: a row is three words");
static void bits_shift(u32 (*rows)[(MW + 31) / 32], int dx, int dy) {
    const u32 top=(1u<<(CITY_TILES-64))-1;
    int y0=dy>=0?0:CITY_TILES-1,y1=dy>=0?CITY_TILES:-1,st=dy>=0?1:-1;   // (in place: rows read before they are written)
    for (int y = y0; y != y1; y += st) {
        int ys = y + dy; u32 *d = rows[y];
        if(ys<0||ys>=CITY_TILES){d[0]=d[1]=d[2]=0;continue;}
        u32 a = rows[ys][0], b = rows[ys][1], c = rows[ys][2] & top; int k = dx;   // new bit x = old bit x + dx
        while (k >= 32) { a = b; b = c; c = 0; k -= 32; }
        while (k <= -32) { c = b; b = a; a = 0; k += 32; }
        if (k > 0) { a = (a >> k) | (b << (32 - k)); b = (b >> k) | (c << (32 - k)); c >>= k; }
        else if (k < 0) { k = -k; c = (c << k) | (b >> (32 - k)); b = (b << k) | (a >> (32 - k)); a <<= k; }
        d[0] = a; d[1] = b; d[2] = c & top;
    }
}
static void roof_shift(int dx, int dy) {
    bld_gen++;
    for (int l = 0; l < NLEVELS; l++) {
        bore_roof_height_shift(&roofH[l][0][0],RHW,CITY_TILES+1,CITY_TILES+1,dx,dy);
        bits_shift(roofM[l], dx, dy);
        if (l) {
            bits_shift(lvl_edge[l-1], dx, dy);
            if (lvl_used[l]) {
                int a = lvl_bb[l][0] - dx, b = lvl_bb[l][1] - dy, c = lvl_bb[l][2] - dx, d = lvl_bb[l][3] - dy;
                a=MAX(a,0);b=MAX(b,0);c=MIN(c,CITY_TILES-1);d=MIN(d,CITY_TILES-1);
                if (c < a || d < b) lvl_used[l] = 0;
                else { lvl_bb[l][0] = (u8)a; lvl_bb[l][1] = (u8)b; lvl_bb[l][2] = (u8)c; lvl_bb[l][3] = (u8)d; }
            }
        }
    }
    shift2d(&bld[0][0],MW,CITY_TILES,CITY_TILES,dx,dy,0);
    for (int b = 1; b <= nbld; b++) {
        if (b_x0[b] == 255) continue;
        int a = b_x0[b] - dx, c = b_x1[b] - dx, e = b_y0[b] - dy, f = b_y1[b] - dy;
        if(a<0||e<0||c>=CITY_TILES||f>=CITY_TILES){
            if(c>=0&&f>=0&&a<CITY_TILES&&e<CITY_TILES)roof_dirty=1;
            b_x0[b]=255;b_see[b]=0;continue;
        }
        b_x0[b] = (u8)a; b_x1[b] = (u8)c; b_y0[b] = (u8)e; b_y1[b] = (u8)f;
    }
    // (no building's tiles may point at a freed one: a building is either kept whole or gone whole, so bld's gone parts left too)
}
static void roof_pending(int picked) {                   // at most one roof region a frame
    if (picked < 0 || picked >= WB * WB) return;
    int wx = picked % WB, wy = picked / WB;
    if (!rq_dirty[wy][wx]) return;
    int x0=wx*BM_BLK,y0=wy*BM_BLK,x1=x0+BM_BLK-1,y1=y0+BM_BLK-1;
    // A cross-block custom house must never have only half its building
    // ID invalidated. Fall back to a complete metadata rebuild in this
    // exceptional case, before any altered geometry can be submitted.
    for(int b=1;b<=nbld;b++){
        if(b_x0[b]==255||b_x1[b]<x0||b_x0[b]>x1||b_y1[b]<y0||b_y0[b]>y1)continue;
        if(b_x0[b]<x0||b_x1[b]>x1||b_y0[b]<y0||b_y1[b]>y1){roof_rebuild();return;}
    }
    rq_dirty[wy][wx]=0;rq_n--;
    roof_region(x0,y0,x1,y1);
}
#ifdef BORE_DC
#define RTS 32
static void roof_tex_make(void) {   // (Dreamcast: 32 x 32, rounded clay tiles in courses, every other course offset; filtered smooth when SMOOTH is on)
    u16 *px = atlas_scratch_hi();
    for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) {
        int course = y / 8, ry = y & 7, off = (course & 1) * 4, tx = (x + off) & 7;
        int v = 17 - ry * 12 / 8;                                   // each tile darkens toward its lower edge
        int curve = tx < 4 ? tx : 7 - tx; v += curve - 2;           // rounded: the middle of a tile is lighter
        if (tx == 0) v -= 4;                                        // the gaps between tiles
        if (ry == 7) v -= 5;                                        // the shadow under a course
        v += ((x * 7 + y * 13) & 3) - 1;
        v = CLAMP(v, 4, 20); px[y * 32 + x] = RGB(v, v, v);
    }
    roof_tex = atlas_add(32, 32, px); roof_tex_ok = 1;
}
#else
#define RTS 16
static void roof_tex_make(void) {   // shingles: courses of overlapping tiles, every other course offset
    u16 *px = atlas_scratch_hi();   // (16 x 16)
    for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
        int course = y / 4, off = (course & 1) * 4, v = 15 - (y & 3);          // each shingle darkens toward its lower edge
        if (((x + off) & 7) == 0) v -= 5;                                       // the gaps between shingles
        if ((y & 3) == 3) v -= 6;
        v += ((x * 7 + y * 13) & 3) - 1;
        v = CLAMP(v, 4, 20); px[y * 16 + x] = RGB(v, v, v);
    }
    roof_tex = atlas_add(16, 16, px); roof_tex_ok = 1;
}
#endif
static inline int rmask(int l, int x, int y) { return x >= 0 && y >= 0 && x < MW && y < MH && rm_get(l, x, y); }
static int rc_sty;
// Only an intact rectangular top floor uses an analytic ridge. All other
// storeys retain the local footprint field, including recessed wings.
static int rc_rect_b,rc_axis;
static int roof_begin_profile(int b,int l,int pitch){
    rc_rect_b=(b && b_top[b]==l && b_sty[b]!=2 && b_rect_get(b))?b:0;
    if(!rc_rect_b)return pitch;
    int w=b_x1[b]-b_x0[b]+1,d=b_y1[b]-b_y0[b]+1;
    rc_axis=b_sty[b]==0?0:(!(b_pit[b]&16)&&w>=d)?1:2;
    int half=(rc_axis==2?w:rc_axis==1?d:MIN(w,d))/2;
    return half>3?(3*pitch+half/2)/half:pitch;
}
static int rh_get(int l,int x,int y){
    int b=rc_rect_b;
    if(!b)return bore_roof_height_get(roofH[l][y],x);
    int dx=MIN(x-b_x0[b],b_x1[b]+1-x),dz=MIN(y-b_y0[b],b_y1[b]+1-y);
    if(dx<0 || dz<0)return 0;
    if(rc_axis==1)return dz;
    if(rc_axis==2)return dx;
    return b_x1[b]-b_x0[b]>=b_y1[b]-b_y0[b]?MIN(2*dx,dz):MIN(dx,2*dz);
}
// The light and shingle direction both use the first tile's gradient.
// A rectangular roof has separable distances to the opposing eaves.
// Share those four distances across the corners, including odd ridges.
static void roof_gradient(int l,int x,int y,int *sx,int *sz) {
    int b=rc_rect_b, nw,ne,sw,se;
    if (b && x >= b_x0[b] && x <= b_x1[b] && y >= b_y0[b] && y <= b_y1[b]) {
        int west=x-b_x0[b],east=b_x1[b]-x,north=y-b_y0[b],south=b_y1[b]-y;
        int dx0=MIN(west,east+1),dx1=MIN(west+1,east);
        int dy0=MIN(north,south+1),dy1=MIN(north+1,south);
        if (rc_axis==1) { *sx=0; *sz=2*(dy0-dy1); return; }
        if (rc_axis==2) { *sx=2*(dx1-dx0); *sz=0; return; }
        if (west+east >= north+south) { dx0*=2; dx1*=2; }
        else { dy0*=2; dy1*=2; }
        nw=MIN(dx0,dy0); ne=MIN(dx1,dy0); sw=MIN(dx0,dy1); se=MIN(dx1,dy1);
    } else {
        nw=rh_get(l,x,y); ne=rh_get(l,x+1,y);
        sw=rh_get(l,x,y+1); se=rh_get(l,x+1,y+1);
    }
    *sx=ne+se-nw-sw; *sz=nw+ne-sw-se;
}
static void roof_corner(int l, int X, int Y, SVECTOR *v, int base, int pitch) {   // a roof corner, the eaves pushed out at the footprint's edge
    int h = rh_get(l, X, Y), ox = 0, oz = 0, OVH = 34;
    // A row contributes two adjacent bits, west then east. Only read
    // separate words at a 32-tile seam or an inclusive map boundary.
    int north, south;
    if ((X & 31) && X < MW && Y && Y < MH) {
        int shift = (X & 31) - 1;
        north = (roofM[l][Y-1][X>>5] >> shift) & 3;
        south = (roofM[l][Y][X>>5] >> shift) & 3;
    } else {
        north = rmask(l,X-1,Y-1) | (rmask(l,X,Y-1) << 1);
        south = rmask(l,X-1,Y) | (rmask(l,X,Y) << 1);
    }
    int sides = north | south;
    if (!(sides & 1)) ox = -OVH;
    if (!(sides & 2)) ox = OVH;
    if (!north) oz = OVH;
    if (!south) oz = -OVH;
    if (rc_sty == 2) { ox = ox / 2; oz = oz / 2; }               // a flat roof: a short lip, no slope
    int drop = (h == 0 && rc_sty != 2) ? (OVH * pitch) >> 8 : 0;
    setVector(v, X * TILE + ox, base - h * pitch + drop - (rc_sty == 2 ? 10 : 0), -Y * TILE + oz);
}
static int rc_l, rc_base, rc_pitch;
static const XV *cc_roof_at(int X, int Y) {          // a roof corner (eaves and all), transformed once a frame
    CornerCache *c = &cc_roof; int i = X - c->x0, j = Y - c->y0;
    SVECTOR s SVEC_ALIGN;
    if ((unsigned)i > CW || (unsigned)j > CW) { XV *t = &cc_tmp[cc_tmpi++ & 7]; roof_corner(rc_l, X, Y, &s, rc_base, rc_pitch); gfx_xform(&s, t, 1); return t; }
    u32 bit = 1u << i;
    if (!(c->valid[j] & bit)) {
        roof_corner(rc_l, X, Y, &s, rc_base, rc_pitch);
        gfx_xform(&s, &c->v[j][i], 1);
        c->valid[j] |= bit;
    }
    return &c->v[j][i];
}
static int rx0, rx1, ry0, ry1, ex0, ex1, ey0, ey1;           // this frame's detail range, and that range grown to take in the buildings it cuts through
static inline int in_range(int x,int y){
    int b=bld[y][x];
    if(world_zone==ZONE_CITY&&world_wbx>=0&&b)return b_str[b];
    if(x>=rx0&&x<=rx1&&y>=ry0&&y<=ry1)return 1;
    return b&&b_str[b];
}
static u32 gab_col[4];   // (roofs_draw: the gable walls' colour facing each way, worked out once a frame)
// Only exposed edges can close a gable. Test all four while we have
// the row and column to hand, then avoid the loop on interior tiles.
static inline int roof_exposed(int l,int x,int y) {
    int bits = 0;
    if (y+1 == MH || !rm_get(l,x,y+1)) bits |= 1;
    if (x+1 == MW || !rm_get(l,x+1,y)) bits |= 2;
    if (!y || !rm_get(l,x,y-1)) bits |= 4;
    if (!x || !rm_get(l,x-1,y)) bits |= 8;
    return bits;
}
static void gables(int l, int x, int y, int base, int pitch,int edges) {
    edges &= roof_exposed(l,x,y);
    if (!edges) return;
    for (int k = 0; k < 4; k++) {
        if (!(edges & (1 << k))) continue;
        int X1, Y1, X2, Y2;   // the edge's two corners, in the order that faces outward
        if (k == 0) { X1 = x; Y1 = y + 1; X2 = x + 1; Y2 = y + 1; } else if (k == 1) { X1 = x + 1; Y1 = y + 1; X2 = x + 1; Y2 = y; }
        else if (k == 2) { X1 = x + 1; Y1 = y; X2 = x; Y2 = y; } else { X1 = x; Y1 = y; X2 = x; Y2 = y + 1; }
        int h1 = rh_get(l, X1, Y1), h2 = rh_get(l, X2, Y2);
        if (!h1 && !h2) continue;
        SVECTOR a, b2, cc, dd;
        setVector(&a, X1 * TILE, base - h1 * pitch, -Y1 * TILE); setVector(&b2, X2 * TILE, base - h2 * pitch, -Y2 * TILE);
        setVector(&cc, X1 * TILE, base, -Y1 * TILE); setVector(&dd, X2 * TILE, base, -Y2 * TILE);
        u32 g = gab_col[k];
        wquad_f(&a, &b2, &cc, &dd, g & 255, (g >> 8) & 255, g >> 16, 1);
    }
}
// a 2x2 of roof tiles far off that lie in one plane, under one building: drawn as one quad (half the roof's work out there)
static int roof_merge_ok(int l, int x, int y, int b, int k) {   // a k x k square of one building's roof, all in one plane: one quad
    if (x + k > MW || y + k > MH) return 0;
    // All accepted cells must have this same building ID. Consequently
    // in_range can be proved for the entire rectangle before scanning.
    if(world_zone==ZONE_CITY&&world_wbx>=0&&b){
        if(!b_str[b])return 0;
    }else if(!(b&&b_str[b])&&(x<rx0||y<ry0||x+k-1>rx1||y+k-1>ry1))return 0;
    // The draw loop asks for aligned 2x2 and 4x4 groups. One mask
    // comparison per row replaces the individual roof-bit queries.
    u32 mask=((1u<<k)-1u)<<(x&31);
    for(int j=0;j<k;j++){
        if((x&31)+k<=32){
            if((roofM[l][y+j][x>>5]&mask)!=mask)return 0;
        }else for(int i=0;i<k;i++)if(!rm_get(l,x+i,y+j))return 0;
        for(int i=0;i<k;i++)if(bld[y+j][x+i]!=b)return 0;
    }
    // A rectangular gable varies on only one axis. Its height is a
    // tent function, so a span on either side of the ridge is planar.
    // Odd widths leave one flat tile across the top.
    if (rc_rect_b && rc_axis) {
        int a=rc_axis==1?y:x;
        int lo=rc_axis==1?b_y0[rc_rect_b]:b_x0[rc_rect_b];
        int hi=1+(rc_axis==1?b_y1[rc_rect_b]:b_x1[rc_rect_b]);
        if (a>=lo && a+k<=hi) return 2*(a+k)<=lo+hi || 2*a>=lo+hi;
    }
    int h00=rh_get(l,x,y),ax=rh_get(l,x+1,y)-h00,ay=rh_get(l,x,y+1)-h00;
    // The first three samples already define the plane. No duplicate
    // height reads or per-corner multiplications for the remaining grid.
    int row=h00;
    for(int j=0;j<=k;j++,row+=ay){
        int first=j==0?2:j==1?1:0,expect=row+first*ax;
        for(int i=first;i<=k;i++,expect+=ax)if(rh_get(l,x+i,y+j)!=expect)return 0;
    }
    return 1;
}
static void chimney(int l, int X, int Y, int base, int pitch) {   // a brick chimney through the roof, standing at that corner
    int h = rh_get(l, X, Y); if (h < 1) return;
    int ry = base - h * pitch, yt = ry - 84, yb = ry + 24, x0 = X * TILE - 22, x1 = X * TILE + 22, z0 = -Y * TILE + 22, z1 = -Y * TILE - 22;
    SVECTOR a, b, c, d;
    #define CQ(ax,ay,az,bx,by,bz,cx,cy,cz,dx,dy,dz,r,g,bl) { setVector(&a, ax, ay, az); setVector(&b, bx, by, bz); setVector(&c, cx, cy, cz); setVector(&d, dx, dy, dz); wquad_f(&a, &b, &c, &d, r, g, bl, 1); }
    CQ(x0, yt, z1, x1, yt, z1, x0, yb, z1, x1, yb, z1, 150, 74, 58)      // south
    CQ(x1, yt, z0, x0, yt, z0, x1, yb, z0, x0, yb, z0, 128, 62, 48)      // north
    CQ(x0, yt, z0, x0, yt, z1, x0, yb, z0, x0, yb, z1, 120, 58, 46)      // west
    CQ(x1, yt, z1, x1, yt, z0, x1, yb, z1, x1, yb, z0, 138, 68, 52)      // east
    CQ(x0 - 4, yt, z0 + 4, x1 + 4, yt, z0 + 4, x0 - 4, yt, z1 - 4, x1 + 4, yt, z1 - 4, 74, 64, 60)   // the cap
    #undef CQ
}
#ifdef BORE_DC
static void ridge_cap(int l, int x, int y, int base, int pitch) {   // (Dreamcast) a ridge board along a roof's top line, and a rooftop vent
    int h = rh_get(l, x, y); if (h < 1) return;
    int hx = rh_get(l, x + 1, y), hy = rh_get(l, x, y + 1);
    SVECTOR a, b, c, d; int yy = base - h * pitch - 9, L = CLAMP(gfx_light(0, -ONE, 0), 60, 220);
    int r = (150 * L) >> 7, g = (70 * L) >> 7, bl = (52 * L) >> 7;
    if (hx == h && rh_get(l, x, y - 1) < h && rh_get(l, x, y + 1) < h) {   // a ridge running along x
        int X0 = x * TILE - (rmask(l, x - 1, y) && rh_get(l, x - 1, y) == h ? 0 : 6), X1 = (x + 1) * TILE + 6, Z = -y * TILE;
        setVector(&a, X0, yy, Z + 15); setVector(&b, X1, yy, Z + 15); setVector(&c, X0, yy, Z - 15); setVector(&d, X1, yy, Z - 15); wquad_f(&a, &b, &c, &d, r, g, bl, 1);
        setVector(&a, X0, yy, Z + 15); setVector(&b, X1, yy, Z + 15); setVector(&c, X0, yy + 9, Z + 21); setVector(&d, X1, yy + 9, Z + 21); wquad_f(&a, &b, &c, &d, r * 3 / 4, g * 3 / 4, bl * 3 / 4, 1);
        setVector(&a, X1, yy, Z - 15); setVector(&b, X0, yy, Z - 15); setVector(&c, X1, yy + 9, Z - 21); setVector(&d, X0, yy + 9, Z - 21); wquad_f(&a, &b, &c, &d, r * 5 / 8, g * 5 / 8, bl * 5 / 8, 1);
    } else if (hy == h && rh_get(l, x - 1, y) < h && rh_get(l, x + 1, y) < h) {   // along z
        int Z0 = -y * TILE + 6, Z1 = -(y + 1) * TILE - 6, X = x * TILE;
        setVector(&a, X - 15, yy, Z0); setVector(&b, X + 15, yy, Z0); setVector(&c, X - 15, yy, Z1); setVector(&d, X + 15, yy, Z1); wquad_f(&a, &b, &c, &d, r, g, bl, 1);
        setVector(&a, X + 15, yy, Z0); setVector(&b, X + 15, yy, Z1); setVector(&c, X + 21, yy + 9, Z0); setVector(&d, X + 21, yy + 9, Z1); wquad_f(&a, &b, &c, &d, r * 3 / 4, g * 3 / 4, bl * 3 / 4, 1);
        setVector(&a, X - 15, yy, Z1); setVector(&b, X - 15, yy, Z0); setVector(&c, X - 21, yy + 9, Z1); setVector(&d, X - 21, yy + 9, Z0); wquad_f(&a, &b, &c, &d, r * 5 / 8, g * 5 / 8, bl * 5 / 8, 1);
    }
}
static void roof_unit(int X, int Z, int Y, int w, int hgt) {   // (Dreamcast) a rooftop box: an air-conditioner or a stair hut
    SVECTOR a, b, c, d; int x0 = X - w, x1 = X + w, z0 = Z + w, z1 = Z - w, yt = Y - hgt;
    setVector(&a, x0, yt, z0); setVector(&b, x1, yt, z0); setVector(&c, x0, yt, z1); setVector(&d, x1, yt, z1); wquad_f(&a, &b, &c, &d, 176, 176, 170, 1);
    setVector(&a, x0, yt, z0); setVector(&b, x1, yt, z0); setVector(&c, x0, Y, z0); setVector(&d, x1, Y, z0); wquad_f(&a, &b, &c, &d, 128, 130, 132, 1);
    setVector(&a, x1, yt, z0); setVector(&b, x1, yt, z1); setVector(&c, x1, Y, z0); setVector(&d, x1, Y, z1); wquad_f(&a, &b, &c, &d, 100, 102, 106, 1);
    setVector(&a, x0, yt, z1); setVector(&b, x0, yt, z0); setVector(&c, x0, Y, z1); setVector(&d, x0, Y, z0); wquad_f(&a, &b, &c, &d, 112, 114, 118, 1);
}
#endif
static void roofs_draw(int fx, int fy) {
    if (!roof_tex_ok) roof_tex_make();
    // The light is constant in this roof pass (world axes). A zero entry is
    // unused; gfx_light always returns at least 16 for ordinary world shading.
    u8 roof_light[75] = {0};
    // Neighbouring shingles often share both the palette and light level.
    const u8 *last_palette = NULL;
    int last_light = -1;
    u32 last_tint = 0;
    int light_pitch[3]={-1,-1,-1};
    gfx_set_identity();
    { static const signed char ex[4] = { 0, 1, 0, -1 }, ey[4] = { 1, 0, -1, 0 };
      for (int k = 0; k < 4; k++) { int Lw = gfx_light(ex[k] * ONE, 0, -ey[k] * ONE); gab_col[k] = (u32)MIN(255, (226 * Lw) >> 7) | ((u32)MIN(255, (214 * Lw) >> 7) << 8) | ((u32)MIN(255, (190 * Lw) >> 7) << 16); } }
    u32 skip_r[4][(MW + 31) / 32];   // (the merged squares' lower rows, a ring of four rows)
    for (int l = 0; l < NLEVELS; l++) {
        if (!lvl_used[l]) continue;
        u32 *skip_cur = skip_r[0]; memset(skip_r, 0, sizeof skip_r);
        int base = -(l + 1) * WALL_FULL;
        TileView tv; tile_view_init(&tv, TILE / 2, base - 170, -TILE / 2);
        rc_l = l; rc_base = base;
        int cache_lift = 0, cache_pitch = -1, cache_style = -1;
        int cur_b = -1, pitch_idx = 1, pitch = 170; const u8 *rc = roofCol[0];
        int lx0 = ex0, ly0 = ey0, lx1 = ex1, ly1 = ey1;                // (an upper storey's roofs lie in its built-on box, a tile round)
        if (l) { lx0 = MAX(lx0, lvl_bb[l][0] - 1); ly0 = MAX(ly0, lvl_bb[l][1] - 1); lx1 = MIN(lx1, lvl_bb[l][2] + 1); ly1 = MIN(ly1, lvl_bb[l][3] + 1); }
        // (a flat roof is drawn from its first tile, wherever that is: so those tiles are always looked at; the rest only where the view reaches)
        static u8 fr_lo[MH], fr_hi[MH]; memset(fr_lo, 255, sizeof fr_lo); memset(fr_hi, 0, sizeof fr_hi);
        for (int b = 1; b <= nbld; b++) if (b_x0[b] != 255 && b_sty[b] == 2 && b_top[b] == l && b_y0[b] < MH) { if (b_x0[b] < fr_lo[b_y0[b]]) fr_lo[b_y0[b]] = b_x0[b]; if (b_x0[b] > fr_hi[b_y0[b]]) fr_hi[b_y0[b]] = b_x0[b]; }
        for (int y = ly0; y <= ly1; y++) { const u32 *row = roofM[l][y];
          if (y > ly0) memset(skip_r[(y - 1) & 3], 0, sizeof skip_r[0]); skip_cur = skip_r[y & 3];   // (the merged squares' lower rows)
          if (render_row_empty(row)) continue;
          TileView viewrow=tile_view_row(&tv,y);
          int sx0 = lx0, sx1 = lx1; tile_row_span(&viewrow, 0, TILE + 64, TILE * 2 + 64, TILE * 3 + 64, &sx0, &sx1);
          if (fr_lo[y] <= fr_hi[y]) { if (sx0 > sx1) sx0 = sx1 = fr_lo[y]; if (fr_lo[y] < sx0) sx0 = fr_lo[y]; if (fr_hi[y] > sx1) sx1 = fr_hi[y]; sx0 = MAX(sx0, lx0); sx1 = MIN(sx1, lx1); }
          for (int x = sx0; x <= sx1; x++) {
            u32 w = (row[x >> 5] & ~skip_cur[x >> 5]) >> (x & 31);
            if (!w) { x |= 31; continue; }
            if (!(w & 1)) { x+=prop_offset(w); if (x>sx1) break; }
            int b = bld[y][x];
            if (b && ((world_zone == ZONE_CITY && world_wbx >= 0 && !b_str[b]) ||
                      (b_see[b] && !world_fp && !world_roof_show))) {
                x = building_run_end(bld[y],x,sx1,b);
                continue;
            }
            if (!in_range(x, y)) continue;
            // A complete flat slab is submitted once, at its anchor.
            // Jump over later rows before setting up lighting or terrain.
            // Recessed and edited roofs without the anchor still use tiles.
            int flat = b && b_sty[b]==2 && b_top[b]==l && b_rect_get(b);
            if (flat && (x!=b_x0[b] || y!=b_y0[b]) && rm_get(l,b_x0[b],b_y0[b])) {
                x=b_x1[b];
                continue;
            }
            if(b!=cur_b){
                cur_b=b; pitch_idx=(b_pit[b]&15)%NROOF_PITCH;
                pitch=roofPitch[pitch_idx]; rc=roofCol[b_col[b]%NROOF_COL]; rc_sty=b_sty[b];
                pitch=roof_begin_profile(b,l,pitch);
                if(light_pitch[pitch_idx]!=pitch){
                    memset(roof_light+25*pitch_idx,0,25);light_pitch[pitch_idx]=pitch;
                }
                rc_pitch=pitch;
                cache_pitch=-1; // a shared corner may belong to another roof
            }
            if (flat && x==b_x0[b] && y==b_y0[b]) {
                lift_to(world_zone == ZONE_CITY && world_wbx >= 0 ? gh_c(b_x0[b], b_y0[b]) : 0);
                int X0 = b_x0[b] * TILE - 17, X1 = (b_x1[b] + 1) * TILE + 17, Z0 = -b_y0[b] * TILE + 17, Z1 = -(b_y1[b] + 1) * TILE - 17, Y = base - 10;
                SVECTOR a, bb, cc, dd; setVector(&a, X0, Y, Z0); setVector(&bb, X1, Y, Z0); setVector(&cc, X0, Y, Z1); setVector(&dd, X1, Y, Z1);
                int L = CLAMP(gfx_light(0, -ONE, 0), 60, 220);
                wquad_f(&a, &bb, &cc, &dd, (118 * L) >> 7, (116 * L) >> 7, (112 * L) >> 7, !world_fp);
                setVector(&a, X0, Y - 24, Z1); setVector(&bb, X1, Y - 24, Z1); setVector(&cc, X0, Y, Z1); setVector(&dd, X1, Y, Z1); wquad_f(&a, &bb, &cc, &dd, 150, 146, 140, 1);   // the parapet
                setVector(&a, X1, Y - 24, Z0); setVector(&bb, X0, Y - 24, Z0); setVector(&cc, X1, Y, Z0); setVector(&dd, X0, Y, Z0); wquad_f(&a, &bb, &cc, &dd, 150, 146, 140, 1);
                setVector(&a, X0, Y - 24, Z0); setVector(&bb, X0, Y - 24, Z1); setVector(&cc, X0, Y, Z0); setVector(&dd, X0, Y, Z1); wquad_f(&a, &bb, &cc, &dd, 132, 128, 124, 1);
                setVector(&a, X1, Y - 24, Z1); setVector(&bb, X1, Y - 24, Z0); setVector(&cc, X1, Y, Z1); setVector(&dd, X1, Y, Z0); wquad_f(&a, &bb, &cc, &dd, 132, 128, 124, 1);
#ifdef BORE_DC
                if (!world_fp) { int hh_ = (b_x0[b] * 7 + b_y0[b] * 13 + b_x1[b]) & 7, wd = X1 - X0 - 120, dp = Z0 - Z1 - 120;
                    if (wd > 100 && dp > 100) { roof_unit(X0 + 70 + (hh_ * 53) % wd, Z1 + 70 + (hh_ * 37) % dp, Y, 26, 30);
                                                if (wd > 400 && dp > 300) roof_unit(X0 + 70 + (hh_ * 91 + 200) % wd, Z1 + 70 + (hh_ * 61 + 150) % dp, Y, 40, 44); } }
#endif
                x=b_x1[b];
                continue;
            }
            int vx, vy, vz; tile_view(&viewrow, x, 0, &vx, &vy, &vz);
            if (vz < -TILE) continue;
            if (ABS(vx) > (vz * 3) / 4 + TILE * 2) continue;
            if (ABS(vy) > (vz * 5) / 8 + TILE * 3) continue;
            lift_to(b && world_zone == ZONE_CITY && world_wbx >= 0 ? gh_c(b_x0[b], b_y0[b]) : 0);   // (only for what is drawn: not for the tiles the view culls)
            // (further off, a roof's plane in fewer quads: 2 x 2 tiles past 7 tiles, 4 x 4 past 13; the shingles are a blur there)
            int sp = 1;
            if (!world_fp && !(x & 3) && !(y & 3) && vz > TILE * 13 && x + 3 <= lx1 && y + 3 <= ly1 && roof_merge_ok(l, x, y, b, 4)) sp = 4;
            else if (!world_fp && !(x & 1) && !(y & 1) && vz > TILE * 7 && x + 1 <= lx1 && y + 1 <= ly1 && roof_merge_ok(l, x, y, b, 2)) sp = 2;
            int big = sp > 1;
            if (!big && b && rc_sty != 2 && l == b_top[b] && x == b_x0[b] + 2 && y == b_y0[b] + 1 && b_x1[b] - b_x0[b] >= 5 && ((b_x0[b] * 7 + b_y0[b] * 13) & 1) && vz < TILE * 14) chimney(l, x, y, base, pitch);   // (a chimney on every other home, close up)
#ifdef BORE_DC
            if (!big && !world_fp && b && rc_sty != 2 && vz < TILE * 14) ridge_cap(l, x, y, base, pitch);
#endif
            // Adjacent roofs may share a grid corner but not a lifted matrix,
            // pitch or overhang style. Never reuse a projection across those contexts.
            if(render_roof_projection_changed(cache_lift,cache_pitch,cache_style,gfx_lift,pitch,rc_sty)){
                cc_begin(&cc_roof,ex0,ey0);
                cache_lift=gfx_lift;cache_pitch=pitch;cache_style=rc_sty;
            }
            const XV *A = cc_roof_at(x, y), *B = cc_roof_at(x + sp, y), *C = cc_roof_at(x, y + sp), *DQ = cc_roof_at(x + sp, y + sp);
            // Gables have their own visibility. Reject only the roof surface,
            // and keep near-plane clipping for tiles crossing the eye.
            int near = nc_need4(A, B, C, DQ);
            if (near || xv_vis4(A, B, C, DQ, !world_fp)) {
                int ceiling = world_fp && b && b_see[b];
                u32 c, uv[4] = {0};
                if (ceiling) {
                    int lc = CLAMP(gfx_light_amb() * 2, 80, 190);
                    c = (u32)lc | ((u32)(lc - 4) << 8) | ((u32)(lc - 12) << 16);
                } else {
                    int sx,sz; roof_gradient(l,x,y,&sx,&sz);
                    int dhx=(sx*pitch)/2, dhz=(sz*pitch)/2;
                    // Most hip/gable/flat tiles have one of 25 normals per pitch.
                    // Cache exact lighting for the whole pass, including changes in
                    // diffuse strength when ambient is unchanged. Exotic slopes fall back.
                    int li=render_roof_light_index(pitch_idx,sx,sz), L=li>=0?roof_light[li]:0;
                    if(!L){
                        int len=isqrt(dhx*dhx+TILE*TILE+dhz*dhz);if(len<1)len=1;
                        L=gfx_light((-dhx*4096)/len,(-TILE*4096)/len,(-dhz*4096)/len);
                        if(li>=0)roof_light[li]=(u8)L;
                    }
                    if (last_palette != rc || last_light != L) {
                        last_palette=rc; last_light=L;
                        last_tint=gfx_grade_tex((u32)MIN(255, (rc[0]*L)>>7) |
                            ((u32)MIN(255, (rc[1]*L)>>7) << 8) | ((u32)MIN(255, (rc[2]*L)>>7) << 16));
                    }
                    c=last_tint;
                    // Across the slope, swapping the middle UVs for a quarter turn.
                    u32 origin = roof_tex.u | ((u32)roof_tex.v << 8);
                    int across = ABS(dhz) >= ABS(dhx);
                    uv[0] = origin;
                    uv[across ? 1 : 2] = origin + RTS - 1;
                    uv[across ? 2 : 1] = origin + ((RTS - 1) << 8);
                    uv[3] = origin + (RTS - 1) * 257;
                }
                if (near) {
                    SVECTOR s4[4] SVEC_ALIGN;
                    roof_corner(l,x,y,&s4[0],base,pitch); roof_corner(l,x+sp,y,&s4[1],base,pitch);
                    roof_corner(l,x,y+sp,&s4[2],base,pitch); roof_corner(l,x+sp,y+sp,&s4[3],base,pitch);
                    const u32 cc[4] = { c, c, c, c };
                    nc_quad(&s4[0], &s4[1], &s4[2], &s4[3], cc, !ceiling, ceiling ? 0 : roof_tex.tpage, 0, uv, !world_fp);
                } else if (ceiling) gfx_put_f4(A, B, C, DQ, c);
                // One shade for the whole tile. A flat textured quad saves
                // three packet words and applies fog only once.
                else gfx_put_ft4(A, B, C, DQ, c, (u32)roof_tex.tpage << 16, 0, uv[0], uv[1], uv[2], uv[3], 0);
            }
            if(big){
                // sp is 2 or 4 and x is aligned; the group cannot straddle
                // a 32-bit mask word. Mark each covered row in one store.
                u32 merged=((1u<<sp)-1u)<<(x&31);
                for(int j=0;j<sp;j++){
                    if(j)skip_r[(y+j)&3][x>>5]|=merged;
                    for(int i=0;i<sp;i++){
                        int edges=render_roof_edge_mask(i,j,sp);
                        if(edges)gables(l,x+i,y+j,base,pitch,edges);
                    }
                }
                x+=sp-1;
            }else gables(l,x,y,base,pitch,15);
        } }
    }
    lift_to(0);
}
// ---- the far skyline: buildings past the detail range, as boxes (a wall colour, a band of windows a storey, the roof) ----
static void far_quad(int ax, int ay, int az, int bx, int by, int bz, int cx, int cy, int cz, int dx, int dy, int dz, u16 col, int L) {
    SVECTOR a, b, c, d; setVector(&a, ax, ay, az); setVector(&b, bx, by, bz); setVector(&c, cx, cy, cz); setVector(&d, dx, dy, dz);
    wquad_f(&a,&b,&c,&d,MIN(255,(R8(col)*L)>>7),MIN(255,(G8(col)*L)>>7),MIN(255,(B8(col)*L)>>7),1);
}
static void lod_up(int b) {   // the storeys of a building that is past 9 tiles: a box of walls with a band of windows each (what far_box makes of a whole building)
    int x0 = b_x0[b] * TILE, x1 = (b_x1[b] + 1) * TILE, zN = -b_y0[b] * TILE, zS = -(b_y1[b] + 1) * TILE;
    { int HT = (b_top[b] + 1) * WALL_FULL, cx = (x0 + x1) / 2, cz = (zN + zS) / 2, rad = MAX(x1 - x0, zN - zS) * 3 / 4 + HT / 2; if (!gfx_visible(cx, -HT / 2, cz, rad + 600)) return; }   // (off the screen: not even transformed)
    u16 wc = b_wall[b] ? b_wall[b] : RGB(24, 22, 19), glass = RGB(6, 9, 14);
    int LS = CLAMP(gfx_light(0, 0, -ONE), 40, 220), LN = CLAMP(gfx_light(0, 0, ONE), 40, 220), LW = CLAMP(gfx_light(-ONE, 0, 0), 40, 220), LE = CLAMP(gfx_light(ONE, 0, 0), 40, 220);
    lift_to(world_zone == ZONE_CITY && world_wbx >= 0 ? gh_c(b_x0[b], b_y0[b]) : 0);
    for (int l = 1; l <= b_top[b]; l++) {
        int yb = -(l * WALL_FULL), yt = yb - WALL_FULL, ya = yb - 360, yw = yb - 170, I = 60, O = 6;
        far_quad(x0, yt, zS, x1, yt, zS, x0, yb, zS, x1, yb, zS, wc, LS);
        far_quad(x1, yt, zN, x0, yt, zN, x1, yb, zN, x0, yb, zN, wc, LN);
        far_quad(x0, yt, zN, x0, yt, zS, x0, yb, zN, x0, yb, zS, wc, LW);
        far_quad(x1, yt, zS, x1, yt, zN, x1, yb, zS, x1, yb, zN, wc, LE);
        far_quad(x0 + I, ya, zS - O, x1 - I, ya, zS - O, x0 + I, yw, zS - O, x1 - I, yw, zS - O, glass, LS + 40);
        far_quad(x1 - I, ya, zN + O, x0 + I, ya, zN + O, x1 - I, yw, zN + O, x0 + I, yw, zN + O, glass, LN + 40);
        far_quad(x0 - O, ya, zN - I, x0 - O, ya, zS + I, x0 - O, yw, zN - I, x0 - O, yw, zS + I, glass, LW + 40);
        far_quad(x1 + O, ya, zS + I, x1 + O, ya, zN - I, x1 + O, yw, zS + I, x1 + O, yw, zN - I, glass, LE + 40);
    }
}
// The non-city skyline uses the same ridge endpoints as the city proxy.
static void skyline_roof(int x0,int zN,int x1,int zS,int top,int style,int pitch,u16 roof,u16 wall){
    BoreRoofRun run=bore_roof_run(x1-x0,zN-zS,style,3*TILE);
    int crest=top-world_roof_rise(pitch,run.run);
    SVECTOR eave[4] SVEC_ALIGN, ridge[4] SVEC_ALIGN;
    for(int i=0;i<4;i++){
        int east=i==1||i==2,south=i>=2;
        setVector(&eave[i],east?x1:x0,top,south?zS:zN);
        setVector(&ridge[i],east?x1-run.x:x0+run.x,crest,south?zS+run.z:zN-run.z);
    }
    int light=CLAMP(gfx_light(0,-ONE*3/4,-ONE/2),50,230);
    for(int i=0;i<4;i++){
        int j=(i+1)&3, shade=i&1?light*7/8:i==0?light*3/4:light;
        u16 col=(i&1?run.x:run.z)?roof:wall;
        int r=MIN(255,(R8(col)*shade)>>7),g=MIN(255,(G8(col)*shade)>>7),blue=MIN(255,(B8(col)*shade)>>7);
        if(ridge[i].vx==ridge[j].vx&&ridge[i].vz==ridge[j].vz)
            gfx_tri_f(&eave[i],&eave[j],&ridge[i],r,g,blue,0);
        else wquad_f(&eave[i],&eave[j],&ridge[i],&ridge[j],r,g,blue,0);
    }
}
static void far_box(int b, int windows) {
    int x0 = b_x0[b] * TILE, x1 = (b_x1[b] + 1) * TILE, zN = -b_y0[b] * TILE, zS = -(b_y1[b] + 1) * TILE;
    int st = b_top[b] + 1, HT = st * WALL_FULL, cx = (x0 + x1) / 2, cz = (zN + zS) / 2, rad = MAX(x1 - x0, zN - zS) * 3 / 4 + HT / 2;
    if (!gfx_visible(cx, -HT / 2, cz, rad)) return;
    u16 wc = b_wall[b] ? b_wall[b] : RGB(24, 22, 19), glass = RGB(6, 9, 14);
    int LS = CLAMP(gfx_light(0, 0, -ONE), 40, 220), LN = CLAMP(gfx_light(0, 0, ONE), 40, 220), LW = CLAMP(gfx_light(-ONE, 0, 0), 40, 220), LE = CLAMP(gfx_light(ONE, 0, 0), 40, 220);
    far_quad(x0, -HT, zS, x1, -HT, zS, x0, 0, zS, x1, 0, zS, wc, LS);          // south
    far_quad(x1, -HT, zN, x0, -HT, zN, x1, 0, zN, x0, 0, zN, wc, LN);          // north
    far_quad(x0, -HT, zN, x0, -HT, zS, x0, 0, zN, x0, 0, zS, wc, LW);          // west
    far_quad(x1, -HT, zS, x1, -HT, zN, x1, 0, zS, x1, 0, zN, wc, LE);          // east
    if (windows) for (int s = 0; s < st; s++) {                              // a band of windows round each storey
        int ya = -(s * WALL_FULL + 360), yb = -(s * WALL_FULL + 170), I = 60, O = 6;
        far_quad(x0 + I, ya, zS - O, x1 - I, ya, zS - O, x0 + I, yb, zS - O, x1 - I, yb, zS - O, glass, LS + 40);
        far_quad(x1 - I, ya, zN + O, x0 + I, ya, zN + O, x1 - I, yb, zN + O, x0 + I, yb, zN + O, glass, LN + 40);
        far_quad(x0 - O, ya, zN - I, x0 - O, ya, zS + I, x0 - O, yb, zN - I, x0 - O, yb, zS + I, glass, LW + 40);
        far_quad(x1 + O, ya, zS + I, x1 + O, ya, zN - I, x1 + O, yb, zS + I, x1 + O, yb, zN - I, glass, LE + 40);
    }
    const u8 *rc = roofCol[b_col[b] % NROOF_COL]; u16 rcol = RGB(rc[0] >> 3, rc[1] >> 3, rc[2] >> 3);
    if (b_sty[b] == 2) { u16 roof = RGB(16, 16, 17); far_quad(x0, -HT - 8, zN, x1, -HT - 8, zN, x0, -HT - 8, zS, x1, -HT - 8, zS, roof, CLAMP(gfx_light(0, -ONE, 0), 60, 220)); }
    else skyline_roof(x0,zN,x1,zS,-HT,b_sty[b]==0?1:(b_pit[b]&16)?3:2,b_pit[b]&15,rcol,wc);
}
int dbg_ao_hb, dbg_roof_hb, world_hb_roofs, world_hb_sky1;
int world_hb_l0, world_hb_up, world_up_walls, world_up_wprims, world_up_fl;
// the buildings that stand between the camera and you are seen into, like the one you are in: no roof, no storeys above yours,
// the rooms shown (the walls on the camera's side are cut low as ever)
static int slab1(int o, int d, int lo, int hi, int *t0, int *t1) {   // the ray o + d t (t 0..4096) through lo..hi: narrows t0..t1
    if (d == 0) return o >= lo && o <= hi;
    int ta=((lo-o)*4096)/d,tb=((hi-o)*4096)/d;
    if (ta > tb) { int t = ta; ta = tb; tb = t; }
    if (ta > *t0) *t0 = ta; if (tb < *t1) *t1 = tb;
    return *t0 <= *t1;
}
static void see_through(int focus,int fx,int fy,int cutaway){
    if(world_fp){
        memset(b_see,0,sizeof b_see);
        for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
            int x=fx+dx,y=fy+dy;
            if((unsigned)x<MW&&(unsigned)y<MH&&bld[y][x])b_see[bld[y][x]]=1;
        }
        return;
    }
    int city=world_zone==ZONE_CITY&&world_wbx>=0;
    int automatic=city&&cutaway==1;
    if(!cutaway||world_roof_show){
        memset(b_see,0,sizeof b_see);
        if(focus&&!city&&!world_roof_show)b_see[focus]=1;
        return;
    }
    int ex=cam.eye.vx,ey=cam.eye.vy,ez=cam.eye.vz;
    int dx=cam.at.vx-ex,dy=cam.at.vy-ey,dz=cam.at.vz-ez;
    int tx0=MIN(ex,cam.at.vx)/TILE-2,tx1=MAX(ex,cam.at.vx)/TILE+2;
    int ty0=-MAX(ez,cam.at.vz)/TILE-2,ty1=-MIN(ez,cam.at.vz)/TILE+2;
    b_see[0]=0;
    for(int b=1;b<=nbld;b++){
        if(b_x0[b]==255){b_see[b]=0;continue;}
        if(b==focus){b_see[b]=automatic?6:1;continue;}
        // Hold the entered room at its threshold. From the street only
        // open an exterior if it actually crosses the camera sightline.
        if(automatic&&!focus&&b_see[b]>1&&b_see[b]<STREET_CUT&&render_box_gap(fx,fy,b_x0[b],b_y0[b],b_x1[b],b_y1[b])<=1){
            b_see[b]--;continue;
        }
        int pad=b_see[b]?112:24; // wider exit band, narrower entry band
        b_see[b]=0;
        if((automatic&&focus)||b_x1[b]<tx0||b_x0[b]>tx1||b_y1[b]<ty0||b_y0[b]>ty1)continue;
        int t0=0,t1=4096-300;
        if(!slab1(ex,dx,b_x0[b]*TILE-pad,(b_x1[b]+1)*TILE+pad,&t0,&t1))continue;
        if(!slab1(ez,dz,-(b_y1[b]+1)*TILE-pad,-b_y0[b]*TILE+pad,&t0,&t1))continue;
        int lift=city?gh_c(b_x0[b],b_y0[b]):0;
        if(!slab1(ey,dy,-lift-(b_top[b]+1)*WALL_FULL-(automatic?256:600),-lift,&t0,&t1))continue;
        b_see[b]=automatic?STREET_CUT:1;
    }
}

int world_detail_r = 12;                        // the full-detail range round you, tiles (the options menu)
int world_item_r = 12;                          // the street's things are drawn this far round you, whatever the speed helper does (main: FULL DETAIL)
int world_far_range = 34;                       // how far (tiles) the skyline reaches (more with 8 MB: everything in the window)
// ---- the island beyond the range: 4x4-tile cells out to 40 tiles round you (its land, its woods a raised canopy, the sea past its
// shores), going into the haze; the endless sea past them is the sky's (far_sky_sea) ----
#define NCELL (MW / 4)
static u16 fc_col[NCELL][NCELL]; static u8 fc_kind[NCELL][NCELL]; static int fc_stamp = -1; static u32 fc_for;
static void nat_far_cells(void) {
    int isl = world_zone == ZONE_ISLAND;
    for (int cy = 0; cy < NCELL; cy++) for (int cx = 0; cx < NCELL; cx++) {
        int r = 0, g = 0, b = 0, wet = 0, trees = 0;
        if (!isl) {   // the floors' own colours (a building's ground under its box: its wall colour)
            for (int k = 0; k < 16; k++) {
                int x = cx * 4 + (k & 3), y = cy * 4 + (k >> 2), f = floorMap[y][x] % NFLOORS; char c = lifeMap[y][x];
                if (f == FL_WATER) wet++;
                if (c == 'g' || c == '3' || c == '6' || c == 'u') trees++;
                u16 col = (is_wall(c) || c == 'D') ? wp_top[wallMap[y][x] % NWALLS] : fl_avg[f];
                r += C_R(col) << 3; g += C_G(col) << 3; b += C_B(col) << 3;
            }
            r >>= 4; g >>= 4; b >>= 4;
            if (trees) { int t = MIN(trees * 30, 200); r = (r * (256 - t) + 34 * t) >> 8; g = (g * (256 - t) + 70 * t) >> 8; b = (b * (256 - t) + 30 * t) >> 8; }
            fc_col[cy][cx] = RGB(r >> 3, g >> 3, b >> 3);
            fc_kind[cy][cx] = (u8)((wet >= 9) | (MIN(trees, 7) << 1));
            continue;
        }
        int j = CLAMP((nat_noise(ngr_j, cx * 4 + 2, cy * 4 + 2) - 96) * 4, 0, 255);
        for (int k = 0; k < 16; k++) {
            int x = cx * 4 + (k & 3), y = cy * 4 + (k >> 2), f = floorMap[y][x]; char c = lifeMap[y][x];
            if (f == FL_WATER) { wet++; r += 22; g += 70; b += 120; continue; }
            if (c == 'g' || c == '3' || c == '6') trees++;
            if (is_wall(c) || c == 'D' || f < NFL) { r += 150; g += 104; b += 76; continue; }   // (a hut: its roof)
            switch (f) {
                case FL_SAND: r += 150; g += 136; b += 100; break;
                case FL_ROCK: r += 112; g += 104; b += 92; break;
                case FL_SOIL: r += 120; g += 96; b += 70; break;
                default: r += 76 - ((38 * j) >> 8); g += 124 - ((38 * j) >> 8); b += 46 - ((12 * j) >> 8); break;
            }
        }
        r >>= 4; g >>= 4; b >>= 4;
        if (trees) { int t = MIN(trees * 40, 220); r = (r * (256 - t) + 30 * t) >> 8; g = (g * (256 - t) + 74 * t) >> 8; b = (b * (256 - t) + 30 * t) >> 8; }
        fc_col[cy][cx] = RGB(r >> 3, g >> 3, b >> 3);
        fc_kind[cy][cx] = (u8)((wet >= 9) | (MIN(trees, 7) << 1));
    }
}
#define XYW_(v) (*(const u32 *)&(v)->x)
static void nat_far(int px, int py) {
    static int fc_zone = -1;
    if (fc_stamp != world_stamp || fc_for != ngr_for || fc_zone != world_zone) { nat_far_cells(); fc_stamp = world_stamp; fc_for = ngr_for; fc_zone = world_zone; }
    u16 outc = world_zone == ZONE_ISLAND ? RGB(22 >> 3, 70 >> 3, 120 >> 3) : fl_avg[world_zone == ZONE_TOWN ? FL_SAND : FL_GRASS];   // past the map: the sea, or the land going on
    int out_r = C_R(outc) << 3, out_g = C_G(outc) << 3, out_b = C_B(outc) << 3, out_h = world_zone == ZONE_ISLAND ? 24 : 0;
    #define FN 18
    const int S = world_zone == ZONE_ISLAND ? 1 : 2, NN = S == 1 ? FN : 12;   // (off the island the land is plain: cells twice the size, out as far, for a third of the work)
    static SVECTOR fs[2][FN + 1] SVEC_ALIGN; static XV fv[2][FN + 1]; static u32 fcl[2][FN + 1]; static u8 fk[2][FN + 1]; int rlo[2], rhi[2];
    int c0x = ((px >> 2) - NN * S / 2) & ~(S - 1), c0y = ((py >> 2) - NN * S / 2) & ~(S - 1);
    int fwx = cam.at.vx - cam.eye.vx, fwz = cam.at.vz - cam.eye.vz, fl = isqrt(fwx * fwx + fwz * fwz); if (fl < 1) fl = 1;
    fwx = (fwx << 12) / fl; fwz = (fwz << 12) / fl;                       // (the way the camera looks: what lies behind it is not worked out)
    VECTOR org; setVector(&org, c0x * 4 * TILE, 0, -c0y * 4 * TILE); gfx_set_object(&org, 0);
    int Lg = CLAMP(gfx_light(0, -ONE, 0), 40, 200);
    int south = cam.eye.vz < -(c0y * 4 + NN * S * 2) * TILE;                    // (the rows nearest the camera go in first: they are drawn last)
    u32 *ot = gfx_ot() + OT_GROUND_FAR;
    for (int n = 0, cur = 0; n <= NN; n++, cur ^= 1) {
        int j = south ? NN - n : n;
        {   // the corners of this row in front of the camera (a run: the distance ahead changes evenly along it)
            int d = ((c0x * 4 * TILE - cam.eye.vx) * fwx + (-(c0y + j * S) * 4 * TILE - cam.eye.vz) * fwz) >> 12, st = (S * 4 * TILE * fwx) >> 12;
            rlo[cur] = NN + 1; rhi[cur] = -1;
            for (int i = 0; i <= NN; i++, d += st) if (d >= -2 * TILE * S) { if (rlo[cur] > NN) rlo[cur] = i; rhi[cur] = i; }
        }
        for (int i = rlo[cur]; i <= rhi[cur]; i++) {
            int r = 0, g = 0, b = 0, h = 0;
            for (int k = 0; k < 4; k++) {
                int cx = c0x + i * S - 1 + (k & 1), cy = c0y + j * S - 1 + (k >> 1);
                if (cx < 0 || cy < 0 || cx >= NCELL || cy >= NCELL) { r += out_r; g += out_g; b += out_b; h += out_h; continue; }
                u16 c = fc_col[cy][cx]; int kd = fc_kind[cy][cx];
                r += C_R(c) << 3; g += C_G(c) << 3; b += C_B(c) << 3; h += (kd & 1) ? 24 : -(kd >> 1) * 40;
            }
            r = MIN((r * Lg) >> 9, 255); g = MIN((g * Lg) >> 9, 255); b = MIN((b * Lg) >> 9, 255);
            fcl[cur][i] = (u32)r | ((u32)g << 8) | ((u32)b << 16); fk[cur][i] = 0;
            setVector(&fs[cur][i], i * S * 4 * TILE, h / 4, -j * S * 4 * TILE);
        }
        if (rhi[cur] >= rlo[cur]) gfx_xform(fs[cur] + rlo[cur], fv[cur] + rlo[cur], rhi[cur] - rlo[cur] + 1);
        if (!n) continue;
        int jr = south ? j : j - 1;                                         // (the row of cells between the two rows of corners)
        int ilo = MAX(rlo[0], rlo[1]), ihi = MIN(rhi[0], rhi[1]) - 1;
        for (int i = ilo; i <= ihi; i++) {
            int tx = (c0x + i * S) * 4, ty = (c0y + jr * S) * 4;
            if (tx >= ngx0 && tx + 4 * S - 1 <= ngx1 && ty >= ngy0 && ty + 4 * S - 1 <= ngy1) continue;   // (wholly under the full ground)
            const XV *P = fv[cur ^ 1], *Q = fv[cur];
            const XV *A = south ? &Q[i] : &P[i], *B = south ? &Q[i + 1] : &P[i + 1], *C = south ? &P[i] : &Q[i], *Dd = south ? &P[i + 1] : &Q[i + 1];
            if (!xv_vis4(A, B, C, Dd, 0)) continue;
            #define FCOL(row, k) if (!fk[row][k]) { fcl[row][k] = nat_haze(fcl[row][k], fv[row][k].z); fk[row][k] = 1; }
            FCOL(cur, i) FCOL(cur, i + 1) FCOL(cur ^ 1, i) FCOL(cur ^ 1, i + 1)
            #undef FCOL
            u32 ca = south ? fcl[cur][i] : fcl[cur ^ 1][i], cb = south ? fcl[cur][i + 1] : fcl[cur ^ 1][i + 1], cc = south ? fcl[cur ^ 1][i] : fcl[cur][i], cd = south ? fcl[cur ^ 1][i + 1] : fcl[cur][i + 1];
            u32 *q = xv_alloc(9); if (!q) break;
            q[1] = ca | 0x38000000u; q[2] = XYW_(A); q[3] = cb; q[4] = XYW_(B); q[5] = cc; q[6] = XYW_(C); q[7] = cd; q[8] = XYW_(Dd);
            q[0] = (8u << 24) | (*ot & 0xffffff); *ot = (u32)q & 0xffffff; gfx_frame_prims++;
        }
    }
    gfx_set_identity();
    #undef FN
}
#undef XYW_

// ---- the window's own ground past the full-detail range, when the far view is off (chosen, or given up by the speed helper: it is,
// in any busy street). Without it the ground ended a few steps away (the range is 5 tiles in a town with the helper on) and the
// street's things past it stood in the sky. A grid of 8 x 8-tile cells over the window, its corners on the hills and transformed once
// by the GTE (121 corners, three at a time), each cell one flat quad the colour of the floor in its middle, at the back of the frame
// (the detailed floor is drawn over it). Cells inside the range, or reaching behind the eye, are left to the near floor.
u32 far_haze_col(u32 col, int zw);
// Material-preserving low-detail ground, cached in compact block-local
// rectangles. Dense custom layouts fall back to a complete temporary list.
#define ground_cache (terrain_render_cache.city)
static u8 ground_count[WB][WB];
static int ground_key[WB*WB],ground_seen_stamp=-1,ground_seen_edit=-1;
/* Acknowledge only a known local mutation or origin rebase. Any unknown
 * world_stamp change, terrain edit or zone/union switch still clears all
 * keys before drawing, so saved or built-on ground cannot stay stale. */
static void ground_cache_note_local(int wx,int wy){
    if(terrain_cache_owner!=TERRAIN_CACHE_CITY||ground_seen_stamp!=world_stamp-1||
       ground_seen_edit!=bm_edit_stamp)return;
    if(wx>=0&&wy>=0)ground_cache_drop(ground_key,world_wbx+wx,world_wby+wy);
    ground_seen_stamp=world_stamp;
}
static int ground_rebuild(int wx,int wy,u32 *out,int cap){
    u8 mat[GROUND_PATCH_MAX];int ox=wx*BM_BLK,oy=wy*BM_BLK;
    if(gen_pend[wy][wx]){
        BInfo b;bm_block(world_wbx+wx,world_wby+wy,&b);
        static const u8 tfl[6]={FL_WATER,FL_SAND,FL_GRASS,FL_GRASS,FL_SAND,FL_ROCK};
        int base=tfl[b.terrain],town=b.set!=255&&b.terrain!=BT_SEA;
        if(town)base=b.terrain==BT_DESERT||b.terrain==BT_BEACH?FL_SAND:FL_GRASS;
        BoreTrail trail;bm_trail_plan(world_wbx+wx,world_wby+wy,&b,&trail);
        for(int y=0;y<BM_BLK;y++)for(int x=0;x<BM_BLK;x++){
            int m=bore_surface(&b,x,y),fl=m==BS_ROAD?FL_ASPHALT:m==BS_WATER?FL_WATER:m==BS_PAVING?FL_PAVING:m==BS_PATIO?FL_ROCK:base;
            if(m==BS_LAND&&bore_trail_cell(&trail,x,y))fl=FL_SOIL;
            mat[y*BM_BLK+x]=(u8)fl;
        }
    }else for(int y=0;y<BM_BLK;y++)for(int x=0;x<BM_BLK;x++){
        int fl=floorMap[oy+y][ox+x]%NFLOORS;
        if(FL_IS_ROAD(fl))fl=FL_ASPHALT; // markings use the detailed texture
        mat[y*BM_BLK+x]=(u8)fl;
    }
    return ground_patch_build(mat,out,cap);
}
// While translating a short distance, retain only strong rejections.
// Borderline patches get the full test again as soon as the eye moves.
enum { GROUND_SHIFT=TILE*2, GROUND_WORDS=(GROUND_PATCH_CACHE+31)/32 };
static u32 ground_hidden[WB*WB][GROUND_WORDS];
// Keep exact sphere/cone membership for a still camera. Light, terrain
// vertices and ordering are still submitted anew on every draw.
static u32 ground_shown[WB*WB][GROUND_WORDS];
static unsigned ground_known;
enum { GROUND_MOVED, GROUND_RECORD, GROUND_STILL };
static int ground_view_begin(void){
    static MATRIX basis;
    static VECTOR eye,target,last;
    static int lens;
    static u32 gen;
    int stopped=cam.eye.vx==last.vx && cam.eye.vy==last.vy && cam.eye.vz==last.vz;
    last=cam.eye;
    int move=ABS(cam.eye.vx-eye.vx)+ABS(cam.eye.vy-eye.vy)+ABS(cam.eye.vz-eye.vz);
    if(lens==gfx_focal && gen==gh_gen && move<=GROUND_SHIFT){
        // Small fixed-point changes in the basis occur even on straight
        // walks. Bound the total change in each row against the anchor,
        // never the preceding frame. Exact masks still require a match.
        int delta=0;
        for(int i=0;i<3;i++){
            int row=0;
            for(int j=0;j<3;j++)row+=ABS(cam.view.m[i][j]-basis.m[i][j]);
            delta=MAX(delta,row);
        }
        if(!move && !delta && cam.at.vx==target.vx && cam.at.vy==target.vy && cam.at.vz==target.vz)
            return GROUND_STILL;
        if(!stopped && delta<=16)return GROUND_MOVED;
    }
    basis=cam.view;eye=cam.eye;target=cam.at;lens=gfx_focal;gen=gh_gen;
    memset(ground_hidden,0,sizeof ground_hidden);
    ground_known=0;
    return GROUND_RECORD;
}
// For an unchanged orientation, an L1 eye shift of two tiles changes
// each view coordinate by at most that distance (plus fixed-point rounding).
// A row delta of 16 adds at most 128 units (16*32768/4096).
// At our widest lens half/focal <= 0.8. Two shifts plus a guard cover
// both the lateral motion and the depth change at every plane.
static int ground_in_view(int x,int y,int z,int r,u32 *record,u32 bit){
    VECTOR d,v;
    setVector(&d,x-cam.eye.vx,y-cam.eye.vy,z-cam.eye.vz);
    ApplyMatrixLV(&cam.view,&d,&v);
    const int guard=GROUND_SHIFT+128+16;
    int pad=r+(r>>2);
    int excess=Z_NEAR-r-v.vz;
    if(excess<=0){
        // Same signed truncation as render_sphere_axis. GTE coordinates
        // and the six-tile radius fit the 32-bit cross products.
        int adjust=v.vz<0?gfx_focal-1:0;
        int dx=(ABS(v.vx)-pad)*gfx_focal-v.vz*CENTER_X-adjust;
        int dy=(ABS(v.vy)-pad)*gfx_focal-v.vz*CENTER_Y-adjust;
        if(dx<=0&&dy<=0)return 1;
        if(MAX(dx,dy)<=2*guard*gfx_focal)return 0;
    }else if(excess<=guard)return 0;
    // Do not reuse a rejection near the signed input limits of the GTE.
    if(record && ABS(d.vx)<32000 && ABS(d.vy)<32000 && ABS(d.vz)<32000)*record|=bit;
    return 0;
}
// Terrain patches share a palette. Both uploads above invalidate it, even
// if the weather changes while ambient lighting stays the same.
static const u32 *ground_colors(int L){
    extern int gfx_grade;
    static u32 colors[NFLOORS];
    int key=L+(!!gfx_grade<<8);  // clamped light is 40..200
    if(ground_tint_key==key)return colors;
    ground_tint_key=key;
    for(int fl=0;fl<NFLOORS;fl++){
        u16 c=fl_avg[fl];
        colors[fl]=gfx_grade_flat((u32)MIN(255,((C_R(c)<<3)*L)>>7)|((u32)MIN(255,((C_G(c)<<3)*L)>>7)<<8)|((u32)MIN(255,((C_B(c)<<3)*L)>>7)<<16));
    }
    return colors;
}
COLD static void ground_win(int hz){
    (void)hz;
    _Static_assert(BM_BLK==GROUND_PATCH_SIDE,"ground patch size matches city");
    if(terrain_cache_claim(&terrain_cache_owner,TERRAIN_CACHE_CITY)||
       ground_seen_stamp!=world_stamp||ground_seen_edit!=bm_edit_stamp){
        memset(ground_key,0,sizeof ground_key);
        ground_seen_stamp=world_stamp;ground_seen_edit=bm_edit_stamp;
    }
    far_local_begin(world_horizon);
    int view=ground_view_begin();
    u32 fallback[GROUND_PATCH_MAX];
    const u32 *colors=ground_colors(CLAMP(gfx_light(0,-ONE,0),40,200));
    for(int wy=0;wy<WB;wy++)for(int wx=0;wx<WB;wx++){
        int ox=wx*BM_BLK,oy=wy*BM_BLK;
        if(!far_ground_visible(ox*TILE,-oy*TILE,(ox+BM_BLK)*TILE,-(oy+BM_BLK)*TILE))continue;
        int bx=world_wbx+wx,by=world_wby+wy,key=ground_cache_key(bx,by);
        int slot=ground_cache_slot(bx,by),sx=slot&3,sy=slot>>2;
        const u32 *patch=ground_cache[sy][sx];int n=ground_count[sy][sx];
        if(ground_key[slot]!=key){
            memset(ground_hidden[slot],0,sizeof ground_hidden[slot]);
            ground_known&=~(1u<<slot);
            /* Build a complete list once. Previously a dense block was
             * rasterized twice in its first frame after a map edit. */
            n=ground_rebuild(wx,wy,fallback,GROUND_PATCH_MAX);
            if(n<=GROUND_PATCH_CACHE){memcpy(ground_cache[sy][sx],fallback,(unsigned)n*sizeof(u32));ground_count[sy][sx]=(u8)n;}
            else {ground_count[sy][sx]=255;patch=fallback;}
            ground_key[slot]=key;
        }else if(n==255){n=ground_rebuild(wx,wy,fallback,GROUND_PATCH_MAX);patch=fallback;}
        // Dense edited lots still use the full temporary list, uncached.
        int cacheable=patch!=fallback;
        int reuse=cacheable && view==GROUND_STILL && (ground_known&(1u<<slot));
        int record=cacheable && !reuse && view!=GROUND_MOVED;
        if(record){
            memset(ground_shown[slot],0,sizeof ground_shown[slot]);
            ground_known|=1u<<slot;
        }
        for(int i=0;i<n;i++){
            int word=i>>5;
            u32 bit=1u<<(i&31);
            if(reuse){
                u32 visible=ground_shown[slot][word]>>(i&31);
                if(!visible){i|=31;continue;}
                if(!(visible&1))continue;
            }else if(cacheable && (ground_hidden[slot][word]&bit)){
                if((ground_hidden[slot][word]|(bit-1))==~0u)i|=31;
                continue;
            }
            u32 p=patch[i];int x=ox+ground_patch_x(p),y=oy+ground_patch_y(p);
            int X=x+ground_patch_w(p),Y=y+ground_patch_h(p),fl=ground_patch_mat(p);
            // Record strong sphere rejections even outside the cone. A
            // translated view can then skip decoding those patches too.
            if(!reuse && !record && !far_ground_visible(x*TILE,-y*TILE,X*TILE,-Y*TILE))continue;
            int hh[4];ground_heights(x,y,X,Y,hh);
            if(!reuse){
                int low=MIN(MIN(hh[0],hh[1]),MIN(hh[2],hh[3]));
                int high=MAX(MAX(hh[0],hh[1]),MAX(hh[2],hh[3]));
                int rad=ground_patch_radius((X-x)*TILE,(Y-y)*TILE)+(high-low+1)/2+64;
                if(!ground_in_view((x+X)*TILE/2,-(low+high)/2,-(y+Y)*TILE/2,rad,
                                   record?&ground_hidden[slot][word]:NULL,bit))continue;
                if(record){
                    if(!far_ground_visible(x*TILE,-y*TILE,X*TILE,-Y*TILE))continue;
                    ground_shown[slot][word]|=bit;
                }
            }
            far_ground_patch(x*TILE,-y*TILE,X*TILE,-Y*TILE,colors[fl],hh);
        }
    }
    gfx_set_identity();
}
// Reuse the same spatial visibility rules, but visit only actual props.
// Nearby interactive objects get first claim on the remaining packets.
int world_tree_drawn(int x,int y){
    return (unsigned)x<CITY_TILES&&(unsigned)y<CITY_TILES&&
        ((oi_bits[y*OI_ROW+(x>>3)]>>(x&7))&1);
}
int world_tree_visible(int x,int y){
    if((unsigned)x>=CITY_TILES||(unsigned)y>=CITY_TILES)return 0;
    int b=bld[y][x];
    return !b||(b_see[b] && b_see[b]!=STREET_CUT)||world_roof_show;
}
// Cache ground-level candidates only. Interior exposure, distance, the
// camera and the packet budget are applied anew, in the original order.
static inline int prop_cell(char c){
    return c!='.'&&c!=' '&&c!='D'&&!is_wall(c);
}
static const u32 *city_prop_row(int y){
    enum { WORDS=(CITY_TILES+31)/32 };
    _Static_assert(CITY_TILES%32,"spare bit in final word marks a valid row");
    static u32 rows[CITY_TILES][WORDS];
    static int stamp;
    if(stamp!=world_stamp){
        memset(rows,0,sizeof rows);
        stamp=world_stamp;
    }
    u32 *row=rows[y];
    if(!(row[WORDS-1]>>31)){
        for(int x=0;x<CITY_TILES;x++)if(prop_cell(lifeMap[y][x]))row[x>>5]|=1u<<(x&31);
        row[WORDS-1]|=1u<<31;
    }
    return row;
}
// The centre of a foreground tree must be between the eye and focus.
// Test its actual scaled height so an overhead view still has a canopy.
static int tree_blocks_view(int x,int y,int lift,int height){
    int ex=cam.eye.vx,ey=cam.eye.vy,ez=cam.eye.vz;
    int dx=cam.at.vx-ex,dz=cam.at.vz-ez;
    int cx=x*TILE+TILE/2,cz=-y*TILE-TILE/2;
    if((cx-cam.at.vx)*dx+(cz-cam.at.vz)*dz>=0)return 0;
    int a=0,b=4096;
    return slab1(ex,dx,cx-TILE/2,cx+TILE/2,&a,&b)&&
           slab1(ez,dz,cz-TILE/2,cz+TILE/2,&a,&b)&&
           slab1(ey,cam.at.vy-ey,-lift-height,-lift,&a,&b);
}
static void city_props(int fx,int fy,int t,int band,int l){
    extern int world_item_r;
    int ir=MAX(world_item_r,world_detail_r),x0=MAX(0,MIN(ex0,fx-ir)),x1=MIN(CITY_TILES-1,MAX(ex1,fx+ir));
    int y0=MAX(0,MIN(ey0,fy-ir)),y1=MIN(CITY_TILES-1,MAX(ey1,fy+ir));
    if(l){x0=MAX(x0,lvl_bb[l][0]);x1=MIN(x1,lvl_bb[l][2]);y0=MAX(y0,lvl_bb[l][1]);y1=MIN(y1,lvl_bb[l][3]);}
    if(!band){x0=MAX(x0,fx-5);x1=MIN(x1,fx+5);y0=MAX(y0,fy-5);y1=MIN(y1,fy+5);}
    TileView tv;tile_view_init(&tv,TILE/2,-WALL_FULL/2,-TILE/2);
    int ex=cam.eye.vx/TILE,ey=-cam.eye.vz/TILE;
    for(int y=y0;y<=y1;y++){
      const u32 *row=l?NULL:city_prop_row(y);
      int skip=band&&ABS(y-fy)<=5;
      for(int x=x0;x<=x1;x++){
        if(row){
            u32 bits=row[x>>5]>>(x&31);
            if(!bits){x|=31;continue;}
            x+=prop_offset(bits);
            if(x>x1)break;
        }
        if(skip&&x>=fx-5&&x<=fx+5){x=fx+5;continue;}
        char c=dm[y][x];
        if(!row&&!prop_cell(c))continue;
        int b=bld[y][x],inside=x>=rx0&&x<=rx1&&y>=ry0&&y<=ry1;
        if(b&&(!b_see[b]||b_see[b]==STREET_CUT)&&!world_roof_show)continue;
        if(!inside&&!(b&&b_see[b])&&(l||b||c=='r'||ABS(x-fx)>ir||ABS(y-fy)>ir))continue;
        int vx,vy,vz;tile_view(&tv,x,y,&vx,&vy,&vz);
        if(vz<-TILE||ABS(vx)>(vz*3)/4+TILE*2||ABS(vy)>(vz*5)/8+TILE*3+1500)continue;
        int room=gfx_room(),tree=!l&&(c=='3'||c=='6'||c=='g'||c=='u');
        int test_tree=tree&&cut_all&&!world_fp&&!world_roof_show&&ABS(vx)<TILE;
        int lift=test_tree?item_lift(x,y,0):0;
        if(test_tree&&tree_blocks_view(x,y,lift,items_height(c))){
            // Claim the tile so the far pass cannot put a card over the player.
            oi_bits[y*OI_ROW+(x>>3)]|=(u8)(1u<<(x&7));
            continue;
        }
        // A tree card is preferable to a truncated trunk when the
        // full model cannot fit. Only one pass may own this tree.
#ifndef BORE_DC
        // Preserve tree silhouettes while replacing expensive distant
        // multi-box trees with a single anchored textured quad.
        if(tree&&band&&MAX(ABS(x-ex),ABS(y-ey))>7)continue;
#endif
        if(room<512||(tree&&room<2048)){dbg_prop_omitted++;continue;}
        if(!test_tree)lift=item_lift(x,y,l);
        if(c!='r'&&!items_prop_visible(c,x,y,lift))continue;
        lift_to(lift);
        if(c=='r'){rug_tile(x,y);continue;}
        int rot=items_rotates(c)?world_item_facing(x,y):0,along=items_along(c)?world_along(x,y,c):0;
        int lite=items_draw_budgeted(c,x,y,rot,along,t,room);
        if(tree&&lite!=2)oi_bits[y*OI_ROW+(x>>3)]|=(u8)(1u<<(x&7));
        dbg_prop_lite+=lite==1;dbg_prop_omitted+=lite==2;
      }
    }
    lift_to(0);
}
int world_reserve = RESERVE_PEOPLE + RESERVE_UI;   // (what world_draw keeps back from the room: a screen with few people and little interface lowers it)
void world_draw(int fx, int fy, int t, int cutaway) {
    gh_cache_clear(fx, fy);
    gh_live = world_zone == ZONE_CITY && world_wbx >= 0 && gh_cok && gh_cwx == world_wbx && gh_cwy == world_wby;
    gfx_lift_fn = world_gh;
    gfx_set_identity(); world_dbg_walls = 0;
    gfx_set_reserve(world_reserve);   // the world may not use up the room the people need
    frame_t = t; nc_tick++;
    if (ao_dirty) { int h = gfx_hb(); ao_update(); h = gfx_hb() - h; if (h > dbg_ao_hb) dbg_ao_hb = h; }
    if (roof_dirty) { int h = gfx_hb(); roof_rebuild(); h = gfx_hb() - h; if (h > dbg_roof_hb) dbg_roof_hb = h; }
    else while(rq_n){
        // Never submit a wall-only frame from an already generated block.
        // Ordinary streaming adds one item; a deliberate edit may add more.
        int next=stream_pick_roof(&rq_dirty[0][0],WB,BM_BLK,fx,fy,cam.eye.vx/TILE,-cam.eye.vz/TILE);
        if(next<0){rq_n=0;break;}
        roof_pending(next);
    }
    const int R = world_detail_r;
    nat_on = world_zone == ZONE_ISLAND && world_nature;
    { const int G = MIN(R, 8); ngx0 = fx - G; ngx1 = fx + G; ngy0 = fy - G; ngy1 = fy + G; }   // (the island's ground in full this far round you)
    int edge=world_zone==ZONE_CITY&&world_wbx>=0?CITY_TILES:MW;
    fx=CLAMP(fx,0,edge-1);fy=CLAMP(fy,0,edge-1);
    rx0=MAX(0,fx-R)&~1;rx1=MIN(edge-1,fx+R);ry0=MAX(0,fy-R)&~1;ry1=MIN(edge-1,fy+R);
    if(!nat_on){ngx0=rx0;ngx1=rx1;ngy0=ry0;ngy1=ry1;}
    ex0=rx0;ex1=rx1;ey0=ry0;ey1=ry1;
    int focus = (fx >= 0 && fy >= 0 && fx < MW && fy < MH) ? bld[fy][fx] : 0;
    see_through(focus,fx,fy,cutaway);
    int etx_ = cam.eye.vx / TILE, ety_ = -cam.eye.vz / TILE, eh_ = -cam.eye.vy / TILE; if (eh_ < 0) eh_ = -eh_;
    for (int b = 1; b <= nbld; b++) {               // buildings the range cuts through are drawn whole
        if(b_x0[b]==255){b_str[b]=b_lod[b]=0;continue;}
        int inside=b_x0[b]>=rx0&&b_x1[b]<=rx1&&b_y0[b]>=ry0&&b_y1[b]<=ry1;
        int touch=b_x1[b]>=rx0&&b_x0[b]<=rx1&&b_y1[b]>=ry0&&b_y0[b]<=ry1;
        if(world_zone==ZONE_CITY&&world_wbx>=0){
            int sg=render_box_gap(fx,fy,b_x0[b],b_y0[b],b_x1[b],b_y1[b]);
            int eg=render_box_gap(etx_,ety_,b_x0[b],b_y0[b],b_x1[b],b_y1[b]);
            int proxy_ok=b_rect_get(b)||b_shape[b];
#ifdef BORE_DC
            int radius=world_item_r;
#else
            int radius=MIN(world_item_r,7);
#endif
            b_str[b]=(u8)render_house_detail(b_str[b],sg,eg,radius,b_see[b]||world_roof_show,proxy_ok);
            if(!proxy_ok&&!touch&&!b_see[b]&&!world_roof_show){
                int cx=(b_x0[b]+b_x1[b]+1)*TILE/2,cz=-(b_y0[b]+b_y1[b]+1)*TILE/2;
                int hh=(b_top[b]+1)*WALL_FULL,rad=(MAX(b_x1[b]-b_x0[b],b_y1[b]-b_y0[b])+1)*TILE+hh+1800;
                if(!gfx_visible(cx,-hh/2-gh_c(b_x0[b],b_y0[b]),cz,rad))b_str[b]=0;
            }
        }else b_str[b]=(u8)(!inside&&(touch||b_see[b]||render_eye_close(etx_,ety_,b_x0[b],b_y0[b],b_x1[b],b_y1[b])));
        if (bm_gen >= 7 && world_zone == ZONE_CITY && world_wbx >= 0 && !world_view_lvl && b_top[b] >= 1 && b_top[b] <= 3 && b_str[b] && !b_see[b] && b_rect_get(b) && (b_x1[b] - b_x0[b] + 1) * (b_y1[b] - b_y0[b] + 1) <= 200) {
            int dx_ = MAX(MAX(b_x0[b] - fx, fx - b_x1[b]), 0), dy_ = MAX(MAX(b_y0[b] - fy, fy - b_y1[b]), 0);   // nearest wall to Sim, tiles
            int ex_ = MAX(MAX(b_x0[b] - etx_, etx_ - b_x1[b]), 0), ey_ = MAX(MAX(b_y0[b] - ety_, ety_ - b_y1[b]), 0); // nearest wall to eye
            b_lod[b] = (u8)house_lod_upper(b_lod[b], dx_ * dx_ + dy_ * dy_, ex_ * ex_ + ey_ * ey_ + eh_ * eh_);
        } else b_lod[b] = 0;
        if (b_str[b]) { ex0 = MIN(ex0, b_x0[b]); ex1 = MAX(ex1, b_x1[b]); ey0 = MIN(ey0, b_y0[b]); ey1 = MAX(ey1, b_y1[b]); }
    }
    ex0 &= ~1; ey0 &= ~1;
    int keep_lvl = world_lvl; world_lvl = 0;
    cut_all=cutaway;
    defer_city_props=world_zone==ZONE_CITY&&world_wbx>=0;
    dbg_prop_lite=dbg_prop_omitted=0;
    // Establish the entire local ground before detail can exhaust packets.
    // Its OT slot stays behind floors/walls, irrespective of emission order.
    int use_far=world_zone==ZONE_CITY&&far_begin(world_horizon);
    if(world_zone==ZONE_CITY&&world_wbx>=0){
        ground_win(use_far);
        if(gen_npend){far_draw_pending(world_horizon);gfx_set_identity();}
    }
    flc_frame(); flc_on = 1;   // (after the shading and the heights are brought up to date above)
    { int h0 = gfx_hb(); draw_layer(fx, fy, t, cutaway && world_view_lvl == 0, 0, 0, focus); world_hb_l0 = gfx_hb() - h0; }
    flc_on = 0;
    int h1_ = gfx_hb(); int pw0_ = gfx_prof[1], pn0_ = gfx_profn[1], pf0_ = gfx_prof[0];
    {   // the storeys above: the drawing reads each storey's own arrays, with the camera dropped by its height. Up to the storey
        // you are on, everything; above it, other buildings' outside walls (the one you are in stays open to the sky)
        int keep_ao = dbg_noao; dbg_noao = 1;
        for (int l = 1; l <= NUP; l++) {
            Level *Lv = lv_get(l - 1);
            if (!lvl_used[l] || !Lv) continue;
            dm = Lv->map; dfl = Lv->fl; dwp = Lv->wp; world_lvl = l;
            world_cam_push(l);
            draw_layer(fx, fy, t, cutaway && l == world_view_lvl, l, l > world_view_lvl, focus);
            world_cam_pop();
        }
        dm = lifeMap; dfl = floorMap; dwp = wallMap; world_lvl = 0;
        dbg_noao = keep_ao;
        gfx_set_identity();
        for (int b = 1; b <= nbld; b++) if (b_x0[b] != 255 && b_lod[b]) lod_up(b);   // (the far houses' upper storeys, as boxes)
        lift_to(0);
    }
    world_hb_up = gfx_hb() - h1_; world_up_walls = gfx_prof[1] - pw0_; world_up_wprims = gfx_profn[1] - pn0_; world_up_fl = gfx_prof[0] - pf0_;
    { PROF_BEGIN(); int h0 = gfx_hb(); roofs_draw(fx, fy); world_hb_roofs = gfx_hb() - h0; PROF_END(3); }
    if (nat_on || world_zone == ZONE_HOME || world_zone == ZONE_TOWN) { PROF_BEGIN(); nat_far(fx, fy); PROF_END(7); }   // (the ground past the range, out to the map's edge and on)
    {   // the skyline: everything past the range, as boxes (windows on the nearer ones); in SAN BOREAS, on out to the horizon
        PROF_BEGIN(); int sky_h0 = gfx_hb(); gfx_set_identity();
        int local_far=world_zone==ZONE_CITY&&world_wbx>=0;
        if(local_far)far_local_begin(world_horizon);
        int far2 = world_far_range * world_far_range;
        for (int b = 1; b <= nbld; b++) {
            if (b_x0[b] == 255) continue;
            if(b_str[b])continue;
            if(local_far){if(!b_rect_get(b)&&!b_shape[b])continue;}
            else if(b_x1[b]>=rx0&&b_x0[b]<=rx1&&b_y1[b]>=ry0&&b_y0[b]<=ry1)continue;
            int dx=(b_x0[b]+b_x1[b])/2-fx,dy=(b_y0[b]+b_y1[b])/2-fy,d2=dx*dx+dy*dy;
            if(!local_far&&d2>far2)continue;
            { int hh = (b_top[b] + 1) * WALL_FULL, cx = (b_x0[b] + b_x1[b] + 1) * TILE / 2, cz = -(b_y0[b] + b_y1[b] + 1) * TILE / 2;   // (out of the view altogether: not even transformed)
              int rr = (MAX(b_x1[b] - b_x0[b], b_y1[b] - b_y0[b]) + 1) * TILE * 3 / 4 + hh / 2;
              int lift=local_far?gh_c(b_x0[b],b_y0[b]):0;
              if(!gfx_visible(cx,-hh/2-lift,cz,rr+TILE))continue; }
            if (local_far) { const u8 *rc = roofCol[b_col[b] % NROOF_COL];
                far_box_world_shape(b_x0[b]*TILE,-b_y0[b]*TILE,(b_x1[b]+1)*TILE,-(b_y1[b]+1)*TILE,b_top[b]+1,
                    b_wall[b]?b_wall[b]:RGB(24,22,19),b_sty[b]==2?0:b_sty[b]==0?1:(b_pit[b]&16)?3:2,
                    1+((b_pit[b]&15)>=2),RGB(rc[0]>>3,rc[1]>>3,rc[2]>>3),b_shape[b]); }
            else far_box(b, d2 < 22 * 22);
        }
        world_hb_sky1 = gfx_hb() - sky_h0;
        gfx_set_identity();
        if(defer_city_props){
            // Reuse the existing scratchpad bitset for this frame's exact
            // tree ownership; the legacy non-city path is not active.
            memset((void*)oi_bits,0,OI_ROW*MH);
            // Retain a portion of the unused packet arena for horizon land.
            int hold=use_far?MIN(3072,MAX(0,gfx_room()/4)):0;
            gfx_set_reserve(world_reserve+hold);
            for(int band=0;band<2;band++){
                city_props(fx,fy,t,band,0);
                for(int l=1;l<=world_view_lvl&&l<=NUP;l++){
                    Level *Lv=lv_get(l-1);if(!Lv||!lvl_used[l])continue;
                    dm=Lv->map;dfl=Lv->fl;dwp=Lv->wp;world_lvl=l;
                    world_cam_push(l);city_props(fx,fy,t,band,l);world_cam_pop();
                }
                dm=lifeMap;dfl=floorMap;dwp=wallMap;world_lvl=0;
            }
            gfx_set_reserve(world_reserve);
        }
        if(defer_city_props)far_draw_local_trees(world_horizon,fx,fy,world_item_r);
        if(use_far)far_draw(rx0,ry0,rx1,ry1);
        gfx_set_identity();
        PROF_END(3);
    }
    world_lvl=keep_lvl;gh_live=0;defer_city_props=0;
    gfx_set_reserve(0);
    { extern int gfx_world_peak, gfx_bytes_used(void); int u = gfx_bytes_used(); if (u > gfx_world_peak) gfx_world_peak = u; }
}

// ---- the memory card (save.c): the home lot's tiles, the family's own lot, the blocks built on, and where the window is ----
static void sv_level(const char (*map)[MW + 1], const u8 (*fl)[MW], const u8 (*wp)[MW]) { sv_rle(map, MH * (MW + 1)); sv_rle(fl, MH * MW); sv_rle(wp, MH * MW); }
static void ld_level(char (*map)[MW + 1], u8 (*fl)[MW], u8 (*wp)[MW]) { ld_rle(map, MH * (MW + 1)); ld_rle(fl, MH * MW); ld_rle(wp, MH * MW); }
COLD static void sv_zone(int z) {   // a zone's tiles and storeys, live or kept aside
    if (world_zone == z) sv_level(lifeMap, floorMap, wallMap);
    else if (zp_slot[z] >= 0) { const Level *L = &lvpool[zp_slot[z]]; sv_level(L->map, L->fl, L->wp); }
    else sv_n(zpack + zp_off[z], zp_len[z]);   // (kept packed the way the save packs it)
    int mask = 0; for (int k = 0; k < NUP; k++) if (lvown[z][k]) mask |= 1 << k;
    sv_u8(mask);
    for (int k = 0; k < NUP; k++) if (mask & (1 << k)) { const Level *L = &lvpool[lvown[z][k] - 1]; sv_level(L->map, L->fl, L->wp); }
}
static void ld_zone_live(void) {   // ... into the live zone
    ld_level(lifeMap, floorMap, wallMap);
    levels_clear(UP);
    int mask = ld_u8();
    for (int k = 0; k < NUP; k++) if (mask & (1 << k)) { Level *L = lv_need(k); if (!L) { ld_fail(); break; } ld_level(L->map, L->fl, L->wp); }
    ao_dirty = 1; roof_dirty = 1; world_stamp++;
}
__attribute__((optimize("Os"))) void world_save(int with_home) {   // with_home: THE MAN BASE is the family's home (its tiles are kept)
    window_keep();
    sv_u8(world_zone); sv_u16(world_wbx); sv_u16(world_wby);
    sv_u8(with_home);
    if (with_home) sv_zone(ZONE_HOME);
    for (int z = ZONE_ISLAND; z <= ZONE_TOWN; z++) { int made = world_zone == z || zp_made[z]; sv_u8(made); if (made) sv_zone(z); }   // (the island's camp, the town: as you left them)
    sv_u8(own.used);
    if (own.used) {
        sv_u16(own.bx); sv_u16(own.by); sv_u8(own.fresh); sv_u8(own.lv); sv_u8(own.home);
        sv_u8(own.hx0); sv_u8(own.hy0); sv_u8(own.hx1); sv_u8(own.hy1); sv_u8(own.hdx); sv_u8(own.hdy);
        sv_n(&own_occ, sizeof own_occ);
    }
    sv_u8(npb); sv_n(pb, npb * (int)sizeof(PropBlk)); sv_u16(pb_used); sv_n(pb_end() - pb_used, pb_used);   // (version 42: the blocks they own, the home and the properties, and the tiles kept for them)
    int e0 = MAX(0, nedit - 48);   // (the 48 blocks built on last, at most: an 8 MB machine keeps more in play than a card should hold)
    sv_u16(nedit - e0); sv_u16(e0 ? 0 : edit_next);
    for (int i = e0; i < nedit; i++) { sv_u16(edits[i].bx); sv_u16(edits[i].by); sv_rle(edits[i].map, sizeof edits[i].map); sv_rle(edits[i].fl, sizeof edits[i].fl); sv_rle(edits[i].wp, sizeof edits[i].wp); }
}
__attribute__((optimize("Os"))) void world_load(void) {   // (after world_new_seed and world_reset_all: THE MAN BASE is the live zone)
    world_zone_saved = ld_u8(); int wbx = (s16)ld_u16(), wby = (s16)ld_u16();
    world_wbx_saved = wbx; world_wby_saved = wby;
    if (ld_u8()) ld_zone_live();
    for (int z = ZONE_ISLAND; z <= ZONE_TOWN; z++) if (ld_u8()) { world_switch(z); ld_zone_live(); world_switch(ZONE_HOME); }   // (made by its generator first: its homes, the dock, the fire; then the tiles as they were)
    npb = 0; pb_used = 0;
    own.used = ld_u8();
    if (own.used) {
        own.bx = (u16)ld_u16(); own.by = (u16)ld_u16(); own.fresh = (u8)ld_u8(); own.lv = (u8)ld_u8(); own.home = (u8)ld_u8();
        own.hx0 = (u8)ld_u8(); own.hy0 = (u8)ld_u8(); own.hx1 = (u8)ld_u8(); own.hy1 = (u8)ld_u8(); own.hdx = (u8)ld_u8(); own.hdy = (u8)ld_u8();
        ld_n(&own_occ, sizeof own_occ);
        if (save_ver < 20) {   // (before the wide streets a block was 16 tiles: its kept tiles cannot be laid over the new map, so they are read and let go)
            if (!own.fresh) { ld_rle_skip(NLEVELS * 256); ld_rle_skip(NLEVELS * 256); ld_rle_skip(NLEVELS * 256); }
            own.used = 0;
        } else
        if (save_ver < 42) {   // (before version 42 the home's tiles came here, as they were: packed into the store now, the way the save keeps them)
            int i = pb_add(own.bx, own.by), N = NLEVELS * BM_BLK * BM_BLK; u8 *t = (u8 *)atlas_scratch();
            if (!own.fresh) { ld_rle(t, N); ld_rle(t + N, N); ld_rle(t + 2 * N, N); pb[i].lv = own.lv; pb_src = t; pb_keep(i, -1, -1); }
        }
    }
    if (save_ver >= 42) { int m = ld_u8(); if (m > NPB) { ld_fail(); m = 0; }
        ld_n(pb, m * (int)sizeof(PropBlk)); npb = m;
        int k = ld_u16(); u8 *lo = pbx ? pbx : zpack + zp_used();
        if (pb_end() - k >= lo) { ld_n(pb_end() - k, k); pb_used = k; }
        else { while (k--) ld_u8(); for (int i = 0; i < npb; i++) pb[i].kept = 0, pb[i].len = 0; } }   // (no room for their tiles: the generator's blocks)
    int n = ld_u16(); edit_next = ld_u16(); nedit = 0;
    for (int i = 0; i < n; i++) {
        EditBlk t; int keep = i < nedit_max; EditBlk *e = keep ? &edits[i] : &t;   // (t: a block too many for this machine's list is read and dropped)
        if (save_ver < 20) { ld_u16(); ld_u16(); ld_rle_skip(256); ld_rle_skip(256); ld_rle_skip(256); continue; }
        e->bx = (u16)ld_u16(); e->by = (u16)ld_u16(); ld_rle(e->map, sizeof e->map); ld_rle(e->fl, sizeof e->fl); ld_rle(e->wp, sizeof e->wp);
        if (keep) nedit++;
    }
    if (edit_next >= nedit_max) edit_next = 0;
}
void world_place(void) {   // where the save was: the zone, and the window of SAN BOREAS round the family
    int z = world_zone_saved;
    if (z == ZONE_HOME) return;
    world_switch(z);
    if (z == ZONE_CITY) world_open_at(world_wbx_saved + WB / 2, world_wby_saved + WB / 2);
}
u32 world_seed(void) { return wsalt; }
