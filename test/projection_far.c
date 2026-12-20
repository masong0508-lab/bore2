/* Exercise packet output from the real clipped-polygon and billboard paths. */
#include <assert.h>
#include "../src/far.c"

u32 *projection_packets(void);
static int packet_x(u32 xy) { return (s16)(xy & 0xffff); }
static int packet_y(u32 xy) { return (s16)(xy >> 16); }

static void test_far_near_intersection(void) {
    /* Large terrain spans can cross the eye. The old 12-bit fraction
     * rounded this intersection back to z=0, allowing a divide by zero
     * in emit_clipped. Opposite traversal of a shared edge must agree. */
    CV edge[2] = {{-157,-95,-32000,20,40,60},
                        {161,99,32000,220,200,180}};
    CV forward[4], reverse[4], reversed[2] = {edge[1], edge[0]};
    CV *ring=edge,*scratch=forward;
    assert(clip1(&ring,2,&scratch,0)==3 && ring==forward && scratch==edge);
    assert(clip1(&ring,3,&scratch,0)==3 && ring==forward && scratch==edge);
    ring=reversed;scratch=reverse;
    assert(clip1(&ring,2,&scratch,0)==3 && ring==reverse && scratch==reversed);
    for (int i = 0; i < 3; i++) {
        assert(forward[i].z >= ZN && reverse[i].z >= ZN);
        if (forward[i].z != edge[1].z) {
            assert(forward[i].z == 4 && forward[i].x == 2 && forward[i].y == 2);
        }
        if (reverse[i].z != edge[1].z) {
            assert(reverse[i].z == 4 && reverse[i].x == 2 && reverse[i].y == 2);
        }
    }
    FV v[3] = {{.vx=0,.vy=-160,.vz=-32000},
               {.vx=0,.vy=160,.vz=32000}, {.vx=160,.vy=0,.vz=32000}};
    const u32 col[3] = {0x888888,0x888888,0x888888};
    u32 *p = projection_packets();
    emit_clipped(v, col, 3, 100);
    assert(gfx_pk_next > (char *)p);
    puts("far near-plane intersection: positive depth and shared-edge agreement passed");
}

static void test_scaled_projection(void) {
    /* Far vertices are divided by 16 before entering the GTE. Its H/Z
     * divider then saturates much farther from the eye than the ordinary
     * world pass. A corner must keep its position through that boundary. */
    const int lenses[] = {200, 230, 260, 320};
    const int depths[] = {256, 512, 640, 1280, 1600, 1824, 1840, 1856,
                          2064, 2080, 2096, 2544, 2560, 2576, 4096};
    int checked = 0;
    cam.eye = feye = (VECTOR){0, 0, 0};
    for (unsigned f = 0; f < sizeof lenses / sizeof *lenses; f++) {
        gfx_set_focal(lenses[f]);
        for (unsigned d = 0; d < sizeof depths / sizeof *depths; d++) {
            for (int x = -64; x <= 64; x += 16) {
                for (int y = -64; y <= 64; y += 16) {
                    SVECTOR world = {(s16)x, (s16)y, (s16)depths[d], 0};
                    int sx, sy, z;
                    gfx_set_identity();
                    assert(gfx_project(&world, &sx, &sy, &z));
                    FV proxy;
                    far_gte(); fxf(x, y, depths[d], &proxy);
                    if (ABS(proxy.sx - sx) > 1 || ABS(proxy.sy - sy) > 1) {
                        fprintf(stderr, "proxy corner moved: lens=%d world=(%d,%d,%d) near=(%d,%d) proxy=(%d,%d)\n",
                                lenses[f], x, y, depths[d], sx, sy, proxy.sx, proxy.sy);
                        assert(0);
                    }
                    checked++;
                }
            }
        }
        /* Exercise the actual ground packet path as well as its projector.
         * All four corners are onscreen; none may use a saturated GTE XY. */
        int heights[4] = {-64, -64, -64, -64};
        const SVECTOR corners[4] = {{-160,64,1280,0}, {160,64,1280,0},
                                   {-160,64,640,0}, {160,64,640,0}};
        int sx[4], sy[4], z;
        gfx_set_identity();
        for (int i = 0; i < 4; i++) assert(gfx_project(&corners[i], &sx[i], &sy[i], &z));
        far_gte();
        u32 *p = projection_packets();
        ground_quad(-160, 160, 1280, 640, 128, 128, 128, OT_GROUND_WIN, heights);
        assert(gfx_pk_next == (char *)(p + 9));
        for (int i = 0; i < 4; i++) {
            assert(ABS(packet_x(p[2 + i * 2]) - sx[i]) <= 1);
            assert(ABS(packet_y(p[2 + i * 2]) - sy[i]) <= 1);
        }
    }
    printf("scaled proxy projection: %d near/far corners and ground packets agree\n", checked);
}

/* Packet fingerprint from 6e5f2ca, including clipped/empty cases. Each
 * terrain call owns a fresh ordering table. Ignore only address links. */
static void test_ground_packets(void) {
    unsigned hash=2166136261u, count=0, drawn=0, clipped=0;
    int saved_focal=gfx_focal;
    VECTOR saved_eye=feye;
    feye=(VECTOR){7,-151,11};
    far_gte();
    for(int lens=200;lens<=320;lens+=30){
        gfx_set_focal(lens);
        for(int fog=0;fog<3;fog++){
            hz_r=230;hz_g=180;hz_b=127;hz_d0=fog==1?1450:350;
            hz_max=fog?206:0;hz_inv=1900;
            for(int z=-512;z<=6000;z+=241)for(int x=-3800;x<=3600;x+=347)
            for(int k=0;k<5;k++){
                int h[4]={19,32,-90,-80};
                if(k==1)h[2]=h[0]; /* zero slope, non-level terrain */
                if(k==2)h[2]=930;
                if(k==3)h[2]=-1030;
                u32 *p=projection_packets();
                far_nclip=0;
                ground_quad(x,x+256*(k+1),z+750,z,235,17,118,
                            k&1?OT_GROUND_WIN:OT_GROUND_FAR,k?h:NULL);
                u32 *end=(u32*)gfx_pk_next;
                hash=(hash^(unsigned)(end-p))*16777619u;
                drawn+=end!=p;clipped+=far_nclip;count++;
                while(p<end){
                    unsigned n=*p>>24;
                    assert((n==6||n==8)&&p+n+1<=end);
                    for(unsigned i=1;i<=n;i++)hash=(hash^p[i])*16777619u;
                    p+=n+1;
                }
            }
        }
    }
    gfx_set_focal(saved_focal);feye=saved_eye;
    hz_max=hz_d0=hz_inv=hz_r=hz_g=hz_b=0;
    far_nclip=far_nquad=far_prims=0;
    assert(hash==0x6ae91435u && drawn==29679 && clipped==9825);
    printf("Ground packets: %u cases, %u drawn, %u clipped, fingerprint %08x\n",count,drawn,clipped,hash);
}

// Compare sparse cell runs with the old 4x4 visit order. Include a
// full cell, the final map corner and truncation in the middle of a run.
static void test_tree_runs(void) {
    static const char species[] = "36gu";
    for (int mode=0; mode<5; mode++) {
        memset(lifeMap,'.',sizeof lifeMap);
        for(int y=0;y<MH;y++)for(int x=0;x<MW;x++){
            if (mode==1 && x==MW-1 && y==MH-1) lifeMap[y][x]='u';
            if ((mode==2 && (x+3*y)%13==0) || mode==3)
                lifeMap[y][x]=species[(x+y)&3];
        }
        world_stamp++;
        window_trees();
        int seen=0, runs=0;
        for(int cy=0;cy<MH/4;cy++)for(int cx=0;cx<MW/4;cx++){
            int first=seen;
            for(int y=cy*4;y<cy*4+4;y++)for(int x=cx*4;x<cx*4+4;x++){
                if(lifeMap[y][x]=='.'||seen==WT_MAX)continue;
                assert(seen<nwt);
                unsigned t=wt_tree[seen++];
                assert((int)(t&127)==x && (int)((t>>7)&127)==y);
                assert(species[t>>14]==lifeMap[y][x]);
            }
            if(first==seen)continue;
            assert(runs<wt_nr);
            int run=wt_runs[runs++];
            assert((run>>4)==cy*WT_COLS+cx && (run&15)+1==seen-first);
        }
        assert(runs==wt_nr && seen==nwt);
    }
    puts("Tree runs preserve empty cells, order, species, edges and capacity");
}

void test_far_projection(void) {
    for (int k = 0; k < 4; k++) {
        // A row held in a single 64-bit value uses 16 palette indices.
        // Guard the tight palette and check the trunk reaches its pivot.
        for (int y = 0; y < 32; y++) {
            uint64_t row = tree_art[k][y];
            for (int x = 0; x < 16; x++, row >>= 4)
                assert((row & 15u) < sizeof tree_ink / sizeof *tree_ink);
        }
        assert((tree_art[k][31] >> 28) & 255u);
    }
    test_tree_runs();
    test_ground_packets();
    test_far_near_intersection();
    test_scaled_projection();
    const int lenses[] = {230, 260, 200, 320};
    for (unsigned f = 0; f < sizeof lenses / sizeof *lenses; f++) {
        int focal = lenses[f]; gfx_set_focal(focal);
        FV v[3] = {{.vx = 200, .vy = -100, .vz = 1000},
                   {.vx = 300, .vy = -100, .vz = 1000},
                   {.vx = 200, .vy = 0, .vz = 1000}};
        const u32 col[3] = {0x888888, 0x888888, 0x888888};
        u32 *p = projection_packets();
        emit_clipped(v, col, 3, 100);
        assert(gfx_pk_next == (char *)(p + 7));
        assert(packet_x(p[2]) == CENTER_X + focal / 5);
        assert(packet_y(p[2]) == CENTER_Y - focal / 10);

        feye = (VECTOR){0, 0, 0}; far_gte();
        static const u8 wall[3] = {128, 128, 128};
        p = projection_packets();
        far_dot(-256, 10000, 256, 9488, 2, wall, wall, 1, 3);
        assert(gfx_pk_next == (char *)(p + 6));
        int h = packet_y(p[4]) - packet_y(p[2]);
        assert(ABS(h - focal * (2 * WALL_FULL + 40) / 9744) <= 1);
        p = projection_packets();
        far_dot(-256, 10000, 256, 9488, 2, wall, wall, 256, 3);
        assert(gfx_pk_next == (char *)(p + 11));
        // A visible crown shares the facade eaves and peaks above its centre.
        assert(p[8]==p[2] && p[9]==p[3]);
        assert(packet_x(p[10])==(packet_x(p[2])+packet_x(p[3]))/2);
        assert(ABS(packet_y(p[2])-packet_y(p[10])-focal*256/9744)<=1);
        p=projection_packets();
        far_dot(-256,10000,256,9488,2,wall,wall,256,1);
        assert(gfx_pk_next==(char *)(p+12));
        assert(packet_x(p[11])>packet_x(p[10]));
        assert(packet_y(p[11])==packet_y(p[10]));
    }
    /* Real GTE regression: one off-guard corner must not remove the house. */
    {
        static const u8 wall[3] = {128, 128, 128};
        gfx_set_focal(260);
        cam.eye = (VECTOR){0, 0, 0}; feye = cam.eye; far_gte();
        u32 *p = projection_packets();
        far_card(-12000, 2500, 12000, 2000, -800, wall);
        assert(gfx_pk_next > (char *)p);
        cam.eye = (VECTOR){0, -1200, -300}; feye = cam.eye; far_gte();
        p = projection_packets();
        far_box(-700, 600, 700, -200, 2, wall, 1, 1, wall, 0);
        assert(gfx_pk_next > (char *)p);
    }
    /* Check every far-house material code using the real production lookup.
     * A planned house must not turn into a generic color at card LOD. */
    {
        FB f = {0};
        u8 tmp[3], expected[3];
        for (int code = 0; code < 16; ++code) {
            f.col = (unsigned)code;
            const u8 *actual = far_house_wall_rgb(&f, tmp);
            if (code < 10) {
                assert(actual == wallc[code]);
            } else {
                world_plan_wall_rgb(code - 10, expected);
                assert(actual == tmp);
                for (int c = 0; c < 3; ++c) assert(actual[c] == expected[c]);
            }
        }
    }
    /* The top-of-screen reach also follows the active vertical field of view. */
    cam.eye = (VECTOR){0, -2000, 0}; cam.at = (VECTOR){0, -1000, 1000};
    gfx_set_focal(230); assert(far_setup()); int wide_reach = max_ground;
    gfx_set_focal(260); assert(far_setup());
    assert(max_ground > 0 && max_ground < wide_reach);
    cam.eye = (VECTOR){0, 0, 0};
    puts("far projection: clipped packets, billboard size and view reach passed");
}
