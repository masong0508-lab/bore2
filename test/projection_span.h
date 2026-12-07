/* Included after the real world.c by projection_near.c. Check the row
 * traversal against individual tile/plane tests, without duplicating the
 * span solver or depending on its representation of an empty interval. */
static unsigned span_rows, span_tiles;

static void check_tile_span(const TileView *tv, int row, int tz, int kx,
                            int ky, int lo, int hi) {
    int got_lo = lo, got_hi = hi, first = hi + 1, last = lo - 1;
    tile_row_span(tv, row, tz, kx, ky, &got_lo, &got_hi);
    for (int x = lo; x <= hi; x++) {
        long long vx = (long long)tv->bx + (long long)row * tv->yx + (long long)x * tv->xx;
        long long vy = (long long)tv->by + (long long)row * tv->yy + (long long)x * tv->xy;
        long long vz = (long long)tv->bz + (long long)row * tv->yz + (long long)x * tv->xz;
        int visible = vz >= -16LL * tz &&
            4 * vx <= 3 * vz + 64LL * kx &&
            -4 * vx <= 3 * vz + 64LL * kx &&
            8 * vy <= 5 * vz + 128LL * ky &&
            -8 * vy <= 5 * vz + 128LL * ky;
        assert(visible == (x >= got_lo && x <= got_hi));
        if (visible) { if (first > last) first = x; last = x; }
        span_tiles++;
    }
    if (first <= last) {
        assert(got_lo == first && got_hi == last);
        assert(got_lo >= lo && got_hi <= hi);
    } else {
        assert(got_lo > got_hi);
    }
    span_rows++;
}

static unsigned span_random(unsigned *state) {
    *state ^= *state << 13; *state ^= *state >> 17; *state ^= *state << 5;
    return *state;
}

void test_tile_row_span(void) {
    const int pitches[] = {-800, -1, 0, 1, 400, 800, 1200, 1600};
    const int eyes[][3] = {{9*TILE,-1800,-9*TILE}, {40*TILE,-900,-40*TILE},
                          {70*TILE,-9600,-70*TILE}, {-8*TILE,-80,8*TILE}};
    const int intervals[][2] = {{0,MW-1}, {7,21}, {37,37}, {42,41}, {-8,8}};
    /* The three real call sites: merged ground, wall/storey, and roof rows. */
    const int passes[][6] = {
        {TILE,0,-TILE,2*TILE+64,3*TILE+64,4*TILE+64},
        {TILE/2,-WALL_FULL/2,-TILE/2,3*TILE,4*TILE+64,5*TILE+64},
        {TILE/2,-3*WALL_FULL-170,-TILE/2,TILE+64,2*TILE+64,3*TILE+64}
    };
    Camera saved_cam = cam;
    int saved_wide = gfx_wide;
    span_rows = span_tiles = 0;
    for (int wide = 0; wide <= 1; wide++) {
      gfx_wide = wide;
      for (unsigned e = 0; e < sizeof eyes / sizeof *eyes; e++) {
        setVector(&cam.eye, eyes[e][0], eyes[e][1], eyes[e][2]);
        for (int yaw = 0; yaw < ONE; yaw += 256) {
          for (unsigned p = 0; p < sizeof pitches / sizeof *pitches; p++) {
            int cp = rcos(pitches[p]);
            setVector(&cam.at, cam.eye.vx + ((rsin(yaw) * cp) >> 12),
                      cam.eye.vy + rsin(pitches[p]), cam.eye.vz + ((rcos(yaw) * cp) >> 12));
            gfx_camera_update();
            for (unsigned k = 0; k < sizeof passes / sizeof *passes; k++) {
              TileView tv;
              tile_view_init(&tv, passes[k][0], passes[k][1], passes[k][2]);
              for (int row = 0; row < MH; row++) {
                for (unsigned i = 0; i < sizeof intervals / sizeof *intervals; i++) {
                  int hill = (row & 1) ? 640 : 0;
                  check_tile_span(&tv, row, passes[k][3], passes[k][4], passes[k][5] + hill,
                                  intervals[i][0], intervals[i][1]);
                }
              }
            }
          }
        }
      }
    }
    /* Off-axis coefficients and signed rounding at either end of a row. */
    unsigned state = 0x726f7773u;
    for (int n = 0; n < 20000; n++) {
        TileView tv;
        tv.bx = (int)(span_random(&state) % 1048576) - 524288;
        tv.by = (int)(span_random(&state) % 1048576) - 524288;
        tv.bz = (int)(span_random(&state) % 1048576) - 524288;
        tv.xx = (int)(span_random(&state) % 8193) - 4096;
        tv.xy = (int)(span_random(&state) % 8193) - 4096;
        tv.xz = (int)(span_random(&state) % 8193) - 4096;
        tv.yx = (int)(span_random(&state) % 8193) - 4096;
        tv.yy = (int)(span_random(&state) % 8193) - 4096;
        tv.yz = (int)(span_random(&state) % 8193) - 4096;
        check_tile_span(&tv, (int)(span_random(&state) % MH), TILE, 2*TILE, 3*TILE, -8, MW-1);
    }
    cam = saved_cam; gfx_wide = saved_wide;
    printf("tile row spans: %u rows, %u individual tile/plane comparisons\n", span_rows, span_tiles);
}
