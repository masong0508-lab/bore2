/* The same ground must keep its lighting when the near renderer takes over.
 * Exercise real floor_tile/floor_block, the C GTE and emitted GPU packets. */
#include <assert.h>
#include "../src/world.c"

/* These fixtures use stock RAM and explicit cached terrain. No allocator or
 * procedural-world substitute may silently affect the shading under test. */
int ram8, dbg_miss[4];
extern int gfx_grade;
void *xalloc(u32 bytes) { (void)bytes; assert(!"unexpected expanded-RAM allocation"); return NULL; }
static int terrain_reads;
int bm_ground_corner(int x, int y) {
    assert(terrain_reads > 0 && "unexpected terrain cache miss");
    --terrain_reads;
    return x - 2*y;
}

// The ordinary and merged ground textures must account for exactly the
// same painted colors. The merged natural patches may vary their offset.
static u16 material_scratch[1025];
u16 *atlas_scratch_hi(void) { return material_scratch; }
const Tex *look_fl_tex(int i) { (void)i; assert(!"not an outdoor tile"); return NULL; }

static void test_surface_materials(void) {
    static const u16 colors[4] = { RGB(4,8,12), RGB(8,16,24), RGB(12,24,30), RGB(16,28,31) };
    for (int i = FL_GRASS; i < NFLOORS; i++) {
        const Tex *t = floor_tex(i);
        for (int n = 8; n <= 32; n *= 2) {
            if (n == 16 && i != FL_WATER) continue;
            if (n == 32 && FL_NO4(i)) continue;
            memset(material_scratch, 0, sizeof material_scratch);
            floor_pixels(i, colors, n);
            assert(!material_scratch[n*n]);
            int counts[4] = {0};
            for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
                u16 c = material_scratch[y*n+x];
                assert(c);
                int k = t->p[y&7][x&7]-'0';
                if (n != 32) assert(c == colors[k]);
                else if (!((x^y)&16)) {
                    int q = 0;
                    while (q < 4 && c != colors[q]) q++;
                    assert(q < 4);
                    counts[q]++;
                }
            }
            if (n == 32) {
                for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++)
                    counts[t->p[y][x]-'0'] -= 8;  // four texels per source, two even squares
                for (int k = 0; k < 4; k++) assert(!counts[k]);
            }
        }
    }
    for (unsigned frame = 0; frame < 4096; frame++) {
        unsigned phase = pool_phase(1, 3, frame);
        int h = pool_wave(phase);
        assert(h >= 10 && h <= 19);
        assert(ABS(pool_wave(pool_phase(1, 3, frame + 1)) - h) <= 1);
        assert(pool_wave(pool_phase(1 + BM_BLK, 3, frame)) == h);
        assert(pool_wave(pool_phase(1, 3 + BM_BLK, frame)) == h);
        assert(pool_wave(phase + 1) == pool_wave(pool_phase(2, 3, frame)));
        assert(pool_wave(phase + 2) == pool_wave(pool_phase(1, 4, frame)));
        assert(pool_wave(phase + 3) == pool_wave(pool_phase(2, 4, frame)));
    }
    puts("outdoor materials: UV bounds, texture coverage and rebased waves passed");
}

static void test_ground_window(void) {
    u32 bits[(MW+31)/32]={0};
    assert(render_row_empty(bits));
    for (int x=0;x<MW;x++) {
        bits[x>>5]=1u<<(x&31);
        assert(!render_row_empty(bits));
        bits[x>>5]=0;
    }
    // Candidate rows are independent of camera and exposure. Replace the
    // same row on a map mutation, including columns across word boundaries.
    static const int props[]={0,7,31,32,35,63,64,CITY_TILES-1};
    for(int pass=0;pass<2;pass++){
        world_stamp++;
        memset(lifeMap[1],'.',MW);
        lifeMap[1][12]='W';lifeMap[1][13]='D';
        if(!pass)for(unsigned n=0;n<sizeof props/sizeof *props;n++)lifeMap[1][props[n]]='h';
        const u32 *row=city_prop_row(1);
        for(int x=0;x<CITY_TILES;x++)assert(((row[x>>5]>>(x&31))&1u)==(lifeMap[1][x]=='h'));
    }
    const u8 owners[]={0,3,3,3,0,3,3,4};
    assert(building_run_end(owners,1,7,3)==3);
    assert(building_run_end(owners,2,2,3)==2);
    assert(building_run_end(owners,5,7,3)==6);
    // Outdoor extensions can end at a detail boundary, a building or row end.
    const u8 street[]={0,0,0,3,0,4,0,0};
    assert(building_run_end(street,0,1,0)==1);
    assert(building_run_end(street,0,7,0)==2);
    assert(building_run_end(street,4,7,0)==4);
    assert(building_run_end(street,6,7,0)==7);

    world_zone=ZONE_CITY; world_wbx=world_wby=0;
    gh_cache_clear(0,0);
    int h[4];
    terrain_reads=4;
    ground_heights(CITY_TILES-3,CITY_TILES-2,CITY_TILES,CITY_TILES,h);
    assert(!terrain_reads);
    assert(h[0]==CITY_TILES-3-2*(CITY_TILES-2) && h[1]==CITY_TILES-2*(CITY_TILES-2));
    assert(h[2]==CITY_TILES-2*CITY_TILES && h[3]==CITY_TILES-3-2*CITY_TILES);
    gh_cache[CITY_TILES][CITY_TILES]=123;
    ground_heights(CITY_TILES-3,CITY_TILES-2,CITY_TILES,CITY_TILES,h);
    assert(h[2]==123);
    terrain_reads=2;
    ground_heights(CITY_TILES-3,CITY_TILES-1,CITY_TILES,CITY_TILES,h);
    assert(!terrain_reads && h[2]==123 && h[3]==CITY_TILES-3-2*CITY_TILES);
    assert(h[0]==CITY_TILES-3-2*(CITY_TILES-1) && h[1]==CITY_TILES-2*(CITY_TILES-1));
    terrain_reads=1;
    gh_live=1;
    assert(gh_c(MW,MH)==MW-2*MH && terrain_reads==0);
    terrain_reads=4;
    ground_heights(MW-2,MH-2,MW-1,MH-1,h);
    assert(terrain_reads==0 && h[0]==MW-2-2*(MH-2) && h[2]==MW-1-2*(MH-1));
    gh_live=0;
}

static u32 packets[4096], order[OT_LEN];
static int failures, checked;

static void capture(int x, int y, int block, int depth, int cached, u32 color[4]) {
    int span = block ? 2 : 1;
    cam.view = (MATRIX){{{4096,0,0},{0,0,-4096},{0,4096,0}},
                       {-(x*TILE+span*TILE/2),-(y*TILE+span*TILE/2),depth}};
    gfx_lift = 0; gfx_set_identity();
    frame_t++; nc_tick++;
    flc_on = cached;
    if (cached) flc_frame(); else flc_lut = gfx_grade_lut();
    memset(packets,0,sizeof packets); memset(order,0,sizeof order);
    gfx_pk_next = (char *)packets; gfx_pk_end = (char *)(packets+4096);
    gfx_ot_cur = order; gfx_ot_max = OT_NEAR-1;
    gfx_floor_pass = 1; gfx_overflow = 0;
    if (block) floor_block(x,y); else floor_tile(x,y);
    assert(!gfx_overflow && gfx_pk_next>(char *)packets);
    unsigned command = packets[1]>>24;
    assert(command==0x3c || command==0x2c);
    assert(gfx_pk_next==(char *)(packets+(command==0x3c?13:10)));
    for (int i=0;i<4;i++) color[i]=packets[command==0x3c?1+i*3:1]&0xffffff;
}

static void expect_colors(const char *name, const u32 actual[4], const int want[4]) {
    for(int i=0;i<4;i++) {
        u32 expected=(u32)want[i]*0x010101u;
        checked++;
        if(actual[i]!=expected) {
            fprintf(stderr,"%s corner %d: %06x != %06x\n",name,i,actual[i],expected);
            failures++;
        }
    }
}

static void fixture(int fl,int light) {
    memset(lifeMap,'.',sizeof lifeMap); memset(floorMap,fl,sizeof floorMap);
    memset(ao,0,sizeof ao); ao_gen++; world_stamp++;
    memset(flc_tag,0,1u<<(2*flc_b));
    fl_tex[fl]=(TexRef){0}; fl_tex4[fl]=(TexRef){0};
    gfx_set_ambient(light,0); gfx_grade=0; gfx_cel=0; gfx_fog_on=0;
    gfx_zbias=gfx_zbase=0; dbg_noao=0; world_fp=1; nc_loose=0;
    world_zone=ZONE_HOME; world_wbx=-1; world_lvl=0;
    /* A fixed input permutation makes the literal grass fixture independent
     * of the game's shuffle. It still exercises the production gvar path. */
    for(int i=0;i<256;i++)gperm[i]=(u8)i;
    gperm_ok=1;
}

static void test_ground_visibility(void) {
    static const MATRIX views[]={
        {{{4096,0,0},{0,4096,0},{0,0,4096}},{0,0,0}},
        {{{2896,0,-2896},{-1448,3547,-1448},{2508,2048,2508}},{0,0,0}}
    };
    static const VECTOR shifts[]={
        {GROUND_SHIFT,0,0},{-GROUND_SHIFT,0,0},
        {0,GROUND_SHIFT,0},{0,-GROUND_SHIFT,0},
        {0,0,GROUND_SHIFT},{0,0,-GROUND_SHIFT},
        {GROUND_SHIFT/4,-GROUND_SHIFT/2,GROUND_SHIFT/4}
    };
    cam.view=views[0]; cam.eye=(VECTOR){0}; cam.at=(VECTOR){0,0,100};
    assert(ground_view_begin()==GROUND_RECORD);
    ground_known=ground_hidden[0][0]=1;
    assert(ground_view_begin()==GROUND_STILL);
    cam.eye.vx++;
    cam.view.m[0][2]=16;
    assert(ground_view_begin()==GROUND_MOVED && ground_hidden[0][0]);
    cam.eye.vx++;
    cam.view.m[0][2]=17; // compare to anchor, not delta of one since last frame
    assert(ground_view_begin()==GROUND_RECORD && !ground_known);
    cam.eye=(VECTOR){0};cam.view=views[0];
    assert(ground_view_begin()==GROUND_RECORD);
    ground_known=ground_hidden[0][0]=1;
    cam.eye.vx+=GROUND_SHIFT;
    assert(ground_view_begin()==GROUND_MOVED && ground_hidden[0][0]==1);
    assert(ground_view_begin()==GROUND_RECORD && !ground_known && !ground_hidden[0][0]);
    assert(ground_view_begin()==GROUND_STILL);
    cam.eye.vx-=GROUND_SHIFT+1;
    assert(ground_view_begin()==GROUND_RECORD);
    cam.at.vy++;
    assert(ground_view_begin()==GROUND_RECORD);
    cam.view=views[1];
    assert(ground_view_begin()==GROUND_RECORD);
    gfx_set_focal(200);
    assert(ground_view_begin()==GROUND_RECORD);
    gh_gen++;
    assert(ground_view_begin()==GROUND_RECORD);

    // Match the production culler, including near-plane signed rounding.
    // Every rejection we keep must still hold at the translation limits.
    for(int view=0;view<2;view++)for(int lens=200;lens<=320;lens+=60){
        cam.view=views[view];gfx_set_focal(lens);
        int kept=0,visible=0;
        for(int x=-7400;x<=7400;x+=479)for(int y=-3500;y<=3500;y+=613)
        for(int z=-5200;z<=8900;z+=283){
            int r=128+((x^y^z)&1023);
            u32 mask=0;
            cam.eye=(VECTOR){0};
            int pass=ground_in_view(x,y,z,r,&mask,1u<<31);
            assert(pass==gfx_visible(x,y,z,r));
            visible+=pass;
            if(!mask)continue;
            assert(!pass && mask==(1u<<31));
            kept++;
            for(unsigned i=0;i<sizeof shifts/sizeof *shifts;i++){
                cam.eye=shifts[i];
                assert(!gfx_visible(x,y,z,r));
                // Simultaneous rotation noise and translation. Probe the
                // maximum allowed change in opposite directions per row.
                for(int sign=-1;sign<=1;sign+=2){
                    for(int j=0;j<3;j++)
                        cam.view.m[j][0]=views[view].m[j][0]+sign*(j==2?16:-16);
                    assert(!gfx_visible(x,y,z,r));
                }
                cam.view=views[view];
            }
        }
        assert(visible && kept);
    }
    cam.eye=(VECTOR){0};cam.view=views[0];gfx_set_focal(260);
    u32 mask=0;
    assert(!ground_in_view(32767,0,0,100,&mask,1) && !mask);
}

int main(void) {
    test_surface_materials();
    test_ground_window();
    for(int skin=0;skin<2;skin++){
        for(int i=0;i<NFLOORS;i++)fl_avg[i]=RGB((i+skin)&31,31-(i&31),skin*31);
        ground_tint_key=0;
        for(int step=0;step<6;step++){
            gfx_grade=step%2;
            int light=40+80*(step/2);
            const u32 *palette=ground_colors(light);
            assert(palette==ground_colors(light));
            for(int i=0;i<NFLOORS;i++){
                u32 rgb=0;
                for(int c=0;c<3;c++){
                    int v=((fl_avg[i]>>(5*c))&31)*light/16;
                    rgb|=(u32)MIN(v,255)<<(8*c);
                }
                assert(palette[i]==gfx_grade_flat(rgb));
            }
        }
    }
    InitGeom(); gte_SetGeomOffset(CENTER_X,CENTER_Y); gfx_set_focal(260);
    test_ground_visibility();
    for(int cached=0;cached<=1;cached++) {
        fixture(FL_GRASS,200);
        /* At (7,7), the input noise gives 235,235,235,236 / 256 of 200. */
        static const int grass[4]={183,183,183,184};
        u32 colors[4];
        capture(7,7,0,540,cached,colors); expect_colors("grass ordinary",colors,grass);
        capture(7,7,0,500,cached,colors); expect_colors("grass near",colors,grass);
        capture(7,7,0,540,cached,colors); expect_colors("grass return",colors,grass);

        fixture(FL_PAVING,180);
        ao[2][2]=0; ao[2][4]=1; ao[4][2]=2; ao[4][4]=3; ao_gen++;
        /* The contact shadow retains 100%,84%,68%,52% of the 180 light. */
        static const int shadow[4]={180,151,122,93};
        capture(2,2,1,540,cached,colors); expect_colors("paving ordinary",colors,shadow);
        capture(2,2,1,500,cached,colors); expect_colors("paving near",colors,shadow);
        capture(2,2,1,540,cached,colors); expect_colors("paving return",colors,shadow);
    }
    /* A warm near tile must follow each input to the lighting function. */
    fixture(FL_ROCK,180);
    u32 colors[4];
    static const int plain[4]={180,180,180,180}, cel[4]={192,192,192,192};
    capture(2,2,0,500,1,colors); expect_colors("plain near",colors,plain);
    gfx_cel=1;
    capture(2,2,0,500,1,colors); expect_colors("cel change",colors,cel);

    fixture(FL_PAVING,180);
    ao[2][4]=1; ao[4][2]=2; ao[4][4]=3; ao_gen++;
    static const int shadow[4]={180,151,122,93}, dusk[4]={160,134,108,83};
    static const int unshaded[4]={146,146,146,146}, rock[4]={160,160,160,160};
    capture(2,2,1,500,1,colors); expect_colors("cold near shadow",colors,shadow);
    gfx_set_ambient(160,0);
    capture(2,2,1,500,1,colors); expect_colors("changed light",colors,dusk);
    dbg_noao=1;
    capture(2,2,1,500,1,colors); expect_colors("disabled contact shading",colors,unshaded);
    floorMap[2][2]=FL_ROCK; world_touched();
    capture(2,2,1,500,1,colors); expect_colors("edited material",colors,rock);

    fixture(FL_GRASS,160);
    world_zone=ZONE_CITY; world_wbx=world_wby=100; gh_cache_clear(7,7);
    memset(gh_cache,0,sizeof gh_cache); gh_live=1;
    gh_cache[7][8]=gh_cache[8][8]=16;
    /* A 16-unit eastward rise raises the light to165 before grass variation. */
    static const int slope[4]={151,151,151,152};
    capture(7,7,0,500,1,colors); expect_colors("sloped near grass",colors,slope);
    capture(7,7,0,540,1,colors); expect_colors("sloped ordinary grass",colors,slope);
    printf("floor shading: %d emitted corner checks, %d failures\n",checked,failures);
    return failures?1:0;
}
