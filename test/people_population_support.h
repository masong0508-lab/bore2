/* Host boundaries for the real bigmap/pop generator and scheduler. No
 * population, naming, family lookup, or schedule functions are replaced. */
#include "bigmap.h"
#include "pop.h"
#include "sim.h"

int ram8, clock_min, clock_day;
#ifndef PEOPLE_MAIN
int dbg_miss[4];
#endif
void world_gh_reset(void) {}
static unsigned where_calls;
void *xalloc(u32 n) { (void)n; return 0; }
void xrelease(void *p, u32 n) { (void)p; (void)n; }
int sim_stage_len(int stage) { static const int days[] = {3, 8, 12, 40, 20}; return days[stage % 5]; }

void __attribute__((no_instrument_function))
__cyg_profile_func_enter(void *function, void *caller) {
    (void)caller;
    if (function == (void *)pop_where) where_calls++;
}
void __attribute__((no_instrument_function))
__cyg_profile_func_exit(void *function, void *caller) { (void)function; (void)caller; }

static void people_generate(u32 seed, int dial, int size) {
    static unsigned char scratch[512 * 1024];
    bm_dials_default(); bm_rename_clear(); bm_ovr_clear();
    bm_gen = BM_GEN_CURRENT; bm_packed = 0;
    pop_people = dial; pop_famsize = size;
    bm_new(seed); pop_new(seed, scratch, sizeof scratch);
}
