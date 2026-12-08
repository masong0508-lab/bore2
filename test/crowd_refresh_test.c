/* Execute the production citizen scheduler with one visible citizen. The
 * render backend reports whether it submitted an image; a failed submission
 * must leave the real scheduler's LOD fallback reachable. */
#include <assert.h>
#include "../src/citizens.c"

Sim sims[MAX_SIMS];int nsims,player,world_zone,gfx_last_cpu,gfx_min_vsyncs=2,crowd_render_hb=80;
int gfx_frame_prims,gfx_prof[8],gfx_profn[8],world_stream_want,world_stream_hb,atlas_defer;
Camera cam;u8 floorMap[MH][MW];
static int epoch_changes,refresh_attempts,sprite_submissions,lod_submissions,refresh_ok;

void crowd_frame(void){epoch_changes++;}
int crowd_capacity(void){return 8;}
int crowd_has(int id){assert(id==0);return 1;}
int crowd_need_h(int id,const VECTOR *p,const Gait *g){
    assert(id==0&&p->vx==4*TILE&&p->vz==-4*TILE&&g==&cits[0].gait);return 20;
}
int crowd_sprite_score(int id,const VECTOR *p,int yaw,const Gait *g){
    assert(id==0&&p->vx==4*TILE&&yaw==1024&&g==&cits[0].gait);return 100000;
}
int crowd_sprite(int id,const VECTOR *p,int yaw,const Gait *g,int render){
    assert(id==0&&p->vx==4*TILE&&p->vz==-4*TILE&&yaw==1024&&g==&cits[0].gait);
    refresh_attempts+=render;
    if(refresh_ok){sprite_submissions++;return 1;}
    return 0;
}
int gfx_hb(void){return 0;}
int dc_hblanks(void){return 0;}
int gfx_visible(int x,int y,int z,int r){assert(x==4*TILE&&z==-4*TILE);(void)y;(void)r;return 1;}
int world_gh(int x,int z){assert(x==4*TILE&&z==-4*TILE);return 0;}
void gfx_shadow(const VECTOR *p,int r){assert(p->vx==4*TILE&&p->vz==-4*TILE);(void)r;}
void voxel_draw_lod(const LodBore *l,const VECTOR *p,int yaw,const Gait *g){
    assert(l==&cits[0].lod&&p->vx==4*TILE&&p->vz==-4*TILE&&yaw==1024&&g==&cits[0].gait);lod_submissions++;
}

static void unexpected_path(void){fputs("Unexpected build/live-model path in citizen refresh fixture\n",stderr);abort();}
#define UNREACHED(name) __typeof__(name) name __attribute__((alias("unexpected_path")))
UNREACHED(persona_of);UNREACHED(persona_town_dna);UNREACHED(pop_custom_look);UNREACHED(pop_first);UNREACHED(pop_fam_of);UNREACHED(pop_surname);
UNREACHED(look_fix);UNREACHED(look_build);UNREACHED(look_seed);UNREACHED(look_random);UNREACHED(look_theme_named);UNREACHED(look_theme);
UNREACHED(look_first_gen);UNREACHED(look_last_gen);UNREACHED(look_last_name);UNREACHED(crowd_temp_bore);UNREACHED(crowd_faces);UNREACHED(crowd_store);
UNREACHED(voxel_lod_build);UNREACHED(VSync);UNREACHED(items_height);UNREACHED(crowd_draw_live);
#undef UNREACHED

int main(int argc,char **argv){
    refresh_ok=argc>1&&!strcmp(argv[1],"success");
    world_zone=ZONE_CITY;memset(floorMap,FL_GRASS,sizeof floorMap);cit_pend=-1;
    cits[0].zone=ZONE_CITY;cits[0].built=1;cits[0].x=4*TILE;cits[0].z=-4*TILE;cits[0].yaw=1024;
    citizens_draw();
    printf("Citizen refresh %s: attempts=%d sprites=%d lod=%d epoch_changes=%d visible=%d\n",
           refresh_ok?"success":"failure",refresh_attempts,sprite_submissions,lod_submissions,epoch_changes,cit_n_vis);
    return refresh_attempts!=1||sprite_submissions!=(refresh_ok?1:0)||lod_submissions!=(refresh_ok?0:1)||epoch_changes!=0||cit_n_vis!=1;
}
