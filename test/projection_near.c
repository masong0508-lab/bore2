/* Include the real static near-plane projector; unused world code is discarded. */
#include <assert.h>
#define AB_CFG 1
#define NC_STAT 1
#include "../src/world.c"

u32 *projection_packets(void);
volatile u8 ab_par[20];
s16 bfs_par[MH][MW] __attribute__((aligned(8)));

/* Input channels are bytes; all subsequent vertices are convex
 * interpolations. Compare the production interpolators/packers with a
 * nonnegative weighted-sum oracle, including reversed and constant ranges. */
static void test_near_attributes(void) {
    static const int fractions[] = {0,1,2047,2048,2049,4095,4096};
    unsigned checked = 0;
    for (int a = 0; a < 256; a++) for (int b = 0; b < 256; b++) {
        NV p = {.z=500,.u=a<<8,.v=b<<8,.r=a,.g=b,.b=a^b};
        NV q = {.z=500,.u=b<<8,.v=a<<8,.r=b,.g=a,.b=255-(a^b)};
        nq_u0 = nq_v0 = MIN(a,b); nq_u1 = nq_v1 = MAX(a,b);
        for (unsigned j = 0; j <= sizeof fractions / sizeof *fractions; j++) {
            NV n = {0};
            int t = j == sizeof fractions / sizeof *fractions ? 2048 : fractions[j];
            if (j == sizeof fractions / sizeof *fractions) nc_mid(&n,&p,&q);
            else nc_lerp(&n,&p,&q,t);
            int r = ((4096-t)*p.r+t*q.r)/4096;
            int g = ((4096-t)*p.g+t*q.g)/4096;
            int blue = ((4096-t)*p.b+t*q.b)/4096;
            int u = ((4096-t)*p.u+t*q.u)/4096;
            int v = ((4096-t)*p.v+t*q.v)/4096;
            assert(n.r==r && n.g==g && n.b==blue && n.u==u && n.v==v);
            assert(n.r>=0 && n.r<=255 && n.g>=0 && n.g<=255 && n.b>=0 && n.b<=255);
            assert(n.u>=nq_u0*256 && n.u<=nq_u1*256 && n.v>=nq_v0*256 && n.v<=nq_v1*256);
            assert(nc_rgb(&n)==((u32)r|((u32)g<<8)|((u32)blue<<16)));
            u = CLAMP((u+NC_UVR)>>8,nq_u0,nq_u1);
            v = CLAMP((v+NC_UVR)>>8,nq_v0,nq_v1);
            assert(nc_uv(&n)==((u32)u|((u32)v<<8)));
            checked++;
        }
    }
    printf("near attributes: %u byte-endpoint/interpolation/rounding cases\n",checked);
}

/* Exercise the actual near decisions around every positive quotient
 * boundary. The screen rectangle isolates the ratio from the separate
 * large-polygon rule; depth zero also avoids the per-frame split budget. */
static void test_near_ratio(void) {
    XV v[4] = {{100,100,0},{140,100,0},{100,120,0},{140,120,0}};
    NV p[4] = {{.x=-30,.y=-10,.sx=100,.sy=100},
               {.x=30,.y=-10,.sx=160,.sy=100},
               {.x=30,.y=10,.sx=160,.sy=120},
               {.x=-30,.y=10,.sx=100,.sy=120}};
    u32 *base = projection_packets();
    world_fp = nc_loose = 0; nq_tex = 1; nq_cull = 0;
    gfx_fog_on = 0; gfx_floor_pass = 0; gfx_zbias = gfx_zbase = 0;
    nq_u0 = nq_v0 = nq_u1 = nq_v1 = 0;
    unsigned checked = 0;
    for (int z = Z_NEAR; z < NC_NEAR_TP; z++) {
        int quotient = z/6;
        const int deltas[] = {0,quotient-1,quotient,quotient+1,z,65535-z};
        for (unsigned i = 0; i < sizeof deltas / sizeof *deltas; i++) {
            int dz = deltas[i];
            v[0].z = v[2].z = z; v[1].z = v[3].z = z+dz;
            assert(nc_need4(&v[0],&v[1],&v[2],&v[3])==(dz>z/6));
            checked++;
        }
    }
    for (int setting = 0; setting < 256; setting++) {
        ab_par[4] = (u8)setting; nc_tick++;
        int divisor = setting ? setting : 6;
        for (int z = NC_Z; z < NC_NEAR_TP; z++) {
            int quotient = z/divisor;
            const int deltas[] = {MAX(0,quotient-1),quotient,quotient+1,z,65535-z};
            for (unsigned i = 0; i < sizeof deltas / sizeof *deltas; i++) {
                int dz = deltas[i];
                p[0].z = p[3].z = z; p[1].z = p[2].z = z+dz;
                gfx_pk_next = (char *)base;
                assert(nc_piece_action(&p[0],&p[1],&p[2],&p[3],0)==(dz>z/divisor));
                checked++;
            }
        }
    }
    ab_par[4] = 0; nc_loose = 1;
    p[1].sx = p[2].sx = 200; /* Wider than the loose path's 96-pixel gate. */
    for (int z = NC_LOOSE_Z; z < NC_NEAR_TP; z++) {
        const int deltas[] = {z/4-1,z/4,z/4+1,z,65535-z};
        for (unsigned i = 0; i < sizeof deltas / sizeof *deltas; i++) {
            int dz = deltas[i];
            p[0].z = p[3].z = z; p[1].z = p[2].z = z+dz;
            gfx_pk_next = (char *)base;
            assert(nc_piece_action(&p[0],&p[1],&p[2],&p[3],0)==(dz>z/4));
            checked++;
        }
    }
    nc_loose = 0;
    printf("near ratio: %u production decisions, all 255 configured divisors and default\n",checked);
}

/* Recorded packet streams protect split direction, clipping, UV/color
 * interpolation, painter order and the existing per-frame piece budget
 * while the native taxi replay checks the stock-RAM call stack. */
static u32 near_hash_word(u32 h, u32 v) {
    for (int i = 0; i < 4; i++) { h = (h ^ (v & 255)) * 16777619u; v >>= 8; }
    return h;
}
static u32 near_packet_hash(u32 h, const u32 *base) {
    const u32 *end = (const u32 *)gfx_pk_next;
    h = near_hash_word(h, (u32)(end - base));
    for (const u32 *p = base; p < end; ) {
        unsigned n = p[0] >> 24, link = p[0] & 0xffffff;
        assert(n == 8 || n == 12);
        assert(p + n + 1 <= end);
        if (link) {
            link = ((link - ((u32)(uintptr_t)base & 0xffffff)) & 0xffffff) / 4 + 1;
            assert(link <= (u32)(p - base));
        }
        h = near_hash_word(h, n);
        h = near_hash_word(h, link);
        for (unsigned i = 1; i <= n; i++) h = near_hash_word(h, p[i]);
        p += n + 1;
    }
    return h;
}
static void test_near_subdivision(void) {
    static const int points[][4][3] = {
        {{-80,-60,500},{80,-60,500},{80,60,500},{-80,60,500}},
        {{-120,-80,20},{120,-80,500},{120,80,500},{-120,80,20}},
        {{-120,-80,500},{120,-80,20},{120,80,500},{-120,80,500}},
        {{-120,-80,20},{120,-80,20},{120,80,500},{-120,80,20}},
        {{-120,-80,20},{120,-80,20},{120,80,20},{-120,80,20}},
        {{-6000,-4000,64},{6000,-4000,12000},{6000,4000,12000},{-6000,4000,64}},
        {{-6000,-4000,64},{6000,-4000,64},{6000,4000,12000},{-6000,4000,12000}},
        {{3000,3000,500},{4000,3000,500},{4000,4000,500},{3000,4000,500}},
        {{-300,-180,56},{300,-180,2100},{300,180,2100},{-300,180,56}},
    };
    static const int lenses[] = {200,230,260,320};
    /* Captured before the stack-lifetime repair at 8b053f9. Link addresses
     * are normalized to packet offsets; all emitted GPU words stay exact. */
    static const u32 expected[] = {0x5cfb92c5u,0x6a7fd86du,0x586ba535u,
        0x042fb90du,0xf59c39c5u,0x7966a9f5u,0x3eb3fe85u,0xf59c39c5u,0xbc78c939u};
    int cases = 0, depth_limits = 0;
    gfx_fog_on = 0; gfx_floor_pass = 0; gfx_zbias = gfx_zbase = 0;
    nq_tp = 0x00560000u; nq_cl = 0x01230000u;
    nq_u0 = nq_v0 = 0; nq_u1 = nq_v1 = 63;
    for (unsigned shape = 0; shape < sizeof points / sizeof *points; shape++) {
        u32 hash = 2166136261u;
        for (unsigned f = 0; f < sizeof lenses / sizeof *lenses; f++) {
            gfx_set_focal(lenses[f]);
            for (int flags = 0; flags < 16; flags++) {
                NV p[4] = {{0}};
                world_fp = flags & 1; nc_loose = !!(flags & 2);
                nq_tex = !!(flags & 4); nq_cull = !!(flags & 8);
                for (int i = 0; i < 4; i++) {
                    p[i].x = points[shape][i][0]; p[i].y = points[shape][i][1]; p[i].z = points[shape][i][2];
                    p[i].u = (i == 1 || i == 2) ? 63 << 8 : 0;
                    p[i].v = i >= 2 ? 63 << 8 : 0;
                    p[i].r = 40 + i * 55; p[i].g = 210 - i * 45; p[i].b = 70 + i * 35;
                    nc_proj(&p[i]);
                }
                u32 *base = projection_packets();
                nc_tick++; gfx_overflow = 0; memset(dbg_nc, 0, sizeof dbg_nc);
                nc_piece(&p[0], &p[1], &p[2], &p[3], 0);
                assert(gfx_overflow == 0);
                depth_limits += dbg_nc[2];
                hash = near_packet_hash(hash, base);
                hash = near_hash_word(hash, (u32)dbg_nc[1]);
                hash = near_hash_word(hash, (u32)dbg_nc[2]);
                cases++;
            }
        }
        if (hash != expected[shape]) {
            fprintf(stderr, "near subdivision fixture %u: %08x != %08x\n", shape, hash, expected[shape]);
            assert(0);
        }
    }
    assert(depth_limits > 0);
    world_fp = nc_loose = 0;
    printf("near subdivision: %d packet streams, %d full-detail depth limits\n", cases, depth_limits);
}

// A tall building keeps its crest when the renderer exchanges the tiled
// roof for a distant shell. Use the real near-corner field in all three styles.
static void test_roof_crest(void){
    const int b=1,l=2;
    b_x0[b]=b_y0[b]=2;b_top[b]=l;b_rect_set(b,1);
    for(int w=2;w<=14;w+=2)for(int d=2;d<=14;d+=2)for(int style=1;style<=3;style++){
        b_x1[b]=1+w;b_y1[b]=1+d;
        b_sty[b]=style==1?0:1;b_pit[b]=style==3?17:1;
        int pitch=roof_begin_profile(b,l,170);
        int h=rh_get(l,2+w/2,2+d/2);
        BoreRoofRun far=bore_roof_run(w*TILE,d*TILE,style,3*TILE);
        assert(h>0 && ABS(h*pitch-far.run*170/TILE)<=h/2);
        assert(rh_get(l,2,2)==0);
    }
    b_rect_set(b,0);
    assert(roof_begin_profile(b,l,170)==170 && rc_rect_b==0);
    b_top[b]=b_sty[b]=b_pit[b]=0;
    b_x0[b]=b_y0[b]=b_x1[b]=b_y1[b]=0;
}
/* Compare exact production row folding and roof grouping with the old
 * decisions. Exercise city ownership, hidden buildings, mixed masks,
 * map/range edges, packed height fields and analytic roof profiles. */
static int roof_merge_reference(int l,int x,int y,int b,int k){
    if(x+k>MW||y+k>MH)return 0;
    for(int j=0;j<k;j++)for(int i=0;i<k;i++)
        if(!rm_get(l,x+i,y+j)||bld[y+j][x+i]!=b||!in_range(x+i,y+j))return 0;
    int h00=rh_get(l,x,y),ax=rh_get(l,x+1,y)-h00,ay=rh_get(l,x,y+1)-h00;
    for(int j=0;j<=k;j++)for(int i=0;i<=k;i++)
        if(rh_get(l,x+i,y+j)!=h00+i*ax+j*ay)return 0;
    return 1;
}
static unsigned roof_rng=0x93262a31u;
static unsigned roof_rand(void){roof_rng=roof_rng*1664525u+1013904223u;return roof_rng>>8;}
static void check_gradient(int x,int y){
    int a=rh_get(0,x,y),b=rh_get(0,x+1,y),c=rh_get(0,x,y+1),d=rh_get(0,x+1,y+1);
    int sx,sz;
    roof_gradient(0,x,y,&sx,&sz);
    assert(sx==b+d-a-c && sz==a+b-c-d);
}
static void test_roof_detail(void){
    unsigned seed=roof_rng;
    rc_rect_b=1;
    b_x0[1]=b_y0[1]=2;
    // Include one tile outside each eave, odd ridges and narrow buildings.
    for(int w=1;w<=20;w++)for(int d=1;d<=20;d++){
        b_x1[1]=1+w;b_y1[1]=1+d;
        for(rc_axis=0;rc_axis<=2;rc_axis++)
            for(int y=1;y<=2+d;y++)for(int x=1;x<=2+w;x++)check_gradient(x,y);
    }
    rc_rect_b=rc_axis=0;
    b_x0[1]=b_y0[1]=b_x1[1]=b_y1[1]=0;
    for(int y=0;y<=MH;y++)for(int x=0;x<=MW;x++){
        rh_set(0,x,y,roof_rand()%4);
        if(x<MW&&y<MH&&(roof_rand()&1))rm_set(0,x,y);
    }
    for(int y=0;y<=MH;y++)for(int x=0;x<=MW;x++){
        if(x<MW&&y<MH){
            check_gradient(x,y);
            int edges=(!rmask(0,x,y+1)) | ((!rmask(0,x+1,y))<<1) |
                      ((!rmask(0,x,y-1))<<2) | ((!rmask(0,x-1,y))<<3);
            assert(roof_exposed(0,x,y)==edges);
        }
        int nw=rmask(0,x-1,y-1),ne=rmask(0,x,y-1),sw=rmask(0,x-1,y),se=rmask(0,x,y);
        for(rc_sty=1;rc_sty<=2;rc_sty++){
            int lip=rc_sty==2?17:34;
            int ox=!ne&&!se?lip:!nw&&!sw?-lip:0;
            int oz=!sw&&!se?-lip:!nw&&!ne?lip:0;
            SVECTOR v;
            roof_corner(0,x,y,&v,0,170);
            assert(v.vx==x*TILE+ox && v.vz==-y*TILE+oz);
        }
    }
    rc_sty=0;
    cc_begin(&cc_roof,2,3);
    assert(cc_roof_at(2,3)==&cc_roof.v[0][0]);
    assert(cc_roof_at(2+CW,3+CW)==&cc_roof.v[CW][CW]);
    assert(cc_roof.valid[0]==1u && cc_roof.valid[CW]==(1u<<CW));
    cc_begin(&cc_roof,2,3);
    for(int i=0;i<=CW;i++)assert(!cc_roof.valid[i]);
    memset(roofM,0,sizeof roofM);memset(roofH,0,sizeof roofH);roof_rng=seed;
    puts("Roof detail: gradients, gable edges, eaves and cache reset PASS");
}
static void test_roof_group_rows(void){
    int zone=world_zone,wbx=world_wbx;
    int checked=0,accepted=0,rows=0;
    for(int n=0;n<3000;n++){
        TileView tv;
        // Assign by member rather than relying on struct member aliasing.
        tv=(TileView){(int)(roof_rand()%65536)-32768,(int)(roof_rand()%65536)-32768,
            (int)(roof_rand()%65536)-32768,(int)(roof_rand()%8193)-4096,
            (int)(roof_rand()%8193)-4096,(int)(roof_rand()%8193)-4096,
            (int)(roof_rand()%8193)-4096,(int)(roof_rand()%8193)-4096,
            (int)(roof_rand()%8193)-4096};
        int y=(int)(roof_rand()%MH);TileView row=tile_view_row(&tv,y);
        for(int x=0;x<MW;x++){
            int a,b,c,d,e,f;tile_view(&tv,x,y,&a,&b,&c);tile_view(&row,x,0,&d,&e,&f);
            assert(a==d&&b==e&&c==f&&tile_seen(&tv,x,y)==tile_seen(&row,x,0));rows++;
        }
    }
    for(int n=0;n<12000;n++){
        int k=n&1?2:4,x=(int)(roof_rand()%(MW-k+1)),y=(int)(roof_rand()%(MH-k+1)),b=n%3,l=0;
        world_zone=(n&2)?ZONE_CITY:ZONE_HOME;world_wbx=(n&4)?0:-1;
        b_str[1]=(n&8)!=0;b_str[2]=(n&16)!=0;
        rx0=x-(n&1);ry0=y-(n&1);rx1=x+k-1-(n%5==0);ry1=y+k-1-(n%7==0);
        rc_rect_b=0;
        for(int j=0;j<k;j++)for(int i=0;i<k;i++){
            bld[y+j][x+i]=(u8)b;
            rm_set(l,x+i,y+j);
        }
        for(int j=0;j<=k;j++)for(int i=0;i<=k;i++)
            rh_set(l,x+i,y+j,(n&32)?(i<=3?i:3):(n&64)?(int)(roof_rand()%4):2);
        if(n%5==1)bld[y][x]=(u8)((b+1)%3);
        if(n%5==2)roofM[l][y][x>>5]&=~(1u<<(x&31));
        if(n%5==3){rc_rect_b=1;rc_axis=n%3;b_x0[1]=(u8)x;b_y0[1]=(u8)y;b_x1[1]=(u8)(x+k-1);b_y1[1]=(u8)(y+k-1);}
        int old=roof_merge_reference(l,x,y,b,k),now=roof_merge_ok(l,x,y,b,k);
        assert(old==now);accepted+=now;checked++;
    }
    // Sweep both axes and both merge sizes through odd and even ridges.
    // Include the flat tile on odd spans and groups crossing a bit seam.
    world_zone=ZONE_CITY; world_wbx=0; b_str[1]=1; rc_rect_b=1;
    for(int y=23;y<43;y++)for(int x=23;x<43;x++){bld[y][x]=1;rm_set(0,x,y);}
    b_x0[1]=b_y0[1]=23;
    for(int width=2;width<=20;width++){
        b_x1[1]=b_y1[1]=22+width;
        for(int axis=1;axis<=2;axis++)for(int k=2;k<=4;k+=2)for(int i=0;i+k<=width;i++){
            rc_axis=axis;
            int x=23+(axis==2?i:0),y=23+(axis==1?i:0);
            int now=roof_merge_ok(0,x,y,1,k);
            assert(now==roof_merge_reference(0,x,y,1,k));
            accepted+=now;checked++;
        }
    }
    rc_axis=0;
    memset(roofM,0,sizeof roofM);memset(roofH,0,sizeof roofH);memset(bld,0,sizeof bld);
    memset(b_str,0,sizeof b_str);rc_rect_b=0;world_zone=zone;world_wbx=wbx;
    assert(accepted>100&&accepted<checked);
    printf("Roof groups: %d exact decisions (%d accepted); %d row projection parity cases\n",checked,accepted,rows);
}
static void door_box_reference(int xa,int xb,int ya,int yb,int za,int zb,int r,int g,int b){
    SVECTOR a,bb,c,d;
    #define BOX(xa, xb, ya, yb, za, zb) { \
        setVector(&a, xb, ya, za); setVector(&bb, xa, ya, za); setVector(&c, xb, yb, za); setVector(&d, xa, yb, za); wquad_f(&a, &bb, &c, &d, r, g, b, 1); \
        setVector(&a, xa, ya, zb); setVector(&bb, xb, ya, zb); setVector(&c, xa, yb, zb); setVector(&d, xb, yb, zb); wquad_f(&a, &bb, &c, &d, r, g, b, 1); \
        setVector(&a, xa, ya, za); setVector(&bb, xa, ya, zb); setVector(&c, xa, yb, za); setVector(&d, xa, yb, zb); wquad_f(&a, &bb, &c, &d, r * 3 / 4, g * 3 / 4, b * 3 / 4, 1); \
        setVector(&a, xb, ya, zb); setVector(&bb, xb, ya, za); setVector(&c, xb, yb, zb); setVector(&d, xb, yb, za); wquad_f(&a, &bb, &c, &d, r * 3 / 4, g * 3 / 4, b * 3 / 4, 1); \
        setVector(&a, xa, ya, za); setVector(&bb, xb, ya, za); setVector(&c, xa, ya, zb); setVector(&d, xb, ya, zb); wquad_f(&a, &bb, &c, &d, r * 5 / 4, g * 5 / 4, b * 5 / 4, 1); }
    BOX(xa,xb,ya,yb,za,zb)
    #undef BOX
}
static void test_door_shared_projection(void){
    Camera prior=cam;int oldf=gfx_focal,oldlift=gfx_lift,oldfp=world_fp,oldloose=nc_loose;
    extern int gfx_grade;int oldgrade=gfx_grade;
    static u32 saved[4096];
    unsigned cases=0,nonempty=0;
    for(int lens=200;lens<=320;lens+=30)for(int z=40;z<=1600;z+=130)for(int side=0;side<4;side++)for(int flags=0;flags<4;flags++){
        cam.view=(MATRIX){{{4096,0,0},{0,4096,0},{0,0,4096}},{0,0,z}};
        if(side&1){cam.view.m[0][0]=0;cam.view.m[0][2]=4096;cam.view.m[2][0]=-4096;cam.view.m[2][2]=0;}
        if(side&2)for(int i=0;i<3;i++){cam.view.m[0][i]=-cam.view.m[0][i];cam.view.m[2][i]=-cam.view.m[2][i];}
        gfx_lift=(flags&1)?57:0;gfx_set_identity();gfx_set_focal(lens);
        world_fp=flags&1;nc_loose=(flags>>1)&1;gfx_grade=flags&1;
        gfx_floor_pass=0;gfx_zbias=gfx_zbase=0;
        u32 *base=projection_packets();nc_tick++;gfx_overflow=0;
        door_box_reference(-74,74,-190,0,24,-24,150,99,30);
        size_t n=(size_t)(gfx_pk_next-(char*)base);
        assert(n<=sizeof saved&&!gfx_overflow);memcpy(saved,base,n);nonempty+=n!=0;
        projection_packets();nc_tick++;gfx_overflow=0;
        door_box(-74,74,-190,0,24,-24,150,99,30);
        assert((size_t)(gfx_pk_next-(char*)base)==n&&!gfx_overflow&&!memcmp(saved,base,n));cases++;
    }
    // All ordinary local marks, both sides of map boundaries, and a full
    // 160-entry crowd match the old unsigned-coordinate behavior.
    world_doors_reset();
    int x[160],y[160];
    for(int i=0;i<160;i++){
        x[i]=(int)(roof_rand()%100)-10;y[i]=(int)(roof_rand()%100)-10;world_door_mark(x[i],y[i]);
    }
    for(int Y=0;Y<MH;Y++)for(int X=0;X<MW;X++){
        int expected=0;
        for(int i=0;i<160;i++)if(ABS((int)(u16)x[i]-X)<=1&&ABS((int)(u16)y[i]-Y)<=1){expected=1;break;}
        assert(door_busy(X,Y)==expected);
    }
    world_doors_reset();cam=prior;gfx_lift=oldlift;gfx_set_identity();gfx_set_focal(oldf);world_fp=oldfp;nc_loose=oldloose;gfx_grade=oldgrade;
    assert(nonempty>100);
    printf("Door renderer: %u exact packet streams (%u nonempty); %d presence checks; 20 -> 8 vertices per box PASS\n",cases,nonempty,MW*MH);
}
// Flat city so that the sightline tests control the height above each lot.
int ram8, dbg_miss[4];
void *xalloc(u32 size) { assert(0); return NULL; }
int bm_ground_corner(int x, int y) { return 0; }

static void test_street_view(void) {
    for(int bit=0;bit<32;bit++) {
        assert(prop_offset(1u<<bit)==bit);
        assert(prop_offset(~0u<<bit)==bit);
    }
    Camera saved = cam;
    int zone = world_zone, wx = world_wbx, wy = world_wby;
    int oldfp = world_fp, preview = world_roof_show, oldn = nbld;
    world_zone = ZONE_CITY; world_wbx = world_wby = 0;
    world_fp = world_roof_show = 0;
    nbld = 2;
    for (int i=1; i<=2; i++) {
        b_x0[i] = 10 + (i-1)*5; b_x1[i] = b_x0[i]+1;
        b_y0[i] = 12; b_y1[i] = 13; b_top[i] = 0;
    }
    int mid = 10*TILE+TILE/2;
    cam.at = (VECTOR){mid, -190, -mid};
    cam.eye = (VECTOR){mid, -540, -16*TILE};
    see_through(0,10,10,1);
    assert(b_see[1]==STREET_CUT && !b_see[2]); // the adjacent house keeps its roof
    assert(tree_blocks_view(10,11,0,40*IZ));
    assert(!tree_blocks_view(10,9,0,40*IZ));
    assert(!tree_blocks_view(11,11,0,40*IZ));
    assert(!tree_blocks_view(10,17,0,40*IZ));
    cam.eye.vy = -3800;
    see_through(0,10,10,1);
    assert(!b_see[1] && !tree_blocks_view(10,12,0,40*IZ));
    cam.eye.vy = -540;
    see_through(0,10,10,0);
    assert(!b_see[1]); // Full Walls
    world_roof_show = 1; see_through(0,10,10,1);
    assert(!b_see[1]); // roof preview
    world_roof_show = 0; cam.eye.vz = -5*TILE;
    see_through(1,10,12,1);
    for (int i=0;i<5;i++) { see_through(0,10,11,1); assert(b_see[1]); }
    see_through(0,10,11,1); assert(!b_see[1]);
    world_zone=zone; world_wbx=wx; world_wby=wy; world_fp=oldfp;
    world_roof_show=preview; nbld=oldn; cam=saved;
}

void test_near_projection(void) {
    test_street_view();
    // A square hip and both gable orientations must preserve two broad
    // slopes in the non-city skyline. A pointed pyramid emits only triangles.
    for(int style=1;style<=3;style++){
        u32 *packets=projection_packets();
        skyline_roof(-400,5900,400,5100,-120,style,1,RGB(8,12,16),RGB(22,20,18));
        int broad=0;
        for(u32 *p=packets;p<(u32 *)gfx_pk_next;p+=1+(p[0]>>24)){
            if((p[1]>>24)==0x28){assert(p[4]!=p[5]);broad++;}
        }
        assert(broad==2);
    }
    test_roof_crest();
    test_roof_detail();
    test_roof_group_rows();
    test_door_shared_projection();
    test_near_attributes();
    test_near_ratio();
    const int lenses[] = {230, 260, 200, 320};
    const int depths[] = {56, 80, 100, 115, 129, 130, 131, 160, 200, 500,
                          1024, 2599, 2600, 8192, 16000};
    int checked = 0;
    for (unsigned f = 0; f < sizeof lenses / sizeof *lenses; f++) {
        gfx_set_focal(lenses[f]);
        for (unsigned d = 0; d < sizeof depths / sizeof *depths; d++) {
            for (int x = -128; x <= 128; x += 32) {
                for (int y = -128; y <= 128; y += 32) {
                    NV n = {.x = x, .y = y, .z = depths[d]};
                    SVECTOR v = {(short)x, (short)y, (short)depths[d], 0};
                    int sx, sy, z;
                    nc_proj(&n);
                    assert(gfx_project(&v, &sx, &sy, &z));
                    /* The C GTE rounds its reciprocal through float; allow
                     * one pixel there, never the old lens's 6+ pixel seam. */
                    assert(ABS(sx - n.sx) <= 1 && ABS(sy - n.sy) <= 1);
                    checked++;
                }
            }
        }
    }
    gfx_set_focal(260);
    NV seam = {.x = 100, .y = -100, .z = 500};
    nc_proj(&seam);
    assert(seam.sx == 212 && seam.sy == 67);  /* old fixed-230 path: 206,73 */
    NV behind = {.z = NC_Z - 1, .sx = 1234, .sy = 5678};
    nc_proj(&behind);
    assert(behind.sx == 1234 && behind.sy == 5678);
    printf("near projection: %d shared-corner checks passed\n", checked);
    test_near_subdivision();
}

#include "projection_span.h"
