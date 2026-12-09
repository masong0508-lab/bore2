/* Included only by NATIVE_PEOPLE_SMOKE builds after main.c's menu functions.
 * One deterministic entry into real generated data; every later action is
 * driven by the emulator's real pad reader. No scripted game-state advances. */
enum { NATIVE_PEOPLE_EVENTS = 24, NATIVE_PEOPLE_FIELDS = 10 };
volatile s16 native_people_trace[NATIVE_PEOPLE_EVENTS][NATIVE_PEOPLE_FIELDS];
volatile int native_people_ready, native_people_trace_n, native_people_entry[4];

static void native_people_prepare(void) {
    if (native_people_ready || frame < 200 || state != ST_LIFE || world_zone != ZONE_CITY) return;
    int n = 0, pick = -1;
    while (n < pop_famcap && pop_fam[n].n) n++;
    for (int f = 150; f + 150 < n; f++) if (pop_fam[f].n == 6) { pick = f; break; }
    if (pick < 0) { native_people_ready = -1; return; }
    phone_tier = 2; ph_sel = PH_PEOPLE; sub_back = ST_PHONE;
    clock_min = 720; clock_day = 0; font_look = LOOK_READABLE;
    dir_sel = pick; dir_open(); state = ST_DIR;
    native_people_entry[0] = pick; native_people_entry[1] = n;
    native_people_entry[2] = clock_min; native_people_entry[3] = clock_day;
    native_people_ready = 1;
}
static void native_people_capture(int before) {
    int pressed = (~btn & btn_prev) & 0xffff, n = native_people_trace_n;
    if (native_people_ready != 1 || n >= NATIVE_PEOPLE_EVENTS || (n && !pressed)) return;
    volatile s16 *r = native_people_trace[n];
    r[0] = (s16)frame; r[1] = (s16)pressed; r[2] = (s16)before; r[3] = (s16)state;
    r[4] = (s16)dir_sel; r[5] = (s16)dir_fam; r[6] = (s16)dir_msel;
    r[7] = (s16)native_people_rows; r[8] = (s16)clock_min; r[9] = (s16)clock_day;
    native_people_trace_n = n + 1;
}
