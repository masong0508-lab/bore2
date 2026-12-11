/* Exercise the actual scene entry point. GPU/model backends are not part of
 * this scheduling fixture; unexpected paths fail instead of being ignored. */
#include <assert.h>
#define OUTINGS_IMPLEMENTATION
#define main bore_game_main
#include "../src/main.c"
#undef main

Sim sims[MAX_SIMS];int nsims,player;
Camera cam;
int world_view_lvl,on_board,veh_on,veh_wph,board_lift,items_veh_open;
int gfx_frame_prims,gfx_prof[8],gfx_profn[8],gfx_last_cpu,crowd_render_hb=80;
static int epoch,starting_epoch,visibility_checks,traffic_checks,citizen_checks;
static int failures;

static void require_epoch(const char *phase){
    if(epoch!=starting_epoch+1){
        fprintf(stderr,"scene frame FAIL: %s ran before the scene began its cache epoch\n",phase);failures++;
    }
}
void crowd_frame(void){epoch++;}
void gfx_set_reserve(int bytes){(void)bytes;}
int gfx_visible(int x,int y,int z,int radius){
    (void)x;(void)y;(void)z;(void)radius;
    require_epoch("household visibility");visibility_checks++;return 0;
}
int world_gh(int x,int z){(void)x;(void)z;return 0;}
void traffic_draw(void){require_epoch("traffic drawing");traffic_checks++;}
void citizens_draw(void){require_epoch("citizen drawing");citizen_checks++;}

static void unexpected_path(void){fputs("Unexpected model/GPU path in scene scheduling fixture\n",stderr);abort();}
/* Correct prototypes come from production headers. These paths are never
 * reached by an empty/culled scene; calling one is an immediate failure. */
#define UNREACHED(name) __typeof__(name) name __attribute__((alias("unexpected_path")))
UNREACHED(voxel_draw);UNREACHED(voxel_draw_covers);UNREACHED(voxel_draw_lod);UNREACHED(voxel_lod_build);
UNREACHED(voxel_corners);UNREACHED(voxel_lie_ease);UNREACHED(crowd_sprite_of);UNREACHED(crowd_sprite_score_of);
UNREACHED(veh_colour);UNREACHED(veh_seat);UNREACHED(items_draw_vehicle);UNREACHED(items_height);UNREACHED(items_foot);
UNREACHED(world_at);UNREACHED(world_item_facing);UNREACHED(skate_pose);UNREACHED(skate_board);UNREACHED(skate_board_up);
UNREACHED(skate_bailing);UNREACHED(skate_body_yaw);UNREACHED(items_draw_board);UNREACHED(isin);
UNREACHED(gfx_shadow);UNREACHED(gfx_set_object);UNREACHED(gfx_tri_f);UNREACHED(gfx_quad_f);UNREACHED(dc_hblanks);
#undef UNREACHED

int main(void){
    for(int scene=0;scene<4;scene++){
        nsims=scene;starting_epoch=epoch;
        for(int i=0;i<nsims;i++)sims[i].grump=1;
        draw_sims();
        if(epoch!=starting_epoch+1){fputs("scene frame FAIL: scene did not begin exactly one cache epoch\n",stderr);failures++;}
    }
    assert(visibility_checks==6&&traffic_checks==4&&citizen_checks==4);
    if(failures)return 1;
    puts("Scene cache frame begins before household, traffic and citizen submission, including empty scenes PASS");
    return 0;
}
