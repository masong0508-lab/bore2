/* Build real residents of every age. Face texture uploads alone are stubbed. */
#include <assert.h>
#include <stdio.h>
#include "../src/voxel.h"

s16 bfs_par[MH][MW] __attribute__((aligned(8)));
TexRef atlas_alloc(int w, int h) { return (TexRef){1, 0, 0, w, h, w}; }
void atlas_upload(const TexRef *t, const u16 *pixels) {}

static int present(const LodBore *m, int row, int x) {
    return m->c[row][0][x] || m->c[row][1][x];
}
int main(void) {
    Bore b;
    LodBore m;
    int samples = 0, merged = 0;
    for (int stage = 0; stage < AG_N; stage++) for (int n = 0; n < 200; n++) {
        look_default(&b);
        b.stage = stage;
        look_random(&b);
        voxel_lod_build(&b, &m);
        assert(b.stage == stage);
        assert(!memcmp(b.col, m.col, sizeof m.col));
        assert(m.waist == b.legs && m.chin == b.legs + b.torso);
        assert(m.chin < m.crown && m.crown < m.top && m.top <= H);
        for (int x = 1; x <= 2; x++) {
            if (b.legs) assert(present(&m, 0, x));
            assert(present(&m, 1, x));
            assert(present(&m, 2, x));
            assert(present(&m, 3, x));
        }
        // Hair and costume pieces can cover individual arm voxels.
        // Every remaining sleeve or hand must still rotate with its arm.
        for (int y = 0; y < m.chin; y++) for (int z = 0; z < D; z++) for (int x = 0; x < W; x++) {
            int shape = b.vox[y][z][x] >> 4;
            if (shape == 1 || shape == 2) assert(m.c[y >= b.legs][z >= D/2][x < W/2 ? 0 : 3]);
        }
        // A merged face may not swallow a differently coloured half,
        // a gap in the silhouette, or two independently animated legs.
        assert(!m.wide[0]);
        for (int y = 1; y <= 3; y++) for (int z = 0; z <= 1; z++) {
            if (!(m.wide[y] & (1u << z))) continue;
            assert(m.c[y][z][1] && m.c[y][z][1] == m.c[y][z][2]);
            assert(!!m.c[y][1-z][1] == !!m.c[y][1-z][2]);
            assert(!!m.c[y-1][z][1] == !!m.c[y-1][z][2]);
            if (y < 3) assert(!!m.c[y+1][z][1] == !!m.c[y+1][z][2]);
            merged++;
        }
        samples++;
    }
    assert(merged > samples);
    printf("Distant models retained limbs, head and colours on %d residents (%d merged cells)\n", samples, merged);
}
