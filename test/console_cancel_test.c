/* Exercise the production editor and pie handlers, not a copy of their rules.
 * Link real world.c/items.c/sim.c for tiles, footprints, carry, rooms and costs.
 * Pie calls are recorded at the action-engine boundary: input cancellation
 * must prevent dispatch, regardless of the selected action's later effects. */
#include <math.h>
#define sim_pie_do host_sim_pie_do
#define citizens_pie_do host_citizens_pie_do
#define citizens_pie_more host_citizens_pie_more
#define wants_event host_wants_event
#define main bore_main
#include "../src/main.c"
#undef main
#undef wants_event
#undef citizens_pie_more
#undef citizens_pie_do
#undef sim_pie_do
#include "../ports/dreamcast/dc_pad_map.h"

#ifdef BORE_DC
#define PORT "Dreamcast physical pad"
#else
#define PORT "PS1 pad"
#endif

int home_city, nprops;
u16 bfs_q[MW * MH];
static int checks, failures, action_calls, citizen_calls, more_calls, last_pick;
static int citizen_more;
static const char *scenario;
void audio_voice(int voice) { (void)voice; }
void host_wants_event(Sim *s, int event, int value) { (void)s; (void)event; (void)value; }
void host_sim_pie_do(int pick) { action_calls++; last_pick = pick; }
int host_citizens_pie_do(int pick) { citizen_calls++; last_pick = pick; return citizen_more; }
int host_citizens_pie_more(char options[8][24]) {
    more_calls++; strcpy(options[0], "CHAT"); strcpy(options[1], "HUG"); return 2;
}
int traffic_pcar_tile(int x, int y) { (void)x; (void)y; return 0; }
int isin(int a) { return (int)lround(sin(a * (6.283185307179586 / 4096.0)) * 4096); }
int icos(int a) { return isin(a + 1024); }

#define CHECK(v, why) do { checks++; if (!(v)) { failures++; \
    fprintf(stderr, "%s FAIL [%s]: %s\n", PORT, scenario, why); } } while (0)

/* Shared tests use actual Dreamcast face/d-pad translation, including Start.
 * Trigger chords are supplied separately where their physical semantics differ. */
static u16 buttons(u16 shared) {
#ifdef BORE_DC
    uint32_t physical = 0;
    if (shared & PAD_CROSS) physical |= DCI_A;
    if (shared & PAD_CIRCLE) physical |= DCI_B;
    if (shared & PAD_SQUARE) physical |= DCI_X;
    if (shared & PAD_TRIANGLE) physical |= DCI_Y;
    if (shared & PAD_START) physical |= DCI_START;
    if (shared & PAD_LEFT) physical |= DCI_LEFT;
    if (shared & PAD_RIGHT) physical |= DCI_RIGHT;
    if (shared & PAD_UP) physical |= DCI_UP;
    if (shared & PAD_DOWN) physical |= DCI_DOWN;
    return dc_pad_translate(physical, 0, 0);
#else
    return shared;
#endif
}
static void input(u16 current, u16 previous) { btn = (u16)~current; btn_prev = (u16)~previous; frame++; }
static void press(u16 current, u16 previous) { input(buttons(current), buttons(previous)); }

static int item_index(char ch) {
    for (int i = 0; i < items_count(); i++) if (items_at(i) == ch) return i;
    fprintf(stderr, "missing fixture item %c\n", ch); exit(2);
}
static void reset(const char *name, int tool) {
    scenario = name;
    state = ST_BUILD; frame += 10; build_last_frame = frame;
    cash = 10000; world_zone = ZONE_HOME; world_lvl = 0; world_wbx = world_wby = -1;
    home_city = nprops = 0; bm_gen = 0;
    for (int l = 0; l < 2; l++) for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) {
        *world_cell(l, x, y) = '.';
        *world_floor_cell(l, x, y) = 0;
        *world_wall_cell(l, x, y) = 0;
    }
    world_touched();
    world_roof_style = world_roof_col = 0; world_roof_pitch = 1;
    build_tool = tool; build_x = build_y = 10; build_lvl = 0; build_peek = 0;
    build_item = item_index('r'); build_fl = 3; build_wp = 4; build_open = 0;
    build_rot = build_crot = -1; build_carry = 0;
    room_on = room_open = 0; memset(&room_undo, 0, sizeof room_undo);
    cam_yaw = 0; cam_pitch = 600;
    analog = ls_x = ls_y = rs_x = rs_y = 0;
    nsims = 1; player = 0; memset(sims, 0, sizeof sims);
    sims[0].x = 2 * TILE; sims[0].z = -2 * TILE;
    action_calls = citizen_calls = more_calls = 0; last_pick = -1; citizen_more = 0;
    pie_cit = 0; pie_n = 4; pie_sel = 0;
    press(0, 0); build_update(); /* also resets the real cursor-repeat timer */
}

typedef struct {
    char map[2][MH][MW]; u8 floor[2][MH][MW], wall[2][MH][MW];
    long money; int stamp, roof[3];
} World;
static World before, after;
static void capture(World *w) {
    memset(w, 0, sizeof *w);
    for (int l = 0; l < 2; l++) for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) {
        w->map[l][y][x] = world_at_l(l, x, y);
        /* Ground-floor write accessors invalidate the world even on a read.
         * Read the exported arrays directly so capture cannot hide edits. */
        w->floor[l][y][x] = l ? *world_floor_cell(l, x, y) : floorMap[y][x];
        w->wall[l][y][x] = l ? *world_wall_cell(l, x, y) : wallMap[y][x];
    }
    w->money = cash; w->stamp = world_stamp;
    w->roof[0] = world_roof_style; w->roof[1] = world_roof_col; w->roof[2] = world_roof_pitch;
}
static void world_matches(int check_stamp) {
    capture(&after);
    CHECK(before.money == after.money, "cancel preserves cash");
    CHECK(!memcmp(before.map, after.map, sizeof before.map), "cancel preserves ground and upper tiles");
    CHECK(!memcmp(before.floor, after.floor, sizeof before.floor), "cancel preserves floor styles");
    CHECK(!memcmp(before.wall, after.wall, sizeof before.wall), "cancel preserves wallpaper and facing");
    CHECK(!memcmp(before.roof, after.roof, sizeof before.roof), "cancel preserves roof");
    if (check_stamp) CHECK(before.stamp == after.stamp, "cancel does not report a world edit");
}
static void unchanged(void) { world_matches(1); }
static void build_conflicts(void) {
    const u16 exits[] = {PAD_CIRCLE, PAD_START};
    for (int e = 0; e < 2; e++) for (int tool = 0; tool < NTOOL; tool++) {
        reset(e ? "new action + Start" : "new action + Circle", tool);
        if (tool == BT_DOOR || tool == BT_PAINT) *world_cell(0, 10, 10) = 'W';
        capture(&before);
        press(PAD_CROSS | exits[e], 0); build_update();
        CHECK(state == ST_LIFE, "exit wins over new action"); unchanged();

        reset(e ? "held action + Start" : "held action + Circle", tool);
        if (tool == BT_DOOR || tool == BT_PAINT) *world_cell(0, 10, 10) = 'W';
        capture(&before);
        press(PAD_CROSS | exits[e], PAD_CROSS); build_update();
        CHECK(state == ST_LIFE, "exit wins over held action"); unchanged();
    }
    for (int e = 0; e < 2; e++) {
        reset("held action outside owned lot", BT_FLOOR);
        world_zone = ZONE_CITY; world_wbx = world_wby = 0;
        capture(&before); press(PAD_CROSS | exits[e], PAD_CROSS); build_update();
        CHECK(state == ST_LIFE, "unowned held-action guard cannot swallow exit"); unchanged();

        reset("exit before navigation and camera", BT_FLOOR);
        analog = 1; ls_x = rs_x = 100; rs_y = 100;
        capture(&before); press(PAD_RIGHT | PAD_CROSS | exits[e], 0); build_update();
        CHECK(state == ST_LIFE && build_x == 10 && build_y == 10, "exit does not move the cursor");
        CHECK(cam_yaw == 0 && cam_pitch == 600, "exit does not rotate the camera"); unchanged();

        reset("exit before selling", BT_BUY); *world_cell(0, 10, 10) = 'C';
        capture(&before); press(PAD_SQUARE | exits[e], 0); build_update();
        CHECK(state == ST_LIFE, "exit wins over sale"); unchanged();

        reset("upper floor exit before painting", BT_FLOOR); build_lvl = 1;
        capture(&before); press(PAD_CROSS | exits[e], 0); build_update();
        CHECK(state == ST_LIFE && build_lvl == 0, "exit resets viewed storey"); unchanged();

        reset("exit before rotation", BT_BUY); *world_cell(0, 10, 10) = 'C';
        capture(&before); press(PAD_TRIANGLE | exits[e], 0); build_update();
        CHECK(state == ST_LIFE, "rotation cannot swallow exit"); unchanged();
    }
}
static void carry_and_room(void) {
    const u16 exits[] = {PAD_CIRCLE, PAD_START, PAD_CIRCLE | PAD_START};
    for (int e = 0; e < 3; e++) {
        reset("return carried furniture on cancel", BT_BUY);
        build_carry = 'C'; build_cx = 7; build_cy = 8; build_cl = 1; build_crot = 2;
        capture(&before);
        before.map[1][8][7] = 'C'; before.wall[1][8][7] = 0x82; before.stamp++;
        press(PAD_CROSS | exits[e], 0); build_update();
        CHECK(!build_carry, "carried object is released");
        CHECK(state == (e ? ST_LIFE : ST_BUILD), "Circle returns item; Start finishes"); unchanged();
        if (!e) { press(PAD_CIRCLE, 0); build_update(); CHECK(state == ST_LIFE, "second Circle leaves after returning item"); }

        reset("cancel active room corner", BT_ROOM);
        room_on = 1; room_ax = 8; room_ay = 8;
        capture(&before); press(PAD_CROSS | exits[e], 0); build_update();
        CHECK(!room_on && !room_undo.on, "cancel releases corner without building room");
        CHECK(state == (e ? ST_LIFE : ST_BUILD), "Circle releases corner; Start finishes"); unchanged();
        if (!e) { press(PAD_CIRCLE, 0); build_update(); CHECK(state == ST_LIFE, "second Circle leaves after releasing corner"); }
    }
    reset("carry fallback refund remains intact", BT_BUY);
    build_carry = 'C'; build_cx = 7; build_cy = 8; build_cl = 0;
    *world_cell(0, 7, 8) = 'W'; capture(&before); before.money += 375; before.stamp++;
    press(PAD_START | PAD_SQUARE, 0); build_update();
    CHECK(state == ST_LIFE && !build_carry, "Start finishes after occupied-origin refund"); unchanged();
}
static void positive_controls(void) {
    reset("ordinary purchase", BT_BUY); press(PAD_CROSS, 0); build_update();
    CHECK(world_at_l(0, 10, 10) == 'r' && cash == 9920 && state == ST_BUILD, "buy places one $80 rug");
    reset("held wall drawing", BT_WALL); press(PAD_CROSS, PAD_CROSS); build_update();
    CHECK(world_at_l(0, 10, 10) == 'W' && cash == 9950, "held Cross still draws a $50 wall");
    reset("held wallpaper", BT_PAINT); *world_cell(0, 10, 10) = 'W'; press(PAD_CROSS, PAD_CROSS); build_update();
    CHECK(*world_wall_cell(0, 10, 10) == 4 && cash == 10000, "held Cross still paints a wall");
    reset("upper floor placement", BT_FLOOR); build_lvl = 1; press(PAD_CROSS, 0); build_update();
    CHECK(*world_floor_cell(1, 10, 10) == 3 && cash == 9990, "upper-storey floor costs $10");
    reset("ordinary door placement", BT_DOOR); *world_cell(0, 10, 10) = 'W'; press(PAD_CROSS, 0); build_update();
    CHECK(world_at_l(0, 10, 10) == 'D' && cash == 9900 && state == ST_BUILD, "door changes wall and charges $100");
    reset("ordinary roof style", BT_ROOF); press(PAD_CROSS, 0); build_update();
    CHECK(world_roof_style == 1 && state == ST_BUILD, "roof action remains available");
    reset("Triangle rotates furniture", BT_BUY); *world_cell(0, 10, 10) = 'C'; *world_wall_cell(0, 10, 10) = 0x80;
    press(PAD_TRIANGLE, 0); build_update();
    CHECK(*world_wall_cell(0, 10, 10) == 0x81 && state == ST_BUILD, "Triangle rotates without leaving");
    reset("room build and Triangle undo", BT_ROOM); room_on = 1; room_ax = 8; room_ay = 8;
    capture(&before); press(PAD_CROSS, 0); build_update();
    CHECK(!room_on && room_undo.on && cash == 9590 && world_at_l(0, 8, 8) == 'W', "three-by-three room costs $410");
    press(PAD_TRIANGLE, 0); build_update();
    CHECK(state == ST_BUILD && !room_undo.on, "Triangle undoes the room without leaving");
    CHECK(world_stamp > before.stamp, "build and undo report their world edits"); world_matches(0);

    reset("storey control remains available", BT_BUY);
#ifdef BORE_DC
    input(dc_pad_translate(DCI_DOWN, 200, 200), 0);
#else
    input(PAD_R2, 0);
#endif
    build_update(); CHECK(build_lvl == 1 && state == ST_BUILD, "physical storey input still works");
    reset("Back owns simultaneous storey chord", BT_BUY); capture(&before);
#ifdef BORE_DC
    input(dc_pad_translate(DCI_B | DCI_DOWN, 200, 200), 0);
#else
    input(PAD_CIRCLE | PAD_R2, 0);
#endif
    build_update(); CHECK(build_lvl == 0 && state == ST_LIFE, "Back wins over storey chord"); unchanged();
#ifdef BORE_DC
    reset("Dreamcast tool chord is not Start exit", BT_BUY);
    input(dc_pad_translate(DCI_START, 200, 200), 0); build_update();
    CHECK(state == ST_BUILD && build_tool == BT_ROOM, "two triggers plus Start still selects next tool");
#endif
}
static void pie_controls(void) {
    const u16 cancels[] = {PAD_CIRCLE, PAD_START, PAD_TRIANGLE};
    for (int c = 0; c < 3; c++) for (int citizen = 0; citizen < 2; citizen++) {
        reset("pie confirm plus cancel", BT_BUY); state = ST_PIE; pie_cit = citizen; pie_sel = 2; citizen_more = 1;
        press(PAD_CROSS | PAD_RIGHT | cancels[c], 0); pie_update();
        CHECK(state == ST_LIFE && pie_sel == 2, "cancel closes before navigation");
        CHECK(!action_calls && !citizen_calls && !more_calls, "cancel dispatches no action or submenu");
    }
    reset("pie ordinary selection", BT_BUY); state = ST_PIE;
    press(PAD_RIGHT, 0); pie_update(); CHECK(pie_sel == 1 && state == ST_PIE, "D-pad chooses right option");
    press(PAD_CROSS, 0); pie_update();
    CHECK(state == ST_LIFE && action_calls == 1 && !citizen_calls && last_pick == 1, "Cross executes selected object action once");
    reset("pie citizen continuation", BT_BUY); state = ST_PIE; pie_cit = 1; pie_sel = 3; citizen_more = 1;
    press(PAD_CROSS, 0); pie_update();
    CHECK(citizen_calls == 1 && last_pick == 3 && more_calls == 1 && !action_calls, "citizen selection reaches its own handler once");
    CHECK(state == ST_PIE && pie_n == 2 && pie_sel == 0, "citizen continuation opens next page with valid focus");
}
int main(void) {
    build_conflicts(); carry_and_room(); positive_controls(); pie_controls();
    printf("%s console cancel: %d checks, %d failures\n", PORT, checks, failures);
    return failures ? 1 : 0;
}
