/* Native render replay only: two detached, two-storey buildings and a
 * fixed camera. Move the controlled Sim outdoors -> first -> second.
 * An upstairs housemate in each building must follow the same visibility. */
volatile int ds_cutaway_phase = -1, ds_cutaway_top, ds_cutaway_owner;
static void ds_cutaway_fixture(void) {
    static int ready;
    if (mode != M_LIVE) return;
    if (!ready) {
        ready = 1; speed = 0; minutes = 12 * 60; o_rt = o_need = 0;
        o_roof = 0; o_pm = 1; o_dirty = 1; roof_st = 2; up_st = 1;
        ctl = cur_sim = 0; nsim = 3; nobj = 0; occ_ok = 0;
        memset(flr, 0, sizeof flr); memset(hwl, 0, sizeof hwl); memset(vwl, 0, sizeof vwl);
        memset(uflr, 0, sizeof uflr); memset(uhwl, 0, sizeof uhwl); memset(uvwl, 0, sizeof uvwl);
        for (int room = 0; room < 2; ++room) {
            int a = room ? 7 : 1, b = room ? 7 : 1, e = a + 4, f = b + 4;
            for (int L = 0; L < 2; ++L) {
                u8 (*fl)[GN] = FLv(L), (*hw)[GN] = HWv(L), (*vw)[GN + 1] = VWv(L);
                for (int y = b; y < f; ++y) for (int x = a; x < e; ++x) fl[y][x] = (u8)(room + 1);
                for (int x = a; x < e; ++x) hw[b][x] = hw[f][x] = (u8)(room + 1);
                for (int y = b; y < f; ++y) vw[y][a] = vw[y][e] = (u8)(room + 1);
            }
        }
        for (int q = 0; q < nsim; ++q) {
            Sim *m = &sims[q];
            m->x = m->tx = m->wx = (q == 2 ? 8 : 2) * 16;
            m->y = m->ty = m->wy = (q == 2 ? 8 : 2) * 16;
            m->act = -1; m->act_left = 0; slv[q] = q ? 1 : 0;
            for (int need = 0; need < 6; ++need) m->need[need] = 80;
        }
        live_pitch = 5200; live_dist = 18000; live_yaw = yaw_t = 0;
        cam_free = 1; camx = camz = 0;
    }
    int phase = vbl_n >= 700 ? 2 : vbl_n >= 500 ? 1 : 0;
    if (phase != ds_cutaway_phase) {
        int cell = phase == 1 ? 2 : phase == 2 ? 8 : 6;
        Sim *m = &sims[0]; m->x = m->tx = m->wx = cell * 16;
        m->y = m->ty = m->wy = (phase ? cell : 12) * 16;
        ds_cutaway_phase = phase;
    }
    bld_scan(); ds_cutaway_top = show_lv(); ds_cutaway_owner = camera_building();
    DC_FlushRange((void *)&ds_cutaway_phase, sizeof ds_cutaway_phase);
    DC_FlushRange((void *)&ds_cutaway_top, sizeof ds_cutaway_top);
    DC_FlushRange((void *)&ds_cutaway_owner, sizeof ds_cutaway_owner);
}
