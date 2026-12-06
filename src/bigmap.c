// bigmap: see bigmap.h
#include "bigmap.h"
#include "lot_footprints.h"
#include "road_index.h"
#include "settlement_index.h"
#ifdef BORE_VERIFY_ROAD_INDEX
#include <assert.h>
#endif
int bm_packed, bm_gen = 3; char bm_cap_name[18];
int bm_land = BL_MAINLAND, bm_sea = 2, bm_clim = 2, bm_hills = 2, bm_ncity = 2, bm_ntown = 6, bm_nvil = 12, bm_capsz = 2;
void bm_dials_default(void) { bm_land = BL_MAINLAND; bm_sea = 2; bm_clim = 2; bm_hills = 2; bm_ncity = 2; bm_ntown = 6; bm_nvil = 12; bm_capsz = 2; }
static int packed(void) { return bm_packed || bm_gen < 3; }   // (PACKED towns: the option, or a world from before it)

static u32 wseed = 0x5A1B0E2Au;
// ---- the neighbourhood editor's changes: blocks whose ground, roads, territory or building the player set (a small hash table) ----
#define OV_SLOTS 768
typedef struct { u32 a; u16 b; } __attribute__((packed, aligned(2))) OvE;   // a: block (20 bits), what (5), ground (3), road (2), occupied (bit 31); b: building (6), territory (6, 63 = none), height change (4, signed)
static OvE ov[OV_SLOTS];
static int ov_n, ov_live;
#define OV_USED(e) ((e)->a & 0x80000000u)
#define OV_KEY(e) ((e)->a & 0xFFFFFu)
#define OV_F(e) (((e)->a >> 20) & 31u)
#define OV_T(e) (((e)->a >> 25) & 7u)
#define OV_R(e) (((e)->a >> 28) & 3u)
#define OV_D(e) ((int)(((e)->b >> 12) & 15u) - ((((e)->b >> 12) & 8u) ? 16 : 0))
#define OV_L(e) ((e)->b & 63u)
#define OV_S(e) (((e)->b >> 6) & 63u)
void bm_hill_reset(void);
void bm_ovr_clear(void) { memset(ov, 0, sizeof ov); ov_n = 0; bm_hill_reset(); }
static unsigned ov_home(u32 k) { return ((k * 2654435761u) >> 12) % OV_SLOTS; }
static int ov_find(int bx, int by, int make) {
    if (bx < 0 || by < 0 || bx >= BM_N || by >= BM_N) return -1;
    u32 k = (u32)(by << 10 | bx), i = ov_home(k);
    for (int n = 0; n < OV_SLOTS; n++, i = (i + 1) % OV_SLOTS) {
        if (!OV_USED(&ov[i])) { if (!make || ov_n >= OV_SLOTS * 7 / 10) return -1; ov[i].a = k | 0x80000000u; ov[i].b = 63 << 6; ov_n++; return (int)i; }
        if (OV_KEY(&ov[i]) == k) return (int)i;
    }
    return -1;
}
/* Backward-shift deletion keeps every linear-probe chain reachable. */
static void ov_drop(unsigned hole) {
    for (unsigned j = (hole + 1) % OV_SLOTS; OV_USED(&ov[j]); j = (j + 1) % OV_SLOTS) {
        unsigned home = ov_home(OV_KEY(&ov[j]));
        if ((hole + OV_SLOTS - home) % OV_SLOTS < (j + OV_SLOTS - home) % OV_SLOTS) {
            ov[hole] = ov[j]; hole = j;
        }
    }
    ov[hole].a = 0; ov[hole].b = 0; ov_n--;
}
int bm_ovr_set(int bx, int by, int what, int val) {   // what: BO_ (BO_NONE: undo every change). 0: the table is full
    bm_hill_reset();
    if (bx < 0 || by < 0 || bx >= BM_N || by >= BM_N) return 0;
    int i = ov_find(bx, by, what != BO_NONE); if (i < 0) return what == BO_NONE;
    OvE *e = &ov[i];
    if (what == BO_NONE) { ov_drop((unsigned)i); return 1; }
    e->a |= (u32)what << 20;
    if (what == BO_GROUND) e->a = (e->a & ~(7u << 25)) | ((u32)(val & 7) << 25);
    else if (what == BO_ELEV) e->b = (u16)((e->b & ~(15u << 12)) | ((u32)(val & 15) << 12));
    else if (what == BO_ROAD) e->a = (e->a & ~(3u << 28)) | ((u32)(val & 3) << 28);
    else if (what == BO_LOT) e->b = (u16)((e->b & ~63u) | (u32)(val & 63));
    else e->b = (u16)((e->b & ~(63u << 6)) | ((u32)(val == 255 ? 63 : val & 63) << 6));
    return 1;
}
void bm_ovr_unset(int bx, int by, int what) { bm_hill_reset(); int i = ov_find(bx, by, 0); if (i >= 0) { ov[i].a &= ~((u32)what << 20); if (!OV_F(&ov[i])) ov_drop((unsigned)i); } }   // take one kind of change back off a block
int bm_ovr_delta(int bx, int by) { if(bx<0||by<0||bx>=BM_N||by>=BM_N)return 0;int i = ov_find(bx, by, 0); return i >= 0 && (OV_F(&ov[i]) & BO_ELEV) ? OV_D(&ov[i]) : 0; }
/* Soft brush: reserve every required slot before changing anything. Keep
 * the existing compact saved elevation values and invalidate caches once. */
int bm_ovr_sculpt(int bx,int by,int radius,int direction){
    if(bx<0||by<0||bx>=BM_N||by>=BM_N||radius<0||radius>2||(direction!=1&&direction!=-1))return 0;
    int xs[25],ys[25],vals[25],n=0,need=0,release=0;
    for(int dy=-radius;dy<=radius;dy++)for(int dx=-radius;dx<=radius;dx++){
        int x=bx+dx,y=by+dy,amount=bore_land_brush_delta(dx,dy,radius);
        if(!amount||x<0||y<0||x>=BM_N||y>=BM_N)continue;
        int i=ov_find(x,y,0),old=i>=0&&(OV_F(&ov[i])&BO_ELEV)?OV_D(&ov[i]):0;
        int next=CLAMP(old+direction*amount,-8,7);
        if(next==old)continue;
        xs[n]=x;ys[n]=y;vals[n++]=next;
        if(i<0)need++;else if(!next&&!(OV_F(&ov[i])&~(BO_GROUND|BO_ELEV)))release++;
    }
    if(ov_n+need-release>OV_SLOTS*7/10)return 0;
    /* Free reverted edits first, so a full table can still accept an
     * atomic stroke that returns enough cells to natural terrain. */
    for(int k=0;k<n;k++)if(!vals[k]){
        int i=ov_find(xs[k],ys[k],0);if(i<0)continue;
        ov[i].a&=~((u32)(BO_GROUND|BO_ELEV)<<20);
        if(!OV_F(&ov[i]))ov_drop((unsigned)i);
    }
    for(int k=0;k<n;k++)if(vals[k]){
        int i=ov_find(xs[k],ys[k],1);if(i<0)return 0;
        OvE *e=&ov[i];
        e->a=(e->a&~((u32)BO_GROUND<<20))|((u32)BO_ELEV<<20);
        e->b=(u16)((e->b&~(15u<<12))|((u32)(vals[k]&15)<<12));
    }
    if(n)bm_hill_reset();
    return 1;
}
int bm_ovr_n(void) { return ov_n; }
int bm_ovr_next(int *it, int *bx, int *by, int *f, u8 *v) {   // walk the changes: 1 while there is one
    for (; *it < OV_SLOTS; (*it)++) { const OvE *e = &ov[*it]; if (!OV_USED(e) || !OV_F(e)) continue;
        *bx = (int)(OV_KEY(e) & 1023); *by = (int)(OV_KEY(e) >> 10); *f = (int)OV_F(e); v[0] = (u8)OV_T(e); v[1] = (u8)OV_L(e); v[2] = (u8)OV_R(e); v[3] = (u8)(OV_S(e) == 63 ? 255 : OV_S(e)); v[4] = (u8)(OV_D(e) & 15); (*it)++; return 1; }
    return 0;
}
#define NSET_MAX 62
static Settle sets[NSET_MAX]; static int nset;
static u8 settle_order[NSET_MAX];
static int settle_index_n,settle_max_r;
// ---- the hills you walk on: the height of a block's middle in world units, from the same land as the 3D model (0 at the sea, the beach and in and round towns, which are built level) ----
typedef struct { s16 x, y, h; u8 town; } HillC;
#define HC_N 128
static HillC hcache[HC_N];
static int land_patch_x=-99999,land_patch_y;
static BoreLandPatch land_patch_cache;
static int hg_cx = -99999;   // (the block-height table's middle: see bm_hill_center)
void world_gh_reset(void);
int bm_edit_stamp;   // (counts every change to the big map: a new world, the neighborhood editor; the far view's road table is rebuilt when it moves)
void bm_hill_reset(void) { memset(hcache, 0x7F, sizeof hcache); hg_cx = -99999; land_patch_x=-99999; world_gh_reset(); bm_edit_stamp++; }   // (world.c keeps the heights it worked out from these: they go too)
static int elev(int bx,int by);
static int hill_raw(int bx,int by){
    if(bx<0||by<0||bx>=BM_N||by>=BM_N||bm_terrain(bx,by)==BT_SEA)return 0;
    return bore_land_relief(elev(bx,by)-104,bm_hills);
}
static int rural_farm(int bx,int by);
static int hill_pad(int bx,int by,int h){
    if(bx<0||by<0||bx>=BM_N||by>=BM_N||(!h&&bm_terrain(bx,by)==BT_SEA))return 0;
    if(ov_live&&ov_n){
        int i=ov_find(bx,by,0);
        if(i>=0&&(OV_F(&ov[i])&BO_LOT)&&OV_L(&ov[i])!=LOT_WILD)return 1;
        if(i>=0&&(OV_F(&ov[i])&BO_TERR))return OV_S(&ov[i])!=63;
    }
    return bm_set_at(bx,by)!=255||(bm_gen>=9&&rural_farm(bx,by));
}
// Round the eye, every block's height is kept in a square table (worked out the first time it is asked for).
// The stock PS1 needs at least 8 KiB of resident stack headroom. Shrink only the
// memoization window: misses still use the exact same hill calculation and fallback cache.
// Expanded RAM continues to allocate its existing 129 x 129 window.
#ifdef WALLS_DISC
#define HG_SMALL_W 33
#else
#define HG_SMALL_W 49
#endif
static u16 hg_small[HG_SMALL_W * HG_SMALL_W]; static u16 *hg = hg_small; static int hg_r = HG_SMALL_W / 2, hg_w = HG_SMALL_W, hg_cy, hg_up;
#define HG_NONE 0xFFFF
void bm_hill_center(int bx, int by) {   // (the far view, each frame: where the eye is)
    extern int ram8; extern void *xalloc(unsigned);
    if (!hg_up) { hg_up = 1; if (ram8) { u16 *p = (u16 *)xalloc(129 * 129 * 2); if (p) { hg = p; hg_r = 64; hg_w = 129; } } }
    if (hg_cx != -99999 && ABS(bx - hg_cx) <= hg_r / 4 && ABS(by - hg_cy) <= hg_r / 4) return;   // (moved little: keep it)
    hg_cx = bx; hg_cy = by; memset(hg, 0xFF, (unsigned)hg_w * hg_w * 2);
}
int bm_hill_t(int bx, int by, int *town) {   // a block's height (units) at its middle: a town's lot is levelled to it, wild land rolls through it
    { int i = bx - hg_cx + hg_r, j = by - hg_cy + hg_r;
      if (hg_cx != -99999 && (unsigned)i < (unsigned)hg_w && (unsigned)j < (unsigned)hg_w) {
          u16 *g = &hg[j * hg_w + i];
          if (*g == HG_NONE) { int h = hill_raw(bx, by), t = hill_pad(bx,by,h); *g = (u16)(h | t << 15); { extern int dbg_miss[4]; dbg_miss[1]++; } }
          if (town) *town = *g >> 15;
          return *g & 0x7fff; } }
    HillC *c = &hcache[(((u32)bx * 0x9E3779B1u) ^ ((u32)by * 0x85EBCA6Bu)) >> 25];
    if (c->x != bx || c->y != by) { { extern int dbg_miss[4]; dbg_miss[1]++; } c->x = (s16)bx; c->y = (s16)by; c->h = (s16)hill_raw(bx, by); c->town = (u8)hill_pad(bx,by,c->h); }
    if (town) *town = c->town;
    return c->h;
}
int bm_hill(int bx, int by) { return bm_hill_t(bx, by, 0); }
void bm_land_patch(int bx,int by,BoreLandPatch *out){
    uint16_t h[9];
    for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){
        int pad=0,height=bm_hill_t(bx+x,by+y,&pad);
        h[(y+1)*3+x+1]=(uint16_t)(height|(pad?BORE_LAND_PAD:0));
    }
    bore_land_build(out,h);
}
int bm_ground_corner(int ax,int ay){
    if(ax<0||ay<0||ax>BM_N*BM_BLK||ay>BM_N*BM_BLK)return 0;
    int bx=ax/BM_BLK,by=ay/BM_BLK,lx=ax%BM_BLK,ly=ay%BM_BLK;
    if(bx==BM_N){bx--;lx=BM_BLK;}
    if(by==BM_N){by--;ly=BM_BLK;}
    if(bx!=land_patch_x||by!=land_patch_y){
        bm_land_patch(bx,by,&land_patch_cache);land_patch_x=bx;land_patch_y=by;
    }
    return bore_land_sample(&land_patch_cache,lx,ly);
}

static char ren[NSET_MAX][18];                     // towns the player renamed ("": as made); kept across bm_new, so a save can set them first
typedef BoreRoadSegment Seg;    // a highway along block edges: row (or column) c, from a to b
#define NSEG 140
static Seg segs[NSEG]; static int nseg;
static u8 road_order[NSEG]; // 140 bytes, independent of saved/map segment order

u32 bm_hash(int a, int b, u32 s) {
    u32 h = (u32)a * 374761393u + (u32)b * 668265263u + s * 2246822519u + 0x9E3779B9u;
    h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16;
    return h;
}
u32 bm_seed(void) { return wseed; }
const char *bm_state_name(void) { return "SAN BOREAS"; }

// ---- the land: value noise (a random height at every lattice point, smoothly blended between) ----
static int vn(int x, int y, int sh, u32 salt) {
    int ix = x >> sh, iy = y >> sh, m = (1 << sh) - 1;
    int fx = ((x & m) << 8) >> sh, fy = ((y & m) << 8) >> sh;
    fx = (fx * fx * (768 - 2 * fx)) >> 16; fy = (fy * fy * (768 - 2 * fy)) >> 16;
    int a = (int)(bm_hash(ix, iy, salt) & 255), b = (int)(bm_hash(ix + 1, iy, salt) & 255);
    int c = (int)(bm_hash(ix, iy + 1, salt) & 255), d = (int)(bm_hash(ix + 1, iy + 1, salt) & 255);
    int ab = a + (((b - a) * fx) >> 8), cd = c + (((d - c) * fx) >> 8);
    return ab + (((cd - ab) * fy) >> 8);
}
static int elev(int bx, int by) {
    u32 s = wseed;
    int dx = ABS(bx - BM_N / 2), dy = ABS(by - BM_N / 2), d = MAX(dx, dy), dc = (dx + dy) / 2;
    int e;
    if (bm_land == BL_ISLANDS) {                              // ISLANDS: smaller hills of land, more sea between, one big enough for the capital
        e = (vn(bx, by, 7, s) * 3 + vn(bx, by, 6, s + 1) * 6 + vn(bx, by, 5, s + 2) * 4 + vn(bx, by, 4, s + 3) * 2) / 15 - 20;
        if (d > 440) e -= (d - 440) * 170 / 72;
        if (dc < 80) e += (80 - dc) * 2 / 3;
    } else {
        e = (vn(bx, by, 7, s) * 8 + vn(bx, by, 6, s + 1) * 4 + vn(bx, by, 5, s + 2) * 2 + vn(bx, by, 4, s + 3)) / 15;
        if (bm_land == BL_BIGISLE) {                          // ONE BIG ISLAND: the sea all round, closer in
            int r = (d + dc) / 2; if (r > 250) e -= (r - 250) * 170 / 110;
            if (dc < 256) e += (256 - dc) / 6;
        } else {
            int edge = bm_land == BL_CONTINENT ? 490 : 420;   // (CONTINENT: land nearly to the map's edge)
            if (d > edge) e -= (d - edge) * 170 / (BM_N / 2 - edge);   // the land falls into the sea toward the edge of the map
            if (dc < 256) e += (256 - dc) / 8;                // and rises a little toward the middle
            if (bm_land == BL_CONTINENT) e += 6;
            if (bm_land == BL_LAKES) { int l = vn(bx, by, 5, s + 7); if (l > 170 && dc > 40) e -= (l - 170) * 2; }   // LAKES: inland water all over
        }
    }
    if (ov_live && ov_n) e += bm_ovr_delta(bx, by) * 6;       // the neighbourhood editor: raised or lowered land
    return e - (bm_sea - 2) * 8;                              // SEA: the water higher or lower
}
int bm_terrain(int bx, int by) { { extern int dbg_miss[4]; dbg_miss[2]++; }
    if (bx < 0 || by < 0 || bx >= BM_N || by >= BM_N) return BT_SEA;
    if (ov_live && ov_n) { int i = ov_find(bx, by, 0); if (i >= 0 && (OV_F(&ov[i]) & BO_GROUND) && !(OV_F(&ov[i]) & BO_ELEV)) return (int)OV_T(&ov[i]); }
    int e = elev(bx, by);
    if (e < 104) return BT_SEA;
    if (e < 110) return BT_BEACH;
    static const u8 rock[5] = { 240, 206, 186, 172, 158 };   // HILLS: FLAT .. MOUNTAINS
    if (e > rock[bm_hills % 5]) return BT_ROCKY;
    u32 s = wseed + 11;
    int m = (vn(bx, by, 6, s) * 2 + vn(bx, by, 4, s + 1)) / 3 + (bm_clim - 2) * 30;   // CLIMATE: DESERT .. JUNGLE
    if (m < 96) return BT_DESERT;
    if (m > 162) return BT_FOREST;
    return BT_GRASS;
}

int bm_height(int bx, int by) {   // the ground for the 3D model: the sea is 0, the land climbs from the beach to the peaks
    int t = bm_terrain(bx, by); if (t == BT_SEA) return 0;
    int e = elev(bx, by) - 104;
    static const u8 rock[5] = { 240, 206, 186, 172, 158 };
    if (t == BT_BEACH) return CLAMP(e, 1, 5);
    if (t == BT_ROCKY) return MAX(e, rock[bm_hills % 5] - 104 + 2);
    return CLAMP(e, 7, 120);
}
// ---- the towns and cities ----
static u32 rs;
static u32 rr(void) { rs = rs * 1103515245u + 12345u; return rs >> 8; }
static const char *const nmA[16] = { "BORE", "DIP", "MOSS", "GRUM", "PEB", "WOB", "SNOOZ", "DOZ", "YAWN", "MUMBL", "FLOP", "SLUMB", "NAP", "HUMDR", "LULL", "DRON" };
static const char *const nmB[16] = { "VILLE", "TON", "FORD", "BURY", "WOOD", "FIELD", "HAVEN", "PORT", "BROOK", "DALE", "STON", "WICK", "MOUTH", "CREEK", "FALLS", "SPRINGS" };
static const char *const nmP[12] = { "PORT ", "SAN ", "LOS ", "NEW ", "OLD ", "LAKE ", "FORT ", "EAST ", "WEST ", "NORTH ", "SOUTH ", "MOUNT " };
static void make_name(char *o, int kind) {
    for (int t = 0; t < 40; t++) {
        char b[40]; b[0] = 0;
        int pre = kind < ST_VILLAGE && (rr() % 3) == 0;
        if (pre) { const char *p = nmP[rr() % 12]; strcpy(b, p); }
        strcat(b, nmA[rr() % 16]); strcat(b, nmB[rr() % 16]);
        if (strlen(b) > 17) continue;
        int dup = 0; for (int i = 0; i < nset; i++) if (!strcmp(sets[i].name, b)) dup = 1;
        if (dup) continue;
        strcpy(o, b); return;
    }
    strcpy(o, "NOWHERE");
}
static int land_ok(int x, int y, int r) {        // most of the circle is land
    static const signed char ox[9] = { 0, 7, -7, 0, 0, 5, -5, 5, -5 }, oy[9] = { 0, 0, 0, 7, -7, 5, 5, -5, -5 };
    int n = 0;
    for (int k = 0; k < 9; k++) if (bm_terrain(x + ox[k] * r / 10, y + oy[k] * r / 10) != BT_SEA) n++;
    return bm_terrain(x, y) != BT_SEA && n >= 7;
}
static int place_set(int kind, int r, int cx, int cy, int spread) {
    if (nset >= NSET_MAX) return -1;
    if (bm_gen >= 4) r = packed() ? MAX(3, r * 4 / 5) : MIN(60, r * 6 /5);   // (PACKED: compact and built up; ROOMY: sprawling towns with room between)
    for (int t = 0; t < 600; t++) {
        int x = cx + (int)(rr() % (u32)(2 * spread + 1)) - spread, y = cy + (int)(rr() % (u32)(2 * spread + 1)) - spread;
        if (x < 40 || y < 40 || x > BM_N - 40 || y > BM_N - 40) continue;
        int far = 1;
        for (int i = 0; i < nset; i++) { int dx = x - sets[i].x, dy = y - sets[i].y, need = r + sets[i].r + (packed() ? 3 : 44);   // (open country between towns, not one town into the next)
            if (dx * dx + dy * dy < need * need) { far = 0; break; } }
        if (!far || !land_ok(x, y, r)) continue;
        Settle *s = &sets[nset]; s->x = (u16)x; s->y = (u16)y; s->r = (u8)r; s->kind = (u8)kind;
        if (nset == 0) strcpy(s->name, bm_cap_name[0] ? bm_cap_name : "BORE CITY"); else make_name(s->name, kind);
        return nset++;
    }
    return -1;
}
static void add_seg(int c, int a, int b, int vert) {
    if (nseg >= NSEG) return;
    Seg *s = &segs[nseg]; s->c = (u16)c; s->a = (u16)MIN(a, b); s->b = (u16)MAX(a, b); s->vert = (u8)vert;
    bore_road_insert(segs,road_order,nseg);nseg++;
}
static void link(int i, int j) {                  // a highway: along i's row to j's column, then along j's column to j
    add_seg(sets[i].y, sets[i].x, sets[j].x, 0);
    add_seg(sets[j].x, sets[i].y, sets[j].y, 1);
}
static void rivers_make(void);
static int mg_cx = -1;
static void place_space(void) {   // the spaceport: the open country furthest from the capital, out at the edge of the map
    if (nset >= NSET_MAX) return;
    int bx = -1, by = 0, bd = -1;
    for (int t = 0; t < 700; t++) {
        int x = 60 + (int)(rr() % (u32)(BM_N - 120)), y = 60 + (int)(rr() % (u32)(BM_N - 120)), cx = x - BM_N / 2, cy = y - BM_N / 2, d = cx * cx + cy * cy, far = 1;
        if (d <= bd) continue;
        for (int i = 0; i < nset; i++) { int dx = x - sets[i].x, dy = y - sets[i].y, need = 5 + sets[i].r + 30; if (dx * dx + dy * dy < need * need) { far = 0; break; } }
        if (!far || !land_ok(x, y, 5)) continue;
        bx = x; by = y; bd = d;
    }
    if (bx < 0) return;
    Settle *s = &sets[nset]; s->x = (u16)bx; s->y = (u16)by; s->r = 5; s->kind = ST_SPACEPORT; sprintf(s->name, "CAPE %s", nmA[rr() % 16]); nset++;
}
static void g8_reset(void);
void bm_new(u32 seed) {
    ov_live = 0; bm_hill_reset(); g8_reset();
    wseed = seed ? seed : 1; rs = wseed ^ 0xA5A5A5A5u; nset = 0; nseg = 0; settle_index_n=0;
    static const u8 capr[6] = { 6, 8, 11, 14, 18, 22 };
    place_set(ST_CITY, capr[bm_capsz % 6], BM_N / 2, BM_N / 2, 110);       // BORE CITY, near the middle (CAPITAL SIZE)
    if (!nset) place_set(ST_CITY, 9, BM_N / 2, BM_N / 2, 300);              // (a watery world: wherever there is room)
    if (!nset) place_set(ST_CITY, 6, BM_N / 2, BM_N / 2, 440);
    if (!nset) { Settle *c = &sets[0]; c->x = c->y = BM_N / 2; c->r = 6; c->kind = ST_CITY; strcpy(c->name, bm_cap_name[0] ? bm_cap_name : "BORE CITY"); nset = 1; }
    for (int i = 0; i < MIN(bm_ncity, BM_MAXCITY); i++) place_set(ST_CITY, 9, BM_N / 2, BM_N / 2, 360);   // (CITIES, TOWNS, VILLAGES: as many as asked, room allowing)
    for (int i = 0; i < MIN(bm_ntown, BM_MAXTOWN); i++) place_set(ST_TOWN, 5 + (int)(rr() % 2), BM_N / 2, BM_N / 2, 400);
    for (int i = 0; i < MIN(bm_nvil, BM_MAXVIL); i++) place_set(ST_VILLAGE, 3 + (int)(rr() % 2), BM_N / 2, BM_N / 2, 420);
    if (bm_gen >= 5) place_space();                                       // (worlds from now on: the spaceport, far out)
    settle_max_r=bore_settle_index(sets,settle_order,nset);settle_index_n=nset;
    // the highways: the shortest network that reaches every town (Prim), and a few more for loops
    u8 in[NSET_MAX] = { 0 }; in[0] = 1;
    for (int k = 1; k < nset; k++) {
        int bi = -1, bj = -1, bd = 1 << 30;
        for (int i = 0; i < nset; i++) if (in[i]) for (int j = 0; j < nset; j++) if (!in[j]) {
            int d = ABS(sets[i].x - sets[j].x) + ABS(sets[i].y - sets[j].y);
            if (d < bd) { bd = d; bi = i; bj = j; } }
        if (bj < 0) break;
        in[bj] = 1; link(bi, bj);
    }
    for (int e = 0; e < 4 && nset > 3; e++) { int i = (int)(rr() % (u32)nset), j = (int)(rr() % (u32)nset); if (i != j) link(i, j); }
    for (int i = 0; i < nset; i++) if (ren[i][0]) strcpy(sets[i].name, ren[i]);
    rivers_make();
    ov_live = 1; bm_hill_reset();
}
void bm_rename_clear(void) { memset(ren, 0, sizeof ren); }
void bm_rename(int i, const char *nm) { if (i < 0 || i >= NSET_MAX) return; strncpy(ren[i], nm, 17); ren[i][17] = 0; if (i < nset && ren[i][0]) strcpy(sets[i].name, ren[i]); }
const char *bm_renamed(int i) { return i >= 0 && i < NSET_MAX ? ren[i] : ""; }
int bm_nset(void) { return nset; }
int bm_nseg(void) { return nseg; }
void bm_seg(int i, int *c, int *a, int *b, int *vert) { const Seg *g = &segs[i]; *c = g->c; *a = g->a; *b = g->b; *vert = g->vert; }
const Settle *bm_set(int i) { return (i >= 0 && i < nset) ? &sets[i] : 0; }
int bm_capital(void) { return 0; }

// ---- a block ----
static int set_at(int bx, int by) {
    // During generation the original list may still be growing.
    if(settle_index_n!=nset){
        for(int i=0;i<nset;i++){int dx=bx-sets[i].x,dy=by-sets[i].y,r=sets[i].r;if(dx*dx+dy*dy<=r*r)return i;}
        return 255;
    }
    int hit=bore_settle_at(sets,settle_order,nset,settle_max_r,bx,by,0);
#ifdef BORE_VERIFY_ROAD_INDEX
    int linear=255;
    for(int i=0;i<nset;i++){int dx=bx-sets[i].x,dy=by-sets[i].y,r=sets[i].r;if(dx*dx+dy*dy<=r*r){linear=i;break;}}
    assert(hit==linear);
#endif
    return hit;
}
int bm_set_at(int bx, int by) { return set_at(bx, by); }
/* Far classification needs the edited territory, not a second full lot
 * generation for each of the 4096 land cells. Caller handles sea first. */
int bm_render_territory(int bx,int by){
    if((unsigned)bx>=BM_N||(unsigned)by>=BM_N)return 255;
    if(ov_live&&ov_n){
        int i=ov_find(bx,by,0);
        if(i>=0&&(OV_F(&ov[i])&BO_TERR)){
            int s=(int)OV_S(&ov[i]);return s==63?255:s;
        }
    }
    return set_at(bx,by);
}
static int on_road(int bx, int by, int vert) {
    int hit=bore_road_has(segs,road_order,nseg,bx,by,vert,0);
#ifdef BORE_VERIFY_ROAD_INDEX
    int linear=0;
    for(int i=0;i<nseg;i++){const Seg *s=&segs[i];if(s->vert!=vert)continue;
        if(vert?(s->c==bx&&by>=s->a&&by<=s->b):(s->c==by&&bx>=s->a&&bx<=s->b)){linear=1;break;}}
    assert(hit==linear);
#endif
    return hit;
}
/* Regional agricultural clusters, rather than independent farms in
 * roadless wilderness. A working gate must face a real east-west road.
 * Use the same predicate when grading a farm's foundation. */
static int rural_farm_score(int bx,int by){
    unsigned district=bm_hash(bx/6,by/3,wseed^0x4641524du);
    return district%5u<2&&bm_hash(bx,by,wseed^0xA6F1u)%4u!=0;
}
static int rural_farm(int bx,int by){
    if(bx<0||by<0||bx>=BM_N||by>=BM_N||!rural_farm_score(bx,by))return 0;
    if(bm_terrain(bx,by)!=BT_GRASS)return 0;
    return on_road(bx,by,0)||(by+1<BM_N&&on_road(bx,by+1,0));
}
static int pick(u32 r, const u8 *tab) {          // tab: lot, weight, ... 0,0 (weights sum to 100)
    int v = (int)(r % 100u);
    for (; tab[1]; tab += 2) { if (v < tab[1]) return tab[0]; v -= tab[1]; }
    return LOT_EMPTY;
}
static const u8 mixCore[] = { LOT_TOWER, 10, LOT_OFFICE, 4, LOT_SHOP, 9, LOT_DINER, 5, LOT_HOTEL, 4, LOT_INN, 2, LOT_GYM, 3, LOT_ARCADE, 2, LOT_POOL, 2, LOT_PARK, 7,
                              LOT_SQUARE, 3, LOT_SKATE, 2, LOT_EMPTY, 2, LOT_APART, 13, LOT_TOWN, 6, LOT_TWO, 4,
                              LOT_CAFE, 4, LOT_BAR, 4, LOT_CINEMA, 2, LOT_SALON, 2, LOT_RESTAURANT, 3, LOT_CLINIC, 2, LOT_LIBRARY, 1, LOT_SPA, 2, LOT_GALLERY, 2, 0, 0 };
// (from the middle ring out, room to breathe: parks, and blocks left green, wider apart the further out)
static const u8 mixMid[]  = { LOT_HOUSE, 17, LOT_TWO, 10, LOT_TOWN, 9, LOT_COTTAGE, 9, LOT_APART, 6, LOT_SHOP, 5, LOT_DINER, 3, LOT_OFFICE, 3, LOT_GYM, 2, LOT_POOL, 1,
                              LOT_SCHOOL, 1, LOT_PARK, 10, LOT_EMPTY, 6, LOT_ARCADE, 1, LOT_INN, 2, LOT_TOWER, 1, LOT_WILD, 4,
                              LOT_CAFE, 3, LOT_BAR, 2, LOT_SALON, 1, LOT_RESTAURANT, 1, LOT_CLINIC, 1, LOT_CINEMA, 1, LOT_LIBRARY, 1, 0, 0 };
static const u8 mixOut[]  = { LOT_HOUSE, 18, LOT_COTTAGE, 18, LOT_TWO, 6, LOT_EMPTY, 16, LOT_PARK, 8, LOT_FARM, 10, LOT_WILD, 14, LOT_SHOP, 3, LOT_DINER, 2, LOT_INN, 1, LOT_CAFE, 2, LOT_BAR, 2, 0, 0 };
// PACKED (the TOWNS option, and every world made before the roomy towns): a home or a shop on nearly every block
static const u8 mixMidP[] = { LOT_HOUSE, 18, LOT_TWO, 12, LOT_TOWN, 12, LOT_COTTAGE, 9, LOT_APART, 8, LOT_SHOP, 5, LOT_DINER, 3, LOT_OFFICE, 3, LOT_GYM, 2, LOT_POOL, 1,
                              LOT_SCHOOL, 1, LOT_PARK, 6, LOT_EMPTY, 6, LOT_ARCADE, 1, LOT_INN, 2, LOT_TOWER, 1,
                              LOT_CAFE, 3, LOT_BAR, 2, LOT_SALON, 1, LOT_RESTAURANT, 1, LOT_CLINIC, 1, LOT_CINEMA, 1, LOT_LIBRARY, 1, 0, 0 };
static const u8 mixOutP[] = { LOT_HOUSE, 20, LOT_COTTAGE, 22, LOT_TWO, 8, LOT_EMPTY, 20, LOT_PARK, 6, LOT_FARM, 12, LOT_SHOP, 4, LOT_DINER, 2, LOT_INN, 2, LOT_CAFE, 2, LOT_BAR, 2, 0, 0 };
static const u8 mixVilP[] = { LOT_HOUSE, 22, LOT_COTTAGE, 28, LOT_EMPTY, 21, LOT_FARM, 16, LOT_PARK, 4, LOT_SHOP, 3, LOT_DINER, 3, LOT_BAR, 3, 0, 0 };
static const u8 mixCoreP[] = { LOT_TOWER, 10, LOT_OFFICE, 4, LOT_SHOP, 9, LOT_DINER, 5, LOT_HOTEL, 4, LOT_INN, 2, LOT_GYM, 3, LOT_ARCADE, 2, LOT_POOL, 2, LOT_PARK, 5,
                              LOT_SQUARE, 2, LOT_SKATE, 2, LOT_EMPTY, 2, LOT_APART, 16, LOT_TOWN, 6, LOT_TWO, 4,
                              LOT_CAFE, 4, LOT_BAR, 4, LOT_CINEMA, 2, LOT_SALON, 2, LOT_RESTAURANT, 3, LOT_CLINIC, 2, LOT_LIBRARY, 1, LOT_SPA, 2, LOT_GALLERY, 2, 0, 0 };
static const u8 mixVil[]  = { LOT_HOUSE, 18, LOT_COTTAGE, 22, LOT_EMPTY, 18, LOT_FARM, 16, LOT_PARK, 5, LOT_WILD, 12, LOT_SHOP, 3, LOT_DINER, 3, LOT_BAR, 3, 0, 0 };
static int landmark(const Settle *s, int dx, int dy) {   // what every town has at its heart
    if (s->kind == ST_SPACEPORT) {   // the space centre town: a launch complex, observatories, a canteen, a dorm, an academy, a shop, a clinic
        static const signed char sp[][3] = { {0,0,LOT_SPACE}, {-1,0,LOT_OBS}, {1,0,LOT_DINER}, {0,1,LOT_INN}, {0,-1,LOT_SCHOOL}, {1,1,LOT_SHOP}, {-1,-1,LOT_CLINIC}, {-1,1,LOT_OBS}, {1,-1,LOT_LIBRARY}, {2,0,LOT_OBS} };
        for (int i = 0; i < 10; i++) if (sp[i][0] == dx && sp[i][1] == dy) return sp[i][2];
        return -1; }
    if (dx == 0 && dy == 0) return LOT_SQUARE;
    if (s->kind == ST_VILLAGE) {
        if (dx == 1 && dy == 0) return LOT_SHOP; if (dx == -1 && dy == 0) return LOT_DINER; if (dx == 0 && dy == 1) return LOT_INN; if (dx == 0 && dy == -1) return LOT_BAR;
        return -1;
    }
    static const signed char lm[][3] = { {1,0,LOT_OFFICE}, {-1,0,LOT_SHOP}, {0,1,LOT_DINER}, {0,-1,LOT_INN}, {1,1,LOT_POOL}, {-1,-1,LOT_SCHOOL},
                                         {1,-1,LOT_GYM}, {-1,1,LOT_PARK}, {2,0,LOT_ARCADE}, {2,-1,LOT_CAFE}, {-2,1,LOT_BAR},   // (a town: these eleven)
                                         {-2,0,LOT_SKATE}, {0,2,LOT_TOWER}, {0,-2,LOT_SHOP}, {2,2,LOT_HOTEL}, {-2,-2,LOT_POOL}, {3,0,LOT_SCHOOL}, {-3,0,LOT_TOWER},
                                         {1,2,LOT_RESTAURANT}, {-1,-2,LOT_CLINIC}, {2,1,LOT_CINEMA}, {-2,-1,LOT_SALON}, {1,-2,LOT_LIBRARY}, {-1,2,LOT_SPA},
                                         {3,1,LOT_GALLERY} };
    int n = s->kind == ST_CITY ? 25 : 11;
    for (int i = 0; i < n; i++) if (lm[i][0] == dx && lm[i][1] == dy) return lm[i][2];
    return -1;
}
// ---- THE TOWN PLAN (bm_gen 7 on; docs/HOUSING_DESIGN.md) ----
// A town is laid out from its main crossing, the top-left corner of its square's block (the highways come in there). (dx, dy) is a block's
// place from the square, i = dx & 3 and j = dy & 3 its column and row in its NEIGHBOURHOOD: the 4 x 4 blocks between two avenues each way.
// A neighbourhood is of one kind (NK_): by how far out it lies and by the SECTOR of the town it is in (a shopping side, a green wedge...),
// so a kind is a district, not a throw of the dice per block.
static const u8 g7ring[5][8] = {   // a neighbourhood's kind: its ring (a row), its sector turned by the town's dice (a column)
    { NK_MAIN,   NK_URBAN,  NK_SUBURB, NK_CIVIC,  NK_MAIN,   NK_URBAN,  NK_CIVIC,  NK_SUBURB },   // a city: round the core
    { NK_SUBURB, NK_GREEN,  NK_SUBURB, NK_ESTATE, NK_SUBURB, NK_GREEN,  NK_SUBURB, NK_SUBURB },   // further out
    { NK_GREEN,  NK_SUBURB, NK_GREEN,  NK_ESTATE, NK_GREEN,  NK_SUBURB, NK_GREEN,  NK_ESTATE },   // its edge
    { NK_SUBURB, NK_URBAN,  NK_CIVIC,  NK_SUBURB, NK_GREEN,  NK_SUBURB, NK_SUBURB, NK_SUBURB },   // a town: round its main streets
    { NK_GREEN,  NK_SUBURB, NK_GREEN,  NK_ESTATE, NK_GREEN,  NK_SUBURB, NK_GREEN,  NK_SUBURB } }; // its edge
static int nb_kind(const Settle *s, int dx, int dy, u32 *hp) {   // the kind of the neighbourhood block (dx, dy) of that town is in (*hp: the neighbourhood's own dice)
    int nx = dx >> 2, ny = dy >> 2, mx = nx * 8 + 3, my = ny * 8 + 3, q = (mx * mx + my * my) * 64 / (s->r * s->r), row, k;   // (q: the ring at its middle, as bm_block0's)
    if (hp) *hp = bm_hash(nx + s->x, ny + s->y, wseed ^ 0x7A11u);
    if (s->kind == ST_CITY) { if (!(nx | ny) || q < 52) return NK_CORE; row = q < 115 ? 0 : q < 190 ? 1 : 2; }
    else if (s->kind == ST_TOWN) { if (!(nx | ny)) return NK_MAIN; row = q < 100 ? 3 : 4; }
    else return NK_SUBURB;                                         // (a village, the spaceport's town: cottages; its farms are its outer blocks, see g7_block)
    k = g7ring[row][((mx < 0) + (my < 0) * 2 + (ABS(mx) < ABS(my)) * 4 + s->x + s->y * 3 + (int)wseed) & 7];
    if (packed() && k >= NK_SUBURB) k = k == NK_SUBURB ? NK_URBAN : NK_SUBURB;   // (PACKED towns: terraces where the houses were, houses out to the edge)
    return k;
}
// what stands on the lots: lists (a length, then the lots), stepped through along a street so two neighbours are never the same
enum { P_HSUB, P_HVIL = P_HSUB + 6, P_HURB = P_HVIL + 7, P_EST = P_HURB + 7, P_GRF = P_EST + 3, P_GRW = P_GRF + 6, P_COM = P_GRW + 6, P_OFF = P_COM + 12,
       P_FLT = P_OFF + 6, P_CIV = P_FLT + 5, P_CNR = P_CIV + 7, P_PRK = P_CNR + 7, P_EMP = P_PRK + 2, P_END = P_EMP + 2 };
static const u8 g7pool[] = {
    5, LOT_HOUSE, LOT_TWO, LOT_HOUSE, LOT_COTTAGE, LOT_HOUSE,                         // P_HSUB: a suburb's homes
    6, LOT_COTTAGE, LOT_HOUSE, LOT_COTTAGE, LOT_TWO, LOT_COTTAGE, LOT_HOUSE,          // P_HVIL: a village's
    6, LOT_TOWN, LOT_TWO, LOT_TOWN, LOT_APART, LOT_TOWN, LOT_TWO,                                        // P_HURB: terraces and flats
    2, LOT_HOUSE, LOT_WILD,                                                           // P_EST: a mansion, its grounds, a mansion ...
    5, LOT_FARM, LOT_WILD, LOT_COTTAGE, LOT_FARM, LOT_WILD,                           // P_GRF: farms
    5, LOT_WILD, LOT_WILD, LOT_COTTAGE, LOT_WILD, LOT_WILD,                           // P_GRW: woods
    11, LOT_SHOP, LOT_CAFE, LOT_RESTAURANT, LOT_BAR, LOT_SHOP, LOT_SALON, LOT_CINEMA, LOT_DINER, LOT_ARCADE, LOT_GALLERY, LOT_SPA,   // P_COM: a shopping street
    5, LOT_TOWER, LOT_OFFICE, LOT_TOWER, LOT_HOTEL, LOT_OFFICE,                       // P_OFF: business
    4, LOT_APART, LOT_TOWER, LOT_HOTEL, LOT_OFFICE,                                   // P_FLT: flats downtown, among the offices
    6, LOT_SCHOOL, LOT_LIBRARY, LOT_CLINIC, LOT_POOL, LOT_GYM, LOT_GALLERY,           // P_CIV: round the park
    6, LOT_CONV, LOT_CAFE, LOT_GAS, LOT_DINER, LOT_SHOP, LOT_BAR,                     // P_CNR: the corner shop
    1, LOT_PARK, 1, LOT_EMPTY };
typedef char g7pool_ok[sizeof g7pool == P_END ? 1 : -1];
static const u8 g7row[8][4] = {    // a kind's list for each row of the neighbourhood (NK_CORE first; the last: a GREEN of woods)
    { P_OFF, P_COM, P_FLT, P_COM }, { P_COM, P_HURB, P_OFF, P_COM }, { P_HURB, P_CIV, P_CIV, P_HURB }, { P_HURB, P_HURB, P_HURB, P_HURB },
    { P_HSUB, P_HSUB, P_HSUB, P_HSUB }, { P_EST, P_EST, P_EST, P_EST }, { P_GRF, P_GRF, P_GRF, P_GRF }, { P_GRW, P_GRW, P_GRW, P_GRW } };
static const u8 g7st[8] = { 0, 0xFF, 0xF5, 0x55, 0x55, 0x15, 0x15, 0x11 };   // a kind's own streets: bit j: along the top of its row j; bit 4 + i: down the left of its column i (0: the avenues)
static const u8 g7cen[4] = { 17, 6, 2, 4 };   // the heart (the landmarks) keeps the full grid: the blocks with dx*dx + 2*dy*dy up to this (a city, a town, a village's cross, the spaceport)
__attribute__((noinline)) static int g7_in(int x, int y, int c) { return x * x + 2 * y * y <= c; }
// A suburb's street can end short (a lane to a dead end with a green at its end) or bend at its end (it meets the avenue a row on). ft: 1 ends before the east
// avenue, 2 before the west one, 3 bends east, 4 bends west. Only the row-2 street's last column changes, and a bend adds the left street of one block.
static int g7_top(int m, int ft, int i, int j) {
    int t = (m >> j) & 1;
    if (j == 2) { if (ft == 1 || ft == 3) { if (i == 3) t = 0; } else if (ft == 2 || ft == 4) { if (i == 0) t = 0; } }
    else if (j == 3) { if (ft == 3 && i == 3) t = 1; else if (ft == 4 && i == 0) t = 1; }
    return t;
}
static int g7_left(int m, int ft, int i, int j) { return ((m >> (4 + i)) & 1) | (j == 2 && ((ft == 3 && i == 3) || (ft == 4 && i == 1))); }
static void bm_block1(int bx, int by, BInfo *b);
static int rd_real(const BInfo *b);
// ---- STREET VARIETY (bm_gen 8 on) ----
// A neighbourhood's streets are one of a table of shapes (a bit for each of its 12 inside H edges (the street along the top of a block, rows 1..3) and its 12 inside V
// edges (down the left, columns 1..3)), turned over by two dice: lanes that end short in a head, bends and S jogs, a staircase that runs diagonally, a ring round the
// middle four blocks, comb lanes off an avenue. The avenues step a block aside on some stretches (a stretch is one neighbourhood long); where displaced avenues meet,
// and where an inside street meets a displaced avenue, edges are added so every street still joins the network (ports/host/townmap `streets` checks it).
static const u32 g8tA[16] = { 0xf0, 0xf0, 0x70, 0xe0, 0x400870, 0x0200c3, 0x842421, 0x606696, 0x80c000, 0x060030, 0x070c00, 0x000c0c, 0x0c00f0, 0x400870, 0x606696, 0x0200c3 };   // suburb, estate
static const u32 g8tB[8]  = { 0x0f00f0, 0x0f00f0, 0x0300f0, 0xc0c0f0, 0x060f0f, 0x606696, 0x0f00f0, 0x400870 };                                                          // urban, civic
static const u32 g8tC[8]  = { 0, 0, 0x30, 0x030000, 0x0c00c0, 0, 0x30, 0 };                                                                                                 // green
typedef struct { s16 nx, ny; u8 si, mask, part, kind, fl; u32 tp; } G8N;
static G8N g8c[8];
static void g8_reset(void) { memset(g8c, 0xFF, sizeof g8c); }
static const G8N *g8nb(const Settle *s, int nx, int ny) {   // a neighbourhood's street shape (a small cache: asked for many times a block)
    int si = (int)(s - sets); G8N *c = &g8c[(nx * 5 + ny * 3 + si) & 7];
    if (c->si == si && c->nx == nx && c->ny == ny) return c;
    u32 h; int k = nb_kind(s, nx * 4, ny * 4, &h);
    c->si = (u8)si; c->nx = (s16)nx; c->ny = (s16)ny; c->kind = (u8)k; c->fl = (u8)((h >> 26) & 3);
    c->mask = (u8)(s->kind >= ST_VILLAGE || k == NK_CORE || k == NK_MAIN);
    c->part = 0;
    for (int q = 0; q < 4 && !c->mask; q++) { int cx = s->x + nx * 4 + (q & 1) * 3, cy = s->y + ny * 4 + (q >> 1) * 3, ex = cx - s->x, ey = cy - s->y;   // (a neighbourhood the town's edge or the sea cuts: its streets as the plain plan has them, so no piece of street is left cut off)
        if (ex * ex + ey * ey > s->r * s->r || bm_terrain(cx, cy) == BT_SEA) c->part = 1; }
    c->tp = k == NK_GREEN ? g8tC[(h >> 12) & 7] : (k == NK_URBAN || k == NK_CIVIC) ? g8tB[(h >> 12) & 7] : g8tA[(h >> 12) & 15];
    return c;
}
static int g8_in(const G8N *n, int o, int i, int j) {   // the neighbourhood's own street along the top (o 0) / down the left (o 1) of its block (i, j)
    if (n->mask || n->part) return o ? (g7st[n->kind] >> (4 + i)) & 1 : (g7st[n->kind] >> j) & 1;
    if (o) { if (!i) return 0; if (n->fl & 1) i = 4 - i; if (n->fl & 2) j = 3 - j; return (int)(n->tp >> (12 + (i - 1) * 4 + j)) & 1; }
    if (!j) return 0;
    if (n->fl & 1) i = 3 - i; if (n->fl & 2) j = 4 - j; return (int)(n->tp >> ((j - 1) * 4 + i)) & 1;
}
static int g8_nom(const Settle *s, int o, int dx, int dy) { const G8N *n = g8nb(s, dx >> 2, dy >> 2); return g8_in(n, o, dx & 3, dy & 3); }
static int g8_av(const Settle *s, int o, int m, int a) {   // line m (nominal row / column 4m) of the avenues along x (o 0) or y (o 1), its stretch a: -1, 0 or +1 block aside
    if (s->kind > ST_TOWN) return 0;
    int k1 = o ? g8nb(s, m - 1, a)->mask : g8nb(s, a, m - 1)->mask; int k2 = o ? g8nb(s, m, a)->mask : g8nb(s, a, m)->mask;
    if (k1 | k2) return 0;
    unsigned r = bm_hash(m * 2 + o + s->x * 5, a + s->y * 3, wseed ^ 0x8A71u) % 12u;
    if (r >= 6) return 0;
    for (int q = 0; q < 4; q++) {   // (the stretch and the blocks its joins touch are all town land: else a piece of street could be cut off at the edge)
        int u = 4 * a + (q & 1) * 5 - 1, w = 4 * m + (q >> 1) * 2 - 1, ex = (o ? w : u) + 0, ey = (o ? u : w);
        if (ex * ex + ey * ey > s->r * s->r || bm_terrain(s->x + ex, s->y + ey) == BT_SEA) return 0; }
    return r < 3 ? -1 : 1;
}
__attribute__((noinline)) static int g8_edge(const Settle *s, int o, int dx, int dy) {   // a street along the top (o 0) / down the left (o 1) of block (dx, dy) by the plan alone (u: along it, w: across)
    int u = o ? dy : dx, w = o ? dx : dy, m = (w + 1) >> 2, r = w - 4 * m, ul = u & 3;
    if (r != 2) { int off = g8_av(s, o, m, u >> 2); if (r == off) return 1; }
    if (r == 0) {   // the nominal avenue line of a displaced stretch: only the pieces that join it to the avenues it meets
        if (ul == 0 || ul == 3) {
            int q = (u + 1) >> 2, c = g8_av(s, 1 - o, q, m - 1), d = g8_av(s, 1 - o, q, m), lo = c < d ? c : d, hi = c < d ? d : c;
            if (lo > 0) lo = 0; if (hi < 0) hi = 0;
            if (u >= 4 * q + lo && u < 4 * q + hi) return 1;
        }
        return 0;
    }
    int v = g8_nom(s, o, dx, dy);   // (inside: the neighbourhood's own street, joined across a displaced avenue)
    if (ul == 3) { if (g8_av(s, 1 - o, (u + 1) >> 2, w >> 2) < 0) v = g8_nom(s, o, o ? dx : dx + 1, o ? dy + 1 : dy); }
    else if (!ul) { if (g8_av(s, 1 - o, u >> 2, w >> 2) > 0) v = g8_nom(s, o, o ? dx : dx - 1, o ? dy - 1 : dy); }
    return v;
}
__attribute__((noinline)) static void g8_block(const Settle *s, int bx, int by, BInfo *b, u32 nh, int kind, int j) {   // version 8: the streets of the plan with its variety, and the lot
    int dx = bx - s->x, dy = by - s->y, C = g7cen[s->kind & 3], si = (int)(s - sets);
    #define G8CEN(x, y) g7_in(x, y, C)
    #define G8T(x, y) (g8_edge(s, 0, x, y) | G8CEN(x, y) | G8CEN(x, (y) - 1))
    #define G8L(x, y) (g8_edge(s, 1, x, y) | G8CEN(x, y) | G8CEN((x) - 1, y))
    int t = G8T(dx, dy), l = G8L(dx, dy), cn = 0;
    static u8 busy;   // (the question below asks for a neighbour's whole block, which asks about big places, which ask for these blocks: those inner questions need no heads)
    if (bm_gen < 9 && !(t | l) && !busy) {   // (a street's end, or its bend: the corner square is paved, a turning head; only where the street that arrives is really there: the plan can have it cut by a big place or the edge of the town)
        BInfo q; busy = 1;
        if (G8T(dx - 1, dy) && set_at(bx - 1, by) == si) { bm_block1(bx - 1, by, &q); cn = q.set == si && q.terrain != BT_SEA && (rd_real(&q) & 1); }
        if (!cn && G8L(dx, dy - 1) && set_at(bx, by - 1) == si) { bm_block1(bx, by - 1, &q); cn = q.set == si && q.terrain != BT_SEA && (rd_real(&q) & 2); }
        busy = 0;
    }
    b->road = (u8)(t | l << 1 | cn << 2);
    int ts = G8T(dx, dy + 1) && dx * dx + (dy + 1) * (dy + 1) <= s->r * s->r && bm_terrain(bx, by + 1) != BT_SEA;
    #undef G8T
    #undef G8L
    #undef G8CEN
    int off = g7row[kind - 1 + (kind == NK_GREEN && (nh & 0x800))][j], i = dx & 3;
    if (s->kind >= ST_VILLAGE) { if (off == P_HSUB) off = (dx * dx + dy * dy) * 16 >= s->r * s->r * 9 ? P_GRF : dx == 2 && dy == 1 ? P_EMP : P_HVIL; }
    else if (kind >= NK_URBAN) {
        if (i == (int)(nh & 1) * 3 && !j) { if (kind <= NK_SUBURB) off = P_CNR; }
        else if (i == 1 + (int)((nh >> 3) & 1) && j == 1) { if (kind < NK_GREEN) off = P_PRK; }
        else if (i == (int)((nh >> 7) & 3) && j == (int)((nh >> 9) & 3) && (ts | t)) off = P_EMP;
    }
    int lot = g7pool[off + 1 + (dx + 7 * dy + 1024) % g7pool[off]];
    if (!(ts | t) && !((0x110001u >> lot) & 1)) lot = kind != NK_GREEN && ((dx * 3 + dy * 5) & 3) ? LOT_PARK : LOT_WILD;   // (no street to front on: a green, mostly a park)
    b->lot = (u8)lot;
}
__attribute__((noinline)) static void g7_block(const Settle *s, int bx, int by, BInfo *b) {   // a block of a planned town that is not a landmark: its streets and its lot
    u32 nh; int dx = bx - s->x, dy = by - s->y, i = dx & 3, j = dy & 3, kind = nb_kind(s, dx, dy, &nh), m = g7st[kind], C = g7cen[s->kind & 3];
    if (bm_gen >= 8) { g8_block(s, bx, by, b, nh, kind, j); return; }
    #define G7CEN(x, y) g7_in(x, y, C)
    int ft = (kind == NK_SUBURB || kind == NK_ESTATE) && s->kind < ST_VILLAGE && ((nh >> 16) & 7) >= 3 ? 1 + (int)(((nh >> 16) & 7) - 3) % 4 : 0;   // (this neighbourhood's street feature, 1..4: a dead end at its east end, at its west end, a bend east, a bend west; three in eight have none)
    int c0 = G7CEN(dx, dy), t = g7_top(m, ft, i, j) | c0 | G7CEN(dx, dy - 1), l = g7_left(m, ft, i, j) | c0 | G7CEN(dx - 1, dy);
    b->road = (u8)(t | l << 1 | ((t | l) || !G7CEN(dx - 1, dy - 1) ? 0 : 4));   // (4: only the corner is paved, where the heart's last streets turn)
    // the street it fronts on: the one along the top of the next block down (if that is town land), else its own
    int ts = ((j == 3 ? (m >> 4) & 1 : g7_top(m, ft, i, j + 1)) | c0 | G7CEN(dx, dy + 1)) && dx * dx + (dy + 1) * (dy + 1) <= s->r * s->r && bm_terrain(bx, by + 1) != BT_SEA;
    #undef G7CEN
    int off = g7row[kind - 1 + (kind == NK_GREEN && (nh & 0x800))][j];
    if (s->kind >= ST_VILLAGE) { if (off == P_HSUB) off = (dx * dx + dy * dy) * 16 >= s->r * s->r * 9 ? P_GRF : dx == 2 && dy == 1 ? P_EMP : P_HVIL; }   // a village: cottages, a lot for sale, and farms round its edge
    else if (kind >= NK_URBAN) {                                   // where the people of a town live:
        if (i == (int)(nh & 1) * 3 && !j) { if (kind <= NK_SUBURB) off = P_CNR; }                    // a corner shop on an avenue corner
        else if (i == 1 + (int)((nh >> 3) & 1) && j == 1) { if (kind < NK_GREEN) off = P_PRK; }     // a pocket park in the middle
        else if (i == (int)((nh >> 7) & 3) && j == (int)((nh >> 9) & 3) && (ts | t)) off = P_EMP;   // one tidy lot for sale
    }
    int lot = g7pool[off + 1 + (dx + 7 * dy + 1024) % g7pool[off]];
    if (!(ts | t) && !((0x110001u >> lot) & 1)) lot = ft > 0 ? LOT_PARK : LOT_WILD;    // no street to front on: nothing is built there (a farm, a park or the woods stay; where a street ends short, a green)
    b->lot = (u8)lot;
}
static void bm_block0(int bx, int by, BInfo *b) {
    b->terrain = (u8)bm_terrain(bx, by);
    b->h = bm_hash(bx, by, wseed ^ 0xB10Cu);
    b->set = 255; b->road = 0; b->lot = LOT_WILD;
    if (b->terrain == BT_SEA) {
        if (on_road(bx, by, 0)) b->road |= 1;      // a causeway over the water
        if (on_road(bx, by, 1)) b->road |= 2;
        return;
    }
    int si = set_at(bx, by);
    if (si != 255) {
        const Settle *s = &sets[si];
        b->set = (u8)si; b->road = 3;
        int dx = bx - s->x, dy = by - s->y, q = (dx * dx + dy * dy) * 256 / (s->r * s->r);
        int lm = landmark(s, dx, dy);
        if (lm >= 0) { b->lot = (u8)lm; return; }
        if (bm_gen >= 7) {
            g7_block(s,bx,by,b);
            /* Inter-town highways are the structural spine, not a second
             * map that vanishes when the local street template takes over. */
            if(bm_gen>=9){if(on_road(bx,by,0))b->road|=1;if(on_road(bx,by,1))b->road|=2;}
            return;
        }   // (worlds from now on: the town plan)
        if (bm_gen >= 6 && q >= 90) {   // out from the centre the streets thin out: an avenue every fourth line, the rest by a throw of the dice per line, and some of those stop short (a cul-de-sac, a lane)
            int pct = q < 170 ? 62 : 42;
            int n = !(by % 4) || (int)(bm_hash(7, by, wseed ^ 0xA11Au) % 100u) < pct, w = !(bx % 4) || (int)(bm_hash(bx, 7, wseed ^ 0xB22Bu) % 100u) < pct;
            if (n && (by % 4) && (int)(bm_hash(bx, by, wseed ^ 0xC0DEu) % 100u) < 20) n = 0;
            if (w && (bx % 4) && (int)(bm_hash(by, bx, wseed ^ 0xD00Du) % 100u) < 20) w = 0;
            b->road = (u8)((b->road & ~3) | n | (w << 1));
        }
        int pk = packed();
        const u8 *mix = s->kind >= ST_VILLAGE ? (pk ? mixVilP : mixVil) : (s->kind == ST_CITY && q < 64) ? (pk ? mixCoreP : mixCore) : q < 170 ? (pk ? mixMidP : mixMid) : (pk ? mixOutP : mixOut);
        b->lot = (u8)pick(b->h >> 4, mix);
        if (bm_gen >= 4) {   // PACKED fills its gaps with homes; ROOMY leaves green ones
            unsigned g2 = (b->h >> 8) % 100u;
            if (pk && (b->lot == LOT_PARK || b->lot == LOT_EMPTY || b->lot == LOT_WILD || b->lot == LOT_FARM) && g2 < 70) b->lot = (u8)(q < 170 ? (g2 < 35 ? LOT_APART : LOT_TOWN) : LOT_HOUSE);
            else if (!pk && b->lot != LOT_TOWER && b->lot != LOT_OFFICE && g2 < 22) b->lot = (u8)(g2 < 14 ? LOT_PARK : LOT_EMPTY);
        }
        if (bm_gen >= 4) {                                 // (worlds from now on) gas stations and corner stores on some empty lots and shop lots
            unsigned g = (b->h >> 20) % 100u;
            if (b->lot == LOT_EMPTY && g < 42) b->lot = (u8)(g < 24 ? LOT_GAS : LOT_CONV);
            else if (b->lot == LOT_SHOP && g < 16) b->lot = LOT_CONV;
            else if (b->lot == LOT_DINER && g < 8) b->lot = LOT_GAS;
        }
        if (b->terrain == BT_BEACH && b->lot == LOT_FARM) b->lot = LOT_PARK;
        return;
    }
    if (on_road(bx, by, 0)) b->road |= 1;
    if (on_road(bx, by, 1)) b->road |= 2;
    if(bm_gen>=9){if(b->terrain==BT_GRASS&&rural_farm_score(bx,by)&&((b->road&1)||(by+1<BM_N&&on_road(bx,by+1,0))))b->lot=LOT_FARM;}
    else if (b->terrain == BT_GRASS && (b->h % 100u) < 3) b->lot = LOT_FARM;
}
// ---- rivers and mega places ----
static u8 rvOn[NSET_MAX], rvV[NSET_MAX]; static s8 rvOff[NSET_MAX];
static void rivers_make(void) {   // some towns have a river through them: along a row (or a column) of blocks a little off the centre
    mg_cx = -1;
    for (int i = 0; i < NSET_MAX; i++) rvOn[i] = 0;
    for (int i = 0; i < nset; i++) {
        const Settle *s = &sets[i]; u32 h = bm_hash(i, 77, wseed ^ 0x71E5u);
        int ch = s->kind == ST_CITY ? 62 : s->kind == ST_TOWN ? 38 : 0;
        if ((int)(h % 100u) >= ch || s->r < 4) continue;
        int mag = 2 + (int)((h >> 9) % (u32)MIN(3, s->r - 3));
        rvOn[i] = 1; rvV[i] = (u8)((h >> 8) & 1); rvOff[i] = (s8)(((h >> 12) & 1) ? -mag : mag);
    }
}
static int river_at(int bx, int by, int si) {   // 0: no, 1: runs west-east, 2: north-south (the river belongs to town si and runs a little way out of it)
#ifdef RIVER_TEST
    if (by % 5 == 0) return 1; if (bx % 5 == 2) return 2;   // (test builds: rivers everywhere)
#endif
    for (int i = 0; i < nset; i++) if (rvOn[i] && (si == 255 || si == i)) {
        int dx = bx - sets[i].x, dy = by - sets[i].y, r = sets[i].r + 3;
        if (rvV[i]) { if (dx == rvOff[i] && ABS(dy) <= r) return 2; } else if (dy == rvOff[i] && ABS(dx) <= r) return 1;
    }
    return 0;
}
static const u8 mallMix[]  = { LOT_SHOP, 28, LOT_CAFE, 14, LOT_RESTAURANT, 10, LOT_SALON, 10, LOT_CINEMA, 12, LOT_ARCADE, 10, LOT_GYM, 6, LOT_GALLERY, 5, LOT_SPA, 5, 0, 0 };
static const u8 campusMix[] = { LOT_OFFICE, 30, LOT_TOWER, 18, LOT_SHOP, 14, LOT_HOTEL, 10, LOT_CAFE, 10, LOT_RESTAURANT, 8, LOT_GYM, 5, LOT_BAR, 5, 0, 0 };
static const u8 plazaMix[] = { LOT_TOWER, 34, LOT_OFFICE, 20, LOT_HOTEL, 16, LOT_RESTAURANT, 10, LOT_CAFE, 8, LOT_BAR, 6, LOT_GALLERY, 6, 0, 0 };
static int mega_kind(int gx, int gy, int si) {   // -1: not a group; else MK_ (a group is the 2x2 blocks from an even block)
    static int cgx = -1, cgy = -1, csi = -1, ck;
    if (mg_cx < 0) { cgx = -1; mg_cx = 0; }                // (a new world: forget the last answer)
    if (gx == cgx && gy == cgy && si == csi) return ck;
    cgx = gx; cgy = gy; csi = si; ck = -1;
    const Settle *s = &sets[si]; if (s->kind >= ST_VILLAGE) return ck;
    u32 h = bm_hash(gx, gy, wseed ^ 0x3E6Au); int k7 = -1;
    if (bm_gen >= 7) {   // (the town plan: one big place at most, in the middle of a neighbourhood, by its kind: a plaza or a campus downtown, a mall on the shopping streets, a park anywhere)
        static const u8 mk7[8] = { 0, 45 | MK_PLAZA << 6, 38 | MK_MALL << 6, 63 | MK_PARK << 6, 16 | MK_PARK << 6, 26 | MK_PARK << 6, 0, 20 | MK_PARK << 6 };   // (by NK_: how likely, of 64, and what)
        int kind = nb_kind(s, gx - s->x, gy - s->y, 0), m = mk7[kind];
        if ((int)(h & 63) >= (m & 63)) return ck;
        k7 = kind == NK_CORE && (h & 0x100) ? MK_CAMPUS : m >> 6;
    } else if ((int)(h % 100u) >= (s->kind == ST_CITY ? (packed() ? 11 : 26) : (packed() ? 6 : 16))) return ck;
    for (int k = 0; k < 4; k++) {
        int x = gx + (k & 1), y = gy + (k >> 1); BInfo t; bm_block0(x, y, &t);
        if (t.set != si || t.terrain == BT_SEA || landmark(s, x - s->x, y - s->y) >= 0 || river_at(x, y, si)) return ck;
    }
    if(bm_gen>=9){
        /* A plaza may absorb local internal streets, never a regional
         * road or a perimeter connection needed to get around the site. */
        for(int q=0;q<2;q++){
            if(on_road(gx+1,gy+q,1)||on_road(gx+q,gy+1,0))return ck;
            BInfo a,b,c,d;
            bm_block0(gx+q,gy,&a);bm_block0(gx+q,gy+2,&b);
            bm_block0(gx,gy+q,&c);bm_block0(gx+2,gy+q,&d);
            if(!(a.road&1)||!(b.road&1)||!(c.road&2)||!(d.road&2))return ck;
        }
    }
    if (k7 >= 0) return ck = k7;
    int k = (int)((h >> 8) % 100u);
    ck = s->kind == ST_CITY ? (packed() ? (k < 8 ? MK_PARK : k < 40 ? MK_MALL : k < 68 ? MK_PLAZA : MK_CAMPUS) : (k < 50 ? MK_PARK : k < 66 ? MK_MALL : k < 82 ? MK_PLAZA : MK_CAMPUS)) : (k < 50 ? MK_PARK : MK_MALL);
    return ck;
}
static void bm_block1(int bx, int by, BInfo *b);
void bm_block(int bx, int by, BInfo *b) {
    bm_block1(bx, by, b);
    /* v9 decides plaza membership from base street edges alone. Add
     * turning heads afterwards, once both sides have their final edges.
     * This avoids re-entering mega_kind while its one-entry cache is
     * being populated. Preserve legacy worlds' generation rules. */
    if(bm_gen>=9&&b->set!=255&&b->terrain!=BT_SEA&&!(b->road&BR_MEGA)&&!(b->road&3)){
        BInfo q;bm_block1(bx-1,by,&q);
        if(rd_real(&q)&1)b->road|=4;
        else {bm_block1(bx,by-1,&q);if(rd_real(&q)&2)b->road|=4;}
    }
    /* Only generated ordinary building lots need this rule. Don't erase
     * a user's explicit land-use edit; fields, parks and courts stay open. */
    if(bm_gen>=9&&b->set!=255&&b->terrain!=BT_SEA&&!(b->road&BR_MEGA)&&
       b->lot!=LOT_WILD&&b->lot!=LOT_PARK&&b->lot!=LOT_SQUARE&&b->lot!=LOT_SKATE&&b->lot!=LOT_EMPTY&&b->lot!=LOT_FARM&&b->lot!=LOT_RIVER&&!(rd_real(b)&1)){
        BInfo south;bm_block1(bx,by+1,&south);
        if(!(rd_real(&south)&1))b->lot=(u8)((b->h&3)?LOT_PARK:LOT_WILD);
    }
    if (!ov_live || !ov_n) return;
    int i = ov_find(bx, by, 0); if (i < 0 || !OV_F(&ov[i])) return;
    const OvE *e = &ov[i]; int f = (int)OV_F(e), st = (int)(OV_S(e) == 63 ? 255 : OV_S(e));
    if (f & BO_TERR) { b->set = (u8)st; if (st != 255) b->road |= 3; else { b->road &= (u8)~3; b->lot = LOT_WILD; b->road &= (u8)~BR_MEGA; } }
    if (f & BO_LOT) { b->lot = (u8)OV_L(e); b->road &= (u8)~(BR_MEGA | 0x70 | 0xC0); }
    if (f & BO_ROAD) b->road = (u8)((b->road & ~3) | (int)OV_R(e));
    if (b->terrain == BT_SEA) { b->lot = LOT_WILD; b->set = 255; b->road &= 3; }
}
static void bm_block1(int bx, int by, BInfo *b) {
    bm_block0(bx, by, b);
    if (b->terrain == BT_SEA || bm_gen < 4) return;   // (rivers and mega places: worlds made from this version on)
    int rv = river_at(bx, by, b->set);
    if (rv) { b->lot = LOT_RIVER; if (rv == 2) b->road |= BR_MEGA; else b->road &= (u8)~BR_MEGA; return; }
    if (b->set == 255) return;
    int gx = bx & ~1, gy = by & ~1, part = (bx & 1) | ((by & 1) << 1);
    if (bm_gen >= 7) {   // (the town plan: the middle four blocks of a neighbourhood)
        const Settle *s = &sets[b->set]; int i = (bx - s->x) & 3, j = (by - s->y) & 3;
        if (!((i ^ (i >> 1)) & (j ^ (j >> 1)) & 1)) return;
        part = (i >> 1) | (j & 2); gx = bx - (i >> 1); gy = by - (j >> 1);
    } else if (b->lot == LOT_WILD) return;
    int k = mega_kind(gx, gy, b->set);
    if (k < 0) return;
    b->road = (u8)((b->road & (bm_gen >= 8 ? 3 : 7)) | BR_MEGA | (part << 4) | (k << 6));   // (version 8: no turning head inside a big place)
    b->lot = (u8)(k == MK_PARK ? LOT_PARK : pick(b->h >> 4, k == MK_MALL ? mallMix : k == MK_CAMPUS ? campusMix : plazaMix));
    if (k == MK_MALL && part == 0) b->lot = LOT_SHOP;
}
/* Derive trails from unbuilt wilderness without changing the saved lot map.
 * Opposite boundaries use the same hash, height and road predicate. */
static int trail_land(const BInfo *b){
    return b->set==255&&b->lot==LOT_WILD&&(b->terrain==BT_GRASS||b->terrain==BT_FOREST||b->terrain==BT_ROCKY);
}
void bm_trail_plan(int bx,int by,const BInfo *b,BoreTrail *out){
    memset(out,0,sizeof *out);
    if(bm_gen<8||bx<0||by<0||bx>=BM_N||by>=BM_N||!trail_land(b))return;
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    uint32_t edge[4];unsigned links=0,roadlinks=0;
    int h=bm_hill(bx,by),summit=h>=TRAIL_HIGH*2;
    for(int d=0;d<4;d++){
        int x=bx+dx[d],y=by+dy[d];
        edge[d]=bm_hash(bx+(d==TRAIL_E),by+(d==TRAIL_S),wseed^((d&1)?0x42FA17u:0x7BD903u));
        if(x<0||y<0||x>=BM_N||y>=BM_N){summit=0;continue;}
        BInfo near;bm_block(x,y,&near);
        int nh=bm_hill(x,y);
        if(nh>=h)summit=0;
        int a=bm_gen>=9?rd_real(b):b->road,n=bm_gen>=9?rd_real(&near):near.road;
        int road=d==TRAIL_N?(a&1):d==TRAIL_W?(a&2):d==TRAIL_S?(n&1):(n&2);
        if(road){links|=1u<<d;roadlinks|=1u<<d;}
        else if(trail_land(&near)&&bore_trail_join(h,nh,edge[d]))links|=1u<<d;
    }
    bore_trail_build(out,links,summit?TRAIL_SUMMIT:roadlinks?TRAIL_HEAD:TRAIL_WALK,b->h,edge);
}
const char *bm_trail_label(int kind){
    return kind==TRAIL_SUMMIT?"SUMMIT LOOKOUT":kind==TRAIL_HEAD?"TRAILHEAD":kind==TRAIL_WALK?"HIKING TRAIL":0;
}
// ---- the town plan's answers for the ones that build and draw a lot (bigmap.h) ----
int bm_nb(int bx, int by) {
    BInfo b; if (bm_gen < 7) return NK_NONE;
    bm_block(bx, by, &b); if (b.set == 255) return NK_NONE;
    const Settle *s = &sets[b.set]; return nb_kind(s, bx - s->x, by - s->y, 0);
}
// A neighbourhood's name for the map screens: a word and a kind's ending ("MAPLE HEIGHTS", "OLD TOWN"), from the neighbourhood's own dice (0: not a planned town)
const char *bm_nb_name(int bx, int by, char *out) {
    static const char *const wd[16] = { "MAPLE", "OAK", "CEDAR", "WILLOW", "BIRCH", "ASPEN", "ELM", "PINE", "HOLLY", "IVY", "LARK", "ROBIN", "FOX", "HAZEL", "CLOVER", "POPPY" };
    static const char *const en[8][4] = { { "", "", "", "" }, { "DOWNTOWN", "MIDTOWN", "CITY CENTRE", "UPTOWN" }, { "MARKET", "HIGH STREET", "THE SHOPS", "BAZAAR" }, { "CIVIC CENTRE", "PARKSIDE", "SCHOOL ROW", "THE GREEN" },
        { "TERRACES", "OLD TOWN", "THE ROWS", "MEWS" }, { "HEIGHTS", "GROVE", "MEADOWS", "GARDENS" }, { "MANOR", "ESTATES", "HALL", "COURT" }, { "FARMS", "FIELDS", "WOODS", "COMMON" } };
    BInfo b; u32 nh; if (bm_gen < 7) return 0;
    bm_block(bx, by, &b); if (b.set == 255) return 0;
    const Settle *s = &sets[b.set]; int k = nb_kind(s, bx - s->x, by - s->y, &nh) & 7, e = (int)((nh >> 24) & 3);
    if (k == NK_CORE || k == NK_MAIN || k == NK_CIVIC) strcpy(out, en[k][e]);
    else { strcpy(out, wd[(nh >> 20) & 15]); strcat(out, " "); strcat(out, en[k][e]); }
    return out;
}
static int g7_face(int bx, int by, const BInfo *b) {
    /* A country farm has its own barn and gate even off the town street grid.
     * Match the legacy console lot and bm_lot_foot, not a town's empty field. */
    if(bm_gen<9&&b->set==255&&b->lot==LOT_FARM)return LF_SOUTH;
    BInfo t;
    if (b->lot != LOT_RIVER && (b->road & BR_MEGA) && !(BR_PART(b->road) & 2)) return LF_SOUTH;   // (the back row of a big place opens onto its court)
    bm_block(bx, by + 1, &t);
    if(bm_gen>=9)return (rd_real(&t)&1)?LF_SOUTH:(rd_real(b)&1)?LF_NORTH:LF_NONE;
    return (t.road & 1) ? LF_SOUTH : (b->road & 1) ? LF_NORTH : LF_NONE;
}
int bm_lot_face(int bx, int by) { BInfo b; if (bm_gen < 7) return LF_SOUTH; bm_block(bx, by, &b); return g7_face(bx, by, &b); }
// A lot is planned looking at it from its street: u across (0 the lot's west column), t back from the street (0 the row at the street's edge).
static void g7_rect(u8 *r, int a, int b, int ta, int tb, int M, int north) {   // that rectangle as block tiles (x0, y0, x1, y1): mirrored (M: the last column plus the first) and turned for the facing
    if (M) { int t = M - b; b = M - a; a = t; }
    r[0] = (u8)(BM_LOT0 + a); r[2] = (u8)(BM_LOT0 + b);
    if (north) { r[1] = (u8)(BM_LOT0 + ta); r[3] = (u8)(BM_LOT0 + tb); } else { r[1] = (u8)(BM_BLK - 1 - tb); r[3] = (u8)(BM_BLK - 1 - ta); }
}
void bm_lot_plan(int bx, int by, const BInfo *b, LotPlan *p) {
    // by HT_: the body's width and depth, its ways (1: a tile wider by the dice, 2: a tile deeper, 8: the driveway runs up to its garage end, 16: no driveway;
    // otherwise the driveway is beside the house), the door's place along the front (0: the middle), how far its wing reaches past the body
    static const u8 ht[8][5] = { { 0 }, { 8, 7, 3, 0, 0 }, { 11, 5, 11, 4, 0 }, { 8, 7, 8, 5, 3 }, { 9, 7, 3, 6, 0 }, { 9, 8, 0, 0, 0 }, { 7, 9, 16, 0, 6 }, { 11, 8, 19, 0, 0 } };
    static const u8 yd[8] = { 2 | 2 << 4, 1 | 1 << 4, 1 | 1 << 4, 1 | 1 << 4, 1 | 1 << 4, 3, 3 | 1 << 4, 3 };   // by NK_: the front yard's least depth, and how much of the wave (0 1 2 1 along the street) it takes (a shift)
    int dx = bx, dy = by, kind = NK_NONE, ty; u32 nh = 0, h = b->h;
    memset(p, 0, sizeof *p); p->face = LF_SOUTH;
    if (bm_gen >= 7) {
        p->face = (u8)g7_face(bx, by, b);
        if (b->set != 255) { const Settle *s = &sets[b->set]; dx -= s->x; dy -= s->y; kind = nb_kind(s, dx, dy, &nh); }
    }
    dx += 1024; dy += 1024;                                        // (the steps along and across the streets: never negative)
    if (b->lot == LOT_COTTAGE) ty = HT_COMPACT; else if (b->lot == LOT_TWO) ty = HT_TWO; else if (b->lot == LOT_TOWN) ty = HT_TERRACE;
    else if (b->lot != LOT_HOUSE) return;
    else if (bm_gen < 7) ty = ((h >> 24) & 3) ? HT_BOX : HT_MANSION;   // (an older world's: one in four is a mansion)
    else ty = kind == NK_ESTATE ? HT_MANSION : HT_RANCH + (dx + dy) % 3;   // a ranch, an L, a box, a ranch ... along the street
    const u8 *T = ht[ty];
    int north = p->face == LF_NORTH, um = (b->road >> 1) & 1;      // (um: a street down the block's left: the lot's first column is its pavement)
    int w = T[0] + (int)(T[2] & 1 & (h >> 3)), d = T[1] + (int)((T[2] >> 1) & 1 & (h >> 5));
    if (ty == HT_TERRACE) w -= um;
    int x = (dx + 2 * (dy + !north)) & 3, f = (yd[kind] & 15) + ((x == 3 ? 1 : x) >> (yd[kind] >> 4));   // the yard: a slow wave along the street, the same on both its sides
    if (bm_gen >= 7 && kind != NK_ESTATE && ((h >> 23) & 1)) f++;   // (version 7: some houses a row further back, so a street's fronts are not a straight line)
    if (f + d > 12) f = 12 - d;                                    // (the lot is 13 deep, and its last row stays clear)
    int tw = w + T[4], beside = !(T[2] & 24), lim = beside ? 11 : 13, u0 = um + (lim - um - tw) / 2, u1;
    if (bm_gen >= 7 && ty != HT_TERRACE) { u0 += (int)((h >> 20) % 5u) - 2; u0 = CLAMP(u0, um, lim - tw); }   // (the house is not always in the lot's middle: up to two tiles either way where there is room)
    u1 = u0 + w - 1;
    int mir = (dx ^ dy) & 1, M = mir ? 12 + um : 0, du = u0 + (T[3] ? T[3] : w / 2), dv = (T[2] & 16) ? -1 : beside ? 11 : u0 + tw - 3;
    p->type = (u8)ty; p->yard = (u8)f; p->mir = (u8)mir;
    p->roof = (u8)((dx + 2 * dy) % 3); p->pal = (u8)((nh >> 12) & 7); p->wall = (u8)(((dx + 1) >> 1) & 1); p->rcol = (u8)((dx >> 1) & 1);
    g7_rect(&p->x0, u0, u1, f, f + d - 1, M, north);
    if (T[4]) g7_rect(&p->wx0, u1, u1 + T[4], f + (ty == HT_L ? 2 : 0), f + d - 1, M, north);
    p->dy = north ? p->y0 : p->y1;
    p->dx = (u8)(BM_LOT0 + (mir ? M - du : du));
    if (ty == HT_TERRACE) p->d2x = (u8)(BM_LOT0 + (mir ? M - 9 : 9));
    if (dv >= 0) p->drv = (u8)(BM_LOT0 + (mir ? M - dv - 1 : dv));
}
// ---- the building on a lot, for every map, model and far view (each lot kind's walls as its generator in src/lots.inc builds them: lot tiles x0 y0 x1 y1, facing south) ----
COLD int bm_lot_home(int bx, int by, const BInfo *b, LotPlan *p) {
    if (b->lot != LOT_HOUSE && b->lot != LOT_COTTAGE && b->lot != LOT_TOWN && b->lot != LOT_TWO) return 0;
    if (bm_gen >= 7 && b->set != 255 && b->terrain != BT_SEA) { bm_lot_plan(bx, by, b, p); return p->type != 0; }
    unsigned h = b->h; int lx = BM_LOT0, ly = BM_LOT0;   // (an older world's homes, and any home outside a planned town: city_house, city_cottage, city_town, city_two)
    memset(p, 0, sizeof *p); p->face = LF_SOUTH;
    if (b->lot == LOT_HOUSE) {
        int grand = ((h >> 24) & 3) == 0, sz = (int)((h >> 26) & 15);
        int w = grand ? (sz == 0 ? 13 : sz < 5 ? 11 : sz < 9 ? 12 : 13) : 9 + (int)((h >> 3) % 4), hh = grand ? (sz == 0 ? 12 : sz < 5 ? 10 : 11) : 8 + (int)((h >> 5) % 3);
        int hx = lx + (13 - w) / 2, hy = grand ? ly : ly + 1 + (int)((h >> 7) % 2);
        if (!grand && hy + hh - 1 > ly + 10) hy = ly + 11 - hh;
        p->type = grand ? HT_MANSION : HT_BOX; p->x0 = (u8)hx; p->y0 = (u8)hy; p->x1 = (u8)(hx + w - 1); p->y1 = (u8)(hy + hh - 1);
        p->dx = (u8)(grand ? hx + w / 2 + (int)((h >> 20) % 3u) - 1 : hx + 2 + (int)((h >> 20) % (unsigned)(w - 4)));
    } else if (b->lot == LOT_COTTAGE) {
        int w = 8 + (int)((h >> 4) & 1), hh = 7 + (int)((h >> 5) & 1), hx = lx + 2 + (int)((h >> 6) & 1), hy = ly + 2 + (int)((h >> 7) & 1);
        if ((h >> 8) & 1) hy = ly + 11 - hh;
        p->type = HT_COMPACT; p->x0 = (u8)hx; p->y0 = (u8)hy; p->x1 = (u8)(hx + w - 1); p->y1 = (u8)(hy + hh - 1); p->dx = (u8)(hx + w / 2);
    } else if (b->lot == LOT_TOWN) {
        p->type = HT_TERRACE; p->x0 = (u8)lx; p->y0 = (u8)(ly + 1); p->x1 = (u8)(lx + 6); p->y1 = (u8)(ly + 9);
        p->wx0 = (u8)(lx + 6); p->wy0 = p->y0; p->wx1 = (u8)(lx + 12); p->wy1 = p->y1; p->dx = (u8)(lx + 3); p->d2x = (u8)(lx + 9);
    } else { p->type = HT_TWO; p->x0 = (u8)(lx + 2); p->y0 = (u8)(ly + 1); p->x1 = (u8)(lx + 10); p->y1 = (u8)(ly + 8); p->dx = (u8)(lx + 6); }
    p->dy = p->y1; p->yard = (u8)(BM_BLK - 1 - p->y1); p->roof = (u8)((h >> 9) % 3); p->pal = 255;   // (pal 255: no neighbourhood's colours)
    return 1;
}
COLD int bm_lot_foot(int bx, int by, const BInfo *b, u8 *f, LotPlan *pp) {
    LotPlan p0, *p = pp ? pp : &p0; f[4] = 0;
    if (bm_lot_home(bx, by, b, p)) {
        f[0] = p->x0; f[1] = p->y0; f[2] = p->x1; f[3] = p->y1; f[4] = 1;
        if (p->wx1) { if (p->wx0 < f[0]) f[0] = p->wx0; if (p->wx1 > f[2]) f[2] = p->wx1; if (p->type == HT_TERRACE) { if (p->wy0 < f[1]) f[1] = p->wy0; if (p->wy1 > f[3]) f[3] = p->wy1; } }
        return 1;
    }
    int g7 = bm_gen >= 7 && b->terrain != BT_SEA && (b->set != 255 || (bm_gen>=9&&b->lot==LOT_FARM));
    if (g7) bm_lot_plan(bx, by, b, p); else { memset(p, 0, sizeof *p); p->face = LF_SOUTH; }
    if (b->lot >= LOT_N || !bore_lot_footprints[b->lot][2]) return 0;
    if (g7 && b->lot == LOT_FARM && p->face == LF_NONE) return 0;   // (a field: crops and hedgerows, no barn)
    for (int i = 0; i < 4; i++) f[i] = (u8)(bore_lot_footprints[b->lot][i] + BM_LOT0);
    if (g7 && p->face == LF_NORTH && !(b->road & BR_MEGA)) { u8 a = (u8)(2 * BM_LOT0 + 12 - f[3]), c = (u8)(2 * BM_LOT0 + 12 - f[1]); f[1] = a; f[3] = c; }   // (a lot that faces north is built looking south, then turned over: rows 5 .. 17)
    return 1;
}
int bm_storeys(const BInfo *b) {
    if (b->lot == LOT_TWO) return 2;
    if (b->lot == LOT_APART) return b->set != 255 && sets[b->set].kind == ST_CITY && (b->h >> 27) < 20 ? 3 + (int)((b->h >> 12) % (bm_gen >= 4 ? 4u : 3u)) : 2 + (int)((b->h >> 12) & 1);
    if (b->lot == LOT_TOWER) return bm_gen >= 4 ? 3 + (int)((b->h >> 12) % (b->set != 255 && sets[b->set].kind == ST_CITY ? 4u : 3u)) : 3 + (int)((b->h >> 12) % 3u);   // (a city's go up to six)
    if (b->lot == LOT_HOTEL) return bm_gen >= 4 ? 3 + (int)((b->h >> 12) % 3u) : 3 + (int)((b->h >> 12) & 1);
    return 1;
}
int bm_units(const BInfo *b) {
    switch (b->lot) { case LOT_TOWN: return 2; case LOT_HOUSE: case LOT_COTTAGE: case LOT_TWO: return 1; case LOT_APART: return 2 * bm_storeys(b); default: return 0; }
}
int bm_is_place(int lot) { return (lot >= LOT_SHOP && lot <= LOT_SKATE) || (lot >= LOT_CAFE && lot <= LOT_CONV) || lot == LOT_SPACE || lot == LOT_OBS; }
static const char *const lotNm[LOT_N] = { "OPEN COUNTRY", "HOUSE", "COTTAGE", "TOWNHOUSES", "TWO-STOREY", "FLATS", "SHOP", "DINER", "GYM", "OFFICE", "INN",
                                          "POOL", "SCHOOL", "ARCADE", "OFFICE TOWER", "HOTEL", "PARK", "TOWN SQUARE", "SKATE PLAZA", "EMPTY LOT", "FARM",
                                          "CAFE", "BAR", "CINEMA", "SALON", "RESTAURANT", "CLINIC", "LIBRARY", "SPA", "GALLERY", "GAS STATION", "CONVENIENCE", "RIVER", "SPACE CENTRE", "OBSERVATORY" };
const char *bm_lot_name(int lot) { return lotNm[lot % LOT_N]; }

static const char *const stNm[24] = { "MAIN", "ELM", "OAK", "PINE", "MAPLE", "BIRCH", "CEDAR", "ASH", "WILLOW", "LAKE", "HILL", "PARK",
                                      "MILL", "CHURCH", "BRIDGE", "RIVER", "SPRING", "MARKET", "HIGH", "STATION", "DIPPER", "MOSS", "BORE", "YAWN" };
static const char *const stSf[4] = { " ST", " AVE", " RD", " LN" };
static const char *const stSf8[4] = { " ST", " RD", " LN", " WAY" };
const char *bm_street_line(int set, int vert, int bx, int by, char *out) {   // version 8: the name of the street along the top (vert 0) or down the left (vert 1) of block (bx, by): one name a street line, an avenue that steps a block aside keeps its own
    const Settle *s = &sets[set]; int dx = bx - s->x, dy = by - s->y, u = vert ? dy : dx, w = vert ? dx : dy, m = (w + 1) >> 2, r = w - 4 * m;
    if ((r == -1 || r == 1) && g8_av(s, vert, m, u >> 2) == r) w = 4 * m;
    u32 h = bm_hash(w, set * 2 + vert, wseed ^ 0x57EEu);
    strcpy(out, stNm[h % 24u]); strcat(out, !(w & 3) ? ((h >> 8) & 1 ? " AVE" : " BLVD") : stSf8[(h >> 8) & 3]);
    return out;
}
static int rd_real(const BInfo *b) { int rd = b->road & 3; if (b->lot != LOT_RIVER && (b->road & BR_MEGA)) { int p = BR_PART(b->road); if (p & 1) rd &= ~2; if (p & 2) rd &= ~1; } return rd; }
int bm_junction(int bx, int by, char *hn, char *vn) {   // version 8: the streets that meet at block (bx, by)'s north-west corner (1: one along x, 2: one along y), their names into hn and vn (18 bytes each)
    BInfo c, w, n; int k = 0; if (bm_gen < 8) return 0;
    bm_block(bx, by, &c); if (c.set == 255 || c.terrain == BT_SEA) return 0;
    bm_block(bx - 1, by, &w); bm_block(bx, by - 1, &n);
    int rc = rd_real(&c), rw = w.set == c.set && w.terrain != BT_SEA ? rd_real(&w) : 0, rn = n.set == c.set && n.terrain != BT_SEA ? rd_real(&n) : 0;
    if ((rc | rw) & 1) { bm_street_line(c.set, 0, (rc & 1) ? bx : bx - 1, by, hn); k |= 1; }
    if ((rc | rn) & 2) { bm_street_line(c.set, 1, bx, (rc & 2) ? by : by - 1, vn); k |= 2; }
    return k;
}
const char *bm_street(int set, int bx, int by, int unit, char *out) {
    int sx = set < nset ? sets[set].x : 0, sy = set < nset ? sets[set].y : 0;
    int num = 100 + ((bx - sx + 64) & 127) * 4 + unit * 2;
    if (bm_gen >= 8 && set < nset) { char nm[20]; bm_street_line(set, 0, bx, by + (bm_lot_face(bx, by) == LF_SOUTH), nm); sprintf(out, "%d %s", num, nm); return out; }   // (version 8: the street the lot fronts, the one its sign says)
    u32 h = bm_hash(by - sy, set, wseed ^ 0x57EEu);
    sprintf(out, "%d %s%s", num, stNm[h % 24u], stSf[(h >> 8) & 3]);
    return out;
}
const char *bm_place_name(int lot, u32 h, char *out) {
    static const char *const shop[5][4] = { { "BOREMART", "MOSS MARKET", "YAWN-MART", "DIXIE'S DELI" }, { "SNOOZ & SONS", "THREADBARE", "DRESSED TO SNOOZE", "THE CLOTHES LINE" },
        { "GAME BARN", "PLAY PIT", "QUICK BUY", "LEVEL UP" }, { "BYTE BARN", "GADGET GARAGE", "BLEEP & BLOOP", "ZAP ELECTRONICS" }, { "SPIN CITY", "THE CORNER SHOP", "GROOVE BIN", "BIG BUY" } };   // (by kind: places.c)
    static const char *const diner[6] = { "THE DIPPER DINER", "GREASY SPOON", "ROUTE 9 DINER", "MOM'S KITCHEN", "THE NOODLE BAR", "PANCAKE PALACE" };
    static const char *const gym[4] = { "IRON BORE GYM", "FLEX ZONE", "PUMP HOUSE", "SWEAT SHOP" };
    static const char *const off[6] = { "BORECORP", "DULLTECH", "GREYBOX LTD", "SNOOZE INSURANCE", "PAPER & CO", "BEIGE BANK" };
    static const char *const inn[4] = { "THE SLEEPY INN", "DOZE MOTEL", "THE YAWNING LION", "NAPTIME HOTEL" };
    static const char *const pool[3] = { "COMMUNITY POOL", "SPLASH ZONE", "THE LIDO" };
    static const char *const sch[3] = { "BORE HIGH", "DIPPER ELEMENTARY", "MOSS ACADEMY" };
    static const char *const arc[3] = { "PIXEL PALACE", "GAME ZONE", "8-BIT ALLEY" };
    static const char *const park[6] = { "ELM PARK", "MOSS GARDENS", "DIPPER GREEN", "QUIET PARK", "THE COMMONS", "NAPPER'S FIELD" };
    static const char *const cafe[6] = { "THE DAILY GRIND", "BEAN THERE", "THE DOZY BEAN", "CAFE MOSS", "PERK UP", "THE SLEEPY CUP" };
    static const char *const bar[6] = { "THE YAWNING DOG", "LAST ORDERS", "THE NIGHT OWL", "BORE'S TAVERN", "THE LOCAL", "DIPPER'S PUB" };
    static const char *const cin[4] = { "THE ROXY", "BORE CINEMA", "STARLIGHT", "THE BIJOU" };
    static const char *const sal[4] = { "SNIP SNAP", "CURL UP & DYE", "THE MANE EVENT", "SHEAR BLISS" };
    static const char *const res[6] = { "CHEZ BORE", "THE GOLDEN SPOON", "LA SNOOZA", "THE SILVER FORK", "MOSS & THYME", "DINE O'CLOCK" };
    static const char *const cli[4] = { "BORE GENERAL", "MOSS MEDICAL", "DIPPER CLINIC", "WELLNESS CENTRE" };
    static const char *const lib[3] = { "BORE LIBRARY", "THE READING ROOM", "MOSS LIBRARY" };
    static const char *const spa[4] = { "SERENITY SPA", "THE STEAM ROOM", "ZEN DEN", "BLISS SPA" };
    static const char *const gas[5] = { "BORE-O-GAS", "SPEEDWAY FUEL", "FILL N' GO", "DIPPER OIL", "MOSS PETROL" };
    static const char *const cv[5] = { "QUICK STOP", "24/7 MART", "CORNER STORE", "HANDY MART", "LITTLE BORE" };
    static const char *const gal[4] = { "THE GREY GALLERY", "MOSS MODERN", "BEIGE ART HOUSE", "DIPPER MUSEUM" };
    static const char *const spc[4] = { "STAR HARBOUR SPACE CENTRE", "THE LAUNCH COMPLEX", "ORBIT CONTROL", "CAPE BOREAL CENTRE" }, *const obsn[4] = { "THE GRAND OBSERVATORY", "STARGAZER HALL", "DEEP SKY OBSERVATORY", "THE DOME" };
    const char *s;
    switch (lot) {
        case LOT_SPACE: s = spc[h % 4u]; break; case LOT_OBS: s = obsn[h % 4u]; break;
        case LOT_SHOP: s = shop[(h >> 8) % 5u][h % 4u]; break;   case LOT_DINER: s = diner[h % 6u]; break; case LOT_GYM: s = gym[h % 4u]; break;
        case LOT_OFFICE: s = off[h % 6u]; break;  case LOT_INN: s = inn[h % 4u]; break;     case LOT_POOL: s = pool[h % 3u]; break;
        case LOT_SCHOOL: s = sch[h % 3u]; break;  case LOT_ARCADE: s = arc[h % 3u]; break;  case LOT_PARK: s = park[h % 6u]; break;
        case LOT_TOWER: s = off[(h >> 3) % 6u]; break; case LOT_HOTEL: s = inn[(h >> 2) % 4u]; break;
        case LOT_CAFE: s = cafe[h % 6u]; break;   case LOT_BAR: s = bar[h % 6u]; break;     case LOT_CINEMA: s = cin[h % 4u]; break;
        case LOT_SALON: s = sal[h % 4u]; break;   case LOT_RESTAURANT: s = res[h % 6u]; break; case LOT_CLINIC: s = cli[h % 4u]; break;
        case LOT_LIBRARY: s = lib[h % 3u]; break; case LOT_SPA: s = spa[h % 4u]; break;     case LOT_GALLERY: s = gal[h % 4u]; break;
        case LOT_GAS: s = gas[h % 5u]; break;     case LOT_CONV: s = cv[h % 5u]; break;
        default: s = bm_lot_name(lot); break;
    }
    strcpy(out, s);
    return out;
}
