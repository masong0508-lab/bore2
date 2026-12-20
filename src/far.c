// far: see far.h
#include "render_cache_compact.h"
#include "far.h"
#include "gfx.h"
#include "world.h"
#include "bigmap.h"
#include "house_footprint.h"
#include "house_shape.h"
#include "roof_profile.h"
#include "world_stream_models.h"
#include "world_surface.h"
#include "far_land_cache.h"
#include "ground_patch.h"
#include "frame_render_policy.h"
#include "atlas.h"

#ifndef FAR_VIEW0
#define FAR_VIEW0 3
#endif
int far_lite;                               // the speed helper's LITE far view: the ground and the buildings, no streets, no trees, the buildings flat from 100 m
int far_view = FAR_VIEW0, far_trees = 2, far_detail = 2, far_haze = 1, far_prims;
int far_hb[3], far_np[3], far_nclip, far_ncone, far_nquad, far_hb_win, far_hb_win0;   // (test readouts: land, buildings, trees)
static const short view_m[6] = { 0, 250, 500, 1000, 1500, 2000 };
int world_gh_lot(int x, int z);
int far_metres(void) { return view_m[CLAMP(far_view, 0, 5)]; }
static int far_reach_u;                    // how far (world units) the last frame's far pass could show anything: set by far_setup
int far_reach_m(void);                     // that in metres; -1 when the far view was not drawn (the options screen tells you)
#define M2U(m) ((m) * 213)                  // metres to world units (a tile, 256 units, is 1.2 m)
#define ZN 4                                // the near plane, in 1/16 units (64 world units)
#define GB 3                                // the guard band: the view's edges pushed out 3x (screen coordinates stay inside +-1023)

// ================================================================== the ordering table: the ground first, then back to front
static inline int far_slot(int zw){
    return render_world_depth_slot(zw/4,OT_SHIFT,OT_NEAR,OT_FAR_LAST);
}
static inline int face_slot(int sum,int vertices,int original){
    if(original>=OT_GROUND_WIN)return original; // terrain has its own ordered layer
    return render_world_depth_slot(render_proxy_depth(sum,vertices),OT_SHIFT,OT_NEAR,OT_FAR_LAST);
}
static inline u32 *pk(int words) { return (u32 *)gfx_alloc((words + 1) * 4); }
static inline void lk(u32 *p, int words, int slot) { u32 *o = gfx_ot() + slot; p[0] = ((u32)words << 24) | (*o & 0xffffff); *o = (u32)p & 0xffffff; far_prims++; }
#define FXY(x, y) (((u32)(u16)(s16)(y) << 16) | (u16)(s16)(x))

// ================================================================== the far world's own scale
static VECTOR feye;                         // the eye (local units)
static int fwx0, fwy0;                      // the window's corner in world tiles
typedef struct { short sx, sy; int z; int vx, vy, vz; } FV;   // screen; depth (world units); view space (1/16 units)
static void far_gte(void) {                 // the camera's turn without its move: points go in as (point - eye) / 16
    MATRIX m = cam.view; m.t[0] = m.t[1] = m.t[2] = 0;
    GTE_FENCE(); gte_SetRotMatrix(&m); gte_SetTransMatrix(&m);
}
static inline short sc16(int d) { d >>= 4; return (short)CLAMP(d, -32000, 32000); }
static void fxf(int x, int y, int z, FV *o) {
    SVECTOR v SVEC_ALIGN; v.vx = sc16(x - feye.vx); v.vy = sc16(y - feye.vy); v.vz = sc16(z - feye.vz); v.pad = 0;
    GTE_FENCE(); gte_ldv0(&v); gte_rtps();
    u32 sxy; int sz; VECTOR mac;
    gte_stsxy(&sxy); gte_stsz(&sz); gte_stlvnl(&mac);
    o->sx = (short)(sxy & 0xffff); o->sy = (short)(sxy >> 16); o->z = sz << 4;
    o->vx = mac.vx; o->vy = mac.vy; o->vz = mac.vz;
    /* Scaling positions down does not scale the GTE's H/Z divide limit.
     * Below H/2 the hardware XY contracts toward the screen centre, even
     * though the same unscaled world corner projects normally. Keep local
     * ground, proxy walls and billboard anchors in the world camera lens. */
    if (o->vz >= ZN && o->vz * 2 <= gfx_focal) {
        o->sx = (short)CLAMP(CENTER_X + gfx_focal * o->vx / o->vz, -1024, 1023);
        o->sy = (short)CLAMP(CENTER_Y + gfx_focal * o->vy / o->vz, -1024, 1023);
    }
}
static inline int fv_in(const FV *v) { return v->vz >= ZN && ABS(v->vx) <= GB * v->vz && ABS(v->vy) <= GB * v->vz; }

// ---- the haze: colours fade into the horizon's with distance ----
static int hz_r, hz_g, hz_b, hz_d0, hz_span, hz_max, hz_inv;
static inline int haze_f(int zw) {          // 0 .. hz_max (of 256)
    if (zw <= hz_d0 || !hz_max) return 0;
    int f = ((zw - hz_d0) >> 4) * hz_inv >> 12; return MIN(f, hz_max);
}
static inline u32 hazed(int r, int g, int b, int f) {
    r += ((hz_r - r) * f) >> 8; g += ((hz_g - g) * f) >> 8; b += ((hz_b - b) * f) >> 8;
    return (u32)CLAMP(r, 0, 255) | ((u32)CLAMP(g, 0, 255) << 8) | ((u32)CLAMP(b, 0, 255) << 16);
}

u32 far_haze_col(u32 col, int zw) {   // a colour (r | g << 8 | b << 16) faded into the haze at that depth (world units): for the map's own ground
    int f = haze_f(zw); if (!f) return col;
    return hazed(col & 255, (col >> 8) & 255, (col >> 16) & 255, f);
}

// ================================================================== clipping (big ground pieces near the eye)
typedef struct { int x, y, z, r, g, b; } CV;
static inline int pdist(const CV *v,int k){
    return k==0?v->z-ZN:render_screen_plane(v->x,v->y,v->z,gfx_focal,CENTER_X,CENTER_Y,SCREEN_W,SCREEN_H,k);
}
static inline int fv_screen_safe(const FV *v){
    // Centred projection: the nearer of each opposing pair of planes
    // determines the result. Keep the same guard band as clipping.
    _Static_assert(CENTER_X*2==SCREEN_W && CENTER_Y*2==SCREEN_H,"centred viewport");
    return v->vz>=ZN &&
        render_screen_plane(-ABS(v->vx),0,v->vz,gfx_focal,CENTER_X,CENTER_Y,SCREEN_W,SCREEN_H,1)>=0 &&
        render_screen_plane(0,-ABS(v->vy),v->vz,gfx_focal,CENTER_X,CENTER_Y,SCREEN_W,SCREEN_H,3)>=0;
}
static int near_mix(int a,int b,int num,int den){
    int d=b-a;
    if(d>=-32768&&d<=32767&&num<=65535)return a+d*num/den;
    return a+(int)((long long)d*num/den);
}
// Reuse the signed distances for both incident edges. Swap the rings
// only on a crossing, so a fully visible plane needs no vertex copies.
static int clip1(CV **ring, int n, CV **scratch, int k) {
    CV *in=*ring, *out=*scratch;
    int dist[12], inside=0;
    for(int i=0;i<n;i++){
        dist[i]=pdist(&in[i],k);
        inside+=dist[i]>=0;
    }
    if(!inside || inside==n)return inside;
    *ring=out; *scratch=in;
    int m = 0;
    for (int i = 0; i < n; i++) {
        int j = i + 1 == n ? 0 : i + 1;
        const CV *a = &in[i], *b = &in[j];
        int da = dist[i], db = dist[j];
        if (da >= 0) out[m++] = *a;
        if ((da >= 0) != (db >= 0)) {
            CV *c = &out[m++];
            if(k==0){
                /* A coarse span can be thousands of scaled units deep.
                 * Quantizing the intersection to 12 bits can put it back
                 * at z=0. Use the exact near-plane ratio, always from the
                 * outside endpoint so shared edges round identically. */
                const CV *p=da<0?a:b,*q=da<0?b:a;
                int num=ZN-p->z,den=q->z-p->z;
                c->x=near_mix(p->x,q->x,num,den);c->y=near_mix(p->y,q->y,num,den);c->z=ZN;
                c->r=near_mix(p->r,q->r,num,den);c->g=near_mix(p->g,q->g,num,den);c->b=near_mix(p->b,q->b,num,den);
                continue;
            }
            unsigned aa=(unsigned)ABS(da),bb=(unsigned)ABS(db),den=aa+bb;
            int t=aa<=0xfffffu?(int)((aa<<12)/den):(int)(((unsigned long long)aa<<12)/den);
            c->x = a->x + (((b->x - a->x) * t) >> 12); c->y = a->y + (((b->y - a->y) * t) >> 12); c->z = a->z + (((b->z - a->z) * t) >> 12);
            c->r = a->r + (((b->r - a->r) * t) >> 12); c->g = a->g + (((b->g - a->g) * t) >> 12); c->b = a->b + (((b->b - a->b) * t) >> 12);
        }
    }
    return m;
}
// a gouraud polygon of n (3 or 4: a quad in a b d c order... given as a ring) view-space vertices, clipped and drawn as a fan
static void emit_clipped(const FV *v, const u32 *col, int n, int slot) {
    CV rings[2][12], *a=rings[0], *b=rings[1]; int m = n;
    for (int i = 0; i < n; i++) { a[i].x = v[i].vx; a[i].y = v[i].vy; a[i].z = v[i].vz; a[i].r = col[i] & 255; a[i].g = (col[i] >> 8) & 255; a[i].b = (col[i] >> 16) & 255; }
    for(int k=0;k<5&&m>=3;k++)m=clip1(&a,m,&b,k);
    if (m < 3) return;
    s16 sx[12], sy[12];
    for (int i = 0; i < m; i++) { sx[i] = (s16)(CENTER_X + gfx_focal * a[i].x / a[i].z); sy[i] = (s16)(CENTER_Y + gfx_focal * a[i].y / a[i].z); }
    for (int i = 1; i + 1 < m; i++) {
        u32 *p = pk(6); if (!p) return;
        p[1] = 0x30000000u | (u32)a[0].r | ((u32)a[0].g << 8) | ((u32)a[0].b << 16); p[2] = FXY(sx[0], sy[0]);
        p[3] = (u32)a[i].r | ((u32)a[i].g << 8) | ((u32)a[i].b << 16); p[4] = FXY(sx[i], sy[i]);
        p[5] = (u32)a[i + 1].r | ((u32)a[i + 1].g << 8) | ((u32)a[i + 1].b << 16); p[6] = FXY(sx[i + 1], sy[i + 1]);
        lk(p,6,face_slot(a[0].z+a[i].z+a[i+1].z,3,slot));
    }
}
// a flat piece of ground (x0..x1, z0..z1 local units, z0 > z1), its corners hazed by their distance
// A polygon may extend outside the viewport without needing software
// clipping, provided its size stays inside the PS1 GPU's limits. Reject
// fully off-screen front-facing projections before re-transforming them.
static inline int far_vertex_safe(const XV *v){
    const int gx=MIN(SCREEN_W,(1000-SCREEN_W)/2),gy=MIN(SCREEN_H/2,(480-SCREEN_H)/2);
    /* A bounded screen XY is not sufficient: the scaled GTE may have
     * saturated its reciprocal. Reproject/clip those corners with fxf. */
    return v->z*2>gfx_focal&&v->x>=-gx&&v->x<=SCREEN_W+gx&&v->y>=-gy&&v->y<=SCREEN_H+gy;
}
static void ground_quad(int x0, int x1, int z0, int z1, int r, int g, int b, int slot, const int *hh) {   // hh: the ground's height at the four corners (the hills), or 0
    FV v[4]; int h0 = hh ? hh[0] : 0, h1 = hh ? hh[1] : 0, h2 = hh ? hh[2] : 0, h3 = hh ? hh[3] : 0;
    int direct=0;
    {   // the four corners (a ring), three at a time; good enough as they come unless one is near the eye or far off the screen
        short X0 = sc16(x0 - feye.vx), X1 = sc16(x1 - feye.vx), Z0 = sc16(z0 - feye.vz), Z1 = sc16(z1 - feye.vz), Y = sc16(-feye.vy);
        SVECTOR sv[4] SVEC_ALIGN = { { X0, (short)(Y - (h0 >> 4)), Z0, 0 }, { X1, (short)(Y - (h1 >> 4)), Z0, 0 }, { X1, (short)(Y - (h2 >> 4)), Z1, 0 }, { X0, (short)(Y - (h3 >> 4)), Z1, 0 } };
        XV o[4]; gfx_xform(sv, o, 4);
        if(o[0].z>=ZN && o[1].z>=ZN && o[2].z>=ZN && o[3].z>=ZN){
            // One shared screen edge is conclusive only in front of ZN.
            if(!xv_screen4(o,o+1,o+2,o+3))return;
            direct=1;
            for(int i=0;i<4;i++){
                if(!far_vertex_safe(&o[i])){direct=0;break;}
                v[i].sx=o[i].x;v[i].sy=o[i].y;v[i].z=o[i].z<<4;
            }
        }else if(o[0].z<ZN && o[1].z<ZN && o[2].z<ZN && o[3].z<ZN)return;
        if(!direct){fxf(x0,-h0,z0,&v[0]);fxf(x1,-h1,z0,&v[1]);fxf(x1,-h2,z1,&v[2]);fxf(x0,-h3,z1,&v[3]);}
    }
    int in=direct?4:0,behind=0;
    if(!direct)for(int i=0;i<4;i++){in+=fv_screen_safe(&v[i]);behind+=v[i].vz<ZN;}
    if(behind==4)return;
    far_nquad++;
    // The direct path already rejected quads wholly outside one edge.
    // Only software-reprojected coordinates can change that decision.
    if (!direct && in == 4) {
        int off = 15;
        for (int i = 0; i < 4; i++) {
            int x = v[i].sx, y = v[i].sy;
            off &= (x < 0 ? 1 : x >= SCREEN_W ? 2 : 0) |
                   (y < 0 ? 4 : y >= SCREEN_H ? 8 : 0);
        }
        if (off) return;
    }
    // The two directional slope differences sum to 2*(h2-h0).
    // Flat pads need neither a MIPS divide nor per-channel slope lighting.
    if (h2 != h0) {
        int sl = CLAMP((h2 - h0) * 10 / (ABS(x1 - x0) / 8 + 1), -70, 70);
        r = CLAMP(r + (r * sl >> 8), 0, 255);
        g = CLAMP(g + (g * sl >> 8), 0, 255);
        b = CLAMP(b + (b * sl >> 8), 0, 255);
    }
    u32 base = (u32)r | ((u32)g << 8) | ((u32)b << 16), c[4];
    if (!hz_max || (v[0].z<=hz_d0 && v[1].z<=hz_d0 && v[2].z<=hz_d0 && v[3].z<=hz_d0))
        c[0]=c[1]=c[2]=c[3]=base;
    else for (int i = 0; i < 4; i++) {
        int fog = haze_f(v[i].z);
        c[i] = fog ? hazed(r,g,b,fog) : base;
    }
    if (in < 4) { far_nclip++; emit_clipped(v, c, 4, slot); return; }
    u32 *p = pk(8); if (!p) return;                              // G4: corners 0 1 3 2 (the GPU's order: a b c d = TL TR BL BR)
    p[1] = 0x38000000u | c[0]; p[2] = FXY(v[0].sx, v[0].sy); p[3] = c[1]; p[4] = FXY(v[1].sx, v[1].sy);
    p[5] = c[3]; p[6] = FXY(v[3].sx, v[3].sy); p[7] = c[2]; p[8] = FXY(v[2].sx, v[2].sy);
    lk(p, 8, slot);
}

// ================================================================== the land round you: 64 x 64 cells of 4 x 4 blocks (77 m)
#define FC 64
#define FCB 4                                // blocks a cell
#define CELL_T (FCB * BM_BLK)               // tiles a cell (64)
static u8 fcell[FC][FC];                     // BT_ (0..5), +8 in a town; 0xFF: not worked out yet
static int fc_x0 = -100000, fc_y0;          // the world cell at [0][0]
static int fc_unknown;                       // cells still to work out
// Land classification is cheap and independent of tree placement. Town
// cells reserve bit 0 for the lazy candidate mask (high four bits).
static int far_cell_type(int cx,int cy){
    int bx=cx*FCB+FCB/2,by=cy*FCB+FCB/2;
    int t=bm_terrain(bx,by);
    return t!=BT_SEA&&bm_render_territory(bx,by)!=255?8:t;
}
static int far_cell_sample(int ix,int iy){
    return bore_far_sample(&fcell[iy][ix],&fc_unknown,fc_x0+ix,fc_y0+iy,far_cell_type);
}
static int far_tree_candidates(int cx,int cy){
    int ix=cx-fc_x0,iy=cy-fc_y0;
    if((unsigned)ix>=FC||(unsigned)iy>=FC)return 0xff;
    u8 *v=&fcell[iy][ix];int t=*v;
    if(t==0xff||!(t&8)||(t&1))return t;
    u32 seed=bm_seed()^0x7E3Eu;
    t|=1;
    for(int j=0;j<4;j++){
        u32 h=bm_hash(cx*61+j,cy*37-j,seed);
        int tx=cx*CELL_T+(int)(h%CELL_T),ty=cy*CELL_T+(int)((h>>6)%CELL_T);
        if(tx<0||ty<0||tx>=BM_N*BM_BLK||ty>=BM_N*BM_BLK||
           tx%BM_BLK<=BM_LOT0||ty%BM_BLK<=BM_LOT0||
           tx%BM_BLK>=BM_BLK-1||ty%BM_BLK>=BM_BLK-1)continue;
        BInfo b;bm_block(tx/BM_BLK,ty/BM_BLK,&b);
        if(b.terrain!=BT_SEA&&(b.lot==LOT_WILD||b.lot==LOT_PARK||b.lot==LOT_EMPTY))t|=1<<(4+j);
    }
    *v=(u8)t;return t;
}
static int pbx, pby;                         // the world block you are on
static void cells_follow(int budget) {       // keep the cells centred on you; work out a few a frame (the nearest first)
    int want_x = pbx / FCB - FC / 2, want_y = pby / FCB - FC / 2;
    static int stamp=-1; extern int bm_edit_stamp;
    if(stamp!=bm_edit_stamp){fc_x0=-100000;stamp=bm_edit_stamp;}
    int dx = want_x - fc_x0, dy = want_y - fc_y0;
    if (dx || dy) {
        if (ABS(dx) >= FC / 2 || ABS(dy) >= FC / 2) memset(fcell, 0xFF, sizeof fcell);
        else for (int k = 0; k < FC; k++) {   // fcell[y][x] = fcell[y + dy][x + dx] (0xFF from outside), in place: the rows in the order that reads each before it is written
            int y = dy >= 0 ? k : FC - 1 - k, sy = y + dy; u8 *d = fcell[y];   // (a 4 KB copy of the table used to be kept for this)
            if (sy < 0 || sy >= FC) { memset(d, 0xFF, FC); continue; }
            const u8 *s = fcell[sy];
            if (dx >= 0) { memmove(d, s + dx, FC - dx); memset(d + FC - dx, 0xFF, dx); }
            else { memmove(d - dx, s, FC + dx); memset(d, 0xFF, -dx); }
        }
        fc_x0 = want_x; fc_y0 = want_y;
        fc_unknown = 0; for (int y = 0; y < FC; y++) for (int x = 0; x < FC; x++) fc_unknown += fcell[y][x] == 0xFF;
    }
    if (!fc_unknown) return;
    for (int r = 0; r <= FC / 2 && budget > 0; r++)             // rings out from the middle
        for (int y = FC / 2 - r; y <= FC / 2 + r && y < FC && budget > 0; y++) {
            int step = (y == FC / 2 - r || y == FC / 2 + r) ? 1 : 2 * r;
            for (int x = FC / 2 - r; x <= FC / 2 + r && x < FC && budget > 0; x += step ? step : 1) {
                if (y < 0 || x < 0) continue;
                if (fcell[y][x] != 0xFF) continue;
                fcell[y][x] = (u8)far_cell_type(fc_x0 + x, fc_y0 + y); budget--; fc_unknown--;
            }
        }
}
void far_reset(void) {
    if (world_wbx < 0) return;
    pbx = world_wbx + 2; pby = world_wby + 2;
    // Reuse the overlapping land cache on nearby travel. A world/edit
    // stamp change still invalidates it. Prime only nearby tree cells.
    cells_follow(FC*FC);
    if(far_trees){
        static const int metres[4]={0,100,200,350};
        int r=M2U(metres[CLAMP(far_trees,0,3)])/(CELL_T*TILE)+1;
        for(int y=pby/FCB-r;y<=pby/FCB+r;y++)
            for(int x=pbx/FCB-r;x<=pbx/FCB+r;x++)far_tree_candidates(x,y);
    }
}
int far_season, far_wet;   // the season (0..3) and the weather's wet (1): main sets them
static void season_rgb(int kind, int *r, int *g, int *b) {   // kind: 0 grass, 1 forest, 2 hard ground (paving, road, rock, sand, soil), 3 water, 4 a town
    int tr = *r, tg = *g, tb = *b, f = 0;
    if (far_season == 3) { tr = 232; tg = 236; tb = 246; f = kind == 3 ? 8 : kind == 4 ? 7 : kind == 2 ? 13 : 15; }
    else if (far_season == 0 && kind <= 1) { tr = 84; tg = 214; tb = 66; f = kind ? 4 : 8; }
    else if (far_season == 2 && kind <= 1) { tr = 200; tg = 112; tb = 40; f = kind ? 10 : 11; }
    *r += (tr - *r) * f / 16; *g += (tg - *g) * f / 16; *b += (tb - *b) * f / 16;
    if (far_wet == 1 && kind != 3) { *r = *r * 11 / 16; *g = *g * 12 / 16; *b = *b * 13 / 16; }
}
static const u8 tcol[6][3] = { { 46, 92, 150 }, { 212, 198, 150 }, { 96, 148, 72 }, { 50, 104, 56 }, { 206, 178, 120 }, { 136, 130, 120 } };
static void cell_rgb(int t, int *r, int *g, int *b) {
    if (t == 0xFF) t = BT_GRASS;
    if (t & 8) { *r = 142; *g = 138; *b = 128; season_rgb(4, r, g, b); return; }       // a town: roofs and streets
    t &= 7; if (t > 5) t = BT_GRASS;
    *r = tcol[t][0]; *g = tcol[t][1]; *b = tcol[t][2];
    season_rgb(t == BT_SEA ? 3 : t == BT_FOREST ? 1 : t == BT_GRASS ? 0 : 2, r, g, b);
}

// ================================================================== every town's buildings (worked out once a world)
typedef struct { u32 bx : 10, by : 10, lot : 6, col : 4, pad : 2; } FB;   // (4 bytes: the storeys are in fb_sto, a byte each)
#define FB_MAX 2400
#define FT_PUT(d, s) { u32 v_ = (s)[0] | (s)[1] << 5 | (s)[2] << 10 | (u32)(s)[3] << 15; (d)[0] = (u8)v_; (d)[1] = (u8)(v_ >> 8); (d)[2] = (u8)(v_ >> 16); }
#define FT_GET(d, s) { u32 v_ = (s)[0] | (s)[1] << 8 | (u32)(s)[2] << 16; (d)[0] = v_ & 31; (d)[1] = v_ >> 5 & 31; (d)[2] = v_ >> 10 & 31; (d)[3] = v_ >> 15 & 31; }
static FB fb[FB_MAX]; static u8 fb_sto[FB_MAX], fb_ft[FB_MAX][3]; static int nfb;   // (fb_ft: each building's walls x0 y0 x1 y1 in block tiles, 5 bits each (FT_PUT, FT_GET), from bm_lot_foot: the town plan's body of a home, else its lot's)
#define FSTO(f) (fb_sto[(f) - fb] & 7)               // (fb_sto: the storeys in bits 0-2, the roof's form in 3-4 (world_roof_of's sty: 0 hip, 1 gable, 2 flat, 3 front gable), its colour in 5-7; pad: bit 0 a steep roof)
#define FROOF(f) ((fb_sto[(f) - fb] >> 3) & 3)
#define FBC_MAX 900
_Static_assert(BM_N<=1024,"four-block cell index must fit in u8");
static u8 fbc_cx[FBC_MAX],fbc_cy[FBC_MAX];
_Static_assert(FCB==4,"packed building cell assumes four-by-four blocks");
static u16 fbc_lo[FBC_MAX];static u8 fbc_info[FBC_MAX];static int nfbc;   // exact run length and tallest building packed into one byte
static u16 fbs_lo[64], fbs_hi[64];           // each town's cells
static const u8 wallc[10][3] = { { 226, 214, 190 }, { 176, 96, 76 }, { 236, 234, 226 }, { 214, 190, 150 }, { 160, 160, 164 },
                                 { 180, 200, 214 }, { 186, 206, 170 }, { 226, 180, 180 }, { 120, 140, 160 }, { 150, 120, 96 } };
// The city plan's FB.col=10..15 encodes six neighborhood wall materials.
// Medium box LOD already uses them, but the old far-card LOD used the
// generic wallc[col%10], changing house colors abruptly at 300m.
static const u8 *far_house_wall_rgb(const FB *f, u8 planned_rgb[3]) {
    if (f->col >= 10) {
        world_plan_wall_rgb(f->col - 10, planned_rgb);
        return planned_rgb;
    }
    return wallc[f->col];
}
COLD void far_new_world(void) {
    nfb = 0; nfbc = 0;
    int ns = bm_nset();
    for (int i = 0; i < ns && i < 64; i++) {
        const Settle *s = bm_set(i);
        int town_start=nfb;
        for (int by = s->y - s->r; by <= s->y + s->r; by++) for (int bx = s->x - s->r; bx <= s->x + s->r; bx++) {
            int dx = bx - s->x, dy = by - s->y; if (dx * dx + dy * dy > s->r * s->r) continue;
            BInfo b; bm_block(bx, by, &b);
            u8 ft[5]; LotPlan pl;
            if (b.set != i || nfb >= FB_MAX || !bm_lot_foot(bx, by, &b, ft, &pl)) continue;   // (what stands on the lot: the walls the world builds, a home's from the town plan, a place turned over when it faces north)
            FB *f = &fb[nfb++];
            f->bx = bx; f->by = by; f->lot = b.lot; FT_PUT(fb_ft[f - fb], ft);
            // The unused upper nibble of the existing three-byte record
            // preserves an L-house's real recess. No additional cache RAM.
            if(ft[4]&&pl.type==HT_L&&pl.wx1){
                HouseShapeRect a={ft[0],ft[1],ft[2]+1,ft[3]+1};
                HouseShapeRect main={pl.x0,pl.y0,pl.x1+1,pl.y1+1};
                HouseShapeRect wing={pl.wx0,pl.wy0,pl.wx1+1,pl.wy1+1};
                if(wing.x0<main.x0)wing.x1=main.x0;else wing.x0=main.x1;
                int code=house_shape_encode(a,main,wing);
                fb_ft[f-fb][2]|=(u8)(code<<4);
            }
            u8 sty, rcol, pit; world_roof_of(bx, by, &b, ft, &pl, &sty, &rcol, &pit);   // (the world's own roof rule: its form and colour)
            fb_sto[f - fb] = (u8)(MIN(bm_storeys(&b), 7) | sty << 3 | rcol << 5);
            f->col = b.lot == LOT_TOWER ? 8 : (b.h >> 20) % 8u;
            if (ft[4] && bm_gen >= 7 && b.set != 255) f->col = 10 + (pl.pal * 2 + pl.wall) % 6;   // (a plan home: its neighbourhood's two wall materials)
            f->pad = pit == 2;
        }
        // in cell order (a cell's buildings together: the view takes or leaves a whole cell at once)
        for (int a = town_start + 1; a < nfb; a++) {
            FB t = fb[a]; u8 ts = fb_sto[a], tf[3]; memcpy(tf, fb_ft[a], 3); u32 kt = ((u32)(t.by >> 2) << 10) | (t.bx >> 2); int b = a - 1;
            while (b >= town_start && (((u32)(fb[b].by >> 2) << 10) | (fb[b].bx >> 2)) > kt) { fb[b + 1] = fb[b]; fb_sto[b + 1] = fb_sto[b]; memcpy(fb_ft[b + 1], fb_ft[b], 3); b--; }
            fb[b + 1] = t; fb_sto[b + 1] = ts; memcpy(fb_ft[b + 1], tf, 3);
        }
        fbs_lo[i] = (u16)nfbc;
        for (int a = town_start; a < nfb; ) {
            int cx = fb[a].bx >> 2, cy = fb[a].by >> 2, b = a;
            while (b < nfb && (fb[b].bx >> 2) == cx && (fb[b].by >> 2) == cy) b++;
            if (nfbc < FBC_MAX) { int mx_ = 0; for (int q = a; q < b; q++) if ((fb_sto[q] & 7) > mx_) mx_ = fb_sto[q] & 7;
                fbc_cx[nfbc]=(u8)cx;fbc_cy[nfbc]=(u8)cy; fbc_lo[nfbc] = (u16)a; fbc_info[nfbc] = bore_far_cell_pack(b-a,mx_); nfbc++; }
            a = b;
        }
        fbs_hi[i] = (u16)nfbc;
    }
}

// ================================================================== textures: a wall of windows (repeats), tree cards
static TexRef win_tex, tree_tex[4]; static int tex_ok;
static u32 win_e2;                           // the texture window that repeats win_tex every 16 texels
// Each row is 16 four-bit palette indices, left to right. The original
// 16x32 atlas slots, pivot and drawing budget stay fixed at every LOD.
static const uint64_t tree_art[4][32] = {
    { // oak
        0x0000000000000000ULL, 0x0000007766000000ULL,
        0x0000077866500000ULL, 0x0000776666550000ULL,
        0x0007866655555000ULL, 0x0076665665554400ULL,
        0x0076556776554500ULL, 0x0065567866655400ULL,
        0x0775566666555540ULL, 0x7866546655554440ULL,
        0x6665555544556550ULL, 0x6555676554566554ULL,
        0x4577866544555544ULL, 0x0666655444454440ULL,
        0x0655554445556440ULL, 0x0055444455665540ULL,
        0x0655441555554440ULL, 0x0554412145444400ULL,
        0x0044023211444000ULL, 0x0000023210200000ULL,
        0x0000003212100000ULL, 0x0000002321000000ULL,
        0x0000002310000000ULL, 0x0000002310000000ULL,
        0x0000002310000000ULL, 0x0000002310000000ULL,
        0x0000002210000000ULL, 0x0000002310000000ULL,
        0x0000003210000000ULL, 0x0000003211000000ULL,
        0x0000023211000000ULL, 0x0000122111100000ULL,
    },
    { // pine
        0x0000000700000000ULL, 0x0000000760000000ULL,
        0x0000000660000000ULL, 0x0000006655000000ULL,
        0x0000006555000000ULL, 0x0000066554400000ULL,
        0x0000654545400000ULL, 0x0000006550000000ULL,
        0x0000066655000000ULL, 0x0000666555400000ULL,
        0x0006665555440000ULL, 0x0066544545444000ULL,
        0x0000076655000000ULL, 0x0000766555400000ULL,
        0x0006666555440000ULL, 0x0066655545544000ULL,
        0x0654545544454400ULL, 0x0000076655400000ULL,
        0x0000766655500000ULL, 0x0006666555540000ULL,
        0x0066655555544000ULL, 0x0666555455544400ULL,
        0x6654554445444440ULL, 0x6044445444454044ULL,
        0x0004044444040000ULL, 0x0000002310000000ULL,
        0x0000002310000000ULL, 0x0000002310000000ULL,
        0x0000002310000000ULL, 0x0000002210000000ULL,
        0x0000003211000000ULL, 0x0000022111100000ULL,
    },
    { // palm
        0x0000006000000000ULL, 0x0000007600077000ULL,
        0x0000006650760000ULL, 0x0000000656600000ULL,
        0x0000655055706650ULL, 0x0077666555665665ULL,
        0x0654000576540045ULL, 0x6500066565650004ULL,
        0x4000665050555000ULL, 0x0006500063056500ULL,
        0x0065000032005400ULL, 0x0050000022000400ULL,
        0x0040000012000000ULL, 0x0000000032000000ULL,
        0x0000000032100000ULL, 0x0000000022100000ULL,
        0x0000000012100000ULL, 0x0000000032100000ULL,
        0x0000000032100000ULL, 0x0000000022100000ULL,
        0x0000000321000000ULL, 0x0000000321000000ULL,
        0x0000000221000000ULL, 0x0000000121000000ULL,
        0x0000000321000000ULL, 0x0000000321000000ULL,
        0x0000003221000000ULL, 0x0000003211000000ULL,
        0x0000002311000000ULL, 0x0000003211000000ULL,
        0x0000032211000000ULL, 0x0000022111100000ULL,
    },
    { // cactus
        0x0000000000000000ULL, 0x0000000000000000ULL,
        0x0000000AA0000000ULL, 0x0000009AA5000000ULL,
        0x0000007654000000ULL, 0x0000077655400000ULL,
        0x0000076655400000ULL, 0x0000076555400000ULL,
        0x0000076655400000ULL, 0x0000076655400750ULL,
        0x0000076555407654ULL, 0x0000076655407654ULL,
        0x0000076655407654ULL, 0x0A90076555407554ULL,
        0x0765076655407654ULL, 0x0765076655406544ULL,
        0x0765076655466544ULL, 0x0755076555655540ULL,
        0x0765076655444400ULL, 0x0665576655400000ULL,
        0x0655576655400000ULL, 0x0045566555400000ULL,
        0x0004476655400000ULL, 0x0000076655400000ULL,
        0x0000076555400000ULL, 0x0000076655400000ULL,
        0x0000076655400000ULL, 0x0000076555400000ULL,
        0x0000076655400000ULL, 0x0000076655400000ULL,
        0x0000065555400000ULL, 0x0000055544400000ULL,
    },
};
static const u16 tree_ink[] = {
    0, RGB(7,5,5), RGB(12,8,5), RGB(17,12,7),
    RGB(3,9,7), RGB(5,14,7), RGB(8,19,7), RGB(13,23,8), RGB(18,26,10),
    RGB(23,9,7), RGB(30,17,8)
};
static void far_tex(void) {
    u16 *px = atlas_scratch_hi();
    // Lintel, reflected sky, recessed pane and ledge. PS1 modulation
    // doubles a white texel, so keep the plaster close to neutral grey.
    static const u16 facade[] = {
        RGB(6,8,11), RGB(8,12,15), RGB(12,16,19), RGB(19,19,18), RGB(14,14,14)
    };
    static const char windows[64] = "33333333" "33000033" "33122133" "33221133"
                                    "33111133" "33110033" "33333333" "44444444";
    for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++)
        px[y * 16 + x] = facade[windows[(y & 7)*8 + (x & 7)] - '0'];
    win_tex = atlas_add_aligned(16, 16, 16, px);
    win_e2 = 0xE2000000u | 0x1E | (0x1E << 5) | (((win_tex.u >> 3) & 0x1F) << 10) | (((win_tex.v >> 3) & 0x1F) << 15);
    for (int k = 0; k < 4; k++) {
        for (int y = 0; y < 32; y++) {
            uint64_t row = tree_art[k][y];
            for (int x = 15; x >= 0; x--, row >>= 4)
                px[y * 16 + x] = tree_ink[row & 15u];
        }
        tree_tex[k] = atlas_add(16, 32, px);
    }
    tex_ok = 1;
}

// ================================================================== the camera's reach
static int fdx, fdz, fh;                      // the view's direction on the ground (unit, 4096) and its length
static int max_ground, max_bld, max_tree;     // how far the ground, buildings and trees can show (world units)
static int cone_c, cone_s;                    // the cone the view takes in on the ground: its half-angle's cos and sin (4096)
static int Ls, Ln, Lw, Le, Ltop, Lroof;        // the sun on each side of a box (once a frame)
// is the ground point (x, z) (local units, radius rad) inside the view's cone, and nearer than dmax?
static inline int in_cone(int x, int z, int rad, int dmax) {
#ifdef AUTO_CITY
    far_ncone++;   // (test readout)
#endif
    int dx = x - feye.vx, dz = z - feye.vz;
    if (ABS(dx) > dmax + rad || ABS(dz) > dmax + rad) return 0;
    int fwd = (dx * fdx + dz * fdz) >> 12;                     // along the view
    if (fwd < -rad) return 0;
    int lat = (dx * fdz - dz * fdx) >> 12; lat = ABS(lat);     // across it
    return lat * cone_c <= (fwd + rad) * cone_s + rad * 4096;
}
int far_ground_visible(int x0,int z0,int x1,int z1){
    int rad=ground_patch_radius(x1-x0,z0-z1)+2*TILE;
    return in_cone((x0+x1)/2,(z0+z1)/2,rad,M2U(150));
}
void far_ground_patch(int x0,int z0,int x1,int z1,u32 color,const int *hh){
    ground_quad(x0,x1,z0,z1,color&255,(color>>8)&255,(color>>16)&255,OT_GROUND_WIN,hh);
}
static int far_setup(void) {
    feye = cam.eye;
    int ax = cam.at.vx - cam.eye.vx, ay = cam.at.vy - cam.eye.vy, az = cam.at.vz - cam.eye.vz;
    fh = isqrt(ax * ax + az * az); if (fh < 1) fh = 1;
    fdx=(ax*4096)/fh;fdz=(az*4096)/fh;
    int far=M2U(far_view?far_metres():90); // minimum streaming skirt
    // how far the ground shows: the top edge looks down by the pitch less the active lens's vertical half-angle; past where it meets the ground,
    // nothing on the ground can show (tall things a little further)
    int h = -feye.vy; if (h < 64) h = 64;
    int tp=(ay*4096)/fh;                                   // tan(pitch) (4096; positive looking down)
    int tv = (CENTER_Y * 4096) / gfx_focal;                     // tan(half the vertical view), in 4.12
    int num = tp - tv, den = 4096 + ((tp * tv) >> 12);
    if (num > 40) {                                             // the horizon is off the top of the screen
        int ta = (num << 12) / den;                             // tan(the top edge's angle down)
        max_ground = (int)(((long long)h << 12) / ta);
        max_bld = (int)(((long long)(h + 3200) << 12) / ta);
        max_ground = MIN(max_ground, far); max_bld = MIN(max_bld, far);
        max_tree = (int)(((long long)(h + 640) << 12) / ta);       // (a tree card stands about 600 high)
    } else { max_ground = far; max_bld = far; max_tree = far; }
    static const int tree_m[4] = { 0, 100, 200, 350 };
    max_tree = MIN(MIN(M2U(tree_m[CLAMP(far_trees, 0, 3)]), max_bld), max_tree);
    // the cone on the ground: wide enough for the screen's corners when looking down (a generous 50 degrees each side)
    cone_c = 2633; cone_s = 3138;
    Ls = CLAMP(gfx_light(0, 0, -ONE), 40, 220); Ln = CLAMP(gfx_light(0, 0, ONE), 40, 220); Lw = CLAMP(gfx_light(-ONE, 0, 0), 40, 220);
    Le = CLAMP(gfx_light(ONE, 0, 0), 40, 220); Ltop = CLAMP(gfx_light(0, -ONE, 0), 60, 220); Lroof = CLAMP(gfx_light(0, -ONE * 3 / 4, -ONE / 2), 50, 230);
    // the haze
    static const int hz_m[3] = { 0, 170, 235 };
    hz_max = hz_m[CLAMP(far_haze, 0, 2)]; hz_d0 = M2U(60); hz_span = MAX(far - hz_d0, M2U(100));
    hz_inv = (256 << 16) / (hz_span >> 4) >> 4;                 // (f = (z - d0) * 256 / span, without a division a point)
    far_reach_u = MAX(max_ground, max_bld);
    return max_ground > 0 || max_bld > 0;
}

// ================================================================== the land
// Every visible non-LOD group is submitted exactly once. City terrain always has heights; a rectangular staging list cannot reduce its geometry.
static u32 floor_key0(int fl);
static u32 floor_key(int fl) {
    u32 k = floor_key0(fl); if (fl < FL_GRASS || (!far_season && !far_wet)) return k;
    int r = k & 255, g = (k >> 8) & 255, b = (k >> 16) & 255;   // (the colour is r, g, b in the key as set below: R low, B high)
    season_rgb(fl == FL_GRASS ? 0 : fl == FL_WATER ? 3 : 2, &r, &g, &b);
    return (u32)r | ((u32)g << 8) | ((u32)b << 16);
}
static u32 floor_key0(int fl) {
    switch (fl) {
        case FL_GRASS: return 0x488400 | 96;  case FL_PAVING: return 0x9EA800 | 172; case FL_SOIL: return 0x3E5C00 | 120;
        case FL_SAND: return 0x96C600 | 212;  case FL_WATER: return 0x965C00 | 46;   case FL_ROCK: return 0x788200 | 136;
        case FL_ASPHALT: case FL_LINE_H: case FL_LINE_V: case FL_ZEB_A: case FL_ZEB_B: case FL_EDGE_N: case FL_EDGE_S: case FL_EDGE_W: case FL_EDGE_E: return 0x4E4A00 | 74;
        default: return 0x728600 | 150;       // indoors (under a roof)
    }
}
// ---- the streets, seen from far above: dark bands along the blocks' top and left edges (the land's colour alone shows none) ----
#define RD_R 24                                        // blocks each way round the eye that are kept
static u8 rdc[2 * RD_R + 1][2 * RD_R + 1] __attribute__((aligned(4))); static int rdc_bx = -99999, rdc_by, rdc_stamp = -1; extern int bm_edit_stamp;
#define RD_W (2 * RD_R + 1)
static void roads_fill(int cbx, int cby) {
    rdc_bx = cbx - RD_R; rdc_by = cby - RD_R;
    for (int j = 0; j <= 2 * RD_R; j++) for (int i = 0; i <= 2 * RD_R; i++) {
        int bx = rdc_bx + i, by = rdc_by + j; rdc[j][i] = 0;
        if (bx < 0 || by < 0 || bx >= BM_N || by >= BM_N) continue;
        BInfo b; bm_block(bx, by, &b); rdc[j][i] = (u8)bore_surface_road_edges(&b);
    }
}
// The bands' corner heights, kept by block (the block's own corner, 3 tiles east of it, 3 tiles south of it: every band starts and ends
// on those) round the eye's block, the table wrapping round as the eye moves (only the row or column coming in is forgotten). They
// were four calls into the land's height code a band, a hundred bands a frame in first person with a long view.
#define RH_R 12                                        // (a band reaches at most 9 blocks out, and runs 3 more)
#define RH_N (2 * RH_R + 1)
static s16 rh_tab[RH_N][RH_N][3]; static int rh_cx = -99999, rh_cy, rh_key = -1;
static void rh_follow(int cbx, int cby) {
    extern int world_gh_epoch; int key = world_gh_epoch * 4099 + bm_edit_stamp;
    if (key != rh_key || ABS(cbx - rh_cx) >= RH_N || ABS(cby - rh_cy) >= RH_N) { memset(rh_tab, 0x7f, sizeof rh_tab); rh_cx = cbx; rh_cy = cby; rh_key = key; return; }
    while (rh_cx != cbx) { int c = rh_cx < cbx ? rh_cx + RH_R + 1 : rh_cx - RH_R - 1; rh_cx += rh_cx < cbx ? 1 : -1;   // (the column coming in)
        c = ((c % RH_N) + RH_N) % RH_N; for (int j = 0; j < RH_N; j++) { rh_tab[j][c][0] = rh_tab[j][c][1] = rh_tab[j][c][2] = 0x7f7f; } }
    while (rh_cy != cby) { int r = rh_cy < cby ? rh_cy + RH_R + 1 : rh_cy - RH_R - 1; rh_cy += rh_cy < cby ? 1 : -1;
        r = ((r % RH_N) + RH_N) % RH_N; memset(rh_tab[r], 0x7f, sizeof rh_tab[r]); }
}
static inline int rh_get(int bx, int by, int k, int x, int z) {   // k: 0 the corner, 1 three tiles east, 2 three south; (x, z): that point
    if (ABS(bx - rh_cx) > RH_R || ABS(by - rh_cy) > RH_R) return world_gh(x, z);
    if(bx<0||by<0)return world_gh(x,z);
    s16 *p = &rh_tab[by % RH_N][bx % RH_N][k]; if (*p == 0x7f7f) *p = (s16)world_gh(x, z);
    return *p;
}
static void draw_roads(int hills) {
    int ax = fwx0 + (feye.vx >> 8) / 1, ay = fwy0 - (feye.vz >> 8);                 // the eye's tile in the world
    int cbx = ax / BM_BLK, cby = ay / BM_BLK;
    if (rdc_bx == -99999 || ABS(cbx - (rdc_bx + RD_R)) > 6 || ABS(cby - (rdc_by + RD_R)) > 6 || rdc_stamp != bm_edit_stamp) { roads_fill(cbx, cby); rdc_stamp = bm_edit_stamp; }
    if (hills) rh_follow(cbx, cby);
    int rr = 70, rg = 70, rb_ = 74; season_rgb(2, &rr, &rg, &rb_); rr = rr * 3 / 4; rg = rg * 3 / 4; rb_ = rb_ * 3 / 4;   // (the bands' colour: the same all frame)
    { u32 *w = (u32 *)rdc; for (int k = 0; k < RD_W * RD_W / 4; k++) w[k] &= 0x07070707u; rdc[RD_W - 1][RD_W - 1] &= 7; }      // (the marks of last frame's runs off: four a time)
    const int reach=MIN(max_ground,M2U(160)),RW=BM_LOT0*TILE,maxrun=hills?3:99;
    #define IN_WIN(bx, by) (world_wbx >= 0 && (bx) >= world_wbx && (bx) < world_wbx + MW / BM_BLK && (by) >= world_wby && (by) < world_wby + MH / BM_BLK)
    // only the blocks within reach of the eye (the table holds 49 x 49: reach is usually a good deal less)
    const int rb = reach / (BM_BLK * TILE) + 2, ei = cbx - rdc_bx, ej = cby - rdc_by;
    const int i0 = MAX(0, ei - rb), i1 = MIN(2 * RD_R, ei + rb), j0 = MAX(0, ej - rb), j1 = MIN(2 * RD_R, ej + rb);
    for (int pass = 0; pass < 2; pass++)
    for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) {
        int bx = rdc_bx + i, by = rdc_by + j, bit = pass ? 2 : 1;
        if (!(rdc[j][i] & bit) || (rdc[j][i] & (bit << 4)) || IN_WIN(bx, by)) continue;
        int px = ((bx * BM_BLK) - fwx0) * TILE, pz = -(((by * BM_BLK) - fwy0) * TILE);   // the block's north-west corner
        if (MAX(ABS(px - feye.vx), ABS(pz - feye.vz)) > reach) continue;
        int n = 1;                                                                    // a run of blocks with the same street, joined into one band
        while (n < maxrun) { int ii = i + (pass ? 0 : n), jj = j + (pass ? n : 0); if (ii > 2 * RD_R || jj > 2 * RD_R || !(rdc[jj][ii] & bit) || (rdc[jj][ii] & (bit << 4)) || IN_WIN(rdc_bx + ii, rdc_by + jj)) break; n++; }
        int len = n * BM_BLK * TILE, x0, x1, z0, z1;
        if (pass == 0) { x0 = px; x1 = px + len; z0 = pz; z1 = pz - RW; } else { x0 = px; x1 = px + RW; z0 = pz; z1 = pz - len; }
        if (!in_cone((x0 + x1) / 2, (z0 + z1) / 2, (len > RW ? len : RW) / 2 + TILE, reach + len)) {   // (out of the view: behind you, or off to the side)
            for (int k = 0; k < n; k++) rdc[j + (pass ? k : 0)][i + (pass ? 0 : k)] |= (u8)(bit << 4); continue; }
        int hh[4], *hp = 0;
        if (hills) { hp = hh;
            if (pass == 0) { hh[0] = rh_get(bx, by, 0, x0, z0); hh[1] = rh_get(bx + n, by, 0, x1, z0); hh[2] = rh_get(bx + n, by, 2, x1, z1); hh[3] = rh_get(bx, by, 2, x0, z1); }
            else { hh[0] = rh_get(bx, by, 0, x0, z0); hh[1] = rh_get(bx, by, 1, x1, z0); hh[2] = rh_get(bx, by + n, 1, x1, z1); hh[3] = rh_get(bx, by + n, 0, x0, z1); } }
        ground_quad(x0, x1, z0, z1, rr, rg, rb_, OT_GROUND_FAR, hp);
        for (int k = 0; k < n; k++) rdc[j + (pass ? k : 0)][i + (pass ? 0 : k)] |= (u8)(bit << 4);   // (joined: not started again)
    }
    #undef IN_WIN
}
// The far ground's corners lie on a lattice two cells (128 tiles) apart. Their heights are kept here by lattice point, so a quad's
// corners are a table read: worked out once when they first show (the view sweeping round used to work out hundreds a frame, from noise).
#define LAT_N 36
static s16 lat[LAT_N][LAT_N]; static int lat_gx0 = -99999, lat_gy0, lat_stamp = -1; extern int bm_edit_stamp;
static inline int lat_h(int lx, int ly, int x, int z) {
    if ((unsigned)lx >= LAT_N || (unsigned)ly >= LAT_N) return world_gh(x, z);
    s16 *c = &lat[ly][lx]; if (*c == 0x7fff) *c = (s16)world_gh(x, z);
    return *c;
}
static void draw_land(int rx0, int ry0, int rx1, int ry1) {
    const int hills = world_zone == ZONE_CITY && world_wbx >= 0;
    far_hb_win0 = gfx_hb();
    // Local tree cards now have a single owner independent of far-view quality.
    far_hb_win = gfx_hb(); { extern int dbg_miss[4]; dbg_miss[3] += far_hb_win - far_hb_win0; }
    // 2. past the window: the land's cells (77 m)
    int reach = max_ground / (CELL_T * TILE) + 1;
    int pcx = pbx / FCB, pcy = pby / FCB;
    const int lod2_u = M2U(far_lite ? 350 : 600), lod4_u = M2U(far_lite ? 800 : 1200);
    static u8 vis2[FC / 2 + 2][FC / 2 + 2];                      // 2x2 groups of cells the view might take in
    int gx0 = (pcx - reach) >> 1, gy0 = (pcy - reach) >> 1, gn = MIN(FC / 2 + 1, reach + 2);
    if (gx0 != lat_gx0 || gy0 != lat_gy0 || lat_stamp != bm_edit_stamp) { for (int y = 0; y < LAT_N; y++) for (int x = 0; x < LAT_N; x++) lat[y][x] = 0x7fff; lat_gx0 = gx0; lat_gy0 = gy0; lat_stamp = bm_edit_stamp; }   // (the lattice moved, which is rare, or the land changed)
    for (int sy = 0; sy <= gn; sy += 4) for (int sx = 0; sx <= gn; sx += 4) {   // (4 x 4 groups at a time: the cone is tested for the whole block first, and group by group only where the block is in it)
        int cx = (gx0 + sx) * 2, cy = (gy0 + sy) * 2;
        int x0 = (cx * CELL_T - fwx0) * TILE, z0 = -((cy * CELL_T - fwy0) * TILE);
        int any = in_cone(x0 + 4 * CELL_T * TILE, z0 - 4 * CELL_T * TILE, 4 * CELL_T * TILE * 3 / 2 + CELL_T * TILE, max_ground);
        for (int gy = sy; gy < sy + 4 && gy <= gn; gy++) for (int gx = sx; gx < sx + 4 && gx <= gn; gx++) {
            if (!any) { vis2[gy][gx] = 0; continue; }
            int cx2 = (gx0 + gx) * 2, cy2 = (gy0 + gy) * 2;
            int xx = (cx2 * CELL_T - fwx0) * TILE, zz = -((cy2 * CELL_T - fwy0) * TILE);
            vis2[gy][gx] = (u8)in_cone(xx + CELL_T * TILE, zz - CELL_T * TILE, CELL_T * TILE * 3 / 2, max_ground);
        }
    }
    // far out the land is drawn in blocks of 2 x 2 groups (308 m), and further still 4 x 4 (616 m): a quad each, the lattice's alternate corners, the colour
    // of the block's middle cells. The blocks sit on the world's own grid (they never shift as you move; a block comes in or goes out whole, in the haze).
    // Their groups are taken out of the rectangles below.
    for (int S = 4; S >= 2; S >>= 1) {
        const int thr = S == 4 ? lod4_u : lod2_u;
        for (int gy = 0; gy + S <= gn + 1; gy++) {
            if ((gy0 + gy) & (S - 1)) continue;
            for (int gx = 0; gx + S <= gn + 1; gx++) {
                if ((gx0 + gx) & (S - 1)) continue;
                int taken = 0, seen = 0;
                for (int j = 0; j < S; j++) for (int i = 0; i < S; i++) { taken |= vis2[gy + j][gx + i] == 2; seen |= vis2[gy + j][gx + i] == 1; }
                if (taken || !seen) continue;
                int ax = ((gx0 + gx) * 2 * CELL_T - fwx0) * TILE, bz = -(((gy0 + gy) * 2 * CELL_T - fwy0) * TILE), g2 = S * 2 * CELL_T * TILE;
                if (MAX(ABS(ax + g2 / 2 - feye.vx), ABS(bz - g2 / 2 - feye.vz)) <= thr) continue;
                int ix = (gx0 + gx) * 2 - fc_x0 + S - 1, iy = (gy0 + gy) * 2 - fc_y0 + S - 1;
                if (ix < 0 || iy < 0 || ix + 1 >= FC || iy + 1 >= FC) continue;
                int a=far_cell_sample(ix,iy),b=far_cell_sample(ix+1,iy),c=far_cell_sample(ix,iy+1),d=far_cell_sample(ix+1,iy+1);
                int t=bore_far_majority(a,b,c,d);
                for (int j = 0; j < S; j++) for (int i = 0; i < S; i++) vis2[gy + j][gx + i] = 2;
                int R, G, B; cell_rgb(t, &R, &G, &B);
                if (hills) { int hq[4] = { lat_h(gx, gy, ax, bz), lat_h(gx + S, gy, ax + g2, bz), lat_h(gx + S, gy + S, ax + g2, bz - g2), lat_h(gx, gy + S, ax, bz - g2) };
                    ground_quad(ax, ax + g2, bz, bz - g2, R, G, B, OT_GROUND_FAR, hq); }
                else ground_quad(ax, ax + g2, bz, bz - g2, R, G, B, OT_GROUND_FAR, 0);
            }
        }
    }
    // Keep road ordering unchanged: the OT links in reverse submission
    // order, so these bands stay above terrain, below the local window.
    {int t_=gfx_hb();draw_roads(hills);extern int dbg_roads_hb;dbg_roads_hb+=gfx_hb()-t_;}
    const int gs=2*CELL_T*TILE;
    // The old 360-rectangle staging buffer silently dropped later runs,
    // even though hills required one quad per group anyway. No cap, no
    // geometry reduction, no wasted merge pass. LOD groups marked 2
    // above already own their full footprint and are skipped here.
    for(int gy=0;gy<=gn;gy++)for(int gx=0;gx<=gn;gx++){
        if(!bore_far_group_needed(vis2[gy][gx]))continue;
        int ix=(gx0+gx)*2-fc_x0,iy=(gy0+gy)*2-fc_y0;
        if(ix<0||iy<0||ix+1>=FC||iy+1>=FC)continue;
        int a=far_cell_sample(ix,iy),b=far_cell_sample(ix+1,iy),c=far_cell_sample(ix,iy+1),d=far_cell_sample(ix+1,iy+1);
        int R,G,B;cell_rgb(bore_far_majority(a,b,c,d),&R,&G,&B);
        int ax=((gx0+gx)*2*CELL_T-fwx0)*TILE,bz=-((gy0+gy)*2*CELL_T-fwy0)*TILE;
        if(hills){
            int hh[4]={lat_h(gx,gy,ax,bz),lat_h(gx+1,gy,ax+gs,bz),
                lat_h(gx+1,gy+1,ax+gs,bz-gs),lat_h(gx,gy+1,ax,bz-gs)};
            ground_quad(ax,ax+gs,bz,bz-gs,R,G,B,OT_GROUND_FAR,hh);
        }else ground_quad(ax,ax+gs,bz,bz-gs,R,G,B,OT_GROUND_FAR,0);
    }
}

// ================================================================== the buildings past the map
static inline u32 lit(const u8 *c, int L, int f) { return hazed((c[0] * L) >> 7, (c[1] * L) >> 7, (c[2] * L) >> 7, f); }
static void face_f4(const XV *a, const XV *b, const XV *c, const XV *d, u32 col, int slot) {   // a b c d = TL TR BL BR
    u32 *p = pk(5); if (!p) return;
    p[1] = 0x28000000u | col; p[2] = FXY(a->x, a->y); p[3] = FXY(b->x, b->y); p[4] = FXY(c->x, c->y); p[5] = FXY(d->x, d->y);
    lk(p,5,face_slot(a->z+b->z+c->z+d->z,4,slot));
}
static void face_win(const XV *a, const XV *b, const XV *c, const XV *d, u32 col, int uw, int vh, int slot) {   // windows, repeated
    u32 *p = pk(11); if (!p) return;
    uw = MIN(uw, 255); vh = MIN(vh, 255);
    u32 tp = (u32)win_tex.tpage << 16;
    p[1] = win_e2;
    p[2] = 0x2C000000u | col; p[3] = FXY(a->x, a->y); p[4] = 0;                       p[5] = FXY(b->x, b->y); p[6] = (u32)uw | tp;
    p[7] = FXY(c->x, c->y);    p[8] = (u32)vh << 8;                                   p[9] = FXY(d->x, d->y); p[10] = (u32)uw | ((u32)vh << 8);
    p[11] = 0xE2000000u;
    lk(p,11,face_slot(a->z+b->z+c->z+d->z,4,slot));
}
static inline int xv_good(const XV *v){return far_vertex_safe(v);}
// a building as a box: x0 < x1, z0 > z1 (north, south), sto storeys; its walls' colour, a pitched roof (or flat) and its colour
static int far_lift;   // the hills: how high the ground is under the building being drawn
// Only the exceptional case of a building crossing the near or guard plane
// uses these stack-only perimeter clips. The normal path keeps its fast quads.
static void far_clip_quad(const FV *a, const FV *b, const FV *c, const FV *d, u32 col, int slot) {
    FV q[4] = { *a, *b, *d, *c }; // TL TR BL BR -> perimeter
    u32 colors[4] = { col, col, col, col };
    emit_clipped(q, colors, 4, slot);
}
static void far_clip_tri(const FV *a, const FV *b, const FV *c, u32 col, int slot) {
    FV q[3] = { *a, *b, *c };
    u32 colors[3] = { col, col, col };
    emit_clipped(q, colors, 3, slot);
}
static void far_card(int x0, int z0, int x1, int z1, int top, const u8 *wc) {   // far off: one face, the one most turned to you
    int ex = feye.vx, ey = feye.vy + far_lift, ez = feye.vz, cx = (x0 + x1) / 2, cz = (z0 + z1) / 2;
    int ax, az, bx, bz, L;
    if (ABS(ex - cx) * (z0 - z1) > ABS(ez - cz) * (x1 - x0)) {   // an east or west face
        if (ex > cx) { ax = x1; az = z1; bx = x1; bz = z0; L = Le; } else { ax = x0; az = z0; bx = x0; bz = z1; L = Lw; }
    } else {
        if (ez > cz) { ax = x1; az = z0; bx = x0; bz = z0; L = Ln; } else { ax = x0; az = z1; bx = x1; bz = z1; L = Ls; }
    }
    SVECTOR v[4] SVEC_ALIGN = { { sc16(ax - ex), sc16(top - ey), sc16(az - ez), 0 }, { sc16(bx - ex), sc16(top - ey), sc16(bz - ez), 0 },
                                { sc16(ax - ex), sc16(-ey), sc16(az - ez), 0 }, { sc16(bx - ex), sc16(-ey), sc16(bz - ez), 0 } };
    XV o[4]; gfx_xform(v, o, 4);
    int all_good = 1;
    for (int i = 0; i < 4; i++) if (!xv_good(&o[i])) { all_good = 0; break; }
    if (!all_good) {
        // Any one corner crossing the guard band used to erase the whole card.
        FV clip[4];
        fxf(ax, top - far_lift, az, &clip[0]);
        fxf(bx, top - far_lift, bz, &clip[1]);
        fxf(ax, -far_lift, az, &clip[2]);
        fxf(bx, -far_lift, bz, &clip[3]);
        int zw = (clip[0].z + clip[1].z + clip[2].z + clip[3].z) / 4;
        if (zw < ZN * 16) zw = ZN * 16;
        far_clip_quad(&clip[0], &clip[1], &clip[2], &clip[3],
                      lit(wc, L, haze_f(zw)), far_slot(zw));
        return;
    }
    int zw = ((o[0].z + o[3].z) >> 1) << 4;
    face_f4(&o[0], &o[1], &o[2], &o[3], lit(wc, L, haze_f(zw)), far_slot(zw));
}
// The fast box path must never discard an entire visible home because one
// of its eight corners is behind the eye or outside the GTE guard band.
// Reuse the existing polygon clipper with a small stack-local corner set.
static int far_roof_visible(int side,BoreRoofRun r,int rise,int top,
                            int x0,int z0,int x1,int z1,int ex,int ey,int ez){
    int outside=side==0?ez-z0:side==1?ex-x1:side==2?z1-ez:x0-ex;
    return bore_roof_face_visible(top-ey,outside,(side&1)?r.x:r.z,rise);
}
static void far_roof_partial(int x0,int z0,int x1,int z1,const u8 *wc,
                            int rs,int pit,const u8 *rc,int top,const FV *v,int slot,int hf) {
    int ex=feye.vx, ey=feye.vy+far_lift, ez=feye.vz;
    if (!rs) {
        if(ey>=top)return;
        static const u8 flat[3] = { 120, 118, 114 };
        far_clip_quad(&v[4], &v[5], &v[6], &v[7], lit(flat, Ltop, hf), slot);
        return;
    }
    BoreRoofRun r=bore_roof_run(x1-x0,z0-z1,rs,3*TILE);
    int rise=world_roof_rise(pit,r.run);
    int ix[4]={x0+r.x,x1-r.x,x1-r.x,x0+r.x};
    int iz[4]={z0-r.z,z0-r.z,z1+r.z,z1+r.z};
    FV inner[4];
    for(int k=0;k<4;k++)fxf(ix[k],top-rise-far_lift,iz[k],&inner[k]);
    const FV *ring[4]={&v[4],&v[5],&v[7],&v[6]};
    static const u8 sh[4]={6,7,8,7};
    int above=ey<top-rise;
    for(int k=0;k<4;k++){
        if(!far_roof_visible(k,r,rise,top,x0,z0,x1,z1,ex,ey,ez))continue;
        int n=(k+1)&3,sloped=(k&1)?r.x:r.z;
        u32 col=sloped?lit(rc,Lroof*sh[k]/7,hf):lit(wc,k==0?Ln:k==1?Le:k==2?Ls:Lw,hf);
        if(ix[k]==ix[n]&&iz[k]==iz[n])far_clip_tri(ring[k],ring[n],&inner[k],col,slot);
        else far_clip_quad(ring[k],ring[n],&inner[k],&inner[n],col,slot);
    }
    if(above&&ix[1]>ix[0]&&iz[0]>iz[3])
        far_clip_quad(&inner[0],&inner[1],&inner[3],&inner[2],lit(rc,Ltop,hf),slot);
}
static void far_box_partial(int x0, int z0, int x1, int z1, const u8 *wc,
                            int rs, int pit, const u8 *rc, int top) {
    int ex = feye.vx, ez = feye.vz;
    FV v[8];
    for (int i = 0; i < 8; i++)
        fxf((i & 1) ? x1 : x0, (i & 4) ? top - far_lift : -far_lift,
            (i & 2) ? z1 : z0, &v[i]);
    int zw = (v[0].z + v[3].z + v[4].z + v[7].z) / 4;
    if (zw < ZN * 16) zw = ZN * 16;
    int slot = far_slot(zw), hf = haze_f(zw);
    if (ez < z1) far_clip_quad(&v[6], &v[7], &v[2], &v[3], lit(wc, Ls, hf), slot);
    if (ez > z0) far_clip_quad(&v[5], &v[4], &v[1], &v[0], lit(wc, Ln, hf), slot);
    if (ex < x0) far_clip_quad(&v[4], &v[6], &v[0], &v[2], lit(wc, Lw, hf), slot);
    if (ex > x1) far_clip_quad(&v[7], &v[5], &v[3], &v[1], lit(wc, Le, hf), slot);
    far_roof_partial(x0,z0,x1,z1,wc,rs,pit,rc,top,v,slot,hf);
}
// Styles 1 and 2 follow the longer side. Style 3 has a north–south ridge.
static void far_dot(int x0, int z0, int x1, int z1, int sto, const u8 *wc,const u8 *rc,int rise,int style) {   // one projected anchor for the wall and a pixel-sized or larger roof
    int cx = (x0 + x1) / 2, cz = (z0 + z1) / 2; FV b; fxf(cx, -far_lift, cz, &b);
    if (b.vz < ZN * 4 || !fv_in(&b)) return;
    int zw = b.z; if (zw < 64) return;
    int s16_ = (gfx_focal << 14) / zw;                                 // pixels a unit (1/16384), same lens as the anchor
    int wp = (MAX(x1 - x0, z0 - z1) * s16_) >> 14, hp = ((sto * WALL_FULL + 40) * s16_) >> 14;
    if (wp < 1) wp = 1; if (hp < 1) hp = 1;
    int xa = b.sx - wp / 2, xb = xa + wp, ya = b.sy - hp, yb = b.sy;
    if (xb < 0 || xa >= SCREEN_W || yb < 0 || ya - ((rise*s16_)>>14) >= SCREEN_H) return;
    u32 col = lit(wc, Ls, haze_f(zw));
    u32 *p = pk(5); if (!p) return;
    p[1] = 0x28000000u | col; p[2] = FXY(xa, ya); p[3] = FXY(xb, ya); p[4] = FXY(xa, yb); p[5] = FXY(xb, yb);
    int slot=far_slot(zw); lk(p,5,slot);
    int crown=(rise*s16_)>>14;
    if(crown>0){
        // A side-on ridge has two visible ends. Looking into the gable
        // collapses them back to one point. Both cases cost one primitive.
        int w=x1-x0,d=z0-z1,along=style!=3&&w>=d;
        int len=(along?w:d)-(style==1?MIN(w,d)/2:0);
        int sx=ABS(cx-feye.vx),sz=ABS(cz-feye.vz);
        int pixels=(len*s16_)>>14;
        int span=MIN(wp,pixels*(along?sz:sx)/MAX(1,MAX(sx,sz)));
        int left=xa+(wp-span)/2;
        p=pk(span?5:4); if(!p)return;
        p[1]=(span?0x28000000u:0x20000000u)|lit(rc,Lroof,haze_f(zw));
        p[2]=FXY(xa,ya);p[3]=FXY(xb,ya);p[4]=FXY(left,ya-crown);
        if(span)p[5]=FXY(left+span,ya-crown);
        lk(p,span?5:4,slot);
    }
}
static void far_box(int x0, int z0, int x1, int z1, int sto, const u8 *wc, int rs, int pit, const u8 *rc, int windows) {
    int pitched = rs != 0;
    int top = -(sto * WALL_FULL + (pitched ? 0 : 40));
    int ex = feye.vx, ey = feye.vy + far_lift, ez = feye.vz;
    { int dx = ABS((x0 + x1) / 2 - ex), dz = ABS((z0 + z1) / 2 - ez);
      if (MAX(dx, dz) > M2U(150)) { if(pitched)far_dot(x0,z0,x1,z1,sto,wc,rc,world_roof_rise(pit,bore_roof_run(x1-x0,z0-z1,rs,3*TILE).run),rs);
        else far_card(x0,z0,x1,z1,top,wc);
        return; } }   // (far off: one face does)
    short X0 = sc16(x0 - ex), X1 = sc16(x1 - ex), Z0 = sc16(z0 - ez), Z1 = sc16(z1 - ez), Y0 = sc16(-ey), Y1 = sc16(top - ey);
    SVECTOR v[8] SVEC_ALIGN = { { X0, Y0, Z0, 0 }, { X1, Y0, Z0, 0 }, { X0, Y0, Z1, 0 }, { X1, Y0, Z1, 0 },     // the foot: NW NE SW SE
                                { X0, Y1, Z0, 0 }, { X1, Y1, Z0, 0 }, { X0, Y1, Z1, 0 }, { X1, Y1, Z1, 0 } };   // the top
    XV o[8]; gfx_xform(v, o, 8);
    int all_good = 1;
    for (int i = 0; i < 8; i++) if (!xv_good(&o[i])) { all_good = 0; break; }
    if (!all_good) {
        far_box_partial(x0, z0, x1, z1, wc, rs, pit, rc, top);
        return;
    }
    int zmid = (o[0].z + o[3].z + o[4].z + o[7].z) >> 2, zw = zmid << 4;
    int slot = far_slot(zw), hf = haze_f(zw);
    int use_win = windows && far_detail >= 2 && tex_ok && gfx_focal * sto * WALL_FULL > zw * 20;   // (windows when it stands 20 px or more)
    int widx = (x1 - x0) / TILE, widz = (z0 - z1) / TILE;
    // the walls that face the eye (at most two), then the roof
    #define WALL(A, B, C, D, L, w) { u32 col = lit(wc, L, hf); \
        if (use_win) face_win(&o[A], &o[B], &o[C], &o[D], col, (w) * 4, sto * 8, slot); else face_f4(&o[A], &o[B], &o[C], &o[D], col, slot); }
    if (ez < z1) WALL(6, 7, 2, 3, Ls, widx)                     // south: SW SE (top), SW SE (foot)
    if (ez > z0) WALL(5, 4, 1, 0, Ln, widx)                     // north: seen from the north, NE is on the left
    if (ex < x0) WALL(4, 6, 0, 2, Lw, widz)                     // west: NW SW
    if (ex > x1) WALL(7, 5, 3, 1, Le, widz)                     // east: SE NE
    #undef WALL
    if (pitched) {                                               // capped hip or gable: shared plane test for both projection paths
        BoreRoofRun r=bore_roof_run(x1-x0,z0-z1,rs,3*TILE);
        int rise=world_roof_rise(pit,r.run);
        int ix[4]={x0+r.x,x1-r.x,x1-r.x,x0+r.x};
        int iz[4]={z0-r.z,z0-r.z,z1+r.z,z1+r.z};
        SVECTOR rp[4] SVEC_ALIGN; XV R[4];
        for(int k=0;k<4;k++){
            rp[k].vx=sc16(ix[k]-ex);rp[k].vz=sc16(iz[k]-ez);
            rp[k].vy=sc16(top-rise-ey);rp[k].pad=0;
        }
        gfx_xform(rp,R,4);
        for(int k=0;k<4;k++)if(!xv_good(&R[k])){
            FV clip[8];
            for(int i=4;i<8;i++)fxf((i&1)?x1:x0,top-far_lift,(i&2)?z1:z0,&clip[i]);
            far_roof_partial(x0,z0,x1,z1,wc,rs,pit,rc,top,clip,slot,hf);
            return;
        }
        const XV *ring[4]={&o[4],&o[5],&o[7],&o[6]};
        static const u8 sh[4]={6,7,8,7};
        for(int k=0;k<4;k++){
            int n=(k+1)&3,sloped=(k&1)?r.x:r.z;
            const XV *a=ring[k],*b=ring[n];
            if(!far_roof_visible(k,r,rise,top,x0,z0,x1,z1,ex,ey,ez))continue;
            u32 col=sloped?lit(rc,Lroof*sh[k]/7,hf):lit(wc,k==0?Ln:k==1?Le:k==2?Ls:Lw,hf);
            if(ix[k]==ix[n]&&iz[k]==iz[n]){
                u32 *p=pk(4);if(!p)return;
                p[1]=0x20000000u|col;p[2]=FXY(a->x,a->y);p[3]=FXY(b->x,b->y);p[4]=FXY(R[k].x,R[k].y);lk(p,4,face_slot(a->z+b->z+R[k].z,3,slot));
            }else face_f4(a,b,&R[k],&R[n],col,slot);
        }
        if(ey<top-rise&&ix[1]>ix[0]&&iz[0]>iz[3])
            face_f4(&R[0],&R[1],&R[3],&R[2],lit(rc,Ltop,hf),slot);
    } else if(ey<top) {
        static const u8 flat[3] = { 120, 118, 114 };
        face_f4(&o[4], &o[5], &o[6], &o[7], lit(flat, Ltop, hf), slot);
    }
}
static void far_building(const FB *f, int x0, int z0, int x1, int z1) {
    int rs = FROOF(f) == 2 ? 0 : FROOF(f) == 0 ? 1 : FROOF(f) == 1 ? 2 : 3;   // (world_roof_of's flat, hip, gable, front gable)
    u8 wcol[3]; const u8 *wc = far_house_wall_rgb(f, wcol);
    const u8 *rcol = world_roof_rgb(fb_sto[f - fb] >> 5);
    far_lift = world_gh_lot((x0 + x1) / 2, (z0 + z1) / 2);
    HouseShapeRect bounds={0,0,(x1-x0)/TILE,(z0-z1)/TILE},body,wing;
    int code=fb_ft[f-fb][2]>>4;
    if(house_shape_decode(bounds,code,&body,&wing)){
        // Draw the two real, disjoint footprints on the same terrain pad.
        // The garage has its own lower ridge; never fill in the empty yard.
        far_box(x0+body.x0*TILE,z0-body.z0*TILE,x0+body.x1*TILE,z0-body.z1*TILE,
                FSTO(f),wc,rs,1+f->pad,rcol,0);
        far_box(x0+wing.x0*TILE,z0-wing.z0*TILE,x0+wing.x1*TILE,z0-wing.z1*TILE,
                1,wc,2,1,rcol,0);
    }else far_box(x0, z0, x1, z1, FSTO(f), wc, rs, 1 + f->pad, rcol, f->lot != LOT_HOUSE && f->lot != LOT_COTTAGE);
    far_lift = 0;
}
// the map's own buildings past the detail (world.c's skyline), drawn the same way
void far_box_world_shape(int x0,int z0,int x1,int z1,int sto,u16 wall15,int rs,int pit,u16 roof15,int shape){
    u8 wc[3] = { (u8)R8(wall15), (u8)G8(wall15), (u8)B8(wall15) }, rc[3] = { (u8)R8(roof15), (u8)G8(roof15), (u8)B8(roof15) };
    far_lift = world_gh_lot((x0 + x1) / 2, (z0 + z1) / 2);
    HouseShapeRect bounds={0,0,(x1-x0)/TILE,(z0-z1)/TILE},body,wing;
    if(house_shape_decode(bounds,shape,&body,&wing)){
        far_box(x0+body.x0*TILE,z0-body.z0*TILE,x0+body.x1*TILE,z0-body.z1*TILE,sto,wc,rs,pit,rc,0);
        far_box(x0+wing.x0*TILE,z0-wing.z0*TILE,x0+wing.x1*TILE,z0-wing.z1*TILE,1,wc,2,1,rc,0);
    }else far_box(x0,z0,x1,z1,sto,wc,rs,pit,rc,sto>=2);
    far_lift=0;
}
static void draw_buildings(int rx0,int ry0,int rx1,int ry1){
    (void)rx0;(void)ry0;(void)rx1;(void)ry1;
    int ns = bm_nset(); if (ns > 64) ns = 64;
    int far2 = max_bld;
    for (int i = 0; i < ns; i++) {
        const Settle *s = bm_set(i);
        int sx = ((s->x * BM_BLK + BM_BLK / 2) - fwx0) * TILE, sz = -(((s->y * BM_BLK + BM_BLK / 2) - fwy0) * TILE), rad = (s->r + 1) * BM_BLK * TILE;
        if (!in_cone(sx, sz, rad, far2)) continue;
        for (int c = fbs_lo[i]; c < fbs_hi[i]; c++) {
          int ccx = ((fbc_cx[c] * 4 + 2) * BM_BLK - fwx0) * TILE, ccz = -(((fbc_cy[c] * 4 + 2) * BM_BLK - fwy0) * TILE);
          if (!in_cone(ccx, ccz, CELL_T * TILE * 3 / 4, far2)) continue;
          { int cdx = ABS(ccx - feye.vx), cdz = ABS(ccz - feye.vz), cd = MAX(cdx, cdz) + MIN(cdx, cdz) / 2 - CELL_T * TILE * 3 / 2;   // (the nearest any of its buildings can be: none of them tall enough to show)
            if (cd > 0 && gfx_focal * bore_far_cell_storeys(fbc_info[c]) * WALL_FULL < cd * 2) continue; }
          for (int k = fbc_lo[c]; k < fbc_lo[c]+bore_far_cell_count(fbc_info[c]); k++) {
            const FB *f = &fb[k];
            int inside_window = f->bx >= world_wbx && f->bx < world_wbx + MW / BM_BLK &&
                                f->by >= world_wby && f->by < world_wby + MH / BM_BLK;
            if(inside_window)continue; // local renderer owns the entire window, including pending proxies
            u8 ft[4]; FT_GET(ft, fb_ft[k]);
            // bm_lot_foot stores the coordinates of the LAST WALL TILES (inclusive).
            // far_box takes an exclusive opposite edge. Omitting +1 shrank
            // every home in the distant pass by a full tile on both axes.
            int tx0 = f->bx * BM_BLK + ft[0] - fwx0, ty0 = f->by * BM_BLK + ft[1] - fwy0;
            int tx1 = house_foot_end_tile(f->bx, ft[2], fwx0, BM_BLK);
            int ty1 = house_foot_end_tile(f->by, ft[3], fwy0, BM_BLK);
            int x0 = tx0 * TILE, x1 = tx1 * TILE, z0 = -ty0 * TILE, z1 = -ty1 * TILE;
            int cx=(x0+x1)/2,cz=(z0+z1)/2;
            int dx=ABS(cx-feye.vx),dz=ABS(cz-feye.vz),d=MAX(dx,dz)+MIN(dx,dz)/2;
            if(d>far2||!in_cone(cx,cz,MAX(x1-x0,z0-z1)/2+TILE,far2))continue;
            int hgt = FSTO(f) * WALL_FULL;
            if (gfx_focal * hgt < d * 2) continue;                      // under two pixels tall: lost in the haze
            // Low detail changes the model, not whether the house exists.
            if(d>M2U(far_lite||far_detail==0?100:300)){
                u8 planned_rgb[3]; const u8 *wc = far_house_wall_rgb(f, planned_rgb);
                far_lift = world_gh_lot(cx, cz);
                int style=FROOF(f)==0?1:FROOF(f)==3?3:2;
                far_dot(x0,z0,x1,z1,FSTO(f),wc,world_roof_rgb(fb_sto[f-fb]>>5),
                        world_roof_rise(1+f->pad,bore_roof_run(x1-x0,z0-z1,style,3*TILE).run),style);
                far_lift = 0;
            }   // (far: one rectangle each)
            else far_building(f, x0, z0, x1, z1);
          }
        }
    }
}

// ================================================================== trees: cards facing you
#define WT_MAX 700
// Preserve cell and tree order, but walk only nonempty cells. Each run
// stores the cell index and a 1..16 count. A tree fits in 7+7+2 bits.
enum { WT_COLS=MW/4, WT_CELLS=WT_COLS*(MH/4) };
_Static_assert(MW%4==0 && MH%4==0 && MW<=128 && MH<=128 && WT_CELLS<=4096, "tree index capacity");
static u16 wt_runs[WT_CELLS], wt_tree[WT_MAX];
static int nwt, wt_nr, wt_stamp=-1;
static void window_trees(void) {
    if (wt_stamp == world_stamp) return;
    wt_stamp = world_stamp; nwt = wt_nr = 0;
    for (int cy = 0; cy < MH / 4; cy++) for (int cx = 0; cx < MW / 4; cx++) {
        int start=nwt;
        for (int y = cy * 4; y < cy * 4 + 4; y++) for (int x = cx * 4; x < cx * 4 + 4; x++) {
            char c = lifeMap[y][x]; int k = c == '3' ? 0 : c == '6' ? 1 : c == 'g' ? 2 : c == 'u' ? 3 : -1;
            if (k < 0 || nwt >= WT_MAX) continue;
            wt_tree[nwt++] = (u16)(x | (y<<7) | (k<<14));
        }
        if(nwt>start)wt_runs[wt_nr++]=(u16)(((cy*WT_COLS+cx)<<4)|(nwt-start-1));
        if(nwt==WT_MAX)return;
    }
}

static const short tree_w[4] = { 300, 300, 300, 150 }, tree_h[4] = { 470, 500, 470, 260 };
static int light_tree;                                         // the trees' shade (128 = as painted)
static void tree_card(int x, int z, int k, int big) {
    FV b; fxf(x, -world_gh(x, z), z, &b);
    if (b.vz < ZN * 4 || !fv_in(&b)) return;
    int zw = b.z; if (zw < 64) return;
    int s16_ = (gfx_focal << 14) / zw;                           // pixels a unit (1/16384), same lens as the anchor
    int hp = (tree_h[k] * big * s16_) >> 16; if (hp < 2) return;
    int wp = (tree_w[k] * big * s16_) >> 16; if (wp < 1) wp = 1;
    int x0 = b.sx - wp / 2, x1 = x0 + wp, y0 = b.sy - hp, y1 = b.sy;
    if (x1 < 0 || x0 >= SCREEN_W || y1 < 0 || y0 >= SCREEN_H) return;
    int f = haze_f(zw), L = light_tree;
    int r = L + (((hz_r * 128 / 160) - L) * f >> 8), g = L + (((hz_g * 128 / 200) - L) * f >> 8), bb = L + (((hz_b * 128 / 120) - L) * f >> 8);
    r = CLAMP(r, 0, 255); g = CLAMP(g, 0, 255); bb = CLAMP(bb, 0, 255);
    const TexRef *t = &tree_tex[k];
    u32 *p = pk(9); if (!p) return;
    p[1] = 0x2C000000u | (u32)r | ((u32)g << 8) | ((u32)bb << 16);
    p[2] = FXY(x0, y0); p[3] = (u32)t->u | ((u32)t->v << 8);
    p[4] = FXY(x1, y0); p[5] = (u32)(t->u + 15) | ((u32)t->v << 8) | ((u32)t->tpage << 16);
    p[6] = FXY(x0, y1); p[7] = (u32)t->u | ((u32)(t->v + 31) << 8);
    p[8] = FXY(x1, y1); p[9] = (u32)(t->u + 15) | ((u32)(t->v + 31) << 8);
    lk(p, 9, far_slot(zw));
}
void far_draw_local_trees(u32 horizon,int fx,int fy,int radius){
    // The configured local vegetation stays even when the speed helper
    // turns off distant trees. Only the representation changes.
    if(!tex_ok)return;
    window_trees();if(!nwt)return;
    far_local_begin(horizon);
    light_tree=CLAMP(gfx_light(0,-ONE/2,-ONE/2),60,200);
    int reach=MAX(radius*TILE,far_trees&&far_view?max_tree:0)+4*TILE;
    for(int run=0,end=0;run<wt_nr;run++){
        int code=wt_runs[run],c=code>>4,start=end;
        end+=(code&15)+1;
        int cx=c%WT_COLS,cy=c/WT_COLS;
        if(!in_cone((cx*4+2)*TILE,-(cy*4+2)*TILE,3*TILE,reach))continue;
        for(int i=start;i<end;i++){
            unsigned tree=wt_tree[i];
            int x=tree&127,y=(tree>>7)&127;
            if(world_tree_drawn(x,y)||!world_tree_visible(x,y))continue;
            int wx=x*TILE+TILE/2,wz=-(y*TILE+TILE/2);
            int local=MAX(ABS(x-fx),ABS(y-fy))<=radius;
            if(!local&&(!far_view||!far_trees||MAX(ABS(wx-feye.vx),ABS(wz-feye.vz))>max_tree))continue;
            if(gfx_room()<96)goto local_trees_done;
            tree_card(wx,wz,tree>>14,4);
        }
    }
local_trees_done:
    gfx_set_identity();
}
static void draw_trees(int rx0,int ry0,int rx1,int ry1){
    (void)rx0;(void)ry0;(void)rx1;(void)ry1;
    if(!far_trees||!tex_ok)return;
    light_tree=CLAMP(gfx_light(0,-ONE/2,-ONE/2),60,200);
    // past the map: woods and scattered trees, placed by each cell's dice
    int reach = max_tree / (CELL_T * TILE) + 1, pcx = pbx / FCB, pcy = pby / FCB;
    int wx0 = world_wbx * BM_BLK, wy0 = world_wby * BM_BLK;
    for (int cy = pcy - reach; cy <= pcy + reach; cy++) for (int cx = pcx - reach; cx <= pcx + reach; cx++) {
        int ix = cx - fc_x0, iy = cy - fc_y0; if (ix < 0 || iy < 0 || ix >= FC || iy >= FC) continue;
        int t = fcell[iy][ix]; if (t == 0xFF) continue;
        int n = 0, k = 0;
        if (t & 8) { n = 4; k = 0; } else switch (t) {
            case BT_FOREST: n = 26; k = 1; break; case BT_GRASS: n = 7; k = 0; break; case BT_BEACH: n = 5; k = 2; break;
            case BT_DESERT: n = 4; k = 3; break; case BT_ROCKY: n = 4; k = 1; break; default: n = 0;
        }
        if (!n) continue;
        int ctx = cx * CELL_T, cty = cy * CELL_T;
        int ccx = (ctx + CELL_T / 2 - fwx0) * TILE, ccz = -((cty + CELL_T / 2 - fwy0) * TILE);
        if (!in_cone(ccx, ccz, CELL_T * TILE * 3 / 4, max_tree)) continue;
        if(t&8)t=far_tree_candidates(cx,cy); // only visible candidates need lot queries
        int overlap=ctx<wx0+(MW/BM_BLK)*BM_BLK&&ctx+CELL_T>wx0&&cty<wy0+(MH/BM_BLK)*BM_BLK&&cty+CELL_T>wy0;
        u32 seed = bm_seed() ^ 0x7E3Eu;
        for (int j = 0; j < n; j++) {
            if((t&8)&&!(t&(1<<(4+j))))continue;
            u32 hsh = bm_hash(cx * 61 + j, cy * 37 - j, seed);
            int tx = ctx + (int)(hsh % CELL_T), ty = cty + (int)((hsh >> 6) % CELL_T);
            if(overlap&&tx>=wx0&&tx<wx0+(MW/BM_BLK)*BM_BLK&&ty>=wy0&&ty<wy0+(MH/BM_BLK)*BM_BLK)continue;   // (in the map: its own trees)
            int kk = k; if (t == BT_GRASS && (hsh >> 20) % 3u == 0) kk = 1;
            if (t == BT_FOREST && (hsh >> 21) % 4u == 0) kk = 0;
            tree_card((tx - fwx0) * TILE + TILE / 2, -((ty - fwy0) * TILE + TILE / 2), kk, 4 + (int)((hsh >> 24) & 1));
        }
    }
}

// ================================================================== the sky
void far_sky_sea(u32 top, u32 horizon, u32 sea) {   // (sea: below the horizon, the haze deepens into it; 0: haze all the way down)
    // where the horizon crosses the screen: a point far ahead at the eye's height
    int ax = cam.at.vx - cam.eye.vx, az = cam.at.vz - cam.eye.vz, l = isqrt(ax * ax + az * az); if (l < 1) l = 1;
    far_gte();
    SVECTOR v SVEC_ALIGN; v.vx = (short)(ax * 20000 / l); v.vz = (short)(az * 20000 / l); v.vy = 0; v.pad = 0;
    GTE_FENCE(); gte_ldv0(&v); gte_rtps(); u32 sxy; gte_stsxy(&sxy);
    gfx_set_identity();
    int hy = (s16)(sxy >> 16);
    int tr = top & 255, tg = (top >> 8) & 255, tb = (top >> 16) & 255, br = horizon & 255, bg = (horizon >> 8) & 255, bb = (horizon >> 16) & 255;
    int ytop = hy - 150;                                       // the gradient: 150 px of sky from the horizon up to the deep blue
    u32 *ot = gfx_ot() + OT_SKY;
    #define LINKP(p, n) { (p)[0] = ((u32)(n) << 24) | (*ot & 0xffffff); *ot = (u32)(p) & 0xffffff; }
    if (hy > 0) {                                              // the sky itself
        int y0 = MAX(ytop, 0), y1 = MIN(hy, SCREEN_H);
        int t0 = ytop >= 0 ? 0 : (-ytop) * 256 / 150, t1 = (y1 - ytop) * 256 / 150; t1 = MIN(t1, 256);
        u32 c0 = (u32)(tr + (((br - tr) * t0) >> 8)) | ((u32)(tg + (((bg - tg) * t0) >> 8)) << 8) | ((u32)(tb + (((bb - tb) * t0) >> 8)) << 16);
        u32 c1 = (u32)(tr + (((br - tr) * t1) >> 8)) | ((u32)(tg + (((bg - tg) * t1) >> 8)) << 8) | ((u32)(tb + (((bb - tb) * t1) >> 8)) << 16);
        if (y1 > y0) { u32 *p = (u32 *)gfx_alloc(9 * 4); if (p) {
            p[1] = 0x38000000u | c0; p[2] = FXY(0, y0); p[3] = c0; p[4] = FXY(SCREEN_W, y0); p[5] = c1; p[6] = FXY(0, y1); p[7] = c1; p[8] = FXY(SCREEN_W, y1);
            LINKP(p, 8) } }
        if (ytop > 0) { u32 *p = (u32 *)gfx_alloc(6 * 4); if (p) {          // above the gradient: the deep blue
            p[1] = 0x28000000u | top; p[2] = FXY(0, 0); p[3] = FXY(SCREEN_W, 0); p[4] = FXY(0, MIN(ytop, SCREEN_H)); p[5] = FXY(SCREEN_W, MIN(ytop, SCREEN_H));
            LINKP(p, 5) } }
    }
    if (sea && hy < SCREEN_H) {   // the open sea: from the haze at the horizon, deepening over 70 px, then the deep colour
        // (linked first: the table draws the last linked first, so the bands lie over the sea's fill)
        {   // waves: bands of lighter and darker water at geometric distances (they bunch up towards the horizon), drifting with the swell
            static int swell; swell++;
            int hh = -cam.eye.vy; if (hh < 60) hh = 60; if (hh > 4000) hh = 4000;
            int sr = sea & 255, sg = (sea >> 8) & 255, sb = (sea >> 16) & 255;
            int ph = (swell * 3) & 255;                                   // 0..255 = one band step
            int yprev = SCREEN_H + 40;
            for (int k = 0; k < 21; k++) {
                int bs = 700 << (k / 3), dd = bs + bs * ((k % 3) * 170 + ((ph * 170) >> 8)) / 510;   // (three bands to each doubling of distance)
                int y = hy + (gfx_focal * hh) / dd;
                if (y >= yprev) continue;
                if (!(k & 1)) { int y0 = MAX(y, hy + 1), y1 = MIN(yprev, SCREEN_H);   // the lit bands
                    if (y1 > y0 && y0 < SCREEN_H) { int dl = 13 - k / 2; if (dl < 4) dl = 4;
                        u32 c = (u32)MIN(255, sr + dl) | ((u32)MIN(255, sg + dl + 6) << 8) | ((u32)MIN(255, sb + dl + 8) << 16);
                        u32 *q = (u32 *)gfx_alloc(6 * 4); if (q) { q[1] = 0x28000000u | c; q[2] = FXY(0, y0); q[3] = FXY(SCREEN_W, y0); q[4] = FXY(0, y1); q[5] = FXY(SCREEN_W, y1); LINKP(q, 5) } } }
                yprev = y;
            }
        }
        int yb = hy + 70, y0 = MAX(hy, 0), y1 = MIN(yb, SCREEN_H);
        if (y1 > y0) { u32 *p = (u32 *)gfx_alloc(9 * 4); if (p) {
            int t0 = (y0 - hy) * 256 / 70, t1 = (y1 - hy) * 256 / 70;
            int sr = sea & 255, sg = (sea >> 8) & 255, sb = (sea >> 16) & 255;
            u32 c0 = (u32)(br + (((sr - br) * t0) >> 8)) | ((u32)(bg + (((sg - bg) * t0) >> 8)) << 8) | ((u32)(bb + (((sb - bb) * t0) >> 8)) << 16);
            u32 c1 = (u32)(br + (((sr - br) * t1) >> 8)) | ((u32)(bg + (((sg - bg) * t1) >> 8)) << 8) | ((u32)(bb + (((sb - bb) * t1) >> 8)) << 16);
            p[1] = 0x38000000u | c0; p[2] = FXY(0, y0); p[3] = c0; p[4] = FXY(SCREEN_W, y0); p[5] = c1; p[6] = FXY(0, y1); p[7] = c1; p[8] = FXY(SCREEN_W, y1);
            LINKP(p, 8) } }
        if (yb < SCREEN_H) { u32 *p = (u32 *)gfx_alloc(6 * 4); if (p) {
            p[1] = 0x28000000u | sea; p[2] = FXY(0, MAX(yb, 0)); p[3] = FXY(SCREEN_W, MAX(yb, 0)); p[4] = FXY(0, SCREEN_H); p[5] = FXY(SCREEN_W, SCREEN_H);
            LINKP(p, 5) } }
    } else if (hy < SCREEN_H) { int y0 = MAX(hy, 0); u32 *p = (u32 *)gfx_alloc(6 * 4); if (p) {   // below the horizon (the land covers it): haze
        p[1] = 0x28000000u | horizon; p[2] = FXY(0, y0); p[3] = FXY(SCREEN_W, y0); p[4] = FXY(0, SCREEN_H); p[5] = FXY(SCREEN_W, SCREEN_H);
        LINKP(p, 5) } }
    #undef LINKP
}
void far_sky(u32 top, u32 horizon) { far_sky_sea(top, horizon, 0); }

// ================================================================== the frame
static int far_on_frame,far_local_ready;
int far_begin(u32 horizon) {
    far_prims=0;far_on_frame=0;far_local_ready=0; far_nclip = far_ncone = far_nquad = 0; far_hb[0] = far_hb[1] = far_hb[2] = 0;   // (a frame without the far pass reads 0, not the last one's)
    if(world_zone!=ZONE_CITY||world_wbx<0)return 0;
    if(!tex_ok)far_tex(); // local vegetation also uses this atlas
    hz_r = horizon & 255; hz_g = (horizon >> 8) & 255; hz_b = (horizon >> 16) & 255;
    fwx0 = world_wbx * BM_BLK; fwy0 = world_wby * BM_BLK;
    { int ptx = (cam.at.vx >> 8) + fwx0, pty = (-cam.at.vz >> 8) + fwy0; pbx = ptx / BM_BLK; pby = pty / BM_BLK; }
    { extern void bm_hill_center(int bx, int by); bm_hill_center(pbx, pby); }
    cells_follow(24);
    if(!far_setup())return 0;
    far_local_ready=1;far_gte();far_on_frame=1;
    return 1;
}
int far_reach_m(void) { return far_on_frame ? far_reach_u / 213 : -1; }
void far_resume(void){if(far_on_frame)far_gte();}
void far_local_begin(u32 horizon){
    if(!far_local_ready){
        // Even "near only" needs the same clipped, terrain-anchored boxes.
        hz_r=horizon&255;hz_g=(horizon>>8)&255;hz_b=(horizon>>16)&255;
        int view=far_view;far_view=1;far_setup();far_view=view;hz_max=0;
        far_local_ready=1;
    }
    far_gte();
}
void far_draw_pending(u32 horizon){
    far_local_begin(horizon);
    for(int wy=0;wy<MH/BM_BLK;wy++)for(int wx=0;wx<MW/BM_BLK;wx++){
        int bx=world_wbx+wx,by=world_wby+wy;
        if(world_stream_block_model_state(bx,by)!=STREAM_MODEL_GENERATING)continue;
        BInfo b;LotPlan p;u8 ft[5],sty,col,pit,wc[3];
        bm_block(bx,by,&b);
        if(!bm_lot_foot(bx,by,&b,ft,&p))continue;
        int x=wx*BM_BLK*TILE,z=-wy*BM_BLK*TILE;
        int x0=x+ft[0]*TILE,x1=x+(ft[2]+1)*TILE,z0=z-ft[1]*TILE,z1=z-(ft[3]+1)*TILE;
        int sto=bm_storeys(&b),cx=(x0+x1)/2,cz=(z0+z1)/2;
        if(!in_cone(cx,cz,2*BM_BLK*TILE,M2U(150)))continue;
        world_roof_of(bx,by,&b,ft,&p,&sty,&col,&pit);
        const u8 *rc=world_roof_rgb(col);
        if(ft[4]&&bm_gen>=7&&p.type)world_plan_wall_rgb((p.pal*2+p.wall)%6,wc);
        else memcpy(wc,wallc[b.lot==LOT_TOWER?8:(b.h>>20)%8u],3);
        int rs=sty==2?0:sty==0?1:sty==3?3:2;
        far_lift=world_gh_lot(cx,cz);
        if(ft[4]&&p.type==HT_L&&p.wx1){
            int a=p.wx0,bx1=p.wx1+1;
            if(a<p.x0)bx1=p.x0;else a=p.x1+1;
            far_box(x+p.x0*TILE,z-p.y0*TILE,x+(p.x1+1)*TILE,z-(p.y1+1)*TILE,sto,wc,rs,pit,rc,0);
            if(a<bx1)far_box(x+a*TILE,z-p.wy0*TILE,x+bx1*TILE,z-(p.wy1+1)*TILE,1,wc,2,1,rc,0);
        }else far_box(x0,z0,x1,z1,sto,wc,rs,pit,rc,0);
        far_lift=0;
    }
}
void far_draw(int rx0, int ry0, int rx1, int ry1) {
    if(!far_on_frame)return;
    far_gte();
    int t0 = gfx_hb(); draw_land(rx0, ry0, rx1, ry1); int t1 = gfx_hb(); int p1 = far_prims;
    draw_buildings(rx0, ry0, rx1, ry1); int t2 = gfx_hb(); int p2 = far_prims;
    draw_trees(rx0, ry0, rx1, ry1); int t3 = gfx_hb();
    far_hb[0] = t1 - t0; far_hb[1] = t2 - t1; far_hb[2] = t3 - t2; far_np[0] = p1; far_np[1] = p2 - p1; far_np[2] = far_prims - p2;
    gfx_set_identity();
}
