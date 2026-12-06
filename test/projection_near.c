/* Include the real static near-plane projector; unused world code is discarded. */
#include <assert.h>
#define NC_STAT 1
#include "../src/world.c"

u32 *projection_packets(void);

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

void test_near_projection(void) {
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
