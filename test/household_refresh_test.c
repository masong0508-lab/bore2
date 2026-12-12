/* Execute the production household scene scheduler. GPU/model boundaries
 * record submissions; priorities and renderer success are controlled inputs. */
#include <assert.h>
#define OUTINGS_IMPLEMENTATION
#define main bore_game_main
#include "../src/main.c"
#undef main

Sim sims[MAX_SIMS]; int nsims, player;
Camera cam;
int world_view_lvl, on_board, veh_on, veh_wph, board_lift, items_veh_open;
int gfx_frame_prims, gfx_prof[8], gfx_profn[8], gfx_last_cpu, crowd_render_hb = 80, crowd_renders;
static int priority[MAX_SIMS], image[MAX_SIMS], fail_render[MAX_SIMS];
static int score_calls[MAX_SIMS], sprite_calls[MAX_SIMS], model_calls[MAX_SIMS];
static VECTOR scored_pos[MAX_SIMS];
static Gait scored_gait[MAX_SIMS];
static unsigned hidden, expected_pins, pins;
static int chosen[128], chosen_frame[128], attempts, epoch, failures, ground;
static int clear_priority, check_pose;
static int record_order, events[16], nevents;

static void check(int ok, const char *why) {
    if (!ok) { fprintf(stderr, "household refresh FAIL: %s\n", why); failures++; }
}
static int index_of(const Gait *g) {
    for (int i = 0; i < nsims; i++) if (g == &sims[i].gait) return i;
    abort();
}
void crowd_frame(void) { epoch++; crowd_renders = 0; pins = 0; }
void gfx_set_reserve(int bytes) { (void)bytes; }
int gfx_visible(int x, int y, int z, int radius) {
    (void)y; (void)radius;
    for (int i = 0; i < nsims; i++) if (sims[i].x == x && sims[i].z == z) return !(hidden & (1u << i));
    abort();
}
int world_gh(int x, int z) { (void)x; (void)z; return ground; }
void traffic_draw(void) { }
void citizens_draw(void) { }
int crowd_sprite_score_of(int id, const VECTOR *p, int yaw, const Gait *g) {
    int i = id - CROWD_MAX;
    assert(i >= 0 && i < nsims && i != player && yaw == sims[i].yaw && g == &sims[i].gait);
    score_calls[i]++; pins |= 1u << i;
    scored_pos[i] = *p; scored_gait[i] = *g;
    return priority[i];
}
int crowd_sprite_of(int id, const Bore *b, const VECTOR *p, int yaw, const Gait *g, int render) {
    int i = id - CROWD_MAX;
    assert(i >= 0 && i < nsims && b == &sims[i].bore && yaw == sims[i].yaw && g == &sims[i].gait);
    sprite_calls[i]++;
    if (record_order) { assert(nevents < 16); events[nevents++] = i; }
    if (check_pose) {
        check(p->vx == scored_pos[i].vx && p->vy == scored_pos[i].vy && p->vz == scored_pos[i].vz,
              "score and submission use different prepared anchors");
        check(!memcmp(g, &scored_gait[i], sizeof *g), "pose changed between score and submission");
    }
    if (render) {
        check((pins & expected_pins) == expected_pins, "refresh started before every visible household image was pinned");
        assert(attempts < (int)(sizeof chosen / sizeof *chosen));
        chosen[attempts] = i; chosen_frame[attempts++] = frame;
        if (!fail_render[i]) {
            crowd_renders++; image[i] = 1;
            if (clear_priority) priority[i] = 0;
        }
    }
    return image[i];
}
void voxel_lod_build(const Bore *b, LodBore *m) { (void)b; (void)m; }
void voxel_draw_lod(const LodBore *m, const VECTOR *p, int yaw, const Gait *g) {
    (void)m; (void)p; (void)yaw; model_calls[index_of(g)]++;
}
void voxel_draw(const Bore *b, const VECTOR *p, int yaw, const Gait *g) {
    (void)b; (void)p; (void)yaw; model_calls[index_of(g)]++;
}
void voxel_draw_covers(const Bore *b, const VECTOR *p, int yaw, const Gait *g) { (void)b; (void)p; (void)yaw; (void)g; }
void gfx_shadow(const VECTOR *p, int radius) { (void)p; (void)radius; }
int dc_hblanks(void) { return 0; }
int isin(int a) { (void)a; return 0; }
int voxel_lie_ease(int lie) { return lie; }
char world_at(int x, int y) { (void)y; return x == 1 ? 'S' : 'c'; }
int items_height(char item) { (void)item; return 80; }
int items_foot(char item, int *w, int *h) { (void)item; *w = 1; *h = 2; return 1; }
int world_item_facing(int x, int y) { (void)x; (void)y; return 0; }
int veh_colour(int type) { (void)type; return 4; }
void items_draw_vehicle(int x, int z, int yaw, int y, int type, int colour, int wheel_phase) {
    assert(record_order && x == sims[player].x && z == sims[player].z && yaw == sims[player].yaw);
    assert(y == -sims[player].lvl * WALL_FULL && type == veh_on - 1 && colour == 4 && wheel_phase == veh_wph);
    assert(items_veh_open && nevents < 16); events[nevents++] = 100 + player;
}

static void unexpected_path(void) { fputs("Unexpected vehicle/marker path in household fixture\n", stderr); abort(); }
#define UNREACHED(name) __typeof__(name) name __attribute__((alias("unexpected_path")))
UNREACHED(voxel_corners); UNREACHED(veh_seat);
UNREACHED(skate_pose); UNREACHED(skate_board); UNREACHED(skate_board_up); UNREACHED(skate_bailing);
UNREACHED(skate_body_yaw); UNREACHED(items_draw_board); UNREACHED(gfx_set_object); UNREACHED(gfx_tri_f); UNREACHED(gfx_quad_f);
#undef UNREACHED

static void setup(int n) {
    nsims = n; player = 0; hidden = 1; gfx_last_cpu = 300;
    for (int i = 0; i < n; i++) {
        sims[i].x = 1024 + 256 * i; sims[i].z = -1024; sims[i].grump = 1;
        sims[i].yaw = 1024; image[i] = 1;
        if (i) expected_pins |= 1u << i;
    }
}
static void next_frame(void) {
    int before = attempts;
    frame++; draw_sims();
    check(attempts - before <= 1, "more than one household refresh in one frame");
}

int main(int argc, char **argv) {
    assert(argc == 2);
    if (!strcmp(argv[1], "turn")) {
        setup(3); priority[1] = 6; priority[2] = 90;
        next_frame();
        check(attempts == 1 && chosen[0] == 2, "small low-index error beat a badly turned later housemate");
        check(score_calls[1] == 1 && score_calls[2] == 1, "not every far housemate was scored exactly once");
        check(sprite_calls[1] == 1 && sprite_calls[2] == 1, "a housemate lost or duplicated its sprite submission");
    } else if (!strcmp(argv[1], "equal")) {
        setup(MAX_SIMS);
        for (int i = 1; i < nsims; i++) priority[i] = 100;
        for (int f = 0; f < 2 * (MAX_SIMS - 1); f++) next_frame();
        check(attempts == 2 * (MAX_SIMS - 1), "equal-priority refresh opportunities were lost");
        for (int i = 1; i < nsims; i++) {
            int count = 0;
            for (int j = 0; j < attempts; j++) count += chosen[j] == i;
            check(count == 2, "equal-priority housemate starved behind a lower slot");
        }
    } else if (!strcmp(argv[1], "forced")) {
        setup(3); gfx_last_cpu = 1000; clear_priority = 1;
        priority[1] = 10; priority[2] = 90;
        for (int f = 0; f < 12; f++) {
            next_frame();
            int before = attempts; draw_sims();
            check(attempts == before, "repeated scene call spent a second refresh in the same game frame");
        }
        check(attempts == 2 && chosen_frame[0] == 6 && chosen_frame[1] == 12,
              "forced refresh did not retain the existing six-frame interval");
        check(chosen[0] == 2 && chosen[1] == 1, "forced refresh ignored staleness priority");
    } else if (!strcmp(argv[1], "failed")) {
        setup(3); image[1] = image[2] = 0; priority[1] = priority[2] = 100000; fail_render[1] = 1;
        next_frame(); next_frame();
        check(attempts == 2 && chosen[0] != chosen[1], "failed first image monopolized the next equal-priority opportunity");
        check(image[2] && model_calls[1] == 2, "failed refresh removed the ordinary visible model fallback");
    } else if (!strcmp(argv[1], "blocked") || !strcmp(argv[1], "blocked_slow")) {
        setup(MAX_SIMS); clear_priority = 1;
        int interval = !strcmp(argv[1], "blocked_slow") ? 6 : 1;
        if (interval == 6) gfx_last_cpu = 1000;
        for (int i = 1; i < nsims - 1; i++) {
            image[i] = 0; fail_render[i] = 1; priority[i] = 100000;
        }
        priority[nsims - 1] = 90;
        for (int f = 0; f < (MAX_SIMS - 1) * interval; f++) next_frame();
        check(priority[nsims - 1] == 0, "repeatedly failed first images starved a valid turning sprite");
        for (int i = 1; i < nsims - 1; i++) check(model_calls[i] == (MAX_SIMS - 1) * interval, "blocked image lost its visible fallback");
        for (int i = 1; i < nsims - 1; i++) fail_render[i] = 0;
        for (int f = 0; f < 2 * MAX_SIMS * interval; f++) next_frame();
        for (int i = 1; i < nsims; i++) check(image[i] && priority[i] == 0, "temporarily blocked image never became eligible again");
    } else if (!strcmp(argv[1], "blocked_cached")) {
        setup(3); priority[1] = 200; priority[2] = 90; fail_render[1] = 1;
        next_frame(); next_frame();
        check(attempts == 2 && chosen[0] == 1 && chosen[1] == 2,
              "a failed refresh returning its old cached image was mistaken for a successful refresh");
        check(sprite_calls[1] == 2 && sprite_calls[2] == 2 && !model_calls[1] && !model_calls[2],
              "failed refresh did not retain valid cached submissions");
    } else if (!strcmp(argv[1], "eligibility")) {
        setup(MAX_SIMS); player = 3; hidden = 1u << 4; world_view_lvl = 0;
        sims[1].away = 1; sims[2].lvl = 1; sims[5].x = 0; sims[5].z = 0;
        expected_pins = (1u << 0) | (1u << 6) | (1u << 7);
        for (int i = 0; i < nsims; i++) priority[i] = 100000;
        priority[0] = 1; priority[6] = 10; priority[7] = 90;
        next_frame();
        check(attempts == 1 && chosen[0] == 7, "player, near, away, upstairs or culled Sim took a refresh");
        for (int i = 0; i < nsims; i++) check(score_calls[i] == !!(expected_pins & (1u << i)), "eligibility and scoring differ");
        nsims = 2; player = 0; sims[1].away = 0; hidden = 1; expected_pins = 2; priority[1] = 90;
        next_frame();
        check(attempts == 2 && chosen[1] == 1, "changed household size left the scheduler pointing outside its members");
        nsims = 0; expected_pins = 0; next_frame();
        check(attempts == 2, "empty household attempted a refresh");
    } else if (!strcmp(argv[1], "pose")) {
        setup(5); check_pose = 1; ground = 17;
        sims[1].gait.sleep = 1; sims[1].gait.lie = 1000; sims[1].act_x = 1; sims[1].action = ACT_SLEEP;
        sims[2].action = ACT_SIT; sims[2].gait.sit = 1;
        sims[3].action = ACT_SWIM;
        sims[4].action = ACT_OUTING; sims[4].act_var = 4; sims[4].act_t = 540;
        priority[1] = 50; priority[2] = 90; priority[3] = 10; priority[4] = 40;
        body_clock = 65536u + 93;  // animation wraps independently of display frames
        next_frame();
        check(sims[1].gait.lie == 1170, "pose preparation advanced lie-down more than once");
        check(scored_pos[1].vy == ((-6 * IZ * 1170) >> 12) - 17 &&
              scored_pos[1].vz == sims[1].z - ((TILE / 2 * 1170) >> 12), "bed priority used the wrong shifted anchor");
        check(scored_pos[2].vy == -47 && scored_pos[3].vy == 13, "seat/swim priority used the wrong ground height");
        check(scored_gait[1].clock == 93 && scored_gait[1].bed == 1, "priority used a stale pose");
        check(scored_gait[4].activity == BT_EXERCISE, "outing pose missing from current household render");
        sims[4].action = ACT_NONE; sims[4].act_t = 0; next_frame();
        check(scored_gait[4].activity == BT_IDLE, "completed outing retained exercise pose");
        check(scored_gait[1].clock == 93, "redraw advanced a paused animation");
        body_clock += 4; next_frame();
        check(scored_gait[1].clock == 97, "active steps lost between frames");
    } else if (!strcmp(argv[1], "vehicle")) {
        setup(3); player = 1; hidden = 1u << player; veh_on = 3; record_order = 1;
        expected_pins = 5; priority[0] = 10; priority[2] = 90;
        next_frame();
        check(nevents == 3 && events[0] == 0 && events[1] == 101 && events[2] == 2,
              "offscreen driver's visible vehicle changed the original per-member submission order");
        check(!items_veh_open, "vehicle interior flag remained enabled after submission");
    } else abort();
    if (failures) return 1;
    printf("Household %s: %d refresh attempts across %d scene calls PASS\n", argv[1], attempts, epoch);
    return 0;
}
