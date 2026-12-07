#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bigmap.h"
#include "scene_mesh.h"
#include "world_bridge.h"

/* Real native mesh/mask fixtures, including edited land at the outermost
 * valid blocks. The ordinary generated shore need not reach every edge. */
static const int cases[][4]={
    {0,512,1,512},{1023,512,1022,512},{512,0,512,1},{512,1023,512,1022},
    {0,0,1,1},{1023,0,1022,1},{0,1023,1,1022},{1023,1023,1022,1022}
};
static int sample(const BoreMesh *m,float x,float z,float *height,float *green,float *blue){
    int found=0;*height=INFINITY;
    for(int i=0;i<m->count;i+=3){
        const float *a=m->v+i*6,*b=a+6,*c=a+12;
        float ux=b[0]-a[0],uz=b[2]-a[2],vx=c[0]-a[0],vz=c[2]-a[2],det=ux*vz-uz*vx;
        if(fabsf(det)<1e-6f)continue;
        float u=((x-a[0])*vz-(z-a[2])*vx)/det,v=(ux*(z-a[2])-uz*(x-a[0]))/det;
        if(u<-.0001f||v<-.0001f||u+v>1.0001f)continue;
        float y=a[1]+u*(b[1]-a[1])+v*(c[1]-a[1]);
        if(y<*height){*height=y;*green=a[4];*blue=a[5];found=1;}
    }
    return found;
}
static void put32(FILE *out,uint32_t value){
    unsigned char b[4]={(unsigned char)(value>>24),(unsigned char)(value>>16),(unsigned char)(value>>8),(unsigned char)value};
    assert(fwrite(b,1,4,out)==4);
}
static void boundary(int gen,const int fixture[4],FILE *out){
    int lifeX=fixture[0],lifeY=fixture[1],cx=fixture[2],cy=fixture[3];
    bore_android_init_gen(1234,gen);
    for(int y=cy-1;y<=cy+1;y++)for(int x=cx-1;x<=cx+1;x++){
        assert(bm_ovr_set(x,y,BO_GROUND,BT_GRASS));
        assert(bm_ovr_set(x,y,BO_LOT,LOT_EMPTY));
        assert(bm_ovr_set(x,y,BO_ROAD,0));
    }
    int mask[BORE_ANDROID_WALK_FIELDS],heights[BORE_ANDROID_WALK_FIELDS];
    assert(bore_android_walk_mask(cx,cy,mask,BORE_ANDROID_WALK_FIELDS));
    assert(bore_android_walk_heights(cx,cy,heights,BORE_ANDROID_WALK_FIELDS));
    BoreMesh mesh;assert(bore_scene_build(cx,cy,4,&mesh));
    for(int y=2;y<54;y+=6)for(int x=2;x<54;x+=6){
        float h=INFINITY,g=NAN,b=NAN;int at=y*54+x;
        assert(mask[at]==1);
        if(!sample(&mesh,x-26.5f,y-26.5f,&h,&g,&b)||g<=b||fabsf(h-heights[at]/256.f)>.003f){
            fprintf(stderr,"Boundary scene/mask disagreement: gen %d life %d,%d requested origin %d,%d tile %d,%d rendered h=%f g=%f b=%f native h=%f\n",
                gen,lifeX,lifeY,cx,cy,(cx-1)*18+x,(cy-1)*18+y,h,g,b,heights[at]/256.f);
            abort();
        }
    }
    int padding=0;
    for(int y=-4;y<=4;y++)for(int x=-4;x<=4;x++){
        float h,g,b;assert(sample(&mesh,x*18.f,y*18.f,&h,&g,&b));
        if(cx+x<0||cy+y<0||cx+x>=1024||cy+y>=1024){assert(h==0&&b>g);padding++;}
    }
    assert(padding>0&&mesh.count<=BORE_SCENE_MAX_VERTICES);
    for(int i=0;i<mesh.count*6;i++)assert(isfinite(mesh.v[i]));
    if(out){
        put32(out,(uint32_t)gen);
        for(int i=0;i<4;i++)put32(out,(uint32_t)fixture[i]);
        for(int i=0;i<BORE_ANDROID_WALK_FIELDS;i++)put32(out,(uint32_t)mask[i]);
        for(int i=0;i<BORE_ANDROID_WALK_FIELDS;i++)put32(out,(uint32_t)heights[i]);
        put32(out,(uint32_t)(mesh.count*6));
        for(int i=0;i<mesh.count*6;i++){uint32_t bits;memcpy(&bits,&mesh.v[i],4);put32(out,bits);}
    }
    printf("Generation %d boundary %d,%d: native mesh and walk mask share origin %d,%d; %d ocean blocks pad the bounded scene\n",gen,lifeX,lifeY,cx,cy,padding);
    bore_scene_free(&mesh);
}
int main(int argc,char **argv){
    FILE *out=argc>1?fopen(argv[1],"wb"):NULL;
    assert(argc<=2&&(argc==1||out));
    if(out){put32(out,0x42454447u);put32(out,16);}
    for(int gen=8;gen<=9;gen++)for(unsigned i=0;i<sizeof cases/sizeof cases[0];i++)boundary(gen,cases[i],out);
    if(out)assert(!fclose(out));
    puts("Native scene boundary coordinates, mask/ground agreement and ocean padding PASS");
    return 0;
}
