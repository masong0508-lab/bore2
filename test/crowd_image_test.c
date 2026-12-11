/* Exercise production cache allocation, refresh, projection and GPU-packet
 * submission. Only the model body and final hardware submission are replaced:
 * a fixed quad is sufficient to check whether a cell contains a completed
 * image before it becomes eligible for the scene's textured sprite. */
#include <assert.h>
#include "../src/crowd.c"

extern char *gfx_pk_next, *gfx_pk_end;
extern u32 *gfx_ot_cur;
extern int gfx_ot_max, gfx_overflow;
static u32 packets[4096], ot[OT_LEN];
static Bore body;
static int body_draws, image_submissions, expected_id, require_new_image;
static int body_quads = 1, body_emitted, allow_body_failure;
static int failures;

static void check(int yes, const char *why) {
    if (!yes) { fprintf(stderr, "crowd image FAIL: %s\n", why); failures++; }
}
int VSync(int mode) { (void)mode; return 0; }
void ClearOTagR(uint32_t *o, size_t n) { memset(o, 0, n * sizeof *o); }
int DrawOTag(const uint32_t *o) {
    (void)o;
    if (require_new_image) check(!spr[expected_id].ok, "new image marked ready before GPU submission");
    image_submissions++;
    return 0;
}
void voxel_draw(const Bore *b, const VECTOR *p, int yaw, const Gait *g) {
    static const SVECTOR q[4] = {{-100,-300,0,0},{100,-300,0,0},{-100,0,0,0},{100,0,0,0}};
    check(b == &body && g != 0, "unexpected model in image fixture");
    if (require_new_image) check(!spr[expected_id].ok, "new image marked ready before its body is rendered");
    body_draws++;
    gfx_set_object(p, yaw);
    for (int i = 0; i < body_quads; i++) {
        int emitted = gfx_quad_f(&q[0], &q[1], &q[2], &q[3], 128, 96, 64, 0);
        if (!allow_body_failure) check(emitted, "fixture body quad was not emitted");
        body_emitted += emitted;
    }
}
static void packet_room(int bytes) {
    memset(packets, 0, sizeof packets); memset(ot, 0, sizeof ot);
    gfx_pk_next = (char *)packets; gfx_pk_end = (char *)packets + bytes;
    gfx_ot_cur = ot; gfx_ot_max = OT_NEAR - 1;
    gfx_zbase = 7;
    body_draws = body_emitted = image_submissions = gfx_frame_prims = gfx_prim_count = gfx_overflow = 0;
}
static Spr *old_image(int width, int height) {
    crowd_flush(); crowd_frame();
    expected_id = CROWD_MAX + 1;
    check(cell_alloc(expected_id, width, height), "initial cache allocation failed");
    Spr *s = &spr[expected_id];
    s->ok = 1; s->tw = s->th = 16; s->rx = -8; s->ry = -16;
    s->rw = s->rh = 16; s->z = 4600; s->focal = 230;
    s->drawn = fr; s->meas = 0; s->pose = 0;
    return s;
}
static void failed_relocation(int missing_model, int bytes) {
    Spr *s = old_image(16, 16); int oldx = s->cx, oldy = s->cy;
    VECTOR p = {0,0,1600}; Gait g = {0};
    packet_room(bytes);
    require_new_image = 1;
    int shown = crowd_sprite_of(expected_id, missing_model ? 0 : &body, &p, 0, &g, 1);
    check(s->cx != oldx || s->cy != oldy, "resize fixture did not relocate its cell");
    check(!shown && !s->ok, "failed relocation submitted an unrendered cell as a valid image");
    check(!body_draws && !image_submissions && !crowd_renders, "failed refresh submitted a body image");
    check(gfx_pk_next == (char *)packets, "failed relocation emitted a scene sprite packet");
    printf("crowd image: %s room=%d old=(%d,%d) new=(%d,%d) ready=%d drawn=%d renders=%d\n",
           missing_model ? "missing model" : "rejected setup", bytes, oldx, oldy, s->cx, s->cy, s->ok, shown, crowd_renders);
}
static void failed_same_cell(void) {
    Spr *s = old_image(128, 128); int oldx = s->cx, oldy = s->cy;
    s->meas = 1; s->z = 1600; s->mx0 = -40; s->my0 = -100; s->mx1 = 40; s->my1 = 0;
    VECTOR p = {0,0,1600}; Gait g = {0};
    packet_room(552); require_new_image = 0;
    check(crowd_sprite_of(expected_id, &body, &p, 0, &g, 1), "same-cell setup failure discarded the previous image");
    check(s->cx == oldx && s->cy == oldy && s->ok, "same-cell failure changed the valid image");
    check(!body_draws && !image_submissions && !crowd_renders && gfx_frame_prims == 1,
          "same-cell failure did not submit exactly the previous scene sprite");
}
static void completed_relocation(void) {
    Spr *s = old_image(16, 16); int oldx = s->cx, oldy = s->cy;
    VECTOR p = {0,0,1600}; Gait g = {0};
    packet_room(sizeof packets); require_new_image = 1;
    gfx_overflow = 3; /* An unrelated earlier rejection must not cancel this image. */
    check(crowd_sprite_of(expected_id, &body, &p, 0, &g, 1), "completed refresh did not submit a sprite");
    check(s->cx != oldx || s->cy != oldy, "successful resize fixture did not relocate");
    check(s->ok && body_draws == 1 && image_submissions == 1 && crowd_renders == 1,
          "completed relocation was not made ready exactly once");
    check(gfx_frame_prims == 2 && gfx_overflow == 3, "completed refresh lost its body or scene sprite packet");
}
static void failed_body(int keep_old) {
    Spr *s = old_image(keep_old ? 128 : 16, keep_old ? 128 : 16);
    if (keep_old) {
        s->meas = 1; s->z = 800; s->mx0 = -40; s->my0 = -100; s->mx1 = 40; s->my1 = 0;
    }
    VECTOR p = {0,0,800}; Gait g = {0};
    /* Preserve already queued scene work, then leave room for the image
     * setup and exactly one quad of a two-quad body. */
    packet_room(628); packets[0] = 0xa5c0ffeeu; gfx_pk_next += 40;
    ot[2] = 0xabcdeu; gfx_frame_prims = 3; gfx_prim_count = 2; gfx_overflow = 2;
    body_quads = 2; allow_body_failure = 1; require_new_image = !keep_old;
    int shown = crowd_sprite_of(expected_id, &body, &p, 0, &g, 1);
    check(body_draws == 1 && body_emitted == 1 && gfx_overflow > 2, "body fixture did not exhaust packets after a partial image");
    check(!image_submissions && !crowd_renders, "incomplete body image was submitted to the GPU");
    check(shown == keep_old && s->ok == keep_old, "incomplete refresh did not preserve only the previous valid image");
    check(gfx_pk_next == (char *)packets + (keep_old ? 80 : 40), "cancelled image retained packet allocations");
    check(gfx_frame_prims == 3 + keep_old && gfx_prim_count == 2, "cancelled image retained primitive counts");
    check(gfx_ot_cur == ot && gfx_ot_max == OT_NEAR - 1 && gfx_zbase == 7 && dc_gte.h == gfx_focal,
          "cancelled image retained its ordering table or scaled projection");
    check(packets[0] == 0xa5c0ffeeu && ot[2] == 0xabcdeu, "cancelled image corrupted earlier scene work");
    printf("crowd image: partial body keep_old=%d ready=%d drawn=%d image_lists=%d retained_packet_bytes=%ld\n",
           keep_old, s->ok, shown, image_submissions, (long)(gfx_pk_next - (char *)packets));
    body_quads = 1; allow_body_failure = 0;
    packet_room(sizeof packets); require_new_image = !keep_old;
    check(crowd_sprite_of(expected_id, &body, &p, 0, &g, 1), "image did not recover when the next frame had room");
    check(s->ok && image_submissions == 1 && crowd_renders == 1 && !gfx_overflow,
          "recovered image did not complete normally");
}
static void same_origin_resize(void) {
    Spr *s = old_image(80, 80); int oldx = s->cx, oldy = s->cy;
    s->tw = s->th = 60;
    check(cell_alloc(expected_id, 80, 64), "same-origin allocation failed");
    check(s->cx == oldx && s->cy == oldy && s->ok,
          "allocation that still contains old pixels discarded a usable image");
    check(cell_alloc(expected_id, 48, 48), "smaller same-origin allocation failed");
    check(s->cx == oldx && s->cy == oldy && !s->ok,
          "smaller allocation retained an image extending beyond its owned pixels");
}
static void incompatible_pose(void) {
    Spr *s = old_image(128,128);
    VECTOR p={0,0,1600}; Gait g={0};
    packet_room(sizeof packets); require_new_image=0;
    int poses[]={BT_EAT,BT_COOK,BT_WORK,BT_READ,BT_WASH,BT_TALK,BT_EXERCISE,BT_GAME,BT_CRAFT,BT_RELAX};
    for(unsigned i=0;i<sizeof poses/sizeof poses[0];i++){
        g.activity=poses[i];
        check(!crowd_sprite_of(expected_id,&body,&p,0,&g,0),"wrong activity image submitted before refresh");
        check(s->ok&&s->pose==0&&gfx_frame_prims==0,"pose rejection mutated the cached image or scene packets");
    }
    g.activity=BT_IDLE;g.sit=1;
    check(!crowd_sprite_of(expected_id,&body,&p,0,&g,0),"standing image used for seated actor");
    g.sit=0;g.sleep=1;
    check(!crowd_sprite_of(expected_id,&body,&p,0,&g,0),"standing image used for sleeping actor");
    g.sleep=0;
    check(crowd_sprite_of(expected_id,&body,&p,0,&g,0)&&gfx_frame_prims==1,"matching old pose must remain available");
    packet_room(sizeof packets);
    g.activity=BT_EXERCISE;
    check(crowd_sprite_of(expected_id,&body,&p,0,&g,1)&&s->pose==pose_of(&g),"new pose did not recover through real image render");
    packet_room(sizeof packets);
    g.clock=32; // phase changes alone retain the cached task.
    check(crowd_sprite_of(expected_id,&body,&p,0,&g,0),"compatible animation phase discarded cached image");
    g.activity=BT_IDLE;
    check(!crowd_sprite_of(expected_id,&body,&p,0,&g,0),"finished outing still displays exercise pose");
}
int main(void) {
    InitGeom(); gte_SetGeomOffset(CENTER_X, CENTER_Y); gte_SetGeomScreen(gfx_focal);
    cam.view = (MATRIX){{{4096,0,0},{0,4096,0},{0,0,4096}},{0,0,0}};
    failed_relocation(0, 400);
    failed_relocation(0, 520);
    failed_relocation(0, 552);
    failed_relocation(1, sizeof packets);
    failed_same_cell();
    completed_relocation();
    failed_body(0);
    failed_body(1);
    same_origin_resize();
    incompatible_pose();
    if (failures) return 1;
    puts("crowd image: failed setup/body rollback, retained old image and completed refresh PASS");
    return 0;
}
