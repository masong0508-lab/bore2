// BORE 2 - the sequel to BORE (GBA), on the PlayStation. True 3D: the voxel people, the rooms and the items are real geometry.
#ifdef WALLS_DISC
#define LOGO_R LOGO_R_unused   // (PS1: the rectangles are on the disc, in WALLS.BIN after the wallpapers; the table here is never used and not kept)
#endif
#include "logo_rects.h"
#ifdef WALLS_DISC
#undef LOGO_R
#endif
#include "common.h"
#include "gfx.h"
#include "camera_lens.h"
#include "skate_camera.h"
#include "pad.h"
#include "crowd.h"
#ifdef WALLS_DISC   // PS1: the title logo's 1057 rectangles are read from WALLS.BIN into the crowd's arena (nobody has models there at the title), 5.3 KB not resident
typedef struct { u8 x, y, w, h, c; } LogoR;
#define LOGO_SEC 23   // (the sector after the wallpapers: tools/make_walls.py prints it)
extern int crowd_logo_ok;
static u32 *logo_buf(void) { extern void *crowd_arena(void); return (u32 *)crowd_arena(); }
#define LOGO_R ((const LogoR *)logo_buf())
#endif
#include "atlas.h"
#include "look.h"
#include "voxel.h"
#include "native_life.h"
#include "items.h"
#include "world.h"
#include "arrival_plan.h"
#include "sim.h"
#include "legacy_import.h"
#include "legacy_save_io.h"
#include "citizens.h"
#include "wants.h"
#include "audio.h"
#include "scene_music.h"
#include "living_calendar.h"
#include "outings.h"
#include "first_days.h"
#include "world_access.h"
#include "font.h"
#include "mem8.h"
#include "bigmap.h"
#include "pop.h"
#include "ghost.h"
#include "arcade.h"
#include "gotchi.h"
#include "realm.h"
#include "ovl.h"
static const OvlHead *ovl;   // the overlay that is in (KINGDOM.OVL, ARCADE.OVL)
#include "far.h"
#include "ui.h"
#include "places.h"
#include "home.h"
#include "island.h"
#include "save.h"
#include "mcard.h"
#include "persona.h"
#include "story.h"
#include "taxi.h"
#include "skate.h"
#include "traffic.h"

// ---- input ----
static u8 pad_buf[2][34];
static u16 btn, btn_prev;
static int ls_x, ls_y, rs_x, rs_y, analog;
#define HELD(b) (!(btn & (b)))
#define PRESSED(b) (!(btn & (b)) && (btn_prev & (b)))
static void read_pad(void) {
    pad_read(0, pad_buf[0]);
    PADTYPE *pad = (PADTYPE *)pad_buf[0];
    btn_prev = btn; btn = 0xffff; analog = 0; ls_x = ls_y = rs_x = rs_y = 0;
    if (pad->stat == 0 && (pad->type == 0x4 || pad->type == 0x5 || pad->type == 0x7)) {
        btn = pad->btn & pad_latch_take();   // (and any tap seen between frames)
        if (pad->type == 0x5 || pad->type == 0x7) {
            analog = 1;
            ls_x = pad->ls_x - 128; ls_y = pad->ls_y - 128; rs_x = pad->rs_x - 128; rs_y = pad->rs_y - 128;
            if (ABS(ls_x) < 20) ls_x = 0; if (ABS(ls_y) < 20) ls_y = 0; if (ABS(rs_x) < 20) rs_x = 0; if (ABS(rs_y) < 20) rs_y = 0;
        }
    }
#ifdef AUTO_UI
    { extern int auto_btn, ui_hold; btn &= (u16)~(auto_btn | ui_hold); auto_btn = 0; }   // (the interface test: a one-frame press, or a held button)
#endif
#if defined(AUTO_TOUR) || defined(AUTO_GROW) || defined(AUTO_HOME) || defined(AUTO_ISLE) || defined(AUTO_SCENE) || defined(AUTO_PHONE)
    { extern int auto_btn; if (auto_btn) { btn &= (u16)~auto_btn; auto_btn = 0; } }   // (test builds: the tour presses a button for a frame)
#endif
#ifdef AUTO_PHONE
    { extern int auto_hold; btn &= (u16)~auto_hold; }   // (... or holds some down)
#endif
}

// ---- menu input: the d-pad repeats when it is held, faster the longer it is held (the press itself fires at once) ----
static u16 nav_fire;
static int nav_used, nav_quiet;   // (a d-pad move in a menu ticks, once a frame, unless the screen makes its own sounds)
#define NAVP(b) ((nav_fire & (b)) ? (nav_used = 1) : 0)
static void nav_update(int now) {   // (now: vblanks, so the pace is the same at 20 frames a second or 60)
    static int t0[4], nx[4]; static const u16 B[4] = { PAD_UP, PAD_DOWN, PAD_LEFT, PAD_RIGHT };
    nav_fire = 0;
    for (int i = 0; i < 4; i++) {
        if (PRESSED(B[i])) { t0[i] = now; nx[i] = now + 20; nav_fire |= B[i]; }
        else if (HELD(B[i]) && now >= nx[i]) { int h = now - t0[i]; nav_fire |= B[i]; nx[i] = now + (h < 64 ? 8 : h < 120 ? 4 : 2); }
    }
}

// ---- colours ----
#define GOLD 255, 200, 40
#define WHITE 255, 255, 255
#define INK 20, 22, 30

// ---- camera ----
static int cam_yaw = 2600, cam_pitch = 640, cam_dist = 1500;   // yaw 0 = looking north from the south
static int cam_fx, cam_fy, cam_fz;                            // the focus (smoothed)
#ifndef CAM_OLD
static int cam_ax,cam_ay,cam_az; // fractional state survives whole-block rebases
#endif
static int cam_mode = 0;                                       // 0 follow, 1 high, 2 low chase, 3 free
static int wall_view;                                          // WALL VIEW (options): 0 AUTO (cut away, but not in first person), 1 CUT AWAY, 2 FULL WALLS
static int cam_view;                                           // CAMERA: 0 THE SIMS (it orbits you), 1 BEHIND (it swings round behind you), 2 FIRST PERSON
static int fp_pitch;                                           // first person: looking up (+) or down (-)
static int cam_turn_rate = 40, cam_zoom_tilt = 1;
static int ui_clock12, ui_thoughts = 1;                        // OPTIONS > SCREEN: the clock's hours, thought bubbles over heads
static void clock_fmt(char *b, int m, int suffix) { int h = m / 60 % 24; if (ui_clock12) sprintf(b, "%d:%02d%s", h % 12 ? h % 12 : 12, m % 60, suffix ? (h < 12 ? " AM" : " PM") : ""); else sprintf(b, "%02d:%02d", h, m % 60); }
static void game_music_check(void);                            // (OPTIONS > AUDIO > GAME MUSIC off: a new life or a loaded one starts quiet)
#ifdef AB_PAN
int ab_pan_x = -1;   // (test builds with AB_FREEZE: the frozen city's camera slides along x by whole tiles, one every 40 frames, so a floor texture's swimming shows between shots)
#endif
static int cam_dt = 2, title_ph;   // (vblanks the last frame took: what the camera's following and the title's sway go by, not the frame count)
static void camera_apply(int fx, int fy, int fz) {
#ifdef AB_PAN
    if (ab_pan_x >= 0) { fx += ab_pan_x; cam_fx = fx; }   // (no smoothing: every build's camera stands exactly there)
#endif
#ifdef CAM_OLD
    { int k_ = (on_board || veh_on || sims[player].gait.run) ? 3 : 6; cam_fx += (fx - cam_fx) / k_; cam_fy += (fy - cam_fy) / k_; cam_fz += (fz - cam_fz) / k_; }   // (test builds: the old following, a share of the gap per drawn frame, for the before numbers)
#else
    {   // (the focus follows by a share of the gap for every VBLANK that passed, in 8.8. It was a sixth of the gap per drawn frame: a frame of 3 vblanks and
        //  one of 2 moved the camera by different amounts, and the whole-unit division stalled short of the target: a judder in every walk)
        int f_=(on_board||veh_on||sims[player].gait.run)?38:18;
        cam_fx=bore_camera_follow_axis(cam_fx,&cam_ax,fx,cam_dt,f_);
        cam_fy=bore_camera_follow_axis(cam_fy,&cam_ay,fy,cam_dt,f_);
        cam_fz=bore_camera_follow_axis(cam_fz,&cam_az,fz,cam_dt,f_);
    }
#endif
    cam_pitch = CLAMP(cam_pitch, 150, 1000);
#ifdef AUTO_AT_TAB
    cam_dist = CLAMP(cam_dist, 600, 7000);   // (the shot list may pull out further than play does)
#else
    cam_dist = CLAMP(cam_dist, 600, 3600);
#endif
    /* Dolly-lens coupling: make nearby stairs, pipes, people and rails
     * less enlarged by perspective without making the focused Sim/house
     * grow on screen. First-person and Dreamcast retain their old lens. */
    int focal = bore_camera_focal(cam_view == 2);
    int orbit_dist = bore_camera_distance(cam_dist, focal);
    gfx_set_focal(focal);
    int cp = icos(cam_pitch), sp = isin(cam_pitch);
    int horiz = (orbit_dist * cp) >> 12, up = (orbit_dist * sp) >> 12;
    cam.at.vx = cam_fx; cam.at.vy = cam_fy; cam.at.vz = cam_fz;
    cam.eye.vx = cam_fx - ((isin(cam_yaw) * horiz) >> 12);
    cam.eye.vz = cam_fz - ((icos(cam_yaw) * horiz) >> 12);
    cam.eye.vy = cam_fy - up;
    gfx_camera_update();
#ifdef CAM_PROBE
    { extern short dbg_cam[512][3]; extern int dbg_cam_n; if (dbg_cam_n < 512 && VSync(-1) > 1200) { dbg_cam[dbg_cam_n][0] = (short)VSync(-1); dbg_cam[dbg_cam_n][1] = (short)cam.eye.vx; dbg_cam[dbg_cam_n][2] = (short)cam.eye.vz; dbg_cam_n++; } }   // (test builds: where the camera was at each life frame, and when: the readout is tools/perf/camjudder.py)
#endif
}
static void camera_input(int steps) {
    if (cam_view == 2) {   // first person: L2 R2 look down and up (L1 R1 and the d-pad turn: life_update)
        if (HELD(PAD_L2)) fp_pitch -= 24 * steps;
        if (HELD(PAD_R2)) fp_pitch += 24 * steps;
        if (analog) fp_pitch -= rs_y * steps / 6;
        fp_pitch = CLAMP(fp_pitch, -700, 600);
        if (!HELD(PAD_L2) && !HELD(PAD_R2) && !(analog && ABS(rs_y) > 8) && fp_pitch && sims[player].gait.amp > 2000) {   // walking on, not looking: the head levels out again
            int d = MIN(ABS(fp_pitch), 14 * steps); fp_pitch += fp_pitch > 0 ? -d : d; }
        return;
    }
    if (HELD(PAD_L1) && !skate_air()) cam_yaw -= cam_turn_rate * steps;   // (in the air on a board, L1 R1 spin you)
    if (HELD(PAD_R1) && !skate_air()) cam_yaw += cam_turn_rate * steps;
    if (HELD(PAD_L2)) { cam_dist += 30 * steps; if (cam_zoom_tilt) cam_pitch += 9 * steps; }    // out: up and away
    if (HELD(PAD_R2)) { cam_dist -= 30 * steps; if (cam_zoom_tilt) cam_pitch -= 9 * steps; }    // in: down to their level
    if (analog) { cam_yaw += rs_x * steps / 3; cam_pitch += rs_y * steps / 4; }
    cam_yaw &= 4095;
}
static const char *const camViewNm[3] = { "THE SIMS CAMERA", "CAMERA BEHIND YOU", "FIRST PERSON" };

// ---- the household ----
const void *cas_pick;         // CREATE.OVL's hook for the traits engine's pickers (docs/CAS_SIMS3DS_WORKFLOW.md section 9)
Bore cas_edit;                 // the creature on the creator's table (CREATE.OVL edits it too)
#define edit cas_edit
static void li_finish_life(void);
static void li_open_household(void);
static void li_open_family(void);
static LtArchive legacy_origin;
#define title_bore (sims[MAX_SIMS - 1].bore)   // (the title's Bore borrows the last sim slot: no life is on while the title shows)
static int frame;
static int t_vb;

// ---- states ----
static void party_begin(void);
enum { ST_TITLE, ST_MENU, ST_CREATE, ST_LIFE, ST_PAUSE, ST_BUILD, ST_JUKEBOX, ST_HELP, ST_TRAVEL, ST_STORY, ST_WANTS, ST_PIE, ST_PANEL, ST_MAP, ST_DIR, ST_OPTS, ST_JOBS, ST_OVER, ST_HOMES, ST_CRAFT, ST_PHONE, ST_SLOTS, ST_NHOOD, ST_WORLDS, ST_NAME, ST_SPICK, ST_SCARD, ST_WMAKE, ST_CONFIRM, ST_ARCADE, ST_REALM, ST_GOTCHI, ST_PARTY, ST_DJ, ST_SUPER, ST_DOG, ST_PRISON, ST_SPACE, ST_MODE, ST_NHED, ST_CUT, ST_SWITCH, ST_RTSET, ST_LEGACY_ADD };
static void sw_open(int back);   // SWITCH SIM (below)
#ifdef AUTO_GOTCHI
static void opts_dbg(int tab, int sel, int back);
#endif
static int state = ST_TITLE, prev_state = ST_TITLE;
static int rts_pending; static void rts_open(int back, int ask);   // (REAL TIME: SET CLOCK, below the options)
static int menu_sel;
static int sub_back = ST_LIFE;
enum { PH_CALL, PH_PIZZA, PH_PARTY, PH_MAP, PH_TRAVEL, PH_JOBS, PH_HOMES, PH_PEOPLE, PH_FAMILY, PH_ADOPT, PH_MUSIC, PH_GOALS, PH_TEXT, PH_PHOTO, PH_GAMES, PH_N };   // the phone's apps
static int pk_shelf, ph_sel; void phone_open(void);              // (the phone: below)                       // where O goes back to from the phone's screens (the phone itself)
#define BACK_TO() (PRESSED(PAD_START) ? ST_LIFE : sub_back)
int cas_fx = 230, cas_fy = 200, cas_dist = 820, cas_pitch = 380, cas_turn, cas_step, cas_go = -1, cas_rs;   // the creator's studio camera, the Bore's turn, the step it is on, where to jump, the right stick (CREATE.OVL sets and reads them)
static int build_tool, build_item, build_x = 8, build_y = 8, build_fl = 1, build_wp = 1, build_lvl, build_peek;
static int build_open, room_on, room_ax, room_ay;   // the DOORS tool's pick; the ROOM tool's first corner
enum { BT_BUY, BT_ROOM, BT_WALL, BT_DOOR, BT_FLOOR, BT_PAINT, BT_ROOF, NTOOL };   // build mode's tools
static int build_rot = -1, build_msg_ok, build_crot = -1, build_cx, build_cy, build_cl; static char build_carry;   // the turn picked for the next item (-1: automatic); the item being moved and where it came from
static int room_open;   // the ROOM tool: 0 no door, 1 a door, 2 a door and windows (SQUARE)
static const char *const roomOpenNm[3] = { "NO DOOR", "A DOOR", "DOOR + WINDOWS" };
static struct { int on, L, x0, y0, x1, y1, spent; char m[256]; u8 f[256], w[256]; } room_undo;   // the last room built, to take back (TRIANGLE)
extern u16 bfs_q[];
#define fill_seen ((u8 *)(bfs_q + 1024))   // (MW * MH / 8 + 1 bytes in the route queue's room, past the 600 tiles a room fill queues: lent like the queue)
static char build_msg[32]; static int build_msg_t;   // what build mode has to say (the life's notes are not on screen there)
static void home_go(void);
static void travel_go(int z);
static void put_household(int px,int py);
static void name_open(char *buf, int cap, const char *title, void (*done)(void));
// ---- ARE YOU SURE: before anything that cannot be undone (a new life, quitting, moving house). NO is picked to start with ----
static const char *cf_title; static char cf_body[160]; static void (*cf_yes)(void); static int cf_back, cf_sel, cf_t;
static const char *const *cf_lab; static int cf_n; static void (*cf_pick)(int);   // (or a choice of cf_n: the last one is NO)
static void confirm_open(const char *title, const char *body, void (*yes)(void)) {
    cf_title = title; strncpy(cf_body, body, sizeof cf_body - 1); cf_body[sizeof cf_body - 1] = 0; cf_yes = yes; cf_back = state; cf_sel = 1; cf_t = 0; cf_n = 0; state = ST_CONFIRM;
}
static int film_go(int kind, int back);
static void life_draw(void);
static void menu_bg(int live);
static void slots_open(int saving, int back);
static void pause_quit(void);
static int map_bus, map_t;   // the map is the bus map (a stop on the street): fare and wait before departure
static void wo_name_for(u32 seed);   // (THE WORLDS: a set world's capital is named for it)
static void worlds_open(int more);
static void mode_open(void);
static void ne_from_settings(void);
static void ne_draw(void);
static void dio_look(int bx, int by, int snap);
static int dio_ewin;
static COLD void dio_draw(int curx, int cury, int brush, int tick);
static void dio_post(int bx, int by, int r, int g, int b, int tall);
static void ovr_save(void);
static void ovr_load(void);
static char nh_name[18];
static int wo_tab;
static void worlds_go(u32 seed, int mode);
static void city_create(void);
static void life_enter(void);
static void story_taxi(void);
static void worlds_draw(void);
static void wm_open(void);
static void wm_apply(void);
static void wm_check_dials(void);
static int wm_used;
static void create_draw(void); static void create_open(int from);
static void nhood_open(int first);   // THE NEIGHBORHOOD: 48 lots to pick a home from (first: a new life, before they have one)
static void buyask_open(int bx, int by);   // BUY IT HOW?: move in, or own it as a property
static void homes_open(void);
static int hm_tab;                         // HOMES: 0 for sale, 1 MY PROPERTIES
static int nh_pending;                // a new life has begun: the neighborhood opens on its first frame
static u32 life_seed;                 // the world the next new life is made in (0: fresh dice)
static int life_slot = -1, new_life_slot = -1;
static u32 life_save_order;
static SaveInfo life_save_info;
static char life_cap[18];             // ... and its capital's name, if the player gave it one
static int life_story, sp_sel = 1, sc_t, goals_old, sp_join;   // the story the next new life is in (0: none); the STORY MISSIONS pick; the card's clock; GOALS showing THE STORY SO FAR
static void goals_open(int from_pause);
static int life_mode, mode_pending;   // 0 SAN BOREAS, 1 CASTAWAY (they begin on the island), 2 RAGS TO RICHES ($1,000 to start)
static int craft_sel, craft_msg_t; static char craft_msg[32];   // the CRAFT list's pick; why it could not be made (a while)
extern char _end[];
static int juke_sel, juke_scroll, area_manual, juke_archive, area_context;
static SceneMusicGate area_gate = SC_MUSIC_GATE_INIT;
static int area_attempt = -1;
static int life_started;
static const int wmFundsV[6] = { 1000, 5000, 20000, 50000, 100000, 500000 };
static int go_funds = 2;   // the cash a new life starts with (an index into wmFundsV)
static int help_page;
static int hb_now(void) { return VSync(1); }   // hblanks since the last VSync(0) (the flip): 263 per vblank, 525 = one 30 FPS frame
static int t_cpu, t_frame0, t_bub, t_hud, t_upd;
#define FSH 5   // (the steps of the far view on the speed helper's ladder: 0 as chosen, 1..3 shorter, 4 lite, 5 gone)
static int shed_lvl, crowd_lvl;   // (the speed helper: the far view's steps given up 0..3, 4 = the lite far view, 5 = the far pass off (the last thing given up); the crowd's 0..2)
static void helper_apply(void);
                                         // 0..3: how far a long run of slow frames has pulled in the view distance and the crowd
static int det_opt = 12;                                      // the FULL DETAIL option's range (the range in use dips under it when frames run long)
#ifdef AUTO_CITY
#ifdef AB_TRACE
#ifdef AB_TR1
#define TRW 1
#define TRN 640   // (AB_TR1: only each frame's need is kept: 3 KB less RAM, for a test build that has to fit beside new code)
#else
#define TRW 4
#define TRN 1000
#endif
u8 dbg_tr[TRN][TRW];
static int cit_spare_hb_(void) { extern int cit_spare_hb; return cit_spare_hb; }
#endif
int dbg_slow[16][8];   // (test builds only)
#endif
int dbg_slow_n;
int avg_cpu16, avg_world16, avg_hh16, hist_cpu[5], avg_prof16[8];
int dbg_sum_far[6], dbg_miss[4], dbg_sum_miss[4], dbg_roads_hb, dbg_sum_roads;   // (test readouts: the far pass's quads, clipped quads, cone tests, and prims: land, buildings, trees)
#ifdef AUTO_CITY
int dbg_lg_max[2], dbg_cit_hist[12], dbg_sim_hist[12], dbg_sum_ppl[4], dbg_rn[3];   // (test readouts: the townsfolk's and the household's worst frame, the townsfolk's cost a frame in 20-hb bins, the household's in 40-hb bins;
                                                                         //  summed: the crowd's drawing, its spare-time work, the household's drawing, the traffic's)
#endif
#ifdef CAM_PROBE
short dbg_cam[512][3]; int dbg_cam_n;
#endif
int dbg_end_hist[24], dbg_per_hist[6], dbg_edge[12], dbg_vbs[4], dbg_need_last, dbg_gw[3];   // (test readouts: life frames by their need (the cost without the spare-time work), in 50-hb bins; by the vblanks they took)
int dbg_life_n, dbg_life_vb, dbg_life_vb0, dbg_sum_cpu, dbg_sum_prof[8], dbg_sum_part[6], dbg_sum_lg[4], dbg_sum_w[8], dbg_sum_pn[8], dbg_sum_shed, dbg_sum_r;   // (test readouts over the whole stay in the city: frames, vblanks they took, their summed cost)
#ifdef PT_DBG
int dbg_pt[40], dbg_ai[8];   // (test/pt.py: what a player sees, mirrored each frame; what the player Bore's own AI did about its lowest need)
#endif
static int show_fps = 0, fps_val, fps_frames, fps_vb, prims_last, t_world, t_sims, t_logic;
static int travel_sel;
int dbg_shift_hb, dbg_shifts;
#ifdef AB_CFG
volatile u8 ab_par[20] = { 'A', 'B', 'P', 'R' };   // (test builds: 16 tuning bytes, 0 = the built-in value; patched in the disc image by tools/perf/abcfg.py, AB_PAR="k=v,k=v")
volatile u8 ab_cfg[8] = { 'A', 'B', 'C', 'F', 1, 2, 0, 0 };   // (test builds: camera 1..5, VIEW DISTANCE 0..5, helper off; patched in the disc image by tools/perf/abcfg.py)
#endif
static void taxi_to_block(int bx, int by, int tx, int ty, const char *where);
static void home_go(void);
static char pie_opt[8][24]; static int pie_n, pie_sel, pie_cit;   // the pie menu
static int panel_tab;                                      // the Bore panel's tab
static int jobs_sel, jobs_n, jobs_scroll, jobs_car[16], jobs_pl[16];   // the JOBS screen
static int jobs_board;   // 1: the JOB BOARD (the computer, or a smartphone): every opening; 0: the morning paper's three
static void jobs_open(void);

// which story zones are open (the island comes with the first paycheck, the town with job level 2)
static int zone_unlocked(int z) { return z == 0 || z == 3 || (z == 1 && story_paid > 0) || (z == 2 && (job_level >= 2 || story_town_open())); }   // (the city is open from the start)

// ---- Sims-style widgets: motive colours, the mood face, the notification feed, the action card ----
static void need_rgb(int v, int *r, int *g, int *b) {   // a Sims motive bar goes green, then yellow, then red
    if (v >= 60) { *r = 90; *g = 220; *b = 90; } else if (v >= 30) { *r = 240; *g = 210; *b = 60; } else { *r = 255; *g = 80; *b = 70; }
}
static void draw_face_k(int x, int y, int m, int k) {   // the mood face, k times bigger
    int r = m > 15 ? 120 : m > -15 ? 230 : 255, g = m > 15 ? 230 : m > -15 ? 210 : 100, bb = m > 15 ? 90 : m > -15 ? 70 : 90;
    gfx_rect(x + 2 * k, y, 12 * k, 16 * k, r, g, bb, 0); gfx_rect(x, y + 2 * k, 16 * k, 12 * k, r, g, bb, 0);
    gfx_rect(x + 4 * k, y + 5 * k, 2 * k, 3 * k, INK, 0); gfx_rect(x + 10 * k, y + 5 * k, 2 * k, 3 * k, INK, 0);
    if (m > 15) { gfx_rect(x + 4 * k, y + 10 * k, 8 * k, k, INK, 0); gfx_rect(x + 3 * k, y + 9 * k, k, k, INK, 0); gfx_rect(x + 12 * k, y + 9 * k, k, k, INK, 0); }
    else if (m > -15) gfx_rect(x + 4 * k, y + 10 * k, 8 * k, k, INK, 0);
    else { gfx_rect(x + 4 * k, y + 11 * k, 8 * k, k, INK, 0); gfx_rect(x + 3 * k, y + 12 * k, k, k, INK, 0); gfx_rect(x + 12 * k, y + 12 * k, k, k, INK, 0); }
}
static const char *act_name(int a) {
    switch (a) {
        case ACT_EAT: return "EATING"; case ACT_WC: return "USING THE TOILET"; case ACT_SLEEP: return "SLEEPING"; case ACT_SHOWER: return "SHOWERING";
        case ACT_SIT: return "RELAXING"; case ACT_FUN: return "HAVING FUN"; case ACT_TALK: return "CHATTING"; case ACT_WORK: return "WORKING";
        case ACT_WALK: return "WALKING"; case ACT_COFFEE: return "HAVING COFFEE"; case ACT_READ: return "READING"; case ACT_RUN: return "EXERCISING";
        case ACT_PHONE: return "ON THE PHONE"; case ACT_TRAVEL: return "TRAVELLING"; case ACT_STAIRS: return "ON THE STAIRS"; case ACT_SWIM: return "SWIMMING";
        case ACT_CARE: return "LOOKING AFTER THE BABY"; case ACT_OUTING: return "LOCAL ACTIVITY";
    }
    return "";
}
static int act_seen, act_total, act_variant, act_owner=-1;
static const char *act_label(const Sim *s) {   // the action's name, the going-out ones in their own words
    switch (s->action) {
        case ACT_SIT: if (s->act_var == 6) return "WATCHING A FILM"; break;
        case ACT_FUN: if (s->act_var == 4) return "BROWSING"; if (s->act_var == 5) return "HAVING A DRINK"; if (s->act_var == 7) return "ADMIRING THE ART"; break;
        case ACT_EAT: if (s->act_var == 2) return "EATING OUT"; if (s->act_var == 5) return "FINE DINING"; if (s->act_var == 8) return "BAKING A CAKE";
                      if (s->act_var == 9) return "BIRTHDAY CAKE"; break;
        case ACT_READ: if (s->act_var == 3) return "DOING HOMEWORK"; if (s->act_var == 5) return "REMEMBERING"; break;
        case ACT_CARE: { static const char *const ck[6] = { "", "FEEDING THE BABY", "CHANGING THE BABY", "PLAYING WITH THE BABY", "CUDDLING THE BABY", "PUTTING BABY TO BED" };
                         if (s->act_var >= 1 && s->act_var <= 5) return ck[s->act_var]; break; }
        case ACT_SLEEP: if (s->act_var == 2) return "A MASSAGE"; if (s->bore.stage == AG_BABY) return "NAPPING"; break;
        case ACT_GATHER: { static const char *const gn[14] = { "GATHERING", "CHOPPING WOOD", "GATHERING STONE", "GATHERING LEAVES", "PICKING BERRIES", "SHAKING A PALM",
                               "FISHING", "DIGGING", "SEARCHING THE WRECK", "READING THE NOTE", "READING THE JOURNAL", "LISTENING", "PICKING UP A SHELL", "TAKING THE IDOL" };
                           return gn[s->act_var % 14]; }
        case ACT_RUN: if (s->act_var == 2) return "TRAINING"; break;
        case ACT_COFFEE: if (s->act_var == 1) return "A HOT DRINK"; break;
        case ACT_OUTING: { const Outing *o=outing_get(s->act_var); if(o)return o->title; break; }
    }
    return act_name(s->action);
}
static void draw_action_card(const Sim *s) {   // what the Bore is doing, with its progress (the Sims 1 queue, one card)
    int owner=(int)(s-sims);
    if (s->action!=act_seen||s->act_var!=act_variant||owner!=act_owner||s->act_t>act_total) {
        act_seen=s->action;act_variant=s->act_var;act_owner=owner;act_total=s->act_t;
    }
    if (s->action == ACT_NONE || s->action == ACT_WALK) return;
    const char *nm = act_label(s);
    int w = MAX(ui_tw(1, nm) + 14, 90);
    ui_card(8, 156, w, 19);
    ui_text(14, 159, 1, nm, UI_INK);   // (the bar is below the tails of g, p and y)
    if (s->action == ACT_WORK) ui_bar(13, 170, w - 10, 4, MIN(100, job_worked * 100 / job_shift_len()), UI_GREEN);   // (the shift so far)
    else if (s->action==ACT_OUTING) { int progress=outing_progress(s->act_var,s->act_t); if(progress>=0)ui_bar(13,170,w-10,4,progress,UI_BLUE); }
    else if (act_total > 0 && act_total < 9999) ui_bar(13, 170, w - 10, 4, CLAMP(100 - s->act_t * 100 / act_total, 0, 100), UI_BLUE);
}
#define NFEED 3
#define FEED_VB 330                                     // a note shows this long (vblanks: five and a half seconds, whatever the frame rate)
static char feed[NFEED][32]; static int feed_t[NFEED], prev_note_t;   // feed_t: when it came (VSync count), 0 none
static void feed_push(const char *t) {
    for (int i = 0; i < NFEED; i++) if (feed_t[i] && !strncmp(feed[i], t, 31)) { feed_t[i] = VSync(-1) | 1; return; }   // (the same again: just kept up)
    for (int i = NFEED - 1; i > 0; i--) { strcpy(feed[i], feed[i - 1]); feed_t[i] = feed_t[i - 1]; }
    strncpy(feed[0], t, 31); feed[0][31] = 0; feed_t[0] = VSync(-1) | 1;
}
static void feed_poll(void) { extern char note_q[4][32]; extern int note_qn; for (int i = 0; i < note_qn; i++) feed_push(note_q[i]); note_qn = 0; }   // every sim_note lands here
// the notification toasts, after the Sims: a white card with a round coloured icon (green tick: good news, red: a problem, blue: news), slid in from the left, held,
// slid out; the wording picks the icon. (The text is measured, the card fits it, the text is centred in the card's height.)
static int toast_kind_(const char *t);
static int toast_kind(const char *t) {   // (the wording of a note does not change while it is on the screen: the answer is kept, a few at a time, instead of 40 searches a note a frame)
    static struct { char t[32]; s8 k; } tk[6]; static int tn;
    for (int i = 0; i < 6; i++) if (tk[i].k >= 0 && tk[i].t[0] && !strncmp(tk[i].t, t, 31)) return tk[i].k;
    int k = toast_kind_(t); int i = tn++ % 6; strncpy(tk[i].t, t, 31); tk[i].t[31] = 0; tk[i].k = (s8)k; return k;
}
static int toast_kind_(const char *t) {
    static const char *const bad[] = { "NO ", "NOT ", "CAN'T", "TOO ", "BROKE", "NEED", "LOCKED", "FULL", "FAIL", "OH NO", "HUNGRY", "TIRED", "BUSY", "STINK", "SAD", "LOST", "MISS", "LATE", "CLOSED" };
    static const char *const good[] = { "+$", "PAID", "PAYDAY", "PROMOT", "DONE", "GOT ", "BOUGHT", "SAVED", "WELCOME", "NICE", "LEVEL", "NEW ", "WIN", "WON", "FOUND", "GOAL", "HAPPY", "GREAT", "FRIEND", "LOVE", "BIRTHDAY", "+" };
    for (unsigned k = 0; k < sizeof bad / sizeof *bad; k++) if (strstr(t, bad[k])) return 1;
    for (unsigned k = 0; k < sizeof good / sizeof *good; k++) if (strstr(t, good[k])) return 0;
    return 2;
}
static void feed_draw(int y) {   // the notifications stack on the left, newest on top; each slides in, rests a few seconds, and slides away
    int now = VSync(-1);
    for (int i = 0; i < NFEED; i++) {
        if (!feed_t[i]) continue;
        int age = now - feed_t[i];
        if (age > FEED_VB || age < 0) { feed_t[i] = 0; continue; }
        char sb[40]; const char *t = font_shaped(feed[i], sb, sizeof sb);
        int k = toast_kind(feed[i]);
        int w = ui_tw(1, t) + 28, x = 8;
        if (age < 10) x = 8 - (10 - age) * (w + 8) / 10;                                               // (in from the left, quickly)
        else if (age > FEED_VB - 24) x = 8 - (age - (FEED_VB - 24)) * (w + 8) / 24;                    // (out to the left at the end)
        static const u32 kc[3] = { UI_RGB(70, 190, 90), UI_RGB(226, 84, 70), UI_RGB(48, 150, 226) };
        ui_card(x, y, w, 15);
        ui_disc(x + 9, y + 7, 11, kc[k]); ui_icon(x + 3, y + 1, k == 0 ? IC_TICK : k == 1 ? IC_HELP : IC_CHAT, UI_WHITE);
        ui_text_box(x + 18, y, w - 20, 15, TX_LEFT | TX_MID, 1, t, UI_INK);
        y += 17;
    }
}

// ---- the life ----
// The gameplay's direct prompts are separate from ui_hints() and must use
// the physical Dreamcast A button, not a PlayStation CROSS glyph.
#ifdef BORE_DC
#define BORE_USE_LABEL "A"
#define BORE_START_NOTE "WELCOME HOME. A USES THINGS."
#define BORE_GATHER_NOTE "A ON TREES AND ROCKS: GATHER"
#define BORE_JOB_PICK_NOTE "NO PAY, BUT NO BILLS EITHER. PICK ONE BELOW AND A TAKES IT. NEW ONES EVERY MORNING."
#else
#define BORE_USE_LABEL "X"
#define BORE_START_NOTE "WELCOME HOME. X USES THINGS."
#define BORE_GATHER_NOTE "X ON TREES AND ROCKS: GATHER"
#define BORE_JOB_PICK_NOTE "NO PAY, BUT NO BILLS EITHER. PICK ONE BELOW AND X TAKES IT. NEW ONES EVERY MORNING."
#endif
static void start_life(void) {
    if (life_started) return;
    life_slot = new_life_slot; new_life_slot = -1;
    memset(&life_save_info, 0, sizeof life_save_info);
    loading("MAKING A NEW LIFE", 20);
    {   // a new world: SAN BOREAS from fresh dice (the land, the towns, every building and room), and its 874 households
        u32 seed = look_rand() * 2654435761u ^ ((u32)VSync(-1) * 40503u) ^ ((u32)frame * 2246822519u); if (!seed) seed = 1;
        if (life_seed) { seed = life_seed; life_seed = 0; } else { bm_cap_name[0] = 0; bm_ovr_clear(); sim_season_lock = 0; go_funds = 2; }   // (fresh dice: BORE CITY again)
        bm_rename_clear(); if (life_cap[0]) { bm_rename(0, life_cap); life_cap[0] = 0; }   // (a capital named on PICK A WORLD)   // (a preset world, or one made on the CREATE A WORLD screen)
#if defined(AUTO_CITY) || defined(AUTO_PARTY)
        seed = 0x5EED1234u;                                    // (test builds: the same world every run, so runs compare)
#ifdef AUTO_SEED
        seed = AUTO_SEED;                                      // (-DAUTO_SEED=0x..u: another test world, for the road audit over several seeds)
#endif
#endif
#ifndef GEN_NEW
#define GEN_NEW BM_GEN_CURRENT                                              // (a test build can start an older world version: -DGEN_NEW=6)
#endif
        bm_gen = GEN_NEW; bm_new(seed); world_new_seed(seed);
        loading("PEOPLING SAN BOREAS", 45);
        u32 sb; void *sc = crowd_scratch(&sb); pop_new(seed, sc, sb);
        loading("RAISING THE SKYLINE", 60);
        far_new_world();
        loading("MAKING A NEW LIFE", 70);
    }
    world_reset_all(); home_reset(); isl_reset();
    for (int i = 0; i < nsims; i++) look_release(&sims[i].bore);   // (the last household's face textures: for this one)
    sim_init();
    int px, py; world_find('P', &px, &py); if (px < 0) { px = 5; py = 12; }
    if (life_story) story_household(life_story, px, py); else {   // a story: its own people (you play its lead)
    sim_add(&edit, px, py, 0); look_own_face(&sims[0].bore); tr_take_stage(&sims[0]);     // (you, with faces of your own: the creator keeps its own; and the traits it picked)
    // two housemates from the dice
    Bore b; look_default(&b); b.stage = AG_ADULT; look_random(&b); sim_add(&b, px + 2, py + 1, 1);
    strcpy(sims[1].bore.first, "MOSS"); sims[1].grump = 1;   // MOSS will not have a thing floating overhead. Do not ask.
    look_default(&b); b.stage = AG_CHILD; look_random(&b); strcpy(b.last, edit.last); b.asp = AS_GROW; look_build(&b); sim_add(&b, px - 1, py + 2, 1);
    strcpy(sims[1].bore.last, edit.last);                     // (one family, one name)
    {   // the family tree: you and MOSS together, the child yours (or, if you made a kid, MOSS's two); a few days into their lives already
        Sim *a = &sims[0], *m = &sims[1], *k = &sims[2];
        if (a->bore.stage >= AG_ADULT) { a->partner = m->uid; m->partner = a->uid; k->par[0] = a->uid; k->par[1] = m->uid; }
        else { a->par[0] = m->uid; k->par[0] = m->uid; }
        a->age_days = (u8)(a->bore.stage >= AG_ADULT ? 3 : 1); m->age_days = 6; k->age_days = (u8)MAX(0, sim_stage_len(AG_CHILD) - 2);   // (the child's birthday comes in a couple of days)
        a->rel[1] = m->rel[0] = 40; a->rel[2] = k->rel[0] = m->rel[2] = k->rel[1] = 30;
    }
    story_reset(); }
    li_finish_life();
#if !defined(AUTO_TEXT) && !defined(AUTO_PKLIFE) && !defined(AUTO_CITY) && !defined(AUTO_PARTY) && !defined(AUTO_SUPER) && !defined(AUTO_PLACES) && !defined(AUTO_TOUR) && !defined(AUTO_SCENE) && !defined(AUTO_PHONE) && !defined(AUTO_ISLE) && !defined(AUTO_HOME) && !defined(AUTO_GROW) && !defined(AUTO_SAVE) && !defined(AUTO_TOWER) && !defined(AUTO_FLOAT) && !defined(AUTO_STREAM) && !defined(AUTO_STORY) && !defined(AUTO_GOTCHI) && !defined(AUTO_GFIRST) && !defined(AUTO_DJ) && !defined(AUTO_RESORT) && !defined(AUTO_SCREENS)
    nh_pending = life_mode == 0; cash = life_mode == 2 ? 1000 : wmFundsV[go_funds % 6]; mode_pending = life_mode; life_mode = 0;   // the family picks its home on THE NEIGHBORHOOD screen (The Sims: $20,000 to start), and life_update moves them in
#endif
    life_started = 1;
    story_paid = 0; story_talks = 0; story_visit[0] = 1; story_visit[1] = 0; story_visit[2] = 0; story_visit[3] = 0;
    citizens_init();   // a hundred civilians out in the island, the town and the city
    sim_note(BORE_START_NOTE);
    if (life_story) { story_begin(); life_story = 0; }
    game_music_check();
}

static void draw_marker(const Sim *s) {   // who you are playing: a bobbing gold arrow. (It used to be a green diamond. MOSS won.)
    VECTOR p; setVector(&p, s->x, -s->lvl * WALL_FULL, s->z);
    int top = s->bore.w_heady - 34 - (isin((frame * 70) & 4095) >> 9);   // just over this Bore's own head
    gfx_set_object(&p, cam_yaw & 4095);                       // flat to the camera
    SVECTOR a, b, c, d;
    setVector(&a, -12, top - 15, 0); setVector(&b, 12, top - 15, 0); setVector(&c, 0, top, 0);
    gfx_tri_f(&a, &b, &c, 255, 204, 48, 0);
    setVector(&a, -4, top - 34, 0); setVector(&b, 4, top - 34, 0); setVector(&c, -4, top - 15, 0); setVector(&d, 4, top - 15, 0);
    gfx_quad_f(&a, &b, &c, &d, 255, 204, 48, 0);
    setVector(&a, -12, top - 13, -2); setVector(&b, 12, top - 13, -2); setVector(&c, 0, top + 2, -2);
    gfx_tri_f(&a, &b, &c, 90, 60, 10, 0);                     // a dark edge behind, so it reads on bright rooms
}
static int lying_drop(const Bore *b) {   // a Bore lying on its back (voxel.c's sleep pose): how far its back reaches below where it is put
    int mn = 0; for (int i = 0; i < b->ncell; i++) { SVECTOR cw[8]; voxel_corners(b, i, cw); for (int k = 0; k < 8; k++) if (cw[k].vz < mn) mn = cw[k].vz; }
    return -mn - 40;
}
int dbg_hh_spr, dbg_hh_full, dbg_hh_miss;
#define LOD_DIST 1280   // beyond this many world units (5 tiles) from the camera's focus, people are drawn with the crowd model
static void draw_sims(void) {
    crowd_frame();   // one cache epoch owns household and citizen images in this scene
    gfx_set_reserve(RESERVE_UI);   // the people may use what the world left, but not the HUD's share
#ifdef AUTO_CITY
    { extern int dbg_sum_ppl[4]; dbg_sum_ppl[2] -= hb_now(); }
#endif
    /* Prepare each pose once, then pin every visible household image before
     * any refresh can allocate its VRAM. Pick the greatest visible error;
     * equal priorities rotate so a missing/failed low slot cannot own every
     * refresh. Submission order and the one-refresh budget stay unchanged. */
    static VECTOR hh_pos[MAX_SIMS]; static int hh_dist[MAX_SIMS], hh_scores[MAX_SIMS];
    static u8 hh_retry[MAX_SIMS];
    static int hh_fr, hh_used, hh_skip, hh_next;
    unsigned hh_visible = 0, hh_far = 0;
    int hh_vehicle = -1;
    for (int i = 0; i < nsims; i++) {
        Sim *s = &sims[i];
        { Gait *g_ = &s->gait; int tg_ = g_->sleep ? 4096 : 0; g_->lie += CLAMP(tg_ - g_->lie, -170, 170); }   // lying down and getting up take about a second: lie follows where sleep is heading (voxel.c works the pose out from it)
        if (s->lvl > world_view_lvl || s->away) continue;           // upstairs, out of the floor view; at school
        if (!gfx_visible(s->x, -110 - s->lvl * WALL_FULL - (s->lvl ? 0 : world_gh(s->x, s->z)), s->z, 150)) {
            /* A car's body can still be on screen when its driver's tiny
             * culling sphere is outside. The model has its own full bounds. */
            if (i == player && veh_on) hh_vehicle = i;
            continue;
        }
        VECTOR p; setVector(&p, s->x, 0, s->z);
        if (s->gait.lie > 0) {   // lying (or just getting up): on the bed, the bunk, the crib's mattress, or on the floor; the height eases in with the pose
            char bc = world_at(s->act_x, s->act_y); int sm = voxel_lie_ease(s->gait.lie), bed = (bc == 'S' || bc == CH_BED4 || bc == CH_BEDF || bc == CH_BEDL) ? 1 : (bc == '<' || bc == CH_BEDT) ? 2 : 0, to;
            if (bed) to = -(bed == 1 ? 6 * IZ : 4 * IZ);                                  // the back rests right on the pillow's top (the bunk's mattress)
            else if (bc == 'z') to = -items_height('S') + 40;                              // (the tent: as ever)
            else to = -(((bc == CH_CRIB || bc == CH_BASS || bc == CH_CRAD) ? 4 * IZ : 0) + lying_drop(&s->bore));
            p.vy = (to * sm) >> 12; s->gait.bed = bed;
            if (bed) { int bw, bl; if (items_foot(bc, &bw, &bl)) {   // (a bed two tiles long, or two wide: they lie in the middle of it, not on the first tile)
                int r_ = world_item_facing(s->act_x, s->act_y) & 3, fa = bw > 1 ? TILE / 2 : 0, fb = bl > 1 ? TILE / 2 : 0;   // across (da) and along (db) the bed, half a tile
                int dx = (r_ == 0 ? fa : r_ == 1 ? fb : r_ == 2 ? -fa : -fb), dy = (r_ == 0 ? fb : r_ == 1 ? -fa : r_ == 2 ? -fb : fa);
                p.vx += (dx * sm) >> 12; p.vz -= (dy * sm) >> 12; } }
        } else s->gait.bed = 0;
        if (s->action == ACT_SIT || s->action == ACT_WC || (s->action == ACT_EAT && s->gait.sit)) p.vy = -items_height(world_at(s->act_x, s->act_y)) / 2 + 10;
        if (s->action == ACT_SWIM) p.vy = 30 + (isin((frame * 60) & 4095) >> 9);   // afloat, bobbing
        if (i == player && on_board && !skate_bailing()) p.vy -= 24 + board_lift;   // standing on the deck
        if (i == player && veh_on) p.vy -= veh_seat(veh_on - 1) + 10;               // up on the seat
        if (i == player && on_board) skate_pose(&s->gait); else s->gait.skate = 0;
        s->gait.mood = s->mood; s->gait.talk = s->action == ACT_TALK; s->gait.seed = i; s->gait.clock = frame;
        s->gait.activity=BT_IDLE;
        if(s->act_t>0 && !(i==player&&(on_board||veh_on))) switch(s->action){
        case ACT_EAT:s->gait.activity=(s->act_var==1||s->act_var==8)?BT_COOK:BT_EAT;break;
        case ACT_COFFEE:s->gait.activity=BT_EAT;break;
        case ACT_READ:s->gait.activity=BT_READ;break;
        case ACT_WORK:case ACT_GATHER:s->gait.activity=BT_WORK;break;
        case ACT_SHOWER:s->gait.activity=BT_WASH;break;
        case ACT_TALK:s->gait.activity=BT_TALK;break;
        case ACT_OUTING:s->gait.activity=outing_task(s->act_var);break;
        case ACT_PHONE:if(s->act_var!=5)s->gait.activity=BT_TALK;break;
        default:break;
        }
        p.vy -= s->lvl * WALL_FULL + (s->lvl ? 0 : world_gh(s->x, s->z));
        hh_pos[i] = p; hh_visible |= 1u << i;
        int edx = s->x - cam.eye.vx, edy = -110 - s->lvl * WALL_FULL - cam.eye.vy, edz = s->z - cam.eye.vz;
        hh_dist[i] = edx * edx + edy * edy + edz * edz;
        int fdx = s->x - cam.at.vx, fdz = s->z - cam.at.vz;
        if (i != player && (fdx * fdx + fdz * fdz > 2 * TILE * 2 * TILE || hh_dist[i] > 800 * 800)) {
            hh_far |= 1u << i;
            hh_scores[i] = crowd_sprite_score_of(CROWD_MAX + i, &p, s->yaw, &s->gait);
        }
    }
    int hh_tick = hh_visible && hh_fr != frame;
    if (hh_tick) { hh_fr = frame; hh_used = 0; hh_skip++; }
    int hh_room = gfx_last_cpu + crowd_render_hb + 30 < 522 || (gfx_last_cpu > 540 && gfx_last_cpu + crowd_render_hb + 30 < 785);
    int hh_best = -1, hh_score = 5;
    if (!hh_used && (hh_room || hh_skip >= 6)) {
        /* An image that cannot be rendered keeps its visible model fallback.
         * Back off for one household round of opportunities so its missing-
         * image score cannot indefinitely outrank everyone else's turns. */
        if (hh_tick) for (int i = 0; i < MAX_SIMS; i++) if (hh_retry[i]) hh_retry[i]--;
        for (int k = 0; k < MAX_SIMS; k++) {
            int i = (hh_next + k) % MAX_SIMS;
            if ((hh_far & (1u << i)) && !hh_retry[i] && hh_scores[i] > hh_score) {
                hh_best = i; hh_score = hh_scores[i];
            }
        }
    }
    for (int i = 0; i < nsims; i++) {
        if (!(hh_visible & (1u << i))) {
            if (i == hh_vehicle) { Sim *s = &sims[i]; extern int items_veh_open; items_veh_open = 1; items_draw_vehicle(s->x,s->z,s->yaw,-s->lvl*WALL_FULL,veh_on-1,veh_colour(veh_on-1),veh_wph); items_veh_open = 0; }
            continue;
        }
        Sim *s = &sims[i]; VECTOR p = hh_pos[i];
        {   // far from where you are looking: the same person at half the voxel resolution (the crowd model); close up, the full model
            PROF_BEGIN();
            // further off: the same full model as a sprite, rendered again when it has changed enough (one a frame for the household)
            // (the household, not you: a sprite unless it would stand over 90 px tall, where a sprite cell would be too big)
            int far = (hh_far >> i) & 1;
            // (a render is a whole model drawn: only when the last frame left the time for one, or every 6th frame anyway)
            int drawn = 0;
            if (far) { int id = CROWD_MAX + i, want = i == hh_best, rendered = crowd_renders;
                       drawn = crowd_sprite_of(id, &s->bore, &p, s->yaw, &s->gait, want);
                       if (want) { hh_used = 1; hh_skip = 0; hh_next = (i + 1) % MAX_SIMS; hh_retry[i] = crowd_renders == rendered ? MAX_SIMS : 0; } }
            if (!drawn && cam_view != 2 && i < MAX_SIMS && (i == player ? cam_dist > 2200 && !veh_on : hh_dist[i] > 800 * 800)) {   // (zoomed out, or a housemate a little way off: the crowd model, a sixth of the quads)
                static LodBore hl[MAX_SIMS]; static int hl_fr[MAX_SIMS];
                if (!hl_fr[i] || frame - hl_fr[i] > 120 || frame < hl_fr[i]) { voxel_lod_build(&s->bore, &hl[i]); hl_fr[i] = frame ? frame : 1; }
                voxel_draw_lod(&hl[i], &p, i == player && on_board && !skate_bailing() ? skate_body_yaw(s->yaw) : s->yaw, &s->gait); drawn = 2; }
            if (!drawn) { if (!(i == player && cam_view == 2)) voxel_draw(&s->bore, &p, i == player && on_board && !skate_bailing() ? skate_body_yaw(s->yaw) : s->yaw, &s->gait); voxel_draw_covers(&s->bore, &p, s->yaw, &s->gait); }   // (first person: the eye is inside your own head, so your body is not drawn)
            if (drawn) dbg_hh_spr++; else dbg_hh_full++;
            if (far && !drawn) dbg_hh_miss++;
            PROF_END(4);
        }
        if (i == player && veh_on) { extern int items_veh_open; items_veh_open = 1; items_draw_vehicle(s->x, s->z, s->yaw, -s->lvl * WALL_FULL, veh_on - 1, veh_colour(veh_on - 1), veh_wph); items_veh_open = 0; }
        if (i == player && on_board) { int ro, pi, sp; skate_board(&ro, &pi, &sp); items_draw_board(s->x, s->z, s->yaw, -board_lift - skate_board_up() - s->lvl * WALL_FULL, ro, pi, sp); }
        if (s->action != ACT_SLEEP && s->action != ACT_SWIM && s->lvl == 0) { VECTOR sp; setVector(&sp, s->x, 0, s->z); gfx_shadow(&sp, 70); }
    }
#ifdef AUTO_CITY
    int tp0_ = hb_now(); { extern int dbg_sum_ppl[4]; dbg_sum_ppl[2] += tp0_; }
    traffic_draw();
    int tp1_ = hb_now();
    citizens_draw();
    { extern int dbg_sum_ppl[4], cit_spare_hb; int tp2_ = hb_now(); dbg_sum_ppl[0] += tp2_ - tp1_; dbg_sum_ppl[1] += cit_spare_hb; dbg_sum_ppl[3] += tp1_ - tp0_; }   // (test readouts)
#else
    traffic_draw();
    citizens_draw();
#endif
    if (nsims && !sims[player].grump) draw_marker(&sims[player]);   // MOSS gets nothing. MOSS made that very clear.
    gfx_set_reserve(0);
}

static void draw_bubbles(void) {   // thoughts and notes over heads
    for (int i = 0; i < nsims; i++) {
        Sim *s = &sims[i];
        if ((s->think < 0 || !ui_thoughts) && s->note_t <= 0) continue;
        if (s->lvl > world_view_lvl || s->away) continue;
        VECTOR p; setVector(&p, s->x, -s->lvl * WALL_FULL, s->z);
        gfx_set_object(&p, 0);
        SVECTOR top; setVector(&top, 0, -H * VOX - 40, 0);
        int sx, sy, sz;
        if (!gfx_project(&top, &sx, &sy, &sz)) continue;
        const char *txt = s->note_t > 0 ? s->note : sim_need_name(s->think);
        ui_bubble(gfx_ui_pre(sx), sy, txt, s->note_t > 0 ? UI_INK : UI_BADT);
    }
    citizens_draw_bubbles();
}

// ---- street signs (version 8 towns): the names of the streets at the junctions nearest you, on a green plate at the corner pole. The junctions are looked for every 16 frames
// (a handful of blocks round you), a plate is two text lines (the street along x over the one along y) drawn as the 2D text is, only within about 13 tiles and only while the pole is
// in front of the camera: no texture memory, 5 to 9 sprites a plate, three plates at most. The SIGN_TEST hook (a test build) draws them at any distance.
#define NSIGN 3
static struct { s16 tx, ty; u8 k; char h[18], v[18]; } sgn[NSIGN]; static int sgn_n, sgn_t;
static void signs_find(void) {
    sgn_n = 0; if (bm_gen < 8 || world_zone != ZONE_CITY || world_wbx < 0 || state != ST_LIFE) return;
    int px = sim_tile_x(&sims[player]), py = sim_tile_y(&sims[player]), pbx = px / BM_BLK, pby = py / BM_BLK, bd[NSIGN];
    for (int j = pby - 1; j <= pby + 2; j++) for (int i = pbx - 1; i <= pbx + 2; i++) {
        if (i < 0 || j < 0 || i >= MW / BM_BLK || j >= MH / BM_BLK) continue;
        int tx = i * BM_BLK + BM_LOT0, ty = j * BM_BLK + BM_LOT0, d = (tx - px) * (tx - px) + (ty - py) * (ty - py);
#ifndef SIGN_TEST
        if (d > 13 * 13) continue;
#endif
        char hn[18], vn[18]; int k = bm_junction(world_wbx + i, world_wby + j, hn, vn); if (!k) continue;
        int at = sgn_n < NSIGN ? sgn_n : -1; if (at < 0) { int w = 0; for (int q = 1; q < NSIGN; q++) if (bd[q] > bd[w]) w = q; if (d >= bd[w]) continue; at = w; } else sgn_n++;
        bd[at] = d; sgn[at].tx = (s16)tx; sgn[at].ty = (s16)ty; sgn[at].k = (u8)k; strcpy(sgn[at].h, hn); strcpy(sgn[at].v, vn);
    }
}
#ifdef AUTO_CITY
int dbg_sg[6];
#endif
static void draw_streetsigns(void) {
    if (bm_gen < 8 || world_zone != ZONE_CITY || world_wbx < 0 || state != ST_LIFE) return;
    if (!(sgn_t++ & 15)) signs_find();
    for (int n = 0; n < sgn_n; n++) {
        VECTOR p; int wx = sgn[n].tx * TILE + TILE / 2, wz = -(sgn[n].ty * TILE + TILE / 2); setVector(&p, wx, -world_gh(wx, wz), wz);   // (the corner pole stands on the pavement tile just outside the lot's corner)
        gfx_set_object(&p, 0);
        SVECTOR top; setVector(&top, 0, -560, 0); int sx, sy, sz;
        int vis = gfx_project(&top, &sx, &sy, &sz);
#ifdef AUTO_CITY
        dbg_sg[0] = sgn_n * 100 + vis; dbg_sg[1] = sz; dbg_sg[2] = sx; dbg_sg[3] = sy; dbg_sg[4] = sgn[n].tx; dbg_sg[5] = sgn[n].ty;
#endif
        if (!vis) continue;
#ifndef SIGN_TEST
        if (sz > 2300) continue;
#endif
        sx = gfx_ui_pre(sx);
        const char *ln[2]; int nl = 0; if (sgn[n].k & 1) ln[nl++] = sgn[n].h; if (sgn[n].k & 2) ln[nl++] = sgn[n].v;
        font_raw = 1; int w = 0; for (int i = 0; i < nl; i++) w = MAX(w, gfx_text_ws(FS_BODY, ln[i])); w += 6;
        int h = nl * 9 + 3, x = sx - w / 2, y = sy - h;
        gfx_rect(x - 1, y - 1, w + 2, h + 2, 236, 236, 230, 0); gfx_rect(x, y, w, h, 22, 110, 66, 0);   // (a white rim, a green plate)
        font_raw = 1; for (int i = 0; i < nl; i++) gfx_text_s(FS_BODY, x + 3, y + 2 + i * 9, ln[i], 255, 255, 255); font_raw = 0;   // (capitals, as a street sign has them)
        gfx_rect(sx, sy, 1, 4, 150, 150, 156, 0);                                                        // (the post under the plate)
    }
}
static int venue_t, venue_bx = -1, venue_by = -1; static PlaceInfo venue;
static void venue_watch(void) {   // walking onto a place: its name and its hours, for a few seconds (The Sims 4's lot name)
    PlaceInfo pi; const Sim *s = &sims[player];
    int in = place_at(sim_tile_x(s), sim_tile_y(s), &pi);
    if (in && (pi.bx != venue_bx || pi.by != venue_by)) { venue = pi; venue_t = VSync(-1) | 1; }   // (shown four seconds, whatever the frame rate)
    if (in) { venue_bx = pi.bx; venue_by = pi.by; } else venue_bx = venue_by = -1;
}
static const s8 lotIc[LOT_N] = { -1, IC_HOUSE, IC_HOUSE, IC_HOUSE, IC_HOUSE, IC_HOUSE, IC_MONEY, IC_FOOD, IC_BOLT, IC_CASE, IC_BED, IC_DROP, IC_BOOK,
                                 IC_PLAY, IC_CASE, IC_BED, IC_TREE, IC_PEOPLE, IC_FAST, -1, IC_SPROUT,
                                 IC_FOOD, IC_NOTE, IC_CAMERA, IC_SMILE, IC_FOOD, IC_HEART, IC_BOOK, IC_DROP, IC_BRUSH, IC_BOLT, IC_FOOD, -1 };
static void venue_draw(void) {
    char sub[32], h[8]; int open_ = place_open(venue.lot, clock_min, clock_day);
    if (job_car != CAR_FACTORY && venue.bx == job_bx && venue.by == job_by) strcpy(sub, "YOUR WORKPLACE");
    else if (!open_) sprintf(sub, "CLOSED TILL %s", hour_name(place_opens_at(venue.lot), h));
    else if (place_opens_at(venue.lot) == 0 && place_closes_at(venue.lot) == 24) strcpy(sub, "OPEN ALL DAY");
    else sprintf(sub, "OPEN TILL %s", hour_name(place_closes_at(venue.lot), h));
    int tw_ = MAX(ui_tw(1, venue.name), ui_tw(1, sub)), ic = tw_ + 34 <= 140, w = tw_ + (ic ? 34 : 14), x = 312 - w, y = story_id && story_ch < 5 && world_zone != ZONE_ISLAND ? 73 : 57;   // (on the right, under the want and the story)
    ui_card(x, y, w, 27);
    if (ic) ui_icon_disc(x + 13, y + 13, 20, lotIc[venue.lot % LOT_N], UI_BLUE, UI_WHITE);
    ui_text(x + (ic ? 27 : 7), y + 4, 1, venue.name, UI_INK);
    ui_text(x + (ic ? 27 : 7), y + 15, 1, sub, open_ ? UI_GOODT : UI_BADT);
}
static const char *const aspLvNm[4] = { "RED", "GREEN", "GOLD", "PLATINUM" };
static const int aspLvCol[4][3] = { {255,80,70}, {90,220,90}, {255,200,40}, {220,235,255} };
static int cheer_t, cheer_new; static char cheer_a[32], cheer_b[40];
static struct { s16 x, y, vx, vy; u8 c, w; } conf[40];
static u32 conf_rs = 0x9E3779B9u;
static int conf_rn(int n) { conf_rs ^= conf_rs << 13; conf_rs ^= conf_rs >> 17; conf_rs ^= conf_rs << 5; return (int)((conf_rs >> 4) % (u32)n); }
static void cheer_poll(void) {   // sim.c says a birthday or a newcomer happened: the card and the confetti
    if (!sim_cheer) return;
    int i = ABS(sim_cheer) - 1, nw = sim_cheer < 0; sim_cheer = 0;
    if (i < 0 || i >= nsims) return;
    const Sim *o = &sims[i]; const char *st = look_stage_name(o->bore.stage);
    cheer_new = nw; cheer_t = 330;
    if (nw) { sprintf(cheer_a, "WELCOME, %s!", o->bore.first); sprintf(cheer_b, o->bore.stage == AG_BABY ? "A NEW BABY IN THE FAMILY" : "A NEW CHILD IN THE FAMILY"); }
    else { strcpy(cheer_a, "HAPPY BIRTHDAY!"); sprintf(cheer_b, "%s IS NOW %s %s", o->bore.first, (st[0] == 'A' || st[0] == 'E') ? "AN" : "A", st); }
    conf_rs ^= (u32)frame * 2654435761u; if (!conf_rs) conf_rs = 1;
    for (int k = 0; k < 40; k++) { conf[k].x = (s16)(conf_rn(320) << 4); conf[k].y = (s16)(-(conf_rn(140) << 4)); conf[k].vx = (s16)(conf_rn(33) - 16); conf[k].vy = (s16)(16 + conf_rn(24));
                                   conf[k].c = (u8)conf_rn(6); conf[k].w = (u8)(2 + conf_rn(3)); }
}
static void cheer_draw(void) {
    static const u8 pal[6][3] = { {255, 90, 110}, {255, 200, 50}, {90, 200, 255}, {120, 220, 100}, {200, 120, 255}, {255, 150, 60} };
    if (cheer_t <= 0) return;
    cheer_t--;
    if (state != ST_LIFE) return;
    if (!cheer_new || cheer_t > 200) for (int k = 0; k < 40; k++) {   // the confetti, tumbling down (a newcomer gets a short shower)
        conf[k].x += conf[k].vx + (isin(((frame + k * 37) * 90) & 4095) >> 10); conf[k].y += conf[k].vy;
        int x = conf[k].x >> 4, y = conf[k].y >> 4;
        if (y < 0 || y > 240 || x < 0 || x > 318) continue;
        const u8 *c = pal[conf[k].c]; int tall = ((frame + k) >> 3) & 1;   // (it flutters: flat, then edge on)
        gfx_rect(x, y, tall ? 2 : conf[k].w, tall ? conf[k].w : 2, c[0], c[1], c[2], 0);
    }
    int w = MAX(ui_tw(2, cheer_a), ui_tw(1, cheer_b)) + 46, x = 160 - w / 2, y = 50;
    ui_card(x, y, w, 31);
    ui_icon_disc(x + 18, y + 15, 24, cheer_new ? IC_BABY : IC_CAKE, cheer_new ? UI_RGB(236, 120, 160) : UI_RGB(255, 180, 40), UI_WHITE);
    ui_text(x + 34, y + 3, 2, cheer_a, cheer_new ? UI_RGB(200, 70, 120) : UI_RGB(200, 120, 10));
    ui_text(x + 34, y + 19, 1, cheer_b, UI_INK);
}
#ifdef AUTO_CITY
int dbg_hudb[8], dbg_hudh[8];   // (test readouts: the most bytes of packets, and the summed hblanks, of the HUD's parts: household, action card, needs, Bore card, hint, clock, weather and petals, want)
#endif
static u32 hkey(u32 h, const char *t) { while (*t) h = h * 16777619u ^ (u32)(u8)*t++; return h * 31u + 7u; }
static void hud_life(void) {
    if (!nsims) return;
    Sim *s = &sims[player];
    char b[48];
    int m = s->mood;
    u32 moodc = m > 15 ? UI_GREEN : m > -15 ? UI_RGB(236, 176, 40) : UI_RGB(228, 84, 70);
    u32 moodt = m > 15 ? UI_RGB(40, 140, 40) : m > -15 ? UI_RGB(170, 110, 10) : UI_RGB(200, 60, 50);   // (the same, deep enough to read on white)
#ifdef AUTO_CITY
    extern int dbg_hudb[8], dbg_hudh[8]; int m0_ = gfx_prims_left(), h0_ = hb_now();
#define HM(k) { int m1_ = gfx_prims_left(), h1_ = hb_now(); if (m0_ - m1_ > dbg_hudb[k]) dbg_hudb[k] = m0_ - m1_; dbg_hudh[k] += h1_ - h0_; m0_ = m1_; h0_ = h1_; }
#else
#define HM(k)
#endif
    // the household, top left: round portraits, a ring in each one's mood colour, the one you play ringed blue with the gold arrow
    for (int i = 0; i < nsims; i++) {
        const Sim *o = &sims[i];
        int x = 21 + i * 24, y = 21, me = i == player, mm = o->mood;
        u32 ring = me ? UI_BLUE : o->away ? UI_RGB(176, 186, 200) : mm > 15 ? UI_GREEN : mm > -15 ? UI_RGB(236, 176, 40) : UI_RGB(228, 84, 70);
        ui_disc(x, y, 23, UI_WHITE); ui_disc(x, y, 21, ring); ui_disc(x, y, 17, o->away ? UI_RGB(222, 228, 236) : UI_RGB(234, 240, 248));
        if (o->away) ui_icon(x - 6, y - 6, IC_BOOK, UI_RGB(112, 126, 146));   // at school till 3
        else draw_face_k(x - 8, y - 8, mm, 1);
        if (o->bore.stage == AG_BABY) { ui_disc(x + 8, y + 8, 11, UI_WHITE); ui_icon_s(x + 4, y + 4, IC_BABY, 8, UI_RGB(236, 120, 160)); }   // (a baby)
        if (o->bday && !o->away) { ui_disc(x - 8, y + 8, 12, UI_RGB(255, 200, 60)); ui_icon_s(x - 12, y + 4, IC_CAKE, 8, UI_WHITE); }   // a birthday today
        if (me && o->bore.stage != AG_BABY) { ui_disc(x + 8, y + 8, 11, UI_WHITE); ui_icon_s(x + 4, y + 4, IC_ARROW, 8, UI_RGB(236, 176, 40)); }
    }
    HM(0)
    draw_action_card(s);
    HM(1)
    // the needs, bottom left: a white card, an icon and a bar for each (green, then yellow, then red)
    static const s8 nic[NEED_N] = { IC_FOOD, IC_DROP, IC_BED, IC_BUBBLES, IC_SOFA, IC_SMILE, IC_CHAT, IC_HOUSE };
    {   // (kept from frame to frame while no bar moves: see gfx_keep_begin)
        u32 k = 0x5bd1e995u + (u32)gfx_wide; for (int n = 0; n < NEED_N; n++) k = k * 131u + (u32)sim_need_val(s, n) + 1u;
        if (!gfx_keep_begin(0, k | 1u)) {
            ui_card(8, 178, 162, 52);
            for (int n = 0; n < NEED_N; n++) {
                int v = sim_need_val(s, n), cx = 14 + (n >> 2) * 78, cy = 183 + (n & 3) * 11;
                int r, g, bb; need_rgb(v, &r, &g, &bb);
                ui_icon(cx, cy - 1, nic[n], v < 20 ? UI_RGB(220, 60, 50) : UI_SOFT);
                ui_bar(cx + 14, cy + 1, 60, 7, v, UI_RGB(r, g, bb));
            }
            gfx_keep_end(0);
        }
    }
    HM(2)
    // the Bore, bottom right: the mood on a big round badge, the name, how they feel, what X would do
    const char *mood = m > 50 ? "STOKED" : m > 15 ? "HAPPY" : m > -15 ? "FINE" : m > -50 ? "SAD" : "MISERABLE";
    if (s->bore.stage == AG_CHILD || s->bore.stage == AG_TEEN) sprintf(b, "GRADE %s", sim_grade(s->grade)); else sprintf(b, "LVL %d", job_level);   // (a kid: the school grade)
    const char *hint = on_board ? skate_hint() : sim_hint();
    { const char *ch = on_board ? "" : citizens_hint(); if (ch[0] && !sim_front_service() && (s->action == ACT_NONE || s->action == ACT_WALK)) hint = ch; }   // (busy: X gets up)
    {   // (kept from frame to frame while nothing on it changes: the key is everything it shows)
        int lv = wants_level(s);
        const char *vh = (!hint[0] && veh_on) ? veh_hud() : "";
        u32 k = 0x1b873593u + (u32)gfx_wide + (u32)(mood[0] << 8) + (u32)(veh_on << 20) + (u32)(hint[0] ? 1 << 22 : 0) + (u32)(lv << 24) + (u32)(100 * s->asp_pts / ASP_MAX) * 4099u;
        k = hkey(hkey(hkey(hkey(k, s->bore.first), mood), b), hint[0] ? hint : vh);
        if (!gfx_keep_begin(1, k | 1u)) {
            ui_card(178, 178, 134, 52);
            ui_disc(196, 196, 28, moodc); ui_disc(196, 196, 24, UI_RGB(250, 252, 255));
            draw_face_k(188, 188, m, 1);
            ui_text(214, 182, 2, s->bore.first, UI_INK);
            ui_text(214, 196, 1, mood, moodt);
            ui_text(216 + ui_tw(1, mood) + 4, 196, 1, b, UI_SOFT);
            ui_bar(214, 208, 94, 5, 100 * s->asp_pts / ASP_MAX, UI_RGB(aspLvCol[lv][0], aspLvCol[lv][1], aspLvCol[lv][2]));   // (the aspiration meter, under the mood)
            if (hint[0]) { char hb_[48]; sprintf(hb_, "%s %s", BORE_USE_LABEL, hint); ui_round(184, 215, 124, 11, 4, UI_RGB(70, 176, 238), UI_BLUE2, 0); ui_textfit(189, 217, 114, hb_, UI_WHITE); }
            else if (veh_on) { ui_round(154, 215, 154, 11, 4, UI_RGB(70, 176, 238), UI_BLUE2, 0); ui_textfit(159, 217, 144, vh, UI_WHITE); }   // (at the wheel: what it is, and the fuel)
            else ui_hints(244, 214, "SEL PHONE", 1);
            gfx_keep_end(1);
        }
    }
    if (cam_view == 2 && (s->action == ACT_NONE || s->action == ACT_WALK)) {   // FIRST PERSON: a dot in the middle of the view; with something to use in front, it grows and says what X does
        if (hint[0]) { int w = ui_tw(1, hint) + 14; ui_disc(160, 120, 9, UI_WHITE); ui_disc(160, 120, 7, UI_BLUE);
                       ui_round(160 - w / 2, 131, w, 11, 4, UI_RGB(70, 176, 238), UI_BLUE2, 0); ui_text(160 - w / 2 + 5, 133, 1, BORE_USE_LABEL, UI_WHITE); ui_text(160 - w / 2 + 14, 133, 1, hint, UI_WHITE); }
        else { ui_disc(160, 120, 5, UI_RGB(40, 40, 40)); ui_disc(160, 120, 3, UI_WHITE); } }
    HM(4)
    // the clock and the money, top right
    ui_card(216, 9, 96, 28);
    { char t_[12]; clock_fmt(t_, clock_min, 0); sprintf(b, "%s %s", sim_day_name(clock_day), t_); }
    ui_text(222, 12, 2, b, UI_INK);
    if (ui_clock12) ui_text_base(222 + ui_tw(2, b) + 3, 12 + ui_cap(2), 1, clock_min / 60 % 24 < 12 ? "AM" : "PM", UI_SOFT);   // (on the time's baseline)
    sprintf(b, "$%ld", cash); ui_text(222, 25, 4, b, UI_RGB(40, 150, 50));   // (money in the number type)
    { static const u32 SC[4] = { UI_RGB(236, 120, 170), UI_RGB(236, 170, 30), UI_RGB(214, 110, 30), UI_RGB(80, 150, 220) };   // the season, and its festival on the last day
      int se = sim_season(), fe = sim_festival(); { const char *sn = fe ? sim_festival_name(se) : sim_season_name(se); ui_badge(160 - (ui_tw(1, sn) + 10) / 2, 8, sn, fe ? UI_AMBER : SC[se], UI_WHITE); }
      { int wx = world_zone == ZONE_ISLAND ? 0 : sim_weather();   // the weather: rain in streaks, hail in white pellets, snow in thick flakes (out of doors, and lighter through a window)
        int ou = sim_outdoors(s);
        if (wx == 1) for (int i = 0; i < (ou ? 90 : 30); i++) { int x = (i * 37 + frame * 3) % 340 - 10, y = (i * 53 + frame * (14 + i % 5)) % 240 - 8; gfx_rect_c(x, y, 1, 9, RGB(14, 20, 31), 1); gfx_rect_c(x + 1, y, 1, 7, RGB(20, 26, 31), 1); }
        if (wx == 2) for (int i = 0; i < (ou ? 45 : 15); i++) { int x = (i * 61 + frame * 4) % 330 - 5, y = (i * 47 + frame * (16 + i % 4)) % 236 - 6; ui_disc(x, y, 6, UI_RGB(240, 248, 255)); ui_disc(x, y, 4, UI_WHITE); }
        if (wx == 3) for (int i = 0; i < (ou ? 110 : 40); i++) { int sp = 1 + i % 3, x = (i * 43 + isin((frame * 7 + i * 300) & 4095) / 90 + 320 * 4 + frame / 2) % 330 - 5, y = (i * 29 + frame * sp * 2 / 3) % 236 - 6; ui_disc(x, y, 4 + (i & 1) * 2, UI_WHITE); } }
      if (world_zone != ZONE_ISLAND && sim_outdoors(s) && !sim_weather()) {   // petals, leaves and snow drift down outdoors; confetti at the festival
          static const u32 PC[4] = { UI_RGB(255, 190, 210), UI_RGB(255, 255, 255), UI_RGB(230, 130, 40), UI_RGB(250, 250, 255) };
          int n = fe ? 24 : se == 1 ? 0 : 18;
          for (int i = 0; i < n; i++) { int sp = 1 + (i % 3), x = (i * 53 + frame * (fe ? 0 : 1) / 2 * (i & 1 ? 1 : -1) + isin((frame * 9 + i * 400) & 4095) / 140 + 320 * 4) % 320, y = (i * 41 + frame * sp / 2) % 230 - 4;
              ui_disc(x, y, 5, fe ? SC[i & 3] ^ (u32)(i * 0x331) : PC[se]); } } }
    HM(5)
    { int ic = sim_speed <= 1 ? IC_PLAY : IC_FAST; ui_icon_disc(301, 29, 12, ic, sim_speed >= 3 ? UI_RGB(236, 150, 40) : UI_BLUE, UI_WHITE); }
    { int day_ = clock_min >= 360 && clock_min < 1200; ui_icon(282, 24, IC_SUN, day_ ? UI_RGB(236, 170, 30) : UI_RGB(120, 140, 200)); }
    {   // the want, under the clock
        char t[32]; wants_text(s, (frame / 240) & 3, t);
        int w = ui_tw(1, t) + 22;
        ui_card(312 - w, 40, w, 14); ui_icon(316 - w, 41, IC_STAR, UI_RGB(236, 170, 30)); ui_text(330 - w, 43, 1, t, UI_INK);
        if (wants_flash_t > 0 && state == ST_LIFE) { int fw = ui_tw(2, wants_flash) + 16; ui_card(160 - fw / 2, 86, fw, 18); ui_textc(160, 89, 2, wants_flash, wants_flash[0] == 'W' ? UI_RGB(40, 150, 50) : UI_RGB(200, 60, 50)); wants_flash_t--; }
    }
    if (story_id && story_ch < 5 && world_zone != ZONE_ISLAND) {   // the story: this chapter's next task, under the want
        char t[48]; if (story_hud(t)) { int w = ui_tw(1, t) + 22; ui_card(312 - w, 56, w, 14); ui_icon(316 - w, 57, IC_BOOK, UI_BLUE2); ui_text(330 - w, 59, 1, t, UI_INK); } }
    { extern int citizens_card_on(void); feed_draw(citizens_card_on() ? 108 : 38); }   // (under the person card when it shows)
    if (venue_t && VSync(-1) - venue_t < 240) venue_draw(); else venue_t = 0;
    if (world_zone == ZONE_ISLAND) {   // the castaway's stores, and the secrets found
        int x = 218, y = 57; static const s8 ic[4] = { IC_WOOD, IC_STONE, IC_SPROUT, IC_FOOD };
        const int v[4] = { isl_wood, isl_stone, isl_leaves, isl_food };
        static const u32 icc[4] = { UI_RGB(150, 100, 50), UI_RGB(120, 124, 132), UI_RGB(70, 160, 70), UI_RGB(220, 120, 40) };
        ui_card(x, y, 94, 40);
        for (int k = 0; k < 4; k++) { int cx = x + 4 + (k & 1) * 46, cy = y + 3 + (k >> 1) * 12;
            ui_icon(cx, cy, ic[k], icc[k]); sprintf(b, "%d", v[k]); ui_text(cx + 15, cy + 2, 1, b, k == 3 && !isl_food ? UI_BADT : UI_INK); }
        ui_icon(x + 4, y + 27, IC_STAR, UI_RGB(236, 170, 30)); sprintf(b, "SECRETS %d/%d", isl_secret_count(), SEC_N); ui_text(x + 19, y + 29, 1, b, UI_INK);
    }
    HM(6)
    skate_hud();
    cheer_poll(); cheer_draw();
    citizens_hud();
    { static int hint_vb = -1; if (hint_vb < 0) hint_vb = VSync(-1);   // (the controls, for the first few seconds of play only)
      if (state == ST_LIFE && VSync(-1) - hint_vb < 480) ui_hintbar(150, "L1 R1 TURN|L2 R2 ZOOM|X USE|SQ RUN"); }
    if (show_fps) { extern int vox_t_hair, vox_t_block, vox_t_face, vox_n_hair, vox_n_block;
        gfx_rect(2, 57, 316, 86, 0, 0, 0, 0);
        { extern int gfx_last_wait; sprintf(b, "%d FPS  %d PRIMS %dK SHED%d GW%d%s", fps_val, gfx_last_prims, gfx_last_bytes >> 10, shed_lvl, gfx_last_wait, gfx_last_overflow ? " FULL!" : ""); } gfx_text(6, 60, 1, b, 120, 255, 120);
        { extern int gfx_last_wait; static int mx_, mx_shown, mx_n; if (t_cpu > mx_) mx_ = t_cpu; if (++mx_n >= 60) { mx_shown = mx_; mx_ = 0; mx_n = 0; }
          static int mw, ms, ml, mu, mbb, mh, mws, mss, mls, mus, mbs, mhs; if (t_world > mw) mw = t_world; if (t_sims > ms) ms = t_sims; if (t_logic > ml) ml = t_logic;
          if (t_upd > mu) mu = t_upd; if (t_bub > mbb) mbb = t_bub; if (t_hud > mh) mh = t_hud;
          if (mx_n == 0) { mws = mw; mss = ms; mls = ml; mus = mu; mbs = mbb; mhs = mh; mw = ms = ml = mu = mbb = mh = 0; }
          sprintf(b, "MAX%d W%d B%d S%d U%d BB%d H%d", mx_shown, mws, mss, mls, mus, mbs, mhs); }
        gfx_text(6, 69, 2, b, 120, 255, 120);
        { extern int cit_n_full, cit_n_lod; sprintf(b, "FL%d/%d WA%d/%d IT%d/%d RF%d/%d", gfx_prof_last[0], gfx_profn_last[0], gfx_prof_last[1], gfx_profn_last[1], gfx_prof_last[2], gfx_profn_last[2], gfx_prof_last[3], gfx_profn_last[3]);
        gfx_text(6, 88, 2, b, 255, 255, 120); sprintf(b, "SM%d/%d CF%d/%d CL%d/%d X%d", gfx_prof_last[4], gfx_profn_last[4], gfx_prof_last[5], gfx_profn_last[5], gfx_prof_last[6], gfx_profn_last[6], gfx_prof_last[7]); }
        gfx_text(6, 106, 2, b, 255, 255, 120);
        { extern int vox_n_rad; sprintf(b, "JNT%d PREP%d LUT%d RAD%d CELLS%d FH%d", vox_t_face, vox_n_hair, vox_n_block, vox_n_rad, vox_t_block, vox_t_hair); vox_n_rad = 0; } gfx_text(6, 124, 2, b, 255, 200, 200); if (0) gfx_text(6, 69, 2, b, 120, 255, 120);
        { extern int prof_on, prof_total; extern int prof_top(int, u32 *); prof_on = 1;   // the sampling profiler's busiest code (addresses: nm -n bore2.elf)
          static char pl[9][16]; static int pn;
          if ((frame & 127) == 0) { pn = 0; for (int k = 0; k < 9; k++) { u32 ad = 0; int n = prof_top(k, &ad); if (!n) break; sprintf(pl[k], "%05X %d", (unsigned)(ad & 0xfffff), n * 1000 / (prof_total ? prof_total : 1)); pn = k + 1; } }
          gfx_rect(0, 143, 320, 44, 0, 0, 0, 0);
          for (int k = 0; k < pn; k++) gfx_text(4 + (k % 3) * 106, 145 + (k / 3) * 14, 1, pl[k], 255, 255, 255); }
        vox_t_hair = vox_t_block = vox_t_face = vox_n_hair = vox_n_block = 0; }
}

static int alone_opt = 1;   // (OPTIONS > LIFE > YOUR BORE ALONE, from opts_apply)
// the map window following you (world_stream): the update asks (now 0: it may wait for a frame with time to spare), the end of a frame
// with time left before its vblank moves it (now 1)
static void life_stream(int now) {
    const Sim *s = &sims[player]; int dtx, dty, ts_ = hb_now();
    if (world_stream_now(sim_tile_x(s), sim_tile_y(s), &dtx, &dty, now)) { sim_shift(dtx, dty); citizens_shift(dtx, dty);
#ifndef CAM_OLD
        bore_camera_rebase_axis(cam_fx,&cam_ax,-dtx*TILE);
        bore_camera_rebase_axis(cam_fz,&cam_az,dty*TILE);
#endif
        cam_fx -= dtx * TILE; cam_fz += dty * TILE;
        { extern int dbg_shift_hb, dbg_shifts; int d = hb_now() - ts_; if (d > dbg_shift_hb) dbg_shift_hb = d; dbg_shifts++; } }
}
static void life_update(int steps) {
    if (rts_pending) { rts_pending = 0; rts_open(ST_LIFE, 1); return; }
    if (nh_pending) { nh_pending = 0; nhood_open(1); return; }
    if (mode_pending == 1) { mode_pending = 0; travel_go(ZONE_ISLAND); story_visit[1] = 1; sim_note("STRANDED! THE BOAT HOME IS ON THE BEACH"); return; }
    if (mode_pending == 2) { mode_pending = 0; if (!story_id) { sim_note("RAGS TO RICHES: $1,000 TO YOUR NAME"); sim_note("GOAL: A HOME OF YOUR OWN"); } }
#ifdef AUTO_GHOST
    { static int done; extern int sim_debug_grave(void); if (!done && frame > 60 && home_is_here()) done = sim_debug_grave(); ghost_mode = 2; }
#endif
    ghost_tick(steps, frame);
    if (!(frame & 31) && bm_gen >= 7 && world_zone == ZONE_CITY && world_wbx >= 0 && state == ST_LIFE) {   // (world version 7: walking into another neighbourhood: its name on the feed)
        extern int bm_edit_stamp;
        static char nbl[24]; static int lastx=-1,lasty=-1,lastedit=-1;
        int bx=world_wbx+sim_tile_x(&sims[player])/BM_BLK,by=world_wby+sim_tile_y(&sims[player])/BM_BLK;
        char nn[24]; const char *nb=bm_nb_name(bx,by,nn);
        if(!nb&&(lastx!=bx||lasty!=by||lastedit!=bm_edit_stamp)){
            BInfo info;BoreTrail trail;bm_block(bx,by,&info);bm_trail_plan(bx,by,&info,&trail);
            nb=bm_trail_label(trail.kind);
            if(!nb)nbl[0]=0;
        }
        if(nb&&strcmp(nb,nbl)){sim_note(nb);strcpy(nbl,nb);}
        lastx=bx;lasty=by;lastedit=bm_edit_stamp; }
#ifdef AUTO_REALM
    { static int ar; if (++ar == 40 && (ovl = ovl_load("KINGDOM.OVL"))) { ovl->open(0); state = ST_REALM; return; } }   // (test builds: straight into KINGDOM MODE)
#endif
#ifdef AUTO_GOTCHI
    { static int ag; if (++ag == 40) {
        for (int k = 0; k < nsims && k < 3; k++) { gotchi_buy(k); Toy *t = gotchi_toy(k); static const u8 st[8] = { 4, 4, 3, 4, 2, 1, 0, 4 }, fm[8] = { 0, 3, 1, 2, 0, 0, 0, 1 };
            for (int i = 0; i < (k == 0 ? 8 : k == 1 ? 5 : 2); i++) { gotchi_egg(t, i); Blob *b = &t->b[i]; b->sp = (u8)((i * 2 + k * 3 + (AUTO_GOTCHI & 1)) % 16); b->stage = st[i]; b->form = fm[i]; b->hun = 3; b->hap = 4; b->bond = (u8)(i * 14); b->age = 16; b->poop = (u8)(i == 1 && k == 0); if (i == 2) b->hun = 0; t->x[i].nrg = (u8)(95 - i * 9); t->x[i].hyg = (u8)(100 - i * 11); t->x[i].sk[i % 3] = (u8)(10 + i * 8); if (i == 4) t->x[i].wish = 3 | 8; t->x[i].bd = (u8)(i & 3);
                if (st[i] == 4) gotchi_dex_see(b->sp, b->form); } }
        for (int k = 0; k < 40; k += 3) gotchi_dex_see(k / 4, k & 3);
        { Toy *t0 = gotchi_toy(0); if (t0) {   // (a family to look at: a pair, their young, two grandparents who passed on, a rare mutant, a hat)
            Line *ga = &gline[30], *gb = &gline[31]; memset(ga, 0, sizeof *ga); memset(gb, 0, sizeof *gb); ga->id = 200; ga->sp = 2; ga->nm = 7; ga->fc = (u8)(64 | 3 << 3 | 0); ga->pg = 5; gb->id = 201; gb->sp = 7; gb->nm = 9; gb->fc = (u8)(64 | 2 << 3 | 3); gb->pg = 2;
            Line *a = gotchi_line(t0->k[0].id), *b = gotchi_line(t0->k[1].id);
            if (a && b) { a->mom = 200; a->dad = 201; a->pg |= 1 << 3; b->pg |= 1 << 3; t0->k[0].mate = 2; t0->k[1].mate = 1; t0->b[0].gen = t0->b[1].gen = 1;
                for (int i = 2; i < 8; i++) { Line *c = gotchi_line(t0->k[i].id); if (c && i != 3) { c->mom = a->id; c->dad = b->id; c->pg = (u8)((c->pg & 7) | 2 << 3); t0->b[i].gen = 2; } } }
            t0->k[0].acc = 6; t0->k[1].acc = 1; t0->k[2].mut = 1; t0->k[2].acc = 3; t0->k[4].mut = 4; t0->k[5].col = 7; t0->k[6].col = 3; t0->k[6].acc = 7; t0->k[3].col = 2; t0->k[3].acc = 2; t0->b[3].sp = 17; t0->b[2].sp = 16; t0->b[4].sp = 18; t0->b[5].sp = 19;
            t0->b[2].fl |= GF_TANTRUM; t0->b[4].fl |= GF_SICK; t0->b[6].hap = 0; t0->deco = 0x2B; gotchi_diary(GD_HATCH, a ? a->id : 0); gotchi_diary(GD_EGG, 3); gotchi_diary(GD_PASS, 200); gt_h = 30; gt_done = 0; }
          { Toy *t1 = gotchi_toy(1); if (t1) for (int i = 0; i < 5; i++) { t1->b[i].bond = 90; t1->b[i].hun = t1->b[i].hap = 4; } } }
        if (AUTO_GOTCHI < 20) sim_want_gotchi = (AUTO_GOTCHI >> 1) + 1;
        else if (AUTO_GOTCHI >= 26) {   // (the party pack: its things about the house, a guest list, a party going)
            int px = sim_tile_x(&sims[player]), py = sim_tile_y(&sims[player]), put = 0; static const u8 ch[8] = { AUTO_GOTCHI >= 32 ? 0xCF : 0xC7, AUTO_GOTCHI >= 32 ? 0xD0 : 0xC8, AUTO_GOTCHI >= 32 ? 0xD1 : 0xC9, AUTO_GOTCHI >= 32 ? 0xD2 : 0xCA, 0xCB, 0xCC, 0xCD, 0xCE };
            for (int r = 3; r < 9 && put < 8; r++) for (int dy = -r; dy <= r && put < 8; dy++) for (int dx = -r; dx <= r && put < 8; dx++) { if (ABS(dx) != r && ABS(dy) != r) continue; int x = px + dx, y = py + dy; if (x > 0 && y > 0 && x < MW && y < MH && lifeMap[y][x] == '.' && ((x + y) % 3) == 0 && (x & 1)) lifeMap[y][x] = (char)ch[put++]; }
            world_touched(); for (int i = 0; i < 90; i++) { pop_per[i * 7].rel = (s8)(20 + i % 50); }
            if (AUTO_GOTCHI == 26) sim_want_party = 1;
            if (AUTO_GOTCHI == 28) { party_open = 1; cash += 500; party_begin(); }
            if (AUTO_GOTCHI == 30 || AUTO_GOTCHI == 33) { int i; for (i = 0; i < items_count(); i++) if ((u8)items_at(i) == (AUTO_GOTCHI == 33 ? 0xCF : 0xC7)) break; build_item = i; build_x = px; build_y = py; build_tool = 0; room_on = 0; build_msg_t = 0; state = ST_BUILD; }
        }
        else {   // (the guide's pictures: the toy's things about the house, the catalog, the options)
            int px = sim_tile_x(&sims[player]), py = sim_tile_y(&sims[player]), put = 0; static const u8 ch[9] = { 0xBE, 0xBF, 0xC0, 0xC1, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6 };
            if (AUTO_GOTCHI != 21 && AUTO_GOTCHI != 23) for (int r = 1; r < 8 && put < 9; r++) for (int dy = -r; dy <= r && put < 9; dy++) for (int dx = -r; dx <= r && put < 9; dx++) { if (ABS(dx) != r && ABS(dy) != r) continue; int x = px + dx, y = py + dy; if (x > 0 && y > 0 && x < MW && y < MH && lifeMap[y][x] == '.' && ((x + y) & 1) == 0) lifeMap[y][x] = (char)ch[put++]; }
            world_touched(); sim_gotchi_mood(player, 2); sim_gotchi_mood(player, 1); sim_note("A BOREAGOTCHI HATCHED!");
            if (AUTO_GOTCHI == 22) { int i; for (i = 0; i < items_count(); i++) if ((u8)items_at(i) == 0xBE) break; build_item = i; build_x = px; build_y = py; build_tool = 0; room_on = 0; build_msg_t = 0; state = ST_BUILD; }
            if (AUTO_GOTCHI == 23 || AUTO_GOTCHI == 21) {   // (the toy's dock, the thing with the 8x8 egg: close up on the floor (23), or in build mode with the cursor on it (21); test/gegg_prop.txt)
                put = 0; for (int r = 1; r < 8 && put < 3; r++) for (int dy = -r; dy <= r && put < 3; dy++) for (int dx = -r; dx <= r && put < 3; dx++) { int x = px + dx, y = py + dy; if ((ABS(dx) != r && ABS(dy) != r) || x < 1 || y < 1 || x >= MW || y >= MH) continue; if (lifeMap[y][x] == '.' && ((x + y) & 1) == 0) lifeMap[y][x] = (char)0xBE, put++; }
                world_touched(); cam_dist = 900; cam_pitch = 620;
                if (AUTO_GOTCHI == 21) { int i; for (i = 0; i < items_count(); i++) if ((u8)items_at(i) == 0xBE) break; build_item = i; build_x = px - 2; build_y = py + 2; build_tool = 0; room_on = 0; build_msg_t = 0; state = ST_BUILD; } }
            if (AUTO_GOTCHI == 24) opts_dbg(5, 5, ST_LIFE); } } }
#endif
#ifdef AUTO_GFIRST
    { static int af; if (++af == 40) { gotchi_buy(player); sim_want_gotchi = 2; } }   // (test builds: a toy fresh from the shop, straight into the first run)
#endif
#ifdef AUTO_SUPER
    { static int as_; if (++as_ == 40) {   // (test builds: a band of the family, skilled by AUTO_SUPER, straight into the band screens)
        extern void band_test_setup(int lv); band_test_setup(AUTO_SUPER); sim_want_super = 1; } }
#endif
#ifndef AUTO_RWAIT
#define AUTO_RWAIT 40
#endif
#ifdef AUTO_SCARD
    { static int as_; if (state == ST_LIFE && ++as_ == 200) { story_id = AUTO_SCARD; story_begin(); } }   // (test builds: a story starts in the life: the opening film, then the chapter card)
#endif
#if defined(AUTO_CARD) && defined(AUTO_CARD_ZONE)
    { static int ac_; if (++ac_ == 60) { story_paid = 1; job_level = 2; travel_go(AUTO_CARD_ZONE); } }   // (test builds: out among the crowd townies of the island (1) or the town (2), for the card shots)
#endif
#if defined(AUTO_CARD) && (AUTO_CARD & 4)
#ifndef AUTO_CARD_N
#define AUTO_CARD_N 1
#endif
#ifndef AUTO_CARD_PG
#define AUTO_CARD_PG 90
#endif
    { extern int dbg_cardname; static int pgt_; if (dbg_cardname >= AUTO_CARD_N && !pgt_) pgt_ = frame; if (pgt_ && pgt_ != -1 && frame >= pgt_ + AUTO_CARD_PG && state == ST_LIFE) { pgt_ = -1;
#if AUTO_CARD & 16
      panel_tab = 5; state = ST_PANEL;   // (16: the Life panel's TRAITS tab instead)
#else
      if ((ovl = ovl_load("CREATE.OVL"))) { ovl->open(2); state = ST_SPACE; }
#endif
    } }   // (the traits page, 90 frames after they moved in: LEFT picks the newest housemate)
#endif
#ifdef AUTO_RESORT
    { static int ar; ar++;
#ifdef AUTO_ZONE
      if (ar == 20) travel_go(AUTO_ZONE);
#endif
      if (ar == AUTO_RWAIT) { cash = 90000; pk_data[0] = 0x0b; pk_data[39] |= 4; sim_want_resort = AUTO_RESORT; } }
#endif
#ifdef AUTO_PKGOAL
    { static int ag; if (++ag == 40) { dj_xp = 1000; pk_ext[PKX_PARTY] = 16; pk_ext[PKX_PARTY + 1] = 9; pk_ext[PKX_PRISON] = 1; pk_ext[PKX_PRISON + 3] = 2; space_done = 7; pet_kind = 1; pet_hun = 90; cash = 1000; } }   // (test builds: some pack goals done, for the PACK GOALS page)
#endif
#ifdef AUTO_DJ
    { static int ad; if (++ad == 40) { dj_xp = AUTO_DJ; sim_want_dj = 1; } }   // (test builds: straight to the DJ booth, at that skill)
#endif
#ifdef AUTO_FIGHT
    { static int af; if (++af == 40) sim_want_arcade = AUTO_FIGHT; }   // (test builds: straight to a cabinet)
#endif
    if (dog_want_name) { dog_want_name = 0; name_open(dog_edit.name, 12, "NAME YOUR DOG", 0); return; }   // (the dog maker's typing screen; then it comes back)
    if (dog_resume && !sim_want_dog) { dog_resume = 0; sim_want_dog = DOG_RESUME; }
    if (sim_want_resort) { static const char *const pf_[3] = { "PARADISE.OVL", "FARM.OVL", "SKYSEA.OVL" }; int w_ = sim_want_resort - 1, a_ = w_ & 3; sim_want_resort = 0; if ((ovl = ovl_load(pf_[(w_ >> 2) % 3]))) { ovl->open(a_); state = ST_SPACE; } return; }   // (ISLAND PARADISE: a file of its own on the disc)
    if (tr_pend_flag && !tr_pend_cool && nsims) tr_assign_run();   // (a new housemate, a birthday, an unlocked slot or a won trait: their traits are assigned from their personality, one member a frame, resident: no disc load, no hitch)
    if (sim_want_space) { sim_want_space = 0; if ((ovl = ovl_load("SPACE.OVL"))) { ovl->open(0); state = ST_SPACE; } return; }
    if (sim_want_prison) { int n = sim_want_prison; sim_want_prison = 0; if ((ovl = ovl_load("PRISON.OVL"))) { ovl->open(n); state = ST_PRISON; } return; }   // (HARD TIME: its own file on the disc)
    if (sim_want_dog) { int entry = sim_want_dog; sim_want_dog = 0; if ((ovl = ovl_load("DOG.OVL"))) { ovl->open(entry); state = ST_DOG; } return; }
    if (sim_want_home) { sim_want_home = 0; if (world_zone == ZONE_CITY) home_go(); return; }   // (a Bore with a need and nothing to use out here: home by taxi)
    if (sim_want_bus) { sim_want_bus = 0; map_bus = 1; map_t = -1; state = ST_MAP; return; }   // (a bus stop: the bus map)
    if (sim_want_super) { sim_want_super = 0; if ((ovl = ovl_load("SUPER.OVL"))) { ovl->open(0); state = ST_SUPER; } return; }   // (SUPERSTAR: the band)
    if (sim_want_dj) { sim_want_dj = 0; if ((ovl = ovl_load("DJ.OVL"))) { ovl->open(0); state = ST_DJ; } return; }   // (the DJ booth: a file of its own on the disc)
    if (sim_want_party) { sim_want_party = 0; if ((ovl = ovl_load("PARTY.OVL"))) { ovl->open(0); state = ST_PARTY; } return; }   // (the PARTY pack: the guest list, a file of its own on the disc)
    if (sim_want_gotchi) { int g_ = sim_want_gotchi - 1; sim_want_gotchi = 0; if ((ovl = ovl_load("GOTCHI.OVL"))) { ovl->open(g_); state = ST_GOTCHI; } return; }   // (the BOREAGOTCHI! pack: a file of its own on the disc)
    if (sim_want_arcade) { int g_ = sim_want_arcade - 1; sim_want_arcade = 0; if ((ovl = ovl_load(arcade_file(g_)))) { ovl->open(g_); state = ST_ARCADE; } return; }   // (an arcade cabinet, the prize counter)
    if (sim_want_jobs) { sim_want_jobs = 0; jobs_board = 1; jobs_open(); sub_back = ST_LIFE; state = ST_JOBS; return; }   // (the computer's JOB BOARD)
    if (story_card()) { sc_t = 0; state = ST_SCARD; if (story_card() == 1 && story_ch == 0 && film_go(1, ST_SCARD)) return; audio_voice(VOICE_FINISHED); return; }   // a chapter begins, or one is done
    Sim *s = &sims[player];
    {   // YOUR BORE ALONE (borrowed from BORE on the GBA): the pad left alone a while, your Bore looks after itself like the rest of the
        // household (needs first, a chat now and then; never a fight or a proposal: those stay yours). Any button gives it back at once.
        static int quiet, alone; int touched = (u16)~btn != 0 || (analog && (ABS(ls_x) > 20 || ABS(ls_y) > 20 || ABS(rs_x) > 20 || ABS(rs_y) > 20));
        int wait = alone_opt == 2 ? 600 : 1500;
        if (touched || !alone_opt || on_board || s->bore.stage == AG_BABY) {
            if (alone) { alone = 0; s->ai = 0; if (s->action == ACT_WALK) sim_player_cancel_sim(s); }
            quiet = 0;
        } else if ((quiet += steps) >= wait && !alone) { alone = 1; s->ai = 1; sim_note("ON ITS OWN NOW: ANY BUTTON TAKES OVER"); }
        if (alone) { s->ai = 1; goto moved_alone; }
    }
    // movement: the stick relative to the camera
    int mx = 0, mz = 0;
    if (analog && (ls_x || ls_y)) { mx = ls_x * 32; mz = -ls_y * 32; }
    else {
        if (HELD(PAD_LEFT)) mx = -4096; if (HELD(PAD_RIGHT)) mx = 4096;
        if (HELD(PAD_UP)) mz = 4096; if (HELD(PAD_DOWN)) mz = -4096;
    }
#ifdef AUTO_SKATE
    extern int tst_on, tst_wx, tst_wz;
    if (tst_on) { for (int k = 0; k < steps; k++) sim_player_move(tst_wx, tst_wz, 0); goto moved_; }   // (test builds: the stick, in world space)
#endif
    if (cam_view == 2 || veh_on) {   // first person: up and down walk (and at the wheel: up is gas, down reverses, left and right steer), left and right (and L1 R1) turn
        int turn = -((mx * 50) >> 12); if (cam_view == 2) { if (HELD(PAD_L1)) turn += 60; if (HELD(PAD_R1)) turn -= 60; }   // (yaw grows to the LEFT of a south-facing eye: right is a negative turn)
        { static int fp_turn; if (veh_on && cam_view != 2) turn = turn * 2 / 3; fp_turn += (turn - fp_turn) / 3; if (!turn && ABS(fp_turn) < 6) fp_turn = 0; turn = fp_turn;   // (a turn eases in and out, not a jerk)
          if (cam_view == 2 && ((PRESSED(PAD_L1) && HELD(PAD_R1)) || (PRESSED(PAD_R1) && HELD(PAD_L1)))) { s->yaw = (s->yaw + 2048) & 4095; fp_turn = turn = 0; } }   // L1 + R1 together: about face
        if (!mz && !turn) { int n_ = on_board ? steps : 1; for (int k = 0; k < n_; k++) sim_player_tank(0, 0, 0); }
        else for (int k = 0; k < steps; k++) sim_player_tank(mz, turn, HELD(PAD_SQUARE));
    } else if (mx || mz) {   // turn the push by the camera yaw: "up" = away from the camera
        int c = icos(cam_yaw), sn = isin(cam_yaw);
        int wx = (mx * c + mz * sn) >> 12, wz = (mz * c - mx * sn) >> 12;
        for (int k = 0; k < steps; k++) sim_player_move(wx, wz, HELD(PAD_SQUARE));
    } else { int n_ = on_board ? steps : 1; for (int k = 0; k < n_; k++) sim_player_move(0, 0, 0); }   // (a board rolls on every step)
    moved_alone: ;
#ifdef AUTO_SKATE
    moved_: ;
#endif
    if ((PRESSED(PAD_L2) && HELD(PAD_R2)) || (PRESSED(PAD_R2) && HELD(PAD_L2))) {   // L2 + R2 together: the next camera
        extern void cam_view_set(int v); cam_view_set((cam_view + 1) % 3);
    }
    if (cam_view != 2 && ((PRESSED(PAD_L1) && HELD(PAD_R1)) || (PRESSED(PAD_R1) && HELD(PAD_L1)))) cam_yaw = (2048 - s->yaw) & 4095;   // L1 + R1: round behind you
    if (on_board && cam_view == 0 && skate_speed() > 6 && !skate_air()) {   // riding: the camera follows round behind the way you are rolling (a skate game's chase camera)
        int d = (((2048 - skate_dir()) - cam_yaw + 2048) & 4095) - 2048;
        cam_yaw = (cam_yaw + d * MIN(steps, 4) / 24) & 4095;
    }
    if (veh_on && cam_view != 2 && !HELD(PAD_L1) && !HELD(PAD_R1) && !(analog && (rs_x || rs_y))) {   // at the wheel: the camera swings round behind the car
        int d = (((2048 - s->yaw) - cam_yaw + 2048) & 4095) - 2048;
        cam_yaw = (cam_yaw + d * MIN(steps, 4) / 20) & 4095;
    }
    if (veh_on && PRESSED(PAD_TRIANGLE)) { sim_note("BEEP BEEP!"); audio_voice(VOICE_FINISHED); traffic_honk(); }
    if (cam_view == 1 && s->gait.amp > 2000 && s->action == ACT_NONE) {   // BEHIND: the camera swings round behind as you walk
        int d = (((2048 - s->yaw) - cam_yaw + 2048) & 4095) - 2048;
        cam_yaw = (cam_yaw + d * MIN(steps, 4) / 12) & 4095;
    }
    if (on_board) {   // riding: the buttons are the board's (skate.c)
        int h = (HELD(PAD_CROSS) ? SKB_X : 0) | (HELD(PAD_SQUARE) ? SKB_SQ : 0) | (HELD(PAD_CIRCLE) ? SKB_O : 0) | (HELD(PAD_TRIANGLE) ? SKB_TRI : 0) | (HELD(PAD_L1) ? SKB_L1 : 0) | (HELD(PAD_R1) ? SKB_R1 : 0);
        int p_ = (PRESSED(PAD_CROSS) ? SKB_X : 0) | (PRESSED(PAD_SQUARE) ? SKB_SQ : 0) | (PRESSED(PAD_CIRCLE) ? SKB_O : 0) | (PRESSED(PAD_TRIANGLE) ? SKB_TRI : 0) | (PRESSED(PAD_L1) ? SKB_L1 : 0) | (PRESSED(PAD_R1) ? SKB_R1 : 0);
#ifdef AUTO_SKATE
        { extern int tst_held, tst_pr; h |= tst_held; p_ |= tst_pr; tst_pr = 0; }
#endif
        skate_input(h, p_);
    } else
    if (PRESSED(PAD_CROSS)) {   // X: busy - stop; otherwise the pie menu (one option: just do it)
        Sim *me = &sims[player];
        if (me->action != ACT_NONE && me->action != ACT_WALK) sim_player_interact();
        else if (citizens_punch()) { }   // a fight is on and someone is in reach
        else { pie_cit = 1; pie_n = sim_front_service() ? 0 : citizens_pie_open(pie_opt);   // a civilian in front of you first, then the things (a counter right ahead wins)
               if (!pie_n) { pie_cit = 0; pie_n = sim_pie_open(pie_opt); }
               if (pie_n == 1) { if (pie_cit) citizens_pie_do(0); else sim_pie_do(0); } else if (pie_n > 1) { pie_sel = 0; state = ST_PIE; } else audio_voice(VOICE_NAH); }
    }
    if (PRESSED(PAD_CIRCLE) && !on_board) sim_player_cancel();
    if (PRESSED(PAD_TRIANGLE) && !on_board && !veh_on) { sim_speed = sim_speed % 3 + 1; }
#ifdef PT_DBG
    if (PRESSED(PAD_L3)) { extern void sim_dbg_warp(void); static int shopped; if (job_none && !shopped) { for (int i = 0; i < pop_nplace; i++) if (pop_place[i].lot == LOT_SHOP) { shopped = 1; taxi_to_block(pop_place[i].bx, pop_place[i].by, -1, -1, "A SHOP"); break; } } else sim_dbg_warp(); }
#else
    if (PRESSED(PAD_L3)) show_fps ^= 1;
#endif
#ifdef AUTO_SWITCH
    { static int n_; n_ += steps; if (n_ > 200 && nsims < 3) { for (int k = 0; k < 3; k++) { Bore b; look_default(&b); b.stage = AG_ADULT; look_random(&b); sim_add(&b, sim_tile_x(&sims[player]), sim_tile_y(&sims[player]) + 1, 1); } }
      static int o_; if (n_ > 320 && !o_ && nsims > 1) { o_ = 1; sw_open(ST_LIFE); return; } }   // (test builds: the SWITCH SIM card)
#endif
    if (PRESSED(PAD_R3) && !HELD(PAD_L3) && nsims > 1 && !on_board && !veh_on) { sw_open(ST_LIFE); return; }   // R3: SWITCH SIM
    { extern int getenv_noshadow, dbg_noao, dbg_nograd; if (PRESSED(PAD_R3) && HELD(PAD_L3)) { static int mode; mode = (mode + 1) & 3; getenv_noshadow = mode == 1; dbg_noao = mode == 2; dbg_nograd = mode == 3; } }
    if (PRESSED(PAD_SELECT)) { extern void phone_open(void); phone_open(); }   // the phone in your pocket
    { extern int dbg_sum_lg[4]; int t0 = hb_now(), t1, t2, t3; for (int k = 0; k < steps; k++) sim_step(); t1 = hb_now(); citizens_update(steps); t2 = hb_now(); traffic_update(steps); t3 = hb_now();
      dbg_sum_lg[0] += t1 - t0; dbg_sum_lg[1] += t2 - t1; dbg_sum_lg[2] += t3 - t2; dbg_sum_lg[3] += steps; t_logic = t3 - t0;
#ifdef AUTO_CITY
      { extern int dbg_lg_max[2], dbg_cit_hist[12], dbg_sim_hist[12]; if (t2 - t1 > dbg_lg_max[0]) dbg_lg_max[0] = t2 - t1; if (t1 - t0 > dbg_lg_max[1]) dbg_lg_max[1] = t1 - t0; dbg_cit_hist[MIN(11, MAX(0, t2 - t1) / 20)]++; dbg_sim_hist[MIN(11, MAX(0, t1 - t0) / 40)]++; }
#endif
    }
    {   // SAN BOREAS: the map window follows you a block at a time (everything slides with it)
        int dtx, dty;
#ifdef AUTO_CITY
        { static int fr_, done_; fr_ += steps;   // (test builds: by the clock, 60 a second, so runs at any frame rate line up)
#ifdef AB_CFG
          { extern volatile u8 ab_cfg[8]; if (fr_ > 100) { switch (ab_cfg[4]) { case 2: cam_dist = 700; cam_pitch = 380; break; case 3: cam_dist = 3600; cam_pitch = 760; break; case 4: cam_view = 2; break; case 5: cam_dist = 2600; cam_pitch = 200; break; } } }   // (5: a low camera that sees the horizon)
#elif defined(AUTO_CAMTEST)
          if (fr_ > 100) { switch (AUTO_CAMTEST) { case 2: cam_dist = 700; cam_pitch = 380; break; case 3: cam_dist = 3600; cam_pitch = 760; break; case 4: cam_view = 2; break; } }   // (test builds: zoomed in, zoomed out, first person)
#endif
#if defined(AUTO_TOUR)
          (void)0;
#elif defined(AUTO_PLACES)
          { extern int sim_debug_goto(char c, int lot);   // (test builds: a job at the nearest diner, a ride there, work; a swim; a meal; a shop)
            static const struct { u16 at; s8 lot; char c; } stp[4] = { { 400, LOT_DINER, 'y' }, { AUTO_PLACES, LOT_POOL, '~' }, { AUTO_PLACES + 700, LOT_DINER, 'y' }, { AUTO_PLACES + 1300, LOT_SHOP, 'y' } };
            if (fr_ >= 120 && !(done_ & 1)) { done_ |= 1; jobs_open(); for (int k = 0; k < jobs_n; k++) if (jobs_car[k] == CAR_FOOD) { jobs_sel = k + 1; break; }
                const Place *p = &pop_place[jobs_pl[jobs_sel - 1]]; char nm[24]; bm_place_name(p->lot, bm_hash(p->bx, p->by, 3), nm); sim_take_job(CAR_FOOD, p->bx, p->by, nm);
                taxi_to_block(job_bx, job_by, -1, -1, job_place); }
            for (int k = 0; k < 4; k++) {
                int b0 = 2 << (k * 2), b1 = b0 << 1;
                if (fr_ >= stp[k].at && !(done_ & b0)) { done_ |= b0;      // there, or a taxi to the nearest one first
                    if (sim_debug_goto(stp[k].c, stp[k].lot)) done_ |= b1;
                    else { int bi = -1, bd = 1 << 30, pbx = world_wbx + sim_tile_x(s) / BM_BLK, pby = world_wby + sim_tile_y(s) / BM_BLK;
                           for (int i = 0; i < pop_nplace; i++) if (pop_place[i].lot == stp[k].lot) { int d = ABS(pop_place[i].bx - pbx) + ABS(pop_place[i].by - pby); if (d < bd) { bd = d; bi = i; } }
                           if (bi >= 0) taxi_to_block(pop_place[bi].bx, pop_place[bi].by, -1, -1, "TEST"); } }
                if (fr_ >= stp[k].at + 200 && !(done_ & b1)) { done_ |= b1; sim_debug_goto(stp[k].c, stp[k].lot); }
                if (fr_ >= stp[k].at && fr_ < stp[k].at + 30) { cam_pitch = 760; cam_dist = 1800; }
            } }
#elif defined(AUTO_LOTS)
          {   // (test builds, AUTO_CITY with AUTO_LOTS=n (the n-th block of each kind, 0 the nearest; AUTO_LOTS_K=k: just target k): a tour of lots for the shots, docs/lots_*.png. Every 300 frames the next target: a taxi to the n-th block of that kind
              // counting out from the capital, the Sim held on a tile of it, the camera set. 0 house inside, 1 house yard, 2 shop inside, 3 park, 4 street overview, 5 cottage, 6 two-storey,
              // 7 diner, 8 cafe, 9 town houses, 10 gym, 11 school, 12 clinic, 13 library. Same blocks in every build: the lot kinds come from the map, not from the generators.)
            static const struct { s8 lot; u8 in; s16 pitch, dist; } tg[] = { { LOT_HOUSE, 1, 700, 2300 }, { LOT_HOUSE, 0, 560, 2000 }, { LOT_SHOP, 1, 700, 2300 }, { LOT_PARK, 0, 650, 3300 }, { LOT_HOUSE, 0, 780, 4400 },
                { LOT_COTTAGE, 1, 640, 1200 }, { LOT_TWO, 1, 640, 1300 }, { LOT_DINER, 1, 640, 1500 }, { LOT_CAFE, 1, 640, 1500 }, { LOT_TOWN, 1, 640, 1300 }, { LOT_GYM, 1, 640, 1500 }, { LOT_SCHOOL, 1, 640, 1600 }, { LOT_CLINIC, 1, 640, 1500 }, { LOT_LIBRARY, 1, 640, 1600 } };
            static int k_ = -1, hx_, hz_;
            int k = fr_ / 300 - 1;
#ifdef AUTO_LOTS_K
            k = fr_ > 30 ? AUTO_LOTS_K : -1;                                                        // (AUTO_LOTS_K=k: only target k, held for good)
#endif
            if (k >= 0 && k < (int)(sizeof tg / sizeof tg[0]) && k != k_) {
                k_ = k; int want = AUTO_LOTS, n = 0, found = 0, bx = 0, by = 0; const Settle *cp = bm_set(bm_capital());
                for (int r = 0; r < 40 && !found; r++) for (int dy = -r; dy <= r && !found; dy++) for (int dx = -r; dx <= r && !found; dx++) {
                    if (ABS(dx) != r && ABS(dy) != r) continue; int x = cp->x + dx, y = cp->y + dy; if (x < 0 || y < 0 || x >= BM_N || y >= BM_N) continue;
                    BInfo bi; bm_block(x, y, &bi); if (bi.set == 255 || bi.lot != tg[k].lot) continue; if (n++ < want) continue; found = 1; bx = x; by = y; }
                if (found) {
                    taxi_to_block(bx, by, -1, -1, "TEST");
                    int tx = BM_LOT0 + 6, ty = BM_LOT0 + 6; int hi = world_home_find(ZONE_CITY, bx, by, 0);
                    if (tg[k].in && hi >= 0) { const Home *hm = world_home(ZONE_CITY, hi); tx = (hm->x0 + hm->x1) / 2 - (bx - world_wbx) * BM_BLK; ty = (hm->y0 + hm->y1) / 2 - (by - world_wby) * BM_BLK; }
                    else if (tg[k].in) { tx = BM_LOT0 + 6; ty = BM_LOT0 + 4; }
                    else if (tg[k].lot == LOT_HOUSE) { tx = BM_LOT0 + 6; ty = BM_LOT0 + 11; }
#ifdef AUTO_HOUSE_SWEEP
                    // Unlike the indoor room tour, inspect the FULL two-storey
                    // exterior from its front yard, with normal roofs visible.
                    if (k == 6) { tx = BM_LOT0 + 6; ty = BM_LOT0 + 11; }
#endif
                    hx_ = ((bx - world_wbx) * BM_BLK + tx) * TILE + TILE / 2; hz_ = -(((by - world_wby) * BM_BLK + ty) * TILE + TILE / 2);
                    cam_pitch = tg[k].pitch; cam_dist = tg[k].dist; cam_yaw = 2600;
#ifdef BORE_DC
                    cam_dist = cam_dist * 2;   // (the Dreamcast's lens is tighter)
#endif
#ifdef AUTO_LOTS_TOP
                    if (tg[k].in) { cam_pitch = 940; cam_dist = AUTO_LOTS_TOP; }   // (AUTO_LOTS_TOP=dist: indoors from nearly straight above, to judge a home's rooms: docs/rooms7_dc_*.png)
#endif
                }
            }
            if (k_ >= 0) { for (int i = 0; i < nsims; i++) { sims[i].x = hx_ + (i % 3) * 3; sims[i].z = hz_ - (i / 3) * 3; sims[i].path_n = 0; sims[i].lvl = 0; } cam_fx = hx_; cam_fz = hz_; }
#ifdef AUTO_HOUSE_SWEEP
            // Test-only orbit/dolly at the logic clock, not the frame count.
            // No change to ordinary builds or the saved camera options.
            if (k_ >= 0 && fr_ > 130) {
                // Previous test reached its 480-step cap before the first
                // DuckStation screenshot: all views showed one fixed angle.
                // Keep moving through the full capture window (with bounded
                // live camera distance via camera_apply's normal clamp).
                int sweep = MIN(fr_ - 130, 1900);
                cam_yaw = (2600 + sweep * 3) & 4095;
                cam_dist = 1000 + sweep * 2;
                cam_pitch = 540 + sweep / 35;
            }
#endif
          }
#elif defined(AUTO_WALKAT)
          {   // (test builds, AUTO_CITY with AUTO_WALKAT=1 and AUTO_AT_BX/BY=block, AUTO_AT_TX/TY=tile: a taxi there, then the same stroll east as the plain route, for frame-pacing runs on a chosen street)
            if (fr_ >= 60 && !(done_ & 1)) { done_ |= 1; taxi_to_block(AUTO_AT_BX, AUTO_AT_BY, AUTO_AT_TX, AUTO_AT_TY, "TEST"); }
            if (fr_ > 400 && s->action == ACT_NONE) s->x += 11 * steps;
#ifdef AB_CFG
            { extern volatile u8 ab_cfg[8]; if (fr_ > 100 && ab_cfg[4] == 1) { cam_pitch = 640; cam_dist = 1500; } }
#endif
            if (fr_ >= 400 && !(done_ & 2)) { done_ |= 2; extern int prof_on; prof_on = 1; }
          }
#elif defined(AUTO_AT_BX)
          {   // (test builds, AUTO_CITY with AUTO_AT_BX/BY=block, AUTO_AT_TX/TY=tile in it, AUTO_AT_PITCH/DIST: stand there and look, for the world version 7 shots docs/plan7_*)
            static int at_ = 0, hx_, hz_;
#ifdef AUTO_AT_TAB   // (-DAUTO_AT_TAB='"file.inc"' -DAUTO_AT_STEP=n: a list of places { bx, by, tx, ty, pitch, dist, yaw } in that file, one every n vblanks from vblank 90; the Dreamcast shots docs/plan7_dc_*)
            static const s16 at_tab[][9] = {   /* (bx, by, tx, ty, pitch, dist, yaw, then optional: the sims stand dx, dy tiles off the spot, off the street, so no car has to wait for them) */
#ifdef AUTO_AT_G8
#include "test/gen8_places.inc"   /* (-DAUTO_AT_G8=1: another list, the version 8 bend and dead-end shots) */
#else
#include "test/plan7_places.inc"   /* (found through the Dreamcast Makefile's -I.) */
#endif
            };
            static int at_k = -1, at_pitch, at_dist, at_yaw, at_ox, at_oy;
            static int at_v0 = -1; if (at_v0 < 0) at_v0 = (int)VSync(-1);   // (the places count from the first life frame, so a slower load does not skip the first ones)
            { int vb_ = (int)VSync(-1) - at_v0 + 90, k = (vb_ - 90) / AUTO_AT_STEP;
#ifdef AUTO_AT_ONE
                vb_ = fr_ + 90; k = AUTO_AT_ONE;   // (-DAUTO_AT_ONE=k: the one place k of the list, from game frame 0, held; the picture is the build, not the timing: docs/gen8_dc_*)
#endif
                 if (vb_ >= 90 && k != at_k && k < (int)(sizeof at_tab / sizeof at_tab[0])) { at_k = k; at_ = 1;
                taxi_to_block(at_tab[k][0], at_tab[k][1], at_tab[k][2], at_tab[k][3], "TEST");
                hx_ = ((at_tab[k][0] - world_wbx) * BM_BLK + at_tab[k][2]) * TILE + TILE / 2; hz_ = -(((at_tab[k][1] - world_wby) * BM_BLK + at_tab[k][3]) * TILE + TILE / 2);
                at_pitch = at_tab[k][4]; at_dist = at_tab[k][5]; at_yaw = at_tab[k][6]; at_ox = at_tab[k][7]; at_oy = at_tab[k][8]; } }
            if (at_k >= 0 && fr_ % 90 == 0) { char nb_[28]; sprintf(nb_, "SHOT %d AT %d,%d", at_k, at_tab[at_k][0], at_tab[at_k][1]); sim_note(nb_); }   // (the shot's number and block on screen, so a picture says what it is)
            if (at_k >= 0) { hx_ = ((at_tab[at_k][0] - world_wbx) * BM_BLK + at_tab[at_k][2]) * TILE + TILE / 2; hz_ = -(((at_tab[at_k][1] - world_wby) * BM_BLK + at_tab[at_k][3]) * TILE + TILE / 2); }   // (every frame: the window moves a moment after the taxi)
#define AUTO_AT_PITCH at_pitch
#define AUTO_AT_DIST at_dist
#define OFX_ (at_ox * TILE)
#define OFZ_ (at_oy * TILE)
#else
#define OFX_ 0
#define OFZ_ 0
            if (fr_ >= 60 && !at_) { at_ = 1; taxi_to_block(AUTO_AT_BX, AUTO_AT_BY, AUTO_AT_TX, AUTO_AT_TY, "TEST");
                hx_ = ((AUTO_AT_BX - world_wbx) * BM_BLK + AUTO_AT_TX) * TILE + TILE / 2; hz_ = -(((AUTO_AT_BY - world_wby) * BM_BLK + AUTO_AT_TY) * TILE + TILE / 2); }
#endif
            if (at_) { cam_pitch = AUTO_AT_PITCH; cam_dist = AUTO_AT_DIST; cam_yaw = 2600;
#ifdef AUTO_AT_TAB
                cam_yaw = at_yaw;
#endif
 for (int i = 0; i < nsims; i++) { sims[i].x = hx_ + (i % 3) * 3 + OFX_; sims[i].z = hz_ - (i / 3) * 3 - OFZ_; sims[i].path_n = 0; sims[i].lvl = 0; } cam_fx = hx_; cam_fz = hz_; }
          }
#elif defined(AUTO_TOWER)
          if (fr_ >= 120 && !(done_ & 1)) { done_ |= 1; const Settle *cp = bm_set(bm_capital()); taxi_to_block(cp->x + AUTO_TOWER, cp->y + 2, 8, 1, "TEST"); }
          if (fr_ > 120) { cam_pitch = 760; cam_dist = 3600; cam_yaw = 2048 + 300; }
          if (fr_ > 180 && fr_ < 800 && s->action == ACT_NONE) s->x += 3 * steps;
#endif
#if defined(AUTO_FLOAT)
          {   // (test builds: ULTRA, a walk round a square of blocks with a high camera turning: the storeys must stand on their buildings)
            static const u8 pre[] = { 4, 5, 3, 2, 3, 2, 3, 3, 2, 2, 1, 1 }; extern void float_opts(const u8 *p, int n); if (fr_ < 4) float_opts(pre, sizeof pre);
            if (fr_ >= 60 && !(done_ & 4)) { done_ |= 4; const Settle *cp = bm_set(bm_capital()); taxi_to_block(cp->x + 1, cp->y + 1, 6, 6, "TEST"); }
            if (fr_ > 120 && s->action == ACT_NONE) { int ph = ((fr_ - 120) / 700) & 3; int v = 9 * steps; if (ph == 0) s->x += v; else if (ph == 1) s->z -= v; else if (ph == 2) s->x -= v; else s->z += v; }
            cam_pitch = 470; cam_dist = 3200; cam_yaw = (fr_ * 3) & 4095;
          }
#elif !defined(AUTO_AT_BX) && !defined(AUTO_TOWER) && !defined(AUTO_PLACES) && !defined(AUTO_TOUR) && !defined(AUTO_PROP) && !defined(AUTO_LE) && !defined(AUTO_LOTS)
#ifdef CIT_STAND
          if (fr_ > 240 && fr_ < CIT_STAND && s->action == ACT_NONE) s->x += 11 * steps;   // (test builds: a stroll, then stand about on the street)
#else
          if (fr_ > 240 && s->action == ACT_NONE) s->x += 11 * steps;   // (stroll east along the street)
#endif
#ifndef AB_CFG
          if (fr_ > 2000) { cam_pitch = 700; cam_dist = 4200; cam_yaw = 2048 + 500; }   // (then look over the roofs)
#else
          if (fr_ > 100 && ab_cfg[4] == 1) { cam_pitch = 640; cam_dist = 1500; }   // (AB_CFG: the camera chosen holds the whole run; the plain route looks over the roofs from step 2000 whatever was asked)
#endif
#ifdef AB_PITCH
          if (fr_ > 100) { cam_pitch = AB_PITCH; cam_dist = AB_DIST; }   // (test builds: the camera the pictures are taken from, held)
#endif
#ifdef AUTO_LOW
          if (fr_ > 600) { cam_pitch = AUTO_LOW; cam_dist = 2200; cam_yaw = (cam_yaw + 3 * steps) & 4095; }   // (a low camera turning round: the horizon)
#endif
          if (fr_ >= 400 && !(done_ & 2)) { done_ |= 2; extern int prof_on; prof_on = 1; }
#endif
        }
#endif
        (void)dtx; (void)dty; life_stream(0);   // (the move may wait for a frame with time to spare: see the end of the frame)
    }
    story_tick(steps);
    feed_poll();
    if (!(frame & 7)) venue_watch();
    camera_input(steps);
    if (PRESSED(PAD_START)) { state = ST_PAUSE; menu_sel = 0; }
    if (travel_asked) { travel_asked = 0; travel_sel = home_city && home_is_here() ? 0 : world_zone + home_city; state = ST_TRAVEL; }
    if (sim_story_over) { sim_story_over = 0; state = ST_OVER; }   // the last of the family is gone
    if (home_move_asked) { home_move_asked = 0; home_go(); }          // a home just bought: they move in
    { static int pa_last = -1; int pi = prop_here();                  // on one of your properties: say so (once each time you come onto it)
      if (pi != pa_last && (pa_last = pi) >= 0) { char b[48], ad[24]; snprintf(b, sizeof b, "YOUR PROPERTY: %s", home_address(props[pi].bx, props[pi].by, ad)); sim_note(b); } }
    if (isl_craft_asked) { isl_craft_asked = 0; craft_sel = 0; craft_msg_t = 0; state = ST_CRAFT; }   // the campfire: make something
}

static void big_flash(void){
    // Milestones must not blank or flash the whole live world.
    static const char *const notices[]={"","Promoted!","Married!","A new baby!","Chapter complete!","Level up!","New prize!","You are the champion!"};
    int kind=sim_flash_req;sim_flash_req=0;
    if(kind>0&&kind<(int)(sizeof notices/sizeof notices[0]))sim_note(notices[kind]);
}
static void life_draw(void) {
#ifdef AUTO_DAY
    { static int once; if (++once == 30) { day_count = AUTO_DAY; clock_min = 12 * 60; } }
#endif
#ifdef AUTO_DOGMK
    { static int o3; if (++o3 == 40) sim_want_dog = DOG_MAKE; }
#endif
#ifdef AUTO_SPORT
    { static int o6; extern int sim_debug_goto(char c, int lot); o6++;
      if (o6 == 100) { for (int i = 0; i < bm_nset(); i++) { const Settle *st = bm_set(i); if (st->kind == ST_SPACEPORT) { sim_note(st->name); taxi_to_block(st->x, st->y, -1, -1, st->name); break; } } }
      if (o6 == 255) { char nb[32]; int c9 = 0, cd = 0, cp = 0; for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) { c9 += (u8)lifeMap[y][x] == 0xD9; cd += (u8)lifeMap[y][x] == 0xD8; cp += (u8)lifeMap[y][x] == 'd'; } sprintf(nb, "D9 %d D8 %d d %d Z%d", c9, cd, cp, world_zone); sim_note(nb); }
      if (o6 == 250 && AUTO_SPORT == 6) { fm_n[0] = 6; fm_n[1] = 8; fm_n[2] = 5; fm_n[3] = 7; fm_g[0] = 1; fm_g[1] = 2; fm_g[2] = 3; fm_g[3] = 9; fm_hens = 5; fm_cows = 2; }   // (the farm, planted)
      if (o6 > 380 && (o6 & 31) == 0 && AUTO_SPORT == 6) { int tx = sim_tile_x(&sims[player]), ty = sim_tile_y(&sims[player]); for (int k = 0; k < 4; k++) for (int q = 0; q < 2; q++) lifeMap[ty - 3 + q * 2][tx - 4 + k * 2] = (char)0xDB; lifeMap[ty + 2][tx - 2] = (char)0xDC; lifeMap[ty + 2][tx] = (char)0xDD; lifeMap[ty + 4][tx] = (char)0xDD; }   // (a little farm beside you)
      if (o6 == 260) { clock_min = AUTO_SPORT == 3 ? 22 * 60 : 10 * 60; clock_day = 1; if (AUTO_SPORT == 4) { col_lvl = 3; col_major = 0; col_g[0] = col_g[1] = col_g[2] = 95; cash = 90000; }
                       sim_note(sim_debug_goto(AUTO_SPORT == 2 ? 'd' : AUTO_SPORT == 3 ? (char)0xD4 : AUTO_SPORT == 5 ? (char)0xD8 : AUTO_SPORT == 6 ? (char)0xDB : AUTO_SPORT == 7 ? (char)0xE5 : (char)0xD9, AUTO_SPORT == 2 ? LOT_SCHOOL : AUTO_SPORT == 3 ? LOT_OBS : AUTO_SPORT == 6 ? LOT_FARM : AUTO_SPORT == 7 ? LOT_POOL : -1) ? "GOTO OK" : "GOTO FAIL"); } if (o6 > 260) { cam_pitch = 640; cam_dist = 1500; } }
#endif
#ifdef AUTO_SPACE
    { static int o5; if (++o5 == 40) { sim_want_space = 1; space_tech[0] = 2; space_tech[1] = 1; space_tech[2] = 2; } }
#endif
#ifdef AUTO_PKSCR
    { static int pk_c; if (++pk_c == 90) {   // (test builds: a pack screen picked by the pad, held by the script: up 1, down 2, left 4, right 8, L2 16, R2 32; see test/pkscr.sh)
        int c = (HELD(PAD_UP) ? 1 : 0) | (HELD(PAD_DOWN) ? 2 : 0) | (HELD(PAD_LEFT) ? 4 : 0) | (HELD(PAD_RIGHT) ? 8 : 0) | (HELD(PAD_L2) ? 16 : 0) | (HELD(PAD_R2) ? 32 : 0);
        extern void band_test_setup(int lv);
        cash += 90000; arc.tok = 40;
        if (c == 1) { if ((ovl = ovl_load("KINGDOM.OVL"))) { ovl->open(0); state = ST_REALM; return; } }
        else if (c >= 2 && c <= 15) sim_want_arcade = c - 1;
        else if (c == 16) sim_want_arcade = AG_PRIZES + 1;
        else if (c == 34) sim_want_arcade = 101;
        else if (c == 17) { gotchi_buy(player); sim_want_gotchi = 2; }
        else if (c == 18) sim_want_gotchi = 4;
        else if (c == 19) { band_test_setup(5); sim_want_super = 1; }
        else if (c == 20) { sim_crime(CR_ASSAULT, 60); sim_crime(CR_ASSAULT, 20); sim_crime(CR_RESIST, 10); rap_sheet = 3; sim_arrest(0); }
        else if (c == 21) sim_want_prison = 3;
        else if (c == 22) sim_want_party = 1;
        else if (c == 23) { sim_want_space = 1; space_tech[0] = 2; space_tech[1] = 1; space_tech[2] = 2; }
        else if (c == 24) sim_want_dog = DOG_MAKE;
        else if (c == 25) { dj_xp = 300; sim_want_dj = 1; }
        else if (c >= 26 && c <= 33) sim_want_resort = c == 26 ? 1 : c == 27 ? 2 : c == 28 ? 5 : c == 29 ? 6 : c == 30 ? 9 : c == 31 ? 10 : c == 32 ? 11 : 12;
    } }
#endif
#ifdef AUTO_PRISON
    { static int o4; if (++o4 == 40) { sim_crime(CR_ASSAULT, 60); sim_crime(CR_ASSAULT, 20); sim_crime(CR_ASSAULT, 20); sim_crime(CR_RESIST, 10); sim_crime(CR_RESIST, 10); rap_sheet = 4; sim_arrest(0); } }
#endif
#ifdef AUTO_PETBUS
    { static int once2; if (++once2 == 40) { Sim *pl = &sims[player]; int px = sim_tile_x(pl), py = sim_tile_y(pl), put = 0; pet_kind = AUTO_PETBUS; pet_col = 3; bus_pass = day_count + 4;
        for (int r = 2; r < 9 && !put; r++) for (int dy = -r; dy <= r && !put; dy++) for (int dx = -r; dx <= r && !put; dx++) { if (ABS(dx) != r && ABS(dy) != r) continue; int x = px + dx, y = py + dy;
            if (x > 0 && y > 0 && x < MW && y < MH && lifeMap[y][x] == '.') { lifeMap[y][x] = '+'; wallMap[y][x] = 0x80 | (AUTO_PETBUS & 3); clock_min = 12 * 60 + (20 - (12 * 60 + x * 7 + y * 13) % 20) % 20; put = 1; } }
        world_touched(); } }
#endif
    Sim *s = &sims[player];
    gfx_set_fog(0, 0);                                   // (the title's fog stays on the title)
    /* Look a little ahead of the board, not just at its rear wheels.
     * It reveals approaching ramp transitions and rails while riding;
     * the existing camera_apply smoother makes the lead rise/fall
     * naturally as speed changes, and restores the normal view on foot.
     * This is a camera-only target: player collision/world coordinates
     * and ground elevation remain based on the rider's actual position. */
    int follow_x = s->x, follow_z = s->z;
    if (on_board && cam_view != 2) {
        int lead = bore_skate_camera_lead(skate_speed());
        if (lead) {
            int dir = skate_dir();
            follow_x += (isin(dir) * lead) >> 12;
            follow_z -= (icos(dir) * lead) >> 12;
        }
    }
    camera_apply(follow_x, -200 - s->lvl * WALL_FULL - (on_board ? board_lift : 0) - (s->lvl ? 0 : world_gh(s->x, s->z)), follow_z);   // (up with a rider in the air)
    world_view_lvl = s->lvl; world_roof_show = 0;
    { extern int world_fp; world_fp = cam_view == 2; }
    if (cam_view == 2) {   // FIRST PERSON: the eye in the Bore's head, looking the way it faces (fp_pitch up or down)
        int fx = isin(s->yaw), fz = -icos(s->yaw), eh = H * VOX - 60;   // (the face is (sin, -cos): sim.c's yaw)
        if (s->bore.stage == AG_CHILD) eh = eh * 3 / 4; else if (s->bore.stage == AG_BABY) eh /= 2;
        cam.eye.vx = s->x - (fx * 40 >> 12); cam.eye.vz = s->z - (fz * 40 >> 12); cam.eye.vy = -eh - s->lvl * WALL_FULL - (s->lvl ? 0 : world_gh(s->x, s->z)) - (s->gait.amp > 2000 ? (ABS(isin(s->gait.phase * 2)) >> (HELD(PAD_SQUARE) ? 8 : 9)) : 0);   // (a step's bob, bigger running; on a hill the eye stands on the ground under you, as the body does: it was left at the flat's height, under the hillside)
        if (s->gait.amp > 2000) { int sw = (isin(s->gait.phase) * (HELD(PAD_SQUARE) ? 26 : 16)) >> 12; cam.eye.vx += (fz * sw) >> 12; cam.eye.vz -= (fx * sw) >> 12; }   // (and a sway side to side, one way per foot)
        int cp = icos(fp_pitch), sp = isin(fp_pitch);
        cam.at.vx = cam.eye.vx + ((fx * cp >> 12) * 600 >> 12); cam.at.vz = cam.eye.vz + ((fz * cp >> 12) * 600 >> 12); cam.at.vy = cam.eye.vy - (sp * 600 >> 12);
        gfx_camera_update();
        cam_fx = s->x; cam_fy = -200 - s->lvl * WALL_FULL - (s->lvl ? 0 : world_gh(s->x, s->z)); cam_fz = s->z;   // (the third-person camera picks up from here)
        cam_yaw = (2048 - s->yaw) & 4095;
        world_view_lvl = MIN(NUP, s->lvl + 1);                             // (the storey above: its floor is the ceiling)
    }
    if (world_zone == ZONE_CITY || world_zone == ZONE_HOME || world_zone == ZONE_TOWN) { int wx = sim_weather(); world_season_skin(sim_season(), sim_season() == 3 ? 2 : wx == 1 || wx == 2 ? 1 : 0); { extern int far_season, far_wet; far_season = sim_season(); far_wet = wx == 1 || wx == 2; } }
    // the day-night sky and light
    int t = clock_min;
#ifdef AB_CFG
    { extern volatile u8 ab_par[20]; if (ab_par[11]) t = ab_par[11] * 6; }   // (test builds: the sky and light at one fixed time of day, AB_PAR="7=n" = n * 6 minutes, for before / after shots)
#endif
    // (the light eases in and out: dawn 5:00 to 6:30, dusk 19:30 to 22:00, on a smooth curve, so no step in the sky or the shading and no sudden change of what the baked floor light is keyed on; the horizon warms in the middle of each)
    int day, warm = 0;
    { int x = t >= 1170 ? 256 - (t - 1170) * 256 / 150 : (t - 300) * 256 / 90; x = CLAMP(x, 0, 256); if (t > 390 && t < 1170) x = 256;
      int sm = (x * x * (768 - 2 * x)) >> 16; day = 20 + ((235 * sm) >> 8); warm = (sm * (256 - sm)) >> 8;   // (warm: 0 at full day and full night, 64 at the middle)
    }
    gfx_set_clear((20 * 8 * day) >> 8, (26 * 8 * day) >> 8, (31 * 8 * day) >> 8);
    gfx_set_ambient(54 + (day * 36 >> 8), 48 + (day * 60 >> 8));
    {   // the sky: deep blue up top down to a warm haze at the horizon, dimmed by the night
        int tr = (70 * day) >> 8, tg = (120 * day) >> 8, tb = (220 * day) >> 8;
        int br = (215 * day) >> 8, bg = (205 * day) >> 8, bb = (190 * day) >> 8;
        if (world_zone == ZONE_TOWN) { tr = (110 * day) >> 8; tg = (140 * day) >> 8; tb = (200 * day) >> 8; br = (240 * day) >> 8; bg = (190 * day) >> 8; bb = (120 * day) >> 8; }
        if (world_zone == ZONE_ISLAND) { tr = (40 * day) >> 8; tg = (140 * day) >> 8; tb = (230 * day) >> 8; br = (200 * day) >> 8; bg = (230 * day) >> 8; bb = (240 * day) >> 8; }
        if (world_zone == ZONE_CITY || world_zone == ZONE_HOME) {   // the season tints the sky
            static const u8 ST[4][6] = { { 130, 160, 235, 240, 215, 220 }, { 60, 130, 240, 250, 225, 170 }, { 120, 110, 170, 240, 160, 90 }, { 150, 160, 190, 225, 230, 245 } };
            const u8 *q = ST[sim_season()]; tr = (tr + ((q[0] * day) >> 8)) / 2; tg = (tg + ((q[1] * day) >> 8)) / 2; tb = (tb + ((q[2] * day) >> 8)) / 2; br = (br + ((q[3] * day) >> 8)) / 2; bg = (bg + ((q[4] * day) >> 8)) / 2; bb = (bb + ((q[5] * day) >> 8)) / 2; }
        { int wx = world_zone == ZONE_ISLAND ? 0 : sim_weather(); if (wx) { int k = wx == 3 ? 10 : 12;   // weather greys the sky and dims the day
              tr = (tr * (16 - k) + ((wx == 3 ? 170 : 90) * day >> 8) * k) / 16; tg = (tg * (16 - k) + ((wx == 3 ? 176 : 98) * day >> 8) * k) / 16; tb = (tb * (16 - k) + ((wx == 3 ? 190 : 112) * day >> 8) * k) / 16;
              br = (br * (16 - k) + ((wx == 3 ? 200 : 120) * day >> 8) * k) / 16; bg = (bg * (16 - k) + ((wx == 3 ? 205 : 126) * day >> 8) * k) / 16; bb = (bb * (16 - k) + ((wx == 3 ? 214 : 138) * day >> 8) * k) / 16; } }
        if (warm && !(world_zone != ZONE_ISLAND && sim_weather())) { int k = warm * 3;   // (the horizon goes gold and rose at dawn and dusk: up to about 3/4 at the middle; the top of the sky only a little)
            br += (((250 * day >> 8) - br) * k) >> 8; bg += (((140 * day >> 8) - bg) * k) >> 8; bb += (((90 * day >> 8) - bb) * k) >> 8;
            tr += (((150 * day >> 8) - tr) * warm) >> 8; tg += (((120 * day >> 8) - tg) * warm) >> 8; tb += (((170 * day >> 8) - tb) * warm) >> 8; }
        u32 top = (u32)tr | ((u32)tg << 8) | ((u32)tb << 16), hor = (u32)br | ((u32)bg << 8) | ((u32)bb << 16);
        { extern u32 world_horizon; extern int world_far_range; world_horizon = hor; world_far_range = (world_zone == ZONE_CITY && far_view) ? 60 : 34; }
        if(world_zone==ZONE_CITY)far_sky(top,hor);   // the sky meets the land at the real horizon
        else if (world_zone == ZONE_ISLAND) far_sky_sea(top, hor, (u32)((40 * day) >> 8) | ((u32)((112 * day) >> 8) << 8) | ((u32)((168 * day) >> 8) << 16));   // (the endless sea)
        else if (world_zone == ZONE_HOME) far_sky_sea(top, hor, (u32)((64 * day) >> 8) | ((u32)((120 * day) >> 8) << 8) | ((u32)((52 * day) >> 8) << 16));     // (the fields going on)
        else if (world_zone == ZONE_TOWN) far_sky_sea(top, hor, (u32)((196 * day) >> 8) | ((u32)((160 * day) >> 8) << 8) | ((u32)((108 * day) >> 8) << 16));  // (the desert going on)
        else gfx_sky(top, hor);
    }
    gfx_prim_count = 0;
    world_doors_reset(); for (int i = 0; i < nsims; i++) world_door_mark(sim_tile_x(&sims[i]), sim_tile_y(&sims[i])); citizens_door_marks();
    { int t0 = hb_now(); world_draw(sim_tile_x(s),sim_tile_y(s),frame,wall_view==1?2:(wall_view==0&&cam_view!=2)); t_world = hb_now() - t0;   // (WALL VIEW: AUTO cuts the walls between you and the camera, but not in first person; CUT AWAY always; FULL WALLS never)
      t0 = hb_now(); gfx_prim_count = 0; draw_sims(); if (pet_kind && pet_zone == world_zone) { if (pet_kind == 1) items_draw_dog(pet_x, pet_z, pet_yaw, -sims[player].lvl * WALL_FULL, &pet_dog, pet_ph); else items_draw_pet(pet_x, pet_z, pet_yaw, -sims[player].lvl * WALL_FULL, pet_kind, pet_col, pet_ph); } ghost_draw(cam_yaw, frame); t_sims = hb_now() - t0; }
    { int t0 = hb_now(); draw_bubbles(); draw_streetsigns(); t_bub = hb_now() - t0; }
    prims_last = gfx_prim_count;
    if (state != ST_OVER) { int t0 = hb_now(); hud_life(); t_hud = hb_now() - t0; }
}

// a menu's backdrop (life_draw + ui_dim): drawn in full for two frames (one in each half of the double buffer), then kept: the next frames only repaint the
// panels over it (no clear, no world: 60 frames a second, not the city's 20). live: the world just changed (a picture option): draw it afresh
static int bg_n, bg_state = -1;
static void menu_bg(int live) {
#ifdef BORE_DC
    live = 1;   // (the Dreamcast's picture is built afresh every frame, and at 50 fps: nothing is kept)
#endif
    if (live || bg_n < 2) { life_draw(); ui_dim(); bg_n = live ? 0 : bg_n + 1; }
    else { gfx_keep = 1; ui_still = 1; }
}

// ---- travel between the zones ----
static void travel_go(int z) {
    sim_park_for_travel();
    { char b[40]; sprintf(b, "TRAVELLING TO %s", world_zone_name(z)); loading(b, 50); }
    world_switch(z);
    int px, py;
    if (z == ZONE_CITY) { world_arrival(bm_capital(), &px, &py); far_reset(); }
    else { world_find('P', &px, &py); if (px < 0) { px = 20; py = 20; } }
    put_household(px,py);
    citizens_enter(z);
    char b[40]; sprintf(b, "WELCOME TO %s", world_zone_name(z)); sim_note(b);
    if (z == ZONE_ISLAND) { sim_note("FIND FOOD: BERRIES, FISH"); sim_note(BORE_GATHER_NOTE); sim_note("8 SECRETS ARE HIDDEN HERE"); }
    audio_voice(VOICE_YAHOO);
}
static void travel_update(void) {   // (with a home in SAN BOREAS, the first row is HOME: travel_sel 0; the zones after it)
    int nr = ZONE_N + home_city;
    if (NAVP(PAD_UP)) travel_sel = (travel_sel + nr - 1) % nr;
    if (NAVP(PAD_DOWN)) travel_sel = (travel_sel + 1) % nr;
    if (travel_sel >= nr) travel_sel = 0;
    if (PRESSED(PAD_CIRCLE) || PRESSED(PAD_START)) { state = BACK_TO(); return; }
    if (PRESSED(PAD_CROSS)) {
        if (home_city && travel_sel == 0) { state = ST_LIFE; if (!home_is_here()) home_go(); return; }
        int z = travel_sel - home_city;
        if (!zone_unlocked(z)) { audio_voice(VOICE_NAH); return; }
        if (z != world_zone) {
            int fare=world_trip_fare(z==ZONE_ISLAND,z==ZONE_TOWN);
            if(fare&&crime_total()&&crime_evid>=80){sim_note("TRAVEL RESTRICTED: ACTIVE CASE");audio_voice(VOICE_NAH);return;}
            if(cash<fare){sim_note("NOT ENOUGH CASH FOR THE TICKET");audio_voice(VOICE_NAH);return;}
            cash-=fare;travel_go(z);story_visit[z]|=1; for (int i = 0; i < nsims; i++) { if (z < 3) wants_event(&sims[i], z == 1 ? W_ISLAND : W_TOWN, 0); wants_reroll(&sims[i]); } }
        state = ST_LIFE;
    }
}
static void travel_draw(void) {   // where to: the four places, each on a row with its picture, the locked ones greyed with what opens them
    static const char *const blurb[ZONE_N] = { "HOUSE, FACTORY, RAIL PARK", "SURVIVE, BUILD, FIND 8 SECRETS", "DINER, TRAILER AND THE LAB", "" };
    static const char *const lockTxt[ZONE_N] = { "", "EARN YOUR FIRST PAYCHECK", "GET PROMOTED TWICE", "" };
    static const s8 zic[ZONE_N] = { IC_HOUSE, IC_TREE, IC_SUN, IC_PIN };
    char b[48];
    menu_bg(0);
    int top = ui_window(36, home_city ? 8 : 24, 248, home_city ? 224 : 192, "WHERE TO?", IC_CAR);
    if (home_city) {   // home: the family's own, in SAN BOREAS
        int y = top + 2, sel = travel_sel == 0, here = home_is_here(); char ad[24];
        if (sel) { ui_round(42, y, 236, 31, 6, UI_RGB(226, 242, 254), UI_HILITE, 0); gfx_rect(42, y + 4, 2, 23, 38, 146, 222, 0); }
        ui_icon_disc(61, y + 15, 22, IC_HOUSE, sel ? UI_GREEN : UI_RGB(90, 170, 110), UI_WHITE);
        ui_text(78, y + 6, 1, "HOME", sel ? UI_BLUE2 : UI_INK);
        ui_text(78, y + 18, 1, here ? "YOU ARE HERE" : home_address(home_bx, home_by, ad), here ? UI_GOODT : UI_SOFT);
        top += 34;
    }
    for (int i = 0; i < ZONE_N; i++) {
        int y = top + 2 + i * 34, sel = i + home_city == travel_sel, here = i == world_zone && !(home_city && i == ZONE_CITY && home_is_here()), open_ = zone_unlocked(i);
        if (sel) { ui_round(42, y, 236, 31, 6, UI_RGB(226, 242, 254), UI_HILITE, 0); gfx_rect(42, y + 4, 2, 23, 38, 146, 222, 0); }
        ui_icon_disc(61, y + 15, 22, open_ ? zic[i] : IC_LOCK, !open_ ? UI_RGB(176, 184, 196) : sel ? UI_BLUE : UI_RGB(110, 146, 190), UI_WHITE);
        ui_text(78, y + 6, 1, world_zone_name(i), !open_ ? UI_SOFT : sel ? UI_BLUE2 : UI_INK);
        const char *t = !open_ ? lockTxt[i] : blurb[i];
        if (i == ZONE_CITY) { int nf = 0; while (nf < pop_famcap && pop_fam[nf].n) nf++; sprintf(b, "%d TOWNS, %d HOUSEHOLDS", bm_nset(), nf); t = b; }
        if(open_&&!here&&(i==ZONE_ISLAND||i==ZONE_TOWN)){snprintf(b,sizeof b,"$%d TICKET: %s",world_trip_fare(i==ZONE_ISLAND,i==ZONE_TOWN),i==ZONE_ISLAND?"CASTAWAY":"DESERT TOWN");t=b;}
        if (here) t = "YOU ARE HERE";
        ui_text(78, y + 18, 1, t, here ? UI_GOODT : open_ ? UI_SOFT : UI_BADT);
    }
    ui_hints(160, top + 143, "X GO|O BACK", 1);
}

// ---- the pause menu ----
// ---- SAN BOREAS: the map (and a taxi anywhere on it) ----
// The map is a 128x128 picture of the whole state (8x8 blocks a pixel), made from the generator when it is opened and put
// in the VRAM the people's sprites use (they are rendered again after).
static int map_sel;
int taxi_fare(void) {
    return tr_scale(sims[player].tr, E_FARE, 20);
}
static int taxi_pay(void) {
    int fare = taxi_fare();
    if (cash < fare) {
        char note[32];
        snprintf(note, sizeof note, "A TAXI RIDE COSTS $%d", fare);
        sim_note(note);
        audio_voice(VOICE_NAH);
        return 0;
    }
    cash -= fare;
    return 1;
}
static void put_household(int px, int py) {     // arrival around an actual clear tile
    sim_park_for_travel();
    world_lvl=0;
    int w=world_zone==ZONE_CITY?4*BM_BLK:MW,h=world_zone==ZONE_CITY?4*BM_BLK:MH,n=0;
    uint16_t used[MAX_SIMS];
    for(int i=0;i<nsims;i++){
        Sim *sm=&sims[i];sim_player_cancel_sim(sm);
        int x=px+i%3,y=py+i/3;
        int id=bore_arrival_cell(x,y,w,h,used,n,world_walkable);
        if(id<0&&n)id=used[0]; // cramped edited property: share a safe cell, never a wall
        if(id>=0){x=id%w;y=id/w;used[n++]=(uint16_t)id;}
        sm->x=x*TILE+TILE/2;sm->z=-(y*TILE+TILE/2);
        sm->path_n=0;sm->lvl=0;
    }
    cam_fx=sims[player].x;cam_fz=sims[player].z;
}
static void taxi_to_block(int bx, int by, int tx, int ty, const char *where) {   // tx, ty: the tile to stand on in that block (-1: its street)
    sim_park_for_travel();
    loading("TAKING A TAXI", 60);
    if (world_zone != ZONE_CITY) world_switch(ZONE_CITY);
    world_open_at(bx, by);
    loading("TAKING A TAXI", 85); far_reset();                  // the land round you, out to the horizon
    int face=tx<0&&ty<0&&bm_gen>=9?bm_lot_face(bx,by):LF_NORTH;
    int drop=face==LF_SOUTH?BM_BLK-1:face==LF_NORTH?BM_LOT0:9;
    int px = (bx - world_wbx) * BM_BLK + (tx >= 0 ? tx : 9), py = (by - world_wby) * BM_BLK + (ty >= 0 ? ty : bm_gen>=9?drop:BM_LOT0-1);   // (the kerb beside the lot: not the lane, where the traffic has to stop for you)
    put_household(px, py);
    citizens_enter(ZONE_CITY);
    char b[48]; snprintf(b, sizeof b, "WELCOME TO %s", where); sim_note(b);
    audio_voice(VOICE_YAHOO);
}
static void home_go(void) {
    char ad[24]; home_address(home_bx, home_by, ad);
    int tx, ty;
    if (!world_own_door(&tx, &ty)) { taxi_to_block(home_bx, home_by, -1, -1, ad); if (!world_own_door(&tx, &ty)) return; }
    put_household(tx, ty);
    char b[40]; snprintf(b, sizeof b, "HOME: %s", ad); sim_note(b); sim_note("WELCOME HOME!");
    for (int i = 0; i < nsims; i++) sim_moodlet(&sims[i], 15);   // (FUN TIME: a new home)
    audio_voice(VOICE_YAHOO);
}
static u8 mi_n, mi_x[4], mi_y[4], mb_x, mb_y;   // the island map: the secrets found that stay put (the idol, the wreck, the journal); the boat home
static void map_island_open(void) {   // CASTAWAY ISLAND from above, a pixel a tile: the sea (paler by the shore), sand, meadow, jungle, rock, the huts
    u16 *px = atlas_scratch();
    for (int i = 0; i < 128 * 128; i++) px[i] = RGB(6, 14, 24) | 0x8000;
    mi_n = 0; mb_x = MW / 2; mb_y = MH - 4;
    for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) {
        u8 f = floorMap[y][x]; char c = lifeMap[y][x]; u16 col;
        if (f == FL_WATER) {
            int shore = 0; for (int k = 0; k < 4; k++) { int a = x + (k == 0) - (k == 1), b = y + (k == 2) - (k == 3); if (a >= 0 && b >= 0 && a < MW && b < MH && floorMap[b][a] != FL_WATER) shore = 1; }
            col = shore ? RGB(11, 21, 28) : RGB(6, 14, 24);
        }
        else if (c == 'W' || c == 'w' || c == 'E' || c == 'e' || c == 'f' || c == 'D') col = RGB(27, 25, 22);
        else if (c == 'g' || c == '3' || c == '6' || c == (char)CH_BUSH) col = RGB(4, 12, 4);
        else if (c == '*') col = RGB(13, 13, 12);
        else if (f == FL_SAND) col = RGB(30, 27, 18);
        else if (f == FL_GRASS) col = RGB(11, 21, 7);
        else if (f == FL_ROCK) col = RGB(19, 18, 16);
        else if (f == FL_PAVING) col = RGB(21, 15, 9);
        else col = RGB(24, 19, 13);   // (a floor indoors)
        px[y * 128 + x] = col | 0x8000;
        if (c == '@') { mb_x = (u8)x; mb_y = (u8)y; }
        if (mi_n < 4 && ((c == (char)CH_IDOL && (isl_secrets >> SEC_IDOL & 1)) || (c == (char)CH_WRECK && (isl_secrets >> SEC_WRECK & 1)) || (c == (char)CH_JOURNAL && (isl_secrets >> SEC_JOURNAL & 1)))) { mi_x[mi_n] = (u8)x; mi_y[mi_n] = (u8)y; mi_n++; }
    }
    atlas_vram_load(0, 256, 128, 128, px);
    crowd_flush();
    map_t = 0;
}
static void map_island_draw(void) {   // the island on a card: you, the camp, the boat home, the secrets found; the list: what is found, and a hint to the rest
    gfx_set_clear(188, 204, 222);
    gfx_camera_update();
    ui_backdrop();
    char b[32];
    int top = ui_window(4, 4, 312, 232, world_zone_name(ZONE_ISLAND), IC_PIN);
    sprintf(b, "SECRETS %d OF %d", isl_secret_count(), SEC_N);
    ui_badge(306 - ui_tw(1, b) - 10, 8, b, UI_WHITE, UI_BLUE2);
    const int MX = 9, MY = top, MS = 178;
    ui_round(MX - 2, MY - 2, MS + 4, MS + 4, 4, UI_LINE, UI_LINE, 0);
    gfx_sprite_c(MX, MY, MS, MS, getTPage(2, 0, 0, 256), 0, 0, MW, MH, 128, 128, 128);
    #define MAPX(t) (MX + (t) * MS / MW + 1)
    #define MAPY(t) (MY + (t) * MS / MH + 1)
    for (int k = 0; k < mi_n; k++) ui_icon_disc(MAPX(mi_x[k]), MAPY(mi_y[k]), 11, IC_STAR, UI_AMBER, UI_WHITE);
    ui_icon_disc(MAPX(mb_x), MAPY(mb_y), 13, IC_CAR, UI_BLUE2, UI_WHITE);
    ui_icon_disc(MAPX(isl_fire_x), MAPY(isl_fire_y), 13, IC_HOUSE, UI_RGB(236, 120, 40), UI_WHITE);
    { int x = MAPX(sim_tile_x(&sims[player])), y = MAPY(sim_tile_y(&sims[player])); ui_disc(x, y, (map_t >> 3) & 1 ? 11 : 9, UI_WHITE); ui_disc(x, y, 7, UI_GREEN); }
    #undef MAPX
    #undef MAPY
    static const char *const found[SEC_N] = { "THE BOTTLE", "BURIED TREASURE", "THE TIKI IDOL", "THE SHIPWRECK", "SIX SEASHELLS", "HERMIT'S JOURNAL", "THE ISLET", "THE GOLDEN IDOL" };
    static const char *const hint[SEC_N] = { "A FAR-OFF BEACH", "BY A BIG ROCK", "DEEP IN THE JUNGLE", "A FAR SHORE", 0, "AN OLD CAMP", "OUT AT SEA", "ON THE ISLET" };
    ui_section(192, top, 118, "THE SECRETS");
    for (int i = 0; i < SEC_N; i++) {
        int y = top + 14 + i * 14, d = (isl_secrets >> i) & 1;
        if (d) ui_icon_disc(198, y + 4, 11, IC_TICK, UI_GREEN, UI_WHITE);
        else { ui_disc(198, y + 4, 11, UI_RGB(186, 196, 210)); ui_disc(198, y + 4, 7, UI_WHITE); }
        const char *t = d ? found[i] : hint[i];
        if (!d && i == SEC_SHELLS) { sprintf(b, "SEASHELLS %d OF %d", isl_shells, ISL_SHELLS); t = b; }
        if (!d && i == SEC_TREASURE && !(isl_secrets & (1 << SEC_BOTTLE))) t = "ASK THE BOTTLE";   // (the bottle's note says where)
        ui_text(206, y, 1, t, d ? UI_GOODT : UI_SOFT);
    }
    int ly = top + 20 + SEC_N * 14;
    gfx_rect(192, ly - 5, 118, 1, 214, 222, 232, 0);
    ui_disc(198, ly + 4, 11, UI_WHITE); ui_disc(198, ly + 4, 7, UI_GREEN); ui_text(206, ly, 1, "YOU", UI_INK);
    ui_icon_disc(198, ly + 18, 11, IC_HOUSE, UI_RGB(236, 120, 40), UI_WHITE); ui_text(206, ly + 14, 1, "THE CAMP", UI_INK);
    ui_icon_disc(198, ly + 32, 11, IC_CAR, UI_BLUE2, UI_WHITE); ui_text(206, ly + 28, 1, "THE BOAT HOME", UI_INK);
    gfx_rect(10, 211, 300, 1, 200, 210, 222, 0);
    ui_text(12, 218, 1, "THE CAMPFIRE: COOK, EAT, CRAFT", UI_SOFT);
    ui_hints(310, 215, "O BACK", 2);
}
static int bus_pass_ok(void) { return day_count < bus_pass; }
static void bus_trip(const Settle *st, int *fare, int *mins) {   // the ride to a town: by distance. The wait for the bus (one every 20 minutes) is on top
    int pbx = world_wbx + sim_tile_x(&sims[player]) / BM_BLK, pby = world_wby + sim_tile_y(&sims[player]) / BM_BLK, d = ABS(st->x - pbx) + ABS(st->y - pby);
    *fare = bus_pass_ok() ? 0 : tr_scale(sims[player].tr, E_FARE, MIN(15, 3 + d / 40)); *mins = 15 + MIN(150, d / 3) + ((clock_min % 20) < 4 ? 0 : 20 - clock_min % 20);
}
static void map_open(void) {
    if (world_zone == ZONE_ISLAND) { map_island_open(); return; }
    u16 *px = atlas_scratch();
    static const u16 tcol[6] = { RGB(4, 9, 19), RGB(25, 23, 15), RGB(10, 18, 7), RGB(5, 12, 5), RGB(24, 20, 12), RGB(15, 15, 15) };
    for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) px[y * 128 + x] = tcol[bm_terrain(x * 8 + 4, y * 8 + 4)] | 0x8000;
    for (int i = 0; i < bm_nseg(); i++) {         // the highways
        int c, a, b, v; bm_seg(i, &c, &a, &b, &v);
        for (int k = a; k <= b; k += 4) { int x = v ? c / 8 : k / 8, y = v ? k / 8 : c / 8; px[y * 128 + x] = RGB(9, 9, 10) | 0x8000; }
    }
    for (int i = 0; i < bm_nset(); i++) {          // the towns
        const Settle *st = bm_set(i); int r = MAX(1, st->r / 8);
        u16 col = st->kind == ST_CITY ? RGB(30, 22, 12) : st->kind == ST_TOWN ? RGB(28, 25, 16) : RGB(24, 22, 18);
        for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) if (x * x + y * y <= r * r + 1) {
            int X = st->x / 8 + x, Y = st->y / 8 + y; if (X >= 0 && Y >= 0 && X < 128 && Y < 128) px[Y * 128 + X] = col | 0x8000; }
    }
    atlas_vram_load(0, 256, 128, 128, px);
    crowd_flush();
    map_sel = 0; map_t = 0;
    if (world_zone == ZONE_CITY && world_wbx >= 0) {   // start on the nearest town
        int pbx = world_wbx + sim_tile_x(&sims[player]) / BM_BLK, pby = world_wby + sim_tile_y(&sims[player]) / BM_BLK, bd = 1 << 30;
        for (int i = 0; i < bm_nset(); i++) { const Settle *st = bm_set(i); int d = (st->x - pbx) * (st->x - pbx) + (st->y - pby) * (st->y - pby); if (d < bd) { bd = d; map_sel = i; } }
    }
}
static char map_nm[18];
static void map_renamed(void) { bm_rename(map_sel, map_nm); char b[40]; snprintf(b, sizeof b, "NOW CALLED %s", map_nm); sim_note(b); }
static void map_update(void) {
    if (map_t < 0) map_open();
    map_t++;
    if (world_zone == ZONE_ISLAND) { if (PRESSED(PAD_CIRCLE) || PRESSED(PAD_START) || PRESSED(PAD_CROSS)) state = PRESSED(PAD_CIRCLE) ? sub_back : ST_LIFE; return; }   // (no taxis out here)
    int n = bm_nset();
    if (NAVP(PAD_UP)) map_sel = (map_sel + n - 1) % n;
    if (NAVP(PAD_DOWN)) map_sel = (map_sel + 1) % n;
    if (PRESSED(PAD_CIRCLE) || PRESSED(PAD_START)) { map_bus = 0; state = BACK_TO(); return; }
    if (PRESSED(PAD_TRIANGLE)) { strcpy(map_nm, bm_set(map_sel)->name); name_open(map_nm, 17, "RENAME THIS TOWN", map_renamed); return; }
    if (PRESSED(PAD_CROSS) && map_bus) {   // the bus: cheaper, slower; a pass rides free
        int fa, mi; const Settle *bs = bm_set(map_sel); bus_trip(bs, &fa, &mi);
        if (cash < fa) { char nb[40]; sprintf(nb, "THE FARE IS $%d", fa); sim_note(nb); audio_voice(VOICE_NAH); return; }
        cash -= fa; clock_min += mi; map_bus = 0;
        { char nb[48]; if (fa) sprintf(nb, "BUS TO %s: $%d, %d MIN", bs->name, fa, mi); else sprintf(nb, "BUS TO %s: PASS, %d MIN", bs->name, mi); sim_note(nb); }
        taxi_to_block(bs->x, bs->y, -1, -1, bs->name); state = ST_LIFE; return;
    }
    if (PRESSED(PAD_CROSS)) {
        if (!taxi_pay()) return;
        const Settle *st = bm_set(map_sel);
        taxi_to_block(st->x, st->y, -1, -1, st->name);
        state = ST_LIFE;
    }
}
#ifdef NATIVE_TAXI_SMOKE
/* Prepare a map and six wallets. The emulator's normal pad input still
 * picks a destination and buys each taxi through map_update(). */
static const s8 native_taxi_cases[][2] = { {0,20}, {0,19}, {-2,18}, {3,20}, {3,23}, {-20,0} };
enum { NATIVE_TAXI_CASES = sizeof native_taxi_cases / sizeof native_taxi_cases[0] };
volatile int native_taxi_results[NATIVE_TAXI_CASES][4], native_taxi_done;
static int native_taxi_ready;
static void native_taxi_prepare(void) {
    int k = native_taxi_done;
    if (native_taxi_ready || k >= NATIVE_TAXI_CASES || frame < 120 ||
        (!k && (state != ST_LIFE || world_zone != ZONE_CITY))) return;
    TrState *tr = &tr_pool[TR_NPOOL - 1];
    sims[player].tr = tr;
    tr_clear(tr);
    tr_fx_add(tr, E_FARE, native_taxi_cases[k][0]);
    cash = native_taxi_cases[k][1];
    map_t = -1; map_bus = 0; state = ST_MAP;
    native_taxi_ready = 1;
}
static void native_taxi_map_update(void) {
    if (!native_taxi_ready || map_t < 0 || !PRESSED(PAD_CROSS)) { map_update(); return; }
    const Settle *target = bm_set(map_sel);
    const Sim *s = &sims[player];
    int start_x = world_wbx * BM_BLK + sim_tile_x(s), start_y = world_wby * BM_BLK + sim_tile_y(s);
    map_update();
    int x = world_wbx * BM_BLK + sim_tile_x(s), y = world_wby * BM_BLK + sim_tile_y(s);
    volatile int *result = native_taxi_results[native_taxi_done];
    result[0] = state == ST_LIFE;
    result[1] = cash;
    result[2] = x != start_x || y != start_y;
    result[3] = ABS(x / BM_BLK - target->x) <= 1 && ABS(y / BM_BLK - target->y) <= 1;
    native_taxi_done++;
    native_taxi_ready = 0;
}
#endif
static void map_draw(void) {   // the state on a card: the map on the left (the towns as dots, the picked one named), the list on the right
    if (world_zone == ZONE_ISLAND) { map_island_draw(); return; }
    gfx_set_clear(188, 204, 222);
    gfx_camera_update();
    ui_backdrop();
    char b[48];
    int top = ui_window(4, 4, 312, 232, bm_state_name(), IC_PIN);
    if (map_bus) { char bb[40]; int fa, mi; bus_trip(bm_set(map_sel), &fa, &mi);
        if (fa) sprintf(bb, "BUS $%d, %d MIN", fa, mi); else sprintf(bb, "PASS, %d MIN", mi);
        ui_badge(306 - ui_tw(1, bb) - 10, 8, bb, UI_GREEN, UI_WHITE);
        if (bus_pass_ok()) { sprintf(bb, "PASS: %d DAYS LEFT", bus_pass - day_count); ui_badge(10, 8, bb, UI_AMBER, UI_WHITE); } }
    else { snprintf(b, sizeof b, "TAXI $%d", taxi_fare()); ui_badge(306 - ui_tw(1, b) - 10, 8, b, UI_WHITE, UI_BLUE2); }
    const int MX = 9, MY = top, MS = 178;
    ui_round(MX - 2, MY - 2, MS + 4, MS + 4, 4, UI_LINE, UI_LINE, 0);
    gfx_sprite_c(MX, MY, MS, MS, getTPage(2, 0, 0, 256), 0, 0, 128, 128, 128, 128, 128);   // the picture (on the card: drawn with the 2D, not the scene)
    int n = bm_nset();
    for (int i = 0; i < n; i++) {                  // every town a dot: a city big, a village small
        const Settle *st = bm_set(i); if (i == map_sel) continue;
        int x = MX + st->x * MS / BM_N, y = MY + st->y * MS / BM_N, d = st->kind == ST_CITY ? 7 : st->kind == ST_TOWN ? 5 : 3;
        ui_disc(x, y, d + 2, UI_RGB(40, 46, 60)); ui_disc(x, y, d, UI_WHITE);
    }
    for (int i = 0; i <= nprops; i++) {   // each property a house on an orange disc; home last (on top), a bigger house on a green disc
        int h = i == nprops, bx = h ? home_bx : props[i].bx, by = h ? home_by : props[i].by; if (h && !home_city) continue;
        int x = MX + bx * MS / BM_N, y = MY + by * MS / BM_N;
        ui_disc(x, y, h ? 15 : 17, h ? UI_WHITE : UI_RGB(40, 46, 60)); ui_icon_disc(x, y, h ? 13 : 15, IC_HOUSE, h ? UI_GREEN : UI_AMBER, UI_WHITE);
        if (i == 0 && !h) ui_badge_i(MX + 3, MY + MS - 15, IC_HOUSE, "YOURS", UI_AMBER, UI_WHITE);   // (the key, when there are any)
    }
    if (world_zone == ZONE_CITY && world_wbx >= 0) {   // you are here
        int wx = world_wbx * BM_BLK + sim_tile_x(&sims[player]), wy = world_wby * BM_BLK + sim_tile_y(&sims[player]);
        int x = MX + wx * MS / (BM_N * BM_BLK), y = MY + wy * MS / (BM_N * BM_BLK);
        ui_disc(x, y, (map_t >> 3) & 1 ? 11 : 9, UI_WHITE); ui_disc(x, y, 7, UI_GREEN);
        char nn[24]; const char *nb = bm_nb_name(world_wbx + sim_tile_x(&sims[player]) / BM_BLK, world_wby + sim_tile_y(&sims[player]) / BM_BLK, nn);
        if (nb) {   // (world version 7: the neighbourhood you are in, on a green pill by the dot)
            int w = ui_tw(1, nb) + 10, lx = x + 11, ly = CLAMP(y + 10, MY + 1, MY + MS - 13);
            if (lx + w > MX + MS - 1) lx = MAX(x - 11 - w, MX + 1);
            ui_shadow(lx, ly, w, 12, 4); ui_round(lx, ly, w, 12, 4, UI_RGB(76, 190, 104), UI_GREEN, 0); ui_text(lx + 5, ly + 2, 1, nb, UI_WHITE);
        }
    }
    {   // the picked town: a ring, and its name on a blue pill
        const Settle *st = bm_set(map_sel); int x = MX + st->x * MS / BM_N, y = MY + st->y * MS / BM_N;
        ui_disc(x, y, (map_t >> 3) & 1 ? 13 : 11, UI_BLUE); ui_disc(x, y, 6, UI_WHITE);
        int w = ui_tw(1, st->name) + 10, lx = x + 9, ly = CLAMP(y - 6, MY + 1, MY + MS - 13);
        if (lx + w > MX + MS - 1) lx = MAX(x - 9 - w, MX + 1);
        ui_shadow(lx, ly, w, 12, 4); ui_round(lx, ly, w, 12, 4, UI_RGB(70, 176, 238), UI_BLUE2, 0); ui_text(lx + 5, ly + 2, 1, st->name, UI_WHITE);
    }
    int rows = 15, first = CLAMP(map_sel - 7, 0, MAX(0, n - rows));
    for (int k = 0; k < rows && first + k < n; k++) {   // the list
        int i = first + k, y = top + 1 + k * 12, on = i == map_sel; const Settle *st = bm_set(i);
        if (on) { ui_round(192, y - 2, 118, 12, 4, UI_RGB(226, 242, 254), UI_HILITE, 0); gfx_rect(192, y, 2, 8, 38, 146, 222, 0); }
        ui_disc(199, y + 3, st->kind == ST_CITY ? 7 : st->kind == ST_TOWN ? 5 : 4, on ? UI_BLUE : st->kind == ST_CITY ? UI_BLUE2 : UI_RGB(150, 164, 184));
        ui_text(206, y, 1, st->name, on ? UI_BLUE2 : UI_INK);
    }
    const Settle *st = bm_set(map_sel);
    static const char *const kn[3] = { "CITY", "TOWN", "VILLAGE" };
    sprintf(b, "%s, %d BLOCKS ACROSS", kn[st->kind % 3], st->r * 2 + 1);
    gfx_rect(10, 211, 300, 1, 200, 210, 222, 0);
    ui_text(12, 218, 1, b, UI_SOFT);
    ui_hints(310, 215, map_bus ? "X RIDE THE BUS|TRI RENAME|O BACK" : "X TAXI|TRI RENAME|O BACK", 2);
}

// ---- SAN BOREAS: the people (every household, who they are, where they are right now) ----
enum { DIR_ROWS = 13 };
static int dir_sel, dir_fam = -1, dir_msel, dir_t, dir_n, dir_counts[5];
#ifdef NATIVE_PEOPLE_SMOKE
static int native_people_rows;   // actual rows emitted by the native renderer this frame
#endif
static void dir_open(void) {
    // The directory is modal: population and clock stay still until it closes.
    // Snapshot the bounded household prefix and all five location totals once.
    dir_n = 0; while (dir_n < pop_famcap && pop_fam[dir_n].n) dir_n++;
    dir_sel = dir_n ? CLAMP(dir_sel, 0, dir_n - 1) : 0;
    dir_fam = -1; dir_msel = 0; dir_t = 0;
    pop_counts_where(dir_counts);
}
static void dir_update(void) {
    dir_t++;
    if (PRESSED(PAD_START)) { state = ST_LIFE; dir_fam = -1; return; }
    if (dir_fam >= dir_n) dir_fam = -1;
    if (PRESSED(PAD_CIRCLE)) {
        if (dir_fam >= 0) dir_fam = -1; else state = sub_back;
        return;
    }
    int nf = dir_n;
    if (!nf) return;
    dir_sel = CLAMP(dir_sel, 0, nf - 1);
    if (dir_fam < 0) {
        if (NAVP(PAD_UP)) dir_sel = (dir_sel + nf - 1) % nf;
        if (NAVP(PAD_DOWN)) dir_sel = (dir_sel + 1) % nf;
        if (PRESSED(PAD_L1)) dir_sel = MAX(0, dir_sel - DIR_ROWS);
        if (PRESSED(PAD_R1)) dir_sel = MIN(nf - 1, dir_sel + DIR_ROWS);
        if (PRESSED(PAD_L2)) dir_sel = MAX(0, dir_sel - 150);
        if (PRESSED(PAD_R2)) dir_sel = MIN(nf - 1, dir_sel + 150);
        if (PRESSED(PAD_CROSS)) { dir_fam = dir_sel; dir_msel = 0; }
        return;
    }
    const Fam *f = &pop_fam[dir_fam];
    int members = MIN(f->n, 6);
    if (!members) { dir_fam = -1; return; }
    dir_msel = CLAMP(dir_msel, 0, members - 1);
    if (NAVP(PAD_UP)) dir_msel = (dir_msel + members - 1) % members;
    if (NAVP(PAD_DOWN)) dir_msel = (dir_msel + 1) % members;
    if (PRESSED(PAD_CROSS)) {                      // go and knock: a taxi to their front door
        if (!taxi_pay()) return;
        char sur[NAME_LEN], b[40]; pop_surname(dir_fam, sur); snprintf(b, sizeof b, "THE %sS' HOUSE", sur);
        taxi_to_block(f->bx, f->by, 8, 1, b);
        int h = world_home_find(ZONE_CITY, f->bx, f->by, f->unit);
        if (h >= 0) { const Home *hm = world_home(ZONE_CITY, h); put_household(hm->dx, hm->dy + home_out(hm)); }
        state = ST_LIFE; dir_fam = -1;
    }
}
static void dir_draw(void) {
    gfx_set_clear(188, 204, 222);
    gfx_camera_update();
    ui_backdrop();
    char b[80], sur[NAME_LEN], fn[NAME_LEN], addr[32];
    int nf = dir_n;
    if (dir_fam < 0 || dir_fam >= nf) {
        int top = ui_window(4, 4, 312, 232, "THE PEOPLE OF SAN BOREAS", IC_PEOPLE);
        sprintf(b, "%d HOUSEHOLDS, %d PEOPLE", nf, dir_counts[0] + dir_counts[1] + dir_counts[2] + dir_counts[3] + dir_counts[4]); ui_text_box(12, top - 3, 296, 12, TX_LEFT | TX_MID, 1, b, UI_SOFT);
        {   // where everyone is now, as little coloured pills
            static const char *const nm[5] = { "ASLEEP", "HOME", "WORK", "SCHOOL", "OUT" };
            static const s8 ic[5] = { IC_BED, IC_HOUSE, IC_CASE, IC_BOOK, IC_CAR };
            static const u32 cc[5] = { UI_RGB(120, 120, 190), UI_RGB(70, 160, 90), UI_RGB(38, 146, 222), UI_RGB(220, 150, 40), UI_RGB(200, 90, 150) };
            static const u8 at[5] = { AT_SLEEP, AT_HOME, AT_WORK, AT_SCHOOL, AT_OUT };
            int x = 12, w = 0;
            for (int k = 0; k < 5; k++) { sprintf(b, "%s %d", nm[k], dir_counts[at[k]]); w += ui_tw(1, b) + 27; }
            int words = w <= 300;                       // (the words if they fit; the pictures alone if not)
            for (int k = 0; k < 5; k++) { if (words) sprintf(b, "%s %d", nm[k], dir_counts[at[k]]); else sprintf(b, "%d", dir_counts[at[k]]);
                x += ui_badge_i(x, top + 9, ic[k], b, cc[k], UI_WHITE) + 4; }
        }
        int ly = top + 25;
        int first = CLAMP(dir_sel - DIR_ROWS / 2, 0, MAX(0, nf - DIR_ROWS));
        for (int k = 0; k < DIR_ROWS && first + k < nf; k++) {
#ifdef NATIVE_PEOPLE_SMOKE
            native_people_rows++;
#endif
            int i = first + k, y = ly + k * 12, on = i == dir_sel; const Fam *f = &pop_fam[i];
            pop_surname(i, sur);
            const Settle *st = bm_set(f->set);
            if (on) { ui_round(10, y - 2, 290, 13, 4, UI_RGB(226, 242, 254), UI_HILITE, 0); gfx_rect(10, y, 2, 9, 38, 146, 222, 0); }
            sprintf(b, "THE %sS", sur); ui_fit_box(16, y - 2, 104, 13, TX_LEFT | TX_MID, b, on ? UI_BLUE2 : UI_INK);
            ui_fit_box(124, y - 2, 88, 13, TX_LEFT | TX_MID, pop_kind_name(f->kind), UI_SOFT);
            sprintf(b, "%d", pop_alive(i)); ui_fit_box(218, y - 2, 14, 13, TX_RIGHT | TX_MID, b, UI_INK);
            ui_fit_box(238, y - 2, 60, 13, TX_LEFT | TX_MID, st ? st->name : "?", UI_SOFT);
        }
        ui_scrollbar(304, ly - 2, DIR_ROWS * 12, first, DIR_ROWS, nf);
        gfx_rect(10, 212, 300, 1, 200, 210, 222, 0);
        if (!nf) {
            ui_fit_box(16, ly + 45, 284, 24, TX_CENTER | TX_MID, "NO HOUSEHOLDS IN THIS WORLD", UI_SOFT);
            ui_hints(302, 215, "O BACK|START CLOSE", 2);
            return;
        }
        const Fam *f = &pop_fam[CLAMP(dir_sel, 0, nf - 1)]; const Settle *st = bm_set(f->set);
        bm_street(f->set, f->bx, f->by, f->unit, addr);
        ui_icon(12, 215, IC_HOUSE, UI_BLUE);
        int hints = ui_hints(302, 215, "X SEE THEM|O BACK", 2);
        snprintf(b, sizeof b, "%s, %s", addr, st ? st->name : "");
        ui_fit_box(28, 214, 302 - hints - 6 - 28, 14, TX_LEFT | TX_MID, b, UI_BLUE2);
        return;
    }
    const Fam *f = &pop_fam[dir_fam]; const Settle *st = bm_set(f->set);
    pop_surname(dir_fam, sur);
    sprintf(b, "THE %sS", sur);
    int top = ui_window(4, 4, 312, 232, b, IC_HOUSE);
    bm_street(f->set, f->bx, f->by, f->unit, addr);
    snprintf(b, sizeof b, "%s - %s, %s", pop_kind_name(f->kind), addr, st ? st->name : ""); ui_fit_box(12, top - 3, 296, 12, TX_LEFT | TX_MID, b, UI_SOFT);
    for (int k = 0; k < f->n && k < 6; k++) {
#ifdef NATIVE_PEOPLE_SMOKE
        native_people_rows++;
#endif
        int p = f->first + k, y = top + 12 + k * 28, on = k == dir_msel;
        static const char *const ag[5] = { "BABY", "CHILD", "TEEN", "ADULT", "ELDER" };
        if (on) { ui_round(8, y - 3, 304, 27, 6, UI_RGB(226, 242, 254), UI_HILITE, 0); gfx_rect(8, y, 2, 20, 38, 146, 222, 0); }
        ui_icon_disc(22, y + 9, 18, IC_ARROW, on ? UI_BLUE : UI_RGB(150, 166, 186), UI_WHITE);
        pop_first(p, fn);
        { Persona pe_; persona_of(pop_per[p].seed, pop_per[p].stage, &pe_); sprintf(b, "%s, %s", ag[pop_per[p].stage % 5], look_sign_name(pe_.sign)); }
        int aw = MIN(140, ui_tw(1, b));
        ui_fit_box(36, y - 1, 300 - aw - 8 - 36, 11, TX_LEFT | TX_MID, fn, on ? UI_BLUE2 : UI_INK);
        ui_fit_box(300 - aw, y - 1, aw, 11, TX_RIGHT | TX_MID, b, UI_SOFT);
        char jb[48], db[48]; pop_job_name(p, jb); pop_doing(p, db);
        int dw = MIN(140, ui_tw(1, db)), jw = 264 - 8 - dw;
        if (ui_tw(1, jb) > jw) { char *c = strchr(jb, ','); if (c) *c = 0; }   // keep the job title when its workplace will not fit
        dw = MIN(dw, MAX(96, 264 - 8 - ui_tw(1, jb))); jw = 264 - 8 - dw;
        ui_fit_box(36, y + 11, jw, 11, TX_LEFT | TX_MID, jb, UI_RGB(26, 96, 160));
        ui_fit_box(300 - dw, y + 11, dw, 11, TX_RIGHT | TX_MID, db, UI_RGB(40, 130, 60));
    }
    gfx_rect(10, 212, 300, 1, 200, 210, 222, 0);
    ui_icon(12, 215, IC_CAR, UI_BLUE);
    snprintf(b, sizeof b, "X TAXI $%d|O BACK|START CLOSE", taxi_fare());
    ui_hints(28, 215, b, 0);
}

// ---- HOMES: the homes for sale near you (houses, cottages, two-storeys, empty lots) and the one you have ----
static HomeAd hm_ad[16]; static int hm_n, hm_sel, hm_scroll;
static void homes_open(void) {
    int cbx, cby;
    if (world_zone == ZONE_CITY && world_wbx >= 0) { cbx = world_wbx + sim_tile_x(&sims[player]) / BM_BLK; cby = world_wby + sim_tile_y(&sims[player]) / BM_BLK; }
    else { const Settle *cp = bm_set(bm_capital()); cbx = cp->x; cby = cp->y; }
    hm_n = home_list(cbx, cby, hm_ad, 16); hm_sel = 0; hm_scroll = 0; hm_tab = 0; state = ST_HOMES;
}
// BUY IT HOW?: move in (the old home kept as a property, or sold), or buy it as a property (yours; the family lives where it is)
static int bk_bx, bk_by, bk_set; static const u8 bkHow[3][4] = { { HB_KEEP, HB_PROP }, { HB_KEEP, HB_SELL, HB_PROP }, { HB_SELL, HB_PROP } };   // (no home yet; a home; a home and 8 properties)
static const char *const bkLab[3][4] = { { "MOVE IN", "BUY AS PROPERTY", "NO, GO BACK" }, { "MOVE IN, KEEP OLD HOME", "MOVE IN, SELL OLD HOME", "BUY AS PROPERTY", "NO, GO BACK" },
                                         { "MOVE IN, SELL OLD HOME", "BUY AS PROPERTY", "NO, GO BACK" } };
static void buyask_pick(int k) { if (home_buy(bk_bx, bk_by, bkHow[bk_set][k])) state = ST_LIFE; }   // (moving in: life_update moves the family in)
static void buyask_open(int bx, int by) {
    char b[160], ad[24]; BInfo bi; bm_block(bx, by, &bi);
    if (!home_for_sale(bx, by)) { sim_note("TOO LATE, THAT ONE IS SOLD"); audio_voice(VOICE_NAH); return; }
    int n = snprintf(b, sizeof b, "%s, %s: $%d. YOU HAVE $%ld.", home_address(bx, by, ad), home_kind(bi.lot), home_price(bx, by), cash);
    if (home_city) snprintf(b + n, sizeof b - n, " YOUR OLD HOME SELLS FOR $%d.", home_paid);
    bk_bx = bx; bk_by = by; bk_set = !home_city ? 0 : nprops < PROP_MAX ? 1 : 2; confirm_open("BUY IT HOW?", b, 0);
    cf_n = bk_set == 1 ? 4 : 3; cf_lab = bkLab[bk_set]; cf_pick = buyask_pick; cf_sel = 0;
}
// MY PROPERTIES (the second page): the home first, then the places the family owns. Go there, move in, sell
static int hm_rows(void) { return hm_tab ? 1 + nprops : hm_n; }
static int hm_row(int i, int *bx, int *by, int *price) {   // that row's block and price; its lot (-1: THE MAN BASE)
    if (!hm_tab) { *bx = hm_ad[i].bx; *by = hm_ad[i].by; *price = hm_ad[i].price; return hm_ad[i].lot; }
    if (!i && !home_city) { *price = 0; return -1; }
    *bx = i ? props[i - 1].bx : home_bx; *by = i ? props[i - 1].by : home_by; *price = i ? props[i - 1].paid : home_paid;
    BInfo b; bm_block(*bx, *by, &b); return b.lot;
}
static void prop_go(int i) {   // a taxi there, free (it is yours): by its front door (an empty lot: its middle)
    int bx = props[i].bx, by = props[i].by; char ad[24]; home_address(bx, by, ad);
    taxi_to_block(bx, by, BM_LOT0 + 6, BM_LOT0 + 6, ad);
    int hi = world_home_find(ZONE_CITY, bx, by, 0);
    if (hi >= 0) { const Home *h = world_home(ZONE_CITY, hi); put_household(h->dx, h->dy + home_out(h)); }
}
static void props_move_yes(void) { if (prop_move_in(hm_sel - 1)) state = ST_LIFE; }   // (life_update moves the family in)
static void props_sell_yes(void) { prop_sell(hm_sel - 1); if (hm_sel > nprops) hm_sel = nprops; }
static void homes_update(void) {
    char b[160], ad[24];
    if (PRESSED(PAD_CIRCLE) || PRESSED(PAD_START)) { state = BACK_TO(); return; }
    if (PRESSED(PAD_L1) || PRESSED(PAD_R1)) { hm_tab ^= 1; hm_sel = hm_scroll = 0; audio_voice(VOICE_AGREE); }
    int n = hm_rows(); if (!n) return;
    if (NAVP(PAD_UP)) hm_sel = (hm_sel + n - 1) % n;
    if (NAVP(PAD_DOWN)) hm_sel = (hm_sel + 1) % n;
    if (hm_tab) {
        int i = hm_sel - 1;
        if (PRESSED(PAD_CROSS)) { state = ST_LIFE; if (i >= 0) prop_go(i); else if (home_city) { if (!home_is_here()) home_go(); } else if (world_zone != ZONE_HOME) travel_go(ZONE_HOME); return; }
        if (i < 0) { if (PRESSED(PAD_SQUARE) || PRESSED(PAD_TRIANGLE)) { sim_note("YOU LIVE HERE. MOVE TO ANOTHER HOME FIRST"); audio_voice(VOICE_NAH); } return; }
        home_address(props[i].bx, props[i].by, ad);
        if (PRESSED(PAD_SQUARE)) { snprintf(b, sizeof b, "MOVE TO %s? YOUR HOME NOW STAYS YOURS, AS A PROPERTY.", ad); confirm_open("MOVE IN?", b, props_move_yes); }
        if (PRESSED(PAD_TRIANGLE)) { snprintf(b, sizeof b, "SELL %s FOR $%d? ANYTHING YOU BUILT THERE GOES WITH IT.", ad, props[i].paid); confirm_open("SELL IT?", b, props_sell_yes); }
        return;
    }
    const HomeAd *a = &hm_ad[hm_sel];
    if (PRESSED(PAD_CROSS)) buyask_open(a->bx, a->by);                         // (move in, or own it as a property)
    if (PRESSED(PAD_SQUARE)) {                                                 // go and see it first
        if (!taxi_pay()) return;
        home_address(a->bx, a->by, ad); taxi_to_block(a->bx, a->by, -1, -1, ad); state = ST_LIFE;
    }
}
static void homes_draw(void) {
    menu_bg(0);
    char b[48], ad[24];
    int top = ui_window(8, 6, 304, 228, hm_tab ? "MY PROPERTIES" : "HOMES FOR SALE", IC_HOUSE), n = hm_rows(), bx = 0, by = 0, pr;
    if (hm_tab) sprintf(b, "HOME + %d OF %d PROPERTIES", nprops, PROP_MAX);
    else if (home_city) { home_address(home_bx, home_by, ad); snprintf(b, sizeof b, "YOURS: %s", ad); } else strcpy(b, "YOURS: THE MAN BASE");
    ui_icon(12, top - 2, IC_HOUSE, UI_GREEN); ui_text(28, top, 1, b, UI_GOODT);
    sprintf(b, "$%ld", cash); ui_text(306 - ui_tw(1, b), top, 1, b, UI_GOODT);
    gfx_rect(12, top + 12, 296, 1, 214, 222, 232, 0);
    if (!n) { ui_textc(160, top + 60, 1, "NOTHING FOR SALE NEAR HERE", UI_SOFT); ui_hints(160, 214, "R1 MINE|O BACK", 1); return; }
    int refund = home_city ? home_paid : 0, rows = 9;
    if (hm_sel < hm_scroll) hm_scroll = hm_sel;
    if (hm_sel >= hm_scroll + rows) hm_scroll = hm_sel - rows + 1;
    for (int k = 0; k < rows && hm_scroll + k < n; k++) {   // the list: what, where, how much (red: more than you have)
        int i = hm_scroll + k, y = top + 18 + k * 13, sel = i == hm_sel, lot = hm_row(i, &bx, &by, &pr), home = hm_tab && !i;
        if (sel) { ui_round(12, y - 2, 296, 13, 4, UI_RGB(226, 242, 254), UI_HILITE, 0); gfx_rect(12, y, 2, 9, 38, 146, 222, 0); }
        ui_icon(17, y - 2, lot == LOT_EMPTY ? IC_SPROUT : IC_HOUSE, home ? UI_GREEN : sel ? UI_BLUE : UI_SOFT);
        ui_textfit(33, y, 126, lot < 0 ? "THE MAN BASE" : home_address(bx, by, ad), sel ? UI_BLUE2 : UI_INK);
        ui_text(162, y, 1, home ? "HOME" : home_kind(lot), home ? UI_GOODT : UI_SOFT);
        sprintf(b, "$%d", pr); if (lot >= 0) ui_text(304 - ui_tw(1, b), y, 1, b, hm_tab || cash + refund >= pr ? UI_GOODT : UI_BADT);
    }
    {   // the one picked: where, what you get
        int lot = hm_row(hm_sel, &bx, &by, &pr), y = top + 18 + rows * 13 + 4; const Settle *st = 0;
        if (lot >= 0) { BInfo bi; bm_block(bx, by, &bi); st = bi.set != 255 ? bm_set(bi.set) : 0; }
        ui_round(12, y, 296, 40, 6, UI_RGB(234, 240, 248), UI_RGB(224, 231, 240), 0);
        ui_icon_disc(30, y + 20, 26, lot == LOT_EMPTY ? IC_SPROUT : IC_HOUSE, hm_tab && !hm_sel ? UI_GREEN : UI_BLUE, UI_WHITE);
        snprintf(b, sizeof b, "%s IN %s", lot < 0 ? "THE MAN BASE" : home_kind(lot), st ? st->name : "SAN BOREAS"); ui_text(48, y + 5, 1, b, UI_INK);
        if (hm_tab) {
            ui_text(48, y + 17, 1, hm_sel ? "YOURS. NOBODY LIVES HERE" : "YOUR HOME: THE FAMILY LIVES HERE", UI_SOFT);
            if (hm_sel ? prop_here() == hm_sel - 1 : home_is_here()) ui_text(48, y + 28, 1, "YOU ARE HERE", UI_GOODT);
            else if (hm_sel) { sprintf(b, "SELLS FOR $%d", pr); ui_text(48, y + 28, 1, b, UI_SOFT); }
        } else {
            ui_text(48, y + 17, 1, home_blurb(lot), UI_SOFT);
            if (cash + refund < pr) ui_text(48, y + 28, 1, "NOT ENOUGH MONEY YET", UI_BADT);
            else if (home_city) { sprintf(b, "YOUR HOME NOW SELLS FOR $%d", home_paid); ui_text(48, y + 28, 1, b, UI_SOFT); }
            else ui_text(48, y + 28, 1, "THE MAN BASE STAYS YOURS TOO", UI_SOFT);
        }
    }
    if (!hm_tab) snprintf(b, sizeof b, "X BUY|SQ SEE IT $%d|R1 MINE|O BACK", taxi_fare());
    ui_hints(160, 214, !hm_tab ? b : hm_sel ? "X GO THERE|SQ MOVE IN|TRI SELL|L1 SALE|O BACK" : "X GO HOME|L1 FOR SALE|O BACK", 1);
}

#ifdef AUTO_HOME
int auto_btn;
static void home_tick(void) {   // (test builds: buy a house and move in, build a storey on it, go away and come back, then buy an empty lot and build there)
    static int t0 = -1, k;
    if (t0 < 0) { if (state != ST_LIFE || !life_started || frame < 30) return; t0 = VSync(-1); cash = 40000; }
    static const struct { s16 at; char op; s8 arg; } plan[] = {
        { 60, 'Q', PH_HOMES }, { 160, 'b', 'X' },                            // the phone: HOMES
        { 300, 'h', 0 }, { 400, 'b', 'X' }, { 450, 'b', 'X' },              // an affordable house: buy it and move in (BUY IT HOW?: MOVE IN)
        { 800, 'k', 1 }, { 900, 'i', 0 }, { 1100, 'k', 0 },                  // outside, then inside: furnished for them
        { 1300, 'B', BT_ROOM }, { 1310, 'l', 1 }, { 1320, 'c', 0 }, { 1360, 'b', 'X' }, { 1400, 'c', 1 }, { 1500, 'b', 'X' },   // a storey over the house: the ROOM tool
        { 1600, 'B', BT_DOOR }, { 1610, 'w', 0 }, { 1640, 'R', 0 }, { 1660, 'b', 'X' },   // a window in it
        { 1750, 'z', 0 }, { 1800, 'B', BT_ROOF }, { 1900, 'b', 'O' },         // the stairs; the roof over it all
        { 2000, 'k', 2 }, { 2300, 'k', 0 },
        { 2380, 'v', 0 },                                                     // from the street: the new storey and its roof
        { 2400, 'f', 0 },                                                     // off across town
        { 2700, 't', 0 }, { 2720, 'b', 'X' },                                 // TRAVEL: HOME
        { 3000, 'v', 0 }, { 3300, 'k', 0 },
        { 3400, 'Q', PH_HOMES }, { 3500, 'b', 'X' },                          // HOMES again
        { 3600, 'h', 1 }, { 3700, 'b', 'X' }, { 3740, 'b', 'D' }, { 3780, 'b', 'X' },   // an empty lot this time (MOVE IN, SELL OLD HOME: the house sells)
        { 4100, 'k', 1 }, { 4200, 'B', BT_ROOM }, { 4210, 'c', 2 }, { 4240, 'b', 'X' }, { 4280, 'c', 3 }, { 4350, 'b', 'X' },   // a room on the lot
        { 4450, 'B', BT_DOOR }, { 4460, 'c', 4 }, { 4480, 'b', 'X' }, { 4560, 'b', 'O' }, { 4600, 'v', 1 },
        { 4900, 'Q', PH_TRAVEL }, { 4960, 'b', 'X' },                         // TRAVEL: home is on the list
        { 5100, 'b', 'O' },
        { 5300, 'g', 0 }, { 5340, 'b', 'X' }, { 5420, 'p', 0 }, { 5440, 'b', 'X' },   // a FOR SALE sign down the road: WHAT IS IT?
        { 5700, 'Q', PH_MAP }, { 5770, 'b', 'X' }, { 5950, 'b', 'O' },       // the map: home is on it
        { 0, 0, 0 } };
    int t = VSync(-1) - t0;
    while (plan[k].op && t >= plan[k].at) {
        int a = plan[k].arg, wx, wy; const Home *hm = 0;
        if (world_own_block(&wx, &wy)) { int hi = world_home_find(ZONE_CITY, home_bx, home_by, 0); if (hi >= 0) hm = world_home(ZONE_CITY, hi); }
        switch (plan[k].op) {
            case 'b': auto_btn = a == 'X' ? PAD_CROSS : a == 'O' ? PAD_CIRCLE : a == 'S' ? PAD_START : a == 'D' ? PAD_DOWN : a == 'R' ? PAD_R1 : a == 'U' ? PAD_UP : PAD_RIGHT; break;
            case 'R': auto_btn = PAD_R1; break;
            case 'Q': phone_open(); ph_sel = a; break;
            case 'h': for (int i = 0; i < hm_n; i++) if ((a ? hm_ad[i].lot == LOT_EMPTY : hm_ad[i].lot != LOT_EMPTY) && hm_ad[i].price <= cash + (home_city ? home_paid : 0)) { hm_sel = i; break; } break;
            case 'k': cam_pitch = a == 2 ? 520 : a ? 620 : 700; cam_dist = a == 2 ? 2600 : a ? 1700 : 1300; cam_yaw = a == 2 ? 2600 + 400 : 2600; break;
            case 'i': if (hm) { Sim *s = &sims[player]; s->x = ((hm->x0 + hm->x1) / 2) * TILE + TILE / 2; s->z = -(((hm->y0 + hm->y1) / 2) * TILE + TILE / 2); s->path_n = 0; s->action = ACT_NONE; } break;
            case 'B': state = ST_BUILD; build_tool = a; room_on = 0; build_msg_t = 0; build_lvl = 0; if (hm) { build_x = hm->dx; build_y = hm->dy; } break;
            case 'l': build_lvl = a; break;
            case 'c': if (a < 2 && hm) { build_x = a ? hm->x1 + 1 : hm->x0 - 1; build_y = a ? hm->y1 + 1 : hm->y0 - 1; }
                      else if (world_own_block(&wx, &wy)) { int ox = wx * BM_BLK + BM_LOT0, oy = wy * BM_BLK + BM_LOT0; build_x = ox + (a == 2 ? 2 : a == 3 ? 9 : 5); build_y = oy + (a == 2 ? 2 : a == 3 ? 8 : 8); } break;
            case 'w': if (hm) { build_x = (hm->x0 + hm->x1) / 2; build_y = hm->y0 - 1; } break;
            case 'z': if (hm) { int sx = hm->x0 + 1, sy = hm->y0 + 2; *world_cell(0, sx, sy) = '|'; *world_cell(1, sx, sy) = ' '; *world_cell(0, sx, sy - 1) = '.'; *world_cell(0, sx, sy + 1) = '.'; world_touched(); } break;
            case 'f': taxi_to_block(home_bx + 5, home_by + 1, -1, -1, "ACROSS TOWN"); break;
            case 't': state = ST_TRAVEL; travel_sel = 0; break;
            case 'g': { extern int sim_debug_goto(char c, int lot); sim_debug_goto('8', -1); cam_pitch = 640; cam_dist = 1500; } break;
            case 'p': for (int i = 0; i < pie_n; i++) if (!strcmp(pie_opt[i], "WHAT IS IT?")) pie_sel = i; break;
            case 'v': { int tx, ty; if (world_own_door(&tx, &ty)) { Sim *s = &sims[player]; s->x = tx * TILE + TILE / 2; s->z = -((ty + (a ? 3 : 5)) * TILE + TILE / 2); s->path_n = 0; s->action = ACT_NONE; }
                        cam_yaw = 0; cam_pitch = 430; cam_dist = 2300; } break;
        }
        k++;
    }
}
#endif


// ---- THE NEIGHBORHOOD (The Sims' neighborhood screen): the blocks round a town from above, and 48 lots picked at random from what
// is for sale there, furnished homes and empty lots to build on. The d-pad hops from lot to lot; X buys one and the family moves in ----
#define NH_MAX 48
static int nh_b = 25, nh_p = 5;                     // the view: 25 x 25 blocks, 5 pixels a block (32 x 32 at 4, when there is less for sale)
#define NH_B nh_b
#define NH_P nh_p
static u16 nh_bx[NH_MAX], nh_by[NH_MAX]; static u8 nh_lot[NH_MAX]; static int nh_price[NH_MAX];
static int nh_n, nh_sel, nh_first, nh_t, nh_x0, nh_y0, nh_set;
static void nhood_pick_in(int cbx, int cby);
static void nhood_pick(int cbx, int cby) {         // 48 lots from what is for sale round there (a wider view if the town is short of them)
    nh_b = 25; nh_p = 5; nhood_pick_in(cbx, cby);
    if (nh_n < NH_MAX) { nh_b = 32; nh_p = 4; nhood_pick_in(cbx, cby); }
}
static void nhood_pick_in(int cbx, int cby) {      // ... about a third empty, the rest furnished
    nh_x0 = CLAMP(cbx - NH_B / 2, 0, BM_N - NH_B); nh_y0 = CLAMP(cby - NH_B / 2, 0, BM_N - NH_B);
    const int want_e = nh_first ? 0 : NH_MAX / 3, want_h = NH_MAX - want_e;
    int ne = 0, nh = 0, seen_e = 0, seen_h = 0;   // two reservoirs (a fair draw, with no list of every lot kept)
    u16 (*eb)[2] = (u16 (*)[2])(bfs_q + 4096), (*hb)[2] = eb + NH_MAX;   // (in the route queue's room, lent: nothing here looks for a route)
    for (int by = nh_y0; by < nh_y0 + NH_B; by++) for (int bx = nh_x0; bx < nh_x0 + NH_B; bx++) {
        if (!home_for_sale(bx, by)) continue;
        BInfo b; bm_block(bx, by, &b);
        if (b.lot == LOT_EMPTY) { if (nh_first) continue; seen_e++; if (ne < NH_MAX) { eb[ne][0] = (u16)bx; eb[ne][1] = (u16)by; ne++; } else { int j = (int)(look_rand() % (u32)seen_e); if (j < NH_MAX) { eb[j][0] = (u16)bx; eb[j][1] = (u16)by; } } }
        else { seen_h++; if (nh < NH_MAX) { hb[nh][0] = (u16)bx; hb[nh][1] = (u16)by; nh++; } else { int j = (int)(look_rand() % (u32)seen_h); if (j < NH_MAX) { hb[j][0] = (u16)bx; hb[j][1] = (u16)by; } } }
    }
    int te = MIN(ne, want_e), th = MIN(nh, want_h);
    if (te < want_e) th = MIN(nh, NH_MAX - te); else if (th < want_h) te = MIN(ne, NH_MAX - th);
    for (int i = 0; i < ne; i++) { int j = i + (int)(look_rand() % (u32)(ne - i)); u16 a = eb[i][0], b = eb[i][1]; eb[i][0] = eb[j][0]; eb[i][1] = eb[j][1]; eb[j][0] = a; eb[j][1] = b; }   // (a shuffle: which of the sample)
    for (int i = 0; i < nh; i++) { int j = i + (int)(look_rand() % (u32)(nh - i)); u16 a = hb[i][0], b = hb[i][1]; hb[i][0] = hb[j][0]; hb[i][1] = hb[j][1]; hb[j][0] = a; hb[j][1] = b; }
    nh_n = 0;
    for (int i = 0; i < te; i++) { nh_bx[nh_n] = eb[i][0]; nh_by[nh_n] = eb[i][1]; nh_n++; }
    for (int i = 0; i < th; i++) { nh_bx[nh_n] = hb[i][0]; nh_by[nh_n] = hb[i][1]; nh_n++; }
    for (int i = 1; i < nh_n; i++) {               // in reading order (top row first), so L1 and R1 step through them in order
        u16 x = nh_bx[i], y = nh_by[i]; int j = i;
        while (j > 0 && (nh_by[j - 1] > y || (nh_by[j - 1] == y && nh_bx[j - 1] > x))) { nh_bx[j] = nh_bx[j - 1]; nh_by[j] = nh_by[j - 1]; j--; }
        nh_bx[j] = x; nh_by[j] = y;
    }
    for (int i = 0; i < nh_n; i++) { BInfo b; bm_block(nh_bx[i], nh_by[i], &b); nh_lot[i] = b.lot; nh_price[i] = home_price(nh_bx[i], nh_by[i]); }
    nh_sel = 0;
    int bd = 1 << 30;                              // start on the lot nearest the middle
    for (int i = 0; i < nh_n; i++) { int dx = nh_bx[i] - cbx, dy = nh_by[i] - cby, d = dx * dx + dy * dy + (nh_price[i] > cash + (home_city ? home_paid : 0) ? 1 << 20 : 0); if (d < bd) { bd = d; nh_sel = i; } }   // (one you can afford, if there is one)
}
static void nhood_open(int first) {
    int cbx, cby;
    if (!first && world_zone == ZONE_CITY && world_wbx >= 0) { cbx = world_wbx + sim_tile_x(&sims[player]) / BM_BLK; cby = world_wby + sim_tile_y(&sims[player]) / BM_BLK; }
    else { const Settle *cp = bm_set(bm_capital()); cbx = cp->x; cby = cp->y; }
    nh_set = bm_set_at(cbx, cby); if (nh_set == 255) nh_set = bm_capital();
    nh_first = first; nhood_pick(cbx, cby);
    nh_t = -1; state = ST_NHOOD;
}
static void nhood_hop(int dx, int dy) {            // the nearest lot that way (the d-pad)
    int best = -1, bs = 1 << 30;
    for (int i = 0; i < nh_n; i++) {
        if (i == nh_sel) continue;
        int ex = nh_bx[i] - nh_bx[nh_sel], ey = nh_by[i] - nh_by[nh_sel];
        int along = ex * dx + ey * dy, side = ABS(ex * dy - ey * dx);
        if (along <= 0 || side > along * 2) continue;
        int sc = along * along + side * side * 3;
        if (sc < bs) { bs = sc; best = i; }
    }
    if (best >= 0) { nh_sel = best; audio_voice(VOICE_FINISHED); }
}
static void nhood_update(void) {
    nh_t++;
    if (PRESSED(PAD_CIRCLE)) { if (nh_first) pause_quit(); else state = BACK_TO(); return; }
    if (!nh_first && PRESSED(PAD_TRIANGLE)) { homes_open(); hm_tab = 1; return; }   // (MY PROPERTIES)
    if (!nh_n) return;
    if (PRESSED(PAD_LEFT)) nhood_hop(-1, 0);
    if (PRESSED(PAD_RIGHT)) nhood_hop(1, 0);
    if (PRESSED(PAD_UP)) nhood_hop(0, -1);
    if (PRESSED(PAD_DOWN)) nhood_hop(0, 1);
    if (PRESSED(PAD_L1)) nh_sel = (nh_sel + nh_n - 1) % nh_n;
    if (PRESSED(PAD_R1)) nh_sel = (nh_sel + 1) % nh_n;
    if (!nh_first && PRESSED(PAD_SQUARE)) {        // go and see it first
        if (!taxi_pay()) return;
        char ad[24]; home_address(nh_bx[nh_sel], nh_by[nh_sel], ad); taxi_to_block(nh_bx[nh_sel], nh_by[nh_sel], -1, -1, ad); state = ST_LIFE; return;
    }
    if (!nh_first && PRESSED(PAD_SELECT)) { homes_open(); return; }   // (the plain list)
    if (PRESSED(PAD_CROSS)) {
        if (!home_for_sale(nh_bx[nh_sel], nh_by[nh_sel])) { sim_note("TOO LATE, THAT ONE IS SOLD"); audio_voice(VOICE_NAH); return; }
        if (nh_first) {
            if (home_buy(nh_bx[nh_sel], nh_by[nh_sel], HB_KEEP)) {
                // Frame the move-in from the street side so the roof stays behind the household.
                cam_yaw = bm_lot_face(home_bx, home_by) == LF_SOUTH ? 300 : 2348;
                cam_pitch = 810;
#ifdef BORE_DC
                cam_dist = 3400;
#else
                cam_dist = 2400;
#endif
                state = ST_LIFE;
            }
            return;
        }
        buyask_open(nh_bx[nh_sel], nh_by[nh_sel]);     // (move in, or own it as a property)
    }
}
#ifdef AUTO_NHOOD
int nhs_land; unsigned short nhs_log[256][8]; int nhs_n_;
#endif
#define NH_RES_UI    10240   // (bytes of the packet buffer the card, the label and the hints always get: measured with 48 lots, the longest strings)
#define NH_RES_POSTS 5120    // (and the 48 posts, a lot each, and yours)
static void nhood_draw(void) {   // the neighborhood as a 3D model on the left (a post on every lot), the picked lot's card on the right
    char b[48], ad[24];
    const Settle *ns = bm_set(nh_set);
    if (nh_n) {
        dio_ewin = 1; dio_look(nh_bx[nh_sel] + 3, nh_by[nh_sel], nh_t <= 1); dio_ewin = 0;
        gfx_sky(0xEBBE8C, 0xF0E6D7);
        gfx_set_reserve(NH_RES_UI + NH_RES_POSTS);   // (the model may not take the posts' room or the card's: they always fit, so the screen is the same every frame)
        dio_draw(0, 0, 0, nh_t);
        gfx_set_reserve(NH_RES_UI);
        for (int pass = 0; pass < 2; pass++) for (int i = 0; i < nh_n; i++) {   // every lot a post: green a furnished home, gold an empty lot, grey sold (the picked one last, tall and flashing)
            if ((i == nh_sel) != pass) continue;
            int empty = nh_lot[i] == LOT_EMPTY, sold = !home_for_sale(nh_bx[i], nh_by[i]);
            if (i == nh_sel) { int f = (nh_t >> 3) & 1; dio_post(nh_bx[i], nh_by[i], 255, f ? 255 : 120, f ? 255 : 60, 190); }
            else dio_post(nh_bx[i], nh_by[i], sold ? 150 : empty ? 236 : 60, sold ? 150 : empty ? 176 : 190, sold ? 150 : empty ? 40 : 90, 80);
        }
        if (home_city) dio_post(home_bx, home_by, 70, 140, 255, 130);   // yours
        for (int k = 0; k < nprops; k++) dio_post(props[k].bx, props[k].by, 150, 110, 240, 110);   // (and your properties)
        gfx_set_reserve(0);
    } else { gfx_set_clear(188, 204, 222); gfx_camera_update(); ui_backdrop(); }
#ifdef AUTO_NHOOD
    nhs_land = gfx_bytes_used();   // (test builds: what the model took, then the whole frame, and the last frame's drops, per frame in nhs_log)
#endif
    gfx_rect(0, 206, 320, 34, 14, 18, 28, 0);
    ui_badge(8, 8, nh_first ? "FIND YOUR FIRST HOME" : "THE NEIGHBORHOOD", UI_WHITE, UI_BLUE2);
    int top = ui_window(194, 4, 122, 200, ns ? ns->name : "SAN BOREAS", IC_HOUSE);
    const int PX = 198, PW = 110;                   // the picked lot, on the right
    if (!nh_n) { ui_wrap(PX, top + 10, PW, 4, "NO HOMES FOR SALE ROUND HERE RIGHT NOW", UI_SOFT); ui_hints(160, 212, "O BACK", 1); return; }
    int i = nh_sel, empty = nh_lot[i] == LOT_EMPTY, refund = home_city ? home_paid : 0;
    sprintf(b, "LOT %d OF %d", i + 1, nh_n); ui_text(PX, top + 1, 1, b, UI_SOFT);
    ui_round(PX - 2, top + 13, PW + 4, 50, 6, UI_RGB(234, 240, 248), UI_RGB(224, 231, 240), 0);
    ui_icon_disc(PX + 12, top + 27, 22, empty ? IC_SPROUT : IC_HOUSE, empty ? UI_RGB(220, 150, 30) : UI_GREEN, UI_WHITE);
    ui_textfit(PX + 26, top + 18, PW - 26, home_kind(nh_lot[i]), UI_INK);
    ui_textfit(PX + 26, top + 29, PW - 26, empty ? "BUILD ON IT" : "FURNISHED", empty ? UI_GOLDT : UI_GOODT);
    home_address(nh_bx[i], nh_by[i], ad); ui_textfit(PX + 2, top + 44, PW - 2, ad, UI_BLUE2);
    { BInfo bi; bm_block(nh_bx[i], nh_by[i], &bi); const Settle *st = bi.set != 255 ? bm_set(bi.set) : 0; char nn[24]; const char *nb = bm_nb_name(nh_bx[i], nh_by[i], nn); ui_textfit(PX + 2, top + 54, PW - 2, nb ? nb : st ? st->name : "OPEN COUNTRY", UI_SOFT); }   // (the neighbourhood's name: world version 7)
    int can = cash + refund >= nh_price[i], sold = !home_for_sale(nh_bx[i], nh_by[i]);
    sprintf(b, "$%d", nh_price[i]); ui_text(PX, top + 70, 2, b, sold ? UI_SOFT : can ? UI_GOODT : UI_BADT);
    ui_text(PX, top + 88, 1, sold ? "SOLD!" : can ? "YOU CAN AFFORD IT" : "NOT ENOUGH MONEY", sold || !can ? UI_BADT : UI_SOFT);
    sprintf(b, "YOU HAVE $%ld", cash); ui_textfit(PX, top + 100, PW, b, UI_INK);
    if (home_city && !nh_first) { sprintf(b, "YOURS: $%d", home_paid); ui_textfit(PX, top + 111, PW, b, UI_SOFT); }
    {   // the key
        int ky = top + 128;
        ui_disc(PX + 4, ky + 3, 7, UI_RGB(60, 190, 90)); ui_text(PX + 12, ky, 1, "HOME", UI_INK);
        ui_disc(PX + 54, ky + 3, 7, UI_RGB(236, 176, 40)); ui_text(PX + 62, ky, 1, "EMPTY", UI_INK);
    }
    if (!nh_first) snprintf(b, sizeof b, "X BUY|SQ SEE $%d|SEL LIST|TRI MINE|O BACK", taxi_fare());
    ui_hints(160, 212, nh_first ? "DPAD PICK|X BUY AND MOVE IN|O BACK" : b, 1);
#ifdef AUTO_NHOOD
    { extern int gfx_overflow, dio_bytes0; unsigned short *l = nhs_log[nhs_n_++ & 255]; l[4] = (unsigned short)dio_bytes0; l[0] = (unsigned short)nhs_land; l[1] = (unsigned short)gfx_bytes_used(); l[2] = (unsigned short)gfx_overflow; l[3] = (unsigned short)nh_t; }
#endif
}

// ---- CRAFT: what the castaways can make at the campfire from what they have gathered ----
static void craft_update(void) {
    if (NAVP(PAD_UP)) { craft_sel = (craft_sel + ISL_NCRAFT - 1) % ISL_NCRAFT; craft_msg_t = 0; }
    if (NAVP(PAD_DOWN)) { craft_sel = (craft_sel + 1) % ISL_NCRAFT; craft_msg_t = 0; }
    if (PRESSED(PAD_CIRCLE) || PRESSED(PAD_START)) { state = ST_LIFE; return; }
    if (craft_msg_t > 0) craft_msg_t--;
    if (PRESSED(PAD_CROSS)) {
        const Craft *c = &isl_crafts[craft_sel];
        int r = isl_make(craft_sel);
        if (r > 0) { state = ST_LIFE; return; }   // (made: its note is in the feed)
        audio_voice(VOICE_NAH); craft_msg_t = 150;
        if (r < 0) strcpy(craft_msg, "NO ROOM FOR IT BY THE FIRE");
        else if ((craft_sel == 3 && isl_spear) || (craft_sel == 5 && world_count(CH_RAFT))) strcpy(craft_msg, "YOU HAVE ONE ALREADY");
        else if (isl_wood < c->wood) sprintf(craft_msg, "NEED %d MORE WOOD", c->wood - isl_wood);
        else if (isl_stone < c->stone) sprintf(craft_msg, "NEED %d MORE STONE", c->stone - isl_stone);
        else sprintf(craft_msg, "NEED %d MORE LEAVES", c->leaves - isl_leaves);
    }
}
static void craft_draw(void) {
    menu_bg(0);
    char b[32];
    int top = ui_window(20, 10, 280, 222, "MAKE SOMETHING", IC_HAMMER);
    {   // what there is to make it from: four boxes, each its picture, how many, and its name
        static const s8 ic[4] = { IC_WOOD, IC_STONE, IC_SPROUT, IC_FOOD }; static const char *const nm[4] = { "WOOD", "STONE", "LEAVES", "FOOD" };
        const int v[4] = { isl_wood, isl_stone, isl_leaves, isl_food };
        for (int k = 0; k < 4; k++) {
            int x = 26 + k * 68;
            ui_round(x, top, 64, 26, 6, UI_WHITE, UI_PANEL, 0);
            ui_icon_disc(x + 13, top + 13, 18, ic[k], v[k] ? UI_BLUE : UI_RGB(176, 184, 196), UI_WHITE);
            sprintf(b, "%d", v[k]); ui_text(x + 26, top + 4, 1, b, UI_INK); ui_text(x + 26, top + 14, 1, nm[k], UI_SOFT);
        }
    }
    for (int i = 0; i < ISL_NCRAFT; i++) {
        const Craft *c = &isl_crafts[i]; int y = top + 34 + i * 20, sel = i == craft_sel, ok = isl_can_make(i);
        if (sel) { ui_round(26, y - 3, 268, 19, 6, UI_RGB(226, 242, 254), UI_HILITE, 0); gfx_rect(26, y, 2, 13, 38, 146, 222, 0); }
        ui_icon_disc(40, y + 6, 16, c->icon, ok ? UI_GREEN : UI_RGB(176, 184, 196), UI_WHITE);
        ui_text(54, y + 3, 1, c->name, ok ? (sel ? UI_BLUE2 : UI_INK) : UI_SOFT);
        int x = 150; const int need[3] = { c->wood, c->stone, c->leaves }, have[3] = { isl_wood, isl_stone, isl_leaves }; static const s8 nic[3] = { IC_WOOD, IC_STONE, IC_SPROUT };
        for (int k = 0; k < 3; k++) if (need[k]) { ui_icon(x, y + 1, nic[k], have[k] >= need[k] ? UI_GOODT : UI_BADT); sprintf(b, "%d", need[k]); ui_text(x + 14, y + 3, 1, b, have[k] >= need[k] ? UI_GOODT : UI_BADT); x += 36; }
        if ((i == 3 && isl_spear) || (i == 5 && world_count(CH_RAFT))) ui_text(150, y + 3, 1, "MADE", UI_GOODT);
    }
    ui_round(26, top + 155, 268, 24, 6, UI_RGB(234, 240, 248), UI_RGB(224, 231, 240), 0);
    if (craft_msg_t > 0) { ui_icon(32, top + 161, IC_LOCK, UI_BADT); ui_text(48, top + 163, 1, craft_msg, UI_BADT); }   // (why it could not be made)
    else { ui_icon(32, top + 161, IC_HELP, UI_BLUE); ui_text(48, top + 163, 1, isl_crafts[craft_sel].blurb, UI_INK); }
    ui_hints(160, top + 184, "X MAKE IT|O BACK", 1);
}

#ifdef AUTO_ISLE
int auto_btn;
static void isle_tick(void) {   // (test builds: CASTAWAY ISLAND: its map, gathering, the campfire's crafts, every secret, the raft to the islet, foraging, the story)
    extern int sim_debug_goto(char c, int lot);
    static int t0 = -1, k;
    if (t0 < 0) { if (state != ST_LIFE || !life_started || frame < 30) return; t0 = VSync(-1); story_paid = 1; clock_min = 9 * 60; travel_go(ZONE_ISLAND); story_visit[1] = 1; }
    static const struct { s16 at; char op; s16 arg; } plan[] = {
        { 30, 'm', 0 }, { 200, 'b', 'O' }, { 260, 'k', 0 },                                       // the island's map: no secrets yet, the hints
        { 300, 'g', (s16)(u8)CH_BUSH }, { 330, 'b', 'X' }, { 380, 'b', 'X' },                       // berries
        { 650, 'g', 'g' }, { 680, 'b', 'X' }, { 730, 'p', 1 }, { 750, 'b', 'X' },                 // a palm: CHOP WOOD
        { 1100, 'g', (s16)(u8)CH_FISH }, { 1130, 'b', 'X' },                                      // fishing
        { 1600, 'g', 's' }, { 1630, 'b', 'X' }, { 1670, 'p', 2 }, { 1690, 'b', 'X' },             // the campfire: CRAFT
        { 1750, 'c', 4 }, { 1780, 'b', 'X' },                                                     // a SHELTER: not enough yet
        { 1900, 'r', 0 }, { 1920, 'b', 'X' },                                                     // now there is: made, by the fire
        { 2000, 'g', 'D' }, { 2010, 'k', 2 }, { 2250, 'k', 0 },                                   // the shelter
        { 2300, 'g', 's' }, { 2330, 'b', 'X' }, { 2370, 'p', 2 }, { 2390, 'b', 'X' }, { 2440, 'c', 5 }, { 2470, 'b', 'X' },   // a RAFT
        { 2600, 'g', (s16)(u8)CH_BOTTLE }, { 2630, 'b', 'X' },                                    // the secrets
        { 2900, 'g', (s16)(u8)CH_DIG }, { 2930, 'b', 'X' },
        { 3350, 'g', (s16)(u8)CH_IDOL }, { 3380, 'b', 'X' },
        { 3650, 'g', (s16)(u8)CH_WRECK }, { 3680, 'b', 'X' },
        { 4050, 'g', (s16)(u8)CH_SHELL }, { 4080, 'b', 'X' }, { 4130, 'g', (s16)(u8)CH_SHELL }, { 4160, 'b', 'X' }, { 4210, 'g', (s16)(u8)CH_SHELL }, { 4240, 'b', 'X' },
        { 4290, 'g', (s16)(u8)CH_SHELL }, { 4320, 'b', 'X' }, { 4370, 'g', (s16)(u8)CH_SHELL }, { 4400, 'b', 'X' }, { 4450, 'g', (s16)(u8)CH_SHELL }, { 4480, 'b', 'X' },
        { 4550, 'g', (s16)(u8)CH_JOURNAL }, { 4580, 'b', 'X' },
        { 4850, 'm', 0 }, { 5000, 'b', 'O' },                                                     // the map again: what is found
        { 5050, 'g', (s16)(u8)CH_RAFT }, { 5080, 'b', 'X' }, { 5120, 'p', 3 }, { 5140, 'b', 'X' },   // the raft: out to the islet
        { 5300, 'k', 1 },
        { 5450, 'g', (s16)(u8)CH_GOLD }, { 5480, 'b', 'X' },                                      // the golden idol
        { 5750, 'g', (s16)(u8)CH_RAFT }, { 5780, 'b', 'X' }, { 5820, 'p', 3 }, { 5840, 'b', 'X' },   // and back
        { 5950, 'f', 0 }, { 5960, 'k', 2 },                                                       // an empty larder: the others forage
        { 6600, 'm', 0 }, { 6750, 'b', 'O' },
        { 6800, 'Q', PH_GOALS }, { 6870, 'b', 'X' },                                            // the phone: GOALS
        { 7050, 'b', 'O' }, { 7080, 'h', 5 }, { 7250, 'b', 'O' }, { 0, 0, 0 } };                  // and the island's help page
    static const char *const pick[4] = { "", "CHOP WOOD", "CRAFT", "SAIL ACROSS" };
    int t = VSync(-1) - t0;
    while (plan[k].op && t >= plan[k].at) {
        int a = plan[k].arg;
        switch (plan[k].op) {
            case 'b': auto_btn = a == 'X' ? PAD_CROSS : a == 'O' ? PAD_CIRCLE : a == 'S' ? PAD_START : a == 'D' ? PAD_DOWN : a == 'U' ? PAD_UP : PAD_RIGHT; break;
            case 'g': sim_debug_goto((char)a, -1); cam_pitch = 640; cam_dist = 1400; break;
            case 'p': for (int i = 0; i < pie_n; i++) if (!strcmp(pie_opt[i], pick[a])) pie_sel = i; break;
            case 'c': craft_sel = a; break;
            case 'Q': phone_open(); ph_sel = a; break;
            case 'm': map_t = -1; state = ST_MAP; break;
            case 'h': prev_state = ST_PAUSE; help_page = a; state = ST_HELP; break;
            case 'k': cam_pitch = a == 2 ? 760 : a ? 520 : 640; cam_dist = a == 2 ? 3000 : a ? 2200 : 1400; break;
            case 'r': isl_wood += 30; isl_stone += 6; isl_leaves += 20; break;
            case 'f': isl_food = 0; for (int i = 0; i < nsims; i++) if (i != player) sims[i].need[N_FOOD] = 12 << 10; break;
        }
        k++;
    }
}
#endif

#ifdef AUTO_PHONE
int auto_btn, auto_hold;
#ifdef AUTO_VIEWS
#if AUTO_VIEWS == 2
#include "../test/views_city.h"   // (test builds: the 3D audit shots, 2: the city; the plan is a table of { frame, op, arg, pitch, dist, yaw })
#elif AUTO_VIEWS == 3
#include "../test/views_home.h"   // (3: the starting home)
#else
#include "../test/views_plan.h"   // (1: the showroom)
#endif
static void views_tick(void) {
    extern int sim_debug_goto(char c, int lot);
    static int t0 = -1, k;
    if (t0 < 0) { if (state != ST_LIFE || !life_started || frame < 30) return; t0 = VSync(-1); story_paid = 1; job_level = 2; }
    int t = VSync(-1) - t0;
    while (views_plan[k].op && t >= views_plan[k].at) {
        const VPlan *e = &views_plan[k];
        switch (e->op) {
            case 't': travel_go(e->a); break;
            case 'g': sim_debug_goto((char)e->a, -1); break;
            case 'R': {   // a showroom: the letters of views_room[a], 3 tiles apart, 6 to a row, from tile (4, 4); each faces the camera (rot 0) or, past the middle, rot b
                extern void world_touched(void);
                const char *L = views_room[e->a]; int n = (int)strlen(L);
                for (int y = VIEW_OY - 2; y < VIEW_OY + 2 + 3 * ((n + 5) / 6); y++) for (int x = VIEW_OX - 2; x < VIEW_OX + 22; x++) { lifeMap[y][x] = '.'; floorMap[y][x] = 2; wallMap[y][x] = 0; }
                for (int k = 0; k < n; k++) { int x = VIEW_OX + 3 * (k % 6), y = VIEW_OY + 3 * (k / 6); lifeMap[y][x] = L[k]; wallMap[y][x] = (u8)(0x80 | (e->b & 3)); }
                world_touched(); } break;
            case 'H': { extern int auto_hold; static const u16 hm[7] = { 0, PAD_UP, PAD_DOWN, PAD_LEFT, PAD_RIGHT, PAD_UP | PAD_RIGHT, PAD_DOWN | PAD_LEFT }; auto_hold = hm[e->a]; } break;
            case 'p': { Sim *me = &sims[player]; me->x = e->a * TILE + TILE / 2; me->z = -(e->b * TILE + TILE / 2); me->lvl = 0; me->path_n = 0; me->action = ACT_NONE; } break;
            default: break;
        }
        cam_pitch = e->pitch; cam_dist = e->dist; cam_yaw = e->yaw;
        k++;
    }
}
#endif
static void phone_tick(void) {
#ifdef AUTO_VIEWS
    views_tick(); return;
#endif   // (test builds: the HUD, the phone and its apps, a call, the pause menu, THE MAN BASE and the desert town to the horizon)
    static int t0 = -1, k;
    if (t0 < 0) { if (state != ST_LIFE || !life_started || frame < 30) return; t0 = VSync(-1); }
    static const struct { s16 at; char op; s16 arg; } plan[] = {
        { 10, 'c', 0 }, { 40, 'H', 2 }, { 240, 'H', 1 }, { 440, 'H', 4 }, { 640, 'H', 3 }, { 840, 'H', 5 }, { 1040, 'H', 6 }, { 1240, 'H', 0 },   // the walk: toward the camera, away, right, left, diagonals
        { 1310, 'k', 0 },
        { 1500, 'b', 'E' }, { 1560, 'b', 'R' }, { 1600, 'b', 'R' }, { 1640, 'b', 'D' }, { 1680, 'b', 'D' }, { 1720, 'b', 'X' },   // the phone; FAMILY
        { 1780, 'b', 'D' }, { 1840, 'b', 'O' }, { 1880, 'b', 'L' }, { 1920, 'b', 'U' }, { 1980, 'b', 'O' },
        { 2060, 'b', 'E' }, { 2100, 'b', 'X' },                                                      // CALL: on the phone where you stand
        { 2400, 'b', 'O' }, { 2430, 'b', 'O' }, { 2460, 'b', 'S' }, { 2550, 'b', 'O' },            // back to the phone, closed; the pause menu
        { 2600, 'k', 1 }, { 2800, 'k', 2 },                                                        // THE MAN BASE: fields to the horizon
        { 3000, 't', ZONE_TOWN }, { 3020, 'k', 1 }, { 3200, 'k', 2 },                              // the desert town
        { 3400, 't', ZONE_CITY }, { 3440, 'k', 0 },
        { 3600, 'b', 'E' }, { 3630, 'b', 'R' }, { 3660, 'b', 'R' }, { 3690, 'b', 'R' }, { 3720, 'b', 'X' }, { 3900, 'b', 'O' }, { 4000, 'b', 'O' },   // the phone: MAP
        { 4100, 'b', 'E' }, { 4130, 'b', 'R' }, { 4160, 'b', 'X' },                              // PIZZA
        { 4400, 't', ZONE_HOME }, { 4500, 'g', 'S' }, { 4530, 'b', 'X' }, { 4560, 'b', 'X' }, { 4590, 'b', 'X' }, { 4620, 'K', 0 }, { 4700, 'K', 1 },   // to bed: it lies in it the right way round
        { 4800, 'b', 'O' }, { 4850, 'g', 'C' }, { 4880, 'b', 'X' }, { 4910, 'b', 'X' }, { 4950, 'K', 0 }, { 5050, 'K', 1 },       // a seat
        { 5150, 'b', 'O' }, { 5200, 'g', 'T' }, { 5230, 'b', 'X' }, { 5260, 'b', 'X' }, { 5300, 'K', 0 }, { 5400, 'K', 1 },   // the toilet
        { 5500, 'b', 'O' }, { 5550, 'P', 0 }, { 5650, 'P', 1 }, { 5750, 'P', 2 }, { 5850, 'P', 3 }, { 5950, 'P', 4 }, { 6050, 'P', 5 },
        { 6150, 'P', 0 }, { 6170, 'V', 2 }, { 6200, 'H', 1 }, { 6500, 'H', 4 }, { 6600, 'H', 1 }, { 6850, 'H', 0 }, { 6880, 'F', -400 }, { 6960, 'F', 300 },   // FIRST PERSON: walk through the house, look down, up
        { 7000, 't', ZONE_CITY }, { 7040, 'V', 2 }, { 7100, 'H', 1 }, { 7500, 'H', 0 }, { 7550, 'V', 1 }, { 7600, 'H', 4 }, { 7800, 'H', 1 }, { 8100, 'H', 0 }, { 8200, 'V', 0 }, { 0, 0, 0 } };   // the city, then the camera BEHIND YOU   // poses, from the side: standing, sitting, lying, from above, talking, waving
    int t = VSync(-1) - t0;
    while (plan[k].op && t >= plan[k].at) {
        int a = plan[k].arg;
        switch (plan[k].op) {
            case 'b': auto_btn = a == 'X' ? PAD_CROSS : a == 'O' ? PAD_CIRCLE : a == 'S' ? PAD_START : a == 'D' ? PAD_DOWN : a == 'U' ? PAD_UP : a == 'L' ? PAD_LEFT : a == 'E' ? PAD_SELECT : PAD_RIGHT; break;
            case 'k': cam_pitch = a == 2 ? 300 : a ? 520 : 640; cam_dist = a == 2 ? 3600 : a ? 3200 : 1500; cam_yaw = a == 2 ? 1400 : 2600; break;
            case 't': story_paid = 1; job_level = 2; travel_go(a); break;
            case 'c': cam_yaw = 0; cam_pitch = 420; cam_dist = 1300; break;
            case 'g': { extern int sim_debug_goto(char c, int lot); sim_debug_goto((char)a, -1); } break;
            case 'K': cam_pitch = 600; cam_dist = 1100; cam_yaw = a ? 1024 : 0; break;
            case 'P': { Sim *me = &sims[player];
                        if (!a) { me->x = 55 * TILE + TILE / 2; me->z = -(55 * TILE + TILE / 2); me->lvl = 0; me->path_n = 0; }
                        me->action = (a == 2 || a == 3) ? ACT_SLEEP : a == 1 ? ACT_SIT : a == 4 ? ACT_TALK : ACT_NONE; me->act_t = 9999; me->yaw = 1024;
                        me->gait.sit = a == 1; me->gait.sleep = a == 2 || a == 3; me->gait.amp = 0; me->gait.talk = a == 4; me->gait.wave = a == 5 ? 20 : 0;
                        cam_pitch = a == 3 ? 900 : 200; cam_dist = 800; cam_yaw = 0; } break;
            case 'V': { extern void cam_view_set(int v); cam_view_set(a); } break;
            case 'F': fp_pitch = a; break;
            case 'H': { extern int auto_hold; static const u16 hm[7] = { 0, PAD_UP, PAD_DOWN, PAD_LEFT, PAD_RIGHT, PAD_UP | PAD_RIGHT, PAD_DOWN | PAD_LEFT }; auto_hold = hm[a]; cam_yaw = 0; } break;
        }
        k++;
    }
}
#endif

#ifdef AUTO_SCENE
int auto_btn;
static void scene_tick(void) {   // (test builds: CASTAWAY ISLAND's sights, each from four angles: the camp, a palm, the jungle, the pines and rocks, a bush, the pond, a hut, the islet)
    extern int sim_debug_goto(char c, int lot);
    static int t0 = -1, n;
    if (t0 < 0) { if (state != ST_LIFE || !life_started || frame < 30) return; t0 = VSync(-1); clock_min = 10 * 60; travel_go(ZONE_ISLAND); }
    static const char where[9] = { 's', 'g', '3', '6', '*', (char)CH_BUSH, '0', 'D', (char)CH_GOLD };
    static const s16 view[4][3] = { { 640, 1500, 2600 }, { 380, 1900, 3300 }, { 800, 3400, 600 }, { 520, 2600, 1800 } };
    if (n < 36 && VSync(-1) - t0 >= 60 + n * 60) {
        int stop = n >> 2, k = n & 3;
        if (k == 0) sim_debug_goto(where[stop], -1);
        cam_pitch = view[k][0]; cam_dist = view[k][1]; cam_yaw = view[k][2]; clock_min = 10 * 60;
        n++;
    }
}
#endif

// ---- JOBS: your job (and a free ride to it), and the jobs going at real places near you ----
static const s8 carIc[CAR_N] = { IC_HAMMER, IC_FOOD, IC_MONEY, IC_BOLT, IC_DROP, IC_BED, IC_PLAY, IC_CASE, IC_BOOK, IC_NOTE, IC_HEART, IC_CAMERA, IC_SMILE, IC_BRUSH, IC_SPROUT };
static void jobs_open(void) {
    int rbx, rby;
    if (world_zone == ZONE_CITY && world_wbx >= 0) { rbx = world_wbx + sim_tile_x(&sims[player]) / BM_BLK; rby = world_wby + sim_tile_y(&sims[player]) / BM_BLK; }
    else { const Settle *cp = bm_set(bm_capital()); rbx = cp->x; rby = cp->y; }
    jobs_n = job_openings(rbx, rby, jobs_car, jobs_pl, 16);
    if (!jobs_board && phone_tier < 2 && jobs_n > 3) {   // TODAY'S CLASSIFIEDS: three of them, a different three each day (the JOB BOARD has them all)
        int a = (int)((day_count * 7 + day_count / 5) % jobs_n); s8 c[3]; s16 p[3];
        for (int k = 0; k < 3; k++) { int i = (a + k * jobs_n / 3) % jobs_n; c[k] = (s8)jobs_car[i]; p[k] = (s16)jobs_pl[i]; }
        for (int k = 0; k < 3; k++) { jobs_car[k] = c[k]; jobs_pl[k] = p[k]; }
        jobs_n = 3;
    }
    jobs_sel = 0; jobs_scroll = 0;
}
static void shift_text(char *out, int car) {   // "7 AM - 3 PM, MON - FRI"
    char h1[8], h2[8], d[12]; const Career *c = &careers[car];
    sprintf(out, "%s - %s, %s", hour_name(c->from, h1), hour_name(c->to, h2), days_name(c->days, d));
}
static void shift_short(char *out, int car) {  // "7AM-3PM MON-FRI"
    char h1[8], h2[8], d[12], *p; const Career *c = &careers[car];
    sprintf(out, "%s-%s %s", hour_name(c->from, h1), hour_name(c->to, h2), days_name(c->days, d));
    for (p = out; *p; p++) if (p[0] == ' ' && (p[1] == 'A' || p[1] == 'P' || p[1] == '-' || (p > out && p[-1] == '-'))) memmove(p, p + 1, strlen(p));
}
static void jobs_update(void) {
    int n = jobs_n + 1;   // (row 0: your own job)
    if (NAVP(PAD_UP)) jobs_sel = (jobs_sel + n - 1) % n;
    if (NAVP(PAD_DOWN)) jobs_sel = (jobs_sel + 1) % n;
    if (PRESSED(PAD_CIRCLE) || PRESSED(PAD_START)) { state = BACK_TO(); return; }
    if (!PRESSED(PAD_CROSS)) return;
    if (jobs_sel == 0 && job_none) { sim_note("NO JOB YET: PICK ONE FROM THE LIST"); audio_voice(VOICE_NAH); return; }
    if (jobs_sel == 0) {   // go to work: the boss pays the taxi
        state = ST_LIFE;
        if (job_car == CAR_FACTORY) { if (world_zone != ZONE_HOME) travel_go(ZONE_HOME); sim_note("THE FACTORY: THE GOLD MARKER"); }
        else taxi_to_block(job_bx, job_by, -1, -1, job_place);
        return;
    }
    int k = jobs_sel - 1;
    if (jobs_pl[k] == -2) { char nm[24]; sim_take_job(CAR_FARM, job_farm_bx, job_farm_by, farm_name(job_farm_bx, job_farm_by, nm)); }   // (a farm: not on the list of places)
    else if (jobs_pl[k] < 0) sim_take_job(CAR_FACTORY, -1, -1, "THE FACTORY");
    else { const Place *p = &pop_place[jobs_pl[k]]; char nm[24]; bm_place_name(p->lot, bm_hash(p->bx, p->by, 3), nm); sim_take_job(jobs_car[k], p->bx, p->by, nm); }
    jobs_open();
}
static void jobs_draw(void) {
    menu_bg(0);
    char b[64], t[40];
    int top = ui_window(4, 4, 312, 232, jobs_board || phone_tier >= 2 ? "THE JOB BOARD" : "TODAY'S CLASSIFIEDS", IC_CASE);
    sprintf(b, "$%ld", cash); ui_badge(306 - ui_tw(1, b) - 10, 8, b, UI_WHITE, UI_GOODT);
    {   // your job, on its own card, with the button to go
        int on = jobs_sel == 0, len = job_shift_len();
        ui_round(10, top, 300, 55, 6, on ? UI_RGB(226, 242, 254) : UI_WHITE, on ? UI_HILITE : UI_PANEL, 0);
        if (on) gfx_rect(10, top + 4, 2, 47, 38, 146, 222, 0);
        if (job_none) {   // no job yet: what to do about it
            ui_icon_disc(32, top + 19, 30, IC_CASE, UI_RGB(150, 156, 170), UI_WHITE);
            ui_text(54, top + 3, 2, "NO JOB YET", UI_INK);
            ui_wrap(54, top + 20, 248, 3, BORE_JOB_PICK_NOTE, UI_SOFT);
        } else {
        ui_icon_disc(32, top + 19, 30, carIc[job_car], UI_BLUE, UI_WHITE);
        ui_text(54, top + 3, 2, job_title(), UI_INK);
        sprintf(b, "LEVEL %d OF 5", job_level); ui_badge(304 - ui_tw(1, b) - 10, top + 4, b, UI_BLUE, UI_WHITE);
        sprintf(b, "%s - %s", careers[job_car].name, job_place); ui_text(54, top + 18, 1, b, UI_SOFT);
        shift_text(t, job_car); sprintf(b, "%s   $%d A SHIFT", t, job_pay()); ui_text(54, top + 28, 1, b, UI_INK);
        ui_text(54, top + 42, 1, "TODAY", UI_SOFT); ui_bar(90, top + 42, 108, 7, MIN(100, job_worked * 100 / len), UI_GREEN);
        ui_button(208, top + 38, 96, 14, "GO TO WORK", IC_CAR, on);
        } }
    ui_section(12, top + 59, 296, jobs_board || phone_tier >= 2 ? "EVERY JOB GOING NEAR YOU" : "IN TODAY'S PAPER. A SMARTPHONE SHOWS THEM ALL");
    if (jobs_sel > 0 && jobs_sel - 1 < jobs_scroll) jobs_scroll = jobs_sel - 1;
    if (jobs_sel > 0 && jobs_sel - 1 >= jobs_scroll + 5) jobs_scroll = jobs_sel - 5;
    for (int r = 0; r < 5 && jobs_scroll + r < jobs_n; r++) {
        int k = jobs_scroll + r, c = jobs_car[k], y = top + 71 + r * 22, on = jobs_sel == k + 1;
        const Career *cr = &careers[c];
        if (on) { ui_round(10, y - 2, 300, 21, 6, UI_RGB(226, 242, 254), UI_HILITE, 0); gfx_rect(10, y + 1, 2, 15, 38, 146, 222, 0); }
        ui_icon_disc(26, y + 8, 18, carIc[c], on ? UI_BLUE : UI_RGB(130, 156, 190), UI_WHITE);
        int lv = c == job_car ? job_level : 0;
        ui_text(40, y, 1, cr->title[lv], on ? UI_BLUE2 : UI_INK);
        sprintf(b, "$%d A SHIFT", cr->pay0 + cr->pay_lvl * lv); ui_text(306 - ui_tw(1, b), y, 1, b, UI_GOODT);
        shift_short(t, c); int tw2 = ui_tw(1, t);
        if (jobs_pl[k] == -2) farm_name(job_farm_bx, job_farm_by, b);
        else if (jobs_pl[k] < 0) strcpy(b, "THE FACTORY, THE MAN BASE");
        else { const Place *p = &pop_place[jobs_pl[k]]; char nm[24]; const Settle *st = bm_set(p->set);
               sprintf(b, "%s, %s", bm_place_name(p->lot, bm_hash(p->bx, p->by, 3), nm), st ? st->name : "");
               if (40 + ui_tw(1, b) + 8 > 306 - tw2) strcpy(b, nm); }   // (no room for the town: the place alone)
        ui_text(40, y + 10, 1, b, UI_SOFT);
        ui_text(306 - tw2, y + 10, 1, t, UI_SOFT);
    }
    gfx_rect(10, 212, 300, 1, 200, 210, 222, 0);
    ui_hints(160, 217, jobs_sel ? "DPAD PICK|X TAKE THIS JOB|O BACK" : job_none ? "DPAD PICK A JOB|O BACK" : "DPAD PICK|X GO TO WORK|O BACK", 1);
}

#ifdef AUTO_TOUR
// (test builds) a ride to each new kind of place, up to the thing to use there, the clock set to when it is open, and the buttons
// pressed by the clock (real time, so the loading screens do not throw it): the pie menus open and their options run, as from the pad
int auto_btn;
static void tour_tick(void) {
    extern int sim_debug_goto(char c, int lot);
    static const struct { s8 lot; char c; u8 hour; char keys[4]; } tour[10] = {
        { LOT_CAFE, 'y', 9, "XX" }, { LOT_RESTAURANT, 't', 13, "X" }, { LOT_SALON, 'y', 13, "XX" }, { LOT_CINEMA, ';', 14, "XDX" },
        { LOT_GALLERY, ')', 14, "X" }, { LOT_SPA, 'S', 15, "X" }, { LOT_CLINIC, 'y', 15, "X" }, { LOT_LIBRARY, 'b', 16, "XX" }, { LOT_BAR, 'y', 18, "XX" },
        { LOT_POOL, '~', 18, "XDX" } };
    static int k = -1, phase, t0;
    if (k < 0) { if (state != ST_LIFE || !life_started || world_zone != ZONE_CITY || frame < 200) return; k = 0; phase = 0; clock_day = 1; }
    if (k >= 10 || (state != ST_LIFE && state != ST_PIE)) return;
    int t = VSync(-1) - t0; const Sim *s = &sims[player];
    if (phase == 0) {   // a taxi to the nearest one
        int bi = -1, bd = 1 << 30, pbx = world_wbx + sim_tile_x(s) / BM_BLK, pby = world_wby + sim_tile_y(s) / BM_BLK;
        for (int i = 0; i < pop_nplace; i++) if (pop_place[i].lot == tour[k].lot) { int d = ABS(pop_place[i].bx - pbx) + ABS(pop_place[i].by - pby); if (d < bd) { bd = d; bi = i; } }
        if (bi >= 0) { char nm[24]; bm_place_name(tour[k].lot, bm_hash(pop_place[bi].bx, pop_place[bi].by, 3), nm); taxi_to_block(pop_place[bi].bx, pop_place[bi].by, -1, -1, nm); }
        clock_min = tour[k].hour * 60; phase = 1; t0 = VSync(-1); return;
    }
    if (phase == 1) { if (t < 150) return; sim_debug_goto(tour[k].c, tour[k].lot); cam_pitch = 700; cam_dist = 1700; phase = 2; t0 = VSync(-1); return; }
    char key = tour[k].keys[phase - 2];
    if (key) { if (t >= 50) { auto_btn = key == 'X' ? PAD_CROSS : key == 'D' ? PAD_DOWN : PAD_CIRCLE; phase++; t0 = VSync(-1); } return; }
    if (t >= 360) { k++; phase = 0; }
}
#endif

#ifdef AUTO_GROW
int auto_btn;
static int pie_find(const char *t) { for (int i = 0; i < pie_n; i++) if (!strcmp(pie_opt[i], t)) return i; return -1; }
static void grow_tick(void) {   // (test builds: a family's life in two minutes: a birthday and its cake, a baby, school, old age, the screens)
    extern int sim_debug_grow(int what, int arg), sim_debug_goto(char c, int lot);
    static int t0 = -1, k;
    if (t0 < 0) { if (state != ST_LIFE || !life_started || frame < 30) return; t0 = VSync(-1); cam_dist = 1300; }
    static const struct { s16 at; char op; s8 arg; } plan[] = {
        { 60, 'm', 2 },                                   // the child's birthday comes at midnight
        { 400, 'f', 'F' }, { 430, 'b', 'X' }, { 480, 'p', 0 }, { 510, 'b', 'X' },   // to the fridge: BIRTHDAY CAKE
        { 880, 'f', (s8)0x82 }, { 910, 'b', 'X' }, { 950, 'p', 1 }, { 980, 'b', 'X' },   // the cake: BLOW CANDLES
        { 1380, 'r', 1 }, { 1390, 'g', 1 }, { 1420, 'b', 'X' }, { 1460, 'p', 2 }, { 1490, 'b', 'X' },   // MOSS: START A FAMILY
        { 1700, 'n', 0 },                                 // the baby comes home (asleep on the floor: there is no crib)
        { 1760, 'g', -1 }, { 1761, 'k', 1 }, { 1830, 'b', 'X' }, { 1870, 'p', 3 }, { 1900, 'b', 'X' },   // close up: CUDDLE
        { 2100, 'k', 0 }, { 2110, 'h', -1 },              // the baby cries; the grown-ups come
        { 2800, 'c', -1 }, { 2810, 'g', -1 }, { 2840, 'b', 'X' }, { 2880, 'p', 4 }, { 2910, 'b', 'X' }, { 2935, 'b', 'O' },   // a crib: PUT TO BED
        { 3060, 'y', -1 }, { 3065, 'g', -1 }, { 3080, 'k', 2 }, { 3170, 'k', 1 }, { 3250, 'k', 0 },   // (close up, from the side and from above: the baby in its crib)
        { 3300, 's', 0 },                                 // school, TUESDAY 8 AM
        { 3600, 'e', 0 },                                 // home at 3
        { 3800, 'w', 2 }, { 3830, 'b', 'S' }, { 3860, 'b', 'D' }, { 3890, 'b', 'X' }, { 3930, 'b', '<' }, { 4050, 'b', '<' }, { 4170, 'b', 'S' },   // the teen's panel: SCHOOL, PEOPLE
        { 4250, 'w', 0 }, { 4280, 'b', 'S' }, { 4310, 'b', 'D' }, { 4330, 'b', 'D' }, { 4350, 'b', 'D' }, { 4370, 'b', 'D' }, { 4390, 'b', 'D' }, { 4420, 'b', 'X' },
        { 4450, 'b', 'R' }, { 4470, 'b', 'R' }, { 4490, 'b', 'R' }, { 4510, 'b', 'R' }, { 4640, 'b', 'O' }, { 4670, 'b', 'O' },   // OPTIONS: LIFE
        { 4800, 'o', 1 },                                 // MOSS: the end of a long life (at midnight)
        { 5200, 'f', (s8)0x83 }, { 5230, 'b', 'X' },     // the gravestone: REMEMBER (its only choice: no pie)
        { 5600, 'b', 'S' }, { 5630, 'b', 'D' }, { 5650, 'b', 'D' }, { 5670, 'b', 'D' }, { 5690, 'b', 'D' }, { 5710, 'b', 'D' }, { 5730, 'b', 'D' }, { 5760, 'b', 'X' },
        { 5800, 'b', 'R' }, { 5830, 'b', 'R' }, { 5860, 'b', 'R' }, { 5990, 'b', 'O' },   // HOW TO PLAY: GROWING UP
        { 6150, 'z', 0 }, { 6400, 'b', 'X' }, { 0, 0, 0 } };   // THE END, then X: a new life
    static const char *const pick[5] = { "BIRTHDAY CAKE", "BLOW CANDLES", "START A FAMILY", "CUDDLE", "PUT TO BED" };
    int t = VSync(-1) - t0;
    while (plan[k].op && t >= plan[k].at) {
        int a = plan[k].arg, baby = nsims - 1;
        switch (plan[k].op) {
            case 'm': clock_day = 0; clock_min = 1436; sim_debug_grow(1, a); break;
            case 'f': sim_debug_goto((char)a, -1); cam_pitch = 700; break;
            case 'b': auto_btn = a == 'X' ? PAD_CROSS : a == 'O' ? PAD_CIRCLE : a == 'S' ? PAD_START : a == 'D' ? PAD_DOWN : a == 'R' ? PAD_R1 : a == '<' ? PAD_L1 : PAD_RIGHT; break;
            case 'p': { int i = pie_find(pick[a]); if (i >= 0) pie_sel = i; } break;
            case 'r': sim_debug_grow(3, a); break;
            case 'g': sim_debug_grow(2, a < 0 ? baby : a); break;
            case 'n': sim_debug_grow(4, 0); break;
            case 'h': sim_debug_grow(5, baby); break;
            case 'c': sim_debug_grow(6, baby); break;
            case 's': clock_day = 1; clock_min = 476; break;
            case 'e': clock_min = 896; break;
            case 'w': sim_debug_grow(8, a); break;
            case 'o': sim_debug_grow(7, a); clock_min = 1436; break;
            case 'z': sim_story_over = 1; break;
            case 'y': sim_debug_grow(9, baby); break;
            case 'k': cam_pitch = a == 2 ? 170 : a ? 420 : 700; cam_dist = a == 2 ? 700 : a ? 800 : 1300; break;
        }
        k++;
    }
}
#endif

// ---- OPTIONS: the picture and the speed, as many knobs as a PC game, with presets; the game runs behind as you change them ----
static void title_draw(void);
enum { O_PRESET, O_VIEW, O_DETAIL, O_FARB, O_TREES, O_HAZE, O_CROWD, O_LIVE, O_SPR, O_SHADOW, O_AO, O_WALLS, O_FPSCAP, O_DITHER, O_CAM, O_SHOWFPS,
       O_AGING, O_OLDAGE, O_TOWNAGE, O_CAMH, O_CAMSPD, O_ZOOMTILT, O_MUSIC, O_CUTAWAY, O_ALONE, O_GHOSTS, O_AGGRO, O_AGWHO, O_RAGE, O_RAGEWHO, O_PEACE, O_WIDE, O_TRAF, O_GOTCHI,
       O_MASTER, O_MUSICV, O_SFX, O_TITLEMUS, O_GAMEMUS, O_SHUFFLE, O_NEEDS, O_DAYLEN, O_CLOCK, O_MSGT, O_THINK, O_SPEED, O_REALTIME, O_TEXT, O_CHEAT, O_N };   // (new ones go on the end: old saves hold the first O_GOTCHI + 1)
#define O_N_V40 (O_GOTCHI + 1)
#define O_N_V43 (O_SPEED + 1)                 // (version 44: REAL TIME)
#define O_N_V48 (O_REALTIME + 1)              // (version 49: TEXT LOOK)
#define O_N_V49 (O_TEXT + 1)                  // (version 50: CHEAT TRAITS)
static const char *const optNm[O_N] = { "PRESET", "VIEW DISTANCE", "FULL DETAIL", "FAR BUILDINGS", "FAR TREES", "HAZE", "CROWD SIZE",
    "PEOPLE IN FULL 3D", "PEOPLE SPRITES", "SHADOWS", "FLOOR SHADING", "WALL LIGHT", "FRAME RATE", "DITHERING", "CAMERA", "SHOW FPS",
    "LIFESPAN", "OLD AGE", "THE TOWN GROWS UP", "CAMERA HEIGHT", "TURN SPEED", "ZOOM TILTS", "MUSIC", "WALL VIEW", "YOUR BORE ALONE", "GHOSTS", "AGGRESSION", "WHO JOINS FIGHTS", "RAGE", "WHO LUNGES AT YOU", "PEACEMAKERS", "SCREEN SHAPE", "TRAFFIC CHEAT", "BOREAGOTCHI TIME",
    "MASTER VOLUME", "MUSIC VOLUME", "SOUND VOLUME", "TITLE MUSIC", "GAME MUSIC", "SHUFFLE SONGS", "NEEDS", "DAY LENGTH", "CLOCK", "MESSAGE TIME", "THOUGHT BUBBLES", "SPEED HELPER", "REAL TIME", "TEXT LOOK", "CHEAT TRAITS" };
static const char *const optV[O_N][6] = {
    { "CUSTOM", "LOW", "MEDIUM", "HIGH", "ULTRA" }, { "NEAR: 40 M", "250 M", "500 M", "1 KM", "1.5 KM", "2 KM" },
    { "10 M", "12 M", "15 M", "17 M" }, { "TALL ONLY", "ALL", "WITH WINDOWS" }, { "OFF", "100 M", "200 M", "350 M" },
    { "OFF", "LIGHT", "THICK" }, { "16", "32", "48", "64" }, { "1", "2", "4", "6" }, { "SLOW", "NORMAL", "FAST" },
    { "OFF", "PEOPLE", "EVERYTHING" }, { "OFF", "ON" }, { "FLAT", "SOFT" }, { "AS FAST AS IT CAN", "STEADY 30", "STEADY 20" },
    { "OFF", "ON" }, { "THE SIMS", "BEHIND YOU", "FIRST PERSON" }, { "OFF", "ON" },
    { "NOBODY AGES", "SHORT", "NORMAL", "LONG" }, { "LIVE ON", "PASS ON" }, { "OFF", "ON" },
    { "LOW", "MEDIUM", "HIGH", "OVERHEAD" }, { "SLOW", "NORMAL", "FAST" }, { "OFF", "ON" }, { "OFF", "LOW", "MEDIUM", "FULL" },
    { "AUTO", "CUT AWAY", "FULL WALLS" }, { "OFF", "LOW", "HIGH" }, { "OFF", "ON", "HAUNTED" },
    { "OFF", "20%", "40%", "60%", "80%", "100%" }, { "EVERYONE", "CIVILIANS", "POLICE", "FAMILY", "CIVILIANS + POLICE", "FAMILY + POLICE" },
    { "OFF", "20%", "40%", "60%", "80%", "100%" }, { "EVERYONE", "CIVILIANS", "POLICE", "FAMILY", "CIVILIANS + POLICE", "FAMILY + POLICE" }, { "OFF", "ON" }, { "4:3 NORMAL", "16:9 WIDE" }, { "OFF", "+10 CARS", "+30 CARS", "+60 CARS", "LUDICROUS" }, { "GAME CLOCK", "LIVE IN HAND", "OFF: THEY WAIT" },
    { "0" }, { "0" }, { "0" }, { "OFF", "ON" }, { "OFF", "ON" }, { "IN ORDER", "AT RANDOM" },
    { "NEVER FALL", "SLOW", "NORMAL", "FAST" }, { "SHORT", "NORMAL", "LONG", "EPIC" }, { "24 HOUR", "12 HOUR" }, { "SHORT", "NORMAL", "LONG" }, { "OFF", "ON" }, { "OFF", "ON" }, { "OFF", "ON" }, { "FRIENDLY", "EXTRA CLEAR", "CAPITALS" }, { "OFF", "ON" } };
static const u8 optN[O_N] = { 5, 6, 4, 3, 4, 3, 4, 4, 3, 3, 2, 2, 3, 2, 3, 2, 4, 2, 2, 4, 3, 2, 4, 3, 3, 3, 6, 6, 6, 6, 2, 2, 5, 3, 11, 11, 11, 2, 2, 2, 4, 4, 2, 3, 2, 2, 2, 3, 2 };
static const u8 presets[4][O_N] = {   // LOW, MEDIUM, HIGH, ULTRA (the graphics knobs; the frame rate, dithering, camera and the counter are left be)
    { 1, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0 }, { 2, 2, 1, 1, 1, 1, 1, 1, 1, 2, 1, 1 },
    { 3, 3, 2, 2, 2, 1, 3, 3, 1, 2, 1, 1 }, { 4, 5, 3, 2, 3, 2, 3, 3, 2, 2, 1, 1 } };
#define O_PRESET_LAST O_WALLS                 // (presets set O_VIEW .. O_WALLS)
#define OPT_DEFAULTS { 2, 2, 1, 1, 1, 1, 1, 1, 1, 2, 1, 1, 1, 1, 0, 0, 2, 1, 1, 2, 1, 1, 3, 0, 1, 1, 2, 0, 0, 1, 1, 0, 0, 0,   10, 10, 10, 1, 1, 1, 2, 1, 0, 1, 1, 1, 0, 0, 0 }
static const u8 optDef[O_N] = OPT_DEFAULTS;
static u8 opt[O_N] = OPT_DEFAULTS;   // HIGH: a kilometre of view; NORMAL lives; the Sims camera, high
static int opt_sel, opt_back, opt_tab, cheat_ask;
static void opts_apply(void);
#ifdef AUTO_FLOAT
void float_opts(const u8 *p, int n) { for (int i = 0; i < n && i < O_N; i++) opt[i] = p[i]; opts_apply(); }
#endif
static void opts_apply(void) {
    extern int getenv_noshadow, dbg_noao, dbg_nograd, world_detail_r, cit_live_max, cit_maxdraw, cit_sprite_rate;
    shed_lvl = 0;
#ifdef AB_CFG
    { extern volatile u8 ab_cfg[8]; opt[O_VIEW] = ab_cfg[5]; if (ab_cfg[6]) opt[O_SPEED] = 0; }   // (test builds: camera, VIEW DISTANCE and the helper patched into the disc image per run)
#endif
#ifdef AB_VIEW
    opt[O_VIEW] = AB_VIEW;
#endif
#if defined(BORE_DC) && defined(DC_NOSPEED)
    opt[O_SPEED] = 0;   // (Dreamcast test builds: no speed helper, so two builds' pictures hold the same detail)
#endif
#ifdef AB_FPSCAP
    opt[O_FPSCAP] = AB_FPSCAP;   // (test builds: the FRAME RATE option, 2 = STEADY 20)
#endif
    far_view = opt[O_VIEW]; far_detail = opt[O_FARB]; far_trees = opt[O_TREES]; far_haze = opt[O_HAZE];
    static const u8 rr[4] = { 8, 10, 12, 14 }, cr[4] = { 16, 32, 48, 64 }, lv[4] = { 1, 2, 4, 6 };
    world_detail_r = det_opt = rr[opt[O_DETAIL] & 3]; { extern int world_item_r; world_item_r = det_opt; } cit_maxdraw = cr[opt[O_CROWD] & 3]; cit_live_max = lv[opt[O_LIVE] & 3]; cit_sprite_rate = opt[O_SPR];
    gfx_noshadow = opt[O_SHADOW] == 0; getenv_noshadow = opt[O_SHADOW] < 2;
    dbg_noao = !opt[O_AO]; dbg_nograd = !opt[O_WALLS];
    gfx_min_vsyncs = opt[O_FPSCAP] == 0 ? 1 : opt[O_FPSCAP] == 1 ? 2 : 3;
#ifdef AUTO_NODITHER
    opt[O_DITHER] = 0;
#endif
    gfx_set_dither(opt[O_DITHER]);
    alone_opt = opt[O_ALONE]; ghost_mode = opt[O_GHOSTS];
    { extern int aggro_pct, rage_pct, aggro_who, rage_who, peace_on; aggro_pct = opt[O_AGGRO] * 20; rage_pct = opt[O_RAGE] * 20; aggro_who = opt[O_AGWHO]; rage_who = opt[O_RAGEWHO]; peace_on = opt[O_PEACE]; }
    gfx_wide = opt[O_WIDE]; traffic_cheat = opt[O_TRAF] % 5; { extern int gotchi_time; gotchi_time = opt[O_GOTCHI] % 3; }
#ifdef WIDE_TEST
    gfx_wide = 1;
#endif
    show_fps = opt[O_SHOWFPS];
#ifdef AUTO_FPS
    show_fps = 1;
#endif
    audio_volumes(opt[O_MASTER], opt[O_MUSICV], opt[O_SFX]); if (audio_jukebox_shuffle() != opt[O_SHUFFLE]) audio_jukebox_toggle_shuffle();
    { extern int sim_need_pct, sim_day_pct, sim_msg_t; static const u8 np[4] = { 0, 25, 50, 100 }; static const u16 dp[4] = { 50, 100, 200, 400 }; static const short mt[3] = { 90, 180, 300 };
      sim_need_pct = np[opt[O_NEEDS] & 3]; sim_day_pct = dp[opt[O_DAYLEN] & 3]; sim_msg_t = mt[opt[O_MSGT] % 3]; sim_rt_set(opt[O_REALTIME] & 1); }
    ui_clock12 = opt[O_CLOCK]; ui_thoughts = opt[O_THINK]; font_look = opt[O_TEXT] % 3; sim_cheat_opt(opt[O_CHEAT] & 1);
    aging = opt[O_AGING]; old_age = opt[O_OLDAGE]; pop_aging = opt[O_TOWNAGE];
    cam_view = opt[O_CAM] % 3; cam_turn_rate = opt[O_CAMSPD] == 0 ? 24 : opt[O_CAMSPD] == 1 ? 40 : 64; cam_zoom_tilt = opt[O_ZOOMTILT]; wall_view = opt[O_CUTAWAY] % 3;
    crowd_lvl = 0; helper_apply();   // (the speed helper starts from everything as chosen)
}
// ---- THE SPEED HELPER (OPTIONS > GRAPHICS > SPEED HELPER). A ladder of what can be given up when frames run long, in the order it is
// given up: the far view a step at a time (its trees and detail, its reach, then all of it), the full-detail range a tile at a time
// (never under 5 tiles; the street's things stay put: world_item_r), then the crowd (half, then a quarter and only the nearest in
// full 3D). It aims at the frame rate the FRAME RATE option asks for: a steady 20 (3 vblanks) with STEADY 20; 30 with STEADY 30 or
// AS FAST AS IT CAN, as long as 30 can be held at all. Where even everything given up does not hold 30 (a city street: it used to
// aim at 30 there and sat at its most the whole time, the far view and most of the crowd gone, the range at 5 tiles), it settles
// for a steady 20 and gives back whatever fits in that; it tries 30 again once the frames clearly fit it.
// A frame's load is its need: its time less the work done only in its spare time (the crowd's sprite renders and bodies fill the
// time up to the vblank whatever the frame costs), plus any wait for the GPU. A step is given up after two frames in sixteen ran (or
// nearly ran) past the target, or when the mean does; one is given back only after a quiet spell, and only if the step's own cost
// (learned the last time it was given back: the far view's from its own timer) fits under the target. A step that had to be given
// up again soon after waits twice as long the next time (and half again once it holds): no flicker.
static void helper_apply(void) {
    extern int cit_maxdraw, cit_live_cap, cit_fresh_max, cit_stale_n;
    // (the far view's steps: 1 to 3 shorten it and drop its trees and detail, 4 is the LITE far view: the whole distance asked for, but only
    //  the ground (no streets, no trees) and the buildings as boxes near, flat rectangles far, still fading into the haze; 5 is none of it)
    extern int far_lite;
    { extern int nc_loose; nc_loose = shed_lvl >= FSH; }   // (the texture-warp cutter relaxes, far from the eye, only on the very last step)
    int v = opt[O_VIEW]; far_lite=shed_lvl>=4||!v;
    far_view = (v && shed_lvl < 5) ? (shed_lvl == 4 ? v : v - shed_lvl < 1 ? 1 : v - shed_lvl) : 0;
    int tr = opt[O_TREES] - shed_lvl; far_trees = tr < 0 ? 0 : tr;
    int fd = opt[O_FARB] - (shed_lvl > 1 ? shed_lvl - 1 : 0); far_detail = fd < 0 ? 0 : fd;
    far_haze=opt[O_HAZE]; // avoid a quality-triggered whole-world color flash
    if (shed_lvl >= 4) { far_trees = 0; far_detail = 0; }
    int c = ((opt[O_CROWD] & 3) + 1) * 16 >> crowd_lvl; cit_maxdraw = c < 8 ? 8 : c;
    cit_live_cap = crowd_lvl >= 2 ? 1 : 99; cit_fresh_max = crowd_lvl >= 1 ? 1 : 2; cit_stale_n = crowd_lvl >= 1 ? 12 : 6;   // (a render that does not fit costs ~140 hb: a frame past its vblank)
}
static int mode30, mode15, h_lock = 3;   // (mode15: the frames' mean really is past 3 vblanks with nothing left to give up: a steady 15 (4 vblanks a frame) instead of a mix of 3, 4 and 5)   // (the speed helper's frame-rate target: 30 only when the frames have held it for a long spell, else a locked 20; h_lock = the vblanks every frame takes at least)
int dbg_hl[6];
int dbg_m15[8];
#ifdef AB_BURN
u8 dbg_vbt[2400];
#endif   // (test readouts: steps given up, given back, frames aiming at 30, the ladder's step and the crowd's step, summed)
COLD static void helper_frame(void) {
    extern int world_detail_r, gfx_last_wait, cit_spare_hb;
#ifdef AB_CFG
    { extern volatile u8 ab_cfg[8]; if (ab_cfg[7]) { if (shed_lvl != ab_cfg[7] - 1) { shed_lvl = ab_cfg[7] - 1; helper_apply(); } return; } }   // (test builds: the far view's step held where the disc image says, 1 = as chosen .. 5 = lite .. 6 = none)
#endif
    static int avg = 600 << 4, hist, since, mode_n, last_s, meas_s, meas_a, win_n, win_over, dwell, late_w;   // (mode30 is file-wide: 0 = holding 20 (3 vblanks a frame, locked), 1 = holding 30)
    static short cost[24], quiet[24];
    int floor_r = det_opt - 8; if (floor_r < 5) floor_r = 5; if (floor_r > det_opt) floor_r = det_opt;
    int R = det_opt - floor_r, kmax = FSH + R + 2;   // (the ladder: the far view's steps 0..3, 4 = lite, [FSH = gone here when FAR_FIRST], the range, the crowd's two, [gone last otherwise])
    if (world_detail_r > det_opt) world_detail_r = det_opt;
    if (world_detail_r < floor_r) world_detail_r = floor_r;
#ifdef FAR_FIRST
    int k = shed_lvl < FSH ? shed_lvl : crowd_lvl ? FSH + R + crowd_lvl : FSH + det_opt - world_detail_r;   // (where on the ladder it stands)
#else
    int k = shed_lvl >= FSH ? kmax : shed_lvl < 4 ? shed_lvl : crowd_lvl ? 4 + R + crowd_lvl : 4 + det_opt - world_detail_r;
#endif
    const int auto30 = opt[O_FPSCAP] == 1;   // (STEADY 30: 30 where it holds, else 20; STEADY 20 never tries 30; AS FAST AS IT CAN keeps its own count)
    if (!auto30) mode30 = 0;
    int T = mode30 && opt[O_FPSCAP] != 2 ? 524 : 786;
    int need = t_cpu - cit_spare_hb + (gfx_last_wait > 0 ? gfx_last_wait : 0);
    { extern int sim_load_hi; sim_load_hi = need > (mode30 ? 380 : 580); }   // (a heavy frame: housemates put a new decision, and its route search, off to a lighter one)
    if (gfx_last_overflow && need < T + 20) need = T + 20;   // (the packet buffer filled up: things were left undrawn, so count it as slow)
    avg += need - (avg >> 4); int A = avg >> 4;              // (the mean, over about 16 frames)
    late_w += (need > T - 14 ? 1024 : 0) - (late_w >> 6);   // (late_w / 655 = the % of the last ~64 frames that ran, or nearly ran, past the target)
    int over = need > T - (mode30 ? 14 : 60); hist = (hist << 1) | over; since++; dwell++;
    if (meas_s && since == 32) { int d = A - meas_a; if (d < 4) d = 4; cost[meas_s] = (short)(cost[meas_s] ? (cost[meas_s] + d) / 2 : d); meas_s = 0; }   // (what the step given back costs)
    if (last_s && since == 900 && quiet[last_s] > 240) quiet[last_s] = (short)(quiet[last_s] / 2);   // (it held)
    int ch = 0;
    // (one slow frame alone is a spike, a route search or a block coming into the window: giving detail up does not help it)
    const int kl = mode30 ? MIN(kmax - 1, 4) : kmax;   // (holding 30 only ever gives up the far view's steps: if that is not enough it is back to 20)
    if ((__builtin_popcount(hist & 0xffff) >= (mode30 ? 3 : 2) || A > T - (mode30 ? 30 : 140) || (!mode30 && late_w > 1900)) && k < kl && (k < kmax - 1 || A > T + 30) && since >= (A > T + 60 ? 2 : 6)) {   // (the very last step, the far view gone, only when the frames really are slow: a lite far view at 27 is worth more than none at 30)   // give a step up (every other frame when far over)
        if (last_s == k + 1 && since < 300) quiet[k + 1] = (short)MIN(2400, (quiet[k + 1] ? quiet[k + 1] : 120) * 2);   // (it was given back too soon)
        k++; ch = 1; hist = 0; meas_s = 0; dbg_hl[0]++;
    } else if (k > 0) {   // give one back, after a quiet spell, if what it costs fits
        int q = quiet[k] ? quiet[k] : k <= FSH ? 240 : 120;
        #ifdef FAR_FIRST
        int far_k = FSH;
#else
        int far_k = kmax;
#endif
        int c = cost[k] ? cost[k] : k == far_k ? 90 : k <= 4 ? 40 : 15;
        if (since >= q && __builtin_popcount(hist) <= 1 && A + c < T - (mode30 ? 60 : 190) && late_w < 700) { meas_s = last_s = k; meas_a = A; k--; ch = 1; dbg_hl[1]++; }
    }
    if (auto30) {   // 30 or a locked 20, and not a flip between them: 30 is tried only after a long clean spell (256 frames with at most 2 over 500 hb, at least 600 frames since the last change) and left again as soon as it cannot hold even with the far view given up
        if (mode30) { if (k >= kl && (__builtin_popcount(hist) >= 3 || A > 504)) { if (++mode_n >= 6) { mode30 = 0; mode_n = 0; dwell = 0; win_n = win_over = 0; hist = 0; } } else mode_n = 0; }
        else { win_n++; win_over += need > 500; if (win_n >= 256) { if (win_over <= 2 && dwell >= 600 && A < 440) { mode30 = 1; mode_n = 0; dwell = 0; hist = 0; } win_n = win_over = 0; } }
        h_lock = mode30 ? 2 : 3;
    } else h_lock = opt[O_FPSCAP] == 2 ? 3 : 1;
    if (opt[O_FPSCAP] == 1 || opt[O_FPSCAP] == 2) {   // a steady 15 when 20 does not hold: only when the mean really is past 3 vblanks (not for a heavy stretch: 3 and 4 mixed beat 4 all the time) with the whole ladder given up, held 4 s; back to 20 after the mean has stayed well under for 3 s (the thresholds, 846 and 760 hb, are 86 apart: no flicker between them; under about 3.3 vblanks of cost a 3-vblank lock gives a better mean than 4 all the time)
        static int in_n, out_n;
        if (mode30) mode15 = 0;
        else if (!mode15) { if (A > 786 + 60 && k >= kmax - 1) { if (++in_n >= 80) { mode15 = 1; in_n = out_n = 0; } } else if (in_n) in_n--; }
        else { if (A < 786 - 26) { if (++out_n >= 48) { mode15 = 0; in_n = out_n = 0; } } else out_n = 0; }
#ifdef AB_NO15
        mode15 = 0;   // (test builds: the steady 15 off, to compare)
#endif
        if (mode15) h_lock = 4;
    } else mode15 = 0;
    #ifdef FAR_FIRST
    if (ch) { shed_lvl = MIN(k, FSH); world_detail_r = det_opt - CLAMP(k - FSH, 0, R); crowd_lvl = CLAMP(k - FSH - R, 0, 2); helper_apply(); since = 0; }
#else
    if (ch) { shed_lvl = k >= kmax ? FSH : MIN(k, 4); world_detail_r = det_opt - CLAMP(k - 4, 0, R); crowd_lvl = CLAMP(k - 4 - R, 0, 2); helper_apply(); since = 0; }
#endif
    dbg_hl[2] += T == 524; dbg_hl[3] += k; dbg_hl[4] += crowd_lvl; dbg_hl[5] += mode15;
#ifdef AUTO_CITY
    { extern int dbg_life_n; extern int dbg_m15[8]; static int was15_, nm_; if (mode15 != was15_ && nm_ < 8) dbg_m15[nm_++] = dbg_life_n; was15_ = mode15; }   // (test readouts: the life frames where the steady 15 began and ended)
#endif
}
void cam_view_set(int v) {   // (L2 + R2 in play, and the options)
    cam_view = v; opt[O_CAM] = (u8)v; fp_pitch = 0;
    char b[32]; sprintf(b, "CAMERA: %s", camViewNm[v]); sim_note(b); audio_voice(VOICE_FINISHED);
}
// ---- OPTIONS: eight pages (a rail down the left, L1 R1 change page), every row with its name on the left and its value on the right, a
// short plain line about the chosen row, and the world behind kept still unless a picture option has just changed (docs/UI_FLOW.md)
#define NOTAB 8                                                  // (the Dreamcast has a ninth page after these: DREAMCAST)
#define OA 60                                                    // (rows from OA up are buttons, from OI up lines of information, from OH up the names of groups: not knobs)
enum { OA_RESET = OA, OA_SAVE, OA_LOAD, OA_ALL, OA_CLOCK, OA_HELP };
#define OI 80
enum { OI_VER = OI, OI_PORT, OI_MEM, OI_FPS, OI_SAVEV, OI_B_TURN, OI_B_ZOOM, OI_B_CAM, OI_B_RUN, OI_B_USE, OI_B_PHONE, OI_B_MENU };
#define OH 100
enum { OH_PIC = OH, OH_PEOPLE, OH_LIGHT, OH_SHOW, OH_BTN };
static const char *const optTabNm[NOTAB] = { "GAME", "SCREEN", "SOUND", "CONTROLS", "TIME", "SAVE", "EXTRAS", "ABOUT" };
static const s8 optTabIc[NOTAB] = { IC_SPROUT, IC_EYE, IC_NOTE, IC_CAMERA, IC_SUN, IC_BOOK, IC_STAR, IC_HELP };
#define OROWS 26
static const s8 optTab[NOTAB][OROWS] = {   // (each page ends with -1; a new knob goes in its page and in the enum: nothing else)
    { O_NEEDS, O_ALONE, O_GHOSTS, O_MSGT, O_THINK, O_CHEAT, OA_RESET, -1 },
    { OH_PIC, O_PRESET, O_VIEW, O_DETAIL, O_FARB, O_TREES, O_HAZE, OH_PEOPLE, O_CROWD, O_LIVE, O_SPR, OH_LIGHT, O_SHADOW, O_AO, O_WALLS, O_DITHER,
      OH_SHOW, O_WIDE, O_FPSCAP, O_SPEED, O_SHOWFPS, O_TEXT, OA_RESET, -1 },
    { O_MASTER, O_MUSICV, O_SFX, O_TITLEMUS, O_GAMEMUS, O_SHUFFLE, OA_RESET, -1 },
    { O_CAM, O_CAMH, O_CAMSPD, O_ZOOMTILT, O_CUTAWAY, OA_RESET, OH_BTN, OI_B_TURN, OI_B_ZOOM, OI_B_CAM, OI_B_RUN, OI_B_USE, OI_B_PHONE, OI_B_MENU, -1 },
    { O_DAYLEN, O_AGING, O_OLDAGE, O_TOWNAGE, O_REALTIME, O_CLOCK, OA_CLOCK, OA_RESET, -1 },
    { OA_SAVE, OA_LOAD, OA_ALL, -1 },
    { O_AGGRO, O_AGWHO, O_RAGE, O_RAGEWHO, O_PEACE, O_TRAF, O_GOTCHI, OA_RESET, -1 },
    { OI_VER, OI_PORT, OI_MEM, OI_FPS, OI_SAVEV, OA_HELP, -1 } };
static const char *const optHeadNm[5] = { "PICTURE", "PEOPLE", "LIGHT", "SCREEN", "BUTTONS" };
static const char *const optBlurb[O_N] = {   // (short and plain: one or two lines)
    "Sets all the picture options at once. Pick low, medium, high or ultra.", "How far you can see across San Boreas. Farther is slower.", "How close things must be to be drawn in full. Smaller is faster.",
    "The far towns: tall buildings only, all of them, or with windows.", "How far away trees are drawn.", "Mist between you and the far land.",
    "The most people drawn at once.", "How many people near you are full 3D. The rest are flat.", "How often the flat people are redrawn. Fast looks smoother.",
    "Soft shadows under people and things.", "Floors get darker where they meet the walls.", "Walls are lighter at the top and darker at the foot.",
    "A steady rate feels smoother than a jumpy one.", "Smooths the colours the way the PlayStation does. Flat is sharper.", "L2 and R2 together switch it in play. First person: L2 R2 look up and down.",
    "Shows the frame rate in a corner. L3 does it in play.",
    "How fast Bores grow up, from baby to elder.", "At the end of the elder years: live on or pass on.", "Everyone in San Boreas gets older and has babies.",
    "How high the camera looks down from. Low sees the skyline.", "How fast L1 and R1 turn the camera.", "Zooming in with R2 also lowers the camera.", "How loud the songs and the radio are.",
    "Walls between you and the camera: auto, cut away, or full.",
    "Put the pad down and your Bore looks after itself. Low: after 25 seconds. High: 10.",
    "The family's dead rise at night. Haunted: day and night.",
    "Start a fight and others may join in. 100% is everyone.", "Who may join a fight you start.",
    "People go for you on sight. At 100% everyone does.", "Who goes for you on sight, when rage is on.",
    "Bystanders try to break up your fights. Hit one and they join in.",
    "Wide squeezes the picture so a 16:9 screen shows more.", "Adds cars to the streets.",
    "Pet time. Live runs while you play the toy. You may forget to feed it!",
    "How loud everything is: songs, voices and sounds.", "How loud the songs and the radio are.", "How loud voices and sounds are. You hear one as you slide.",
    "The title song plays on the title screen.", "Songs keep playing in the game. Off is quiet until you use the radio or jukebox.",
    "The next song is at random, or in order.", "How fast hunger, rest and the loo fall. Never: they stay full.",
    "How long a day takes: short, normal, long, epic.", "Shows the clock as 24 hour or 12 hour.", "How long a message stays on screen.",
    "Shows what people need over their heads.",
    "On: simplifies the view when it gets slow. Off: draws all you picked.",
#ifdef BORE_DC
    "Uses the Dreamcast's own clock and date. Sleep and work go fast, the clock stays real.",
#else
    "The PlayStation has no clock: set yours. Sleep and work go fast, the clock stays real.",
#endif
    "Friendly round type, wide heavy letters for easy reading, or all capitals.",
    "On: the cheat traits work. No medals, high scores or awards while one does." };
static const char *const optActNm[6] = { "RESET THIS PAGE", "SAVE GAME", "LOAD GAME", "RESET ALL OPTIONS", "SET THE CLOCK", "HOW TO PLAY" };
static const char *const optActBlurb[6] = { "Puts every option on this page back to how the game came.", "Saves your life to the memory card. You pick the slot.", "Loads a saved life. You pick the slot.",
    "Puts every option in the game back to how it came. Press X twice.", "Sets the time and date that REAL TIME uses.", "Tips on the buttons, the camera, building and growing up." };
static const char *const optInfoNm[12] = { "GAME", "CONSOLE", "MEMORY", "FRAME RATE", "SAVE FORMAT", "TURN THE CAMERA", "ZOOM", "SWITCH CAMERA", "RUN", "USE A THING", "PHONE", "PAUSE MENU" };
static const char *const optInfoBl[12] = { "BORE 2. The sequel to BORE, made for the PlayStation and the Dreamcast.", "The same game files run on both consoles.", "The PlayStation has 2 MB. An 8 MB console gets a bigger world.",
    "How fast the city ran when you last played it.", "Old saves load in newer versions of the game.", "Hold L1 or R1 in play.", "Hold L2 or R2 in play.", "Press both together in play.", "Hold it while you walk.",
    "In front of a thing or a person.", "Opens the phone: call, map, travel and more.", "Pause, save, build, options and help." };
static const char *const optInfoKey[7] = { "L1 R1", "L2 R2", "L2 R2", "SQ", "X", "SEL", "START" };
static int opt_kind(int i) {   // 0 a choice, 1 a slider, 2 a switch, 3 a button, 4 a line of information, 5 a group's name
    if (i >= OH) return 5;
    if (i >= OI) return 4;
    if (i >= OA) return 3;
    if (i == O_AO || i == O_DITHER || i == O_SHOWFPS || i == O_TOWNAGE || i == O_ZOOMTILT || i == O_PEACE || i == O_TITLEMUS || i == O_GAMEMUS || i == O_SHUFFLE || i == O_THINK || i == O_SPEED || i == O_REALTIME || i == O_ALONE || i == O_CHEAT) return 2;
    if (i == O_AGGRO || i == O_RAGE) return 1;
    if (i == O_CAMH || i == O_CAMSPD || i == O_MASTER || i == O_MUSICV || i == O_SFX || i == O_NEEDS || i == O_DAYLEN || i == O_MSGT) return 1;
    if (i == O_VIEW || i == O_DETAIL || i == O_TREES || i == O_HAZE || i == O_CROWD || i == O_LIVE || i == O_SPR) return 1;
    return 0;
}
static const char *opt_val(int i, char *b) {   // what the knob says now
    if (i == O_MASTER || i == O_MUSICV || i == O_SFX) { sprintf(b, "%d", opt[i]); return b; }
    if (i == O_DAYLEN && opt[O_REALTIME]) return "REAL TIME";
    return optV[i][opt[i] % optN[i]];
}
static int opt_rows(int t) { int n = 0; while (n < OROWS && optTab[t][n] >= 0) n++; return n; }
static int opt_selp[NOTAB + 1], opt_scr[NOTAB + 1];              // (each page remembers its row and its scroll; opt_tab is kept from one visit to the next)
static int opt_live, opt_ask, opt_toast_until, opt_fps0; static char opt_toast[44];
static void opt_say(const char *s) { strncpy(opt_toast, s, sizeof opt_toast - 1); opt_toast[sizeof opt_toast - 1] = 0; opt_toast_until = VSync(-1) + 110; }
static void title_music_resume(void) { if (opt[O_TITLEMUS]) audio_jukebox_play(0); }   // (back at the title: its song again)
static void game_music_check(void) { area_manual = 0; area_context = 0; area_attempt = -1; scene_music_reset(&area_gate); if (!opt[O_GAMEMUS]) audio_jukebox_stop(); }
static void area_music_tick(void) {
    if (!life_started || !opt[O_GAMEMUS] || !opt[O_MUSICV] || !opt[O_MASTER] ||
        area_manual || audio_station() >= 0 || !audio_cd_ok() || !audio_song_count()) return;
    if (frame & 31) return;
    int menu=SC_MENU_NONE, lot=LOT_HOUSE, terrain=BT_GRASS, street=0;
    if (state == ST_BUILD || state == ST_HOMES || state == ST_NHOOD || state == ST_NHED) menu=SC_MENU_BUILD;
    else if (state == ST_TRAVEL || state == ST_MAP) menu=SC_MENU_TRAVEL;
    else if (state != ST_LIFE) { scene_music_settle(&area_gate,-1); return; }
    // Normal play no longer restarts songs on street, menu or clock changes.
    // The full contextual score is an opt-in in the hidden archive.
    int bank=audio_song_count(), current=audio_jukebox_current();
    if(!area_context || bank<SC_FIRST+SC_N){
        if(music_classic_playing(bank,current)){area_attempt=-1;return;}
        if(area_attempt>=0)return;
        area_attempt=music_classic_next(bank,current,audio_jukebox_shuffle(),(unsigned)rand());
        if(area_attempt>=0)audio_jukebox_play(area_attempt);
        return;
    }
    if (menu==SC_MENU_NONE && world_zone==ZONE_CITY && world_wbx>=0) {
        int x=sim_tile_x(&sims[player]), y=sim_tile_y(&sims[player]);
        if (x>=0 && y>=0 && x<MW && y<MH) {
            BInfo b;bm_block(world_wbx+x/BM_BLK,world_wby+y/BM_BLK,&b);
            lot=b.lot;terrain=b.terrain;street=(x%BM_BLK<BM_LOT0 || y%BM_BLK<BM_LOT0);
        }
    }
    int cue=scene_music_settle(&area_gate,scene_music_role(menu,world_zone==ZONE_ISLAND,on_board,veh_on,lot,terrain,street));
    if (cue<0) return;
    int song=living_score_index(cue,clock_min,clock_day,bank);
    if(song<0)return;
    if (current==song) { area_attempt=-1; return; }
    // Don't issue repeated synchronous CD requests if the content is missing.
    if (area_attempt==song && current<0) return;
    area_attempt=song; audio_jukebox_play(song);
}
static void opts_after_reset(void) {
    static const s16 ph[4] = { 330, 520, 680, 940 }; cam_pitch = ph[opt[O_CAMH] & 3]; fp_pitch = 0;
    opts_apply();
    if (opt_back == ST_MENU) { if (opt[O_TITLEMUS]) audio_jukebox_play(0); else audio_jukebox_stop(); } else game_music_check();
}
static void opts_reset_page(int t) {   // every knob on a page goes back to how it came
    for (int r = 0; r < opt_rows(t); r++) { int k = optTab[t][r]; if (k < OA) opt[k] = optDef[k]; }
    opts_after_reset();
}
static void opts_reset_all(void) { for (int k = 0; k < O_N; k++) opt[k] = optDef[k]; opts_after_reset(); }
static int opt_head(int k) { return k >= OH && k < OH + 8; }
static void opts_open(int back) {
    opt_back = back; if (opt_tab < 0 || opt_tab > NOTAB) opt_tab = 0; opt_ask = 0; opt_live = 3; opt_toast_until = 0; opt_fps0 = fps_val; state = ST_OPTS;
    if (opt_tab < NOTAB) { int nr = opt_rows(opt_tab); if (opt_selp[opt_tab] >= nr) opt_selp[opt_tab] = 0; while (opt_head(optTab[opt_tab][opt_selp[opt_tab]])) opt_selp[opt_tab]++; }
    opt_sel = opt_selp[opt_tab];
}
#ifdef AUTO_GOTCHI
static void opts_dbg(int tab, int sel, int back) { opts_open(back); opt_tab = tab; opt_sel = sel; }
#endif
#define OVIS 7                                                   // (rows shown at once)
static void opt_scroll(void) {   // the chosen row stays on screen (with its group's name above it when that is just off the top)
    int nr = opt_rows(opt_tab), *sc = &opt_scr[opt_tab];
    int top_need = opt_sel > 0 && opt_head(optTab[opt_tab][opt_sel - 1]) ? opt_sel - 1 : opt_sel;
    if (top_need < *sc) *sc = top_need;
    if (opt_sel >= *sc + OVIS) *sc = opt_sel - OVIS + 1;
    if (*sc > nr - OVIS) *sc = MAX(0, nr - OVIS);
}
static void opt_move(int d) {   // up (-1) or down (1), over the groups' names
    int nr = opt_rows(opt_tab), s = opt_sel, n = 0;
    do { s = (s + d + nr) % nr; } while (opt_head(optTab[opt_tab][s]) && ++n < nr);
    opt_sel = s; opt_ask = 0; opt_scroll(); audio_ui(0);
}
static void opt_page(int d) {
    opt_selp[opt_tab] = opt_sel;
#ifdef BORE_DC
    int np = NOTAB + 1;
#else
    int np = NOTAB;
#endif
    opt_tab = (opt_tab + d + np) % np; opt_ask = 0; opt_live = 0;
    if (opt_tab < NOTAB) { opt_sel = opt_selp[opt_tab]; if (opt_sel >= opt_rows(opt_tab) || opt_head(optTab[opt_tab][opt_sel])) opt_sel = opt_head(optTab[opt_tab][0]) ? 1 : 0; opt_scroll(); }
    audio_ui(1);
}
static void opts_update(void) {
    nav_quiet = 1;
    if (PRESSED(PAD_L1)) opt_page(-1);
    if (PRESSED(PAD_R1)) opt_page(1);
#ifdef BORE_DC
    if (opt_tab == NOTAB) { extern int dc_opts_update(unsigned short, unsigned short); int used = dc_opts_update(btn, btn_prev);   // (used: O closed the gallery)
        if (!used && (PRESSED(PAD_CIRCLE) || PRESSED(PAD_START) || PRESSED(PAD_TRIANGLE))) { state = opt_back; audio_ui(3); }
        return; }
#endif
    if (cheat_ask) {   // CHEAT TRAITS, the first time: an explicit yes
        if (PRESSED(PAD_CROSS)) { tr_cheat_ok = 1; opt[O_CHEAT] = 1; opts_apply(); opt_live = 3; audio_voice(VOICE_YAHOO); cheat_ask = 0; }
        else if (PRESSED(PAD_CIRCLE) || PRESSED(PAD_TRIANGLE) || PRESSED(PAD_START)) { cheat_ask = 0; audio_ui(3); }
        return;
    }
    int nr = opt_rows(opt_tab);
    if (opt_sel >= nr) opt_sel = 0;
    if (NAVP(PAD_UP)) opt_move(-1);
    if (NAVP(PAD_DOWN)) opt_move(1);
    if (PRESSED(PAD_L2) || PRESSED(PAD_R2)) {   // a group at a time
        int d = PRESSED(PAD_R2) ? 1 : -1, s = opt_sel;
        for (int n = 0; n < nr; n++) { s = (s + d + nr) % nr; if (opt_head(optTab[opt_tab][s])) break; }
        if (opt_head(optTab[opt_tab][s])) { opt_sel = (s + 1) % nr; opt_scr[opt_tab] = s; opt_ask = 0; opt_scroll(); audio_ui(1); }
    }
    int i = optTab[opt_tab][opt_sel], k = opt_kind(i);
    int d = NAVP(PAD_RIGHT) || PRESSED(PAD_CROSS) ? 1 : NAVP(PAD_LEFT) ? -1 : 0;
    if (PRESSED(PAD_SQUARE) && opt_tab != 5 && opt_tab != 7) { opts_reset_page(opt_tab); opt_live = 3; opt_ask = 0; char b[44]; sprintf(b, "%s page reset", optTabNm[opt_tab]); opt_say(b); audio_ui(2); }
    else if (k == 3) {   // a button: X
        if (PRESSED(PAD_CROSS)) {
            if (i == OA_RESET) { opts_reset_page(opt_tab); opt_live = 3; char b[44]; sprintf(b, "%s page reset", optTabNm[opt_tab]); opt_say(b); audio_ui(2); }
            else if (i == OA_ALL) {
                if (opt_ask != 1) { opt_ask = 1; audio_ui(4); }   // (X twice)
                else { opts_reset_all(); opt_ask = 0; opt_live = 3; opt_say("All options reset"); audio_ui(2); }
            }
            else if (i == OA_SAVE) { if (opt_back == ST_MENU || !life_started) { opt_say("Start a life first"); audio_ui(4); } else { audio_ui(2); slots_open(1, ST_OPTS); } }
            else if (i == OA_LOAD) { audio_ui(2); slots_open(0, ST_OPTS); }
            else if (i == OA_CLOCK) {
#ifdef BORE_DC
                opt_say("The Dreamcast has its own clock"); audio_ui(4);
#else
                audio_ui(2); rts_open(ST_OPTS, 0);
#endif
            }
            else if (i == OA_HELP) { audio_ui(2); prev_state = opt_back == ST_MENU ? ST_MENU : ST_PAUSE; help_page = 0; state = ST_HELP; }
        }
    } else if (d && k < 3) {
        int n = optN[i], was = opt[i];
        if (i == O_CHEAT && !opt[O_CHEAT] && !tr_cheat_ok) { cheat_ask = 1; audio_ui(4); return; }   // (the first time it asks)
        if (i == O_PRESET) {
            int p = opt[O_PRESET] + d; if (p < 1) p = 4; if (p > 4) p = 1;       // (CUSTOM is not picked: it is what you get by hand)
            opt[O_PRESET] = (u8)p; for (int q = O_VIEW; q <= O_PRESET_LAST; q++) opt[q] = presets[p - 1][q];   // (each row starts with the preset itself, like opt)
            char b[44]; sprintf(b, "Preset %s: picture set", optV[O_PRESET][p]); opt_say(b);
        } else {
            if (k == 1) opt[i] = (u8)CLAMP(opt[i] + d, 0, n - 1);     // (a slider stops at its ends)
            else opt[i] = (u8)((opt[i] + d + n) % n);
            if (i <= O_PRESET_LAST) opt[O_PRESET] = 0;
            if (i == O_CAMH) { static const s16 ph[4] = { 330, 520, 680, 940 }; cam_pitch = ph[opt[O_CAMH] & 3]; }
            if (i == O_CAM) fp_pitch = 0;
            if (i == O_TITLEMUS && opt_back == ST_MENU) { if (opt[O_TITLEMUS]) audio_jukebox_play(0); else audio_jukebox_stop(); }
            if (i == O_GAMEMUS && opt_back != ST_MENU) { if (opt[O_GAMEMUS]) audio_jukebox_next(); else audio_jukebox_stop(); }
        }
        if (opt[i] != was || i == O_PRESET) { opts_apply(); opt_live = 3; if (i == O_SFX || i == O_MASTER) audio_voice(VOICE_YAHOO); else audio_ui(k == 1 ? 0 : 5); }
        else audio_ui(4);   // (a slider at its end)
        if (i == O_REALTIME && opt[i] && !sim_rt_now()) rts_open(ST_OPTS, 0);   // (no clock chip: SET CLOCK)
    }
    if (PRESSED(PAD_CIRCLE) || PRESSED(PAD_START) || PRESSED(PAD_TRIANGLE)) { state = opt_back; opt_selp[opt_tab] = opt_sel; audio_ui(3); }
}
static void opts_draw(void) {
    int live = opt_live > 0; if (opt_live > 0) opt_live--;
    if (opt_back == ST_MENU) { title_draw(); ui_dim(); } else menu_bg(live);
    int top = ui_window(8, 8, 304, 224, "OPTIONS", IC_GEAR);
    char vb[24];
    // the page's name on the header (where you are)
    { const char *pn = opt_tab < NOTAB ? optTabNm[opt_tab] : "DREAMCAST"; ui_badge(304 - ui_tw(1, pn) - 10, 12, pn, UI_WHITE, UI_BLUE2); }
    // the rail down the left (a gold dot on a page where something is not as it came)
#ifdef BORE_DC
    const int np = NOTAB + 1, rp = 17;
#else
    const int np = NOTAB, rp = 19;
#endif
    for (int t = 0; t < np; t++) {
        int y = top + 1 + t * rp, on = t == opt_tab, moved = 0;
        if (t < NOTAB) for (int r = 0; r < opt_rows(t); r++) { int q = optTab[t][r]; if (q < OA && q != O_PRESET && opt[q] != optDef[q]) moved = 1; }
        ui_round(14, y, 78, rp - 2, 5, on ? UI_RGB(70, 176, 238) : UI_RGB(238, 243, 249), on ? UI_BLUE2 : UI_RGB(224, 231, 240), 0);
        ui_icon_disc(24, y + (rp - 2) / 2, 12, t < NOTAB ? optTabIc[t] : IC_STAR, on ? UI_WHITE : UI_BLUE, on ? UI_BLUE : UI_WHITE);
        ui_text(34, y + (rp - 2) / 2 - 3, 1, t < NOTAB ? optTabNm[t] : "DREAMCAST", on ? UI_WHITE : UI_INK);
        if (moved) ui_disc(86, y + (rp - 2) / 2, 5, UI_RGB(236, 180, 40));
    }
    gfx_rect(97, top, 1, 176, 214, 222, 232, 0);
    gfx_rect(14, 211, 292, 1, 214, 222, 232, 0);
#ifdef BORE_DC
    if (opt_tab == NOTAB) { extern void dc_opts_draw(int top); dc_opts_draw(top); ui_hints(160, 215, "L1 R1 PAGE|O BACK|START CLOSE", 1); return; }
#endif
    { int i0 = optTab[opt_tab][opt_sel]; ui_hints(160, 215, i0 >= OA && i0 < OI ? "L1 R1 PAGE|X DO IT|O BACK|START CLOSE" : i0 >= OI ? "L1 R1 PAGE|O BACK|START CLOSE" : "L1 R1 PAGE|DPAD CHANGE|O BACK|START CLOSE", 1); }
    int nr = opt_rows(opt_tab), sc = opt_scr[opt_tab];
    for (int r = sc; r < nr && r < sc + OVIS; r++) {
        int i = optTab[opt_tab][r], sel = r == opt_sel, y = top + (r - sc) * 18, k = opt_kind(i);
        if (k == 5) { ui_section(104, y + 6, 190, optHeadNm[i - OH]); continue; }
        if (sel) { ui_round(100, y, 198, 17, 5, UI_RGB(226, 242, 254), UI_HILITE, 0); gfx_rect(100, y + 3, 2, 11, 38, 146, 222, 0); }
        const char *nm = k == 3 ? optActNm[i - OA] : k == 4 ? optInfoNm[i - OI] : optNm[i];
        u32 ink = sel ? UI_BLUE2 : UI_INK;
        if (k == 3 && i == OA_SAVE && (opt_back == ST_MENU || !life_started)) ink = UI_SOFT;
        if (k == 3 && i == OA_ALL && opt_ask == 1 && sel) nm = "PRESS X AGAIN TO RESET ALL";
        ui_text(108, y + 5, 1, nm, ink);
        if (k == 3) { if (i == OA_SAVE || i == OA_LOAD || i == OA_CLOCK || i == OA_HELP) ui_icon(286, y + 3, IC_PLAY, sel ? UI_BLUE : UI_LINE); continue; }
        if (k == 4) {
            if (i >= OI_B_TURN) ui_hints(292, y + 2, optInfoKey[i - OI_B_TURN], 2);
            else {
                const char *v = i == OI_VER ? "BORE 2" : i == OI_PORT ?
#ifdef BORE_DC
                    "DREAMCAST"
#else
                    "PS1"
#endif
                    : i == OI_MEM ? (ram8 ? "8 MB" : "2 MB") : i == OI_FPS ? (opt_fps0 > 0 ? (sprintf(vb, "%d FPS", opt_fps0), vb) : "NOT PLAYED YET") : (sprintf(vb, "VERSION %d", save_format()), vb);
                ui_text(292 - ui_tw(1, v), y + 5, 1, v, UI_BLUE2);
            }
            continue;
        }
        const char *v = opt_val(i, vb); int w = ui_tw(1, v);
        if (k == 2) ui_toggle(268, y + 3, opt[i], sel);
        else {
            ui_text(290 - w, y + 5, 1, v, UI_BLUE2);
            if (k == 1) { int sx = 108 + ui_tw(1, nm) + 10; ui_slider(sx, y + 5, MAX(24, 290 - w - 10 - sx), opt[i], optN[i], sel); }
            else if (sel) { ui_text(290 - w - 9, y + 5, 1, "<", UI_BLUE); ui_text(293, y + 5, 1, ">", UI_BLUE); }
        }
    }
    ui_scrollbar(303, top, OVIS * 18, sc, OVIS, nr);
    // what the row does: a short plain line (or the news of a change)
    ui_round(100, top + 130, 206, 46, 6, UI_RGB(234, 240, 248), UI_RGB(224, 231, 240), 0);
    if (VSync(-1) < opt_toast_until) {
        ui_icon_disc(114, top + 153, 18, IC_TICK, UI_GREEN, UI_WHITE);
        ui_wrap(130, top + 149, 170, 2, opt_toast, UI_GOODT);
    } else {
        int i = optTab[opt_tab][opt_sel]; const char *bl = i >= OI ? optInfoBl[i - OI] : i >= OA ? optActBlurb[i - OA] : optBlurb[i]; char vb2[64];
        if (i == O_VIEW && opt_back != ST_MENU && opt[O_VIEW] > 0 && shed_lvl >= 4) bl = shed_lvl >= FSH ? "The speed helper cut the view here. Switch it off to see all." : "The speed helper simplified the view here. Switch it off to see all.";
        else if (i == O_VIEW && opt_back != ST_MENU) { int m = far_reach_m(); sprintf(vb2, m < 0 ? "Not drawn now: only the map round you." : "Drawn out to %d m here. A lower camera sees farther.", m); bl = vb2; }
        if (i == OA_SAVE && (opt_back == ST_MENU || !life_started)) bl = "Start a life first. Then you can save it.";
        ui_icon(106, top + 140, IC_HELP, UI_BLUE);
        ui_wrap(122, top + 136, 178, 4, bl, UI_INK);
    }
    { char b[24]; int rr = 0, tot = 0; for (int q = 0; q < nr; q++) if (!opt_head(optTab[opt_tab][q])) { tot++; if (q <= opt_sel) rr++; }
      sprintf(b, "%d OF %d", rr, tot); ui_text(14, top + 160, 1, b, UI_SOFT); }
    if (cheat_ask) {   // the first time: are you sure
        ui_dim(); ui_card(36, 70, 248, 100);
        ui_textc(160, 78, 2, "CHEAT TRAITS", UI_BADT);
        ui_wrapc(46, 98, 228, 4, "THESE TRAITS ARE FAR TOO STRONG. WHILE ONE IS ACTIVE, NO MEDALS, HIGH SCORES OR AWARDS ARE GIVEN. SWITCH THEM ON?", UI_INK);
        ui_hints(160, 148, "X YES, SWITCH ON|O NO", 1);
    }
}

// ---- SET CLOCK (REAL TIME on a PlayStation, which has no clock chip): CLOCK.OVL (src/clock_ui.c) asks the time and the date
static int rts_back;
COLD static void rts_open(int back, int ask) {
    if ((ovl = ovl_load("CLOCK.OVL"))) { ovl->open(ask); rts_back = back; state = ST_RTSET; }   // (it cannot be read: the game clock runs as usual until it is set)
}
#ifdef AUTO_RT
static void rt_test_tick(void) {   // (test builds: REAL TIME on, the clock set to AUTO_RT minutes since 2000; AUTO_RT_ASK: the load's question at frame 300)
    static int k; if (state != ST_LIFE || !life_started) return; k++;
    if (k == 30) { opt[O_REALTIME] = 1; opts_apply(); rt_base = AUTO_RT; rt_vb0 = VSync(-1); }
#ifdef AUTO_RT_ASK
    if (k == 300) { rt_base = 0; rts_open(ST_LIFE, 1); }
#endif
}
#endif

// ---- the memory card: SAVE GAME in the pause menu, CONTINUE on the title ----
static const char *save_msg;                                 // why the last load failed (the title shows it)
static void save_body(void) {
    sv_u32(world_seed()); sv_u8(bm_packed); sv_u8(bm_gen); // v56: retain the exact generator on re-save
    sv_u8(traffic_level); sv_u8(bm_land); sv_u8(bm_sea); sv_u8(bm_clim); sv_u8(bm_hills); sv_u8(bm_ncity); sv_u8(bm_ntown); sv_u8(bm_nvil); sv_u8(bm_capsz); sv_u8(pop_people); sv_u8(pop_famsize); sv_u8(isl_size); sv_u8(isl_wild); sv_u8(isl_jungle); sv_u8(isl_rocks);   // (CREATE A WORLD's dials: version 7)
    { int n = 0; for (int i = 0; i < BM_NSET_MAX; i++) if (bm_renamed(i)[0]) n++;   // (the towns renamed)
      sv_u8(n); for (int i = 0; i < BM_NSET_MAX; i++) if (bm_renamed(i)[0]) { sv_u8(i); sv_str(bm_renamed(i), 17); } }
    sv_u8(sim_season_lock); sv_u8(sim_seasons_on); ovr_save();   // (version 37: the neighborhood editor's changes, and the held season)
    sv_n(opt, O_N);
    sv_u8(home_city); sv_u16(home_bx); sv_u16(home_by); sv_u32((u32)home_paid); prop_save();   // (version 42: the properties)
    sim_save(); world_save(!home_city); pop_save(); isl_save();
    story_save();
    farm_save();   // (version 43: FARM LIFE deeper: the animals, the stand)
    sv_u32(rt_last);   // (version 44: REAL TIME: the real minute the clock was at)
    citizens_save();   // (version 53: the crowd townies who moved in: the same townies come back from the world seed, so the ones in your house are not in town too)
    legacy_archive_write(&legacy_origin); // appended v58/v59; ordinary v57 remains unchanged
}
static void load_body(void) {
    u32 seed = ld_u32();
    if (save_ver >= 3) { bm_packed = ld_u8(); bm_gen = save_ver >= 56 ? ld_u8() : save_ver >= 55 ? 8 : save_ver >= 54 ? 7 : save_ver >= 38 ? 6 : save_ver >= 31 ? 5 : save_ver >= 17 ? 4 : 3; bm_gen=CLAMP(bm_gen,2,BM_GEN_CURRENT); wo_name_for(seed); } else { bm_packed = 1; bm_gen = 2; bm_cap_name[0] = 0; }   // (a save from before the TOWNS option: its world as it was made)
    bm_dials_default(); isl_dials_default(); pop_people = 3; pop_famsize = 1; traffic_level = 2;
    traffic_level = 2; if (save_ver >= 19) traffic_level = ld_u8() % 5;
    if (save_ver >= 7) { bm_land = ld_u8() % BL_N; bm_sea = ld_u8() % 5; bm_clim = ld_u8() % 5; bm_hills = ld_u8() % 5;
        if (save_ver >= 8) { bm_ncity = ld_u8() % (BM_MAXCITY + 1); bm_ntown = ld_u8() % (BM_MAXTOWN + 1); bm_nvil = ld_u8() % (BM_MAXVIL + 1); bm_capsz = ld_u8() % 6; pop_people = ld_u8() % 6; pop_famsize = ld_u8() % 4; if (save_ver < 9) bm_capsz = bm_capsz == 0 ? 1 : bm_capsz == 1 ? 2 : 4; }   // (version 8: capital SMALL NORMAL HUGE)
        else { static const u8 c7[4] = { 0, 1, 2, 3 }, t7[4] = { 2, 4, 6, 8 }, v7[4] = { 4, 8, 12, 12 }; int t = ld_u8() % 4; bm_ncity = c7[t]; bm_ntown = t7[t]; bm_nvil = v7[t]; }   // (version 7: one TOWNS dial)
        isl_size = ld_u8() % (save_ver >= 37 ? 5 : 3); if (save_ver < 37) isl_size++; isl_wild = ld_u8() % 3; isl_jungle = ld_u8() % 3; isl_rocks = ld_u8() % 3; }
    bm_rename_clear();
    if (save_ver >= 4) { int n = ld_u8(); for (int k = 0; k < n; k++) { int i = ld_u8(); char nm[18]; ld_str(nm, 17); bm_rename(i, nm); } }
    sim_season_lock = 0; sim_seasons_on = 1; bm_ovr_clear();
    if (save_ver >= 37) { sim_season_lock = ld_u8() % 5; sim_seasons_on = ld_u8() & 1; ovr_load(); }
    { int o_n = save_ver >= 50 ? O_N : save_ver >= 49 ? O_N_V49 : save_ver >= 44 ? O_N_V48 : save_ver >= 41 ? O_N_V43 : save_ver >= 21 ? O_N_V40 : save_ver >= 19 ? O_N_V40 - 1 : O_N_V40 - 2; ld_n(opt, save_ver >= 16 ? o_n : save_ver >= 15 ? o_n - 1 : save_ver >= 14 ? o_n - 6 : save_ver >= 11 ? o_n - 7 : o_n - 8); } if (save_ver < 19) opt[O_TRAF] = 0; if (save_ver < 21) opt[O_GOTCHI] = 0; if (save_ver < 16) opt[O_WIDE] = 0; if (save_ver < 11) opt[O_ALONE] = 1; if (save_ver < 14) opt[O_GHOSTS] = 1;
    if (save_ver < 41) { static const u8 mm[4] = { 0, 3, 6, 10 }; for (int k = O_MASTER; k < O_N; k++) opt[k] = optDef[k]; opt[O_MUSICV] = mm[opt[O_MUSIC] & 3]; }   // (version 41: the AUDIO and GAME pages; an older save's music level becomes a slider)
    if (save_ver < 44) opt[O_REALTIME] = 0;
    if (save_ver < 50) opt[O_CHEAT] = 0;
    if (save_ver < 49) opt[O_TEXT] = 0;   // (version 49: TEXT LOOK: the friendly type)
    if (save_ver < 15) { opt[O_AGGRO] = 2; opt[O_AGWHO] = 0; opt[O_RAGE] = 0; opt[O_RAGEWHO] = 1; opt[O_PEACE] = 1; } opts_apply();   // (YOUR BORE ALONE came with version 11)
    loading("LOADING YOUR GAME", 30);
    bm_new(seed); world_new_seed(seed);
    { u32 sb; void *sc = crowd_scratch(&sb); pop_new(seed, sc, sb); }
    far_new_world();
    world_reset_all(); home_reset(); isl_reset();
    for (int i = 0; i < nsims; i++) look_release(&sims[i].bore);
    sim_init();
    home_city = ld_u8(); home_bx = (s16)ld_u16(); home_by = (s16)ld_u16(); home_paid = (int)ld_u32(); prop_load();
    sim_load(&edit); world_load(); pop_load(); isl_load();
    if (save_ver >= 5) story_load(); else story_reset();
    if (save_ver >= 43) farm_load();   // (older: the animals content, nothing sold yet)
    if (save_ver >= 44) rt_last = ld_u32();
    int legacy_prefix=save_ver>=53?citizens_load():0;
    legacy_archive_read_tail(&legacy_origin,save_ver,legacy_prefix);
}
static int save_game(int slot) {
    loading("SAVING YOUR GAME", 50);
    SaveInfo in; memset(&in, 0, sizeof in);
    strncpy(in.name, sims[player].bore.last, NAME_LEN - 1); in.day = (u16)day_count; in.nsims = (u8)nsims; in.zone = (u8)world_zone; in.cash = (s32)cash;
    in.order = life_save_order + 1;
    save_set_info(&in);
    int version=legacy_archive_version(&legacy_origin);
    if (save_write_version(slot, save_body, version)) { life_slot = slot; life_save_order = in.order; life_save_info = in; sim_note("WORLD SAVED"); audio_voice(VOICE_WIN); return 1; }
    sim_note(save_error()); audio_voice(VOICE_NAH); return 0;
}
static int load_game(int slot) {   // 1: the saved life is up and running
    loading("LOADING YOUR GAME", 10);
    life_started = 0;
    if (!save_read(slot, load_body)) { save_msg = save_error(); return 0; }
    world_place();
    citizens_init();
    if (world_zone != ZONE_HOME) citizens_enter(world_zone);
    if (world_zone == ZONE_CITY) far_reset();
    life_started = 1; save_msg = 0; life_slot = slot; nh_pending = mode_pending = 0;
    memset(&life_save_info, 0, sizeof life_save_info);
    save_info(slot, &life_save_info);
    cam_yaw = 2600; cam_pitch = 640; cam_dist = 1500; frame = 0;
    sim_note("WELCOME BACK");
    game_music_check();
    rts_pending = sim_rt && !sim_rt_now();   // (REAL TIME with no clock set since the console came on: IS IT STILL ...?)
    return 1;
}
// The three lives share a library, but each has its own save file.
enum { SLOT_LOAD, SLOT_SAVE, SLOT_SAVE_TITLE, SLOT_WORLDS };
static int slot_ask;   // 1: X again replaces the save in that slot, 2: SQUARE again deletes it
static int slot_save, slot_sel, slot_back, slot_have[SAVE_SLOTS], slot_card, title_saved; static SaveInfo slot_in[SAVE_SLOTS];
static int slots_scan(void) {
#ifdef BORE_DC
    loading("LOOKING AT THE VMU", 50);
#else
    loading("LOOKING AT THE MEMORY CARD", 50);
#endif
    int latest = -1;
    mcard_dir_keep = 0;
    for (int i = 0; i < SAVE_SLOTS; i++) {
        int ok = save_info(i, &slot_in[i]);
        slot_have[i] = ok ? 1 : mcard_last_err == MC_NOFILE ? 0 : -1;
        if (ok && (latest < 0 || (s32)(slot_in[i].order - slot_in[latest].order) > 0)) latest = i;
        mcard_dir_keep = 1;
    }
    mcard_dir_keep = 0;
    slot_card = mcard_present();
    title_saved = latest >= 0;
    life_save_order = latest < 0 ? 0 : slot_in[latest].order;
    return latest;
}
static int slot_writable(int slot) {
    return !slot_have[slot] || (slot == life_slot && slot_have[slot] == 1 &&
           !memcmp(&life_save_info, &slot_in[slot], sizeof life_save_info));
}
static void slots_open(int mode, int back) {
    int latest = slots_scan();
    slot_save = mode; slot_back = back; save_msg = 0; slot_ask = 0;
    slot_sel = life_slot >= 0 && (mode != SLOT_LOAD || slot_have[life_slot] == 1) ? life_slot : latest >= 0 ? latest : 0;
    if (life_slot < 0 && (mode == SLOT_SAVE || mode == SLOT_SAVE_TITLE)) {
        for (int i = 0; i < SAVE_SLOTS; i++) if (!slot_have[i]) { slot_sel = i; break; }
    }
    if (mode == SLOT_LOAD && back == ST_MENU) {
        if (latest >= 0) {
            slot_sel = latest;
            if (load_game(latest)) { state = ST_LIFE; return; }
        } else if (slot_card) save_msg = "NO SAVED LIFE YET";
    }
    if (mode == SLOT_SAVE_TITLE && life_slot >= 0 && slot_card && slot_writable(life_slot)) {
        if (save_game(life_slot)) { pause_quit(); return; }
        save_msg = save_error();
    }
    state = ST_SLOTS;
}
static void slots_update(void) {
    if (NAVP(PAD_UP)) { slot_sel = (slot_sel + SAVE_SLOTS - 1) % SAVE_SLOTS; slot_ask = 0; save_msg = 0; }
    if (NAVP(PAD_DOWN)) { slot_sel = (slot_sel + 1) % SAVE_SLOTS; slot_ask = 0; save_msg = 0; }
    if (PRESSED(PAD_CIRCLE)) { if (slot_ask) { slot_ask = 0; return; } state = slot_back; return; }
    if (PRESSED(PAD_SQUARE) && slot_card && slot_have[slot_sel]) {   // delete: SQUARE, then SQUARE again
        if (slot_ask != 2) { slot_ask = 2; audio_voice(VOICE_NAH); return; }
        slot_ask = 0; loading("DELETING THE SAVE", 50);
        if (save_delete(slot_sel)) { slots_scan(); save_msg = "SAVE DELETED"; } else save_msg = save_error();
        return;
    }
    if (!PRESSED(PAD_CROSS)) return;
    if (slot_save == SLOT_WORLDS && !slot_card) { new_life_slot = -1; mode_open(); return; }
#ifdef BORE_DC
    if (!slot_card) { save_msg = "NO VMU IN CONTROLLER A"; audio_voice(VOICE_NAH); slot_card = mcard_present(); return; }
#else
    if (!slot_card) { save_msg = "NO MEMORY CARD IN SLOT 1"; audio_voice(VOICE_NAH); slot_card = mcard_present(); return; }
#endif
    if (slot_save == SLOT_SAVE || slot_save == SLOT_SAVE_TITLE) {
        if (!slot_writable(slot_sel) && slot_ask != 1) { slot_ask = 1; return; }
        slot_ask = 0;
        if (save_game(slot_sel)) { if (slot_save == SLOT_SAVE_TITLE) pause_quit(); else state = ST_LIFE; }
        else save_msg = save_error();
        return;
    }
    slot_ask = 0;
    if (slot_save == SLOT_WORLDS && !slot_have[slot_sel]) { new_life_slot = slot_sel; mode_open(); return; }
    if (slot_have[slot_sel] != 1) { save_msg = "NO READABLE LIFE HERE"; audio_voice(VOICE_NAH); return; }
    if (load_game(slot_sel)) state = ST_LIFE;
    else { audio_voice(VOICE_NAH); state = ST_SLOTS; if (!life_started) slot_back = ST_MENU; }
}
static void slots_draw(void) {
    if (slot_back == ST_MENU || (slot_back == ST_OPTS && opt_back == ST_MENU)) title_draw(); else menu_bg(0);
    int saving = slot_save == SLOT_SAVE || slot_save == SLOT_SAVE_TITLE;
    int top = ui_window(40, 40, 240, 152, saving ? "SAVE WORLD" : "WORLDS", IC_BOOK);
    for (int i = 0; i < SAVE_SLOTS; i++) {
        int y = top + 4 + i * 30; char t[40], u[40];
        ui_round(48, y, 224, 26, 4, i == slot_sel ? UI_HILITE : UI_PANEL, i == slot_sel ? UI_HILITE : UI_PANEL, 0);
        if (slot_have[i] == 1) { sprintf(t, "WORLD %d  %s", i + 1, slot_in[i].name); sprintf(u, "DAY %d   %d BORES   $%d", slot_in[i].day + 1, slot_in[i].nsims, (int)slot_in[i].cash); }
        else { sprintf(t, "WORLD %d", i + 1); strcpy(u, slot_card && slot_have[i] ? "SAVE UNAVAILABLE" : "EMPTY WORLD"); }
        ui_text(56, y + 3, 1, t, UI_INK); ui_text(56, y + 14, 1, u, UI_SOFT);
    }
#ifdef BORE_DC
    const char *m = slot_ask == 1 ? "REPLACE THIS SAVE? X AGAIN TO REPLACE" : slot_ask == 2 ? "DELETE THIS SAVE? SQUARE AGAIN" : save_msg ? save_msg : !slot_card ? "NO VMU IN CONTROLLER A" : "";
#else
    const char *m = slot_ask == 1 ? "REPLACE THIS SAVE? X AGAIN TO REPLACE" : slot_ask == 2 ? "DELETE THIS SAVE? SQUARE AGAIN" : save_msg ? save_msg : !slot_card ? "NO MEMORY CARD IN SLOT 1" : "";
#endif
    ui_textc(160, top + 98, 1, m, slot_ask || (save_msg && strcmp(save_msg, "SAVE DELETED")) || !slot_card ? UI_BADT : UI_SOFT);
    ui_hints(160, top + 112, slot_ask ? (slot_ask == 1 ? "X REPLACE|O NO" : "SQ DELETE|O NO") :
             saving ? "X SAVE|O BACK" : slot_have[slot_sel] == 1 ? "X PLAY|SQ DELETE|O BACK" :
             slot_card && slot_have[slot_sel] < 0 ? "SQ DELETE|O BACK" : slot_save == SLOT_WORLDS ? "X CREATE|O BACK" : "O BACK", 1);
}
#ifdef AUTO_STREAM
static void stream_tick(void) {   // (test builds: a streamed song from the first second of a life, for an audio capture)
    static int t0 = -1; if (t0 < 0) { if (state != ST_LIFE || !life_started || frame < 30) return; t0 = VSync(-1); audio_jukebox_play(AUTO_STREAM); }
}
#endif
#ifdef AUTO_STORY
int dbg_story[40]; int tst_trace; int tst_on, tst_wx, tst_wz, tst_held, tst_pr;   // (test builds) SKATE LIFE by itself: a taxi to the skate plaza, then the board at a ramp from each side
static void story_test_tick(void) {
    extern int dbg_air_max, dbg_tricks, story_dbg(int k); extern int on_board;
    static int t0 = -1, k, rx = -1, ry, att;
#ifndef STORY_SKIP
    if (state == ST_SCARD) { story_card_shown(); state = ST_LIFE; }
#else
    { static int ct; if (state == ST_SCARD) { if (++ct == 150) { ct = 0; story_card_shown(); if (!story_card()) state = ST_LIFE; } } }
#endif
    if (t0 < 0) { if (state != ST_LIFE || !life_started || frame < 30) return; t0 = VSync(-1); }
    int t = VSync(-1) - t0; Sim *s = &sims[player];
#ifdef AUTO_SKATE
    {   // (the skate plaza from four sides, close: how the ramps, the rails and the boxes look; then AUTO_SKATE's own runs)
        static int g, lx, ly, pbx, pby;
        if (g == 0 && t >= 60) { g = 1; story_taxi(); }
        if (g >= 2) { lx = (pbx - world_wbx) * BM_BLK + BM_LOT0; ly = (pby - world_wby) * BM_BLK + BM_LOT0; }   // (the plaza where it is now: the window moves as you ride)
        if (g == 1 && t >= 200) { g = 2; pbx = world_wbx + sim_tile_x(s) / BM_BLK; pby = world_wby + sim_tile_y(s) / BM_BLK; lx = (pbx - world_wbx) * BM_BLK + BM_LOT0; ly = (pby - world_wby) * BM_BLK + BM_LOT0;
            sim_player_cancel_sim(s); s->x = (lx + 6) * TILE + TILE / 2; s->z = -((ly + 6) * TILE + TILE / 2); }
        if (g == 2) { int v = (t - 200) / 120; if (v > 1) { g = 3; } else { cam_yaw = (v & 3) * 1024 + 300; cam_pitch = 520; cam_dist = 2600; } }
#ifdef AUTO_POSE
        if (g == 3) {   // (the poses, held still, from the side and from the front)
            extern void skate_dbg_pose(int n); extern int tst_on; tst_on = 1; { extern int tst_wx, tst_wz; tst_wx = tst_wz = 0; }
            static int ph = -1; int p_ = (t - 440) / 80;
            if (p_ >= 20) { skate_dbg_pose(-1); return; }
            if (p_ != ph) { ph = p_; if (!on_board) { has_board = 1; sim_player_cancel(); }
                s->x = (lx + 3) * TILE + TILE / 2; s->z = -((ly + 7) * TILE + TILE / 2); s->yaw = 1024; skate_on(s); skate_dbg_pose(p_ % 10); { static const char *const nm[10] = { "RIDING", "WOUND UP", "TUCK", "INDY", "NOSEGRAB", "MANUAL", "GRIND", "PUSH", "KICKFLIP", "IMPOSSIBLE" }; sim_note(nm[p_ % 10]); }
                if (p_ % 10 == 2 || p_ % 10 == 3 || p_ % 10 == 4 || p_ % 10 == 8 || p_ % 10 == 9) board_lift = 120; }
            cam_yaw = p_ < 10 ? 1024 + 300 : 3072 - 300; cam_pitch = 240; cam_dist = 700;
            return;
        }
#endif
        if (g == 3) {   // the runs: each puts you somewhere in the plaza on the board, then a script of stick and buttons
            extern int tst_on, tst_wx, tst_wz, tst_held, tst_pr, skate_dbgv[12]; static int run = -1, rt;
            static const struct { s8 x, y; s16 yaw; } at[6] = { { 0, 10, 1024 }, { 0, 5, 1024 }, { 0, 8, 1024 }, { 1, 3, 1024 }, { 1, 7, 1024 }, { 1, 10, 1024 } };
            int r_ = (t - 440) / 300; if (r_ > 5) { tst_on = 0; dbg_story[19] = t; return; }
            if (r_ != run) { run = r_; rt = 0; tst_on = 1; tst_held = 0;
                if (lx < 0 || ly < 0 || lx + 13 > MW || ly + 13 > MH) { taxi_to_block(pbx, pby, 6, 10, "TEST"); lx = (pbx - world_wbx) * BM_BLK + BM_LOT0; ly = (pby - world_wby) * BM_BLK + BM_LOT0; }
                if (!on_board) { has_board = 1; sim_player_cancel(); }
                sim_player_cancel_sim(s); s->x = (lx + at[run].x) * TILE + TILE / 2; s->z = -((ly + at[run].y) * TILE + TILE / 2); s->yaw = at[run].yaw; skate_on(s); { extern void skate_dbg_speed(int v); skate_dbg_speed(22); }
                { extern int skate_ev[], skate_nev; if (skate_nev < 128) { int *e_ = &skate_ev[skate_nev++ * 4]; e_[0] = 100 + run; e_[1] = s->x; e_[2] = s->z; e_[3] = lx; } }
                cam_yaw = (2048 - at[run].yaw + 4096 + 700) & 4095; cam_pitch = 380; cam_dist = 900; }
            rt++; tst_trace = run == 0;
            int yw = at[run].yaw; tst_wx = (isin(yw) * 4096) >> 12; tst_wz = -((icos(yw) * 4096) >> 12);
            tst_held = 0;
            switch (run) {
                case 0: if (rt > 8 && rt < 18) tst_held = SKB_X; if (rt == 21) tst_pr = SKB_SQ; break;   // an ollie and a kickflip, then up the quarter pipe with a 180
                case 1: break;                                                                                                       // over the manual pad, the kicker, onto the funbox
                case 2: break;                                                                                                       // north: the launch ramp, then the quarter pipe (vert)
                case 3: if (rt == 5) tst_pr = SKB_TRI; break;                                                                       // a grind along the rail
                case 4: if (rt == 8) tst_pr = SKB_SQ; break;                                                                        // a manual
                case 5: if (rt > 4 && rt < 14) tst_held = SKB_X; if (rt == 17) tst_pr = SKB_O; if (rt > 17 && rt < 34) tst_held = SKB_O; break;   // a grab
            }
            { int *o = &dbg_story[run * 6]; o[0] = skate_dbgv[0]; o[1] = skate_dbgv[9]; o[2] = skate_dbgv[10]; o[3] = skate_dbgv[11]; o[4] = skate_dbgv[8] & 255; o[5] = skate_dbgv[1]; }
            dbg_story[36] = skate_dbgv[7]; dbg_story[37] = skate_dbgv[2]; dbg_story[38] = (int)skate_score; dbg_story[39] = skate_dbgv[3];
        }
        return;
    }
#endif
#ifdef AUTO_GUEST
    {   // (BEST FRIENDS chapter 4: a party at home, then a taxi to a town square)
        extern void story_dbg_ch(int ch); static int g;
        if (g == 0 && t >= 100) { g = 1; story_dbg_ch(3); }
        if (g == 1 && t >= 200) { g = 2; throw_party(); dbg_story[0] = story_dbg(0); }
        if (g == 2 && t >= 400) { g = 3; dbg_story[1] = story_dbg(0); story_taxi(); }
        if (g == 3 && t >= 700) { g = 4; dbg_story[2] = story_dbg(0); }
        dbg_story[14] = story_ch; dbg_story[15] = story_dbg(0); dbg_story[19] = t; return;
    }
#endif
#ifdef AUTO_SOCIAL
    {   // (SECOND CHANCE: chats with VAL in a loop, skipping the chapter that needs a fight; the places by taxi)
        extern void story_dbg_ch(int ch); static int nx = 120, nt = 600, ns;
        if (story_ch == 1) story_dbg_ch(2);
        if (t >= nt) { nt = t + 700; int l; if (story_place(&l)) story_taxi(); }
        if (t >= nx && nsims > 1 && state == ST_LIFE) { nx = t + 90; Sim *o = &sims[1];
            sim_player_cancel_sim(s); sim_player_cancel_sim(o); o->x = s->x + TILE; o->z = s->z; o->path_n = 0; s->yaw = 1024; o->yaw = 3072;
            char opt[8][24]; int n = sim_pie_open(opt), pick = -1;
            { static const char *const want[4] = { "GO STEADY", "FLIRT", "HUG", "JOKE" }; int r = ns++ % 3;
              for (int i = 0; i < n; i++) if (!strcmp(opt[i], want[0])) pick = i;
              for (int k2 = 0; k2 < 3 && pick < 0; k2++) for (int i = 0; i < n; i++) if (!strcmp(opt[i], want[1 + (r + k2) % 3])) pick = i; }
            if (pick >= 0) sim_pie_do(pick);
            dbg_story[6] = n; dbg_story[7] = pick; dbg_story[8] = s->rel[1]; dbg_story[9] = story_dbg(5); dbg_story[10] = s->partner == o->uid; dbg_story[11]++; }
        dbg_story[14] = story_ch; dbg_story[15] = story_dbg(0); dbg_story[19] = t; return;
    }
#endif
    if (k == 0 && t >= 60) { k++; story_taxi(); dbg_story[0] = world_zone; }
    if (k == 1 && t >= 200) { k++; int px = sim_tile_x(s), py = sim_tile_y(s), bd = 999;
        for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) { char c = world_at(x, y); if (c == '9' || c == '5' || c == '1') { int d = ABS(x - px) + ABS(y - py); if (d < bd) { bd = d; rx = x; ry = y; } } }
        dbg_story[1] = rx; dbg_story[2] = ry; dbg_story[3] = bd; dbg_story[4] = story_dbg(0); }
    if (k == 2 && rx >= 0 && t >= 240 + att * 200 && att < 8) {   // a run at the ramp from one side
        static const s8 dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 }; int d = att & 3, dist = att < 4 ? 4 : 6;
        { int px = sim_tile_x(s), py = sim_tile_y(s), bd = 999; for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) { char c = world_at(x, y); if (c == '9' || c == '5' || c == '1') { int dd = ABS(x - px) + ABS(y - py); if (dd < bd) { bd = dd; rx = x; ry = y; } } } }
        int sx = rx - dx[d] * dist, sy = ry - dy[d] * dist;
        dbg_story[20 + (att & 3)] = world_walkable(sx, sy) * 1000 + world_at(sx, sy);
        if (world_walkable(sx, sy)) { sim_player_cancel_sim(s); s->x = sx * TILE + TILE / 2; s->z = -(sy * TILE + TILE / 2); s->yaw = 0; if (!on_board) sim_player_cancel(); }
        att++;
    }
    if (k == 2 && att > 0 && att <= 8) { static const s8 dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 }; int d = (att - 1) & 3; sim_player_move(dx[d] * 4096, -dy[d] * 4096, 1);
        dbg_story[5 + ((att - 1) & 7)] = dbg_air_max * 100 + dbg_tricks; }
    dbg_story[14] = story_ch; dbg_story[15] = story_dbg(0); dbg_story[16] = story_dbg(1); dbg_story[17] = story_dbg(2) * 100 + story_dbg(4); dbg_story[18] = on_board; dbg_story[19] = t;
}
#endif
#if defined(AUTO_SAVE) || defined(AUTO_CELLS)
int dbg_cells[6];
#endif
#ifdef AUTO_SAVE
int dbg_opt[2], dbg_sv[16], dbg_st[8];   // (test builds) before / after a save and a load: the zone, the tent, the bench, the hut's walls, the player's action, food; then the long-life save's size
static void save_tick(void) {
    extern int sim_debug_goto(char c, int lot); extern u32 save_last_bytes;
    static int t0 = -1, k;
    if (t0 < 0) { if (state != ST_LIFE || !life_started || frame < 30) return; t0 = VSync(-1); clock_min = 22 * 60;
        { Bore *b = crowd_temp_bore();   // (how many cells a Bore needs: the most, and the most that show)
          for (int r = 0; r < 200; r++) { memset(b, 0, sizeof *b); look_default(b); b->stage = (u8)(r % 5); look_random(b); if (r & 1) for (int q = 0; q < LK_COUNT; q++) if (look_allowed(b, q, b->look[q] + 3)) b->look[q] += 3; look_build(b);
            int vis = 0; for (int i = 0; i < b->ncell; i++) if ((b->cell[i].hide & 63) != 63) vis++;
            if (b->ncell > dbg_cells[0]) dbg_cells[0] = b->ncell; if (vis > dbg_cells[1]) dbg_cells[1] = vis; dbg_cells[2] += b->ncell; dbg_cells[3] += vis; } }
        travel_go(ZONE_ISLAND); }
    int t = VSync(-1) - t0;
    if (k == 0 && t >= 60) { k++; isl_wood = isl_stone = isl_leaves = 40; isl_food = 7; isl_make(4); isl_make(0); isl_make(1); }
    if (k == 1 && t >= 120) { k++; sims[player].need[N_REST] = 10 << 10; dbg_sv[14] = sim_debug_goto('z', -1); dbg_sv[15] = sim_player_interact(); }
    if (k == 2 && t >= 300) { k++; dbg_sv[0] = world_zone; dbg_sv[1] = world_count('z'); dbg_sv[2] = world_count('%'); dbg_sv[3] = world_count('W'); dbg_sv[4] = sims[player].action; dbg_sv[5] = isl_food;
                              story_id = STY_SKATE; story_ch = 2; opt[O_MASTER] = 5; opt[O_MUSICV] = 7; opt[O_NEEDS] = 3; opt[O_SPEED] = 0; opt[O_CLOCK] = 1; save_game(0); story_reset();   // (and a story: it must come back; and the options)
                              opt[O_MASTER] = 1; opt[O_MUSICV] = 1; opt[O_NEEDS] = 1; opt[O_SPEED] = 1; opt[O_CLOCK] = 0; }
    if (k == 3 && t >= 400) { k++; if (load_game(0)) state = ST_LIFE; }
    if (k == 4 && t >= 460) { k++; dbg_opt[0] = opt[O_MASTER] | opt[O_MUSICV] << 8 | opt[O_NEEDS] << 16 | opt[O_SPEED] << 20 | opt[O_CLOCK] << 24; dbg_opt[1] = O_N; dbg_sv[8] = world_zone; dbg_sv[9] = world_count('z'); dbg_sv[10] = world_count('%'); dbg_sv[11] = world_count('W'); dbg_sv[12] = sims[player].action; dbg_sv[13] = isl_food; dbg_sv[6] = (int)save_last_bytes; dbg_sv[14] = story_id * 10 + story_ch; }
    { static int played; if (k == 5 && t >= 600 && !played) { extern int audio_dbg_song(void); played = 1; audio_jukebox_play(7); dbg_cells[2] = audio_dbg_song(); } }   // (the biggest song: it must still fit)
    { static int sp; extern int audio_dbg_stream(int k); extern int dbg_st[8];   // (a streamed song: it must keep coming off the disc)
      if (k == 6 && !sp) { sp = 1; audio_jukebox_play(33); dbg_st[0] = t; }
      if (sp) { dbg_st[1] = audio_dbg_stream(0); dbg_st[2] = audio_dbg_stream(1); dbg_st[3] = audio_dbg_stream(2); dbg_st[4] = audio_dbg_stream(3); dbg_st[5] = t; dbg_st[6] = audio_jukebox_current(); } }
    if (k == 5 && t >= 700) { k++; aging = 2; pop_aging = 1; for (int d = 0; d < 400; d++) pop_midnight(); save_game(1); dbg_sv[7] = (int)save_last_bytes; }
}
#endif
#ifdef AUTO_PROP
static int build_ok(int x, int y);
int dbg_prop[48];   // (test builds) properties: buy two, visit, build on them, go away and back, move into one, sell one, save and load, the screens
static int ap_find(int bx, int by, int *x, int *y, char want) {   // a tile of that block's lot holding want (window tiles); 0: none
    int wx = bx - world_wbx, wy = by - world_wby; if (wx < 0 || wy < 0 || wx >= 4 || wy >= 4) return 0;
    for (int j = BM_LOT0 + 1; j < BM_BLK - 1; j++) for (int i = BM_LOT0 + 1; i < BM_BLK - 1; i++) { int tx = wx * BM_BLK + i, ty = wy * BM_BLK + j;
        if (world_at(tx, ty) == want && (want != '.' || (world_at(tx + 1, ty) == '.' && world_at(tx, ty + 1) == '.' && world_at(tx - 1, ty) == '.' && world_at(tx, ty - 1) == '.'))) { *x = tx; *y = ty; return 1; } }
    return 0;
}
static int ap_signs(int bx, int by) { int wx = bx - world_wbx, wy = by - world_wby, n = 0; if (wx < 0 || wy < 0 || wx >= 4 || wy >= 4) return -1;
    for (int j = 0; j < BM_BLK; j++) for (int i = 0; i < BM_BLK; i++) n += world_at(wx * BM_BLK + i, wy * BM_BLK + j) == '8'; return n; }
static void prop_tick(void) {
    static int t0 = -1, k, pA[2], pE[2], pH[2], pB[2], ax, ay, ex, ey, ok; static long c0;
    if (t0 < 0) { if (state != ST_LIFE || !life_started || frame < 30 || world_zone != ZONE_CITY) return; t0 = VSync(-1); dbg_prop[39] = t0; cash = 200000; }
    int t = VSync(-1) - t0, x, y;
    #define AT(n) (k == (n) - 1 && t >= at_[(n) - 1] && (k = (n), 1))
    static const short at_[] = { 60, 200, 260, 400, 500, 600, 700, 760, 900, 960, 1060, 1200, 1260, 1400, 1460, 1520, 1600, 1800, 1950, 2100, 2250, 2400, 2600, 2700, 2800 };
    if (AT(1)) { HomeAd ad[16]; int n = home_list(world_wbx + 2, world_wby + 2, ad, 16), h = 0;
        for (int i = 0; i < n; i++) { int *d = ad[i].lot == LOT_EMPTY ? (pE[0] ? 0 : pE) : !h ? (h = 1, pH) : !pA[0] ? pA : !pB[0] ? pB : 0; if (d && !d[0]) { d[0] = ad[i].bx; d[1] = ad[i].by; } }
        dbg_prop[0] = n * 1000 + (pA[0] > 0) * 100 + (pE[0] > 0) * 10 + (pB[0] > 0); home_buy(pH[0], pH[1], HB_KEEP); dbg_prop[1] = home_city; }
    if (AT(2)) { c0 = cash; home_buy(pA[0], pA[1], HB_PROP); home_buy(pE[0], pE[1], HB_PROP); dbg_prop[2] = nprops; dbg_prop[3] = home_for_sale(pA[0], pA[1]) * 10 + home_for_sale(pE[0], pE[1]); dbg_prop[4] = (int)(c0 - cash); }
    if (AT(3)) prop_go(prop_find(pA[0], pA[1]));
    if (AT(4)) { dbg_prop[5] = prop_here(); dbg_prop[6] = ap_signs(pA[0], pA[1]);
        if (ap_find(pA[0], pA[1], &ax, &ay, '.')) { *world_cell(0, ax, ay) = 'N'; world_touched(); ax -= (pA[0] - world_wbx) * BM_BLK; ay -= (pA[1] - world_wby) * BM_BLK; dbg_prop[7] = 1; }
        dbg_prop[8] = build_ok(ax + (pA[0] - world_wbx) * BM_BLK, ay + (pA[1] - world_wby) * BM_BLK);
        dbg_prop[9] = -1; for (int j = 0; j < 4 && dbg_prop[9] < 0; j++) for (int i = 0; i < 4; i++) { int bx = world_wbx + i, by = world_wby + j; BInfo b; bm_block(bx, by, &b);
            if (prop_find(bx, by) < 0 && !(home_city && bx == home_bx && by == home_by) && b.set != 255) { dbg_prop[9] = build_ok(i * BM_BLK + 10, j * BM_BLK + 10); break; } } }
    if (AT(5)) taxi_to_block(pA[0] + 9, pA[1], -1, -1, "AWAY");
    if (AT(6)) prop_go(prop_find(pA[0], pA[1]));
    if (AT(7)) { int wx = pA[0] - world_wbx, wy = pA[1] - world_wby; dbg_prop[10] = world_at(wx * BM_BLK + ax, wy * BM_BLK + ay) == 'N'; dbg_prop[11] = ap_signs(pA[0], pA[1]); }
    if (AT(8)) prop_go(prop_find(pE[0], pE[1]));
    if (AT(9)) { dbg_prop[12] = ap_signs(pE[0], pE[1]);
        if (ap_find(pE[0], pE[1], &ex, &ey, '.')) { *world_cell(0, ex, ey) = 'N'; *world_cell(1, ex, ey) = 'N'; *world_floor_cell(1, ex, ey) = 1; world_touched();
            ex -= (pE[0] - world_wbx) * BM_BLK; ey -= (pE[1] - world_wby) * BM_BLK; dbg_prop[13] = 1; } }
    if (AT(10)) taxi_to_block(pE[0] - 9, pE[1], -1, -1, "AWAY");
    if (AT(11)) prop_go(prop_find(pE[0], pE[1]));
    if (AT(12)) { extern char world_at_l(int l, int mx, int my); int wx = pE[0] - world_wbx, wy = pE[1] - world_wby;
        dbg_prop[14] = world_at(wx * BM_BLK + ex, wy * BM_BLK + ey) == 'N'; dbg_prop[15] = world_at_l(1, wx * BM_BLK + ex, wy * BM_BLK + ey) == 'N'; }
    if (AT(13)) { prop_move_in(prop_find(pA[0], pA[1])); dbg_prop[16] = home_bx == pA[0] && home_by == pA[1]; dbg_prop[17] = nprops; dbg_prop[18] = prop_find(pH[0], pH[1]) >= 0; }
    if (AT(14)) { int wx = pA[0] - world_wbx, wy = pA[1] - world_wby; dbg_prop[19] = home_is_here(); dbg_prop[20] = world_at(wx * BM_BLK + ax, wy * BM_BLK + ay) == 'N'; dbg_prop[21] = ap_signs(pA[0], pA[1]); }
    if (AT(15)) { c0 = cash; int i = prop_find(pE[0], pE[1]), paid = props[i].paid; prop_sell(i); dbg_prop[22] = nprops; dbg_prop[23] = (int)(cash - c0) == paid; dbg_prop[24] = home_for_sale(pE[0], pE[1]); }
    if (AT(16)) { extern u32 save_last_bytes; dbg_prop[25] = save_game(0); dbg_prop[26] = (int)save_last_bytes; }
    if (AT(17)) { nprops = 0; dbg_prop[27] = load_game(0); if (dbg_prop[27]) state = ST_LIFE; }
    if (AT(18)) { dbg_prop[28] = nprops; dbg_prop[29] = nprops == 1 && props[0].bx == pH[0] && props[0].by == pH[1]; dbg_prop[30] = home_city && home_bx == pA[0] && home_by == pA[1]; home_go(); }
    if (AT(19)) { int wx = pA[0] - world_wbx, wy = pA[1] - world_wby; dbg_prop[31] = world_at(wx * BM_BLK + ax, wy * BM_BLK + ay) == 'N'; dbg_prop[32] = home_is_here(); }
    if (AT(20)) { homes_open(); hm_tab = 1; hm_sel = 1; }
    if (AT(21)) { hm_tab = 0; state = ST_HOMES; if (hm_n) buyask_open(hm_ad[0].bx, hm_ad[0].by); }
    if (AT(22)) { state = ST_LIFE; nhood_open(0); }
    if (AT(23)) { state = ST_LIFE; dbg_prop[33] = home_buy(pB[0], pB[1], HB_KEEP); }
    if (AT(24)) { dbg_prop[34] = nprops; dbg_prop[35] = prop_find(pA[0], pA[1]) >= 0; dbg_prop[36] = home_bx == pB[0] && home_by == pB[1]; }
    if (AT(25)) { prop_go(prop_find(pA[0], pA[1])); }
    if (k == 25 && t >= 2950) { int wx = pA[0] - world_wbx, wy = pA[1] - world_wby; dbg_prop[37] = world_at(wx * BM_BLK + ax, wy * BM_BLK + ay) == 'N'; dbg_prop[38] = prop_here(); k++; }
    if (k == 26 && t >= 3050) { k++; home_go(); }
    if (k == 27 && t >= 3200) { k++; if (ap_find(pB[0], pB[1], &ex, &ey, '.')) { *world_cell(1, ex, ey) = 'N'; *world_floor_cell(1, ex, ey) = 1; world_touched(); ex -= (pB[0] - world_wbx) * BM_BLK; ey -= (pB[1] - world_wby) * BM_BLK; dbg_prop[40] = 1; } }
    if (k == 28 && t >= 3260) { k++; taxi_to_block(pB[0] + 9, pB[1], -1, -1, "AWAY"); }
    if (k == 29 && t >= 3400) { k++; home_go(); }
    if (k == 30 && t >= 3550) { extern int world_dbg_oldsave(void); k++; int wx = pB[0] - world_wbx, wy = pB[1] - world_wby; dbg_prop[41] = world_at_l(1, wx * BM_BLK + ex, wy * BM_BLK + ey) == 'N'; dbg_prop[42] = world_dbg_oldsave();
                                dbg_prop[43] = world_at_l(1, wx * BM_BLK + ex, wy * BM_BLK + ey) == 'N'; }
    if (k == 31 && t >= 3700) { k++; dbg_prop[44] = nprops; map_t = -1; state = ST_MAP; }   // (the phone's map: the home and the properties on it)
    #undef AT
    (void)x; (void)y; (void)ok;
}
#endif
#ifdef AUTO_LE
static int le_pick(char opt[8][24], int n, const char *w) { int l = strlen(w); for (int i = 0; i < n; i++) if (!strncmp(opt[i], w, l)) { sim_pie_do(i); return 1; } return 0; }   // (test builds: X on the pie option that starts so)
int dbg_le[32], dbg_st[8]; char dbg_note[32];   // (test builds, with AUTO_CITY: lean checks. 1: a home and properties in three towns, then the phone's map)
static void le_tick(void) {
    static int t0 = -1, k;
    if (t0 < 0) { if (state != ST_LIFE || !life_started || frame < 30 || world_zone != ZONE_CITY) return; t0 = VSync(-1); }
    int t = VSync(-1) - t0;
#if AUTO_LE == 1
    if (k == 0 && t >= 60) { k++; HomeAd ad[4]; cash = 900000;
        for (int i = 0; i < 4 && i < bm_nset(); i++) { const Settle *st = bm_set(i); int n = home_list(st->x, st->y, ad, 4); if (n) dbg_le[i] = home_buy(ad[0].bx, ad[0].by, i ? HB_PROP : HB_KEEP); }
        dbg_le[4] = nprops; dbg_le[5] = home_city; }
    if (k == 1 && t >= 400) { k++; map_t = -1; state = ST_MAP; }
#elif AUTO_LE == 2
    {   // the AUDIO sliders: 8 stretches of 600 frames (run with DSWAV and compare their loudness): master, music, sound, a voice clip every 90 frames
        static const u8 seg[8][4] = { { 10, 10, 10, 1 }, { 5, 10, 10, 1 }, { 10, 3, 10, 0 }, { 10, 10, 10, 0 }, { 10, 0, 10, 1 }, { 10, 0, 4, 1 }, { 10, 0, 0, 1 }, { 0, 10, 10, 1 } };
        static int ap, rd, nv; int s = (t - 100) / 600, ph = (t - 100) % 600;   // (the loop can skip frames: every step is "once past", never "exactly at")
        if (t >= 100 && s < 8 && s == k) { k++; audio_jukebox_stop(); *(volatile u16 *)0x1F801D80 = *(volatile u16 *)0x1F801D82 = 0; dbg_le[s] = VSync(-1); }   // (a second of silence marks where each stretch starts)
        if (t >= 100 && s < 8 && ph >= 60 && ap == s) { ap++; opt[O_MASTER] = seg[s][0]; opt[O_MUSICV] = seg[s][1]; opt[O_SFX] = seg[s][2]; opts_apply(); audio_jukebox_play(1); nv = t + 30; }   // (the song from its start each time: the same notes)
        if (t >= 100 && s < 8 && seg[s][3] && ph >= 60 && t >= nv) { nv = t + 90; audio_voice(VOICE_YAHOO); }
        if (t >= 100 && s < 8 && ph >= 300 && rd == s) { rd++; dbg_le[10 + s] = *(volatile u16 *)0x1F801D80; dbg_le[18 + s] = *(volatile u16 *)0x1F801C00; }   // (the SPU's main volume, and voice 0's)
        dbg_le[8] = audio_jukebox_current(); dbg_le[9] = t;
    }
#elif AUTO_LE == 3
    {   // people who know you, in a life like a player's: a home in the capital; drinks bought for four people met out on the street till they are friends;
        // a walk round town past each of them (5 tiles off, out of doors: do they come over?); four days in a far town at full speed (do they phone?);
        // home again and the walk round town again. dbg_le: 0 bought, 1-4 the friends' liking, 9 drinks, 10/11 hellos set off / arrived on the first walk,
        // 12/13 on the second, 14 calls, 15 the day, 16 the step, 18-21 and 22-25 whether each friend was passed on each walk; dbg_note: the last call
        extern int citizens_dbg_walk_up(int slot, int want, int far), citizens_dbg_rel(int slot), citizens_dbg_pid(int slot), dbg_greet[4], dbg_kn[4]; extern char last_note[32];
        static int who = -1, nf, nt, g0, g1, d0, q; static int pid[4]; Sim *p = &sims[player]; char opt[8][24];
        for (int i = 0; i < N_ROOM; i++) p->need[i] = 100 << 10; alone_opt = 0;   // (your Bore stays where the test puts it)
        if (k == 0 && t >= 60) { k++; HomeAd ad[4]; cash = 900000; const Settle *st = bm_set(0); if (home_list(st->x, st->y, ad, 4)) dbg_le[0] = home_buy(ad[0].bx, ad[0].by, HB_KEEP); clock_min = 9 * 60; nt = t + 340; }
        if (k == 1 && t >= nt) { nt = t + 50;   // (a drink at a time: up to them, the pie menu, FRIENDLY..., BUY DRINK $10)
            if (who < 0 || citizens_dbg_rel(who) >= 42) { if (who >= 0) dbg_le[nf] = citizens_dbg_rel(who); who = nf < 4 ? citizens_dbg_walk_up(-1, 42, 0) : -1; if (who >= 0) pid[nf++] = citizens_dbg_pid(who); }
            else citizens_dbg_walk_up(who, 42, 0);
            if (who >= 0 && citizens_pie_open(opt)) for (int i = 0; i < 8; i++) if (!strcmp(opt[i], "FRIENDLY...") && citizens_pie_do(i)) { int n = citizens_pie_more(opt);
                for (int j = 0; j < n; j++) if (!strncmp(opt[j], "BUY DRINK", 9)) { citizens_pie_do(j); dbg_le[9]++; break; } break; }
            if (nf >= 4 && who < 0) { k++; q = 0; nt = t + 600; g0 = dbg_greet[0]; g1 = dbg_greet[1]; } }
        if ((k == 2 || k == 5) && t >= nt) {   // the walk round town: past each friend in turn
            if (q > 0) { extern int citizens_dbg_state(int slot); int sl = pop_per[pid[q - 1]].slot; dbg_st[(k == 2 ? 0 : 4) + q - 1] = sl == 255 ? -2 : citizens_dbg_state(sl); }
            if (q < 4) { int sl = pid[q] >= 0 ? pop_per[pid[q]].slot : 255; dbg_le[(k == 2 ? 18 : 22) + q] = sl == 255 ? -2 : citizens_dbg_walk_up(sl, 999, 5); if (k == 2) dbg_st[4 + q] = VSync(-1); q++; nt = t + 500; }
            else { dbg_le[k == 2 ? 10 : 12] = dbg_greet[0] - g0; dbg_le[k == 2 ? 11 : 13] = dbg_greet[1] - g1; k++;
                if (k == 3) { int far = 0, fd = -1; for (int i = 0; i < bm_nset(); i++) { const Settle *st = bm_set(i); int d = ABS(st->x - home_bx) + ABS(st->y - home_by); if (d > fd) { fd = d; far = i; } }
                              taxi_to_block(bm_set(far)->x, bm_set(far)->y, -1, -1, "AWAY"); sim_speed = 3; d0 = day_count; } } }
        if (k == 3) { if (dbg_kn[0] != dbg_le[14]) { dbg_le[14] = dbg_kn[0]; memcpy(dbg_note, last_note, 32); }
            if (day_count >= d0 + 4 && clock_min >= 10 * 60) { k++; sim_speed = 1; home_go(); nt = t + 300; } }
        if (k == 4 && t >= nt) { k++; q = 0; nt = t; g0 = dbg_greet[0]; g1 = dbg_greet[1]; }
        dbg_le[15] = day_count; dbg_le[16] = k;
    }
#elif AUTO_LE == 4
    {   // FARM LIFE, lived like a player: the farm job from the JOBS list and a ride there; crops planted (in season and not), hens and a cow bought;
        // six days of a shift at work, then the chores (pick, plant again, water, eggs, milk, feed, pet, brush) and the afternoon by the stand
        // (do the townsfolk come to buy?); the frost at the end of autumn; a save and a load; the FARM BOOK. Everything through the pie menus.
        // dbg_le: 0 the job found, 1 its career, 2-3 its block, 4 planted, 5 hens, 6 cows, 7-8 cash before and after the first shift, 9 job level,
        // 10 picked, 11 eggs, 12 milk, 13 buyers, 14 the farm's takings, 15-16 hens' and cows' happiness, 17 farm wants seen, 18 moodlets seen (bits:
        // harvest, animals, lost a crop, market), 19 crops left after the frost, 20 winter planting refused, 21-22 save, load, 23 what came back (bits),
        // 24 the day, 25 the step, 26 farm skill, 27 corn's growth, 28 pumpkins' growth (out of season) on day 2, 29 sold at the stand, 30 job pay days
        static int nt, a, dl = -1, wk = -1, cs = -1; Sim *p = &sims[player]; char opt[8][24]; int dd = 0;
        #define PIE(ch, w) (sim_debug_goto((char)(ch), -1) && (sim_player_cancel_sim(p), (n_ = sim_pie_open(opt)) > 0) && le_pick(opt, n_, w))
        int n_; extern int sim_debug_goto(char c, int lot);
        for (int i = 0; i < N_ROOM; i++) p->need[i] = 100 << 10; alone_opt = 0;
        for (int i = 0; i < 6; i++) { const char *m = sim_moodlet_name(p->ml[i].id); dd |= !strcmp(m, "GOOD HARVEST") | !strcmp(m, "HAPPY ANIMALS") << 1 | !strcmp(m, "LOST A CROP") << 2 | !strcmp(m, "SOLD AT MARKET") << 3; } dbg_le[18] |= dd;
        for (int i = 0; i < 4; i++) if (p->want[i].kind >= W_HARVEST && p->want[i].kind <= W_ANIMALS) dbg_le[17] |= 1 << (p->want[i].kind - W_HARVEST);
        if (k == 0 && t >= 60) { k++; cash = 3000; clock_min = 5 * 60; jobs_board = 1; jobs_open();   // (the JOB BOARD: every job going, as a smartphone shows)
           
            for (int i = 0; i < jobs_n; i++) if (jobs_car[i] == CAR_FARM) { char nm[24]; dbg_le[0] = i + 1; sim_take_job(CAR_FARM, job_farm_bx, job_farm_by, farm_name(job_farm_bx, job_farm_by, nm)); break; }
            dbg_le[1] = job_car; dbg_le[2] = job_bx; dbg_le[3] = job_by; taxi_to_block(job_bx, job_by, -1, -1, job_place); nt = t + 300; }
        if (k == 1 && t >= nt) {   // first morning: seeds (corn and tomatoes love spring and summer, pumpkins grow slow in spring), three hens, a cow
            static const struct { u8 ch; const char *w; } s0[] = { { 0xDB, "PLANT CORN" }, { 0xDB, "PLANT CORN" }, { 0xDB, "PLANT CORN" }, { 0xDB, "PLANT TOMATOES" }, { 0xDB, "PLANT TOMATOES" },
                { 0xDB, "PLANT PUMPKIN" }, { 0xDB, "PLANT PUMPKIN" }, { 0xDB, "WATER" }, { 0xDC, "BUY A HEN" }, { 0xDC, "BUY A HEN" }, { 0xDC, "BUY A HEN" }, { 0xDD, "BUY A COW" },
                { 0xDC, "FEED" }, { 0xDD, "FEED" }, { 0xDC, "PET" }, { 0xDD, "BRUSH" } };
            if (a < (int)(sizeof s0 / sizeof s0[0])) { if (world_count((char)0xDB)) { PIE(s0[a].ch, s0[a].w); a++; } }   // (once the farm is there: the taxi may still be on its way)   // (once the farm is there: the taxi may still be on its way)
            else { k++; a = 0; dbg_le[4] = fm_n[0] + fm_n[1] + fm_n[2] + fm_n[3]; dbg_le[5] = fm_hens; dbg_le[6] = fm_cows; } }
        if (k == 2) {   // the days: a shift, the chores, the afternoon by the stand, the night at full speed
            int h = clock_min / 60;
            if (day_count != dl) { dl = day_count; a = 0; if (day_count == 2) { dbg_le[27] = fm_g[1]; dbg_le[28] = fm_g[3]; } }
            if (h >= 6 && h < 14 && job_on_shift() && wk != day_count && p->action != ACT_WORK) { if (cs < 0) dbg_le[7] = (int)cash; if (PIE(0xDB, "WORK")) wk = day_count; sim_speed = 1; }
            if (h >= 14 && h < 19 && a < 13) {   // the chores, one a frame
                static const struct { u8 ch; const char *w; } s1[14] = { { 0xDB, "HARVEST" }, { 0xDB, "SPRAY" }, { 0xDB, "PLANT CORN" }, { 0xDB, "PLANT TOMATOES" }, { 0xDB, "PLANT WHEAT" }, { 0xDB, "WATER" },
                    { 0xDC, "COLLECT" }, { 0xDD, "MILK" }, { 0xDC, "FEED" }, { 0xDD, "FEED" }, { 0xDC, "PET" }, { 0xDD, "BRUSH" }, { 0xDE, "SELL PRODUCE" }, { 0, 0 } };
                if (cs < 0 && h >= 14) { cs = 1; dbg_le[8] = (int)cash; dbg_le[9] = job_level; }
                int s0_ = fm_stock[0] + fm_stock[1] + fm_stock[2] + fm_stock[3], e0 = fm_egg, m0 = fm_milk;
                if (a < 13 && (a != 12 || day_count >= 3)) PIE(s1[a].ch, s1[a].w);      // (sell it all at the stand only on the last days: the townsfolk buy first)
                dbg_le[10] += MAX(0, fm_stock[0] + fm_stock[1] + fm_stock[2] + fm_stock[3] - s0_); dbg_le[11] += MAX(0, fm_egg - e0); dbg_le[12] += MAX(0, fm_milk - m0);
                if (++a == 13) { sim_player_cancel_sim(p); sim_debug_goto((char)0xDE, -1); sim_speed = 1; } }
            if (h >= 19 || h < 6) sim_speed = 3; else if (p->action != ACT_WORK) sim_speed = 2;   // (the afternoon by the stand: fast, so the days go by)
            if (day_count >= 4 && h >= 19) { k++; a = 0; sim_speed = 1; dbg_le[30] = job_days_good + job_level * 10; } }
        if (k == 3) {   // the end of autumn: crops in, the frost warning, the first night of winter, then no planting
            if (a < 3) { if (a == 0) { day_count = 28; clock_min = 10 * 60; } else PIE(0xDB, a == 1 ? "PLANT WHEAT" : "PLANT PUMPKIN"); a++; nt = t + 5; }
            else if (a == 3 && t >= nt) { a++; clock_min = 1439; }                            // (to the last day of autumn: FROST TOMORROW)
            else if (a == 4 && day_count == 29) { a++; clock_min = 1439; }                    // (to the first night of winter)
            else if (a == 5 && day_count == 30) { a++; dbg_le[19] = fm_n[0] + fm_n[1] + fm_n[2] + fm_n[3]; clock_min = 10 * 60; nt = t + 5; }
            else if (a == 6 && t >= nt) { a = 0; k++; PIE(0xDB, "PLANT CORN"); dbg_le[20] = fm_n[1] == 0; memcpy(dbg_note, last_note, 32); } }
        if (k == 4) { k++; dbg_le[21] = save_game(0); nt = t + 200;   // a save (load it with today's plain build: DSCARD and test/oldsave_load.txt; a test build has too little stack for a load)
            dbg_le[22] = fm_hh | fm_ch << 8 | fm_hens << 16 | fm_cows << 24; dbg_le[23] = fm_buyers; dbg_le[31] = fm_earned; }
        if (k == 5 && t >= nt) { k++; state = ST_LIFE; sim_want_resort = 5; }   // (the FARM BOOK: the test's pad script turns its pages)
        dbg_le[13] = fm_buyers; dbg_le[14] = fm_earned; dbg_le[15] = fm_hh; dbg_le[16] = fm_ch; dbg_le[24] = day_count; dbg_le[25] = k; dbg_le[26] = p->skill_farm; dbg_le[29] = fm_earned;
        #undef PIE
        (void)n_;
    }
#elif AUTO_LE == 6
    {   // (farm stand customers: the farm job, a ride there, food to sell, you by the stand from 10 AM at normal speed; dbg_buy counts them, dbg_le the last one's state)
        extern int dbg_buy[6], citizens_dbg_state(int slot), sim_debug_goto(char c, int lot);
        if (k == 0 && t >= 60) { k++; jobs_board = 1; jobs_open(); for (int i = 0; i < jobs_n; i++) if (jobs_car[i] == CAR_FARM) { char nm[24]; sim_take_job(CAR_FARM, job_farm_bx, job_farm_by, farm_name(job_farm_bx, job_farm_by, nm)); break; }
            taxi_to_block(job_bx, job_by, -1, -1, job_place); }
        if (k == 1 && world_count((char)0xDE)) { k++; fm_egg = 40; fm_stock[2] = 30; clock_min = 10 * 60; sim_debug_goto((char)0xDE, -1); }
        if (k == 2) { alone_opt = 0; for (int i = 0; i < N_ROOM; i++) sims[player].need[i] = 100 << 10; dbg_le[0] = fm_buyers; dbg_le[1] = fm_earned; dbg_le[2] = citizens_dbg_state(dbg_buy[4]); dbg_le[3] = clock_min; dbg_le[4] = fm_egg + fm_stock[2]; }
    }
#elif AUTO_LE == 5
    if (k == 0 && t >= 60) { k++;   // (the FARM BOOK's pages over a farm part way through summer: the test's pad script turns them)
        static const u8 n[4] = { 6, 8, 0, 5 }, g[4] = { 2, 1, 0, 3 }; memcpy(fm_n, n, 4); memcpy(fm_g, g, 4); fm_wet = 2; fm_pest = 8; fm_hens = 4; fm_cows = 2; fm_hh = 90; fm_ch = 25;
        fm_fed = 1; fm_pet = 2; fm_pe = 7; fm_stock[0] = 12; fm_stock[2] = 30; fm_egg = 9; fm_milk = 4; fm_earned = 1234; fm_buyers = 17; day_count = 13; cash = 4321;
#ifdef AUTO_LE5_SAVE
        dbg_le[0] = save_game(0); state = ST_LIFE; }   // (a save first: the book after it)
    if (k == 1 && t >= 300) { k++;
#endif
        sim_want_resort = 5; }
#endif
}
#endif
static const char *const pauseNm[] = { "RESUME", "BORE PANEL", "BUILD MODE", "KINGDOM MODE", "BOREAGOTCHI", "SUPERSTAR BAND", "PET CENTER", "CREATE A BORE", "ADD A BORE", "OPTIONS", "HOW TO PLAY", "SAVE GAME", "LIFE GOALS", "SAVE AND TITLE", "QUIT TO TITLE" };
#define NPAUSE 15
static void homes_open(void);
#ifdef AUTO_PARTY
int ap_frames, ap_vs, ap_cpu;
#endif
void throw_party(void) {   // (also the phone's THROW A PARTY, and the DJ booth's SEND INVITES): the guest list first
    if (citizens_party_on()) { sim_note("THE PARTY IS ALREADY GOING!"); return; }
    if (cash < 100) { sim_note("YOU NEED $100 TO THROW A PARTY"); audio_voice(VOICE_NAH); return; }
#ifdef AUTO_PARTY
    { extern void party_begin_t(void); party_open = 1; party_begin_t(); return; }
#endif
    sim_want_party = 1;
}
#ifdef AUTO_PARTY
void party_begin_t(void);
#endif
static void party_begin(void) {   // the list is made (PARTY.OVL): the party starts
    long cost = party_open ? 200 : 100;
    if (cash < cost) { sim_note("NOT ENOUGH CASH FOR THAT PARTY"); audio_voice(VOICE_NAH); return; }
    int n = citizens_party();
    if (n <= 0) { sim_note(n < 0 ? "THE PARTY IS ALREADY GOING!" : "NOBODY CAN COME, OR NO ROOM TO DANCE HERE"); audio_voice(VOICE_NAH); return; }
    cash -= cost;
    char b[40]; sprintf(b, "PARTY! %d GUESTS ARE COMING", n); sim_note(b);
    audio_station_play(1);                                            // RAVE 101
    audio_voice(VOICE_YAHOO);
    for (int i = 0; i < nsims; i++) { sim_moodlet(&sims[i], 15); wants_event(&sims[i], W_PARTY, 0); }   // FUN TIME
}
#ifdef AUTO_PARTY
void party_begin_t(void) { party_begin(); }
#endif
static void pause_quit(void) { audio_jukebox_stop(); life_started = 0; state = ST_TITLE; title_music_resume(); look_release(&title_bore); look_default(&title_bore); look_random(&title_bore); }
static void pause_new_life(void) { new_life_slot = -1; life_started = 0; start_life(); state = ST_LIFE; }
void gotchi_pause_open(void) {
    if (!gotchi_any()) { sim_note("NO BOREAGOTCHI YET: $5000 AT ELECTRONICS SHOPS. HERE IS THE GUIDE"); sim_want_gotchi = 4; state = ST_LIFE; return; }
    sim_want_gotchi = 1; state = ST_LIFE;
}
static void add_bore_pick(int which){
    if(which==1){li_open_household();return;}
    if(which==2){li_open_family();return;}
    /* The original random resident option still uses its old model dice;
       admission is now checked before consuming the household's space. */
    const char*why=sim_legacy_admission();
    if(why){sim_note(why);audio_voice(VOICE_NAH);state=ST_LIFE;return;}
    Bore b;look_default(&b);b.stage=(u8)(AG_CHILD+look_rand()%3);look_random(&b);
    int i=sim_legacy_add(&b);
    if(i<0){look_release(&b);sim_note("NO SAFE HOUSEHOLD ARRIVAL");audio_voice(VOICE_NAH);}
    else{sim_note("A NEW BORE MOVED IN");audio_voice(VOICE_MOVE_YES);}
    state=ST_LIFE;
}
static void pause_update(void) {
    if (NAVP(PAD_UP)) menu_sel = (menu_sel + NPAUSE - 1) % NPAUSE;
    if (NAVP(PAD_DOWN)) menu_sel = (menu_sel + 1) % NPAUSE;
    if (PRESSED(PAD_START) || PRESSED(PAD_CIRCLE)) { state = ST_LIFE; return; }
    if (PRESSED(PAD_SELECT)) { extern void phone_open(void); phone_open(); return; }
    if (PRESSED(PAD_CROSS)) {
        sub_back = ST_PAUSE;
        switch (menu_sel) {
            case 0: state = ST_LIFE; break;
            case 1: panel_tab = 0; state = ST_PANEL; break;
            case 4: { extern void gotchi_pause_open(void); gotchi_pause_open(); } break;
            case 5: sim_want_super = 1; state = ST_LIFE; break;   // (SUPERSTAR: bands and concerts, a file of its own on the disc)
            case 6: sim_want_dog = DOG_CENTER; state = ST_LIFE; break;
            case 7: { TexRef te = edit.tex_eye, tm = edit.tex_mouth; edit = sims[player].bore; edit.tex_eye = te; edit.tex_mouth = tm; look_build(&edit); }   // (the creator draws on its own faces)
                    if (!world_backup()) { sim_note("NO ROOM FOR THE STUDIO JUST NOW. TRY AT HOME"); state = ST_LIFE; break; }
                    world_gen_studio(); create_open(ST_LIFE); break;
            case 8: {
                static const char*const choices[]={"ADD A RANDOM BORE","IMPORT FROM BORE","RESTORE FAMILY LINKS","BACK"};
                confirm_open("ADD A BORE","IMPORT RESIDENTS OR RESTORE THEIR FAMILY LINKS.",0);
                cf_n=4;cf_lab=choices;cf_pick=add_bore_pick;cf_sel=3;
            } break;
            case 3: if ((ovl = ovl_load("KINGDOM.OVL"))) { ovl->open(0); state = ST_REALM; } else state = ST_LIFE; break;
            case 2: build_x = sim_tile_x(&sims[player]); build_y = sim_tile_y(&sims[player]); room_on = 0; build_msg_t = 0; state = ST_BUILD;
                     if (world_zone == ZONE_CITY && !world_own_lot(build_x, build_y) && !world_prop_lot(build_x, build_y)) { int tx, ty; if (world_own_door(&tx, &ty)) { build_x = tx; build_y = ty - 1; } }   // (in SAN BOREAS: on your own lot)
                     break;
            case 9: opts_open(ST_PAUSE); break;
            case 10: prev_state = ST_PAUSE; help_page = 0; state = ST_HELP; break;
            case 11: slots_open(SLOT_SAVE, ST_PAUSE); break;
            case 12: prev_state = ST_PAUSE; goals_open(1); break;
            case 13: slots_open(SLOT_SAVE_TITLE, ST_PAUSE); break;
            case 14: confirm_open("QUIT TO THE TITLE?", "ANYTHING NOT SAVED SINCE YOUR LAST SAVE IS LOST.", pause_quit); break;
        }
    }
}
static void pause_draw(void) {   // one short column: the game itself (the rest of life is on the phone)
    static const s8 ic[NPAUSE] = { IC_PLAY, IC_ARROW, IC_HAMMER, IC_SPROUT, IC_HEART, IC_NOTE, IC_HEART, IC_STAR, IC_ADD, IC_GEAR, IC_HELP, IC_BOOK, IC_TICK, IC_BOOK, IC_DOOR };
    menu_bg(0);
    int top = ui_window(70, 8, 180, 224, "PAUSED", IC_PAUSE);
    for (int i = 0; i < NPAUSE; i++) ui_button(78, top + i * 13, 164, 12, pauseNm[i], ic[i], i == menu_sel);
    ui_hints(160, top + NPAUSE * 13 + 3, "X OK|SEL PHONE|O BACK", 1);
}

// ---- THE PHONE (SELECT): The Sims' cell phone. Twelve apps on a grid; the family's list for playing as someone else ----
static const char *const phNm[PH_N] = { "CALL", "PIZZA", "PARTY", "MAP", "TRAVEL", "JOBS", "HOMES", "PEOPLE", "FAMILY", "ADOPT", "MUSIC", "GOALS", "TEXT", "PHOTO", "GAMES" };
static const char *const phBlurb[PH_N] = { "CHAT WITH A FRIEND, RIGHT WHERE YOU ARE", "$40. A HOT MEAL, NO COOKING", "$100. GUESTS COME OVER TO DANCE",
    "SAN BOREAS, AND A TAXI ANYWHERE IN IT", "BOOK AT A HOTEL OR USE A BUS STOP / BOAT", "FIND WORK, OR GET A RIDE TO WORK", "HOUSES AND LOTS FOR SALE NEAR YOU",
    "EVERYONE IN SAN BOREAS, AND WHERE THEY ARE", "PLAY AS SOMEONE ELSE IN THE FAMILY", "$1000. A BABY OR A CHILD, HOME TOMORROW", "EVERY SONG THERE IS, WHEREVER YOU ARE", "THE STORY SO FAR: YOUR GOALS",
    "A QUICK HELLO TO A FRIEND. QUICKER THAN A CALL", "A SELFIE. SMILE!", "A GAME ON THE HANDHELD, OR ON THE PHONE ITSELF" };
static const s8 phIc[PH_N] = { IC_CHAT, IC_FOOD, IC_PARTY, IC_PIN, IC_CAR, IC_CASE, IC_HOUSE, IC_PEOPLE, IC_ARROW, IC_BABY, IC_NOTE, IC_BOOK, IC_BUBBLES, IC_CAMERA, IC_STAR };
static const u32 phCol[PH_N] = { UI_RGB(76, 196, 92), UI_RGB(240, 140, 50), UI_RGB(236, 90, 150), UI_RGB(40, 170, 170), UI_RGB(38, 146, 222), UI_RGB(110, 100, 200),
    UI_RGB(70, 170, 110), UI_RGB(150, 90, 210), UI_RGB(84, 196, 72), UI_RGB(240, 110, 130), UI_RGB(228, 70, 70), UI_RGB(220, 160, 30),
    UI_RGB(60, 180, 230), UI_RGB(90, 96, 120), UI_RGB(200, 70, 200) };
static int ph_sel, ph_fam, ph_fsel, ph_t, ph_moveout;
static void phone_move_out_yes(void) {
    char ad[24], b[48], nm[NAME_LEN]; strcpy(nm, sims[ph_moveout].bore.first);
    if (sim_move_out(ph_moveout, ad)) { snprintf(b, sizeof b, "%s MOVED TO %s", nm, ad); sim_note(b); audio_voice(VOICE_MOVE_YES); ph_fsel = player; }
    else { sim_note("NO HOME FREE FOR THEM RIGHT NOW"); audio_voice(VOICE_MOVE_NO); }
}
// what each app needs: 1 any phone (even the old flip), 2 a smartphone, 3 the BORE PHONE MAX (GAMES: a handheld will do as well)
static const u8 phNeed[PH_N] = { 1, 1, 1, 2, 1, 1, 2, 2, 1, 1, 3, 2, 1, 2, 3 };   // (JOBS on any phone: the flip reads the paper's classifieds, a smartphone the whole job board)
static const char *const phoneNm[4] = { "NO PHONE", "FLIP PHONE", "SMARTPHONE", "BORE PHONE MAX" };
static int ph_has(int i) { return phone_tier >= phNeed[i] || (i == PH_GAMES && handheld && phone_tier >= 1); }
void phone_open(void) {
    if (!phone_tier) { sim_note("NO PHONE! ELECTRONICS SHOPS SELL THEM"); audio_voice(VOICE_NAH); return; }
    state = ST_PHONE; ph_fam = 0; ph_t = 0; if (ph_sel < 0 || ph_sel >= PH_N) ph_sel = 0; audio_voice(VOICE_FINISHED); }
static void phone_update(void) {
    ph_t++;
    if (ph_fam) {   // the family: X plays as them
        if (NAVP(PAD_UP)) ph_fsel = (ph_fsel + nsims - 1) % nsims;
        if (NAVP(PAD_DOWN)) ph_fsel = (ph_fsel + 1) % nsims;
        if (PRESSED(PAD_CIRCLE)) { ph_fam = 0; return; }
        if (PRESSED(PAD_START) || PRESSED(PAD_SELECT)) { state = ST_LIFE; return; }
        if (PRESSED(PAD_SQUARE)) {   // MOVE OUT: a grown-up of the family to a home of their own in town (they stay someone you know)
            const Sim *o = &sims[ph_fsel]; char b[160];
            if (ph_fsel == player) { sim_note("PLAY AS SOMEONE ELSE FIRST, THEN MOVE THIS ONE OUT"); audio_voice(VOICE_NAH); return; }
            if (o->bore.stage != AG_ADULT && o->bore.stage != AG_ELDER) { sim_note("ONLY A GROWN-UP CAN MOVE OUT"); audio_voice(VOICE_NAH); return; }
            snprintf(b, sizeof b, "%s MOVES TO A HOME OF THEIR OWN IN SAN BOREAS. THEY STAY A FRIEND: YOU CAN VISIT, OR ASK THEM TO MOVE BACK IN.", o->bore.first);
            ph_moveout = ph_fsel; confirm_open("MOVE OUT?", b, phone_move_out_yes); return;
        }
        if (PRESSED(PAD_CROSS)) {
            const Sim *o = &sims[ph_fsel]; char b[40];
            if (ph_fsel == player) { state = ST_LIFE; return; }
            if (o->bore.stage == AG_BABY) { sim_note("BABIES JUST SLEEP AND EAT. PICK SOMEONE OLDER"); audio_voice(VOICE_NAH); return; }
            if (o->away) { sprintf(b, "%s IS AT SCHOOL", o->bore.first); sim_note(b); audio_voice(VOICE_NAH); return; }
            if (sim_play_as(ph_fsel)) { sprintf(b, "NOW PLAYING AS %s", sims[player].bore.first); sim_note(b); audio_voice(VOICE_YAHOO); }
            state = ST_LIFE;
        }
        return;
    }
    if (NAVP(PAD_LEFT)) ph_sel = (ph_sel + PH_N - 1) % PH_N;
    if (NAVP(PAD_RIGHT)) ph_sel = (ph_sel + 1) % PH_N;
    if (NAVP(PAD_UP)) ph_sel = (ph_sel + PH_N - 3) % PH_N;
    if (NAVP(PAD_DOWN)) ph_sel = (ph_sel + 3) % PH_N;   // (three across, five down)
    if (PRESSED(PAD_CIRCLE) || PRESSED(PAD_START) || PRESSED(PAD_SELECT)) { state = ST_LIFE; return; }
    if (!PRESSED(PAD_CROSS)) return;
    if (!ph_has(ph_sel)) { sim_note(ph_sel == PH_GAMES ? "GAMES: BUY A BOREBOY, OR THE BORE PHONE MAX" : phNeed[ph_sel] >= 3 ? "THAT NEEDS THE BORE PHONE MAX" : "THAT NEEDS A SMARTPHONE"); audio_voice(VOICE_NAH); return; }
    sub_back = ST_PHONE;
    switch (ph_sel) {
        case PH_CALL: case PH_PIZZA: state = ST_LIFE; if (!sim_cell(ph_sel == PH_PIZZA)) audio_voice(VOICE_NAH); break;
        case PH_PARTY: state = ST_LIFE; throw_party(); break;
        case PH_MAP: map_t = -1; state = ST_MAP; break;   // (opened on the map's own first frame: this frame still draws the people, whose sprites share that VRAM)
        case PH_TRAVEL: sim_note("TRIPS: VISIT A HOTEL, BUS STOP OR BOAT"); state=ST_LIFE; break;
        case PH_JOBS: jobs_board = 0; jobs_open(); state = ST_JOBS; break;
        case PH_HOMES: nhood_open(0); break;
        case PH_PEOPLE: dir_open(); state = ST_DIR; break;
        case PH_FAMILY: ph_fam = 1; ph_fsel = player; break;
        case PH_ADOPT: state = ST_LIFE; sim_cell(2); break;
        case PH_MUSIC: prev_state = ST_LIFE; state = ST_JUKEBOX; break;
        case PH_GOALS: goals_open(0); break;
        case PH_TEXT: state = ST_LIFE; if (!sim_cell(3)) audio_voice(VOICE_NAH); break;
        case PH_PHOTO: state = ST_LIFE; sim_cell(4); break;
        case PH_GAMES: state = ST_LIFE; if (!sim_cell(5)) audio_voice(VOICE_NAH); break;
    }
}
static void phone_draw(void) {
    menu_bg(ph_t < 10);
    char b[40];
    const int PX = 164, PY = 10, PW = 148, PH_ = 218;              // the phone, standing up on the right
    int lift = ph_t < 8 ? (8 - ph_t) * 6 : 0;                        // (it slides up out of the pocket)
    int py = PY + lift;
    ui_shadow(PX, py, PW, PH_, 16);
    static const u32 bodyT[4] = { 0, UI_RGB(96, 100, 110), UI_RGB(44, 50, 64), UI_RGB(170, 140, 70) }, bodyB[4] = { 0, UI_RGB(52, 56, 64), UI_RGB(22, 25, 34), UI_RGB(96, 70, 30) };
    ui_round(PX, py, PW, PH_, 16, bodyT[phone_tier & 3], bodyB[phone_tier & 3], 0);       // the body: a grey flip, a black smartphone, a gold MAX
    ui_round(PX + 58, py + 5, 32, 4, 2, UI_RGB(12, 14, 20), UI_RGB(12, 14, 20), 0);  // the speaker
    const int SX = PX + 6, SW = PW - 12; int sy = py + 13, sh = PH_ - 30;
    static const u32 scrT[4] = { 0, UI_RGB(150, 190, 150), UI_RGB(120, 196, 246), UI_RGB(250, 170, 120) }, scrB[4] = { 0, UI_RGB(70, 110, 80), UI_RGB(58, 120, 206), UI_RGB(170, 70, 150) };
    ui_round(SX, sy, SW, sh, 9, scrT[phone_tier & 3], scrB[phone_tier & 3], 0);     // the screen's wallpaper: a green flip display, a blue sky, a sunset
    clock_fmt(b, clock_min, 1); gfx_text_raw(SX + 7, sy + 5, 1, b, 255, 255, 255);
    sprintf(b, "$%ld", cash); gfx_text_raw(SX + SW - 7 - gfx_text_w(1, b), sy + 5, 1, b, 220, 255, 220);
    ui_round(PX + 54, py + PH_ - 11, 40, 4, 2, UI_RGB(200, 206, 216), UI_RGB(170, 176, 188), 0);   // the home bar
    if (ph_fam) {   // the family list
        gfx_text_raw(SX + 8, sy + 19, 2, "FAMILY", 255, 255, 255);
        for (int i = 0; i < nsims; i++) {
            const Sim *o = &sims[i]; int y = sy + 38 + i * 26, sel = i == ph_fsel;
            ui_round(SX + 4, y, SW - 8, 23, 7, sel ? UI_WHITE : UI_RGB(232, 240, 250), sel ? UI_HILITE : UI_RGB(214, 226, 242), 0);
            if (sel) gfx_rect(SX + 4, y + 4, 2, 15, 38, 146, 222, 0);
            int mm = o->mood; u32 ring = i == player ? UI_BLUE : mm > 15 ? UI_GREEN : mm > -15 ? UI_RGB(236, 176, 40) : UI_RGB(228, 84, 70);
            ui_disc(SX + 17, y + 11, 19, ring); ui_disc(SX + 17, y + 11, 15, UI_RGB(244, 248, 252)); draw_face_k(SX + 9, y + 3, mm, 1);
            ui_text(SX + 30, y + 3, 1, o->bore.first, UI_INK);
            ui_text(SX + 30, y + 13, 1, i == player ? "PLAYING NOW" : o->away ? "AT SCHOOL" : sim_life_text(o, 0), i == player ? UI_BLUE2 : UI_SOFT);
        }
    } else {        // the apps: three across, four down
        for (int i = 0; i < PH_N; i++) {
            int cx = SX + 22 + (i % 3) * 46, cy = sy + 30 + (i / 3) * 34, sel = i == ph_sel, has = ph_has(i);
            if (sel) ui_round(cx - 21, cy - 13, 42, 33, 8, UI_RGB(255, 255, 255), UI_RGB(220, 236, 252), 0);
            ui_icon_disc(cx, cy, 22, has ? phIc[i] : IC_LOCK, has ? phCol[i] : UI_RGB(120, 126, 140), UI_WHITE);
            if (sel) ui_textc(cx, cy + 12, 1, phNm[i], UI_INK);
            else { gfx_text_raw(cx - gfx_text_w(1, phNm[i]) / 2 + 1, cy + 13, 1, phNm[i], 20, 50, 110); gfx_text_raw(cx - gfx_text_w(1, phNm[i]) / 2, cy + 12, 1, phNm[i], has ? 255 : 170, has ? 255 : 176, has ? 255 : 190); }
        }
    }
    {   // what the app does, and the buttons, on a card on the left
        const char *t = ph_fam ? "FAMILY" : phNm[ph_sel], *bl = ph_fam ? "X PLAYS AS THEM. SQUARE: A GROWN-UP MOVES OUT TO A HOME OF THEIR OWN." : phBlurb[ph_sel];
        if (!ph_fam && ph_sel == PH_MAP && world_zone == ZONE_ISLAND) bl = "THE ISLAND, AND THE SECRETS FOUND ON IT";
        if (!ph_fam && !ph_has(ph_sel)) bl = ph_sel == PH_GAMES ? "LOCKED. A BOREBOY OR THE BORE PHONE MAX PLAYS GAMES: ELECTRONICS SHOPS SELL BOTH"
                                       : phNeed[ph_sel] >= 3 ? "LOCKED. GET THE BORE PHONE MAX ($900) AT AN ELECTRONICS SHOP" : "LOCKED. GET A SMARTPHONE ($350) AT AN ELECTRONICS SHOP";
        int nl = ui_wrap_n(132, bl), ch = 34 + nl * 10;
        int cy = 196 - ch;
        { static int lastch; if (ch != lastch) { lastch = ch; bg_n = 0; } }   // (the card's height follows the words: the kept backdrop is drawn afresh when it changes)
        ui_card(8, cy, 148, ch + 30);
        ui_badge_i(8, cy - 16, IC_CHAT, phoneNm[phone_tier & 3], UI_WHITE, UI_INK);   // (which phone this is)
        ui_icon_disc(20, cy + 12, 18, ph_fam ? IC_ARROW : phIc[ph_sel], ph_fam ? UI_RGB(236, 176, 40) : phCol[ph_sel], UI_WHITE);
        ui_text(34, cy + 6, 2, t, UI_INK);
        ui_wrap(14, cy + 24, 132, 4, bl, UI_SOFT);
        ui_hints(82, cy + ch + 12, ph_fam ? "X PLAY|SQ MOVE OUT|O BACK" : "X OPEN|O BACK|START CLOSE", 1);
    }
}

// ---- the pie menu (Sims 1 & 2): the choices round a circle, the d-pad points at one ----
static void pie_update(void) {
    if (PRESSED(PAD_CIRCLE) || PRESSED(PAD_START) || PRESSED(PAD_TRIANGLE)) { state = ST_LIFE; return; }
    int dx = HELD(PAD_RIGHT) - HELD(PAD_LEFT), dy = HELD(PAD_DOWN) - HELD(PAD_UP);
    if (analog && (ABS(ls_x) > 60 || ABS(ls_y) > 60)) { dx = ls_x; dy = ls_y; }
    if ((dx || dy) && (PRESSED(PAD_LEFT) || PRESSED(PAD_RIGHT) || PRESSED(PAD_UP) || PRESSED(PAD_DOWN) || analog)) {   // the option nearest to where the d-pad points
        int best = pie_sel, bd = 1 << 30;
        for (int i = 0; i < pie_n; i++) {
            int a = (i * 4096 / pie_n) & 4095, ox = isin(a), oy = -icos(a);
            int d = -(ox * dx + oy * dy) / (ABS(dx) + ABS(dy));
            if (d < bd) { bd = d; best = i; }
        }
        pie_sel = best;
    }
    if (PRESSED(PAD_CROSS)) { state = ST_LIFE;
        if (pie_cit) { if (citizens_pie_do(pie_sel)) { pie_n = citizens_pie_more(pie_opt); pie_sel = 0; if (pie_n > 1) state = ST_PIE; } } else sim_pie_do(pie_sel); }
}
static void pie_draw(void) {   // (the same panel as OPTIONS: a card with a slim header naming who or what it is, the choices round a hub, the hints bar under them)
    life_draw();
    const char *t = pie_cit ? citizens_pie_title() : sim_pie_title(); char sb[40];
    int top = ui_window_s(40, 22, 240, 158, font_shaped(t, sb, sizeof sb)), cx = 160, cy = top + 60, RX = pie_n > 4 ? 68 : 56, RY = pie_n > 4 ? 46 : 38;
    ui_icon_disc(cx, cy, 24, pie_cit ? IC_CHAT : IC_ARROW, UI_BLUE, UI_WHITE);
    for (int i = 0; i < pie_n; i++) {
        int a = (i * 4096 / pie_n) & 4095, x = cx + ((isin(a) * RX) >> 12), y = cy - ((icos(a) * RY) >> 12);
        int w = MIN(ui_tw(1, pie_opt[i]) + 18, 112), sel = i == pie_sel;
        ui_round(x - w / 2, y - 8, w, 16, 6, sel ? UI_RGB(70, 176, 238) : UI_WHITE, sel ? UI_BLUE2 : UI_RGB(226, 232, 242), 0);
        ui_text_box(x - w / 2, y - 8, w, 16, TX_CENTER | TX_MID, 1, pie_opt[i], sel ? UI_WHITE : UI_INK);
    }
    ui_hints(160, 164, "DPAD PICK|X DO IT|O NEVER MIND", 1);
}


// ---- the end: the last of the family has gone ----
static void over_update(void) {
    if (PRESSED(PAD_CROSS)) { life_started = 0; start_life(); state = ST_LIFE; }
    if (PRESSED(PAD_CIRCLE) || PRESSED(PAD_START)) { audio_jukebox_stop(); life_started = 0; state = ST_TITLE; title_music_resume(); look_release(&title_bore); look_default(&title_bore); look_random(&title_bore); }
}
static void over_draw(void) {
    menu_bg(0);
    char b[48];
    int top = ui_window(36, 56, 248, 112, "THE END", IC_HEART);
    snprintf(b, sizeof b, "THE %s FAMILY", sim_end_name); ui_textc(160, top + 6, 2, b, UI_INK);
    ui_textc(160, top + 26, 1, "THEIR STORY HAS COME TO AN END.", UI_SOFT);
    sprintf(b, "%d DAYS IN SAN BOREAS", day_count + 1); ui_textc(160, top + 39, 1, b, UI_SOFT);
    ui_hints(160, top + 62, "X A NEW LIFE|O TITLE", 1);
}

// ---- the story page: the goals of this life, Bustin' Out style ----
static void story_taxi(void) {   // travel to a place required by this chapter
    int lot = 0, k = story_place(&lot);
    if (k == 3) { if (home_city) home_go(); else if (world_zone != ZONE_HOME) travel_go(ZONE_HOME); state = ST_LIFE; return; }
    if (k == 2) { if (world_zone != ZONE_TOWN) { travel_go(ZONE_TOWN); story_visit[2] = 1; for (int i = 0; i < nsims; i++) wants_event(&sims[i], W_TOWN, 0); } state = ST_LIFE; return; }
    if (k != 1) return;
    const Sim *s = &sims[player];
    int bx0 = world_zone == ZONE_CITY ? world_wbx + sim_tile_x(s) / BM_BLK : home_city ? home_bx : bm_set(bm_capital())->x;
    int by0 = world_zone == ZONE_CITY ? world_wby + sim_tile_y(s) / BM_BLK : home_city ? home_by : bm_set(bm_capital())->y;
    int bi = -1, bd = 1 << 30;
    for (int i = 0; i < pop_nplace; i++) if (pop_place[i].lot == lot) { int d = ABS(pop_place[i].bx - bx0) + ABS(pop_place[i].by - by0); if (d < bd) { bd = d; bi = i; } }
    if (bi < 0) { sim_note("SAN BOREAS HAS NO PLACE LIKE THAT"); audio_voice(VOICE_NAH); return; }
    if (!taxi_pay()) return;
    state = ST_LIFE;
    char nm[24]; const Place *p = &pop_place[bi]; bm_place_name(p->lot, bm_hash(p->bx, p->by, 3), nm);
    taxi_to_block(p->bx, p->by, -1, -1, nm);
}
static void spick_update(void) {   // STORY MISSIONS: one story's card at a time
    sc_t++;
    if (NAVP(PAD_LEFT) || PRESSED(PAD_L1) || NAVP(PAD_UP)) sp_sel = (sp_sel + STY_N - 3) % (STY_N - 1) + 1;
    if (NAVP(PAD_RIGHT) || PRESSED(PAD_R1) || NAVP(PAD_DOWN)) sp_sel = sp_sel % (STY_N - 1) + 1;
    if (PRESSED(PAD_CIRCLE)) { state = sp_join ? ST_STORY : ST_WORLDS; return; }
    if (PRESSED(PAD_TRIANGLE) && sp_sel > STY_PLAYABLE) { if ((ovl = ovl_load("CUT.OVL"))) { ovl->open(0); state = ST_CUT; } else audio_voice(VOICE_NAH); return; }   // (the story's opening film: CUT.OVL, the cutscene engine)
    if (PRESSED(PAD_CROSS)) {
        if (sp_sel > STY_PLAYABLE) { audio_voice(VOICE_NAH); return; }
        if (sp_join) { if (story_join(sp_sel)) { goals_old = 0; state = ST_LIFE; } else audio_voice(VOICE_NAH); return; }   // (from GOALS: this life)
        life_story = sp_sel; worlds_go(0, sp_sel == STY_RAGS ? 2 : 0);   // (RAGS TO RICHES: $1,000 and no home)
    }
}
static u8 film_o, film_e, film_back;   // the story films: seen this story (RAM only, nothing saved); where the film returns to
static int film_go(int kind, int back) {   // kind 1 opening, 2 ending
    if (!story_id || (kind == 1 ? film_o : film_e)) return 0;
    if (!(ovl = ovl_load("CUT.OVL"))) return 0;
    if (kind == 1) film_o = 1; else film_e = 1;
    film_back = (u8)back; ovl->open(kind * 1000 + story_id); state = ST_CUT; return 1;
}
static void scard_update(void) {
    if (!story_id) film_o = film_e = 0;
    sc_t++;
    if (sc_t < 20) return;   // (a moment to read it)
    if (PRESSED(PAD_TRIANGLE)) { int l; while (story_card()) story_card_shown(); if (story_place(&l)) story_taxi(); state = ST_LIFE; return; }
    if (PRESSED(PAD_CROSS) || PRESSED(PAD_CIRCLE) || PRESSED(PAD_START)) { int fin = story_ch >= 5 && story_card() == 2; story_card_shown(); sc_t = 0; if (fin && film_go(2, ST_LIFE)) return; if (!story_card()) state = ST_LIFE; }
}
static void scard_draw(void) {   // (the flash cut can't cover a card)
    sim_flash_req = 0; life_draw(); ui_dim(); story_card_draw(story_card(), sc_t); }
int first_action, first_place, first_outing, first_fare, first_done;
COLD static int first_progress(void) {
    int saved=story_visit[ZONE_CITY];
    return ((home_city||world_zone==ZONE_HOME)<<FIRST_HOME) | ((!!(saved&LIFE_HOME_SLEEP))<<FIRST_REST) |
           ((story_paid>0)<<FIRST_PAY) | ((!!(saved&LIFE_TOWN_FRIEND))<<FIRST_FRIEND) | ((!!(saved&LIFE_LOCAL_OUTING))<<FIRST_OUTING);
}
COLD static void first_open(void){
    first_fare=taxi_fare();first_action=FIRST_BACK;first_done=first_progress();
    if((ovl=ovl_load("PKINFO.OVL"))){ovl->open(PACK_OPEN_FIRST_DAYS);pk_shelf=2;state=ST_SPACE;}
}
COLD static void goals_open(int from_pause){
    if(!(story_visit[ZONE_CITY]&LIFE_TOWN_FRIEND)&&citizens_friends()>0)story_visit[ZONE_CITY]|=LIFE_TOWN_FRIEND;
    goals_old=from_pause;state=ST_STORY;
    if(!story_id||from_pause)first_open();
}
COLD static void first_taxi(void){
    const Place *p=&pop_place[first_place];char name[24];
    if(!taxi_pay())return;
    taxi_to_block(p->bx,p->by,-1,-1,bm_place_name(p->lot,bm_hash(p->bx,p->by,3),name));
    sim_note("USE THE ACTIVITY SIGN AT THE VENUE");state=ST_LIFE;
}
COLD static void first_step(void){
    state=ST_STORY;
    switch(first_action){
        case FIRST_HOME: if(!home_city&&world_zone!=ZONE_HOME)nhood_open(0);else{state=ST_LIFE;sim_note("THIS HOUSEHOLD HAS A HOME");} break;
        case FIRST_REST: if(home_is_here()){state=ST_LIFE;sim_note("USE SLEEP ON A BED TO REST AT HOME");}
                         else{state=ST_TRAVEL;travel_sel=0;} break;
        case FIRST_PAY: jobs_board=0;jobs_open();state=ST_JOBS;break;
        case FIRST_FRIEND: dir_open();state=ST_DIR;break;
        case FIRST_OUTING: {
            const Outing *o=outing_get(first_outing);
            if(first_place<0||!o){state=ST_LIFE;sim_note("VISIT A LOCAL VENUE TO FIND AN ACTIVITY");break;}
            const Place *p=&pop_place[first_place];
            if(world_zone==ZONE_CITY&&world_wbx>=0&&world_wbx+sim_tile_x(&sims[player])/BM_BLK==p->bx&&
               world_wby+sim_tile_y(&sims[player])/BM_BLK==p->by){state=ST_LIFE;sim_note("USE THE ACTIVITY SIGN AT THE VENUE");break;}
            char name[24],b[148];bm_place_name(p->lot,bm_hash(p->bx,p->by,3),name);
            snprintf(b,sizeof b,"%s AT %s. OPEN %02d:00-%02d:00. FEE $%d. TAKE A $%d TAXI?",o->title,name,o->from,o->to,o->fee,first_fare);
            confirm_open("LOCAL ACTIVITIES",b,first_taxi);break;
        }
        case FIRST_BACK:state=sub_back;break;
    }
}
static void story_update(void) {
    if (story_id && PRESSED(PAD_TRIANGLE)) { goals_old ^= 1; return; }
    if (PRESSED(PAD_R1)) { if ((ovl = ovl_load("PKINFO.OVL"))) { ovl->open(255); pk_shelf = 0; state = ST_SPACE; } else audio_voice(VOICE_NAH); return; }   // (PACK GOALS: the packs' goals and their rewards)
    if (story_id && !goals_old && PRESSED(PAD_CROSS)) { int l; if (story_place(&l)) { story_taxi(); return; } }
    if (!story_id && PRESSED(PAD_SQUARE)) { sp_join = 1; sc_t = 0; state = ST_SPICK; return; }   // a story for this life
    if((!story_id||goals_old)&&PRESSED(PAD_L1)){first_open();return;}
    if (PRESSED(PAD_CIRCLE) || PRESSED(PAD_CROSS) || PRESSED(PAD_START)) state = BACK_TO();
}
COLD static void story_draw(void) {   // the goals of this life, ticked off as they are done
    menu_bg(0);
    if (story_id && !goals_old) { story_journal_draw(frame); return; }   // (a story: its journal)
    char b[48], isl[40];
    sprintf(isl, "SAIL TO %s", world_zone_name(ZONE_ISLAND));
    enum { NG = 8 };
    struct { const char *txt; int done; } g[NG] = {
        { "MOVE INTO A HOME", home_city },
        { "EARN A PAYCHECK", story_paid > 0 },
        { "CHAT WITH NEIGHBORS 5 TIMES", story_talks >= 5 },
        { isl, story_visit[1] },
        { "SEE THE DESERT TOWN", story_visit[2] },
        { "GET PROMOTED TWICE", job_level >= 2 },
        { "SAVE UP $20000", cash >= 20000 },
        { "FIND THE ISLAND'S 8 SECRETS", isl_secret_count() >= SEC_N },
    };
    int top = ui_window(30, 10, 260, 220, "BUILD A LIFE", IC_BOOK), done = 0;
    for (int i = 0; i < NG; i++) {
        int y = top + 2 + i * 20, d = g[i].done;
        ui_round(38, y, 244, 18, 6, d ? UI_RGB(234, 249, 234) : UI_WHITE, d ? UI_RGB(212, 238, 212) : UI_PANEL, 0);
        if (d) ui_icon_disc(49, y + 9, 15, IC_TICK, UI_GREEN, UI_WHITE);
        else { ui_disc(49, y + 9, 15, UI_RGB(186, 196, 210)); ui_disc(49, y + 9, 11, UI_WHITE); }
        ui_text(62, y + 5, 1, g[i].txt, d ? UI_GOODT : UI_INK);
        done += d;
    }
    sprintf(b, "%d OF %d DONE", done, NG);
    ui_text(40, top + 165, 1, b, UI_INK);
    ui_bar(124, top + 165, 156, 7, done * 100 / NG, UI_GREEN);
    ui_hints(160, top + 180, "L1 FIRST DAYS|R1 PACK GOALS|O BACK", 1);
}

// ---- SWITCH SIM (Bustin\' Out): everyone in the household on one card; take over any of them, or tell one to wait ----
static int sw_sel, sw_back, sw_t;
static void sw_open(int back) { sw_sel = player; sw_back = back; sw_t = 0; state = ST_SWITCH; audio_voice(VOICE_AGREE); }
static void sw_update(void) {
    sw_t++;
#ifdef AUTO_SWITCH
    if (sw_t == 150) { sw_sel = 1; sim_set_player(1); sim_hold |= 4; state = ST_LIFE; return; }   // (test builds: play the second housemate)
#endif
    int col = sw_sel & 1, row = sw_sel >> 1;
    if (NAVP(PAD_LEFT) && col) sw_sel--;
    else if (NAVP(PAD_RIGHT) && !col && sw_sel + 1 < nsims) sw_sel++;
    if (NAVP(PAD_UP) && row) sw_sel -= 2;
    else if (NAVP(PAD_DOWN) && sw_sel + 2 < nsims) sw_sel += 2;
    if (PRESSED(PAD_L1) || PRESSED(PAD_R1)) { int d = PRESSED(PAD_R1) ? 1 : nsims - 1; sw_sel = (sw_sel + d) % nsims; }
    if (PRESSED(PAD_CIRCLE) || PRESSED(PAD_START) || PRESSED(PAD_R3)) { state = sw_back; return; }
    if (PRESSED(PAD_CROSS)) {
        if (sw_sel == player) { state = sw_back; return; }
        if (sim_playable(sw_sel)) { sim_set_player(sw_sel); audio_voice(VOICE_YEHA); state = ST_LIFE; sim_note(sims[player].bore.first); return; }
        audio_voice(VOICE_NAH);
    }
    if (PRESSED(PAD_SQUARE) && sw_sel != player && sim_playable(sw_sel)) { sim_hold ^= (u8)(1u << sw_sel); audio_voice(VOICE_AGREE); }   // free will on / off
}
static void sw_draw(void) {
    menu_bg(0);
    int top = ui_window(6, 6, 308, 226, "SWITCH SIM", IC_PEOPLE);
    for (int i = 0; i < nsims; i++) {
        const Sim *s = &sims[i]; int x = 12 + (i & 1) * 150, y = top + (i >> 1) * 48, sel = i == sw_sel, ok = sim_playable(i);
        ui_round(x, y, 146, 44, 7, sel ? UI_HILITE : UI_CARD, sel ? UI_RGB(190, 222, 248) : UI_CARD2, 0);
        int m = s->mood; u32 mc = m > 15 ? UI_GREEN : m > -15 ? UI_AMBER : UI_RED;
        ui_disc(x + 20, y + 22, 18, ok ? mc : UI_LINE); ui_disc(x + 20, y + 22, 15, UI_RGB(250, 252, 255)); draw_face_k(x + 12, y + 14, m, 1);
        ui_text(x + 42, y + 4, 1, s->bore.first, ok ? UI_INK : UI_SOFT);
        ui_textfit(x + 42, y + 15, 100, sim_life_text(s, 1), UI_SOFT);
        ui_bar(x + 42, y + 31, 34, 6, CLAMP((m + 100) / 2, 0, 100), mc);
        const char *tag = i == player ? "YOU" : s->bore.stage == AG_BABY ? "BABY" : s->away ? "AT SCHOOL" : ((sim_hold >> i) & 1) ? "WAITING" : "FREE WILL";
        ui_badge(x + 80, y + 28, tag, i == player ? UI_BLUE : ((sim_hold >> i) & 1) ? UI_AMBER : UI_CARD2, i == player ? UI_WHITE : UI_INK);
    }
    ui_hints(160, top + 198, "X PLAY THEM|SQ WAIT OR FREE WILL|O BACK", 1);
}
// ---- the Bore panel: MOOD / WANTS / SKILLS / PEOPLE / JOB tabs (the Sims 2 panel) ----
static const char *const panelTab[7] = { "MOOD", "WANTS", "SKILLS", "PEOPLE", "JOB", "TRAITS", "LEGACY" };
#include "legacy_history_ui.h"
static void panel_update(void) {
    int tabs=legacy_origin.present?7:6;
    if(panel_tab>=tabs)panel_tab=0;
    if (PRESSED(PAD_R1) || NAVP(PAD_RIGHT)) panel_tab = (panel_tab + 1) % tabs;
    if (PRESSED(PAD_L1) || NAVP(PAD_LEFT)) panel_tab = (panel_tab + tabs-1) % tabs;
    if(panel_tab==6){
        int count=legacy_archive_count(&legacy_origin);
        if(legacy_history_index>=count)legacy_history_index=0;
        if(PRESSED(PAD_TRIANGLE)){legacy_history_index=(legacy_history_index+1)%count;legacy_history_page=0;}
        if(PRESSED(PAD_UP))legacy_history_page=(legacy_history_page+2)%3;
        if(PRESSED(PAD_DOWN)||PRESSED(PAD_CROSS))legacy_history_page=(legacy_history_page+1)%3;
    }
    if (panel_tab == 5) { int nm = 0; for (int i = 0; i < nsims; i++) nm |= tr_names_missing(sims[i].tr); if (nm) { loading("TRAIT NAMES", 50); if ((ovl = ovl_load("CREATE.OVL"))) { ovl->open(3); ovl = 0; ovl_leave(); } } }   // (the names of assigned traits are in CREATE.OVL: they are read in once, behind a loading frame, when the page that shows them opens)
    if (panel_tab == 5 && PRESSED(PAD_CROSS)) { if ((ovl = ovl_load("CREATE.OVL"))) { ovl->open(2); state = ST_SPACE; } else audio_voice(VOICE_NAH); return; }   // (the full list of traits and wishes: the page in CREATE.OVL)
    if (PRESSED(PAD_SELECT)) sw_open(ST_PANEL);
    if (PRESSED(PAD_CIRCLE)) state = ST_PAUSE;
    if (PRESSED(PAD_START)) state = ST_LIFE;
}
static const s8 panelIc[7] = { IC_SMILE, IC_STAR, IC_BOOK, IC_HEART, IC_CASE, IC_BOLT, IC_STAR };
static void panel_draw(void) {   // the Bore panel: who they are and how they feel up top, then five tabs
    menu_bg(0);
    Sim *s = &sims[player];
    char b[64], t[32];
    sprintf(b, "%s %s", s->bore.first, s->bore.last);
    int top = ui_window(4, 4, 312, 232, b, IC_ARROW);
    int m = s->mood;
    u32 moodc = m > 15 ? UI_GREEN : m > -15 ? UI_AMBER : UI_RED, moodt = m > 15 ? UI_GOODT : m > -15 ? UI_GOLDT : UI_BADT;
    ui_disc(24, top + 10, 24, moodc); ui_disc(24, top + 10, 20, UI_RGB(250, 252, 255));
    draw_face_k(16, top + 2, m, 1);
    sprintf(b, "%s", sim_life_text(s, 1)); ui_text(42, top, 1, b, UI_SOFT);
    {   // growing up: the next birthday
        int L = sim_stage_len(s->bore.stage), x = 42 + ui_tw(1, b) + 8;
        if (s->bday) ui_badge_i(x, top - 2, IC_CAKE, "BIRTHDAY TODAY!", UI_RGB(255, 186, 40), UI_WHITE);
        else if (L && s->bore.stage < AG_ELDER) { int d = MAX(1, L - s->age_days); sprintf(t, "BIRTHDAY IN %d DAY%s", d, d > 1 ? "S" : ""); ui_text(x, top, 1, t, UI_BLUE2); }
    }
    const char *mood = m > 50 ? "STOKED" : m > 15 ? "HAPPY" : m > -15 ? "FINE" : m > -50 ? "SAD" : "MISERABLE";
    ui_text(42, top + 11, 1, mood, moodt);
    ui_text(42 + ui_tw(1, mood) + 8, top + 11, 1, look_asp_name(s->bore.asp), UI_SOFT);
    ui_meter(176, top + 11, 130, m);
    int kid = s->bore.stage == AG_CHILD || s->bore.stage == AG_TEEN;   // (a kid's fifth tab is SCHOOL)
    int tabs=legacy_origin.present?7:6;if(panel_tab>=tabs)panel_tab=0;
    for (int i = 0, x = 10; i < tabs; i++) {   // the tabs: a picture and a word, the open one blue and wide (the others: the picture)
        const char *tn = i == 4 && kid ? "SCHOOL" : panelTab[i];
        int on = i == panel_tab, tw = on ? 72 : (tabs==7?38:44), w = 15 + ui_tw(1, tn), x0 = x + (tw - 1 - (on ? w : 12)) / 2;
        ui_round(x, top + 25, tw - 1, 17, 6, on ? UI_RGB(70, 176, 238) : UI_RGB(238, 243, 249), on ? UI_BLUE2 : UI_RGB(222, 229, 238), 0);
        ui_icon(x0, top + 27, i == 4 && kid ? IC_BOOK : panelIc[i], on ? UI_WHITE : UI_BLUE);
        if (on) ui_text(x0 + 15, top + 30, 1, tn, UI_WHITE);
        x += tw;
    }
    int y0 = top + 50;
    if (panel_tab == 0) {   // MOOD: every motive, and what is lifting or dragging the mood
        static const s8 nic[NEED_N] = { IC_FOOD, IC_DROP, IC_BED, IC_BUBBLES, IC_SOFA, IC_SMILE, IC_CHAT, IC_HOUSE };
        ui_section(12, y0, 138, "MOTIVES");
        for (int n = 0; n < NEED_N; n++) { int v = sim_need_val(s, n), y = y0 + 12 + n * 13, r, g, bb; need_rgb(v, &r, &g, &bb);
            ui_icon(12, y - 2, nic[n], v < 20 ? UI_BADT : UI_SOFT);
            ui_text(28, y, 1, sim_need_name(n), v < 20 ? UI_BADT : UI_INK);
            ui_bar(84, y, 66, 7, v, UI_RGB(r, g, bb)); }
        ui_section(162, y0, 144, "MOODLETS");
        int y = y0 + 13, any = 0;
        for (int i = 0; i < 6; i++) if (s->ml[i].id) { int v = s->ml[i].val;
            ui_round(162, y - 3, 144, 13, 4, v >= 0 ? UI_RGB(234, 249, 234) : UI_RGB(252, 234, 232), v >= 0 ? UI_RGB(214, 240, 214) : UI_RGB(246, 214, 210), 0);
            ui_text(168, y, 1, sim_moodlet_name(s->ml[i].id), UI_INK);
            sprintf(b, "%s%d", v > 0 ? "+" : "", v); ui_text(300 - ui_tw(1, b), y, 1, b, v >= 0 ? UI_GOODT : UI_BADT);
            y += 15; any = 1; }
        if (!any) ui_text(168, y, 1, "FEELING PRETTY ORDINARY", UI_SOFT);
        { const char *tr[3]; int n = sim_traits(s, tr), x = 12;
          if (n) { ui_text(x, 200, 1, "TRAITS", UI_SOFT); x += ui_tw(1, "TRAITS") + 6;
                   for (int i = 0; i < n; i++) { ui_badge(x, 198, tr[i], UI_RGB(206, 226, 248), UI_BLUE2); x += ui_tw(1, tr[i]) + 14; } } }
    } else if (panel_tab == 1) {   // WANTS: the aspiration meter, four wants, two fears
        static const u32 lvT[4] = { UI_BADT, UI_GOODT, UI_GOLDT, UI_RGB(70, 100, 150) };
        int lv = wants_level(s);
        ui_section(12, y0, 294, "ASPIRATION");
        ui_bar(12, y0 + 11, 294, 9, 100 * s->asp_pts / ASP_MAX, UI_RGB(aspLvCol[lv][0], aspLvCol[lv][1], aspLvCol[lv][2]));
        for (int k = 1; k < 4; k++) gfx_rect(12 + 294 * (k == 1 ? 3000 : k == 2 ? 7000 : 10000) / ASP_MAX, y0 + 10, 1, 11, 120, 132, 150, 0);
        sprintf(b, "%s%s", aspLvNm[lv], lv == 3 ? " - NOTHING CAN BRING THEM DOWN" : wants_desperate(s) ? " - DESPERATE" : "");
        ui_text(12, y0 + 24, 1, b, lvT[lv]);
        ui_section(12, y0 + 37, 294, "WANTS");
        for (int i = 0; i < 4; i++) { int y = y0 + 49 + i * 13; wants_text(s, i, t); if (!t[0]) continue;
            ui_icon(12, y - 2, IC_STAR, UI_AMBER); ui_text(28, y, 1, t, UI_INK);
            sprintf(b, "+%d", s->want[i].pts); ui_badge(306 - ui_tw(1, b) - 10, y - 2, b, UI_GREEN, UI_WHITE); }
        ui_section(12, y0 + 102, 294, "FEARS");
        for (int i = 0; i < 2; i++) { int y = y0 + 114 + i * 13; fears_text(s, i, t); if (!t[0]) continue;
            ui_icon(12, y - 2, IC_BOLT, UI_RED); ui_text(28, y, 1, t, UI_INK);
            sprintf(b, "-%d", s->fear[i].pts); ui_badge(306 - ui_tw(1, b) - 10, y - 2, b, UI_RED, UI_WHITE); }
    } else if (panel_tab == 2) {   // SKILLS and PERSONALITY
        static const char *const skNm[8] = { "COOKING", "BODY", "FUN", "LOGIC", "CHARISMA", "CREATIVITY", "MECHANICAL", "FARMING" };
        int raw[13] = { s->skill_cook, s->skill_body, s->skill_fun, s->skill_logic, s->skill_char, s->skill_creat, s->skill_mech, s->skill_farm, s->skill_band[0], s->skill_band[1], s->skill_band[2], s->skill_band[3], s->skill_band[4] };
        static const u32 skCol[8] = { UI_RGB(236, 160, 40), UI_RGB(220, 90, 70), UI_RGB(70, 176, 238), UI_RGB(120, 90, 210), UI_RGB(236, 110, 160), UI_RGB(60, 190, 150), UI_RGB(130, 140, 150), UI_RGB(110, 180, 70) };
        ui_section(12, y0, 294, "SKILLS");
        for (int i = 0; i < 13; i++) { int col = i < 7 ? 0 : 1, row = i < 7 ? i : i - 7, x = col ? 160 : 12, y = y0 + 11 + row * 9, lv = wants_skill_level(raw[i]);
            ui_fit_box(x, y - 1, col ? 80 : 66, 9, TX_LEFT | TX_MID, i < 8 ? skNm[i] : band_skill_name[i - 8], UI_INK); ui_bar(x + (col ? 84 : 68), y + 1, col ? 40 : 56, 6, lv * 10, i < 8 ? skCol[i] : UI_RED); sprintf(b, "%d", lv); ui_text_box(x + (col ? 128 : 128), y - 1, 12, 9, TX_RIGHT | TX_MID, 1, b, UI_SOFT); }
        ui_section(12, y0 + 74, 294, "PERSONALITY");
        for (int i = 0; i < TR_N; i++) { int y = y0 + 85 + i * 10;
            ui_text(12, y, 1, look_trait_name(i), UI_INK); ui_pips(108, y, s->bore.tr[i], 10, UI_BLUE); }
    } else if (panel_tab == 3) {   // PEOPLE: how everyone else in the house feels about you (the daily relationship)
        int row = 0;
        for (int j = 0; j < nsims; j++) {
            if (j == player) continue;
            int y = y0 + row * 25, rs = s->rel[j], mm = sims[j].mood;
            if (y > 172) break;
            ui_round(10, y, 300, 23, 6, UI_WHITE, UI_PANEL, 0);
            ui_disc(23, y + 11, 21, mm > 15 ? UI_GREEN : mm > -15 ? UI_AMBER : UI_RED); ui_disc(23, y + 11, 17, UI_RGB(250, 252, 255));
            draw_face_k(15, y + 3, mm, 1);
            {   // the name, what they are to you (the family tree), and their stage of life
                const char *rl = sim_relation(player, j), *sg = sims[j].away ? "AT SCHOOL" : sim_life_text(&sims[j], 0);
                sprintf(b, "%s %s", sims[j].bore.first, sims[j].bore.last);
                if (40 + ui_tw(1, b) + (rl ? ui_tw(1, rl) + 6 : 0) + 6 + ui_tw(1, sg) > 214) strcpy(b, sims[j].bore.first);
                int x = 40; ui_text(x, y + 3, 1, b, UI_INK); x += ui_tw(1, b) + 6;
                if (rl) { ui_text(x, y + 3, 1, rl, UI_BLUE2); x += ui_tw(1, rl) + 6; }
                if (x + ui_tw(1, sg) <= 214) ui_text(x, y + 3, 1, sg, UI_SOFT);
            }
            ui_meter(40, y + 13, 170, rs);
            gfx_rect(40 + 1 + 84 + 42, y + 12, 1, 9, 236, 176, 40, 0);   // (a friend at 50)
            const char *lab = rs >= 50 ? "FRIEND" : rs >= 15 ? "PALS" : rs > -15 ? "STRANGERS" : rs > -50 ? "DISLIKED" : "ENEMY";
            u32 lc = rs >= 50 ? UI_GREEN : rs >= 15 ? UI_RGB(110, 190, 110) : rs > -15 ? UI_RGB(150, 160, 176) : rs > -50 ? UI_AMBER : UI_RED;
            ui_badge(220, y + 6, lab, lc, UI_WHITE);
            row++;
        }
        if (!row) ui_text(14, y0, 1, "NOBODY ELSE LIVES HERE", UI_SOFT);
        if (baby_due >= 0) { int d = MAX(1, (baby_due - life_minutes() + 1439) / 1440);   // a baby on the way
            sprintf(b, "A BABY IS ON THE WAY: %d DAY%s TO GO", d, d > 1 ? "S" : "");
            ui_icon(12, 199, IC_BABY, UI_RGB(236, 120, 160)); ui_text(28, 201, 1, b, UI_RGB(200, 70, 120)); }
        else { ui_icon(12, 199, IC_HEART, UI_RED);
            ui_text(28, 201, 1, "CHAT, JOKE AND HUG TO MAKE FRIENDS. 50 IS A FRIEND.", UI_SOFT); }
    } else if (panel_tab == 5) {   // TRAITS: the ten slots (six always, four that open with progress), the lifetime wish
        const TrState *tt = s->tr; int st = s->bore.stage, ns = tr_nslots(st), au = tt->f & TF_AUTO;
        ui_section(12, y0, 294, au ? "TRAITS: FROM THEIR PERSONALITY" : "TRAITS");
        for (int k = 0; k < TR_SLOTS; k++) {
            int x = k < 5 ? 12 : 164, y = y0 + 14 + (k % 5) * 13, id = tt->tid[k], ch = id >= TR_FIRST_CHEAT;
            if (id) { const char *nm = tr_names_of(tt)[k]; ui_icon(x, y - 2, ch ? IC_BOLT : id >= TR_FIRST_EARN ? IC_STAR : IC_SMILE, ch ? UI_RED : id >= TR_FIRST_EARN ? UI_AMBER : UI_BLUE);
                      ui_textfit(x + 16, y, 128, nm[0] ? nm : "A WON TRAIT", ch ? UI_BADT : UI_INK); }
            else if (k < ns) { ui_round(x + 3, y, 9, 9, 3, UI_CARD2, UI_CARD2, 0); ui_textfit(x + 16, y, 128, "OPEN SLOT", UI_SOFT); }
            else { ui_icon(x, y - 2, IC_LOCK, UI_LINE); ui_textfit(x + 16, y, 128, k < TR_BASE ? "WHEN OLDER" : st < TR_UNL_STAGE || k - TR_BASE < tr_unl ? "WHEN A TEEN" : tr_unl_text[k - TR_BASE], UI_SOFT); }
        }
        { int need = 0, pr = tr_wish_prog(tt, &need); ui_section(12, y0 + 84, 294, au ? "THEIR WISH (FROM THEIR PERSONALITY)" : "LIFETIME WISH");
          if (need) { ui_bar(12, y0 + 98, 200, 9, MIN(100, 100 * pr / need), UI_GREEN); sprintf(b, "%d OF %d", MIN(pr, need), need); ui_text(220, y0 + 98, 1, b, UI_INK); }
          else ui_text(12, y0 + 98, 1, au ? (st < AG_CHILD ? "NO WISH UNTIL THEY ARE A CHILD" : "NO WISH RIGHT NOW") : "NO WISH CHOSEN YET", UI_SOFT);
          ui_hints(160, y0 + 118, au ? "X ALL TRAITS|L1 R1 TAB" : "X ALL TRAITS AND WISHES|L1 R1 TAB", 1); }
    } else if (panel_tab == 6) {
        int count=legacy_archive_count(&legacy_origin);
        if(legacy_history_index>=count)legacy_history_index=0;
        legacy_history_draw(legacy_archive_at(&legacy_origin,legacy_history_index),y0);
    } else if (kid) {   // SCHOOL: the grade, today at school, the homework, the report card
        int g = s->grade, sd = clock_day < 5 && day_count > 0;   // (no school on the day you move in)
        u32 gc = g >= 85 ? UI_GREEN : g >= 70 ? UI_RGB(70, 176, 238) : g >= 55 ? UI_AMBER : UI_RED;
        ui_icon_disc(30, y0 + 13, 28, IC_BOOK, UI_BLUE, UI_WHITE);
        ui_text(52, y0 + 1, 2, s->bore.stage == AG_CHILD ? "GRADE SCHOOL" : "HIGH SCHOOL", UI_INK);
        sprintf(b, "GRADE %s", sim_grade(g)); ui_badge(52, y0 + 16, b, gc, UI_WHITE); int bw = ui_tw(1, b) + 10;
        ui_text(52 + bw + 8, y0 + 18, 1, g >= 85 ? "TOP OF THE CLASS" : g >= 70 ? "DOING WELL" : g >= 55 ? "GETTING BY" : g >= 40 ? "FALLING BEHIND" : "FAILING", UI_SOFT);
        ui_text(12, y0 + 34, 1, "THE BUS AT 8 AM, HOME AT 3 PM, MON - FRI", UI_SOFT);
        ui_section(12, y0 + 48, 294, "TODAY");
        ui_text(12, y0 + 60, 1, "SCHOOL", UI_INK);
        ui_text(96, y0 + 60, 1, !sd ? "NO SCHOOL TODAY" : s->away ? "AT SCHOOL NOW" : clock_min < 480 ? "THE BUS COMES AT 8" : clock_min >= 900 ? "DONE FOR THE DAY" : "SKIPPED TODAY",
                sd && !s->away && clock_min >= 480 && clock_min < 900 ? UI_BADT : UI_INK);
        ui_text(12, y0 + 74, 1, "HOMEWORK", UI_INK);
        if (s->homework) ui_badge_i(96, y0 + 72, IC_TICK, "DONE", UI_GREEN, UI_WHITE);
        else ui_text(96, y0 + 74, 1, sd ? "NOT YET: X ON A DESK OR A BOOKSHELF" : "NONE TODAY", sd ? UI_BADT : UI_SOFT);
        ui_section(12, y0 + 88, 294, "REPORT CARD");
        ui_bar(12, y0 + 100, 294, 9, g, gc);
        { static const u8 cut[5] = { 0, 40, 55, 70, 85 }; static const char *const gl[5] = { "F", "D", "C", "B", "A" };
          for (int k = 0; k < 5; k++) { int x = 12 + 294 * cut[k] / 100; if (k) gfx_rect(x, y0 + 99, 1, 11, 120, 132, 150, 0);
              int nx = 12 + 294 * (k < 4 ? cut[k + 1] : 100) / 100; ui_textc((x + nx) / 2, y0 + 112, 1, gl[k], k == (g >= 85 ? 4 : g >= 70 ? 3 : g >= 55 ? 2 : g >= 40 ? 1 : 0) ? UI_INK : UI_SOFT); } }
        ui_text(12, y0 + 124, 1, "HOMEWORK EVERY SCHOOL DAY KEEPS THE GRADES UP", UI_SOFT);
    } else {   // JOB: the career, the level, the pay, today's shift, the run of good days and strikes
        char t2[40]; int len = job_shift_len();
        if (job_none) { ui_icon_disc(30, y0 + 13, 28, IC_CASE, UI_RGB(150, 156, 170), UI_WHITE); ui_text(52, y0 + 1, 2, "LOOKING FOR WORK", UI_INK);
                        ui_wrap(12, y0 + 34, 296, 3, "NO JOB YET. THE PHONE'S JOBS HAS TODAY'S CLASSIFIEDS, AND A SMARTPHONE OR THE COMPUTER HAS THEM ALL.", UI_SOFT); }
        else {
        ui_icon_disc(30, y0 + 13, 28, carIc[job_car], UI_BLUE, UI_WHITE);
        ui_text(52, y0 + 1, 2, job_title(), UI_INK);
        sprintf(b, "LEVEL %d OF 5", job_level); ui_badge(52, y0 + 16, b, UI_BLUE, UI_WHITE);
        sprintf(b, "$%d A SHIFT", job_pay()); ui_text(140, y0 + 18, 1, b, UI_GOODT);
        shift_text(t2, job_car); sprintf(b, "%s, %s", job_place, t2); ui_text(12, y0 + 34, 1, b, UI_SOFT);
        ui_section(12, y0 + 48, 294, "TODAY");
        ui_text(12, y0 + 60, 1, "SHIFT DONE", UI_INK); ui_bar(96, y0 + 60, 210, 7, MIN(100, job_worked * 100 / len), UI_GREEN);
        ui_text(12, y0 + 74, 1, "GOOD DAYS", UI_INK); ui_pips(96, y0 + 74, job_days_good, 3, UI_GREEN); ui_text(140, y0 + 74, 1, "3 IN A ROW: PROMOTED", UI_SOFT);
        ui_text(12, y0 + 88, 1, "STRIKES", UI_INK); ui_pips(96, y0 + 88, job_strikes, 3, UI_RED); ui_text(140, y0 + 88, 1, "3 STRIKES: DEMOTED", UI_SOFT);
        ui_section(12, y0 + 102, 294, "MONEY");
        sprintf(b, "$%ld", cash); ui_text(12, y0 + 114, 2, b, UI_GOODT);
        ui_text(110, y0 + 117, 1, "BILLS: $800 EVERY MIDNIGHT", UI_SOFT);
        }
    }
    gfx_rect(10, 212, 300, 1, 200, 210, 222, 0);
    ui_hints(160, 217, "L1 R1 TAB|SEL NEXT BORE|O BACK", 1);
}

// ---- the creator ----
// ---- the name keyboard (a letter grid, like the PC games' name boxes on a pad): the Bore's name, the capital's name ----
static char *nk_buf; static int nk_cap, nk_back, nk_r, nk_c, nk_t; static const char *nk_title; static void (*nk_done)(void);
static char nk_text[24];
static const char nk_keys[4][11] = { "ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ0123", "456789 -'." };
static void confirm_update(void) {
    cf_t++;
    if (cf_n) { if (PRESSED(PAD_UP)) cf_sel = (cf_sel + cf_n - 1) % cf_n; if (PRESSED(PAD_DOWN)) cf_sel = (cf_sel + 1) % cf_n; }
    else if (PRESSED(PAD_LEFT) || PRESSED(PAD_RIGHT) || PRESSED(PAD_UP) || PRESSED(PAD_DOWN)) cf_sel ^= 1;
    if (PRESSED(PAD_CIRCLE)) { state = cf_back; return; }
    if (PRESSED(PAD_CROSS) && cf_n) { state = cf_back; if (cf_sel < cf_n - 1) cf_pick(cf_sel); return; }
    if (PRESSED(PAD_CROSS)) { state = cf_back; if (cf_sel == 0 && cf_yes) { audio_voice(VOICE_AGREE); cf_yes(); } }
}
static void confirm_draw(void) {
    if (cf_back == ST_NHOOD) { gfx_set_clear(188, 204, 222); gfx_camera_update(); ui_backdrop(); } else if (cf_back == ST_NHED) { ne_draw(); ui_dim(); } else { life_draw(); ui_dim(); }
    int nl = ui_wrap_n(236, cf_body), h = 38 + nl * 10 + (cf_n ? cf_n * 22 : 20);
    int top = ui_window(30, 120 - h / 2 - 10, 260, h + 20, cf_title, IC_HELP);
    ui_wrap(42, top + 4, 236, 6, cf_body, UI_INK);
    int by = top + 10 + nl * 10;
    if (cf_n) { for (int i = 0; i < cf_n; i++) ui_button(42, by + i * 22, 236, 18, cf_lab[i], i == cf_n - 1 ? IC_BX + 1 : IC_HOUSE, i == cf_sel); return; }
    ui_button(42, by, 112, 18, "YES", IC_TICK, cf_sel == 0);
    ui_button(166, by, 112, 18, "NO, GO BACK", IC_BX + 1, cf_sel == 1);
}
static void name_open(char *buf, int cap, const char *title, void (*done)(void)) {   // edit buf (at most cap letters); done runs when it is kept
    nk_buf = buf; nk_cap = MIN(cap, 23); nk_title = title; nk_done = done; nk_back = state; nk_r = 0; nk_c = 0; nk_t = 0;
    strncpy(nk_text, buf, nk_cap); nk_text[nk_cap] = 0;
    state = ST_NAME;
}
static void name_update(void) {
    nk_t++;
    int len = (int)strlen(nk_text);
    if (PRESSED(PAD_UP)) nk_r = (nk_r + 4) % 5;
    if (PRESSED(PAD_DOWN)) nk_r = (nk_r + 1) % 5;
    if (PRESSED(PAD_LEFT)) nk_c = (nk_c + 9) % 10;
    if (PRESSED(PAD_RIGHT)) nk_c = (nk_c + 1) % 10;
    if (PRESSED(PAD_CIRCLE)) { state = nk_back; return; }                         // (left as it was)
    if (PRESSED(PAD_SQUARE) && len) { nk_text[len - 1] = 0; return; }
    int done = PRESSED(PAD_START);
    if (PRESSED(PAD_CROSS)) {
        if (nk_r < 4) { if (len < nk_cap) { nk_text[len] = nk_keys[nk_r][nk_c]; nk_text[len + 1] = 0; } }
        else if (nk_c < 4) { if (len) nk_text[len - 1] = 0; }                     // DELETE
        else done = 1;                                                            // DONE
    }
    if (done) {
        while (nk_text[0] == ' ') memmove(nk_text, nk_text + 1, strlen(nk_text));
        len = (int)strlen(nk_text); while (len && nk_text[len - 1] == ' ') nk_text[--len] = 0;
        if (!len) { audio_voice(VOICE_NAH); return; }                           // (a name, at least a letter)
        strcpy(nk_buf, nk_text); state = nk_back; audio_voice(VOICE_AGREE);
        if (nk_done) nk_done();
    }
}
static void name_draw(void) {
    gfx_set_clear(188, 204, 222);
    gfx_camera_update();
    ui_backdrop();
    int top = ui_window(20, 26, 280, 186, nk_title, IC_BRUSH);
    ui_round(30, top + 2, 260, 20, 6, UI_WHITE, UI_PANEL, 0);
    char b[32]; snprintf(b, sizeof b, "%s%s", nk_text, (nk_t >> 4) & 1 ? "_" : " ");
    ui_text(38, top + 8, 1, b, UI_INK);
    sprintf(b, "%d/%d", (int)strlen(nk_text), nk_cap); ui_text(282 - ui_tw(1, b), top + 8, 1, b, UI_SOFT);
    for (int r = 0; r < 4; r++) for (int c = 0; c < 10; c++) {
        int x = 34 + c * 25, y = top + 30 + r * 22, on = r == nk_r && c == nk_c;
        ui_round(x, y, 22, 19, 4, on ? UI_BLUE : UI_PANEL, on ? UI_BLUE2 : UI_HILITE, 0);
        char k[2] = { nk_keys[r][c], 0 }; if (k[0] == ' ') { k[0] = '_'; }
        ui_textc(x + 11, y + 6, 1, k, on ? UI_WHITE : UI_INK);
    }
    { int y = top + 30 + 4 * 22; int on = nk_r == 4;
      ui_button(34, y, 97, 18, "DELETE", IC_BX + 3, on && nk_c < 4);
      ui_button(140, y, 144, 18, "DONE", IC_TICK, on && nk_c >= 4); }
    ui_hints(160, top + 152, "X TYPE|SQ DELETE|START DONE|O CANCEL", 1);
}
// CREATE A BORE is CREATE.OVL (src/create_ui.c): the seven steps, the category tabs, the dice, the summary. It edits `edit` and sets
// where the studio camera looks (cas_*); this file draws the studio and the Bore, and runs the name keyboard it asks for.
#include "legacy_ui.h"
static void create_open(int from) {   // the studio is made (world_gen_studio): ask the questions
    li_reset(); prev_state = from; cas_go = -1;
#ifdef AUTO_CHEAT
    tr_cheat_ok = 1; sim_cheat_opt(1);   // (test builds: the cheat traits on)
#endif
    if (!(ovl = ovl_load("CREATE.OVL"))) { world_restore(); state = from == ST_LIFE ? ST_LIFE : ST_MENU; return; }
    ovl->open(from == ST_LIFE); state = ST_CREATE;
}
static void create_update(int steps) {
    int hd_ = ~btn & 0xffff, pr_ = hd_ & btn_prev;
    if (!ovl) { li_reset(); state = ST_MENU; return; }
    if (li_mode) { li_update(pr_); return; }
    li_check_draft();
#ifdef AUTO_FACE
    {   // (test builds: every face part in turn, a third of a second each, face on)
        static int t0 = -1, last = -1, cat = 0, item = 0; static const u8 ids[9] = { LK_EYES, LK_MOUTH, LK_BROW, LK_NOSE, LK_CHEEK, LK_GLASS, LK_X_MAKEUP, LK_X_LIPS, LK_EARS };
        if (t0 < 0) t0 = VSync(-1);
        int k_ = (VSync(-1) - t0) / 20;
        if (k_ != last && cat < 9) { last = k_;
            if (++item >= look_count(ids[cat])) { edit.look[ids[cat]] = ids[cat] == LK_EYES ? 1 : 0; cat++; item = 1; }
            if (cat < 9) { edit.look[ids[cat]] = (u8)item; if (ids[cat] == LK_X_MAKEUP) edit.look[LK_EYES] = 1; look_build(&edit); cas_go = 1; } }
        hd_ = pr_ = 0;
    }
#endif
#ifdef AUTO_WEAR
    {   // (test builds: every outfit in turn, a little over half a second each)
        static int t0 = -1, last = -1;
        if (t0 < 0) t0 = VSync(-1);
        int k_ = (VSync(-1) - t0) / 40;
        if (k_ != last) { last = k_; int t = 2 + k_ % (look_count(LK_X_THEME) - 2);
            edit.look[LK_X_THEME] = (u8)t; look_theme(&edit, t); look_build(&edit); cas_go = 3; }
        hd_ = pr_ = 0;
    }
#endif
    cas_rs = analog ? rs_x : 0;
    int r = ovl->update(hd_, pr_, steps);
    li_check_draft();
    if (r == 1) return;
    if (r == 5) { if (prev_state != ST_LIFE) li_open(); return; }
    if (r >= 3) { name_open(r == 3 ? edit.first : edit.last, NAME_LEN - 1, r == 3 ? "ENTER FIRST NAME" : "ENTER LAST NAME", 0); return; }
    world_restore();
    if (prev_state == ST_LIFE) ovl_leave(); else crowd_reset();
    ovl = 0;
    if (r == 2) {
        if (prev_state == ST_LIFE) { Sim *me = &sims[player]; if (me->bore.stage != edit.stage) { me->age_days = 0; me->bday = 0; }
            TexRef te = me->bore.tex_eye, tm = me->bore.tex_mouth; me->bore = edit; me->bore.tex_eye = te; me->bore.tex_mouth = tm; look_build(&me->bore);   // (on the Bore's own faces)
            crowd_forget(CROWD_MAX + player); state = ST_LIFE; }
        else if (prev_state == ST_MENU) city_create();
        else life_enter();
        audio_voice(VOICE_YAHOO);
    }
    else { li_reset(); if (prev_state != ST_LIFE) new_life_slot = -1; state = prev_state == ST_LIFE ? ST_LIFE : ST_MENU; }
}
#ifndef CAS_RES
#define CAS_RES (21 * 1024)
#endif
static void create_draw(void) {
    if (li_mode) { li_draw(); return; }
    // the studio: a little parlour with the Bore in the middle
    gfx_set_clear(14, 16, 24);
    gfx_set_ambient(86, 100);
    gfx_sky(0x6a5040u, 0xb09070u);                                           // a warm backdrop behind the windows
    int bx = 4 * TILE + TILE / 2, bz = -(5 * TILE + TILE / 2);              // the Bore stands on the rug
    cam_fx = bx - cas_fx; cam_fy = -cas_fy; cam_fz = bz;                     // (CREATE.OVL moves these: it shows in the left half, beside the panel)
    int yaw = 2048, pitch = cas_pitch, dist = cas_dist;
#ifdef HAIR_AUTO   // (test builds: every hair style in turn (HAIR_AUTO frames each) in the first colour, then every colour on style LONG, a beard on the last: no keys needed)
    { static int hf, lastk = -1; if (cas_step != 2) hf = 0; int k = hf++ / HAIR_AUTO, ns = NHAIR, nc = look_count(LK_HCOL);
      edit.stage = AG_ADULT; edit.look[LK_HAT] = 0; edit.look[LK_BEARD] = 0;
      if (k < ns) { edit.look[LK_HSTYLE] = (u8)k; edit.look[LK_HCOL] = 1; }
      else if (k < ns + nc) { edit.look[LK_HSTYLE] = 2; edit.look[LK_HCOL] = (u8)(k - ns); }
      else if (k < ns + nc + 2) { edit.look[LK_HSTYLE] = 0; edit.look[LK_HCOL] = 1; edit.look[LK_BEARD] = (u8)(k - ns - nc + 1); }
      else { edit.look[LK_HSTYLE] = (u8)(k - ns - nc - 2) % ns; edit.look[LK_HCOL] = 4; }   // (then the greys: the same styles, aged by the colour)
      if (k != lastk) { lastk = k; look_build(&edit); }
      cas_turn = HAIR_TURN; }
#endif
#ifdef HAIR_DEV   // (test builds: the camera right up to the head, for pictures of the hair)
#ifndef HAIR_FX
#define HAIR_FX 85
#define HAIR_FY 285
#define HAIR_PITCH 80
#endif
    { dist = HAIR_DEV; cam_fx = bx - HAIR_FX; cam_fy = -HAIR_FY; pitch = HAIR_PITCH; }
#endif
#ifdef BORE_DC
    dist = dist * 8 / 5;   // (the Dreamcast's projection shows the studio about twice as big)
#endif
    cam.at.vx = cam_fx; cam.at.vy = cam_fy; cam.at.vz = cam_fz;
    cam.eye.vx = cam_fx - ((isin(yaw) * ((dist * icos(pitch)) >> 12)) >> 12);
    cam.eye.vz = cam_fz - ((icos(yaw) * ((dist * icos(pitch)) >> 12)) >> 12);
    cam.eye.vy = cam_fy - ((dist * isin(pitch)) >> 12);
    gfx_camera_update();
    gfx_set_fog(0, 0);
    world_view_lvl = 0; world_roof_show = 0;
    world_reserve = CAS_RES; world_draw(4, 5, frame, 1); world_reserve = RESERVE_PEOPLE + RESERVE_UI;   // (the studio: one Bore and the panels, so the room keeps what the street's people would have had: with the street's reserve the 32 KB buffer left the room nothing and the studio was missing)
    VECTOR p; setVector(&p, bx, 0, bz);
    Gait g = { 0 }; g.clock = frame; g.mood = 60; g.phase = (frame * 90) & 4095; g.amp = 0;
    voxel_draw(&edit, &p, (2048 - cas_turn) & 4095, &g);   // (the face to the camera at cas_turn 0)
    gfx_shadow(&p, 70);
    if (ovl) ovl->draw();
    if(li_pending||li_changed)ui_textfit(8,226,304,li_pending?"LEGACY STATS READY ON KEEP":"DRAFT CHANGED: LEGACY STATS CLEARED",UI_WHITE);
}

// ---- build mode ----
static const char *const toolNm[NTOOL] = { "BUY", "ROOM", "WALL", "DOORS, WINDOWS", "FLOOR", "WALLPAPER", "ROOF" };
static const char openCh[4] = { 'D', 'E', 'f', 'e' };                       // the DOORS tool: what goes into a wall
static const char *const openNm[4] = { "DOOR", "WINDOW", "HIGH WINDOW", "TINTED WINDOW" };
static const u16 openCost[4] = { 100, 60, 50, 70 };
static const char *open_name(int i) { return openNm[i & 3]; }
static void build_say(const char *t) { strncpy(build_msg, t, 31); build_msg[31] = 0; build_msg_t = 150; build_msg_ok = 0; }
static void build_say_ok(const char *t) { build_say(t); build_msg_ok = 1; }
static void carry_return(void) {   // an item being moved goes back where it came from (or, if that is taken, sells)
    if (!build_carry) return;
    if (world_at_l(build_cl, build_cx, build_cy) == '.') { *world_cell(build_cl, build_cx, build_cy) = build_carry; if (items_rotates(build_carry)) *world_wall_cell(build_cl, build_cx, build_cy) = build_crot >= 0 ? (u8)(0x80 | build_crot) : 0; }
    else cash += items_cost(build_carry) * 3 / 4;
    build_carry = 0; world_touched();
}
static int is_wallish(char c) { return c == 'W' || c == 'w' || c == 'E' || c == 'e' || c == 'f' || c == 'D'; }
static int build_ok(int x, int y) { return world_zone != ZONE_CITY || world_own_lot(x, y) || world_prop_lot(x, y); }   // in SAN BOREAS: on your own lot (your home, or a property) only

static int foot_ok(char ch, int L, int x, int y, int rr) {   // a long thing (a bed) needs its far tiles free floor, nothing else lying over them
    int w, l; if (!items_foot(ch, &w, &l)) return 1;
    int keep = world_lvl; world_lvl = L;
    char *cell = world_cell(L, x, y), old = *cell; u8 *wc = world_wall_cell(L, x, y), oldw = *wc;
    *cell = ch; if (items_rotates(ch)) *wc = rr >= 0 ? (u8)(0x80 | rr) : (u8)(oldw & 0x7F);
    int r = world_item_facing(x, y) & 3;
    *cell = '.'; int ok = 1;
    for (int da = 0; da < w && ok; da++) for (int db = 0; db < l && ok; db++) {
        if (!(da | db)) continue;
        int tx = x + (r == 0 ? da : r == 1 ? db : r == 2 ? -da : -db), ty = y + (r == 0 ? db : r == 1 ? -da : r == 2 ? -db : da);
        if (tx < 0 || ty < 0 || tx >= MW || ty >= MH || *world_cell(L, tx, ty) != '.' || world_covered(tx, ty)) ok = 0;
    }
    *cell = old; *wc = oldw; world_lvl = keep; return ok;
}
static int is_covered(int L, int x, int y) { int keep = world_lvl, c; world_lvl = L; c = world_covered(x, y); world_lvl = keep; return c; }
static int room_rect(int *x0, int *y0, int *x1, int *y1) {   // the ROOM tool's rectangle: from the first corner to the cursor
    *x0 = MIN(room_ax, build_x); *x1 = MAX(room_ax, build_x); *y0 = MIN(room_ay, build_y); *y1 = MAX(room_ay, build_y);
    return *x1 - *x0 >= 2 && *y1 - *y0 >= 2 && *x1 - *x0 < 16 && *y1 - *y0 < 16;
}
static int room_opens(int L, int x0, int y0, int x1, int y1, int *ox, int *oy, char *oc) {   // where the ROOM tool puts its door and windows
    int n = 0; if (!room_open) return 0;
#define ADDOPEN(X, Y, C) do { char e_ = world_at_l(L, X, Y); if (n < 16 && (e_ == '.' || e_ == ' ')) { ox[n] = (X); oy[n] = (Y); oc[n] = (C); n++; } } while (0)
    int mid = (x0 + x1) / 2, midy = (y0 + y1) / 2;
    if (!L) ADDOPEN(mid, y1, 'D');   // (the front wall; upstairs there is no outside door)
    if (room_open > 1) { for (int x = x0 + 2; x <= x1 - 2; x += 3) if (x != mid || L) ADDOPEN(x, y0, 'E'); ADDOPEN(x0, midy, 'E'); ADDOPEN(x1, midy, 'E'); }
#undef ADDOPEN
    return n;
}
static int room_cost(int L, int x0, int y0, int x1, int y1) {   // new walls $50, floor $10 a tile, and the door and windows
    int c = 0;
    { int ox[16], oy[16], n; char oc[16]; n = room_opens(L, x0, y0, x1, y1, ox, oy, oc); for (int i = 0; i < n; i++) c += oc[i] == 'D' ? openCost[0] : openCost[1]; }
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        char ch = world_at_l(L, x, y);
        if (x == x0 || x == x1 || y == y0 || y == y1) { if (!is_wallish(ch)) c += 50; } else if (!(L && ch == ' ' && world_at_l(L - 1, x, y) == '|')) c += 10;
    }
    return c;
}
static void room_build(void) {   // walls round it with the wallpaper picked, the floor picked inside
    int x0, y0, x1, y1, L = build_lvl;
    if (!room_rect(&x0, &y0, &x1, &y1)) { build_say("A ROOM IS 3 TO 16 TILES A SIDE"); audio_voice(VOICE_NAH); return; }
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        if (!build_ok(x, y)) { build_say("BUILD ON YOUR OWN LOT ONLY"); audio_voice(VOICE_NAH); return; }
        char ch = world_at_l(L, x, y), below = L ? world_at_l(L - 1, x, y) : 'W';
        int edge = x == x0 || x == x1 || y == y0 || y == y1;
        if (L && ch == ' ' && below == '|' && !edge) continue;                                  // (a stairwell stays open)
        if (L && ch == ' ' && (below == ' ' || below == '|')) { build_say("NOTHING UNDER IT TO HOLD IT UP"); audio_voice(VOICE_NAH); return; }
        if (edge && !is_wallish(ch) && ch != '.' && ch != ' ') { build_say("SOMETHING IS IN THE WAY"); audio_voice(VOICE_NAH); return; }
        if (edge && !is_wallish(ch)) for (int i = 0; i < nsims; i++) if (sims[i].lvl == L && sim_tile_x(&sims[i]) == x && sim_tile_y(&sims[i]) == y) { build_say("SOMEONE IS STANDING THERE"); audio_voice(VOICE_NAH); return; }
    }
    int cost = room_cost(L, x0, y0, x1, y1);
    if (cash < cost) { char t[32]; sprintf(t, "THAT ROOM IS $%d", cost); build_say(t); audio_voice(VOICE_NAH); return; }
    int ox[16], oy[16], no; char oc[16]; no = room_opens(L, x0, y0, x1, y1, ox, oy, oc);   // (before anything changes)
    room_undo.on = 1; room_undo.L = L; room_undo.x0 = x0; room_undo.y0 = y0; room_undo.x1 = x1; room_undo.y1 = y1; room_undo.spent = cost;
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { int k = (y - y0) * 16 + (x - x0); room_undo.m[k] = world_at_l(L, x, y); room_undo.f[k] = *world_floor_cell(L, x, y); room_undo.w[k] = *world_wall_cell(L, x, y); }
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        char *c = world_cell(L, x, y);
        if (x == x0 || x == x1 || y == y0 || y == y1) { if (!is_wallish(*c)) { *c = 'W'; *world_wall_cell(L, x, y) = (u8)build_wp; } }
        else if (*c == ' ' && !(L && world_at_l(L - 1, x, y) == '|')) *c = '.';   // (not over the stairs)
        *world_floor_cell(L, x, y) = (u8)build_fl;
    }
    for (int i = 0; i < no; i++) { *world_cell(L, ox[i], oy[i]) = oc[i]; *world_wall_cell(L, ox[i], oy[i]) = (u8)build_wp; }
    cash -= cost; room_on = 0; world_touched(); audio_voice(VOICE_FINISHED);
    wants_event(&sims[player], W_BUY, 0);
    if (no) build_say_ok("ROOM BUILT. TRIANGLE UNDOES"); else build_say("ROOM BUILT. ADD A DOOR!");
}
static void room_undo_do(void) {   // take the last room back, and its cost
    if (!room_undo.on) { build_say("NOTHING TO UNDO"); audio_voice(VOICE_NAH); return; }
    for (int y = room_undo.y0; y <= room_undo.y1; y++) for (int x = room_undo.x0; x <= room_undo.x1; x++) {
        int k = (y - room_undo.y0) * 16 + (x - room_undo.x0);
        *world_cell(room_undo.L, x, y) = room_undo.m[k]; *world_floor_cell(room_undo.L, x, y) = room_undo.f[k]; *world_wall_cell(room_undo.L, x, y) = room_undo.w[k];
    }
    cash += room_undo.spent; room_undo.on = 0; world_touched(); audio_voice(VOICE_FINISHED); build_say_ok("ROOM UNDONE");
}
static int region_fill(int L, int sx, int sy) {   // the closed room round a tile, left in bfs_q: its tile count, or -1 when it is not closed (over 600 tiles, or out to the map's edge)
    char c0 = world_at_l(L, sx, sy); if (is_wallish(c0) || c0 == ' ') return -1;
    static const signed char dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
    memset(fill_seen, 0, MW * MH / 8 + 1);
    int qh = 0, qt = 0, id0 = sy * MW + sx; bfs_q[qt++] = (u16)id0; fill_seen[id0 >> 3] |= 1 << (id0 & 7);
    while (qh < qt) {
        int c = bfs_q[qh++], x = c % MW, y = c / MW;
        if (x <= 1 || y <= 1 || x >= MW - 2 || y >= MH - 2) return -1;
        for (int d = 0; d < 4; d++) {
            int nx = x + dx[d], ny = y + dy[d], id = ny * MW + nx; char ch = world_at_l(L, nx, ny);
            if (is_wallish(ch) || ch == ' ' || (fill_seen[id >> 3] >> (id & 7) & 1)) continue;
            fill_seen[id >> 3] |= 1 << (id & 7);
            if (qt >= 600) return -1;
            bfs_q[qt++] = (u16)id;
        }
    }
    return qt;
}
static void room_fill_tool(void) {   // TRIANGLE with the FLOOR tool: lay the floor over the whole room; with WALLPAPER: paper all its walls
    int L = build_lvl, n = region_fill(L, build_x, build_y);
    if (n < 0) { build_say("NOT A CLOSED ROOM"); audio_voice(VOICE_NAH); return; }
    if (build_tool == BT_FLOOR) {
        int cost = 0; for (int i = 0; i < n; i++) { int x = bfs_q[i] % MW, y = bfs_q[i] / MW; if (build_ok(x, y) && *world_floor_cell(L, x, y) != build_fl) cost += 10; }
        if (!cost) { build_say("ALREADY LIKE THAT"); audio_voice(VOICE_NAH); return; }
        if (cash < cost) { char t[32]; sprintf(t, "THE FLOOR IS $%d", cost); build_say(t); audio_voice(VOICE_NAH); return; }
        for (int i = 0; i < n; i++) { int x = bfs_q[i] % MW, y = bfs_q[i] / MW; if (build_ok(x, y)) *world_floor_cell(L, x, y) = (u8)build_fl; }
        cash -= cost; { char t[32]; sprintf(t, "FLOORED  -$%d", cost); build_say_ok(t); }
    } else {
        static const signed char dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
        int k = 0;
        for (int i = 0; i < n; i++) { int x = bfs_q[i] % MW, y = bfs_q[i] / MW;
            for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (build_ok(nx, ny) && is_wallish(world_at_l(L, nx, ny))) { u8 *w = world_wall_cell(L, nx, ny); if (*w != (u8)build_wp) { *w = (u8)build_wp; k++; } } } }
        if (!k) { build_say("ALREADY PAPERED"); audio_voice(VOICE_NAH); return; }
        build_say_ok("ROOM PAPERED");
    }
    world_touched(); audio_voice(VOICE_FINISHED);
}
static int floor_supported(int l, int x, int y) {   // an upper floor needs something under it, or a floor beside it on its own storey
    if (l == 0) return 1;
    char below = world_at_l(l - 1, x, y);
    if (below != ' ' && below != '|') return 1;
    static const signed char dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
    for (int k = 0; k < 4; k++) { char c = world_at_l(l, x + dx[k], y + dy[k]); if (c != ' ') return 1; }
    return 0;
}
// ---- the catalog (Sims buy mode): the items in tabs, a scrolling list with prices ----
#define NCAT 10
static const char *const catNm[NCAT] = { "SEATS, BEDS", "TABLES, STORAGE", "KITCHEN, BATH", "FUN AND TECH", "DECOR, PLANTS", "GARDEN, OUTDOOR", "SKATE", "BOREAGOTCHI", "PARTY", "SPECIAL" };
static const char *const catSet[NCAT - 1] = {
    "CUh;S<N%z\x81" "\220\221\222\223\250" ,
    "tdibyK?#O" "\225\226\227\230\231\232\233" ,
    "F/:cTH,->&Y`" "\234\235\237" ,
    "vARj[!$()QImn]_{" "\240\241\242\243\244\245\246\247\251" ,
    "rlpZVqo}" "\252\253\254\255\256\257\260\261" ,
    "gus*036~\"" "\224\236\262\263\264\265\266\267\270\271\272\273\274\275" ,
    "=LJXM159GB",
    "\276\277\300\301\302\303\304\305\306",
    "\307\310\311\312\313\314\315\316" };
#ifdef BORE_DC
static int item_cat(char ch) { if ((u8)ch >= 0xF7 && (u8)ch <= 0xFC) return (u8)ch == 0xF9 || (u8)ch >= 0xFB ? 4 : 3; /* (the Dreamcast set: tech, and decor) */
                               if ((u8)ch > 0x81 && (u8)ch < 0x90) return -1; for (int c = 0; c < NCAT - 1; c++) if (strchr(catSet[c], ch)) return c; return NCAT - 1; }
#else
static int item_cat(char ch) { if ((u8)ch > 0x81 && (u8)ch < 0x90) return -1; /* (the cake, the gravestone and the island's own are never bought) */ for (int c = 0; c < NCAT - 1; c++) if (strchr(catSet[c], ch)) return c; return NCAT - 1; }
#endif
static int cat_list(int cat, int *idx) {   // the tab's items, cheapest first
    int n = 0; for (int i = 0; i < items_count() && n < 96; i++) if (item_cat(items_at(i)) == cat) idx[n++] = i;
    for (int i = 1; i < n; i++) { int v = idx[i], c = items_cost(items_at(v)), j = i - 1; while (j >= 0 && items_cost(items_at(idx[j])) > c) { idx[j + 1] = idx[j]; j--; } idx[j + 1] = v; }
    return n;
}
static void catalog_step(int dir) {   // L1 R1: through the tab, and on into the next tab at the end
    int idx[96], cat = item_cat(items_at(build_item)), n = cat_list(cat, idx), p = 0;
    for (int k = 0; k < n; k++) if (idx[k] == build_item) p = k;
    p += dir;
    if (p >= 0 && p < n) { build_item = idx[p]; return; }
    int nc = cat;
    for (int g = 0; g < NCAT; g++) { nc = (nc + NCAT + dir) % NCAT; n = cat_list(nc, idx); if (n) break; }
    if (n) build_item = idx[dir > 0 ? 0 : n - 1];
}
static void catalog_next_cat(void) {   // R3: jump to the next tab
    int idx[96], cat = item_cat(items_at(build_item));
    for (int g = 1; g <= NCAT; g++) { int nc = (cat + g) % NCAT; if (cat_list(nc, idx)) { build_item = idx[0]; return; } }
}
static void draw_catalog(void) {   // (the same panel as OPTIONS: a slim header with the tab's name, the tabs as a row of pills, the rows, a scroll bar and "n of m")
    static const s8 catIc[NCAT] = { IC_SOFA, IC_BRICK, IC_FOOD, IC_PLAY, IC_TREE, IC_SPROUT, IC_FAST, IC_HEART, IC_PARTY, IC_STAR };
    int idx[96], cat = item_cat(items_at(build_item)), n = cat_list(cat, idx), p = 0;
    char b[24];
    for (int k = 0; k < n; k++) if (idx[k] == build_item) p = k;
    int top = ui_window_s(196, 4, 116, 168, catNm[cat]);
    { int x = 202; for (int c = 0; c < NCAT; c++) { if (c == cat) { ui_round(x, top + 1, 24, 12, 5, UI_BLUE, UI_BLUE2, 0); ui_icon(x + 6, top + 1, catIc[c], UI_WHITE); x += 27; } else { ui_disc(x + 3, top + 7, 6, UI_LINE); x += 9; } } }   // (the tabs: the chosen one wide, with its picture)
    int first = CLAMP(p - 4, 0, MAX(0, n - 9));
    for (int k = first; k < n && k < first + 9; k++) {
        char ch = items_at(idx[k]); int y = top + 16 + (k - first) * 12, sel = k == p, cost = items_cost(ch);
        if (sel) { ui_round(199, y, 104, 12, 4, UI_RGB(226, 242, 254), UI_HILITE, 0); gfx_rect(199, y + 2, 2, 8, 38, 146, 222, 0); }
        sprintf(b, "%d", cost); int pw = ui_tw(1, b); ui_text_box(199, y, 98, 12, TX_RIGHT | TX_MID, 1, b, cost > cash ? UI_BADT : UI_GOODT);
        ui_fit_box(205, y, 98 - pw - 10, 12, TX_LEFT | TX_MID, items_name(ch), sel ? UI_BLUE2 : UI_INK);
    }
    ui_scrollbar(305, top + 16, 108, first, 9, n);
    sprintf(b, "%d OF %d", p + 1, n); ui_text_box(199, top + 126, 104, 14, TX_CENTER | TX_MID, 1, b, UI_SOFT);
}
static void draw_pick_list(const char *title, int count, int sel, const char *(*nm)(int)) {   // floors and wallpapers: seven at a time, the pick in the middle
    char b[24];
    int top = ui_window_s(196, 4, 116, 116, title);
    for (int k = -3; k <= 3; k++) {
        int i = (sel + k + count * 4) % count, y = top + 2 + (k + 3) * 12;
        if (!k) { ui_round(199, y, 110, 12, 4, UI_RGB(226, 242, 254), UI_HILITE, 0); gfx_rect(199, y + 2, 2, 8, 38, 146, 222, 0); }
        ui_fit_box(205, y, 100, 12, TX_LEFT | TX_MID, nm(i), !k ? UI_BLUE2 : UI_SOFT);
    }
    sprintf(b, "%d OF %d", sel + 1, count); ui_text_box(199, top + 83, 110, 12, TX_CENTER | TX_MID, 1, b, UI_SOFT);   // (was 86: the count sat on the card's bottom edge and the next card's top)
}
static int build_last_frame = -99; static long build_last_cash, build_delta; static int build_delta_t;   // the running +$ / -$
static int build_tile_state(void) {   // what X would do on the tile under the cursor: 0 not allowed (red), 1 go ahead (green), 2 take away or replace (orange)
    if (!build_ok(build_x, build_y)) return 0;
    int L = build_lvl; char c = world_at_l(L, build_x, build_y);
    for (int i = 0; i < nsims; i++) if (sims[i].lvl == L && sim_tile_x(&sims[i]) == build_x && sim_tile_y(&sims[i]) == build_y && build_tool != BT_PAINT && build_tool != BT_DOOR && build_tool != BT_ROOM) return 0;
    switch (build_tool) {
    case BT_BUY:   if (c == '.') return build_carry || cash >= items_cost(items_at(build_item)) ? 1 : 0;
                   if (build_carry) return 0;
                   return (c != ' ' && c != 'P' && items_is_item(c)) ? 2 : 0;
    case BT_WALL:  if (c == '.' || (c == ' ' && floor_supported(L, build_x, build_y))) return cash >= 50 ? 1 : 0;
                   return is_wallish(c) ? 2 : 0;
    case BT_FLOOR: if (c == ' ' && !floor_supported(L, build_x, build_y)) return 0;
                   return cash >= 10 ? 1 : 0;
    case BT_PAINT: case BT_DOOR: return is_wallish(c) ? 1 : 0;
    default: return 1;
    }
}
static void build_bar(int xmin, int zmax, int w, int h, int yy, int r, int g, int b) {   // a flat strip on the floor: x from xmin, z from zmax back
    SVECTOR a, bb, c, d;
    setVector(&a, xmin, yy, zmax); setVector(&bb, xmin + w, yy, zmax); setVector(&c, xmin, yy, zmax - h); setVector(&d, xmin + w, yy, zmax - h);
    gfx_quad_f(&a, &bb, &c, &d, r, g, b, 0);
}
static void build_update(void) {
    static int rep;
    // Done owns the frame, including a held paint/place button. Circle first
    // lets go of an item or room corner; Start always finishes Build Mode.
    if (PRESSED(PAD_START)) {
        carry_return(); room_on = 0; build_lvl = 0; rep = 0; state = ST_LIFE; return;
    }
    if (PRESSED(PAD_CIRCLE)) {
        if (build_carry) { carry_return(); build_say_ok("PUT BACK"); audio_voice(VOICE_AGREE); }
        else if (build_tool == BT_ROOM && room_on) room_on = 0;
        else { room_on = 0; build_lvl = 0; state = ST_LIFE; }
        rep = 0; return;
    }
    if (frame - build_last_frame > 4) { room_undo.on = 0; build_last_cash = cash; build_delta = 0; build_delta_t = 0; }   // (just came in)
    build_last_frame = frame;
    if (cash != build_last_cash) { build_delta += cash - build_last_cash; build_last_cash = cash; build_delta_t = 80; }   // what the last buy or sale came to
    if (build_delta_t > 0 && --build_delta_t == 0) build_delta = 0;
    int dx = 0, dy = 0;
    int l = HELD(PAD_LEFT) || ls_x < -40, r = HELD(PAD_RIGHT) || ls_x > 40, u = HELD(PAD_UP) || ls_y < -40, d = HELD(PAD_DOWN) || ls_y > 40;
    if (l || r || u || d) { if (rep == 0 || rep > 12) { if (l) dx = -1; if (r) dx = 1; if (u) dy = -1; if (d) dy = 1; if (rep > 12) rep = 9; } rep++; } else rep = 0;
    if (dx || dy) {   // move with the camera: "up" is away from it
        int c = icos(cam_yaw), sn = isin(cam_yaw);
        int vx = dx * c - (-dy) * sn, vz = (-dy) * c + dx * sn;
        if (ABS(vx) >= ABS(vz)) build_x += vx > 0 ? 1 : -1; else build_y += vz > 0 ? -1 : 1;
        build_x = CLAMP(build_x, 1, MW - 2); build_y = CLAMP(build_y, 1, MH - 2);
    }
    if (build_carry && PRESSED(PAD_SQUARE)) { carry_return(); build_say_ok("PUT BACK"); audio_voice(VOICE_AGREE); return; }
    if (build_carry && PRESSED(PAD_SELECT)) carry_return();
    if (PRESSED(PAD_SELECT)) { build_tool = (build_tool + 1) % NTOOL; room_on = 0; room_undo.on = 0; }
    if (build_msg_t > 0) build_msg_t--;
    if (PRESSED(PAD_R2) && build_lvl < NUP) { build_lvl++; audio_voice(VOICE_AGREE); }     // the storey you build on
    if (PRESSED(PAD_L2) && build_lvl > 0) { build_lvl--; audio_voice(VOICE_AGREE); }
    if (PRESSED(PAD_L3)) build_peek ^= 1;                                                  // see the roof
    if (analog) { cam_yaw += rs_x / 3; cam_pitch += rs_y / 4; cam_pitch = CLAMP(cam_pitch, 300, 1000); }
    if (build_tool == BT_BUY) { if (PRESSED(PAD_L1)) catalog_step(-1); if (PRESSED(PAD_R1)) catalog_step(1); if (PRESSED(PAD_R3)) catalog_next_cat(); }
    if (build_tool == BT_BUY && PRESSED(PAD_TRIANGLE)) {   // TRIANGLE turns the item under the cursor, the one being moved, or the next one bought (AUTO, then the four ways)
        char under = world_at_l(build_lvl, build_x, build_y);
        if (!build_carry && under != '.' && items_is_item(under) && items_rotates(under) && build_ok(build_x, build_y)) {
            int keep = world_lvl; world_lvl = build_lvl; int f = world_item_facing(build_x, build_y); world_lvl = keep;
            if (!foot_ok(under, build_lvl, build_x, build_y, (f + 1) & 3)) build_say("NOT ENOUGH ROOM TO TURN IT");
            else { *world_wall_cell(build_lvl, build_x, build_y) = (u8)(0x80 | ((f + 1) & 3)); world_touched(); audio_voice(VOICE_AGREE); }
        } else if (build_carry) { build_crot = build_crot >= 3 ? -1 : build_crot + 1; audio_voice(VOICE_AGREE); }
        else { build_rot = build_rot >= 3 ? -1 : build_rot + 1; build_say_ok(build_rot < 0 ? "TURN: AUTOMATIC" : build_rot == 0 ? "TURN: SOUTH" : build_rot == 1 ? "TURN: EAST" : build_rot == 2 ? "TURN: NORTH" : "TURN: WEST"); audio_voice(VOICE_AGREE); }
        return;
    }
    if (build_tool == BT_FLOOR) { if (PRESSED(PAD_L1)) build_fl = (build_fl + NFLOORS - 1) % NFLOORS; if (PRESSED(PAD_R1)) build_fl = (build_fl + 1) % NFLOORS; }
    if (build_tool == BT_PAINT || build_tool == BT_WALL || build_tool == BT_ROOM) { if (PRESSED(PAD_L1)) build_wp = (build_wp + NWALLS - 1) % NWALLS; if (PRESSED(PAD_R1)) build_wp = (build_wp + 1) % NWALLS; }
    if (build_tool == BT_ROOM && PRESSED(PAD_R3)) build_fl = (build_fl + 1) % NFLOORS;   // (the room's floor)
    if (build_tool == BT_DOOR) { if (PRESSED(PAD_L1)) build_open = (build_open + 3) & 3; if (PRESSED(PAD_R1)) build_open = (build_open + 1) & 3; }
    if (build_tool == BT_ROOF) {   // the roof: L1 R1 colour, X style, SQUARE pitch
        if (PRESSED(PAD_L1)) { world_roof_col = (world_roof_col + NROOF_COL - 1) % NROOF_COL; world_touched(); }
        if (PRESSED(PAD_R1)) { world_roof_col = (world_roof_col + 1) % NROOF_COL; world_touched(); }
        if (PRESSED(PAD_CROSS)) { world_roof_style = world_roof_style==0 ? 1 : 0; world_touched(); audio_voice(VOICE_FINISHED); }
        if (PRESSED(PAD_SQUARE)) { world_roof_pitch = (world_roof_pitch + 1) % NROOF_PITCH; world_touched(); audio_voice(VOICE_FINISHED); }
        if (PRESSED(PAD_TRIANGLE)) { build_lvl = 0; state = ST_LIFE; }
        return;
    }
    int L = build_lvl;
    if ((build_tool == BT_FLOOR || build_tool == BT_PAINT) && PRESSED(PAD_TRIANGLE)) { if (build_ok(build_x, build_y)) room_fill_tool(); else { build_say(home_city || nprops ? "NOT YOUR LOT" : "BUY A HOME TO BUILD HERE"); audio_voice(VOICE_NAH); } return; }
    if (build_tool == BT_ROOM) {   // the ROOM tool: X a corner, X the other corner; O lets go of the first
        if (PRESSED(PAD_CROSS)) { if (!room_on) { if (build_ok(build_x, build_y)) { room_on = 1; room_ax = build_x; room_ay = build_y; audio_voice(VOICE_AGREE); } else { build_say(home_city || nprops ? "BUILD ON YOUR OWN LOT ONLY" : "BUY A HOME TO BUILD HERE"); audio_voice(VOICE_NAH); } }
                                  else room_build(); }
        if (PRESSED(PAD_SQUARE)) { room_open = (room_open + 1) % 3; build_say_ok(roomOpenNm[room_open]); audio_voice(VOICE_AGREE); }
        if (PRESSED(PAD_TRIANGLE)) room_undo_do();
        return;
    }
    if ((PRESSED(PAD_CROSS) || PRESSED(PAD_SQUARE)) && !build_ok(build_x, build_y)) {   // in SAN BOREAS: not someone else's
        build_say(home_city || nprops ? "BUILD ON YOUR OWN LOT ONLY" : "BUY A HOME TO BUILD HERE"); audio_voice(VOICE_NAH);
        if (PRESSED(PAD_TRIANGLE)) { build_lvl = 0; state = ST_LIFE; }
        return;
    }
    if (HELD(PAD_CROSS) && !build_ok(build_x, build_y)) return;
    char *cell = world_cell(L, build_x, build_y);
    int occupied = 0; for (int i = 0; i < nsims; i++) if (sims[i].lvl == L && sim_tile_x(&sims[i]) == build_x && sim_tile_y(&sims[i]) == build_y) occupied = 1;
    if (build_tool == BT_DOOR && (PRESSED(PAD_CROSS) || PRESSED(PAD_SQUARE))) {   // into a wall, and out of it again
        int ok = 0;
        if (PRESSED(PAD_CROSS)) {
            char want = openCh[build_open & 3]; int cost = openCost[build_open & 3];
            if (!is_wallish(*cell)) build_say("PUT IT IN A WALL");
            else if (*cell == want) ok = 1;
            else if (cash < cost) build_say("NOT ENOUGH MONEY");
            else { *cell = want; cash -= cost; ok = 1; }
        } else if (*cell == 'D' || *cell == 'E' || *cell == 'e' || *cell == 'f') { *cell = 'W'; cash += 30; ok = 1; }   // (a wall again)
        audio_voice(ok ? VOICE_FINISHED : VOICE_NAH); world_touched();
        return;
    }
    if (PRESSED(PAD_CROSS) && !occupied) {
        int ok = 0;
        if (build_tool == BT_BUY) { char ch = build_carry ? build_carry : items_at(build_item); int cost = build_carry ? 0 : items_cost(ch), rr = build_carry ? build_crot : build_rot;
            if (*cell == '.') {
                if (cash < cost) build_say("NOT ENOUGH MONEY");
                else if (is_covered(L, build_x, build_y)) build_say("THE BED IS IN THE WAY");
                else if (!foot_ok(ch, L, build_x, build_y, rr)) build_say("NOT ENOUGH ROOM");
                else if (ch == '|') {   // stairs: there must be a storey above, and its tile over the stairs becomes the stairwell
                    if (L >= NUP) { build_say("NO STOREY ABOVE THE TOP ONE"); }
                    else { char *up = world_cell(L + 1, build_x, build_y); if (*up == '.' || *up == ' ') { *up = ' '; *cell = ch; cash -= cost; ok = 1; } }
                } else {
                    *cell = ch; if (items_rotates(ch)) *world_wall_cell(L, build_x, build_y) = rr >= 0 ? (u8)(0x80 | rr) : 0;
                    cash -= cost; ok = 1;
                    if (build_carry) { build_carry = 0; build_say_ok("MOVED"); }
                    else { char t_[32]; wants_event(&sims[player], W_BUY, 0); sprintf(t_, "BOUGHT  -$%d", cost); build_say_ok(t_); }
                }
            } else if (!build_carry && items_is_item(*cell) && items_cost(*cell) > 0 && *cell != '|' && *cell != 'P') {   // X on an item picks it up to move it
                char pc = *cell; int keep = world_lvl; world_lvl = L; int f = world_item_facing(build_x, build_y); world_lvl = keep;
                build_carry = pc; build_crot = items_rotates(pc) ? f : -1; build_cx = build_x; build_cy = build_y; build_cl = L;
                *cell = '.'; if (items_rotates(pc)) *world_wall_cell(L, build_x, build_y) = 0;
                ok = 1; build_say_ok("X PLACES IT, O PUTS IT BACK");
            } }
        if (build_tool == BT_WALL) { if (*cell == '.' && is_covered(L, build_x, build_y)) build_say("SOMETHING LONG LIES THERE"); else if ((*cell == '.' || (*cell == ' ' && floor_supported(L, build_x, build_y))) && cash >= 50) { *cell = 'W'; *world_wall_cell(L, build_x, build_y) = (u8)build_wp; cash -= 50; ok = 1; }
                                     else if (*cell == ' ') build_say("NOTHING UNDER IT TO HOLD IT UP"); }
        if (build_tool == BT_FLOOR) { if (*cell == ' ' && !floor_supported(L, build_x, build_y)) build_say("NOTHING UNDER IT TO HOLD IT UP");
                               else if (cash >= 10) { if (*cell == ' ') *cell = '.'; *world_floor_cell(L, build_x, build_y) = (u8)build_fl; cash -= 10; ok = 1; } }
        if (build_tool == BT_PAINT) { if (is_wallish(*cell)) { *world_wall_cell(L, build_x, build_y) = (u8)build_wp; ok = 1; } }
        audio_voice(ok ? VOICE_FINISHED : VOICE_NAH);
    }
    if (HELD(PAD_CROSS) && build_tool == BT_FLOOR && cash >= 10 && *cell != ' ' && *world_floor_cell(L, build_x, build_y) != build_fl) { *world_floor_cell(L, build_x, build_y) = (u8)build_fl; cash -= 10; }
    if (HELD(PAD_CROSS) && build_tool == BT_FLOOR && L > 0 && *cell == ' ' && cash >= 10 && floor_supported(L, build_x, build_y)) { *cell = '.'; *world_floor_cell(L, build_x, build_y) = (u8)build_fl; cash -= 10; }
    if (!occupied && HELD(PAD_CROSS) && !PRESSED(PAD_CROSS)) {   // hold X and walk the cursor: a run of walls, a run of wallpaper (as in The Sims)
        if (build_tool == BT_WALL && (*cell == '.' || (*cell == ' ' && floor_supported(L, build_x, build_y))) && !is_covered(L, build_x, build_y) && cash >= 50) { *cell = 'W'; *world_wall_cell(L, build_x, build_y) = (u8)build_wp; cash -= 50; }
        if (build_tool == BT_PAINT && is_wallish(*cell)) *world_wall_cell(L, build_x, build_y) = (u8)build_wp;
        if (build_tool == BT_BUY && !build_carry && *cell == '.') {   // hold X and walk: a row of hedge, fence or other cheap things
            char dc = items_at(build_item); int dcost = items_cost(dc);
            int dw_, dl_; if (dc != '|' && !items_foot(dc, &dw_, &dl_) && !is_covered(L, build_x, build_y) && (items_along(dc) || dcost <= 120) && cash >= dcost) { *cell = dc; if (items_rotates(dc)) *world_wall_cell(L, build_x, build_y) = build_rot >= 0 ? (u8)(0x80 | build_rot) : 0; cash -= dcost; }
        }
    }
    if (!occupied && build_tool == BT_WALL && HELD(PAD_SQUARE) && !PRESSED(PAD_SQUARE) && *cell == 'W') { *cell = '.'; cash += 25; }   // hold SQUARE: a run of walls away
    if (PRESSED(PAD_SQUARE) && !occupied) {
        if (*cell != '.' && *cell != 'P' && *cell != ' ') { int back = items_is_item(*cell) ? items_cost(*cell) * 3 / 4 : (*cell == 'W' ? 25 : 0);
            if (*cell == '|' && L < NUP) { char *up = world_cell(L + 1, build_x, build_y); if (*up == ' ' && floor_supported(L + 1, build_x, build_y)) *up = '.'; }   // close the stairwell again
            if (items_rotates(*cell)) *world_wall_cell(L, build_x, build_y) = 0; *cell = '.'; cash += back;
            if (back) { char t_[32]; sprintf(t_, "SOLD  +$%d", back); build_say_ok(t_); } }
        else if (*cell == '.' && L > 0) { *cell = ' '; cash += 5; }                       // take the floor itself away (upper storeys)
    }
    if (PRESSED(PAD_CROSS) || PRESSED(PAD_SQUARE) || HELD(PAD_CROSS) || (build_tool == BT_WALL && HELD(PAD_SQUARE))) world_touched();
    if (build_tool != BT_BUY && build_tool != BT_FLOOR && build_tool != BT_PAINT && PRESSED(PAD_TRIANGLE)) { build_lvl = 0; state = ST_LIFE; }
}
static void build_draw_room_floor(void) {
#ifdef BORE_DC
    const char *title = "ROOM FLOOR (2T+R)";
#else
    const char *title = "ROOM FLOOR (R3)";
#endif
    int top = ui_window_s(196, 126, 120, 30, title);
    ui_text_box(204, top, 104, 12, TX_LEFT | TX_MID, 1, world_floor_name(build_fl), UI_INK);
}
#ifdef BORE_DC
#define BUILD_STOREY "L2/R2 STOREY"
#else
#define BUILD_STOREY "L2 R2 STOREY"
#endif
static void build_draw_footer(void) {
    const char *first, *second = "SEL TOOL|" BUILD_STOREY "|L3 ROOF|O DONE";
    switch (build_tool) {
    case BT_ROOF:
        first = "X STYLE|SQ PITCH|L1 R1 COLOUR|SEL TOOL";
        second = BUILD_STOREY "|O DONE";
        break;
    case BT_ROOM:
        // The floor chord is in the Room Floor panel, leaving room for Undo.
        first = room_on ? "X BUILD IT|O LET GO|L1 R1 WALLS|TRI UNDO"
                        : "X FIRST CORNER|L1 R1 WALLS|TRI UNDO";
        second = room_on ? "SQ DOOR|SEL TOOL|" BUILD_STOREY "|START DONE"
                         : "SQ DOOR|SEL TOOL|" BUILD_STOREY "|O DONE";
        break;
    case BT_BUY:
        first = build_carry ? "L1 R1 PICK|R3 TAB|X PLACE|SQ O PUT BACK"
                            : "L1 R1 PICK|R3 TAB|X BUY OR MOVE|SQ SELL";
        second = build_carry ? "TRI TURN|SEL TOOL|" BUILD_STOREY "|START DONE"
                             : "TRI TURN|SEL TOOL|" BUILD_STOREY "|O DONE";
        break;
    case BT_DOOR:  first = "L1 R1 PICK|X PUT IN|SQ TAKE OUT"; break;
    case BT_WALL:  first = "L1 R1 PICK|X PLACE, HOLD TO DRAW|SQ ERASE"; break;
    case BT_PAINT: first = "L1 R1 PICK|X PAINT|TRI PAPER ROOM"; break;
    case BT_FLOOR: first = "L1 R1 PICK|X PLACE|TRI FILL ROOM|SQ ERASE"; break;
    default:       first = "L1 R1 PICK|X PLACE|SQ ERASE"; break;
    }
    ui_card(8, 204, 304, 28);
    ui_hints(160, 205, first, 1);
    ui_hints(160, 217, second, 1);
}
#undef BUILD_STOREY
static void build_draw(void) {
    {   // looking at the roof: lift the camera above the ridge and pull back, so the whole roof is in view
        int roofv = build_tool == BT_ROOF || build_peek, keep = cam_dist;
        if (roofv) cam_dist = MAX(cam_dist, 2600);
        camera_apply(build_x * TILE + TILE / 2, -100 - build_lvl * WALL_FULL - (roofv ? WALL_FULL + 300 : 0), -(build_y * TILE + TILE / 2));
        cam_dist = keep;
    }
    gfx_set_clear(20 * 8, 26 * 8, 31 * 8);
    gfx_set_ambient(100, 84);
    world_view_lvl = build_lvl; world_roof_show = build_tool == BT_ROOF || build_peek;
    world_draw(build_x, build_y, frame, build_tool != BT_ROOF && !build_peek);
    draw_sims();
    // the cursor: a frame around the tile, and a ghost of the item
    gfx_set_identity();
    { int x0 = build_x * TILE, z1 = -build_y * TILE, yy = -4 - build_lvl * WALL_FULL; SVECTOR a, b, c, d;
      setVector(&a, x0, yy, z1); setVector(&b, x0 + TILE, yy, z1); setVector(&c, x0, yy, z1 - TILE); setVector(&d, x0 + TILE, yy, z1 - TILE);
      int pulse = 190, st = build_tile_state();   // green: go ahead. orange: it would take away what is there. red: not allowed (not your lot, no money, in the way)
      if (build_tool == BT_ROOF) st = 1;
      int cr = st == 0 ? 230 : st == 2 ? pulse + 30 : 50, cg = st == 0 ? 70 : st == 2 ? 150 : pulse, cb = st == 0 ? 60 : st == 2 ? 40 : 80;
      gfx_quad_f(&a, &b, &c, &d, cr / 2 + 20, cg / 2 + 20, cb / 2 + 20, 0);   // (the tile, tinted)
      { int L_ = TILE / 4, T_ = 10, X0 = x0, X1 = x0 + TILE, Zh = z1, Zl = z1 - TILE, y2 = yy - 3;   // four corner brackets round it, breathing a little
        int e = 0;   // (steady: no breathing)
        build_bar(X0 - e, Zh + e, L_, T_, y2, cr, cg, cb);          build_bar(X0 - e, Zh + e, T_, L_, y2, cr, cg, cb);
        build_bar(X1 - L_ + e, Zh + e, L_, T_, y2, cr, cg, cb);     build_bar(X1 - T_ + e, Zh + e, T_, L_, y2, cr, cg, cb);
        build_bar(X0 - e, Zl + T_ - e, L_, T_, y2, cr, cg, cb);     build_bar(X0 - e, Zl + L_ - e, T_, L_, y2, cr, cg, cb);
        build_bar(X1 - L_ + e, Zl + T_ - e, L_, T_, y2, cr, cg, cb); build_bar(X1 - T_ + e, Zl + L_ - e, T_, L_, y2, cr, cg, cb);
        } }
    if (build_tool == BT_ROOM && room_on) {   // the room to be: its outline
        int x0, y0, x1, y1, good = room_rect(&x0, &y0, &x1, &y1), yy = -6 - build_lvl * WALL_FULL;
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
            if (x != x0 && x != x1 && y != y0 && y != y1) continue;
            SVECTOR a, b, c, d; int X = x * TILE, Z = -y * TILE;
            setVector(&a, X + 24, yy, Z - 24); setVector(&b, X + TILE - 24, yy, Z - 24); setVector(&c, X + 24, yy, Z - TILE + 24); setVector(&d, X + TILE - 24, yy, Z - TILE + 24);
            gfx_quad_f(&a, &b, &c, &d, good ? 90 : 230, good ? 200 : 80, good ? 255 : 70, 0);
        }
    }
    if (build_tool == BT_BUY && world_at_l(build_lvl, build_x, build_y) == '.') {
        char ch = build_carry ? build_carry : items_at(build_item); int rr_ = build_carry ? build_crot : build_rot;
        world_lvl = build_lvl; world_cam_push(build_lvl);
        items_draw(ch, build_x, build_y, rr_ >= 0 ? rr_ : world_item_facing(build_x, build_y), items_along(ch) ? world_along(build_x, build_y, ch) : 0, frame);
        world_cam_pop(); world_lvl = 0;
    }
    {   // the tools as round buttons, the status card, the catalog on the right, the buttons along the foot
        static const s8 toolIc[NTOOL] = { IC_SOFA, IC_ROOM, IC_BRICK, IC_DOOR, IC_TILES, IC_BRUSH, IC_HOUSE };
        char b[64];
        ui_card(8, 8, 186, 52);
        for (int i = 0; i < NTOOL; i++) { int on = i == build_tool; ui_icon_disc(19 + i * 18, 19, 17, toolIc[i], on ? UI_BLUE : UI_RGB(222, 230, 240), on ? UI_WHITE : UI_BLUE2); }
        sprintf(b, "$%ld", cash); ui_text_box(136, 10, 52, 18, TX_RIGHT | TX_MID, 1, b, UI_GOODT);
        ui_text_box(14, 31, 90, 12, TX_LEFT | TX_MID, 1, toolNm[build_tool], UI_BLUE2);
        if (build_delta_t > 0 && build_delta) { char d_[20]; sprintf(d_, build_delta < 0 ? "-$%ld" : "+$%ld", build_delta < 0 ? -build_delta : build_delta);   // the last buy or sale, where the storey is for a moment
            ui_text_box(100, 31, 88, 12, TX_RIGHT | TX_MID, 1, d_, build_delta < 0 ? UI_BADT : UI_GOODT); }
        else { sprintf(b, "STOREY %d OF %d", build_lvl + 1, NLEVELS); ui_text_box(100, 31, 88, 12, TX_RIGHT | TX_MID, 1, b, UI_SOFT); }
        if (build_msg_t > 0) strcpy(b, build_msg);
        else if (!build_ok(build_x, build_y)) strcpy(b, home_city || nprops ? "NOT YOUR LOT" : "BUY A HOME TO BUILD HERE");
        else if (build_carry) sprintf(b, "MOVING %s (TRI TURNS)", items_name(build_carry));
        else if (build_tool == BT_BUY && build_tile_state() == 2) { char hc = world_at_l(build_lvl, build_x, build_y); sprintf(b, "%s: X MOVES, SQ SELLS $%d", items_name(hc), items_cost(hc) * 3 / 4); }   // (an item under the cursor)
        else if (build_tool == BT_BUY) sprintf(b, "%s  $%d", items_name(items_at(build_item)), items_cost(items_at(build_item)));
        else if (build_tool == BT_ROOM) { int x0, y0, x1, y1;
            if (room_on && room_rect(&x0, &y0, &x1, &y1)) sprintf(b, "%d X %d ROOM: $%d", x1 - x0 + 1, y1 - y0 + 1, room_cost(build_lvl, x0, y0, x1, y1));
            else sprintf(b, room_on ? "OTHER CORNER (%s)" : "X ON A CORNER (%s)", roomOpenNm[room_open]); }
        else if (build_tool == BT_WALL) sprintf(b, "WALL $50  (%s)", world_wall_name(build_wp));
        else if (build_tool == BT_DOOR) sprintf(b, "%s $%d: X ON A WALL", openNm[build_open & 3], openCost[build_open & 3]);
        else if (build_tool == BT_FLOOR) sprintf(b, "%s  $10 A TILE", world_floor_name(build_fl));
        else if (build_tool == BT_PAINT) sprintf(b, "%s", world_wall_name(build_wp));
        else sprintf(b, "%s ROOF, %s PITCH", world_roof_style_name(world_roof_style), world_roof_pitch_name(world_roof_pitch));
        ui_fit_box(14, 44, 176, 12, TX_LEFT | TX_MID, b, build_msg_t > 0 && build_msg_ok ? UI_GOODT : build_msg_t > 0 || !build_ok(build_x, build_y) ? UI_BADT : UI_INK);
        if (build_tool == BT_BUY) { draw_catalog();
            char ic_ = items_at(build_item), t_[40]; int cst = items_cost(ic_);   // the pick on its own card: its price, what it sells back for, and whether you can afford it
            ui_card(196, 174, 116, 28);
            ui_fit_box(203, 176, 104, 12, TX_LEFT | TX_MID, items_name(ic_), UI_INK);
            sprintf(t_, "$%d", cst); ui_text_box(203, 188, 50, 12, TX_LEFT | TX_MID, 1, t_, cst > cash ? UI_BADT : UI_GOODT);
            if (cst > cash) ui_text_box(240, 188, 68, 12, TX_RIGHT | TX_MID, 1, "CAN'T AFFORD", UI_BADT);
            else { sprintf(t_, "SELLS $%d", cst * 3 / 4); ui_text_box(240, 188, 68, 12, TX_RIGHT | TX_MID, 1, t_, UI_SOFT); } }
        else if (build_tool == BT_ROOM) { draw_pick_list("ROOM WALLS", NWALLS, build_wp, world_wall_name); build_draw_room_floor(); }
        else if (build_tool == BT_WALL) draw_pick_list("WALLS  $50", NWALLS, build_wp, world_wall_name);
        else if (build_tool == BT_DOOR) draw_pick_list("DOORS, WINDOWS", 4, build_open & 3, open_name);
        else if (build_tool == BT_FLOOR) draw_pick_list("FLOORS  $10", NFLOORS, build_fl, world_floor_name);
        else if (build_tool == BT_PAINT) draw_pick_list("WALLPAPER", NWALLS, build_wp, world_wall_name);
        else { int top = ui_window_s(196, 4, 120, 62, "THE ROOF");
               ui_text_box(204, top, 104, 12, TX_LEFT | TX_MID, 1, world_roof_style_name(world_roof_style), UI_INK);
               ui_text_box(204, top + 13, 104, 12, TX_LEFT | TX_MID, 1, world_roof_pitch_name(world_roof_pitch), UI_SOFT);
               ui_text_box(204, top + 26, 104, 12, TX_LEFT | TX_MID, 1, world_roof_col_name(world_roof_col), UI_SOFT); }
        build_draw_footer();
        // No sliding banner over the build cursor; persistent footer hints already explain the controls.
    }
}

// ---- the jukebox ----
static void juke_update(void) {
    int bank=audio_song_count();
    if(PRESSED(PAD_SELECT)&&music_library_size(bank,1)){
        juke_archive^=1;juke_sel=juke_scroll=0;
    }
    int n=music_library_size(bank,juke_archive);
    if(n){
        if(juke_sel<0||juke_sel>=n)juke_sel=0;
        if(NAVP(PAD_UP))juke_sel=(juke_sel+n-1)%n;
        if(NAVP(PAD_DOWN))juke_sel=(juke_sel+1)%n;
        if(NAVP(PAD_LEFT))juke_sel=MAX(0,juke_sel-12);
        if(NAVP(PAD_RIGHT))juke_sel=MIN(n-1,juke_sel+12);
        if(PRESSED(PAD_TRIANGLE)){
            area_manual=0;area_context=juke_archive;area_attempt=-1;
            scene_music_reset(&area_gate);audio_station_play(-1);
        }
        if(PRESSED(PAD_CROSS)){
            int id=music_library_index(bank,juke_archive,juke_sel);
            if(id>=0){area_manual=1;audio_station_play(-1);audio_jukebox_play(id);}
        }
        if(PRESSED(PAD_L1)||PRESSED(PAD_R1)){
            int id=music_library_skip(bank,juke_archive,audio_jukebox_current(),PRESSED(PAD_L1)?-1:1);
            if(id>=0){area_manual=1;audio_station_play(-1);audio_jukebox_play(id);}
        }
        if(PRESSED(PAD_SQUARE))audio_jukebox_toggle_shuffle();
    }
    if(PRESSED(PAD_CIRCLE)||PRESSED(PAD_START))state=prev_state==ST_LIFE?BACK_TO():ST_MENU;
}
#ifdef BORE_DC
#define HELP_JUKE_PROMPT "SILENT. A PLAYS A SONG."
#else
#define HELP_JUKE_PROMPT "SILENT. X PLAYS A SONG."
#endif
static void juke_draw(void) {   // the song playing on its own card, every song in a list under it
    if (prev_state == ST_LIFE) menu_bg(0); else { title_draw(); ui_dim(); }
    int top = ui_window(10, 6, 300, 228, juke_archive?"MUSIC ARCHIVE":"JUKEBOX", IC_NOTE);
    int cur = audio_jukebox_current(), bank=audio_song_count(), n=music_library_size(bank,juke_archive);
    char b[64];
    { const char *m = audio_jukebox_shuffle() ? "SHUFFLE" : "IN ORDER"; ui_badge(304 - ui_tw(1, m) - 10, 10, m, UI_WHITE, UI_BLUE2); }
    ui_round(16, top, 288, 38, 6, UI_WHITE, UI_PANEL, 0);
    ui_icon_disc(34, top + 19, 26, cur >= 0 ? IC_PLAY : IC_PAUSE, cur >= 0 ? UI_GREEN : UI_RGB(170, 180, 194), UI_WHITE);
    if (cur >= 0) {
        ui_text(54, top + 5, 1, audio_song_name(cur), UI_INK);
        int e = audio_jukebox_elapsed(), l = audio_song_len(cur);
        const char *ar = audio_song_artist(cur);
        b[0] = 0;
        if (audio_station() >= 0) { strcat(b, audio_station_name(audio_station())); strcat(b, "   "); }
        if (ar && ar[0]) { strcat(b, ar); strcat(b, "   "); }
        sprintf(b + strlen(b), "%d:%02d / %d:%02d", e / 60, e % 60, l / 60, l % 60);
        ui_text(54, top + 16, 1, b, UI_SOFT);
        ui_bar(54, top + 27, 244, 6, l ? MIN(100, e * 100 / l) : 0, UI_BLUE);
    } else ui_text(54, top + 15, 1, audio_cd_ok() ? HELP_JUKE_PROMPT : "NO MUSIC ON THIS DISC", UI_SOFT);
    if (juke_sel < juke_scroll) juke_scroll = juke_sel;
    if (juke_sel >= juke_scroll + 12) juke_scroll = juke_sel - 11;
    for (int i = juke_scroll; i < n && i < juke_scroll + 12; i++) {
        int id=music_library_index(bank,juke_archive,i);
        int y = top + 45 + (i - juke_scroll) * 12, sel = i == juke_sel, pl = id == cur;
        if (sel) { ui_round(16, y - 2, 288, 12, 4, UI_RGB(226, 242, 254), UI_HILITE, 0); gfx_rect(16, y, 2, 8, 38, 146, 222, 0); }
        if (pl) ui_icon(22, y - 2, IC_NOTE, UI_GREEN);
        ui_text(38, y, 1, audio_song_name(id), pl ? UI_GOODT : sel ? UI_BLUE2 : UI_INK);
        int l = audio_song_len(id); sprintf(b, "%d:%02d", l / 60, l % 60); ui_text(298 - ui_tw(1, b), y, 1, b, UI_SOFT);
    }
    ui_scrollbar(306, top + 43, 144, juke_scroll, 12, n);
    gfx_rect(16, 214, 288, 1, 200, 210, 222, 0);
    ui_hints(160, 218, juke_archive?"X PLAY|TRI AREA|L1 R1 SKIP|SEL BACK":"X PLAY|TRI AUTO|L1 R1 SKIP|O BACK", 1);
}

#undef HELP_JUKE_PROMPT
// ---- help ----
typedef struct { s8 ic; const char *t; } HelpTip;
#define NHELP 6
// Compile only the help appropriate to this port's physical controller.
// The Dreamcast maps the PlayStation semantics to A/B/X/Y and trigger chords.
#ifdef BORE_DC
#define HELP_BT(ps, dc) dc
#else
#define HELP_BT(ps, dc) ps
#endif
static const struct { const char *title; HelpTip it[5]; } help_pg[NHELP] = {
    { "HOW TO PLAY", { { IC_PLAY, HELP_BT("MOVE WITH THE STICK OR THE D-PAD. SQUARE RUNS.", "MOVE WITH STICK OR D-PAD. X RUNS.") },
        { IC_FOOD, HELP_BT("X USES THE THING IN FRONT OF YOU: THE FRIDGE, THE BED, THE SHOWER, THE SOFA, THE TV.", "A USES THINGS IN FRONT OF YOU: FRIDGE, BED, SHOWER, SOFA, TV.") },
        { IC_CHAT, HELP_BT("X ON A PERSON TO TALK. O STOPS WHAT YOU ARE DOING.", "A TALKS TO PEOPLE. B STOPS WHAT YOU ARE DOING.") },
        { IC_FAST, HELP_BT("TRIANGLE CHANGES HOW FAST TIME GOES.", "Y CHANGES HOW FAST TIME GOES.") },
        { IC_PEOPLE, HELP_BT("SELECT OPENS YOUR PHONE: CALL, PIZZA, PARTY, MAP AND MORE.", "HOLD LT+RT AND PRESS START FOR THE PHONE: CALL, PIZZA, MAP AND MORE.") } } },
    { "THE CAMERA", { { IC_CAMERA, HELP_BT("L1 R1 TURN THE CAMERA. L2 R2 ZOOM. L1 + R1 TOGETHER: SWING ROUND BEHIND YOU.", "LT/RT TURN THE CAMERA. LT+RT WITH UP/DOWN ZOOMS. LT+RT ALONE RECENTERS.") },
        { IC_EYE, HELP_BT("L2 + R2 TOGETHER: SIMS CAMERA, BEHIND YOU, OR FIRST PERSON.", "LT+RT+Y CYCLES SIMS, BEHIND-YOU AND FIRST-PERSON CAMERAS.") },
        { IC_PLAY, HELP_BT("FIRST PERSON: UP WALKS, LEFT AND RIGHT TURN, L2 R2 LOOK. L1 + R1 TURN ROUND. THE DOT SHOWS WHAT X DOES.", "FIRST PERSON: UP WALKS, LEFT/RIGHT TURN. LT+RT+UP/DOWN LOOKS. THE DOT SHOWS WHAT A DOES.") },
        { IC_CASE, "WORK: PHONE, JOBS. BILLS ARE $800, EVERY MIDNIGHT." },
#ifdef BORE_DC
        { IC_ARROW, "START: THE BORE PANEL, BUILD MODE, OPTIONS AND SAVE GAME (3 SLOTS ON THE VMU)." } } },
#else
        { IC_ARROW, "START: THE BORE PANEL, BUILD MODE, OPTIONS AND SAVE GAME (3 SLOTS ON THE MEMORY CARD)." } } },
#endif
    { "BUILD AND CREATE", { { IC_HAMMER, "BUILD MODE: ITEMS, WALLS, FLOORS AND 103 WALLPAPERS." },
        { IC_BRUSH, HELP_BT("SELECT PICKS THE TOOL. L1 R1 PICK THE THING. X PLACES IT, SQUARE TAKES IT AWAY.", "LT+RT+START CHANGES TOOL. LT/RT PICKS ITEMS. A PLACES, X SELLS.") },
        { IC_HOUSE, HELP_BT("L2 R2 CHANGE THE STOREY. L3 SHOWS THE ROOF.", "LT+RT+UP/DOWN CHANGES STOREY. LT+RT+LEFT TOGGLES ROOF.") },
        { IC_STAR, "CREATE A BORE: EVERY BODY, FACE, HAIR, CLOTHES AND PART, IN 3D." },
        { IC_DICE, HELP_BT("TRIANGLE ROLLS THE DICE FOR A RANDOM BORE.", "Y ROLLS THE DICE FOR A RANDOM BORE.") } } },
    { "GROWING UP", { { IC_SPROUT, "BORES GROW UP: BABY, CHILD, TEEN, ADULT, ELDER. OPTIONS SETS HOW FAST." },
        { IC_CAKE, "A BIRTHDAY? BAKE A CAKE AT THE FRIDGE OR STOVE, THEN BLOW CANDLES." },
        { IC_HEART, HELP_BT("TWO GROWN-UPS WHO GET ON: X ON ONE, START A FAMILY. OR ADOPT BY PHONE.", "TWO GROWN-UPS WHO GET ON: A ON ONE, START A FAMILY. OR ADOPT BY PHONE.") },
        { IC_BABY, "A BABY CRIES WHEN IT NEEDS YOU: FEED, CHANGE, PLAY, CUDDLE. BUY A CRIB." },
        { IC_BOOK, "SCHOOL IS 8 AM TO 3 PM, MON - FRI. HOMEWORK AT A DESK OR SHELF." } } },
    { "A HOME OF YOUR OWN", { { IC_HOUSE, HELP_BT("PHONE, HOMES: HOUSES AND EMPTY LOTS FOR SALE NEAR YOU. X BUYS ONE.", "PHONE, HOMES: HOUSES AND EMPTY LOTS FOR SALE. A BUYS ONE.") },
        { IC_CAR, "THE FAMILY MOVES IN BY TAXI. A HOUSE COMES FURNISHED FOR THEM." },
        { IC_ROOM, HELP_BT("BUILD MODE, ROOM: X ON ONE CORNER, X ON THE OTHER: WALLS AND A FLOOR.", "BUILD MODE, ROOM: A ON EACH CORNER BUILDS WALLS AND A FLOOR.") },
        { IC_DOOR, HELP_BT("DOORS, WINDOWS: X ON A WALL. L2 R2 CHANGE THE STOREY TO BUILD UP.", "DOORS, WINDOWS: A ON A WALL. LT+RT+UP/DOWN CHANGES STOREY.") },
        { IC_STAR, HELP_BT("A FOR SALE SIGN: X ON IT TO BUY THAT HOME. TRAVEL TAKES YOU HOME.", "A ON A FOR-SALE SIGN TO BUY A HOME. TRAVEL TAKES YOU HOME.") } } },
    { "CASTAWAY ISLAND", { { IC_WOOD, HELP_BT("X ON TREES, BUSHES AND ROCKS: WOOD, LEAVES, BERRIES AND STONE.", "A ON TREES, BUSHES AND ROCKS: WOOD, LEAVES, BERRIES AND STONE.") },
        { IC_FOOD, "FISH OFF THE JETTY. COOK AND EAT AT THE CAMPFIRE. NO FOOD? FORAGE." },
        { IC_HAMMER, HELP_BT("X ON THE CAMPFIRE, CRAFT: A TENT, A BENCH, A SPEAR, A SHELTER, A RAFT.", "A ON THE CAMPFIRE TO CRAFT TENTS, BENCHES, SPEARS, SHELTERS AND RAFTS.") },
        { IC_STAR, "8 SECRETS ARE HIDDEN ON THE ISLAND. THE MAP KEEPS COUNT AND GIVES HINTS." },
        { IC_CAR, "A RAFT SAILS OUT TO THE ISLET. WHAT IS OUT THERE?" } } } };
#undef HELP_BT
static void help_update(void) {
    if (PRESSED(PAD_R1) || PRESSED(PAD_CROSS)) help_page = (help_page + 1) % NHELP;
    if (PRESSED(PAD_L1)) help_page = (help_page + NHELP - 1) % NHELP;
    if (PRESSED(PAD_CIRCLE) || PRESSED(PAD_START)) state = prev_state == ST_PAUSE ? ST_LIFE : ST_MENU;
}
static void help_draw(void) {   // three pages of tips, each with its picture
    if (prev_state == ST_PAUSE) menu_bg(0); else { title_draw(); ui_dim(); }
    int top = ui_window(14, 8, 292, 224, help_pg[help_page].title, IC_HELP), y = top + 2;
    char b[16]; sprintf(b, "PAGE %d OF %d", help_page + 1, NHELP); ui_badge(300 - ui_tw(1, b) - 10, 12, b, UI_WHITE, UI_BLUE2);
    for (int i = 0; i < 5; i++) {
        const HelpTip *h = &help_pg[help_page].it[i];
        int nl = ui_wrap_n(236, h->t), hh = MAX(27, nl * 10 + 6);
        ui_round(20, y, 280, hh - 3, 6, UI_WHITE, UI_PANEL, 0);
        ui_icon_disc(36, y + (hh - 3) / 2, 22, h->ic, UI_BLUE, UI_WHITE);
        ui_wrap(54, y + (hh - 3 - nl * 10 + 3) / 2, 236, 3, h->t, UI_INK);
        y += hh;
    }
    for (int k = 0; k < NHELP; k++) ui_disc(160 - (NHELP - 1) * 6 + k * 12, 205, 7, k == help_page ? UI_BLUE : UI_LINE);
    ui_hints(160, 212, "L1 R1 PAGE|O BACK", 1);
}

// ---- title and menu ----
#ifdef AUTO_TEXT
static void text_tick(void) {   // (test builds. AUTO_TEXT=1: the life starts and the pad does the rest. AUTO_TEXT=2: the pie menu on a housemate, then the arcade floor, then the prize counter, by themselves)
#if AUTO_TEXT == 2
    static int ph, tt; tt++;
    if (ph == 0 && state == ST_LIFE && life_started && tt >= 90 && nsims > 1) { Sim *me = &sims[player], *o = &sims[player ? 0 : 1]; tt = 0; ph = 1;
        sim_player_cancel_sim(me); sim_player_cancel_sim(o); o->x = me->x + TILE; o->z = me->z; o->path_n = 0; me->yaw = 1024; o->yaw = 3072;
        pie_cit = 0; pie_n = sim_pie_open(pie_opt); if (pie_n > 1) { pie_sel = 0; state = ST_PIE; } }
    else if (ph == 1 && tt >= 70) { sim_pie_do(0); state = ST_LIFE; tt = 0; ph = 2; }   // (the first choice: they talk, and the words show over their heads)
    else if (ph == 2 && tt >= 90) { sim_want_arcade = 101; tt = 0; ph = 3; }
    else if (ph == 3 && tt >= 120) { ovl = 0; ovl_leave(); state = ST_LIFE; tt = 0; ph = 4; }
    else if (ph == 4 && tt >= 40) { sim_want_arcade = AG_PRIZES + 1; tt = 0; ph = 5; }
    else if (ph == 5 && tt >= 120) { ovl = 0; ovl_leave(); state = ST_LIFE; tt = 0; ph = 6; }
#endif
#if AUTO_TEXT == 3
    static int tt, ph3;   // (AUTO_TEXT=3: build mode, the job board and the pause menu, by themselves)
    if (state == ST_LIFE && life_started && !ph3) { ph3 = 1; tt = 0; }
    if (ph3) {
        tt++;
        if (ph3 == 1 && tt >= 30) { build_x = sim_tile_x(&sims[player]); build_y = sim_tile_y(&sims[player]); room_on = 0; build_msg_t = 0; state = ST_BUILD; ph3 = 2; tt = 0; }
        else if (ph3 == 2 && tt >= 60) { state = ST_LIFE; ph3 = 3; tt = 0; }
        else if (ph3 == 3 && tt >= 30) { jobs_board = 1; jobs_open(); sub_back = ST_LIFE; state = ST_JOBS; ph3 = 4; tt = 0; }
        else if (ph3 == 4 && tt >= 40) { state = ST_LIFE; ph3 = 5; tt = 0; }
        else if (ph3 == 5 && tt >= 30) { state = ST_PAUSE; ph3 = 6; tt = 0; }
    }
#endif
}
#endif
#ifdef AUTO_UI
// ---- the interface test (AUTO_CITY=1 AUTO_UI=1): scripts the pad through the menus and reports, per menu, how long its frames take (hb = hblanks
// of CPU; vb = vblanks the frame lasted, which is the wait between a press and the screen showing it), how many presses were sent and how many
// moved something (one that moved nothing is a dropped input), and how far holding a button down for 2 seconds gets. Read ui_res (10 ints each)
// from the RAM dump: n frames, hb sum, hb max, vb sum, vb max, sent, moved, hold vblanks, hold moves, 0. Row 8 is the city itself, before the first menu.
int auto_btn, ui_hold;
typedef struct { int n, hb, hbmax, vb, vbmax, sent, moved, hold_vb, hold_moves, rows; } UiRes;
UiRes ui_res[9]; int ui_dbg[4];
static int ui_sig(void) {
    int s = state * 3 + menu_sel * 5 + ph_sel * 7 + juke_sel * 11 + opt_tab * 13 + opt_sel * 17 + build_x * 19 + build_y * 23 + build_item * 29 + pie_sel * 31 + dir_sel * 37 + jobs_sel * 41 + build_tool * 43;
    for (int i = 0; i < O_N; i++) s += opt[i] * (i + 1) * 3;
    return s;
}
#define UI_NSC 6
static void ui_test_tick(int steps) {
    static int ready, sc = -1, opened, pos, wait, hold_end, hold_sig, tk, sg_at[4], sent_at[4];
    static const char *const S[UI_NSC] = {   // d u l r press the d-pad, < > L1 R1, x o s e(select), . an idle frame, H holds DOWN and J holds RIGHT for 2 seconds
        "s.d.d.d.d.d.d.d.d.d.d.d.d.d.d.u.u.u.u.H.o.o",                  // 0 PAUSE: START, mashed down, held down, O
        "e.r.r.r.r.d.d.d.d.l.l.u.u.u.J.H.o",                            // 1 PHONE: SELECT, round the grid, held, O
        ">.>.>.>.>.>.>.>.<.<.<.d.d.d.d.d.d.d.d.r.r.r.r.l.l.l.l.J.H.o",   // 2 OPTIONS: pages, rows, values, held, O
        "d.d.d.d.d.d.d.d.u.u.u.u.>.>.>.<.<.H.o",                         // 3 BUILD (the catalogue): cursor and picks, held, O
        "d.d.d.d.d.d.d.d.d.d.u.u.u.u.>.>.>.H.o",                         // 4 JUKEBOX
        "d.d.d.d.d.d.d.d.u.u.u.u.>.>.H.o" };                             // 5 PEOPLE
    static const struct { char c; int bit; } K[] = { { 'd', PAD_DOWN }, { 'u', PAD_UP }, { 'l', PAD_LEFT }, { 'r', PAD_RIGHT }, { '<', PAD_L1 }, { '>', PAD_R1 }, { 'x', PAD_CROSS }, { 'o', PAD_CIRCLE }, { 's', PAD_START }, { 'e', PAD_SELECT } };
#ifdef UI_STAY   // (a profiling build: START once, then the pause menu is left alone)
    if (state == ST_LIFE && ++ready == 100) auto_btn = PAD_START;
    if (1) return;
#endif
    if (state != ST_LIFE && sc < 0) return;
    if (sc < 0 && ++ready < 90) return;
    int vb = VSync(-1);
    UiRes *R = &ui_res[sc < 0 ? 8 : sc];
    if (!(sc >= 0 && state == ST_LIFE)) { R->n++; R->hb += t_cpu; if (t_cpu > R->hbmax) R->hbmax = t_cpu; R->vb += steps; if (steps > R->vbmax) R->vbmax = steps; }
    if (sc < 0) { if (ready == 240) { sc = 0; opened = 0; pos = 0; wait = 0; phone_tier = 2; } return; }
    if (sc >= UI_NSC) return;
    const char *scr = S[sc];
    if (wait > 0) { wait--; return; }
    tk++;
    { int sg = ui_sig(), t2 = (tk + 2) & 3; if (sent_at[t2] && sg != sg_at[t2]) R->moved++; sg_at[tk & 3] = sg; sent_at[tk & 3] = 0; }
    if (ui_hold) { int sg = ui_sig(); if (sg != hold_sig) { R->hold_moves++; hold_sig = sg; } if (vb >= hold_end) { R->hold_vb += 120; ui_hold = 0; } return; }
    if (sc >= 2 && !opened) {   // open the screens that the pad does not reach with one press in this test
        opened = 1; wait = 20;
        if (sc == 2) opts_open(ST_LIFE);
        else if (sc == 3) { build_x = sim_tile_x(&sims[player]); build_y = sim_tile_y(&sims[player]); room_on = 0; build_msg_t = 0; state = ST_BUILD; build_tool = BT_BUY; }
        else if (sc == 4) { prev_state = ST_LIFE; state = ST_JUKEBOX; }
        else if (sc == 5) { dir_open(); state = ST_DIR; }
        return;
    }
    char c = scr[pos];
    if (!c) { state = ST_LIFE; ui_hold = 0; opened = 0; pos = 0; wait = 80; sc++; return; }
    pos++;
    if (c == '.') return;
    if (c == 'H' || c == 'J') { ui_hold = c == 'H' ? PAD_DOWN : PAD_RIGHT; hold_end = vb + 120; hold_sig = ui_sig(); return; }
    for (int i = 0; i < 10; i++) if (K[i].c == c) { auto_btn = K[i].bit; if (c != 'o' && c != 's' && c != 'e') { R->sent++; sent_at[tk & 3] = 1; } break; }
}
#endif
static void ne_open(int fresh); static void wm_open_mode(int m);
#ifdef AUTO_GLYPHS
// (test builds, AUTO_GLYPHS=1: the glyph chart, test/glyph_check.sh. Pages of 10 vblanks. A white sync square at (8, 8) and the page number as 7 white/black
//  squares after it. page = look * 37 + q: q 0..35: style = q / 6, variant = (q / 3) & 1, third = q % 3 (32 of the 94 printable ASCII characters, 8 x 4 cells
//  of 34 x 52 from (8, 22)); q 36: shipped strings. variant 0: each character alone; 1: after a Z, so a lone O or X is not a pad button on the Dreamcast.)
#define GL_PAGES 111
static void glyph_chart(void) {
    static int t0 = -1; if (t0 < 0) t0 = VSync(-1);
    int pg = (VSync(-1) - t0) / 10; if (pg >= GL_PAGES) pg = GL_PAGES - 1;
    int look = pg / 37, q = pg % 37;
    gfx_rect(0, 0, 320, 240, 0, 0, 0, 0);
    font_look = look; font_raw = q < 36;
    gfx_rect(8, 8, 6, 6, 255, 255, 255, 0);
    for (int i = 0; i < 7; i++) if ((pg >> i) & 1) gfx_rect(16 + i * 8, 8, 6, 6, 255, 255, 255, 0);
    if (q < 36) {
        int st = q / 6, var = (q / 3) & 1, third = q % 3;
        for (int i = 0; i < 32; i++) {
            int c = 33 + third * 32 + i; if (c > 126) break;
            char b[3]; b[0] = 'Z'; b[1] = (char)c; b[2] = 0;
            font_text(st, 8 + (i % 8) * 34 + 2, 22 + (i / 8) * 52 + 14, var ? b : b + 1, 255, 255, 255);
        }
    } else {   // (the shipped strings, each drawn twice: the left copy as ui_textfit does it (font_shaped first, then font_text), the right copy straight to font_text, 160 px on:
               //  the two must be the same picture. Line 7 is raw, the pad's buttons as the Dreamcast names them (the PS1 draws what they become: compared across the two builds))
        static const char *const GW[] = { "OPEN SLOT", "OPEN OPEN OXEN BOX", "I'M AN OLD BORE", "X PLAY BORTUA FIGHTER", "7:45 AM TV DJ XP", "XOXO OK OPEX: O1 X2", "Open Slot x o a", "", "HOLD X TO RUN, O TO STOP" };
        static const char *const HW[] = { "OPEN SLOT", "OPEN OXEN BOX", "O IS FOR OLD" };
        char sb[160]; const char *t;
        for (int i = 0; i < 9; i++) {
            const char *w = GW[i];
            if (i == 7) {
                font_raw = 1;
#ifdef BORE_DC
                w = "O X SQ TRI CROSS CIRCLE";
#else
                w = "B A X Y A B";
#endif
            }
            t = font_shaped(w, sb, sizeof sb); font_text(font_style_of(1), 8, 20 + i * 11, t, 255, 255, 255); font_text(font_style_of(1), 168, 20 + i * 11, w, 255, 255, 255);
            font_raw = 0;
        }
        for (int i = 0; i < 3; i++) { t = font_shaped(HW[i], sb, sizeof sb); font_text(FS_HEAD, 8, 126 + i * 12, t, 255, 255, 255); font_text(FS_HEAD, 168, 126 + i * 12, HW[i], 255, 255, 255); }
        t = font_shaped("OPEN SLOT", sb, sizeof sb); font_text(FS_FUN, 8, 168, t, 255, 255, 255); font_text(FS_FUN, 168, 168, "OPEN SLOT", 255, 255, 255);
        font_text(FS_NUM, 8, 188, "OX 0123 7:45 OPEN", 255, 255, 255); font_text(FS_NUM, 168, 188, "OX 0123 7:45 OPEN", 255, 255, 255);
        font_text(FS_BIG, 8, 205, "OPEN", 255, 255, 255); font_text(FS_BIG, 168, 205, "OPEN", 255, 255, 255);
    }
    font_raw = 0;
}
#endif
#ifdef AUTO_SCREENS
// (test builds, AUTO_SCREENS=n: every overlay and pack screen in turn, n frames each, by themselves; test/fonts2_tour.sh makes the pad script that shoots them and turns the pages)
static int scr_load, scr_slot = -1;
#include "../test/fonts2_order.h"   // (scr_order[]: the screen of each slot, written by test/fonts2_tour.py)
static void scr_tick(void) {
    static int t0 = -1;
    if (t0 < 0) { if (state == ST_LIFE && life_started && frame > 20) t0 = VSync(-1); else return; }
    int vt = VSync(-1) - t0, k = vt / AUTO_SCREENS, ph = vt % AUTO_SCREENS;   // (counted in vblanks, so the 30 and 60 fps screens last the same)
    if (k != scr_slot) {
        scr_slot = k; scr_load = 0;
        if (ovl || state == ST_ARCADE || state == ST_REALM || state == ST_GOTCHI || state == ST_PARTY || state == ST_DJ || state == ST_SUPER || state == ST_DOG || state == ST_PRISON || state == ST_SPACE) { ovl = 0; audio_jukebox_stop(); ovl_leave(); }
        state = ST_LIFE; cash = 90000;
        extern void band_test_setup(int lv);
        switch (k < (int)sizeof scr_order ? scr_order[k] : 255) {
        case 0: scr_load = 1; break;
        case 1: sim_want_party = 1; break;
        case 2: band_test_setup(5); sim_want_super = 1; break;
        case 3: sim_want_dog = DOG_MAKE; break;
        case 4: sim_crime(CR_ASSAULT, 60); sim_crime(CR_ASSAULT, 20); sim_crime(CR_RESIST, 10); rap_sheet = 3; sim_want_prison = 3; break;
        case 5: sim_want_space = 1; space_tech[0] = 2; space_tech[1] = 1; space_tech[2] = 2; break;
        case 6: sim_want_resort = 1; break;
        case 7: sim_want_resort = 2; break;
        case 8: sim_want_resort = 5; break;
        case 9: sim_want_resort = 6; break;
        case 10: sim_want_resort = 9; break;
        case 11: sim_want_resort = 10; break;
        case 12: sim_want_resort = 11; break;
        case 13: sim_want_resort = 12; break;
        case 14: dj_xp = 300; sim_want_dj = 1; break;
        case 15: gotchi_buy(player); sim_want_gotchi = 2; break;
        case 16: sim_want_gotchi = 1; break;
        case 17: sim_want_gotchi = 4; break;
        case 18: sim_crime(CR_ASSAULT, 60); sim_crime(CR_ASSAULT, 20); sim_crime(CR_RESIST, 10); rap_sheet = 3; sim_arrest(0); break;
        case 20: menu_sel = 0; state = ST_PAUSE; break;
        case 21: prev_state = ST_LIFE; help_page = 0; state = ST_HELP; break;
        case 22: prev_state = ST_LIFE; help_page = 2; state = ST_HELP; break;
        case 23: travel_sel = 0; state = ST_TRAVEL; break;
        case 24: state = ST_STORY; break;
        case 25: panel_tab = 0; state = ST_PANEL; break;
        case 26: map_t = -1; state = ST_MAP; break;
        case 27: dir_open(); state = ST_DIR; break;
        case 28: jobs_board = 1; jobs_open(); sub_back = ST_LIFE; state = ST_JOBS; break;
        case 29: hm_tab = 0; homes_open(); break;
        case 30: craft_sel = 0; craft_msg_t = 0; state = ST_CRAFT; break;
        case 31: slots_open(0, ST_LIFE); break;
        case 32: nhood_open(0); break;
        case 33: worlds_open(0); break;
        case 34: worlds_open(1); break;
        case 35: name_open(dog_edit.name, 12, "NAME YOUR DOG", 0); break;
        case 36: sp_join = 1; sc_t = 0; state = ST_SPICK; break;
        case 37: wm_open_mode(0); break;
        case 38: mode_open(); break;
        case 39: ne_open(1); break;
        case 40: confirm_open("START OVER?", "YOUR LIFE IS NOT SAVED. THIS CANNOT BE UNDONE.", 0); break;
        case 41: sw_open(ST_LIFE); break;
        case 42: prev_state = ST_LIFE; state = ST_JUKEBOX; break;
        case 43: state = ST_OVER; break;
        case 44: rts_open(ST_LIFE, 1); break;
        case 45: sim_want_arcade = 101; break;
        case 46: if ((ovl = ovl_load("KINGDOM.OVL"))) { ovl->open(0); state = ST_REALM; } break;
        case 47: sim_want_arcade = AG_PRIZES + 1; break;
        case 48: build_x = sim_tile_x(&sims[player]); build_y = sim_tile_y(&sims[player]); room_on = 0; build_msg_t = 0; state = ST_BUILD; build_tool = BT_BUY; break;
        case 49: build_x = sim_tile_x(&sims[player]); build_y = sim_tile_y(&sims[player]); room_on = 0; build_msg_t = 0; state = ST_BUILD; build_tool = BT_FLOOR; break;
        case 50: { static const char *const o[8] = { "TALK", "JOKE", "TEASE", "FLIRT", "HUG", "COMPLIMENT", "WHAT IS IT?", "NEVER MIND" }; for (int i = 0; i < 8; i++) strcpy(pie_opt[i], o[i]); pie_cit = 1; pie_n = 8; pie_sel = 2; state = ST_PIE; } break;
        case 51: { static const char *const o[3] = { "SIT", "USE", "SELL" }; for (int i = 0; i < 3; i++) strcpy(pie_opt[i], o[i]); pie_cit = 0; pie_n = 3; pie_sel = 1; state = ST_PIE; } break;
        default: break;
        }
    }
}
#endif
static int title_t;
static void title_update(void) {
    title_t++;
#ifdef TITLE_FIX
    { static int st_; if (PRESSED(PAD_RIGHT)) st_++; if (PRESSED(PAD_LEFT)) st_--; title_t = TITLE_FIX + st_ * 40; title_ph = title_t * 2; }   // (test builds: the title room's camera held, moved by the pad: the same view from any two builds)
#endif
#ifdef AUTO_CELLS
    if (title_t == 30) {   // (test builds: how many cells a Bore needs, over thousands of Bores: rolled, every shape with every hair, dressed up)
        extern int dbg_cells[6]; Bore *b = crowd_temp_bore();
        for (int r = 0; r < 6000; r++) { memset(b, 0, sizeof *b); look_default(b); b->stage = (u8)(1 + r % 4); look_random(b);
            if (r & 1) { b->look[LK_SHAPE] = (u8)((r >> 1) % look_count(LK_SHAPE)); b->look[LK_HSTYLE] = (u8)((r >> 1) / look_count(LK_SHAPE) % look_count(LK_HSTYLE)); }
            if ((r & 3) == 3) for (int q = 0; q < LK_N; q++) if (look_is_slider(q)) b->look[q] = (u8)(r & 4 ? 8 : 0);
            look_build(b);
            if (b->ncell > dbg_cells[0]) { dbg_cells[0] = b->ncell; dbg_cells[4] = r; dbg_cells[5] = b->look[LK_SHAPE] * 100 + b->look[LK_HSTYLE]; }
            dbg_cells[2] += b->ncell; dbg_cells[3]++; }
    }
#endif
#ifdef AUTO_HELP
    if (title_t == 30) { prev_state = ST_MENU; help_page = AUTO_HELP; state = ST_HELP; return; }
#endif
#ifdef AUTO_STORY
    if (title_t == 30) { life_story = AUTO_STORY; worlds_go(0x5EED1234u, 0); return; }
#endif
#if defined(AUTO_WEAR) || defined(AUTO_FACE) || defined(AUTO_CAS)   // (test builds: straight into CREATE A BORE; AUTO_CAS=n starts at step n, 0 BASICS .. 6 SUMMARY)
    if (title_t == 30) { world_backup(); world_gen_studio(); create_open(ST_MENU);
#ifdef AUTO_CAS
        cas_go = AUTO_CAS;
#endif
        return; }
#endif
#if defined(AUTO_TEXT) || defined(AUTO_PKLIFE) || defined(AUTO_PARTY) || defined(AUTO_CITY) || defined(AUTO_STREAM) || defined(AUTO_GOTCHI) || defined(AUTO_GFIRST) || defined(AUTO_DJ) || defined(AUTO_SUPER) || defined(AUTO_SCREENS)
    if (title_t == 30) {
#ifdef CIT_PEOPLE
        pop_people = CIT_PEOPLE; pop_famsize = 2;   // (test builds: a bigger SAN BOREAS, PEOPLE 5 = PACKED, BIG households)
#endif
        life_started = 0; start_life(); cam_yaw = 2600; cam_pitch = 640; cam_dist = 1500; state = ST_LIFE; frame = 0;
#ifdef AUTO_TR   // (test builds: AUTO_TR bits: 1 three wishes done, 2 job level 5, 4 ten wishes done, 8 a teenager moves in, 16 slot 7 unlocked by hand)
        { u8 *wd_ = sims[player].tr->wd; if (AUTO_TR & 1) wd_[0] |= 0x0e; if (AUTO_TR & 4) { wd_[0] |= 0xfe; wd_[1] |= 0x07; } if (AUTO_TR & 2) job_level = 5; if (AUTO_TR & 16) tr_unl = 1;
          if (AUTO_TR & 8) { Bore b; look_default(&b); b.stage = AG_TEEN; look_random(&b); sim_add(&b, sim_tile_x(&sims[player]), sim_tile_y(&sims[player]) + 1, 1); }
          if (AUTO_TR & 32) for (int k = 0; k < 7; k++) { Bore b; look_default(&b); b.stage = (u8)(k == 0 ? AG_ELDER : k == 3 ? AG_CHILD : k == 5 ? AG_BABY : k == 4 ? AG_TEEN : AG_ADULT); look_random(&b); sim_add(&b, sim_tile_x(&sims[player]) + (k & 3), sim_tile_y(&sims[player]) + 1 + (k >> 2), 1); } }   // (32: a household of eight)
#endif
#ifdef CIT_KNOWN
        { int n = 0; for (int p = 0; p < pop_nper; p += CIT_KNOWN) { pop_per[p].met = 1; pop_per[p].rel = (s8)(10 + n % 70); n++; } pop_known_rebuild(); }   // (test builds: every CIT_KNOWNth person in SAN BOREAS knows you already)
#ifdef CIT_LIFE
        { extern int dbg_kn[4]; int c0 = clock_min; for (int d = 0; d < 3; d++) pop_midnight(); for (int h = 8; h <= 22; h++) { clock_min = h * 60; pop_hour(); } clock_min = c0; dbg_kn[3] = pop_kn_n; }   // (test builds: three days and a day's hours of their lives off the map, at once)
#endif
#endif
#ifdef AUTO_CITY
        travel_go(ZONE_CITY);
#endif
        return; }
#endif
    if (PRESSED(PAD_START) || PRESSED(PAD_CROSS)) { slots_scan(); state = ST_MENU; menu_sel = 0; audio_voice(VOICE_YAHOO); }
}
#define TITLE_RES (34 * 1024)
static void title_draw(void) {
    gfx_set_clear(10, 8, 30);
    gfx_set_ambient(96, 86);
    gfx_sky(0x8a3a20u, 0xe0a060u);                                           // an evening sky over the lot
    int tx = 9, ty = 13;                                                     // the house's lounge
    int fx = tx * TILE + TILE / 2, fz = -(ty * TILE + TILE / 2);
    cam_fx = fx; cam_fy = -220; cam_fz = fz;
    cam_yaw = (2048 + (isin(((title_ph * 3) >> 1) & 4095) >> 3)) & 4095;   // (by the vblanks that passed, two a frame at 30 FPS: a slow frame does not make the room stutter)
    cam_pitch = 420; cam_dist = 1500;
    camera_apply(fx, -220, fz);
    gfx_set_fog(2000, 5000);
    world_view_lvl = NUP; world_roof_show = 0;
    world_reserve = TITLE_RES; world_draw(tx, ty, title_t, 1); world_reserve = RESERVE_PEOPLE + RESERVE_UI;   // (the room gets all but what the logo, the Bore and the card take: at the people's share it lost pieces now and then as the camera swung)
    VECTOR p; setVector(&p, fx, 0, fz);
    Gait g = { 0 }; g.clock = frame; g.mood = 60; g.phase = (title_ph * 60) & 4095; g.amp = 4096;
    voxel_draw(&title_bore, &p, ((title_ph * 9) >> 1) & 4095, &g);
    gfx_shadow(&p, 70);
    // Let the 3D room and Bore speak for themselves; no drifting shafts or shiny title overlays.
    int logo = state == ST_TITLE || state == ST_MENU;   // (behind the options, the slots and the other screens the logo is left out: its 1057 rects used up the packet buffer, and the text on top was cut off)
#ifdef WALLS_DISC
    if (logo && !crowd_logo_ok) {   // (first time, or the arena was used since: the disc into it. The music is stopped for the read, as it is when you quit to the title)
        audio_jukebox_stop(); crowd_reset(); citizens_rebuild();
        if (!audio_cd_part("WALLS.BIN", LOGO_SEC, (LOGO_N * 5 + 2047) / 2048, logo_buf())) memset(logo_buf(), 0, LOGO_N * 5);   // (unreadable: the logo is not drawn)
        crowd_logo_ok = 1; title_music_resume();
    }
    if (logo && !((const LogoR *)logo_buf())[0].w) logo = 0;
#endif
    int logo_x = state == ST_MENU ? 12 : 70, logo_y = state == ST_MENU ? 35 : 4;
    int logo_scale = state == ST_MENU ? 4 : 6;
    for (int i = 0; logo && i < LOGO_N; i++) {
        int x = logo_x + LOGO_R[i].x * logo_scale / 5, y = logo_y + LOGO_R[i].y * logo_scale / 5;
        int w = logo_x + (LOGO_R[i].x + LOGO_R[i].w) * logo_scale / 5 - x, h = logo_y + (LOGO_R[i].y + LOGO_R[i].h) * logo_scale / 5 - y;
        gfx_rect_c(x, y, w < 1 ? 1 : w, h < 1 ? 1 : h, LOGO_P[LOGO_R[i].c], 0);
    }
    if (logo && state == ST_TITLE) { int w = gfx_text_w(1, "DIPPINN PRODUCTIONS"); gfx_text_raw(161 - w / 2, 113, 1, "DIPPINN PRODUCTIONS", 40, 30, 30); }
    if (logo && state == ST_TITLE) gfx_textc(160, 112, 1, "DIPPINN PRODUCTIONS", 230, 230, 236);
    if (state == ST_TITLE) {   // readable control prompt, without the oversized "VOXEL LIFE IN 3D" ribbon
        gfx_rect(100, 208, 120, 21, 12, 16, 25, 0);
#ifdef BORE_DC
        gfx_textc(160, 213, 1, "A OR START  PLAY", 235, 239, 243);
#else
        gfx_textc(160, 213, 1, "X OR START  PLAY", 235, 239, 243);
#endif
    }
}
// ---- THE WORLDS (STORY MODE): which SAN BOREAS to live in. Fresh dice, one of the presets, one you roll yourself on CREATE A
// WORLD (the map shows each as you go), or a mode: CASTAWAY ISLAND, or the missions and expansions ----
enum { WO_RANDOM, WO_PRE1, WO_PRE2, WO_PRE3, WO_CREATE, WO_CASTAWAY, WO_MORE, WO_N };
static const u32 wo_preset[3] = { 0x0B0E2001u, 0x51A7E5EDu, 0x7A11C0DEu };
static const char *const wo_cap[3] = { "MAPLE SHORES", "SUNNY HOLLOW", "PINE BAY" };   // the set worlds' names
static int gotchi_shelf;   // the BOREAGOTCHI! guide opened from the expansion shelf (not in a life)
static u8 pk_have[25]; static int pk_i;   // (pk_shelf: a pack's PAGE (PKINFO.OVL) is open from the shelf, not from a life)
static int wo_sel, wo_t, wo_more, wo_msel, wo_packed; static char wo_name[18];   // (wo_name: the capital named by the player, "" as made)
static u32 wo_seed, wo_painted, wo_custom = 0x00C0FFEEu;
static void paint_world(u32 seed) {                 // SAN BOREAS from above for that seed (the land, the highways, the towns), into the map's picture
    if (seed == wo_painted) return;
    wo_name_for(seed); bm_rename_clear(); if (wo_name[0]) bm_rename(0, wo_name); bm_new(seed);
    u16 *px = atlas_scratch();
    static const u16 tcol[6] = { RGB(4, 9, 19), RGB(25, 23, 15), RGB(10, 18, 7), RGB(5, 12, 5), RGB(24, 20, 12), RGB(15, 15, 15) };
    for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) px[y * 128 + x] = tcol[bm_terrain(x * 8 + 4, y * 8 + 4)] | 0x8000;
    for (int i = 0; i < bm_nseg(); i++) { int c, a, b, v; bm_seg(i, &c, &a, &b, &v);
        for (int k = a; k <= b; k += 4) { int x = v ? c / 8 : k / 8, y = v ? k / 8 : c / 8; px[y * 128 + x] = RGB(9, 9, 10) | 0x8000; } }
    for (int i = 0; i < bm_nset(); i++) { const Settle *st = bm_set(i); int r = MAX(1, st->r / 8);
        u16 col = st->kind == ST_CITY ? RGB(30, 22, 12) : st->kind == ST_TOWN ? RGB(28, 25, 16) : RGB(24, 22, 18);
        for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) if (x * x + y * y <= r * r + 1) {
            int X = st->x / 8 + x, Y = st->y / 8 + y; if (X >= 0 && Y >= 0 && X < 128 && Y < 128) px[Y * 128 + X] = col | 0x8000; } }
    atlas_vram_load(0, 256, 128, 128, px);
    crowd_flush();
    wo_painted = seed;
}
static void wo_name_for(u32 seed) {   // a set world's capital carries the world's name (any other: BORE CITY)
    bm_cap_name[0] = 0;
    for (int k = 0; k < 3; k++) if (seed && seed == wo_preset[k]) strcpy(bm_cap_name, wo_cap[k]);
}
static u32 wo_seed_of(int k) { return k >= WO_PRE1 && k <= WO_PRE3 ? wo_preset[k - WO_PRE1] : k == WO_CREATE ? wo_custom : 0; }
static void worlds_named(void) { wo_painted = 0; }   // (the map is drawn again, the new name on it)
static void worlds_open(int more) {   // 0: NEIGHBORHOODS, 1: the EXPANSIONS shelf
    pk_i = 0; wo_painted = 0; wo_sel = 0; wo_t = 0; wo_more = more; wo_msel = 0; wo_tab = 0; nh_sel = 0; bm_ovr_clear(); state = ST_WORLDS;
#ifdef AUTO_PACKS
    wo_more = 1; wo_msel = AUTO_PACKS;
#endif
}
static void worlds_go(u32 seed, int mode) {
    life_seed = seed; life_mode = mode; bm_gen = GEN_NEW; bm_packed = wo_packed; wo_name_for(seed); strcpy(life_cap, wo_name);
    if (!life_story && (state == ST_WORLDS || state == ST_WMAKE)) {
        if (world_backup()) { world_gen_studio(); create_open(state); }
        else audio_voice(VOICE_NAH);
        return;
    }
    life_enter();
}
static void life_enter(void) {
    life_started = 0; start_life();
    cam_yaw = 2600; cam_pitch = 640; cam_dist = 1500; state = ST_LIFE; frame = 0;
}
static void city_create(void) {
    life_story = 0; wo_packed = 0; wo_name[0] = 0;
    bm_dials_default(); isl_dials_default(); pop_people = 3; pop_famsize = 1; traffic_level = 2; traffic_load(0);
    bm_ovr_clear(); go_funds = 2; sim_season_lock = 0;
    worlds_go(1234, 0);
}
// ---- CREATE A WORLD: make your own. What kind of life, then dials for the land (or the castaway's island), the map as you turn them ----
enum { WM_START, WM_LAND, WM_SEA, WM_CLIM, WM_HILLS, WM_CAPSZ, WM_CITIES, WM_TOWNS, WM_VILS, WM_PEOPLE, WM_FAMS, WM_TRAFFIC, WM_STYLE, WM_SEASON, WM_FUNDS, WM_ISIZE, WM_ICOAST, WM_IJUNGLE, WM_IROCKS, WM_NAME, WM_SEED, WM_PLAY, WM_N };
static int wm_sel, wm_t, wm_start, wm_used, wm_isle_view;   // wm_start: 0 SAN BOREAS, 1 CASTAWAY ISLAND, 2 RAGS TO RICHES
static int wm_land, wm_sea = 2, wm_clim = 2, wm_hills = 2, wm_capsz = 2, wm_cities = 2, wm_towns = 6, wm_vils = 12, wm_people = 3, wm_fams = 1, wm_traffic = 2, wm_isize = 2, wm_icoast = 1, wm_ijungle = 1, wm_irocks = 1, wm_season, wm_funds = 2, wm_mode;   // wm_mode: 0 CREATE A WORLD, 1 the ISLAND CREATOR, 2 a neighborhood's town settings (from the editor)
static const char *const wmLbl[WM_N] = { "LIFE", "LAND", "SEA", "CLIMATE", "HILLS", "CAPITAL SIZE", "CITIES", "TOWNS", "VILLAGES", "PEOPLE", "HOUSEHOLDS", "TRAFFIC", "TOWN STYLE", "SEASON", "STARTING CASH", "ISLAND SIZE", "COAST", "JUNGLE", "ISLAND HILLS", "CAPITAL", "MAP NO.", "PLAY THIS WORLD" };
static const char *const wmStartNm[3] = { "SAN BOREAS", "CASTAWAY", "RAGS TO RICHES" };
static const char *const wmLandNm[BL_N] = { "MAINLAND", "ISLANDS", "ONE BIG ISLAND", "CONTINENT", "LAKES" };
static const char *const wmSeaNm[5] = { "VERY LOW", "LOW", "NORMAL", "HIGH", "VERY HIGH" };
static const char *const wmClimNm[5] = { "DESERT", "DRY", "MIXED", "GREEN", "JUNGLE" };
static const char *const wmHillNm[5] = { "FLAT", "GENTLE", "NORMAL", "HILLY", "MOUNTAINS" };
static const char *const wmCapNm[6] = { "TINY", "SMALL", "NORMAL", "BIG", "HUGE", "GIANT" };
static const char *const wmPeopleNm[6] = { "FEW", "SOME", "MANY", "NORMAL", "CROWDED", "PACKED" };
static const char *const wmTrafNm[5] = { "NONE", "LOW", "NORMAL", "BUSY", "JAMMED" };
static const char *const wmFamNm[4] = { "SMALL", "MIXED", "BIG", "HUGE" };
static const char *const wmI3[3][5] = { { "VERY SMALL", "SMALL", "MEDIUM", "BIG", "VERY BIG" }, { "SMOOTH", "WAVY", "WILD" }, { "LESS", "SOME", "MORE" } };
static const char *const wmSeasonNm[5] = { "CHANGING", "SPRING", "SUMMER", "AUTUMN", "WINTER" };
static const char *const wmBlurb[WM_N] = { "A HOME, STRANDED, OR BROKE", "THE SHAPE OF SAN BOREAS", "HOW MUCH OF IT THE SEA COVERS",
    "SAND AND SCRUB TO THICK FOREST", "HOW MUCH ROCKY HIGH GROUND", "HOW BIG BORE CITY IS", "BIG CITIES BESIDES THE CAPITAL", "MIDDLE-SIZED TOWNS", "LITTLE VILLAGES AND HAMLETS",
    "HOW MANY HOMES HAVE PEOPLE IN THEM", "SMALL: SINGLES, COUPLES. BIG: FAMILIES", "CARS ON THE STREETS. MORE IN OPTIONS: CHEATS", "ROOMY: GREEN GAPS. PACKED: BUILT UP", "HOLD THE YEAR ON ONE SEASON, OR LET IT TURN", "THE CASH THE FAMILY BEGINS WITH",
    "THE CASTAWAY'S ISLAND", "A ROUND SHORE, OR BAYS AND HEADLANDS", "HOW THICK THE TREES GROW", "ROCKY GROUND ON THE ISLAND",
    "X TO NAME THE CAPITAL CITY", "THE DICE: L R STEP, X NEW DICE", "START A LIFE HERE" };
static int wm_shown(int r) {
    if (wm_mode == 1) return (r >= WM_ISIZE && r <= WM_IROCKS) || r == WM_SEASON || r == WM_SEED || r == WM_PLAY;   // the island creator: the island's dials
    if (r >= WM_ISIZE && r <= WM_IROCKS) return 0;
    if (wm_mode == 2 && r == WM_START) return 0;
    return 1;
}
static int *wm_dial(int r, int *n) {
    switch (r) {
        case WM_START: *n = 3; return &wm_start; case WM_LAND: *n = BL_N; return &wm_land; case WM_SEA: *n = 5; return &wm_sea;
        case WM_CLIM: *n = 5; return &wm_clim; case WM_HILLS: *n = 5; return &wm_hills; case WM_CAPSZ: *n = 6; return &wm_capsz; case WM_CITIES: *n = BM_MAXCITY + 1; return &wm_cities;
        case WM_TOWNS: *n = BM_MAXTOWN + 1; return &wm_towns; case WM_VILS: *n = BM_MAXVIL + 1; return &wm_vils;
        case WM_PEOPLE: *n = 6; return &wm_people; case WM_FAMS: *n = 4; return &wm_fams; case WM_TRAFFIC: *n = 5; return &wm_traffic;
        case WM_STYLE: *n = 2; return &wo_packed; case WM_SEASON: *n = 5; return &wm_season; case WM_FUNDS: *n = 6; return &wm_funds; case WM_ISIZE: *n = 5; return &wm_isize; case WM_ICOAST: *n = 3; return &wm_icoast;
        case WM_IJUNGLE: *n = 3; return &wm_ijungle; case WM_IROCKS: *n = 3; return &wm_irocks;
        default: *n = 0; return 0;
    }
}
static void wm_apply(void) {   // the dials into the world makers
    bm_land = wm_land; bm_sea = wm_sea; bm_clim = wm_clim; bm_hills = wm_hills; bm_capsz = wm_capsz; bm_ncity = wm_cities; bm_ntown = wm_towns; bm_nvil = wm_vils; pop_people = wm_people; pop_famsize = wm_fams; traffic_level = wm_traffic; bm_packed = wo_packed;
    isl_size = wm_isize; isl_wild = wm_icoast; isl_jungle = wm_ijungle; isl_rocks = wm_irocks;
}
static u32 wm_painted_isle;
static void wm_open_mode(int m) {
    wm_mode = m; wm_sel = m == 1 ? WM_ISIZE : WM_LAND; if (m == 1) wm_start = 1; else if (wm_start == 1) wm_start = 0;
    wm_t = 0; wm_used = 1; wm_apply(); wo_painted = 0; wm_isle_view = 0; wm_painted_isle = 0; state = ST_WMAKE; audio_voice(VOICE_FINISHED);
}
static void wm_paint(void) {
    wm_apply(); wm_check_dials();
    int isle = wm_mode == 1;
    if (isle) {
        u32 key = wo_custom ^ (u32)(wm_isize | wm_icoast << 2 | wm_ijungle << 4 | wm_irocks << 6) * 0x9E3779B1u;
        if (!wm_isle_view || wm_painted_isle != key) { u16 *px = atlas_scratch(); world_isl_preview(wo_custom, px); atlas_vram_load(0, 256, 128, 128, px); wm_painted_isle = key; wo_painted = 0; }
        wm_isle_view = 1;
    } else { if (wm_isle_view) { wm_isle_view = 0; wo_painted = 0; } paint_world(wo_custom); wm_painted_isle = 0; }
}
static void wm_surprise(void) {   // SQUARE: every dial at random, and new dice
    u32 r = look_rand() * 2654435761u ^ ((u32)VSync(-1) * 40503u) ^ (u32)wm_t;
    wm_land = (int)(r % BL_N); wm_sea = 1 + (int)((r >> 4) % 3); wm_clim = (int)((r >> 7) % 5); wm_hills = (int)((r >> 10) % 5); wm_cities = (int)((r >> 13) % (BM_MAXCITY + 1)); wm_towns = (int)((r >> 24) % (BM_MAXTOWN + 1)); wm_vils = (int)((r >> 27) % (BM_MAXVIL + 1)); wm_capsz = (int)((r >> 5) % 6); wm_people = 1 + (int)((r >> 25) % 5); wm_fams = (int)((r >> 29) % 4);
    wo_packed = (int)((r >> 15) & 1); wm_isize = (int)((r >> 16) % 5); wm_icoast = (int)((r >> 18) % 3); wm_ijungle = (int)((r >> 20) % 3); wm_irocks = (int)((r >> 22) % 3);
    wo_custom = r * 40503u + 1; wo_painted = 0; wm_painted_isle = 0; audio_voice(VOICE_FINISHED);
}
static void wm_named(void) { wo_painted = 0; }
static void wm_check_dials(void) {   // a dial turned: the map is drawn again
    static u32 k0; u32 k = (u32)(bm_land | bm_sea << 3 | bm_clim << 6 | bm_hills << 9 | bm_packed << 12 | bm_capsz << 13 | bm_ncity << 16 | bm_ntown << 20 | bm_nvil << 25 | (u32)bm_capsz << 13);
    if (k != k0) { k0 = k; wo_painted = 0; }
}
static void wm_update(void) {
    wm_t++;
    int d = 0;
    if (PRESSED(PAD_UP)) do wm_sel = (wm_sel + WM_N - 1) % WM_N; while (!wm_shown(wm_sel));
    if (PRESSED(PAD_DOWN)) do wm_sel = (wm_sel + 1) % WM_N; while (!wm_shown(wm_sel));
    if (PRESSED(PAD_LEFT)) d = -1;
    if (PRESSED(PAD_RIGHT)) d = 1;
    if (PRESSED(PAD_CIRCLE)) { wo_painted = 0; wm_isle_view = 0; state = wm_mode == 2 ? ST_NHED : ST_MODE; if (wm_mode == 2) ne_from_settings(); return; }
    if (PRESSED(PAD_SQUARE)) wm_surprise();
    if (PRESSED(PAD_L1)) { wo_custom--; wo_painted = 0; }
    if (PRESSED(PAD_R1)) { wo_custom++; wo_painted = 0; }
    int n, *v = wm_dial(wm_sel, &n);
    if (v && d) { *v = (*v + n + d) % n; wo_painted = 0; audio_voice(VOICE_AGREE); }
    if (v && PRESSED(PAD_CROSS)) { *v = (*v + 1) % n; wo_painted = 0; audio_voice(VOICE_AGREE); }
    if (wm_mode != 1 && wm_start == 1) wm_start = d < 0 ? 0 : 2;   // (the castaway lives on the ISLAND CREATOR)
    if (wm_sel == WM_SEED && d) { wo_custom += (u32)d; wo_painted = 0; }
    if (wm_sel == WM_SEED && PRESSED(PAD_CROSS)) { wo_custom = look_rand() * 2654435761u ^ ((u32)VSync(-1) * 40503u); if (!wo_custom) wo_custom = 1; wo_painted = 0; audio_voice(VOICE_FINISHED); }
    if (wm_mode != 1 && (PRESSED(PAD_SELECT) || (wm_sel == WM_NAME && PRESSED(PAD_CROSS)))) { if (wm_mode == 2) name_open(nh_name, 17, "NAME THIS NEIGHBORHOOD", wm_named); else name_open(wo_name, 17, "NAME YOUR CAPITAL CITY", wm_named); return; }
    if (!wm_shown(wm_sel)) wm_sel = wm_mode == 1 ? WM_PLAY : WM_NAME;
    wm_paint();
    if (PRESSED(PAD_START) || (wm_sel == WM_PLAY && PRESSED(PAD_CROSS))) {
        wm_apply();
        if (wm_mode == 2) { wo_painted = 0; state = ST_NHED; ne_from_settings(); return; }
        life_story = 0; bm_ovr_clear(); sim_season_lock = wm_season; go_funds = wm_funds; worlds_go(wo_custom, wm_mode == 1 ? 1 : wm_start);
    }
}
static void wm_draw(void) {
    title_draw();
    ui_dim();
    char b[48];
    int top = ui_window(6, 6, 308, 228, wm_mode == 1 ? "ISLAND CREATOR" : wm_mode == 2 ? "TOWN SETTINGS" : "CREATE A WORLD", wm_mode == 1 ? IC_SUN : IC_BRUSH);
    int y = top + 1;
    int list[WM_N], nl = 0, at = 0; for (int r = 0; r < WM_N; r++) if (wm_shown(r)) { if (r == wm_sel) at = nl; list[nl++] = r; }
    const int VIS = 13; int first = CLAMP(at - VIS / 2, 0, MAX(0, nl - VIS));   // (a long list scrolls with the cursor)
    for (int li = first; li < MIN(nl, first + VIS); li++) {
        int r = list[li];
        int on = r == wm_sel, n;
        if (r == WM_PLAY) { ui_button(10, y + 1, 138, 15, wm_mode == 2 ? "BACK TO THE EDITOR" : wm_mode == 1 ? "BEGIN STRANDED" : wmLbl[r], IC_PLAY, on); y += 17; continue; }
        if (on) ui_round(10, y, 138, 12, 4, UI_BLUE, UI_BLUE2, 0);
        else if (r == WM_LAND || r == WM_ISIZE || r == WM_NAME) ui_round(10, y - 1, 138, 1, 0, UI_LINE, UI_LINE, 0);   // (a rule between the groups)
        ui_text(14, y + 2, 1, wmLbl[r], on ? UI_WHITE : UI_SOFT);
        const char *val = "";
        int *v = wm_dial(r, &n);
        if (r == WM_START) val = wmStartNm[wm_start]; else if (r == WM_LAND) val = wmLandNm[wm_land]; else if (r == WM_SEA) val = wmSeaNm[wm_sea];
        else if (r == WM_CLIM) val = wmClimNm[wm_clim]; else if (r == WM_HILLS) val = wmHillNm[wm_hills]; else if (r == WM_CAPSZ) val = wmCapNm[wm_capsz];
        else if (r == WM_CITIES || r == WM_TOWNS || r == WM_VILS) { sprintf(b, "%d", *v); val = b; } else if (r == WM_PEOPLE) val = wmPeopleNm[wm_people]; else if (r == WM_FAMS) val = wmFamNm[wm_fams]; else if (r == WM_TRAFFIC) val = wmTrafNm[wm_traffic];
        else if (r == WM_STYLE) val = wo_packed ? "PACKED" : "ROOMY"; else if (r >= WM_ISIZE && r <= WM_IROCKS) val = wmI3[r == WM_ISIZE ? 0 : r == WM_ICOAST ? 1 : 2][*v];
        else if (r == WM_SEASON) val = wmSeasonNm[wm_season]; else if (r == WM_FUNDS) { sprintf(b, "$%d", wmFundsV[wm_funds]); val = b; }
        else if (r == WM_NAME) val = wm_mode == 2 ? nh_name : wo_name[0] ? wo_name : "BORE CITY";
        else if (r == WM_SEED) { sprintf(b, "%08X", (unsigned)wo_custom); val = b; }
        int vx = 144 - ui_tw(1, val);
        ui_text(vx, y + 2, 1, val, on ? UI_WHITE : UI_BLUE2);
        if (on && (v || r == WM_SEED)) { ui_text(vx - 8, y + 2, 1, "<", UI_WHITE); }
        y += 13;
    }
    // the map: SAN BOREAS, or the castaway's island while its dials are picked
    const int MX = 162, MY = top + 2, MS = 138;
    ui_round(MX - 2, MY - 2, MS + 4, MS + 4, 4, UI_LINE, UI_LINE, 0);
    gfx_sprite_c(MX, MY, MS, MS, getTPage(2, 0, 0, 256), 0, 0, 128, 128, 128, 128, 128);
    if (!wm_isle_view && wo_painted) {
        for (int i = 0; i < bm_nset(); i++) { const Settle *st = bm_set(i); int x = MX + st->x * MS / BM_N, yy = MY + st->y * MS / BM_N, dd = st->kind == ST_CITY ? 6 : st->kind == ST_TOWN ? 4 : 3;
            ui_disc(x, yy, dd + 2, UI_RGB(40, 46, 60)); ui_disc(x, yy, dd, i == bm_capital() ? UI_RGB(255, 204, 48) : UI_WHITE); }
        const Settle *c = bm_set(bm_capital()); { int nf = 0; while (nf < pop_famcap && pop_fam[nf].n) nf++; (void)c; sprintf(b, "%d PLACES, %d HOMES", bm_nset(), pop_households(wm_people)); }
    } else strcpy(b, "THEY BEGIN STRANDED HERE");
    ui_badge(MX + 4, MY + 4, wm_isle_view ? "THE ISLAND" : "SAN BOREAS", UI_WHITE, UI_BLUE2);
    ui_text(MX, MY + MS + 5, 1, b, UI_INK);
    ui_wrap(MX, MY + MS + 16, MS + 6, 2, wmBlurb[wm_sel], UI_SOFT);
    ui_hints(160, 214, wm_mode == 2 ? "LR CHANGE|SQ SURPRISE ME|START OR O BACK TO THE EDITOR" : "LR CHANGE|SQ SURPRISE ME|START PLAY|O BACK", 1);
}

#define WO_NMORE 25
// the island creator, the base game's missions, the six older packs and THE LAND BOREFORE TIME (the GBA game's seven), then thirteen packs still to come
static const char *const moreNm[WO_NMORE] = { "ISLAND CREATOR", "STORY MISSIONS", "BORE-OUT MAN!", "BOREZIES!", "WORLD WAR BORE", "BORTUA FIGHTER", "BOREAGOTCHI!", "BOREPILOGUE", "THE LAND BOREFORE TIME",
    "SEASONS", "ISLAND PARADISE", "SUPERSTAR", "CRIME AND LAW", "FARM LIFE", "SKY AND SEA", "SPEED CITY", "BIG SCREEN", "YOUR IDEA", "MAGIC AND MYTH", "FAMILY FUN", "WILD WEST", "SPACE AGE", "CREATE A DOG", "DJ BOOTH", "REAL WORLD" };
static const char *const moreCard[WO_NMORE] = { "ISLAND|CREATOR", "STORY|MISSIONS", "BORE-OUT|MAN!", "BOREZIES!", "WORLD|WAR BORE", "BORTUA|FIGHTER", "BORE-|AGOTCHI!", "BORE-|PILOGUE", "THE LAND|BOREFORE|TIME",
    "SEASONS", "ISLAND|PARADISE", "SUPER-|STAR", "CRIME|AND LAW", "FARM|LIFE", "SKY AND|SEA", "SPEED|CITY", "BIG|SCREEN", "YOUR|IDEA", "MAGIC AND|MYTH", "FAMILY|FUN", "WILD|WEST", "SPACE|AGE", "CREATE|A DOG", "DJ|BOOTH", "REAL|WORLD" };
static const char *const moreBlurb[WO_NMORE] = {
    "STRANDED! VERY SMALL TO VERY BIG. COAST, JUNGLE, HILLS", "TEN LIVES WITH A STORY TO TELL. PICK ONE!", "A DESK JOCKEY BECOMES AN ASTRONAUT. A SPACE-HOP ARCADE GAME.",
    "THE TOWN GOES UNDEAD. BOARD UP THE WINDOWS, SHARE THE CANNED BEANS.", "THE EASTERN ARMY CUT DOWN YOUR HEDGE. RALLY THE STREET!", "PLAY IT AT THE ARCADE CABINET IN SAN BOREAS!",
    "A POCKET PET TOY: FEED, PLAY, BOND, HATCH EGGS, RAISE FAMILIES. $5000 AT ELECTRONICS SHOPS. X: THE GUIDE", "GROWN-UPS ONLY: RETIRE, WRITE YOUR WILL, LEAVE A LEGACY.", "WAKE A GIANT: PAUSE, STORY, KINGDOM MODE IN A LIFE!",
    "THE YEAR TURNS. X TURNS THE PACK ON OR OFF.", "A PRIVATE ISLAND: BEACH BARS, BOATS, A LONG HOLIDAY.", "FORM A BAND AND PLAY GIGS! PAUSE, SUPERSTAR BAND",
    "BREAK THE LAW AND FIND OUT.", "THE RANCH LEDGER: BARN, SILO, ORCHARD, BEES, A FARM STAND AND CONTRACTS.", "BOATS, BALLOONS, SEAPLANES AND VOYAGES. SAIL AND SOAR!",
    "RACE THE STREETS: GARAGES, TUNING, A CITY GRAND PRIX.", "MOVIE SETS, PREMIERES, AND A RED CARPET OF YOUR OWN.", "SOMETHING NEW. TELL US WHAT YOU WANT NEXT!",
    "WAND, SPELLBOOK, DRAGON. THE CORNER SHOP IS A TOWER.", "THROW PARTIES AT HOME: GUESTS, GAMES, A BIG CAKE.", "A DUSTY TOWN, A SHERIFF'S STAR, A SHOWDOWN AT NOON.",
    "A SPACEPORT FAR OUT. STUDY HARD. LOOK UP.", "PAUSE, PET CENTER. ADOPT OR MAKE A DOG.", "SPIN DECKS AT THE BOOTH. HOME AND CLUBS.", "REAL WEATHER AND HOLIDAYS." };
#define EX_PLAYABLE(i) ((i) == 0 || (i) == 1 || (i) == 5 || (i) == 6 || (i) == 8 || (i) == 9 || (i) == 10 || (i) == 11 || (i) == 12 || (i) == 13 || (i) == 14 || (i) == 19 || (i) == 21 || (i) == 22 || (i) == 23)
// the packs that are patches (tools/packs.py): the file each card needs on the disc (0: part of the base game, or not made yet)
static const char *const packFile[WO_NMORE] = { 0, 0, 0, 0, 0, "ARCADE.OVL", "GOTCHI.OVL", 0, "KINGDOM.OVL", 0, "PARADISE.OVL", "SUPER.OVL", "PRISON.OVL", "FARM.OVL", "SKYSEA.OVL", 0, 0, 0, 0, "PARTY.OVL", 0, "SPACE.OVL", "DOG.OVL", "DJ.OVL", 0 };
// 0: not looked at yet, 1: on the disc, 2: not installed (a stub, or no file)
// ---- PICK A MODE: the three ways in ----
static int md_sel, md_t;
static void mode_open(void) { md_sel = 0; md_t = 0; state = ST_MODE; }
static void mode_update(void) {
    md_t++;
    if (PRESSED(PAD_UP)) md_sel = (md_sel + 2) % 3;
    if (PRESSED(PAD_DOWN)) md_sel = (md_sel + 1) % 3;
    if (PRESSED(PAD_CIRCLE)) { sim_want_dog = 0; new_life_slot = -1; state = ST_MENU; return; }
    if (PRESSED(PAD_CROSS) || PRESSED(PAD_START)) {
        if (md_sel == 0) worlds_open(0); else if (md_sel == 1) wm_open_mode(0); else worlds_open(1);
    }
}
static void mode_draw(void) {
    title_draw(); ui_dim();
    int top = ui_window(6, 6, 308, 228, "PICK A MODE", IC_STAR);
    static const char *const nm[3] = { "NEIGHBORHOODS", "CREATE A WORLD", "EXPANSIONS" };
    static const s8 ic[3] = { IC_PIN, IC_BRUSH, IC_STAR };
    static const char *const bl[3] = { "LIVE IN ONE OF THE SET WORLDS, OR IN A NEIGHBORHOOD OF YOUR OWN FROM THE EDITOR: ROADS, BUILDINGS, TERRAIN, SEASONS", "DIAL IN THE LAND, SEA, CLIMATE, HILLS, TOWNS, PEOPLE, SEASON AND CASH, THEN WATCH THE MAP CHANGE", "THE ISLAND CREATOR, THE MISSIONS, AND THE EXPANSION PACKS TO TURN ON" };
    for (int i = 0; i < 3; i++) ui_button(12, top + 8 + i * 40, 132, 32, nm[i], ic[i], i == md_sel);
    ui_card(152, top + 4, 152, 150);
    ui_icon_disc(228, top + 40, 56, ic[md_sel], UI_BLUE2, UI_WHITE);
    ui_textc(228, top + 76, 1, nm[md_sel], UI_BLUE2);
    ui_wrap(160, top + 92, 136, 6, bl[md_sel], UI_INK);
    ui_hints(160, 214, "X OPEN|UP DOWN|O BACK", 1);
}
// ---- the neighborhoods you make: three on the card (BASLUS-00000BORE2-4 to 6), their dials and every change to the land ----
static int nh_sel, nh_have[3], nh_ask, nh_slot, nh_card; static char nh_names[3][18]; static const char *nh_msg; static u32 nh_seed;
static void ovr_save(void) {
    sv_u16(bm_ovr_n()); int it = 0, bx, by, f; u8 v[5];
    while (bm_ovr_next(&it, &bx, &by, &f, v)) { sv_u32((u32)(bx | by << 10 | f << 20)); for (int k = 0; k < 5; k++) if (f & (1 << k)) sv_u8(v[k]); }
}
static void ovr_load(void) {
    bm_ovr_clear(); int n = ld_u16(); if (n > 1300) { ld_fail(); return; }
    for (int i = 0; i < n; i++) { u32 e = ld_u32(); int bx = (int)(e & 1023), by = (int)((e >> 10) & 1023), f = (int)((e >> 20) & 31);
        for (int k = 0; k < 5; k++) if (f & (1 << k)) { int v = ld_u8(); bm_ovr_set(bx, by, 1 << k, v); } }
}
static void nh_save_body(void) {
    sv_str(nh_name, 17); sv_u32(nh_seed);
    u8 d[16] = { (u8)wm_land, (u8)wm_sea, (u8)wm_clim, (u8)wm_hills, (u8)wm_capsz, (u8)wm_cities, (u8)wm_towns, (u8)wm_vils, (u8)wm_people, (u8)wm_fams, (u8)wm_traffic, (u8)wo_packed, (u8)wm_season, (u8)wm_funds, 0, 0 };
    sv_n(d, 16); ovr_save();
}
static void nh_load_body(void) {
    ld_str(nh_name, 17); nh_seed = ld_u32(); u8 d[16]; ld_n(d, 16);
    wm_land = d[0] % BL_N; wm_sea = d[1] % 5; wm_clim = d[2] % 5; wm_hills = d[3] % 5; wm_capsz = d[4] % 6; wm_cities = d[5] % (BM_MAXCITY + 1); wm_towns = d[6] % (BM_MAXTOWN + 1); wm_vils = d[7] % (BM_MAXVIL + 1);
    wm_people = d[8] % 6; wm_fams = d[9] % 4; wm_traffic = d[10] % 5; wo_packed = d[11] & 1; wm_season = d[12] % 5; wm_funds = d[13] % 6;
    ovr_load();
}
static int nh_peek_i;
static void nh_peek_body(void) { ld_str(nh_names[nh_peek_i], 17); }
static void nh_scan(void) {
#ifdef BORE_DC
    loading("LOOKING AT THE VMU", 50);
#else
    loading("LOOKING AT THE MEMORY CARD", 50);
#endif
    nh_card = mcard_present(); nh_msg = 0; nh_ask = 0;
    SaveInfo si; mcard_dir_keep = 0;
    for (int i = 0; i < 3; i++) { nh_have[i] = nh_card && save_info(3 + i, &si); mcard_dir_keep = 1; nh_names[i][0] = 0; if (nh_have[i]) { nh_peek_i = i; if (!save_read(3 + i, nh_peek_body)) nh_have[i] = 0; } }
    mcard_dir_keep = 0;
}
static int nh_save(void) {
    loading("SAVING YOUR NEIGHBORHOOD", 50);
    SaveInfo in; memset(&in, 0, sizeof in); strncpy(in.name, nh_name, NAME_LEN - 1); save_set_info(&in);
    return save_write(3 + nh_slot, nh_save_body);
}
static void nh_play(void) {   // live in the neighborhood being edited (or just opened): its dials, seasons, cash, and every change
    wm_apply(); strncpy(wo_name, nh_name, 17); wo_name[17] = 0; life_story = 0; sim_season_lock = wm_season; go_funds = wm_funds;
    worlds_go(nh_seed, 0);
}
// ---- THE NEIGHBORHOOD EDITOR: the map from above, a block to a square. Paint the ground, raise and lower the land, lay roads, claim land
// for the town, place buildings (an EMPTY LOT is yours to build in your life), and set the town's season, cash and dials ----
enum { NT_GROUND, NT_RAISE, NT_LOWER, NT_ROAD, NT_BUILD, NT_CLAIM, NT_WILD, NT_UNDO, NT_N };
static const char *const neTool[NT_N] = { "GROUND", "RAISE", "LOWER", "ROADS", "BUILD", "CLAIM", "WILD", "UNDO" };
static const char *const neHelp[NT_N] = { "", "TERRAFORM UP: SEA, SAND, GRASS, ROCK", "TERRAFORM DOWN: ROCK, GRASS, SAND, SEA", "", "", "MAKE THE LAND PART OF THE TOWN",
    "GIVE THE LAND BACK TO THE WILD", "PUT THE BLOCK BACK AS THE DICE MADE IT" };
static const char *const neGnd[6] = { "SEA", "SAND", "GRASS", "FOREST", "DESERT", "ROCK" };
static const u8 neLots[] = { LOT_WILD, LOT_HOUSE, LOT_COTTAGE, LOT_TOWN, LOT_TWO, LOT_APART, LOT_SHOP, LOT_DINER, LOT_GYM, LOT_OFFICE, LOT_INN, LOT_POOL, LOT_SCHOOL, LOT_ARCADE, LOT_TOWER, LOT_HOTEL,
                             LOT_PARK, LOT_SQUARE, LOT_SKATE, LOT_EMPTY, LOT_FARM, LOT_CAFE, LOT_BAR, LOT_CINEMA, LOT_SALON, LOT_RESTAURANT, LOT_CLINIC, LOT_LIBRARY, LOT_SPA, LOT_GALLERY, LOT_GAS, LOT_CONV };
#define NE_NL ((int)sizeof neLots)
// ---- the diorama: a patch of the map as a 3D model: rolling land with shores, roads, trees, houses with roofs and yards (the neighborhood editor, the moving-in screen) ----
#define DC 160                 // a block's width in the model
#define HS 1                   // (the model's heights are the game's, in 18ths)
#define DW 16                  // blocks across the model, and deep
#define DD 13
typedef struct { u8 t, l, r, s, h, v; } DCell;   // h: elevation points (0 the sea); v: a block's own dice
typedef struct { u8 ft[4], rf, wk, wx0, wx1, dx, dv, l, v; } DBld;   // what stands on a lot (dio_bld): ft the walls in block tiles (0: nothing), rf: home 7, north 6, roof colour 3-5, steep 2, form 0-1; wk: wall 0-2 (7: not a plan's), storeys 3-5; wx: a wing; dx: the door, dv: the drive
static DCell dio_c[DD][DW];
static short dio_hv[DD + 1][DW + 1];   // the ground's height at every corner of a block (units): the corner's four blocks averaged
static u16 dio_vc[DD + 1][DW + 1];     // ... and its colour, lit from the north-west
static int dio_ox, dio_oy, dio_dirty = 1, dio_ax, dio_ay, dio_pitch = 520, dio_dist = 1500, dio_yaw;   // the window's north-west block; the camera's focus (blocks / 256)
static const u8 dTc[6][3] = { { 46, 110, 198 }, { 234, 216, 158 }, { 104, 170, 72 }, { 70, 130, 58 }, { 214, 176, 104 }, { 140, 132, 122 } };
static COLD __attribute__((noinline)) void dio_bld(int r, int c, DBld *d) {   // what stands on that block of the window, worked out from the same plan the world is built by (bm_lot_foot, world_roof_of), when it is drawn: no table kept
    BInfo b; bm_block(dio_ox + c, dio_oy + r, &b);
    memset(d, 0, sizeof *d); d->wk = 7; d->l = b.lot; d->v = (u8)(b.h >> 8);
    if (b.terrain == BT_SEA || b.set == 255 || b.lot >= LOT_N) return;
    u8 ft[5]; LotPlan pl; memset(&pl, 0, sizeof pl);
    if (!bm_lot_foot(dio_ox + c, dio_oy + r, &b, ft, &pl)) return;
    u8 sty, rcol, pit; int plan = ft[4] && bm_gen >= 7 && pl.type;
    if (plan) { ft[0] = pl.x0; ft[1] = pl.y0; ft[2] = pl.x1; ft[3] = pl.y1; if (pl.type == HT_TERRACE && pl.wx1) { ft[0] = MIN(ft[0], pl.wx0); ft[2] = MAX(ft[2], pl.wx1); } }
    memcpy(d->ft, ft, 4);
    world_roof_of(dio_ox + c, dio_oy + r, &b, ft, plan ? &pl : 0, &sty, &rcol, &pit);
    int north = pl.face == LF_NORTH && !(b.road & BR_MEGA);
    d->rf = (u8)(ft[4] << 7 | north << 6 | (rcol & 7) << 3 | (pit - 1) << 2 | sty);
    d->wk = (u8)(MIN(bm_storeys(&b), 7) << 3 | (plan ? (pl.pal * 2 + pl.wall) % 6 : 7));
    if (plan) { d->dx = pl.dx; d->dv = pl.drv; if (pl.type == HT_L && pl.wx1) { d->wx0 = pl.wx0; d->wx1 = pl.wx1; } }
}
static COLD void dio_fill(void) {
    for (int r = 0; r < DD; r++) for (int c = 0; c < DW; c++) {
        BInfo b; bm_block(dio_ox + c, dio_oy + r, &b);
        DCell *k = &dio_c[r][c]; k->t = b.terrain; k->l = b.lot; k->r = b.road; k->s = b.set; k->h = (u8)MIN(255, bm_hill(dio_ox + c, dio_oy + r) / 18 + (b.terrain == BT_SEA ? 0 : 1)); k->v = (u8)(b.h >> 8);
    }
    for (int r = 0; r <= DD; r++) for (int c = 0; c <= DW; c++) {
        int n = 0, sum = 0, cr = 0, cg = 0, cb = 0, riv = 0;
        for (int k = 0; k < 4; k++) { int cc = CLAMP(c - 1 + (k & 1), 0, DW - 1), rr = CLAMP(r - 1 + (k >> 1), 0, DD - 1); const DCell *q = &dio_c[rr][cc];
            int t = q->t % 6, v = (q->v & 15) - 8; sum += q->h + (t == BT_ROCKY ? (q->v & 7) * 3 : 0); n++; if (q->l == LOT_RIVER) riv++;
            int br = dTc[t][0], bg = dTc[t][1], bb = dTc[t][2];
            if (t == BT_ROCKY && q->h > 110) { br = 226; bg = 230; bb = 236; }   // snow on the peaks
            if (t == BT_SEA) v = (q->v & 7) - 3;
            cr += br + v; cg += bg + v; cb += bb + v; }
        if (riv) { cr = (cr + 4 * 130) / 2; cg = (cg + 4 * 112) / 2; cb = (cb + 4 * 74) / 2; }   // (a river's banks: mud, and the land dips to the water)
        dio_hv[r][c] = (short)(sum * HS / n - (riv ? 9 : 0)); dio_vc[r][c] = (u16)((CLAMP(cr / 4, 0, 255) >> 3) | ((CLAMP(cg / 4, 0, 255) >> 3) << 5) | ((CLAMP(cb / 4, 0, 255) >> 3) << 10));
    }
    for (int r = 0; r <= DD; r++) for (int c = 0; c <= DW; c++) {   // light from the north-west: a slope facing it is bright, one turned away dark
        int hw = dio_hv[r][MAX(0, c - 1)], he = dio_hv[r][MIN(DW, c + 1)], hn = dio_hv[MAX(0, r - 1)][c], hs = dio_hv[MIN(DD, r + 1)][c];
        int sh = CLAMP(160 + ((he - hw) * 5 + (hs - hn) * 3) / 3, 100, 232);
        u32 col = dio_vc[r][c]; int R = (int)((col & 31) << 3) * sh / 160, G = (int)(((col >> 5) & 31) << 3) * sh / 160, B = (int)(((col >> 10) & 31) << 3) * sh / 160;
        dio_vc[r][c] = (u16)((MIN(255, R) >> 3) | ((MIN(255, G) >> 3) << 5) | ((MIN(255, B) >> 3) << 10));
    }
    dio_dirty = 0;
}
static int dio_fhsnap, dio_ewin;
static void dio_look(int bx, int by, int snap) {   // aim at that block; the window follows when it nears an edge
    if (dio_ewin && !snap) { dio_ax += CLAMP((bx * 256 + 128 - dio_ax) / 4, -192, 192); dio_ay += CLAMP((by * 256 + 128 - dio_ay) / 4, -192, 192); bx = dio_ax >> 8; by = dio_ay >> 8; }   // (a screen that hops far: the window follows the camera as it flies, not the place it is flying to, or the camera looks off the model's edge)
    if (snap || bx - dio_ox < 5 || bx - dio_ox > DW - 6 || by - dio_oy < 4 || by - dio_oy > DD - 3) { dio_ox = bx - DW / 2; dio_oy = by - 8; dio_dirty = 1; }
    if (snap) { dio_ax = bx * 256 + 128; dio_ay = by * 256 + 128; dio_fhsnap = 1; }
    else if (!dio_ewin) { dio_ax += (bx * 256 + 128 - dio_ax) / 4; dio_ay += (by * 256 + 128 - dio_ay) / 4; }
}
#define DVC(r, c) ((u32)((dio_vc[r][c] & 31) << 3) | ((u32)(((dio_vc[r][c] >> 5) & 31) << 3) << 8) | ((u32)(((dio_vc[r][c] >> 10) & 31) << 3) << 16))
static int dio_fh;   // the focus's ground height (it eases; on a snap it jumps, or the first frames start from whatever the last screen left)
static void dio_cam(void) {
    int fx = (dio_ax - dio_ox * 256) * DC / 256, fz = -((dio_ay - dio_oy * 256) * DC / 256), cp = icos(dio_pitch), sp = isin(dio_pitch);
    int horiz = (dio_dist * cp) >> 12, up = (dio_dist * sp) >> 12;
    int cc = CLAMP((dio_ax - dio_ox * 256) / 256, 0, DW - 1), rr = CLAMP((dio_ay - dio_oy * 256) / 256, 0, DD - 1);
    { int tg = (dio_hv[rr][cc] + dio_hv[rr + 1][cc + 1]) / 2; if (dio_fhsnap) { dio_fh = tg; dio_fhsnap = 0; } else dio_fh += (tg - dio_fh) / 4; }
    cam.at.vx = fx; cam.at.vy = -dio_fh; cam.at.vz = fz;
    cam.eye.vx = fx - ((isin(dio_yaw) * horiz) >> 12); cam.eye.vz = fz - ((icos(dio_yaw) * horiz) >> 12); cam.eye.vy = -dio_fh - up;
    gfx_camera_update();
}
static int dio_zx, dio_zl;   // (dio_zl: 1 = a detail laid over another flat thing on the ground: a marking on a street, a drive on a lawn. The PS1's table buckets are 4 units, so the layers are 2 apart: ground 0, flat 2, flat on flat 4, standing things 6)
static __attribute__((noinline)) void dq(int ax, int ay, int az, int bx, int by, int bz, int cx, int cy, int cz, int dx, int dy, int dz, int r, int g, int b) {
    SVECTOR a, bb, c, d; setVector(&a, ax, ay, az); setVector(&bb, bx, by, bz); setVector(&c, cx, cy, cz); setVector(&d, dx, dy, dz);
    gfx_set_zbias((ay == by && by == cy && cy == dy ? 2 + 2 * dio_zl : 6) + 4 * dio_zx);   // (flat things on the ground sort over it; details on those; standing things over all)
    gfx_quad_f(&a, &bb, &c, &d, CLAMP(r, 0, 255), CLAMP(g, 0, 255), CLAMP(b, 0, 255), 0);
}
static __attribute__((noinline)) void dtri(int ax, int ay, int az, int bx, int by, int bz, int cx, int cy, int cz, int r, int g, int b) {
    SVECTOR a, bb, c; setVector(&a, ax, ay, az); setVector(&bb, bx, by, bz); setVector(&c, cx, cy, cz);
    gfx_set_zbias(6 + 4 * dio_zx);
    gfx_tri_f(&a, &bb, &c, CLAMP(r, 0, 255), CLAMP(g, 0, 255), CLAMP(b, 0, 255), 0);
}
#define Z_(r, f) (-((r) * DC + (f)))   // the model's z for block row r, f units south of its north edge
static int d_h(int c, int r, int fx, int fz) {   // the ground's height at (fx, fz) inside block (c, r)
    int top = dio_hv[r][c] + (dio_hv[r][c + 1] - dio_hv[r][c]) * fx / DC, bot = dio_hv[r + 1][c] + (dio_hv[r + 1][c + 1] - dio_hv[r + 1][c]) * fx / DC;
    return top + (bot - top) * fz / DC;
}
static __attribute__((noinline)) void d_tree(int x, int y, int z, int h, int rad, int shade, int lean) {   // a cone of leaves (three faces)
    int r1 = rad * 7 / 8, r2 = rad / 2, gr = 60 + shade, gg = 124 + shade, gb = 52 + shade / 2; (void)lean;
    int ax = x, az = z, ay = y - h;
    int p0x = x, p0z = z + rad, p1x = x - r1, p1z = z - r2, p2x = x + r1, p2z = z - r2;
    dtri(ax, ay, az, p0x, y, p0z, p1x, y, p1z, gr * 5 / 4, gg * 5 / 4, gb * 5 / 4);
    dtri(ax, ay, az, p2x, y, p2z, p0x, y, p0z, gr, gg, gb);
    dtri(ax, ay, az, p1x, y, p1z, p2x, y, p2z, gr * 3 / 4, gg * 3 / 4, gb * 3 / 4);
}
// ---- what stands on a lot, from the same plan the world is built by (bm_lot_foot, world_roof_of): the walls where they are, off-centre, set back, a home's wing and drive, the roof's form and colours ----
#define DT(t) ((t) * 80 / 9)                      // a tile of the block in model units (a block is BM_BLK = 18 tiles, DC units)
#define DS1 28                                    // a storey's height
static COLD __attribute__((noinline)) void dQ(int ax, int ay, int az, int bx, int by, int bz, int cx, int cy, int cz, int dx, int dy, int dz, const u8 *c, int sh) {   // a quad in the colour c * sh / 256
    dq(ax, ay, az, bx, by, bz, cx, cy, cz, dx, dy, dz, c[0] * sh >> 8, c[1] * sh >> 8, c[2] * sh >> 8);
}
static COLD __attribute__((noinline)) void d_roof(int x0, int x1, int zn, int zs, int yt, int sty, int pit, const u8 *rc, const u8 *wc, int east) {   // the roof on a box (x0 .. x1, zs .. zn, the walls up to yt): the faces the camera (south, looking north) can see
    static const u8 flat[3] = { 128, 126, 122 };
    int w = x1 - x0, d = zn - zs, zm = (zn + zs) / 2, ex = east ? x1 : x0;
    if (sty == 2) { dQ(x0, yt - 2, zn, x1, yt - 2, zn, x0, yt - 2, zs, x1, yt - 2, zs, flat, 256); return; }
    int ya = yt - world_roof_rise(pit, MIN(DT(3),(sty==3?w:MIN(w,d))/2)), alongx = sty != 3 && d <= w, hip = sty == 0, m = hip ? MIN(w, d) / 4 : 0, xm = (x0 + x1) / 2;
    int za = alongx ? zm : zn - m, zb = alongx ? zm : zs + m, xa = alongx ? x0 + m : xm, xb = alongx ? x1 - m : xm;   // (the ridge's two ends)
    if (alongx) {   // the ridge runs east-west (a hip's runs between its two corners): a slope to the south, the end that shows
        dQ(xa, ya, zm, xb, ya, zm, x0, yt, zs, x1, yt, zs, rc, 215);
        if (hip) dtri(ex, yt, zs, ex, yt, zn, east ? xb : xa, ya, zm, rc[0] * 165 >> 8, rc[1] * 165 >> 8, rc[2] * 165 >> 8); else dtri(ex, yt, zs, ex, yt, zn, ex, ya, zm, wc[0] * 190 >> 8, wc[1] * 190 >> 8, wc[2] * 190 >> 8);
    } else {        // the ridge runs north-south
        dQ(xm, ya, za, xm, ya, zb, ex, yt, zn, ex, yt, zs, rc, 165);
        if (hip) dtri(x0, yt, zs, x1, yt, zs, xm, ya, zb, rc[0] * 215 >> 8, rc[1] * 215 >> 8, rc[2] * 215 >> 8); else dtri(x0, yt, zs, x1, yt, zs, xm, ya, zs, wc[0] * 190 >> 8, wc[1] * 190 >> 8, wc[2] * 190 >> 8);
    }
}
static COLD __attribute__((noinline)) void dV(int xa, int xb, int ya, int yb, int za, int zb, const u8 *c, int sh) {   // an upright rectangle (x or z the same at both ends), ya its top, yb its foot; colour c * sh / 256
    dq(xa, ya, za, xb, ya, zb, xa, yb, za, xb, yb, zb, c[0] * sh >> 8, c[1] * sh >> 8, c[2] * sh >> 8);
}
static COLD __attribute__((noinline)) void d_bld(int c, int r, const DBld *k, int hy, int east, int deco) {   // a building on its lot: body (and a home's garage wing), roof, and (deco) its door, windows and drive. hy: the ground under it
    int home = k->rf >> 7, north = (k->rf >> 6) & 1, sto = (k->wk >> 3) & 7, X = c * DC, x0 = X + DT(k->ft[0]), x1 = X + DT(k->ft[2] + 1), zn = Z_(r, DT(k->ft[1])), zs = Z_(r, DT(k->ft[3] + 1)), y0 = -hy, wh = sto * DS1;
    u8 wc[3]; const u8 *rc = world_roof_rgb((k->rf >> 3) & 7); int wk = k->wk & 7, l = k->l;
    if (home && wk != 7) world_plan_wall_rgb(wk, wc);
    else if (home) { static const u8 wall[6][3] = { { 240, 226, 186 }, { 196, 214, 232 }, { 238, 208, 128 }, { 244, 244, 238 }, { 232, 186, 178 }, { 184, 196, 178 } }; memcpy(wc, wall[k->v % 6], 3); }
    else { static const u8 shop[3] = { 214, 220, 240 }, tow[3] = { 168, 184, 210 }, civ[3] = { 236, 228, 212 }, apt[3] = { 214, 170, 140 };
           memcpy(wc, l == LOT_APART ? apt : (l == LOT_TOWER || l == LOT_OFFICE || l == LOT_HOTEL) ? tow : (l == LOT_SCHOOL || l == LOT_LIBRARY || l == LOT_GALLERY || l == LOT_CLINIC || l == LOT_CINEMA) ? civ : shop, 3); }
    if (deco) {   // (the second pass, while the frame has room: the door, two windows, the drive)
        static const u8 dc[2][3] = { { 150, 196, 236 }, { 122, 82, 52 } }, vc[3] = { 182, 180, 172 };
        if (!north || !home) {   // (the front wall faces the camera: two windows, and a home's door)
            for (int i = 0; i < 3; i++) {
                int xa = i == 0 ? x0 + DT(2) : i == 1 ? x1 - DT(3) : X + DT(k->dx);
                if (i == 2 ? home : sto <= 2 && l != LOT_FARM) dV(xa, xa + DT(1), i == 2 ? y0 - 18 : y0 - wh + 10, i == 2 ? y0 : y0 - wh + 22, zs, zs, dc[i == 2], 256);
            }
        }
        if (home && k->dv) {   // the drive: from the street edge to the first wall in its way (the body's front, the wing's) or beside the house to its back
            int dxa = X + DT(k->dv), a = north ? BM_LOT0 : BM_BLK, b, f0 = k->ft[0], f1 = k->ft[1], f2 = k->ft[2], f3 = k->ft[3];
            int ob = k->dv + 1 >= f0 && k->dv <= f2, ow = k->wx1 && k->dv + 1 >= k->wx0 && k->dv <= k->wx1;
            b = north ? (ob ? f1 : ow ? f1 + 2 : f3 + 1) : (ob ? f3 + 1 : ow ? f3 - 1 : f1);
            dio_zl = 1; dQ(dxa, y0 - 2, Z_(r, DT(MIN(a, b))), dxa + DT(2), y0 - 2, Z_(r, DT(MIN(a, b))), dxa, y0 - 2, Z_(r, DT(MAX(a, b))), dxa + DT(2), y0 - 2, Z_(r, DT(MAX(a, b))), vc, 256); dio_zl = 0;
        }
        return;
    }
    if (home && k->wx1) {   // the garage wing of an L: a low block beside the body, set back two rows from the front, under its own ridge
        int wx0 = X + DT(k->wx0), wx1 = X + DT(k->wx1 + 1), wn = north ? Z_(r, DT(k->ft[1] + 2)) : zn, ws = north ? zs : Z_(r, DT(k->ft[3] - 1)), gh = wh * 4 / 5, sx = east ? wx1 : wx0;
        dV(wx0, wx1, y0 - gh, y0, ws, ws, wc, 215);
        if (east ? k->wx0 > k->ft[0] : k->wx1 < k->ft[2]) dV(sx, sx, y0 - gh, y0, wn, ws, wc, east ? 170 : 140);
        d_roof(wx0, wx1, wn, ws, y0-gh, 1, 1, rc, wc, east);
    }
    dV(x0, x1, y0 - wh, y0, zs, zs, wc, 230);                                              // the south wall
    dV(east ? x1 : x0, east ? x1 : x0, y0 - wh, y0, zn, zs, wc, east ? 175 : 145);         // the side that shows
    d_roof(x0, x1, zn, zs, y0 - wh, k->rf & 3, 1 + ((k->rf >> 2) & 1), rc, wc, east);
}
static COLD __attribute__((noinline)) void d_strip(int o, int c, int r, int u0, int u1, int v0, int v1, int lift, const u8 *col) {   // a flat strip on the ground of block (c, r): u along a street, v across it (o 0: a street along the block's top, u east; o 1: down its left, u south), the heights from the land
    int X = c * DC, v[4] = { v0, v0, v1, v1 }, u[4] = { u0, u1, u0, u1 }, p[12];
    for (int i = 0; i < 4; i++) { int w = CLAMP(v[i], 0, DC); p[i * 3] = X + (o ? v[i] : u[i]); p[i * 3 + 1] = -d_h(c, r, o ? w : u[i], o ? u[i] : w) - lift; p[i * 3 + 2] = Z_(r, o ? u[i] : v[i]); }
    dq(p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7], p[8], p[9], p[10], p[11], col[0], col[1], col[2]);
}
static COLD __attribute__((noinline)) void d_road(int c, int r, int rd, int nt, int lt, int deco) {   // rd: &1 a street along the block's top, &2 down its left, &4 only the corner paved. deco 0: the tarmac; 1: the pavements (a tile, on the lot's side, and the far side of the street) and the lines down the middle. nt, lt: the block above / to the left is a town block (the pavement carries on into it)
    static const u8 asp[3] = { 72, 72, 80 }, pv[3] = { 196, 194, 186 }, ln[3] = { 226, 200, 70 };
    int RW = DT(5), P = DT(6), Q = DT(1);
    if (rd & 4) { if (!deco) d_strip(0, c, r, 0, RW, 0, RW, 2, asp); return; }
    for (int o = 0; o < 2; o++) {
        if (!((rd >> o) & 1)) continue;
        if (!deco) { dio_zl = 0; d_strip(o, c, r, 0, DC, 0, RW, 2, asp); continue; }
        dio_zl = 1;   // (the pavements and the lines lie on the tarmac or the lawn: a layer above)
        d_strip(o, c, r, RW, DC, RW, P, 2, pv);
        if (o ? lt : nt) d_strip(o, c, r, RW, DC, -Q, 0, 2, pv);   // (the last row of the lot above, the last column of the one to the left)
        d_strip(o, c, r, (o ? rd & 1 : rd & 2) ? RW : 0, DC, RW / 2 - 1, RW / 2 + 1, 3, ln);
    }
    dio_zl = 0;
}
#define DIO_CELL_MAX 800   // the most a block's trimmings can take (bytes)
int dio_bytes0;      // (what the essentials took, for the tests)
static COLD __attribute__((noinline)) void d_ground(int c, int r, int x0, int z0, int x1, int z1, int cr, int cg, int cb) {   // a patch of the lot's ground (tiles x0 .. x1 - 1, z0 .. z1 - 1 of the block)
    const u8 col[3] = { (u8)cr, (u8)cg, (u8)cb };
    d_strip(0, c, r, DT(x0), DT(x1), DT(z0), DT(z1), 1, col);
}
static COLD __attribute__((noinline)) void dio_cell(int r, int c, int fc, int fr, int pass) {   // one block of the model. pass 0: what must be there (the ground, the streets' tarmac, every building's body); pass 1: the trimmings (trees, windows, doors, drives, pavements, lines), nearest the focus first, only while the frame has room
    {
        const DCell *k = &dio_c[r][c]; int t = k->t % 6, l = k->l, x0 = c * DC, v = k->v;
        if (t == BT_SEA) return;
        int dist = MAX(ABS(c - fc), ABS(r - fr)), near = dist <= 5;
        int hy = d_h(c, r, DC / 2, DC / 2), rd = k->r & 7, mg = l != LOT_RIVER && (k->r & BR_MEGA);
        if (mg) { if (BR_PART(k->r) & 1) rd &= ~2; if (BR_PART(k->r) & 2) rd &= ~1; }   // (inside a big place the streets between its blocks are gone)
        if (rd) d_road(c, r, rd, r > 0 && dio_c[r - 1][c].s != 255, c > 0 && dio_c[r][c - 1].s != 255, pass);
        if (l == LOT_WILD || l == LOT_RIVER) {
            if (l == LOT_RIVER) {   // the water with a pavement walk down each bank; the street along the edge crosses it as a bridge (version 7: only where it is)
                if (pass) return;
                int vert = k->r & BR_MEGA, br = bm_gen < 7 || (vert ? k->r & 1 : k->r & 2), s0 = br ? BM_LOT0 : 0;
                if (vert) { d_ground(c, r, 5, s0, 7, BM_BLK, 196, 194, 186); d_ground(c, r, 14, s0, 16, BM_BLK, 196, 194, 186); d_ground(c, r, 7, s0, 14, BM_BLK, 70, 130, 222); }
                else { d_ground(c, r, s0, 5, BM_BLK, 7, 196, 194, 186); d_ground(c, r, s0, 14, BM_BLK, 16, 196, 194, 186); d_ground(c, r, s0, 7, BM_BLK, 14, 70, 130, 222); }
                return;
            }
            if (!pass || dist > 9) return;
            int nt = t == BT_FOREST ? 4 : t == BT_GRASS ? ((v & 3) == 0) + ((v & 12) == 0) : t == BT_ROCKY ? (v % 3 == 0) : 0;
            for (int i = 0; i < nt; i++) { int fx = 24 + (((v >> 1) * (i + 3) * 37) & 63) + i * 14, fz = 30 + (((v >> 2) * (i + 5) * 53) & 63) + (i & 1) * 20; if (fx > DC - 18) fx = DC - 18; if (fz > DC - 18) fz = DC - 18;
                if ((k->r & 1) && fz < 44) fz += 40; if ((k->r & 2) && fx < 44) fx += 40; d_tree(x0 + fx, -d_h(c, r, fx, fz), Z_(r, fz), t == BT_ROCKY ? 40 : 66 + (v & 15), t == BT_ROCKY ? 18 : 24, (v & 7) * 3 - 8, 0); }
            return;
        }
        if (l == LOT_PARK || l == LOT_SQUARE || l == LOT_SKATE) {
            static const u8 pk[3] = { 96, 172, 84 }, sq[3] = { 206, 202, 188 }, sk[3] = { 120, 120, 128 };
            const u8 *pc = l == LOT_PARK ? pk : l == LOT_SQUARE ? sq : sk;
            if (!pass) d_ground(c, r, BM_LOT0, BM_LOT0, BM_BLK, BM_BLK, pc[0], pc[1], pc[2]);
            if (l == LOT_PARK) { if (!pass) { dio_zl = 1; d_ground(c, r, 8, 8, 12, 11, 70, 140, 222); dio_zl = 0; }   // a pond
                if (pass) for (int i = 0; i < 4; i++) { int fx = 50 + i * 26, fz = 52 + ((i * 41 + v) & 63); d_tree(x0 + fx, -hy, Z_(r, fz), 70, 24, i * 4 - 6, 0); } }
            return;
        }
        if (l == LOT_EMPTY) { if (pass) return; d_ground(c, r, BM_LOT0, BM_LOT0, BM_BLK, BM_BLK, 168, 140, 96);
                       { static const u8 sc[3] = { 250, 226, 60 }; dV(x0 + 70, x0 + 76, -hy - 22, -hy, Z_(r, 70), Z_(r, 70), sc, 256); } return; }
        DBld bd; const DBld *d = &bd; dio_bld(r, c, &bd);   // (the pool, the farm, a building: what stands there)
        if (l == LOT_POOL && !d->ft[2]) {   // the community pool: a fenced paved deck round the water
            if (pass) return; d_ground(c, r, BM_LOT0, BM_LOT0, BM_BLK, BM_BLK, 190, 188, 180);
            int a = (d->rf >> 6) & 1 ? 10 : 8; dio_zl = 1; d_ground(c, r, 8, a, 15, a + 5, 70, 140, 222); dio_zl = 0; return;
        }
        if (l == LOT_FARM) {   // rows of crops across the lot (a field: all of it; a farm: the left of it, and the barn on the right)
            if (!pass) { d_ground(c, r, BM_LOT0 + 1, BM_LOT0 + 1, BM_BLK, BM_BLK, 150, 190, 80); int x1_ = d->ft[2] ? 12 : BM_BLK;
                for (int i = 0; i < 6; i++) { dio_zl = 1; d_ground(c, r, BM_LOT0 + 1, BM_LOT0 + 1 + 2 * i, x1_, BM_LOT0 + 2 + 2 * i, 150, 120, 66); dio_zl = 0; } }
            if (!d->ft[2]) return;
        }
        if (!d->ft[2]) return;   // (nothing built there)
        int home = d->rf >> 7;
        if (!pass) {   // the lot's ground: lawn round a home, paving round a place
            if (l != LOT_FARM) d_ground(c, r, BM_LOT0, BM_LOT0, BM_BLK, BM_BLK, home ? 118 : 150, home ? 184 : 150, home ? 84 : 156);
            d_bld(c, r, d, hy, c < fc, 0);
        } else if (near || !home) {
            d_bld(c, r, d, hy, c < fc, 1);
            if (home) { int e = d->dv ? d->dv < 9 : d->dx < 11, tx = e ? 16 : 7, tz = (d->rf >> 6) & 1 ? 7 : 15; d_tree(x0 + DT(tx), -d_h(c, r, DT(tx), DT(tz)), Z_(r, DT(tz)), 54, 20, 0, 0); }   // (a yard tree on the side away from the drive)
            else if (((d->wk >> 3) & 7) >= 3) { static const u8 wn_[3] = { 70, 100, 150 }; int ns = (d->wk >> 3) & 7; for (int i = 1; i < ns; i++) dV(x0 + DT(d->ft[0] + 1), x0 + DT(d->ft[2]), -hy - i * DS1 - 9, -hy - i * DS1, Z_(r, DT(d->ft[3] + 1)), Z_(r, DT(d->ft[3] + 1)), wn_, 256); }
        }
    }
}
static COLD void dio_draw(int curx, int cury, int brush, int tick) {   // the model; a cursor over brush x brush blocks at (curx, cury) (brush 0: none)
    if (dio_dirty) dio_fill();
    dio_cam();
    gfx_set_identity();
    int fc = CLAMP((dio_ax - dio_ox * 256) / 256, 0, DW - 1), fr = CLAMP((dio_ay - dio_oy * 256) / 256, 0, DD - 1);
    gfx_set_zbias(0); dio_zx = 0;
    for (int r = 0; r < DD; r++) for (int c = 0; c < DW; c++) {   // the land: a gouraud quad a block, from the heights at its four corners
        SVECTOR a, b, cc, d; int x0 = c * DC, x1 = x0 + DC;
        setVector(&a, x0, -dio_hv[r][c], Z_(r, 0)); setVector(&b, x1, -dio_hv[r][c + 1], Z_(r, 0)); setVector(&cc, x0, -dio_hv[r + 1][c], Z_(r, DC)); setVector(&d, x1, -dio_hv[r + 1][c + 1], Z_(r, DC));
        gfx_quad_g(&a, &b, &cc, &d, DVC(r, c), DVC(r, c + 1), DVC(r + 1, c), DVC(r + 1, c + 1), 0);
    }
    {   // the skirt: the land is a slab of earth, not a sheet in the air (soil colours, darker and darker as it goes down)
        #define SKQ(xa, za, ya, xb, zb, yb) { SVECTOR a_, b_, c_, d_; setVector(&a_, xa, ya, za); setVector(&b_, xb, yb, zb); setVector(&c_, xa, (ya) + 110, za); setVector(&d_, xb, (yb) + 110, zb); \
            gfx_quad_g(&a_, &b_, &c_, &d_, 0x3a5f86, 0x3a5f86, 0x14202e, 0x14202e, 0); }
        for (int c = 0; c < DW; c++) { SKQ(c * DC, Z_(0, 0), -dio_hv[0][c], (c + 1) * DC, Z_(0, 0), -dio_hv[0][c + 1]); SKQ(c * DC, Z_(DD - 1, DC), -dio_hv[DD][c], (c + 1) * DC, Z_(DD - 1, DC), -dio_hv[DD][c + 1]); }
        for (int r = 0; r < DD; r++) { SKQ(0, Z_(r, 0), -dio_hv[r][0], 0, Z_(r, DC), -dio_hv[r + 1][0]); SKQ(DW * DC, Z_(r, 0), -dio_hv[r][DW], DW * DC, Z_(r, DC), -dio_hv[r + 1][DW]); }
        #undef SKQ
    }
    for (int r = 0; r < DD; r++) for (int c = 0; c < DW; c++) dio_cell(r, c, fc, fr, 0);
    dio_bytes0 = gfx_bytes_used();
    for (int d = 0; d <= DW; d++) for (int r = MAX(0, fr - d); r <= MIN(DD - 1, fr + d); r++) for (int c = MAX(0, fc - d); c <= MIN(DW - 1, fc + d); c++) {   // (the trimmings, ring by ring out from the focus: when the room runs out the far ones go, the same ones every frame)
        if (MAX(ABS(c - fc), ABS(r - fr)) != d) continue;
        if (gfx_room() < DIO_CELL_MAX + (brush > 0 ? brush * brush * 48 + 400 : 0)) goto trimmed;   // (the cursor's room is kept too)
        dio_cell(r, c, fc, fr, 1);
    }
    trimmed:
    dio_zx = 1;
    if (brush > 0 && curx >= dio_ox && cury >= dio_oy && curx < dio_ox + DW && cury < dio_oy + DD) {   // the cursor: a glowing patch of ground and four posts
        int n = brush, hh = n / 2, c = curx - dio_ox, r = cury - dio_oy, p = 200 + (isin((tick * 140) & 4095) >> 6);
        int gx0 = (c - hh) * DC, gx1 = (c + hh + 1) * DC; (void)gx0; (void)gx1;
        for (int j = -hh; j <= hh; j++) for (int i = -hh; i <= hh; i++) {   // (laid on the ground, block by block, so it follows the land)
            int cc = c + i, rr = r + j; if (cc < 0 || rr < 0 || cc >= DW || rr >= DD) continue; int x0 = cc * DC;
            dq(x0, -dio_hv[rr][cc] - 6, Z_(rr, 0), x0 + DC, -dio_hv[rr][cc + 1] - 6, Z_(rr, 0), x0, -dio_hv[rr + 1][cc] - 6, Z_(rr, DC), x0 + DC, -dio_hv[rr + 1][cc + 1] - 6, Z_(rr, DC), MIN(255, p + 40), p, 60);
        }
        for (int k = 0; k < 4; k++) { int cc = CLAMP(c + (k & 1 ? hh : -hh), 0, DW - 1), rr = CLAMP(r + (k & 2 ? hh : -hh), 0, DD - 1), px = cc * DC + (k & 1 ? DC - 10 : 0), pz = Z_(rr, k & 2 ? DC - 10 : 0), py = -dio_hv[rr][cc] - 6;
            dq(px, py - 130, pz, px + 10, py - 130, pz, px, py, pz, px + 10, py, pz, 255, 232, 70); dq(px + 10, py - 130, pz, px + 10, py - 130, pz - 10, px + 10, py, pz, px + 10, py, pz - 10, 200, 180, 50); }
    }
    gfx_set_zbias(0); dio_zx = 0;
}
static void dio_post(int bx, int by, int r, int g, int b, int tall) {   // a marker post on a block (the moving-in screen's lots)
    int c = bx - dio_ox, rr = by - dio_oy; if (c < 0 || rr < 0 || c >= DW || rr >= DD) return;
    int x0 = c * DC + 56, zn = Z_(rr, 56), yy = -d_h(c, rr, 80, 80) - 4;
    dq(x0, yy - tall, zn, x0 + 36, yy - tall, zn, x0, yy - tall, zn - 36, x0 + 36, yy - tall, zn - 36, r, g, b);
    dq(x0, yy - tall, zn - 36, x0 + 36, yy - tall, zn - 36, x0, yy, zn - 36, x0 + 36, yy, zn - 36, r * 210 >> 8, g * 210 >> 8, b * 210 >> 8);
    dq(x0 + 36, yy - tall, zn, x0 + 36, yy - tall, zn - 36, x0 + 36, yy, zn, x0 + 36, yy, zn - 36, r * 160 >> 8, g * 160 >> 8, b * 160 >> 8);
    gfx_set_zbias(0);
}
#define ne_dirty dio_dirty
static int ne_tool, ne_g = BT_GRASS, ne_r, ne_b = 1, ne_brush = 1, ne_cx, ne_cy, ne_vx, ne_vy, ne_dirty, ne_changed, ne_menu, ne_msel, ne_t, ne_rep, ne_jump, ne_msgt, ne_capx, ne_capy;
static const char *ne_msg; static int ne_st[5];   // the town's numbers (48 x 48 blocks round the capital): homes, places, parks, roads, land
static const char *ne_lot_name(int lot) { return lot == LOT_WILD ? "OPEN COUNTRY" : lot == LOT_EMPTY ? "EMPTY LOT: YOU BUILD" : bm_lot_name(lot); }
static int ne_in(int bx, int by) { return ABS(bx - ne_capx) < 24 && ABS(by - ne_capy) < 24; }
static void ne_stat(const BInfo *b, int sg) {
    ne_st[0] += sg * bm_units(b); if (bm_is_place(b->lot)) ne_st[1] += sg; if (b->lot == LOT_PARK || b->lot == LOT_SQUARE || b->lot == LOT_SKATE) ne_st[2] += sg;
    if (b->road & 3) ne_st[3] += sg; if (b->terrain != BT_SEA) ne_st[4] += sg;
}
static void ne_rebuild(void) {   // the base map from the dials (the changes stay on it) and the town's numbers
    wm_apply(); bm_gen = GEN_NEW; bm_packed = wo_packed; bm_rename_clear(); bm_rename(0, nh_name); bm_new(nh_seed);
    const Settle *c = bm_set(0); ne_capx = c ? c->x : BM_N / 2; ne_capy = c ? c->y : BM_N / 2;
    memset(ne_st, 0, sizeof ne_st);
    for (int y = -23; y <= 23; y++) for (int x = -23; x <= 23; x++) { BInfo b; bm_block(ne_capx + x, ne_capy + y, &b); ne_stat(&b, 1); }
    ne_dirty = 1; wo_painted = 0;
}
static void ne_center(void) { dio_look(ne_cx, ne_cy, 1); }
static void ne_scroll(void) { }
static void ne_open(int fresh) {
    loading("MAKING THE MAP", 30); ne_rebuild();
    if (fresh) { ne_cx = ne_capx; ne_cy = ne_capy; ne_tool = 0; ne_jump = 0; ne_brush = 1; ne_g = BT_GRASS; ne_b = 1; ne_r = 0; }
    ne_center(); ne_menu = 0; ne_msel = 0; ne_msgt = 0; ne_t = 0; ne_changed = fresh ? 0 : ne_changed; state = ST_NHED;
}
static void ne_from_settings(void) { nh_seed = wo_custom; ne_open(0); ne_changed = 1; }
static void nh_new(int slot) {
    nh_slot = slot; strcpy(nh_name, "MY TOWN");
    nh_seed = look_rand() * 2654435761u ^ ((u32)VSync(-1) * 40503u); if (!nh_seed) nh_seed = 1;
    wm_land = 0; wm_sea = 2; wm_clim = 2; wm_hills = 2; wm_capsz = 2; wm_cities = 2; wm_towns = 6; wm_vils = 12; wm_people = 3; wm_fams = 1; wm_traffic = 2; wo_packed = 0; wm_season = 0; wm_funds = 2;
    bm_ovr_clear(); ne_open(1);
}
static void ne_leave(void) { bm_ovr_clear(); wo_tab = 1; wo_more = 0; wo_painted = 0; nh_scan(); state = ST_WORLDS; }
static int ne_near(int bx, int by) { int bi = 0, bd = 1 << 30; for (int i = 0; i < bm_nset(); i++) { const Settle *s = bm_set(i); int dx = bx - s->x, dy = by - s->y, d = dx * dx + dy * dy; if (d < bd) { bd = d; bi = i; } } return bi; }
static int ne_cell(int bx, int by) {   // the tool on one block: 0 if the table of changes is full
    BInfo b0, b1; bm_block(bx, by, &b0); int in = ne_in(bx, by), ok = 1, t = b0.terrain; if (in) ne_stat(&b0, -1);
    switch (ne_tool) {
        case NT_GROUND: ok = bm_ovr_set(bx, by, BO_GROUND, ne_g); break;
        case NT_RAISE: case NT_LOWER: { int dl = CLAMP(bm_ovr_delta(bx, by) + (ne_tool == NT_RAISE ? 2 : -2), -8, 7);   // terraform: the land itself goes up or down (the ground type follows from its height)
            bm_ovr_unset(bx, by, BO_GROUND); ok = bm_ovr_set(bx, by, BO_ELEV, dl & 15); } break;
        case NT_ROAD: ok = bm_ovr_set(bx, by, BO_ROAD, ne_r ? 0 : 3); break;
        case NT_BUILD: { int lot = neLots[ne_b];
            if (b0.set == 255 && lot != LOT_WILD) { ok &= bm_ovr_set(bx, by, BO_TERR, ne_near(bx, by)); ok &= bm_ovr_set(bx, by, BO_ROAD, 3); }
            ok &= bm_ovr_set(bx, by, BO_LOT, lot); } break;
        case NT_CLAIM: if (b0.set == 255) { ok &= bm_ovr_set(bx, by, BO_TERR, ne_near(bx, by)); ok &= bm_ovr_set(bx, by, BO_LOT, LOT_EMPTY); } break;
        case NT_WILD: ok &= bm_ovr_set(bx, by, BO_TERR, 255); ok &= bm_ovr_set(bx, by, BO_ROAD, 0); ok &= bm_ovr_set(bx, by, BO_LOT, LOT_WILD); break;
        case NT_UNDO: ok = bm_ovr_set(bx, by, BO_NONE, 0); break;
    }
    bm_block(bx, by, &b1); if (in) ne_stat(&b1, 1);
    return ok;
}
static void ne_use(void) {
    int n = ne_brush, ok = 1;
    if(ne_tool==NT_RAISE||ne_tool==NT_LOWER){
        for(int pass=0;pass<2;pass++){
            if(pass)ok=bm_ovr_sculpt(ne_cx,ne_cy,n/2,ne_tool==NT_RAISE?1:-1);
            for(int y=-n/2;y<=n/2;y++)for(int x=-n/2;x<=n/2;x++){
                int bx=ne_cx+x,by=ne_cy+y;
                if(!ne_in(bx,by)||bx<0||by<0||bx>=BM_N||by>=BM_N)continue;
                BInfo b;bm_block(bx,by,&b);ne_stat(&b,pass?1:-1);
            }
        }
    }else for (int y = -(n / 2); y <= n / 2; y++) for (int x = -(n / 2); x <= n / 2; x++) { int bx = ne_cx + x, by = ne_cy + y; if (bx < 0 || by < 0 || bx >= BM_N || by >= BM_N) continue; ok &= ne_cell(bx, by); }
    if (!ok) { ne_msg = "TOO MANY CHANGES. UNDO SOME FIRST"; ne_msgt = 100; audio_voice(VOICE_NAH); }
    ne_dirty = 1; ne_changed = 1;
}
static void ne_pal(int d) {
    if (ne_tool == NT_GROUND) ne_g = (ne_g + 6 + d) % 6; else if (ne_tool == NT_BUILD) ne_b = (ne_b + NE_NL + d) % NE_NL; else if (ne_tool == NT_ROAD) ne_r ^= 1;
}
static void ne_move(int dx, int dy) {
    ne_cx = CLAMP(ne_cx + dx, 0, BM_N - 1); ne_cy = CLAMP(ne_cy + dy, 0, BM_N - 1); ne_scroll();
    if (HELD(PAD_CROSS)) ne_use();   // (X held: paint as you go)
}
static void ne_menu_do(int k) {
    if (k == 0) {
        if (!nh_card) nh_card = mcard_present();
#ifdef BORE_DC
        if (!nh_card) { ne_msg = "NO VMU IN CONTROLLER A"; ne_msgt = 120; audio_voice(VOICE_NAH); }
#else
        if (!nh_card) { ne_msg = "NO MEMORY CARD IN SLOT 1"; ne_msgt = 120; audio_voice(VOICE_NAH); }
#endif
        else if (nh_save()) { ne_msg = "NEIGHBORHOOD SAVED"; ne_msgt = 120; ne_changed = 0; audio_voice(VOICE_WIN); }
        else { ne_msg = save_error(); ne_msgt = 150; audio_voice(VOICE_NAH); }
        ne_menu = 0;
    } else if (k == 1) { ne_menu = 0; nh_play(); }
    else if (k == 2) { ne_menu = 0; wo_custom = nh_seed; wm_open_mode(2); }
    else if (k == 3) ne_menu = 0;
    else { ne_menu = 0; if (ne_changed) confirm_open("LEAVE THE EDITOR?", "CHANGES YOU HAVE NOT SAVED WILL BE LOST.", ne_leave); else ne_leave(); }
}
static void ne_update(void) {
    ne_t++; if (ne_msgt) ne_msgt--;
    if (ne_menu) {
        if (PRESSED(PAD_UP)) ne_msel = (ne_msel + 4) % 5;
        if (PRESSED(PAD_DOWN)) ne_msel = (ne_msel + 1) % 5;
        if (PRESSED(PAD_CIRCLE) || PRESSED(PAD_START)) ne_menu = 0;
        else if (PRESSED(PAD_CROSS)) ne_menu_do(ne_msel);
        return;
    }
    int dx = 0, dy = 0, any = HELD(PAD_UP) || HELD(PAD_DOWN) || HELD(PAD_LEFT) || HELD(PAD_RIGHT), st = HELD(PAD_SELECT) ? 8 : 1;
    if (any) {
        int pr = PRESSED(PAD_UP) || PRESSED(PAD_DOWN) || PRESSED(PAD_LEFT) || PRESSED(PAD_RIGHT);
        if (pr) ne_rep = 0; else ne_rep++;
        if (pr || (ne_rep > 10 && !(ne_rep & 1))) { if (HELD(PAD_UP)) dy = -st; if (HELD(PAD_DOWN)) dy = st; if (HELD(PAD_LEFT)) dx = -st; if (HELD(PAD_RIGHT)) dx = st; }
    } else ne_rep = 0;
    if (dx || dy) ne_move(dx, dy);
    if (PRESSED(PAD_L1)) { ne_tool = (ne_tool + NT_N - 1) % NT_N; audio_voice(VOICE_AGREE); }
    if (PRESSED(PAD_R1)) { ne_tool = (ne_tool + 1) % NT_N; audio_voice(VOICE_AGREE); }
    if (PRESSED(PAD_L2)) ne_pal(-1);
    if (PRESSED(PAD_R2)) ne_pal(1);
    if (PRESSED(PAD_SQUARE)) ne_brush = ne_brush == 1 ? 3 : ne_brush == 3 ? 5 : 1;
    if (PRESSED(PAD_TRIANGLE) && bm_nset()) { ne_jump = (ne_jump + 1) % bm_nset(); const Settle *s = bm_set(ne_jump); ne_cx = s->x; ne_cy = s->y; ne_center(); }
    if (PRESSED(PAD_CROSS)) ne_use();
    if (PRESSED(PAD_START) || PRESSED(PAD_CIRCLE)) { ne_menu = 1; ne_msel = 0; }
}
static void ne_draw(void) {
    static const u8 tc[6][3] = { { 44, 104, 196 }, { 236, 218, 156 }, { 100, 172, 78 }, { 52, 124, 58 }, { 214, 178, 102 }, { 146, 142, 136 } };
    dio_look(ne_cx, ne_cy, 0);
    gfx_sky(0xEBBE8C, 0xF0E6D7);
    gfx_set_reserve(NH_RES_UI);   // (the model may not take the tools' and the texts' room: they always fit, as on the neighborhood screen)
    dio_draw(ne_cx, ne_cy, ne_brush, ne_t);
    gfx_set_reserve(0);
    { int x = 8;   // the tools
      for (int i = 0; i < NT_N; i++) { int w = ui_tw(1, neTool[i]) + 8, on = i == ne_tool; ui_round(x, 8, w, 12, 3, on ? UI_BLUE : UI_PANEL, on ? UI_BLUE2 : UI_PANEL, 0); ui_text(x + 4, 10, 1, neTool[i], on ? UI_WHITE : UI_SOFT); x += w + 3; } }
    char b[64];
    gfx_rect(0, 175, 320, 52, 14, 18, 28, 0);
    ui_round(8, 177, 304, 13, 3, UI_PANEL, UI_PANEL, 0);
    if (ne_msgt) ui_text(13, 180, 1, ne_msg, UI_BADT);
    else if (ne_tool == NT_GROUND) { const u8 *c = tc[ne_g]; gfx_rect(13, 179, 9, 9, c[0], c[1], c[2], 0); sprintf(b, "<  %s  >   L2 R2", neGnd[ne_g]); ui_text(27, 180, 1, b, UI_INK); }
    else if (ne_tool == NT_BUILD) { sprintf(b, "<  %s  >   L2 R2", ne_lot_name(neLots[ne_b])); ui_text(13, 180, 1, b, UI_INK); }
    else if (ne_tool == NT_ROAD) ui_text(13, 180, 1, ne_r ? "<  TAKE UP ROAD  >   L2 R2" : "<  LAY ROAD  >   L2 R2", UI_INK);
    else ui_text(13, 180, 1, neHelp[ne_tool], UI_INK);
    { BInfo c; bm_block(ne_cx, ne_cy, &c);
      const Settle *s = c.set != 255 ? bm_set(c.set) : 0;
      sprintf(b, "%d,%d  %s  %s", ne_cx, ne_cy, neGnd[c.terrain % 6], s ? s->name : "OPEN COUNTRY"); gfx_text(8, 191, 1, b, 220, 226, 240);
      sprintf(b, "%s%s", c.lot == LOT_WILD ? "" : ne_lot_name(c.lot), (c.road & 3) ? (c.lot == LOT_WILD ? "STREET" : "  +STREET") : ""); gfx_text(312 - gfx_text_w(1, b), 191, 1, b, 255, 214, 120); }
    sprintf(b, "HOMES %d  PEOPLE %d  PLACES %d  PARKS %d", ne_st[0], ne_st[0] * 3, ne_st[1], ne_st[2]); gfx_text(8, 200, 1, b, 160, 230, 170);
    sprintf(b, "ROADS %d  LAND %d%%  EDITS %d  SEASON %s", ne_st[3], ne_st[4] * 100 / 2209, bm_ovr_n(), wm_season ? sim_season_name(wm_season - 1) : "TURNS"); gfx_text(8, 209, 1, b, 160, 230, 170);
    ui_hints(160, 212, "X USE|SQ BRUSH|L1 R1 TOOL|TRI TOWN|START MENU", 1);
    if (ne_menu) {
        ui_dim();
        int top = ui_window(70, 36, 180, 150, "NEIGHBORHOOD", IC_PIN);
        static const char *const mn[5] = { "SAVE IT", "PLAY HERE", "TOWN SETTINGS", "KEEP EDITING", "LEAVE" };
        static const s8 mi[5] = { IC_BOOK, IC_PLAY, IC_GEAR, IC_BRUSH, IC_HELP };
        for (int i = 0; i < 5; i++) ui_button(78, top + 2 + i * 22, 164, 19, mn[i], mi[i], i == ne_msel);
    }
}
// ---- NEIGHBORHOODS (and the EXPANSIONS shelf): the set worlds, the ones you made, and the packs ----
static void worlds_update(void) {
    wo_t++;
    if (wo_more && pk_i < WO_NMORE) { if (packFile[pk_i]) pk_have[pk_i] = ovl_installed(packFile[pk_i]) ? 1 : 2; pk_i++; }   // (one card's file a frame: the disc is asked a little at a time)
    if (wo_more) {                                   // MISSIONS AND EXPANSIONS
        // (two rows of tall cards, a column to a pair: item i sits in column i/2, row i%2)
        if (PRESSED(PAD_UP) || PRESSED(PAD_DOWN)) { int n = wo_msel ^ 1; if (n < WO_NMORE) wo_msel = n; }
        if (PRESSED(PAD_RIGHT)) { int n = wo_msel + 2; wo_msel = n < WO_NMORE ? n : (wo_msel & 1); }
        if (PRESSED(PAD_LEFT)) { int n = wo_msel - 2; wo_msel = n >= 0 ? n : ((WO_NMORE - 1) & ~1) | (wo_msel & 1); if (wo_msel >= WO_NMORE) wo_msel = WO_NMORE - 1; }
        if (PRESSED(PAD_CIRCLE)) { wo_more = 0; state = ST_MODE; return; }
        if (PRESSED(PAD_CROSS)) {
            if (wo_msel == 0) { wo_more = 0; wm_open_mode(1); }
            else if (wo_msel == 1) { sc_t = 0; sp_join = 0; state = ST_SPICK; }
            else if (wo_msel == 6 && pk_have[6] != 2) { if ((ovl = ovl_load("GOTCHI.OVL"))) { ovl->open(3); gotchi_shelf = 1; state = ST_GOTCHI; } else audio_voice(VOICE_NAH); }
            else if (wo_msel == 9) { sim_seasons_on ^= 1; audio_voice(VOICE_AGREE); }   // (the SEASONS pack: on, the year turns; off, summer all year)
            else if ((ovl = ovl_load("PKINFO.OVL"))) { ovl->open(wo_msel); pk_shelf = 1; state = ST_SPACE; } else audio_voice(VOICE_NAH);   // (the pack's PAGE: what it holds, its goals, or COMING SOON and what it will add)
        }
        return;
    }
    if (PRESSED(PAD_CIRCLE)) { state = ST_MODE; return; }
    if (PRESSED(PAD_L1) || PRESSED(PAD_R1)) { wo_tab ^= 1; nh_ask = 0; nh_msg = 0; wo_painted = 0; if (wo_tab) nh_scan(); else bm_ovr_clear(); audio_voice(VOICE_AGREE); }
    if (wo_tab) {                                    // YOUR OWN: three places on the card
        if (PRESSED(PAD_UP)) { nh_sel = (nh_sel + 2) % 3; nh_ask = 0; }
        if (PRESSED(PAD_DOWN)) { nh_sel = (nh_sel + 1) % 3; nh_ask = 0; }
        if (PRESSED(PAD_TRIANGLE) && nh_have[nh_sel]) {   // delete: TRIANGLE, then TRIANGLE again
            if (nh_ask != 2) { nh_ask = 2; audio_voice(VOICE_NAH); return; }
            nh_ask = 0; loading("DELETING", 50); if (save_delete(3 + nh_sel)) { nh_have[nh_sel] = 0; nh_msg = "DELETED"; } else nh_msg = save_error();
            return;
        }
        if (PRESSED(PAD_CROSS) || PRESSED(PAD_SQUARE)) {
            nh_ask = 0; nh_msg = 0;
            if (!nh_have[nh_sel]) { if (PRESSED(PAD_CROSS)) nh_new(nh_sel); return; }
            loading("OPENING THE NEIGHBORHOOD", 40);
            if (!save_read(3 + nh_sel, nh_load_body)) { nh_msg = save_error(); audio_voice(VOICE_NAH); return; }
            nh_slot = nh_sel;
            if (PRESSED(PAD_SQUARE)) ne_open(1); else nh_play();
        }
        return;
    }
    if (PRESSED(PAD_UP)) wo_sel = (wo_sel + 3) % 4;
    if (PRESSED(PAD_DOWN)) wo_sel = (wo_sel + 1) % 4;
    if (PRESSED(PAD_TRIANGLE)) { wo_packed ^= 1; wo_painted = 0; audio_voice(VOICE_FINISHED); }   // TOWNS: ROOMY or PACKED
    if (PRESSED(PAD_SELECT)) { name_open(wo_name, 17, "NAME YOUR CAPITAL CITY", worlds_named); return; }
    bm_gen = GEN_NEW; bm_packed = wo_packed;
    bm_dials_default(); isl_dials_default(); pop_people = 3; pop_famsize = 1; traffic_level = 2; traffic_load(0);   // (a set world with its own dials)
    bm_ovr_clear();
    u32 sd = wo_seed_of(wo_sel); if (sd) paint_world(sd);
    if (PRESSED(PAD_CROSS)) {
        bm_dials_default(); isl_dials_default(); pop_people = 3; pop_famsize = 1; traffic_level = 2; traffic_load(0);
        sim_season_lock = 0; go_funds = 2; life_story = 0; worlds_go(wo_seed_of(wo_sel), 0);
    }
}
static void worlds_draw(void) {
    if (wo_more) { gfx_set_clear(18, 34, 66); gfx_camera_update(); ui_round(0, 0, 320, 240, 0, UI_RGB(30, 56, 104), UI_RGB(70, 116, 176), 0); }   // (the shelf draws a lot of little things: the town behind it ate the packet buffer, and its last lines and hints were lost)
    else { title_draw(); ui_dim(); }
    char b[48];
    int top = ui_window(6, 6, 308, 228, wo_more ? "EXPANSIONS" : "NEIGHBORHOODS", wo_more ? IC_STAR : IC_PIN);
    if (wo_more) {
        static const s8 mic[WO_NMORE] = { IC_SUN, IC_BOOK, IC_STAR, IC_PEOPLE, IC_HAMMER, IC_BX, IC_SMILE, IC_HEART, IC_TREE, IC_SUN, IC_TREE, IC_NOTE, IC_EYE, IC_SPROUT, IC_BOLT, IC_CAR, IC_CAMERA, IC_DROP, IC_STAR, IC_PARTY, IC_HAMMER, IC_BOLT, IC_HEART, IC_NOTE, IC_PIN };
        int c0 = CLAMP(wo_msel / 2 - 2, 0, (WO_NMORE + 1) / 2 - 5);   // (five columns show, and slide along)
        for (int i = 0; i < WO_NMORE; i++) {
            int col = i / 2 - c0; if (col < 0 || col > 4) continue;
            int x = 14 + col * 59, y = top + 1 + (i & 1) * 76, on = i == wo_msel;
            ui_round(x, y, 56, 72, 5, on ? UI_RGB(255, 236, 150) : EX_PLAYABLE(i) ? UI_WHITE : UI_PANEL, on ? UI_RGB(255, 204, 70) : UI_RGB(214, 222, 236), 0);
            ui_round(x + 7, y + 3, 42, 42, 21, EX_PLAYABLE(i) ? UI_RGB(255, 204, 70) : UI_LINE, EX_PLAYABLE(i) ? UI_RGB(255, 204, 70) : UI_LINE, 0);
            ui_icon_disc(x + 28, y + 24, 36, mic[i], EX_PLAYABLE(i) ? UI_BLUE2 : UI_SOFT, UI_WHITE);
            { char t[24]; strncpy(t, moreCard[i], 23); t[23] = 0; char *ln[3]; int nl = 0; ln[nl++] = t; for (char *q = t; *q && nl < 3; q++) if (*q == '|') { *q = 0; ln[nl++] = q + 1; }
              int ty = y + 48; if (nl == 1) ty += 5; for (int k = 0; k < nl; k++) ui_textc(x + 28, ty + k * 10, 1, ln[k], UI_INK); }
            { int st = i == 9 ? (sim_seasons_on ? 1 : 3) : !EX_PLAYABLE(i) ? 4 : pk_have[i];   // (a round mark on the icon's corner: a tick is in, a padlock is not on this disc)
              if (st == 1) ui_icon_disc(x + 46, y + 9, 14, IC_TICK, UI_RGB(60, 170, 80), UI_WHITE);
              else if (st == 2) ui_icon_disc(x + 46, y + 9, 14, IC_LOCK, UI_BADT, UI_WHITE);
              else if (st == 3) ui_icon_disc(x + 46, y + 9, 14, IC_LOCK, UI_SOFT, UI_WHITE);
              else if (st == 4) ui_icon_disc(x + 46, y + 9, 14, IC_LOCK, UI_SOFT, UI_WHITE); }
        }
        if (c0 > 0) ui_text(6, top + 76, 1, "<", UI_INK);
        if (c0 + 5 < (WO_NMORE + 1) / 2) ui_text(308 - 6, top + 76, 1, ">", UI_INK);
        { int st = wo_msel == 9 ? (sim_seasons_on ? 1 : 3) : !EX_PLAYABLE(wo_msel) ? 4 : pk_have[wo_msel];
          ui_round(10, top + 152, 300, 42, 5, UI_PANEL, UI_LINE, 0);
          ui_textc(160, top + 156, 1, moreNm[wo_msel], UI_BLUE2);
          { char bb[128]; snprintf(bb, sizeof bb, "%s%s", st == 4 ? "COMING SOON! " : "", st == 2 ? "NOT ON THIS DISC. PATCH IT ON WITH ITS BORE2 PACK .PPF" : moreBlurb[wo_msel]);
            ui_wrapc(16, top + 166, 288, 3, bb, EX_PLAYABLE(wo_msel) && st != 2 ? UI_INK : UI_SOFT); } }
        ui_hints(160, 218, wo_msel == 0 ? "X OPEN THE CREATOR|ARROWS MOVE|O BACK" : wo_msel == 1 ? "X PICK A STORY|ARROWS MOVE|O BACK" : wo_msel == 6 && pk_have[6] != 2 ? "X THE GUIDE|ARROWS MOVE|O BACK" : wo_msel == 9 ? "X ON OR OFF|ARROWS MOVE|O BACK" : "X ABOUT IT|ARROWS MOVE|O BACK", 1);
        return;
    }
    // the tabs
    { static const char *const tn[2] = { "SET WORLDS", "YOUR OWN" }; int x = 12;
      for (int i = 0; i < 2; i++) { int w = ui_tw(1, tn[i]) + 14, on = i == wo_tab; ui_round(x, top + 1, w, 14, 4, on ? UI_BLUE : UI_PANEL, on ? UI_BLUE2 : UI_PANEL, 0); ui_text(x + 7, top + 4, 1, tn[i], on ? UI_WHITE : UI_SOFT); x += w + 4; }
      ui_text(x + 4, top + 4, 1, "L1 R1", UI_SOFT); }
    const int MX = 152, MY = top + 20, MS = 140;
    ui_round(MX - 2, MY - 2, MS + 4, MS + 4, 4, UI_LINE, UI_LINE, 0);
    if (wo_tab) {
        for (int i = 0; i < 3; i++) {
            char t[28]; if (nh_have[i]) sprintf(t, "%d. %s", i + 1, nh_names[i][0] ? nh_names[i] : "MY TOWN"); else sprintf(t, "%d. EMPTY", i + 1);
            ui_button(12, top + 20 + i * 24, 124, 20, t, nh_have[i] ? IC_PIN : IC_STAR, i == nh_sel);
        }
        ui_round(MX, MY, MS, MS, 4, UI_RGB(70, 120, 180), UI_RGB(40, 80, 140), 0);
        ui_icon_disc(MX + MS / 2, MY + 44, 44, nh_have[nh_sel] ? IC_PIN : IC_BRUSH, UI_WHITE, UI_BLUE2);
        ui_textc(MX + MS / 2, MY + 76, 1, nh_have[nh_sel] ? (nh_names[nh_sel][0] ? nh_names[nh_sel] : "MY TOWN") : "A BLANK PLACE", UI_WHITE);
        ui_wrap(MX + 8, MY + 90, MS - 16, 4, nh_have[nh_sel] ? "X: LIVE HERE. SQUARE: OPEN THE EDITOR" : "X: MAKE A NEIGHBORHOOD. PAINT, TERRAFORM, ROAD, BUILD", UI_WHITE);
#ifdef BORE_DC
        const char *m = nh_ask == 2 ? "DELETE THIS NEIGHBORHOOD? TRIANGLE AGAIN" : nh_msg ? nh_msg : !nh_card ? "NO VMU: YOU CAN MAKE ONE, BUT NOT KEEP IT" : "";
#else
        const char *m = nh_ask == 2 ? "DELETE THIS NEIGHBORHOOD? TRIANGLE AGAIN" : nh_msg ? nh_msg : !nh_card ? "NO MEMORY CARD: YOU CAN MAKE ONE, BUT NOT KEEP IT" : "";
#endif
        ui_text(12, top + 96, 1, m, nh_ask || nh_msg || !nh_card ? UI_BADT : UI_SOFT);
        ui_text(12, top + 112, 1, "MADE IN THE EDITOR:", UI_SOFT);
        ui_wrap(12, top + 124, 126, 5, "ROADS, BUILDINGS, TERRAIN, TOWN LAND, SEASON, CASH", UI_INK);
        ui_hints(160, 214, nh_have[nh_sel] ? "X PLAY|SQ EDIT|TRI DELETE|L1 R1 TAB|O BACK" : "X MAKE ONE|L1 R1 TAB|O BACK", 1);
        return;
    }
    static const s8 ic[4] = { IC_DICE, IC_PIN, IC_PIN, IC_PIN };
    for (int i = 0; i < 4; i++) {
        const char *nm = i == WO_RANDOM ? "RANDOM WORLD" : wo_cap[i - WO_PRE1];
        ui_button(12, top + 20 + i * 24, 124, 20, nm, ic[i], i == wo_sel);
    }
    u32 sd = wo_seed_of(wo_sel);
    if (sd && wo_painted == sd) {
        gfx_sprite_c(MX, MY, MS, MS, getTPage(2, 0, 0, 256), 0, 0, 128, 128, 128, 128, 128);
        for (int i = 0; i < bm_nset(); i++) { const Settle *st = bm_set(i); int x = MX + st->x * MS / BM_N, y = MY + st->y * MS / BM_N, d = st->kind == ST_CITY ? 6 : st->kind == ST_TOWN ? 4 : 3;
            ui_disc(x, y, d + 2, UI_RGB(40, 46, 60)); ui_disc(x, y, d, i == bm_capital() ? UI_RGB(255, 204, 48) : UI_WHITE); }
    } else {
        ui_round(MX, MY, MS, MS, 4, UI_RGB(70, 120, 180), UI_RGB(40, 80, 140), 0);
        ui_icon_disc(MX + MS / 2, MY + MS / 2 - 8, 40, IC_DICE, UI_WHITE, UI_BLUE2);
        ui_textc(MX + MS / 2, MY + MS / 2 + 20, 1, "A NEW MAP EVERY TIME", UI_WHITE);
    }
    ui_wrap(12, top + 124, 132, 3, wo_sel == WO_RANDOM ? "FRESH DICE: TOWNS, ROADS" : "A SET WORLD: THE SAME MAP EVERY TIME", UI_SOFT);
    if (sd) { const Settle *c = wo_painted == sd ? bm_set(bm_capital()) : 0; sprintf(b, "%d TOWNS, CAPITAL %s", bm_nset(), c ? c->name : "?"); ui_wrap(12, top + 150, 134, 2, b, UI_INK); }
    else if (wo_name[0]) { snprintf(b, sizeof b, "CAPITAL: %s", wo_name); ui_wrap(12, top + 150, 134, 2, b, UI_INK); }
    ui_badge(306 - ui_tw(1, wo_packed ? "TOWNS: PACKED" : "TOWNS: ROOMY") - 10, 8, wo_packed ? "TOWNS: PACKED" : "TOWNS: ROOMY", UI_WHITE, UI_BLUE2);
    ui_hints(160, 214, "X PLAY|TRI TOWNS|SEL NAME|L1 R1 TAB|O BACK", 1);
}

static const char *const menuNm[] = { "CREATE A BORE", "CONTINUE", "WORLDS", "JUKEBOX", "OPTIONS", "HOW TO PLAY" };
#define NMENU 6
static int title_pick_empty(void) {
    slots_open(SLOT_WORLDS, ST_MENU);
    new_life_slot = -1;
    if (slot_card) {
        for (int i = 0; i < SAVE_SLOTS; i++) if (!slot_have[i]) { new_life_slot = i; return 1; }
        save_msg = "CHOOSE AN EXISTING WORLD OR FREE A SLOT";
        return 0;
    }
    return 1;
}
static void menu_update(void) {
    title_t++;
    int step = PRESSED(PAD_UP) ? -1 : PRESSED(PAD_DOWN) ? 1 : 0;
    if (step) { do menu_sel = (menu_sel + NMENU + step) % NMENU; while (menu_sel == 1 && !title_saved); }
    if (PRESSED(PAD_CIRCLE)) state = ST_TITLE;
    if (PRESSED(PAD_CROSS) || PRESSED(PAD_START)) {
        switch (menu_sel) {
            case 0:
#if defined(AUTO_PKLIFE) || defined(AUTO_CITY) || defined(AUTO_PARTY) || defined(AUTO_PLACES) || defined(AUTO_TOUR) || defined(AUTO_SCENE) || defined(AUTO_PHONE) || defined(AUTO_ISLE) || defined(AUTO_HOME) || defined(AUTO_GROW) || defined(AUTO_SAVE) || defined(AUTO_TOWER) || defined(AUTO_FLOAT) || defined(AUTO_STREAM)
                worlds_go(0, 0); break;   // (test builds: straight into a life, as before)
#endif
                if (title_pick_empty()) {
                    if (!world_backup()) { state = ST_MENU; audio_voice(VOICE_NAH); break; }
                    world_gen_studio(); create_open(ST_MENU);
                }
                break;
            case 1: slots_open(SLOT_LOAD, ST_MENU); break;
            case 2: slots_open(SLOT_WORLDS, ST_MENU); break;
            case 3: prev_state = ST_MENU; state = ST_JUKEBOX; break;
            case 4: opts_open(ST_MENU); break;
            case 5: prev_state = ST_MENU; help_page = 0; state = ST_HELP; break;
        }
    }
}
static void menu_draw(void) {
    title_draw();
    static const s8 ic[NMENU] = { IC_STAR, IC_BOOK, IC_PIN, IC_NOTE, IC_GEAR, IC_HELP };
    ui_card(148, 40, 160, 30 + 21 * (NMENU - !title_saved));
    for (int i = 0, y = 46; i < NMENU; i++) if (i != 1 || title_saved) {
        ui_button(154, y, 148, 19, menuNm[i], ic[i], i == menu_sel); y += 21;
    }
}

// ---- the loading screen: a bar and what is being made, shown before any long job (start-up, a new life, travel) ----
static void loading_draw(const char *what, int pct) {   // The Sims 4's way: a big gold arrow, the name, a white card with the bar, and a tip
    static const char *const tips[] = { "BILLS ARRIVE AT MIDNIGHT. KEEP $800 HANDY!", "NEED A TAXI? OPEN MAP ON YOUR PHONE.",
        "HOLD L2 TO ZOOM OUT. THE CITY GOES ON AND ON.", "TRY A STEADY 30 IN OPTIONS: IT FEELS SMOOTHER.", "MOSS DOES NOT WANT A PLUMBOB. DO NOT ASK.",
        "CHAT WITH SOMEONE 5 TIMES AND YOU ARE FRIENDS.", "BUILD MODE HAS 103 WALLPAPERS. GO WILD.", "A SHOWER A DAY KEEPS THE NEIGHBOURS FRIENDLY.",
        "TIRED? A NAP ON THE SOFA HELPS A LITTLE.", "THE ISLAND HIDES 8 SECRETS. HAVE YOU FOUND THEM?", "SKATE TIP: HOLD TRIANGLE TO GRIND A LEDGE.",
        "FRIENDS COME TO PARTIES. SO DO THEIR FRIENDS.", "THE RADIO HAS FOUR STATIONS. FIND YOUR FAVOURITE.", "CREATE A WORLD: TRY ISLANDS WITH LOTS OF VILLAGES." };
    pct = CLAMP(pct, 0, 100);
    gfx_set_clear(60, 120, 190);
    gfx_grad(0, 0, SCREEN_W, SCREEN_H, UI_RGB(130, 196, 244), UI_RGB(130, 196, 244), UI_RGB(34, 96, 170), UI_RGB(34, 96, 170), 0);
    ui_icon_s(144, 22, IC_ARROW, 36, UI_RGB(120, 84, 10));   // (a darker copy under it, for depth)
    ui_icon_s(142, 20, IC_ARROW, 36, UI_RGB(255, 204, 48));
    { int w = gfx_text_w(3, "BORE 2"); gfx_text_raw(162 - w / 2, 66, 3, "BORE 2", 40, 60, 110); gfx_text_raw(160 - w / 2, 64, 3, "BORE 2", 255, 255, 255); }
    ui_card(60, 124, 200, 40);
    ui_text_box(70, 128, 150, 14, TX_LEFT | TX_MID, 1, what, UI_INK);
    { char b[8]; sprintf(b, "%d%%", pct); ui_text_box(200, 128, 50, 14, TX_RIGHT | TX_MID, 1, b, UI_SOFT); }
    ui_bar(70, 146, 180, 9, pct, UI_BLUE);
    { static int tip = -1, tip_t; int now = VSync(-1); if (tip < 0 || now - tip_t > 300) { tip = (tip + 1 + (now & 3)) % (int)(sizeof tips / sizeof *tips); tip_t = now; }
      const char *t = tips[tip]; int tp = ui_tw(1, "TIP") + 7, w = ui_tw(1, t) + tp + 20;   // (the pill is measured: TIP, a gap of 7, the text)
      if (w > 290) {   // (too long for the safe area on one line: two, split at the space nearest the middle)
          char l1[48], l2[48]; int n = (int)strlen(t), cut = n / 2; while (cut > 0 && t[cut] != ' ') cut--; if (cut <= 0) cut = n / 2;
          memcpy(l1, t, cut); l1[cut] = 0; strcpy(l2, t + cut + (t[cut] == ' '));
          w = MAX(ui_tw(1, l1), ui_tw(1, l2)) + tp + 20; int x = 160 - w / 2;
          ui_round(x, 176, w, 31, 6, UI_RGB(24, 70, 130), UI_RGB(24, 70, 130), 0);
          ui_text_box(x + 8, 176, tp, 31, TX_LEFT | TX_MID, 1, "TIP", UI_RGB(255, 210, 90));
          ui_text_box(x + 8 + tp, 176, w - tp - 16, 16, TX_LEFT | TX_BOTTOM, 1, l1, UI_WHITE); ui_text_box(x + 8 + tp, 191, w - tp - 16, 16, TX_LEFT | TX_TOP, 1, l2, UI_WHITE);
      } else {
          int x = 160 - w / 2; ui_round(x, 178, w, 19, 6, UI_RGB(24, 70, 130), UI_RGB(24, 70, 130), 0);
          ui_text_box(x + 8, 178, tp, 19, TX_LEFT | TX_MID, 1, "TIP", UI_RGB(255, 210, 90)); ui_text_box(x + 8 + tp, 178, w - tp - 16, 19, TX_LEFT | TX_MID, 1, t, UI_WHITE); } }
}
void loading(const char *what, int pct) { loading_draw(what, pct); gfx_flip(); DrawSync(0); }

#ifdef NATIVE_PEOPLE_SMOKE
#include "../test/native_people_fixture.h"
#endif

// ---- start-up: the loading screen, plus a small trace of the stages (the last one printed is where a hang would be) ----
extern char _end[];
#define BOOT_KEEP 32
#define BOOT_SHOW 6
#define BOOT_STEPS 10
_Static_assert(BOOT_KEEP * 20 <= sizeof dio_c, "boot log room");
static char (*const boot_log)[20] = (char (*)[20])dio_c; static int boot_n;   // (the lines in the neighbourhood model's room: it is not made until after the boot)
static void boot_frame(void) {
#ifdef BOOT_TRACE
    char b[32];
    int free_k = (int)((0x801FFFF0u - 0x7000u - (u32)_end) / 1024);   // (24 KB under the stack top for the stack, which reaches 15 KB in the tests (stack_paint), and the SDK's 4 KB heap past _end)
    sprintf(b, "RAM FREE %dK", free_k);
    gfx_text(8, 228, 1, b, free_k < 32 ? 255 : 140, free_k < 32 ? 60 : 140, free_k < 32 ? 60 : 150);
    int first = boot_n > BOOT_SHOW ? boot_n - BOOT_SHOW : 0;
    for (int k = first; k < boot_n; k++) gfx_text(8, 176 + (k - first) * 8, 1, boot_log[k % BOOT_KEEP], 110, 200, 110);
#endif
    gfx_flip();
    DrawSync(0);   // let the GPU finish the frame before the next texture upload
}
void boot(const char *stage) {
    char *dst = boot_log[boot_n % BOOT_KEEP]; int i = 0; while (stage[i] && i < 19) { dst[i] = stage[i]; i++; } dst[i] = 0; boot_n++;
    // drawn twice: the screen shows the frame BEFORE the one just flipped, so the first flip alone would leave the stage on screen one step late
    loading_draw(stage, boot_n * 100 / BOOT_STEPS); boot_frame();
    loading_draw(stage, boot_n * 100 / BOOT_STEPS); boot_frame();
}

__attribute__((noinline)) static void stack_paint(void) {   // the free RAM under the stack, marked: how deep the stack ever reaches can be read off later
#ifndef BORE_DC   // (the Dreamcast keeps its heap there: nothing is painted)
    volatile u32 here; u32 *p = (u32 *)(((u32)_end + 15) & ~15u), *q = (u32 *)(((u32)&here - 512) & ~15u);
    while (p < q) *p++ = 0x5AC0FFEEu;
#endif
}
int main(void) {
    stack_paint();
    mem8_init();                                     // (8 MB of RAM? one disc for both)
    gfx_init();
    atlas_init();
    font_init();
    ui_init();          boot("GFX ATLAS FONT OK");   // (the boot text needs the font, so the first line comes after it)
    // each stage is announced BEFORE it runs ("> NAME"), so the last line on screen names the stage that is running when the game stops
    boot("> LOOK");        look_init();
    boot("> VOXEL");       voxel_init();
    boot("> ITEMS");       items_init();
    boot("> WORLD TEX");   world_init(); ghost_init();
    boot("> AUDIO+DISC");  audio_init();
    pad_init(); pad_poll_on(1);                      // (the pad is read directly in read_pad: see pad.c; and polled in the waits between frames)
    boot("> CROWD");       crowd_init();             // the voice clips are in the sound chip now: their RAM holds the crowd's models
    opts_apply();                                    // (the options' starting choices: HIGH)
    look_default(&edit);
    look_default(&title_bore); look_random(&title_bore);
    boot("> HOME LOT");    world_gen();
    strcpy(edit.first, "DIXIE"); strcpy(edit.last, "DIPPINN");
    boot("> TITLE SONG");  audio_jukebox_play(0);   // THE DIPPER MAN, the title song (as on the GBA)
    boot("> TITLE");
    t_vb = VSync(-1);
    while (1) {
        t_frame0 = hb_now();
        read_pad();
        int now = VSync(-1), steps = now - t_vb; t_vb = now;
        { static int was_life; if (was_life) { int k = MIN(5, MAX(0, steps)); dbg_per_hist[k]++;
#ifdef AB_BURN
              { extern u8 dbg_vbt[2400]; if (dbg_life_n < 2400) dbg_vbt[dbg_life_n] = (u8)k; }   // (test builds: every life frame's real vblanks)
#endif   // (test readouts: how many vblanks each life frame really took,
              extern int gfx_last_cpu; int e = gfx_last_cpu; if (e > dbg_edge[k]) dbg_edge[k] = e; if (!dbg_edge[6 + k] || e < dbg_edge[6 + k]) dbg_edge[6 + k] = e;   //  and the latest / earliest flip each count saw;
              int vr = (e * 10 + 2624) / 2625, vn = (dbg_need_last * 10 + 4 * 10 + 2624) / 2625; if (vr < gfx_min_vsyncs) vr = gfx_min_vsyncs; if (vn < gfx_min_vsyncs) vn = gfx_min_vsyncs;
              dbg_vbs[0] += vn; dbg_vbs[1] += vr; if (vr > vn) dbg_vbs[2]++; if (vr < vn) dbg_vbs[3]++;   //  and the vblanks it would take from its need and from its flip: a like-for-like fps with AB_LOCK4;
              { extern int gfx_last_wait; dbg_gw[0] += gfx_last_wait; if (gfx_last_wait > 2) dbg_gw[1]++; if (gfx_last_wait > dbg_gw[2]) dbg_gw[2] = gfx_last_wait; } }   //  how long the flip waited for the GPU)
          was_life = state == ST_LIFE; }
        nav_update(now);
        cam_dt = CLAMP(steps, 1, 6); title_ph += cam_dt;
#ifdef AB_LOCK4
        const int steps_raw = CLAMP(steps, 1, 3);   // (test builds: every frame runs 3 steps, so two builds see the same city)
#else
        const int steps_raw = CLAMP(steps, 1, 5);
#endif
        // (the life's logic keeps up with a frame of 4 or 5 vblanks: it ran only 3 of them, so the walkers lost a vblank of walking in every long frame, the game ran 3.7% slow and hitched)
        steps = CLAMP(steps, 1, 3);   // LAGFIX_APPLIED: fewer catch-up steps
        frame++;
        fps_frames++; if (now - fps_vb >= 60) { fps_val = fps_frames * 60 / (now - fps_vb); fps_frames = 0; fps_vb = now; }
        audio_update();
        area_music_tick();   // (the pad was read again here, microseconds after read_pad: a second serial exchange a frame for nothing; the waits between frames still poll it for taps)
#ifdef AUTO_TOUR
        tour_tick();
#endif
#ifdef AUTO_GROW
        grow_tick();
#endif
#ifdef AUTO_HOME
        home_tick();
#endif
#if defined(BORE_DC) && defined(DC_OPTS_TEST)
        if (frame == DC_OPTS_TEST && state == ST_LIFE) { opt_back = ST_LIFE; opt_tab = NOTAB; opt_sel = 0; state = ST_OPTS; }   // (a test build: the Dreamcast's options tab opens by itself)
#endif
#if defined(BORE_DC) && defined(DC_BUILD_UX_SMOKE)
        // A test-only, reproducible jump to the real Build Mode UI. Let the
        // emulated controller, not injected game actions, manipulate storeys,
        // roof view and tools. It is excluded from every retail ROM build.
        if (frame == 200 && state == ST_LIFE) {
            build_x = sim_tile_x(&sims[player]); build_y = sim_tile_y(&sims[player]);
            build_tool = BT_BUY; build_lvl = 0; build_peek = 0;
            room_on = 0; room_undo.on = 0; build_carry = 0; build_msg_t = 0;
            state = ST_BUILD;
        }
#endif
#ifdef NATIVE_TAXI_SMOKE
        native_taxi_prepare();
#endif
#ifdef NATIVE_PEOPLE_SMOKE
        native_people_prepare(); native_people_rows = 0;
#endif
#ifdef AUTO_ISLE
        isle_tick();
#endif
#ifdef AUTO_SCENE
        scene_tick();
#endif
#ifdef AUTO_TEXT
        text_tick();
#endif
#ifdef AUTO_UI
        ui_test_tick(steps);
#endif
#ifdef AUTO_SCREENS
        scr_tick();
#endif
#ifdef AUTO_PHONE
        phone_tick();
#endif
#ifdef AUTO_SAVE
        save_tick();
#endif
#ifdef AUTO_PROP
        prop_tick();
#endif
#ifdef AUTO_LE
        le_tick();
#endif
#ifdef AUTO_STREAM
        stream_tick();
#endif
#ifdef AUTO_STORY
        story_test_tick();
#endif
#ifdef AUTO_RT
        rt_test_tick();
#endif
#ifdef AUTO_HILL
        { static int h_; h_++; if (h_ > 700) { cam_dist = 3600; cam_pitch = 300; } if (h_ == 700 && world_zone == ZONE_CITY && world_wbx >= 0) {   // (test builds: stand on the highest land near the capital)
            int bb = -1, ax = 0, ay = 0;
            for (int i = 0; i < bm_nset(); i++) { const Settle *c0 = bm_set(i); int h = bm_hill(c0->x, c0->y); if (h > bb && c0->kind != ST_SPACEPORT) { bb = h; ax = c0->x; ay = c0->y; } }
            world_open_at(ax, ay); Sim *s = &sims[player]; s->lvl = 0; s->x = ((ax - world_wbx) * BM_BLK + 9) * TILE + TILE / 2 + AUTO_HILL * 700; s->z = -(((ay - world_wby) * BM_BLK + 9) * TILE + TILE / 2); } }
#endif
#ifdef AUTO_NHOOD_BX
        { static int t_; if (state == ST_LIFE) t_++;   // (test builds, with AUTO_CITY: the moving-in screen's model on block AUTO_NHOOD_BX, AUTO_NHOOD_BY, its camera AUTO_NHOOD_PITCH / DIST / YAW (the docs/town7_* pictures))
          if (t_ == 200) { nhood_open(0); nh_bx[0] = AUTO_NHOOD_BX; nh_by[0] = AUTO_NHOOD_BY; nh_n = 1; nh_sel = 0; BInfo b_; bm_block(nh_bx[0], nh_by[0], &b_); nh_lot[0] = b_.lot; nh_price[0] = home_price(nh_bx[0], nh_by[0]); }
          if (t_ >= 200 && state == ST_NHOOD) { dio_pitch = AUTO_NHOOD_PITCH; dio_dist = AUTO_NHOOD_DIST; dio_yaw = AUTO_NHOOD_YAW; } }
#endif
#ifdef AUTO_NHED
        { static int t_; t_++; if (t_ == 50) { if (AUTO_NHED == 1) nh_new(0); else if (AUTO_NHED == 2) wm_open_mode(0); else if (AUTO_NHED == 3) wm_open_mode(1); else if (AUTO_NHED == 4) worlds_open(1); else if (AUTO_NHED == 5) { worlds_open(0); wo_tab = 1; nh_scan(); } else if (AUTO_NHED == 7) { wm_hills = 4; wm_land = 0; wm_apply(); bm_ovr_clear(); life_story = 0; worlds_go(0, 0); } else if (AUTO_NHED == 6) { nh_new(0); wo_custom = nh_seed; wm_open_mode(2); } } }   // (test builds: straight into the editor, or one of the new screens)
#endif
        ui_light = 0; gfx_keep = 0; ui_still = 0;
        if (state != bg_state) { bg_state = state; bg_n = 0; }
        const int st0_ = state;
        {   // each screen its own colour across the top
            static const u8 acc[] = { [ST_TITLE] = 0, [ST_MENU] = 0, [ST_CREATE] = 5, [ST_LIFE] = 0, [ST_PAUSE] = 7, [ST_BUILD] = 3, [ST_JUKEBOX] = 4, [ST_HELP] = 1,
                [ST_TRAVEL] = 1, [ST_STORY] = 6, [ST_WANTS] = 6, [ST_PIE] = 0, [ST_PANEL] = 2, [ST_MAP] = 1, [ST_DIR] = 2, [ST_OPTS] = 7, [ST_JOBS] = 3,
                [ST_OVER] = 7, [ST_HOMES] = 3, [ST_CRAFT] = 3, [ST_PHONE] = 0, [ST_SLOTS] = 7, [ST_NHOOD] = 1, [ST_WORLDS] = 1, [ST_NAME] = 5, [ST_SPICK] = 6,
                [ST_SCARD] = 6, [ST_WMAKE] = 2, [ST_MODE] = 1, [ST_NHED] = 2, [ST_CUT] = 6, [ST_SWITCH] = 0 };
            ui_accent = state < (int)sizeof acc ? acc[state] : 0;
        }
#ifdef AUTO_SCREENS
        if (scr_load) { loading_draw("MAKING THE CITY", 60); gfx_flip(); continue; }
#endif
#ifdef AUTO_GLYPHS
        if (font_ready()) { glyph_chart(); gfx_flip(); continue; }
#endif
#ifdef AUTO_FILMS
        { static int af, aw; if (state != ST_CUT && af < 20 && ++aw == 45) { aw = 0; if ((ovl = ovl_load("CUT.OVL"))) { ovl->open((af < 10 ? 1000 : 2000) + af % 10 + 1); af++; state = ST_CUT; } } }   // (test builds: the ten openings, then the ten endings, one after the other)
#endif
        switch (state) {
            case ST_TITLE:
#ifdef AUTO_CUT
                { static int ar; if (++ar == 60 && (ovl = ovl_load("CUT.OVL"))) { ovl->open(AUTO_CUT > 1 ? AUTO_CUT : 0); state = ST_CUT; break; } }   // (test builds: straight into the Missy film, AUTO_CUT steps in)
#endif
                title_update(); title_draw(); break;
            case ST_MENU: menu_update(); menu_draw(); break;
            case ST_CREATE: create_update(steps); if (state == ST_CREATE) create_draw(); else if (state == ST_NAME) name_draw(); else if (state == ST_LIFE) life_draw(); break;
            case ST_LIFE:
#ifdef AUTO_PARTY
                { static int ap; if (++ap == 120) { cash += 100; throw_party(); } if (ap == 200) { extern int prof_on; prof_on = 1; }
                  if (ap > 200) { extern int ap_frames, ap_vs, ap_cpu; ap_frames++; ap_vs += steps; ap_cpu += t_cpu; } }   // (test builds: a party a couple of seconds in)
#endif
#ifdef AB_FREEZE
                { static int ab_lf; if (++ab_lf > AB_FREEZE) {
#ifdef AB_PAN
                    ab_pan_x = ((VSync(-1) / 160) & 7) * (TILE / 4) * AB_PAN;   // (AB_PAN = how many quarter tiles each step)
#endif
#ifdef VEH_SHOT
                    {   // (test builds: a lineup of every vehicle by the player, and the camera and the ridden vehicle stepping through a table, 100 frames each)
                      extern int veh_shot_f, veh_own, veh_on, veh_wph; static const struct { s16 yaw, pitch, dist; s8 rider, fp; } vt_[] = {
                        { 2600, 640, 1500, -1, 0 }, { 2600, 420, 1150, -1, 0 }, { 2600 + 2048, 480, 1350, -1, 0 }, { 1536, 400, 1300, -1, 0 }, { 2600, 760, 3600, -1, 0 }, { 3300, 440, 1250, -1, 0 },
                        { 2600, 640, 1500, 0, 0 }, { 2600, 640, 1500, 1, 0 }, { 2600, 640, 1500, 2, 0 }, { 2600, 640, 1500, 3, 0 }, { 2600, 640, 1500, 4, 0 }, { 2600, 640, 1500, 5, 0 },
                        { 2600, 380, 800, 2, 0 }, { 2600, 380, 800, 4, 0 }, { 2600 + 2048, 380, 800, 0, 0 }, { 2600, 640, 1500, 2, 1 } };
                      int e = (veh_shot_f / 100) % (int)(sizeof vt_ / sizeof vt_[0]); veh_shot_f++;
                      cam_yaw = vt_[e].yaw; cam_pitch = vt_[e].pitch; cam_dist = vt_[e].dist; cam_view = vt_[e].fp ? 2 : 0;
                      veh_own = 63; veh_on = vt_[e].rider >= 0 ? vt_[e].rider + 1 : 0; sims[player].gait.sit = veh_on >= 3; veh_wph = (veh_shot_f * 70) & 4095; life_draw(); { char b_[16]; sprintf(b_, "E%d", e); ui_text(2, 30, 1, b_, UI_WHITE); } break; }
#endif
                    life_draw(); break; } }   // (test builds: the city stands still after AB_FREEZE frames, still drawn: two builds' pictures can be laid over each other)
#endif
                { int t0 = hb_now(); life_update(steps_raw); t_upd = hb_now() - t0; } life_draw(); if (state == ST_LIFE) big_flash(); break;
            case ST_PAUSE: pause_update(); if(state==ST_CONFIRM)confirm_draw(); else pause_draw(); break;
            case ST_LEGACY_ADD: li_update(~btn & btn_prev & 0xffff); if(state==ST_LEGACY_ADD)li_draw(); else if(state==ST_PAUSE)pause_draw(); else life_draw(); break;
            case ST_BUILD: build_update(); build_draw(); break;
            case ST_JUKEBOX: juke_update(); juke_draw(); break;
            case ST_HELP: help_update(); help_draw(); break;
            case ST_TRAVEL: travel_update(); travel_draw(); break;
            case ST_STORY: story_update(); if (state == ST_STORY) story_draw(); else if (state == ST_SPICK) { life_draw(); } else life_draw(); break;
            case ST_PIE: pie_update(); pie_draw(); break;
            case ST_PANEL: panel_update(); panel_draw(); break;
            case ST_SWITCH: sw_update(); if (state == ST_SWITCH) sw_draw(); else if (state == ST_PANEL) panel_draw(); else life_draw(); break;
            case ST_MAP:
#ifdef NATIVE_TAXI_SMOKE
                native_taxi_map_update();
#else
                map_update();
#endif
                map_draw(); break;
            case ST_DIR: dir_update(); if (state == ST_DIR) dir_draw(); else if (state == ST_PHONE) phone_draw(); else if (state == ST_PAUSE) pause_draw(); else life_draw(); break;
            case ST_OPTS: opts_update(); if (state == ST_RTSET) ovl->draw(); else opts_draw(); break;
            case ST_RTSET: { int hd_ = ~btn & 0xffff, pr_ = hd_ & btn_prev; if (ovl && ovl->update(hd_, pr_, steps)) ovl->draw();
                             else { ovl = 0; ovl_leave(); if (!sim_rt) { opt[O_REALTIME] = 0; opts_apply(); } state = rts_back; if (state == ST_OPTS) opts_draw(); else life_draw(); } break; }
            case ST_JOBS: jobs_update(); jobs_draw(); break;
            case ST_OVER: over_update(); over_draw(); break;
            case ST_HOMES: homes_update(); if (state == ST_HOMES) homes_draw(); else if (state == ST_CONFIRM) confirm_draw(); else life_draw(); break;
            case ST_CRAFT: craft_update(); craft_draw(); break;
            case ST_CONFIRM: confirm_update(); if (state == ST_CONFIRM) confirm_draw(); else if (state == ST_LEGACY_ADD) li_draw(); else if (state == ST_PAUSE) pause_draw(); else if (state == ST_HOMES) homes_draw(); else if (state == ST_NHED) ne_draw(); else if (state == ST_WORLDS) worlds_draw(); else life_draw(); break;
            case ST_NAME: name_update(); if (state == ST_NAME) name_draw(); else if (state == ST_CREATE) create_draw(); else if (state == ST_WORLDS) worlds_draw(); else if (state == ST_WMAKE) wm_draw(); else if (state == ST_NHED) ne_draw(); else if (state == ST_MAP) map_draw(); else life_draw(); break;
            case ST_WORLDS: worlds_update(); if (state == ST_WORLDS) worlds_draw(); else if (state == ST_MENU) menu_draw(); else if (state == ST_MODE) mode_draw(); else if (state == ST_WMAKE) wm_draw(); else if (state == ST_NHED) ne_draw(); else if (state != ST_CREATE) life_draw(); break;
            case ST_MODE: mode_update(); if (state == ST_MODE) mode_draw(); else if (state == ST_MENU) menu_draw(); else if (state == ST_WORLDS) worlds_draw(); else if (state == ST_WMAKE) wm_draw(); else life_draw(); break;
            case ST_NHED: ne_update(); if (state == ST_NHED) ne_draw(); else if (state == ST_WMAKE) wm_draw(); else if (state == ST_CONFIRM) confirm_draw(); else life_draw(); break;
            case ST_NHOOD: nhood_update(); if (state == ST_NHOOD) nhood_draw(); else if (state == ST_HOMES) homes_draw(); else if (state == ST_CONFIRM) confirm_draw(); else life_draw(); break;
            case ST_SLOTS: slots_update(); if (state == ST_SLOTS) slots_draw(); else if (state == ST_LIFE) life_draw(); else if (state == ST_MENU) menu_draw(); else if (state == ST_MODE) mode_draw(); else if (state == ST_TITLE) title_draw(); else pause_draw(); break;
            case ST_PHONE: phone_update(); if (state == ST_PHONE) phone_draw(); else life_draw(); break;
            case ST_SPICK: spick_update(); if (state == ST_SPICK) { if (sp_join) life_draw(); else title_draw(); ui_dim(); story_pick_draw(sp_sel, sc_t, sp_join); } else if (state == ST_WORLDS) worlds_draw(); else life_draw(); break;
            case ST_SCARD: scard_update(); if (state == ST_SCARD) scard_draw(); else life_draw(); break;
            case ST_SUPER: { int hd_ = ~btn & 0xffff, pr_ = hd_ & btn_prev; if (ovl && ovl->update(hd_, pr_, steps)) ovl->draw(); else { ovl = 0; audio_jukebox_stop(); ovl_leave(); state = ST_LIFE; life_draw(); } break; }
            case ST_CUT: { int hd_ = ~btn & 0xffff, pr_ = hd_ & btn_prev; if (ovl && ovl->update(hd_, pr_, steps_raw))   // (the film's clock keeps true time through a slow frame: up to 5 vblanks, the voice never runs ahead of the picture)
                ovl->draw(); else { ovl = 0; ovl_leave(); if (film_back) { state = film_back; film_back = 0; sc_t = 0; life_draw(); } else { state = ST_SPICK; sc_t = 0; title_draw(); } } break; }
            case ST_DOG: { int hd_ = ~btn & 0xffff, pr_ = hd_ & btn_prev; if (ovl && ovl->update(hd_, pr_, steps)) ovl->draw(); else { ovl = 0; ovl_leave(); state = ST_LIFE; life_draw(); } break; }
            case ST_SPACE: { int hd_ = ~btn & 0xffff, pr_ = hd_ & btn_prev; if (ovl && ovl->update(hd_, pr_, steps)) ovl->draw(); else { ovl = 0; if (pk_shelf == 2) { pk_shelf = 0; ovl_leave(); first_step(); if(state == ST_STORY)story_draw(); else life_draw(); } else if (pk_shelf) { pk_shelf = 0; crowd_reset(); wo_painted = 0; state = ST_WORLDS; } else { ovl_leave(); state = ST_LIFE; life_draw(); } } break; }
            case ST_PRISON: { int hd_ = ~btn & 0xffff, pr_ = hd_ & btn_prev; if (ovl && ovl->update(hd_, pr_, steps)) ovl->draw(); else { ovl = 0; ovl_leave(); state = ST_LIFE; if (sim_want_end) { sim_want_end = 0; pause_new_life(); } life_draw(); } break; }
            case ST_DJ: { int hd_ = ~btn & 0xffff, pr_ = hd_ & btn_prev; if (ovl && ovl->update(hd_, pr_, steps)) ovl->draw(); else { ovl = 0; ovl_leave(); state = ST_LIFE; life_draw(); } break; }
            case ST_PARTY: { int hd_ = ~btn & 0xffff, pr_ = hd_ & btn_prev; if (ovl && ovl->update(hd_, pr_, steps)) ovl->draw(); else { ovl = 0; ovl_leave(); state = ST_LIFE; life_draw(); if (party_go) { party_go = 0; party_begin(); } } break; }
            case ST_GOTCHI: { int hd_ = ~btn & 0xffff, pr_ = hd_ & btn_prev; if (ovl && ovl->update(hd_, pr_, steps)) ovl->draw(); else { ovl = 0; if (gotchi_shelf) { gotchi_shelf = 0; crowd_reset(); wo_painted = 0; state = ST_WORLDS; } else { ovl_leave(); state = ST_LIFE; life_draw(); } } break; }
            case ST_REALM: case ST_ARCADE: { int hd_ = ~btn & 0xffff, pr_ = hd_ & btn_prev, ag_; const char *cf_; if (ovl && ovl->update(hd_, pr_, steps)) ovl->draw(); else if (state == ST_ARCADE && (cf_ = arcade_chain(&ag_)) && (ovl = ovl_load(cf_))) ovl->open(ag_); else { ovl = 0; ovl_leave(); state = ST_LIFE; life_draw(); } break; }   // (the arcade: the floor and the games are two files; one ends and asks for the other)
            case ST_WMAKE: wm_update(); if (state == ST_WMAKE) wm_draw(); else if (state == ST_MODE) mode_draw(); else if (state == ST_NHED) ne_draw(); else if (state == ST_WORLDS) worlds_draw(); else if (state == ST_NAME) name_draw(); else if (state != ST_CREATE) life_draw(); break;
        }
#ifdef NATIVE_PEOPLE_SMOKE
        native_people_capture(st0_);
#endif
        {   // the menus' sounds, the same everywhere: a tick for a move, a chirp for a page opening, a click for X, a lower one for O
            static const unsigned long long MENUS = (1ull << ST_PAUSE) | (1ull << ST_PHONE) | (1ull << ST_TRAVEL) | (1ull << ST_JUKEBOX) | (1ull << ST_SLOTS) | (1ull << ST_DIR) | (1ull << ST_JOBS) | (1ull << ST_HOMES)
                | (1ull << ST_HELP) | (1ull << ST_PANEL) | (1ull << ST_CRAFT) | (1ull << ST_MAP) | (1ull << ST_STORY) | (1ull << ST_SWITCH) | (1ull << ST_CONFIRM);
            if (nav_used && !nav_quiet) audio_ui(0);
            if (state != st0_) {
                if ((MENUS >> st0_) & 1) { if (PRESSED(PAD_CIRCLE) || PRESSED(PAD_START) || PRESSED(PAD_SELECT)) audio_ui(3); else if (PRESSED(PAD_CROSS)) audio_ui(2); }
                else if (st0_ == ST_LIFE && ((MENUS >> state) & 1) && (PRESSED(PAD_START) || PRESSED(PAD_SELECT))) audio_ui(1);
            }
            nav_used = nav_quiet = 0;
        }
#ifdef AB_BURN
        { extern int dbg_life_n; if (state == ST_LIFE && dbg_life_n >= AB_BURN_FROM && dbg_life_n < AB_BURN_TO) { int b0_ = hb_now(); while (hb_now() - b0_ < AB_BURN) { } } }   // (test builds: AB_BURN hb of nothing a life frame between life frames AB_BURN_FROM and AB_BURN_TO, a heavy street for the steady-15 rule)
#endif
        t_cpu = hb_now() - t_frame0;
        if (state == ST_LIFE && world_stream_want) {   // the map window's move, waiting: now, if it fits before the vblank this frame reaches anyway
            int vb = (t_cpu + 40 + 262) / 263; if (vb < gfx_min_vsyncs) vb = gfx_min_vsyncs;
            if (vb * 2625 / 10 - t_cpu - 40 >= world_stream_hb + 16) { extern int dbg_ws_spare; life_stream(1); dbg_ws_spare++; t_cpu = hb_now() - t_frame0; }
        }
#ifdef AB_NOSHED
        if (0) {   // (test builds: the speed helper off, so a setting's own cost shows)
#else
        if (state == ST_LIFE && opt[O_SPEED]) {   // a frame that ran past two screen refreshes: the full-detail range draws in a tile (back out once things are quiet)
#endif
            helper_frame();
            if (opt[O_FPSCAP] == 1) gfx_min_vsyncs = h_lock; else if (opt[O_FPSCAP] == 2) gfx_min_vsyncs = mode15 ? 4 : 3;   // (a locked rate while the helper has one: no frame ends a vblank sooner, so 20 does not flicker with 30)
        } else if (opt[O_FPSCAP] == 1) gfx_min_vsyncs = 2; else if (opt[O_FPSCAP] == 2) gfx_min_vsyncs = 3;   // (the helper is off or this is not the city: 30 or what the frames take, as before)
#ifdef AUTO_CITY
        { extern int dbg_slow[16][8], dbg_slow_n, cit_spare_hb; if (state == ST_LIFE && t_cpu - cit_spare_hb > 785) { int *d = dbg_slow[dbg_slow_n++ & 15];   // (test builds: what the slow frames spent their time on)
            d[0] = t_cpu; d[1] = t_cpu - cit_spare_hb; d[2] = t_logic; d[3] = t_world; d[4] = t_sims; d[5] = t_hud + t_bub; d[6] = gfx_prof[3]; d[7] = frame; } }
#endif
        if (state == ST_LIFE) { avg_cpu16 += t_cpu - (avg_cpu16 >> 4); avg_world16 += t_world - (avg_world16 >> 4);   // (the test readouts)
            avg_hh16 += gfx_prof[4] - (avg_hh16 >> 4); hist_cpu[MIN(4, t_cpu / 262)]++;
            { extern int cit_spare_hb; int nd = t_cpu - cit_spare_hb; dbg_end_hist[MIN(23, MAX(0, nd) / 50)]++; dbg_need_last = nd + (hb_now() - t_cpu - t_frame0); }   // (the need, and the stats' own time up to here)
#ifdef AB_TRACE
            { extern u8 dbg_tr[TRN][TRW]; extern int dbg_life_n; if (dbg_life_n < TRN) { int nd_ = t_cpu - cit_spare_hb_(); u8 *e_ = dbg_tr[dbg_life_n]; e_[0] = (u8)MIN(255, MAX(0, nd_) / 5);
#if TRW == 4
 e_[1] = (u8)MIN(255, t_logic / 2); e_[2] = (u8)MIN(255, t_world / 3); e_[3] = (u8)MIN(255, t_sims / 2);
#endif
 } }   // (test builds: every frame's need /5, logic /2, world /3, people /2)
#endif
            if (!dbg_life_n) dbg_life_vb0 = VSync(-1); dbg_life_n++; dbg_life_vb = VSync(-1) - dbg_life_vb0; dbg_sum_cpu += t_cpu; for (int k = 0; k < 8; k++) dbg_sum_prof[k] += gfx_prof[k];
            { extern int world_hb_l0, world_hb_up, world_hb_roofs, world_hb_sky1; dbg_sum_w[0] += world_hb_l0; dbg_sum_w[1] += world_hb_up; dbg_sum_w[2] += world_hb_roofs; dbg_sum_w[3] += world_hb_sky1; { extern int far_hb[3]; dbg_sum_w[4] += far_hb[0]; dbg_sum_w[5] += far_hb[1]; dbg_sum_w[6] += far_hb[2]; } }
            { extern int gfx_profn[8]; for (int k = 0; k < 8; k++) dbg_sum_pn[k] += gfx_profn[k]; }
            { extern int far_nquad, far_nclip, far_ncone, far_np[3]; dbg_sum_far[0] += far_nquad; dbg_sum_far[1] += far_nclip; dbg_sum_far[2] += far_ncone; dbg_sum_far[3] += far_np[0]; dbg_sum_far[4] += far_np[1]; dbg_sum_far[5] += far_np[2]; for (int k = 0; k < 4; k++) { dbg_sum_miss[k] += dbg_miss[k]; dbg_miss[k] = 0; } dbg_sum_roads += dbg_roads_hb; dbg_roads_hb = 0; }
            { extern int world_detail_r; dbg_sum_shed += shed_lvl; dbg_sum_r += world_detail_r; }
            dbg_sum_part[0] += t_upd; dbg_sum_part[1] += t_logic; dbg_sum_part[2] += t_world; dbg_sum_part[3] += t_sims; dbg_sum_part[4] += t_bub; dbg_sum_part[5] += t_hud;
            for (int k = 0; k < 8; k++) avg_prof16[k] += gfx_prof[k] - (avg_prof16[k] >> 4); }
#ifdef PK_STAT
        { extern int gfx_state_tag; gfx_state_tag = state; }
#endif
#ifdef PT_DBG   // (test builds, test/pt.py: a mirror of the state a player can see, read from the RAM dump: dbg_pt[0..] state, clock, cash, the first Bore's needs, mood, action, job, sims, props, lot; test/pt_state.py names them)
        { extern int gfx_overflow; extern int clock_min, clock_day; dbg_pt[0] = state; dbg_pt[1] = clock_min; dbg_pt[2] = clock_day; dbg_pt[3] = (int)cash;
          dbg_pt[4] = nsims; dbg_pt[5] = player; for (int k = 0; k < NEED_N; k++) dbg_pt[6 + k] = sims[player].need[k] >> 10;
          dbg_pt[14] = sims[player].mood; dbg_pt[15] = sims[player].action; dbg_pt[16] = job_level; dbg_pt[17] = job_worked; dbg_pt[18] = nprops; dbg_pt[19] = home_city;
          dbg_pt[20] = sims[player].x; dbg_pt[21] = sims[player].z; dbg_pt[22] = sims[player].lvl; dbg_pt[23] = sims[player].skill_cook; dbg_pt[24] = sims[player].skill_body; dbg_pt[25] = sims[player].skill_fun;
          dbg_pt[26] = sims[player].skill_logic; dbg_pt[27] = sims[player].skill_char; dbg_pt[28] = sims[player].skill_creat; dbg_pt[29] = sims[player].skill_mech; dbg_pt[30] = sims[player].dead; dbg_pt[31] = sims[player].bore.stage; dbg_pt[32] = gfx_overflow; dbg_pt[33]++; dbg_pt[34] = build_x; dbg_pt[35] = build_y; dbg_pt[36] = build_lvl; dbg_pt[37] = (int)sims[player].act_x; dbg_pt[38] = (int)sims[player].act_y; { int lo_ = 100; for (int i_ = 0; i_ < nsims; i_++) for (int k_ = 0; k_ < N_ROOM; k_++) if ((sims[i_].need[k_] >> 10) < lo_) lo_ = sims[i_].need[k_] >> 10; dbg_pt[39] = lo_; } }
#endif
        gfx_flip();
    }
    return 0;
}
