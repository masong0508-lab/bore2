/* Real renderer entry points, using the port's existing C GTE on the host.
 * This checks projection agreement; it is not a physical-PS1 timing test. */
#include <assert.h>
#include "../src/gfx.h"

void test_near_projection(void);
void test_tile_row_span(void);
void test_far_projection(void);
void test_crowd_projection(void);

static u32 packets[4096];
static u32 ot[OT_LEN];
u32 *projection_packets(void) {
    memset(packets, 0, sizeof packets);
    memset(ot, 0, sizeof ot);
    gfx_pk_next = (char *)packets;
    gfx_pk_end = (char *)(packets + 4096);
    gfx_ot_cur = ot; gfx_ot_max = OT_NEAR - 1;
    return packets;
}

/* The test never submits a GPU list. Keep allocation and lens changes real. */
void ClearOTagR(uint32_t *ot, size_t length) { memset(ot, 0, length * sizeof *ot); }
int DrawOTag(const uint32_t *ot) { (void)ot; return 0; }

// PS1 GTE loads require word alignment. Check the fallback for short-aligned
// arrays, including partial triples, multiple chunks and bounding boxes.
static void test_vertex_alignment(void) {
    SVECTOR aligned[37] SVEC_ALIGN;
    struct { short pad; SVECTOR v[37]; } mis SVEC_ALIGN;
    assert(((uintptr_t)mis.v & 3) == 2);
    for (int i=0;i<37;i++)
        aligned[i]=mis.v[i]=(SVECTOR){i*11-250,170-i*7,40+i*23,0};
    gfx_bb_on=1;
    for(int n=0;n<=37;n++){
        XV a[38],b[38];
        int bounds[4],empty[4]={32767,32767,-32768,-32768};
        memset(a,0x52,sizeof a);memset(b,0x52,sizeof b);
        memcpy(gfx_bb,empty,sizeof empty);
        gfx_xform(aligned,a,n);
        memcpy(bounds,gfx_bb,sizeof bounds);
        memcpy(gfx_bb,empty,sizeof empty);
        gfx_xform(mis.v,b,n);
        assert(!memcmp(a,b,sizeof a) && !memcmp(gfx_bb,bounds,sizeof bounds));
        assert(b[n].z==0x52525252);
    }
    gfx_bb_on=0;
    puts("Vertex alignment: projections and bounds agree for lengths 0..37");
}

int main(void) {
    InitGeom();
    gte_SetGeomOffset(CENTER_X, CENTER_Y);
    gte_SetGeomScreen(gfx_focal);
    cam.view = (MATRIX){{{4096, 0, 0}, {0, 4096, 0}, {0, 0, 4096}}, {0, 0, 0}};
    gte_SetRotMatrix(&cam.view); gte_SetTransMatrix(&cam.view);
    test_vertex_alignment();
    test_near_projection();
    test_tile_row_span();
    test_far_projection();
    test_crowd_projection();

    /* Render-to-texture scales only the GTE, then restores the world lens. */
    for (int focal = 230; focal <= 260; focal += 30) {
        gfx_set_focal(focal);
        projection_packets(); gfx_ot_cur = gfx_ot(); gfx_ot_max = OT_NEAR - 1;
        assert(gfx_imp_begin(0, 256, 48, 64, 0, 256, 1000, 2048));
        assert(dc_gte.h == focal / 2 && gfx_focal == focal);
        gfx_imp_end();
        assert(dc_gte.h == focal && gfx_focal == focal);
    }
    gfx_set_focal(230);
    assert(gfx_visible(680, 0, 1000, 0));
    gfx_set_focal(260);
    assert(!gfx_visible(680, 0, 1000, 0));
    assert(gfx_visible(600, 0, 1000, 0));
    puts("projection_test: PASS (real near/far/crowd paths, lens changes, impostor restore)");
    return 0;
}
