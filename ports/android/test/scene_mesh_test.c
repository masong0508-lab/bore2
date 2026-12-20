#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "bigmap.h"
#include "world_bridge.h"
#include "scene_mesh.h"
#include "window_math.h"
#include "house_shape.h"
#include "park_plan.h"

/* Identify each tree by its unshaded trunk cap in world coordinates. Counts
 * alone could pass with the wrong tree moved to a different part of the lot. */
static float tree_cap(const BoreMesh *m,int cx,int cy,int tx,int ty){
    float x=tx+.5f-(cx*BM_BLK+BM_BLK/2),z=ty+.5f-(cy*BM_BLK+BM_BLK/2);
    float height=INFINITY;int caps=0;
    for(int i=0;i<m->count;i+=3){
        const float *p=m->v+i*6;int match=1;
        for(int j=0;j<3;j++){
            const float *v=p+j*6;
            if(fabsf(v[0]-x)>.13f||fabsf(v[2]-z)>.13f||v[1]!=p[1]||
               v[3]!=103/255.f||v[4]!=81/255.f||v[5]!=62/255.f)match=0;
        }
        if(match){height=p[1];caps++;}
    }
    return caps==2?height:INFINITY;
}
static void tree_continuity(int bx,int by){
    BInfo b;LotPlan p={0};BoreTrail trail;bm_block(bx,by,&b);
    bm_lot_plan(bx,by,&b,&p);bm_trail_plan(bx,by,&b,&trail);
    int tx[11],ty[11],count=0;
    if(b.lot==LOT_PARK){
        int north=bm_gen>=7&&!(b.road&BR_MEGA)&&p.face==LF_NORTH;
        while(count<11&&park_tree_at(b.h,0,north,count,&tx[count],&ty[count])){
            tx[count]+=BM_LOT0;ty[count]+=BM_LOT0;count++;
        }
        assert(count>4);
    }else{
        assert(b.lot==LOT_WILD&&b.terrain==BT_FOREST);
        int x=7+(b.h&3u),y=7+((b.h>>2)&3u);
        const int X[]={x,x+4,x+4},Y[]={y,y+4,y};
        for(int i=0;i<3;i++)if(!bore_trail_cell(&trail,X[i],Y[i])){tx[count]=X[i];ty[count++]=Y[i];}
        assert(count==3);
    }
    int walk[BORE_ANDROID_WALK_FIELDS];
    assert(bore_android_walk_mask(bx,by,walk,BORE_ANDROID_WALK_FIELDS));
    BoreMesh near,far;
    assert(bore_scene_build(bx,by,4,&near));
    assert(bore_scene_build(bx+3,by,4,&far));
    for(int i=0;i<count;i++){
        assert(!walk[(BM_BLK+ty[i])*54+BM_BLK+tx[i]]);
        float a=tree_cap(&near,bx,by,bx*BM_BLK+tx[i],by*BM_BLK+ty[i]);
        float b0=tree_cap(&far,bx+3,by,bx*BM_BLK+tx[i],by*BM_BLK+ty[i]);
        if(!isfinite(a)||a!=b0){
            fprintf(stderr,"Tree continuity failed: generation %d block %d,%d tree %d cell %d,%d near %f far %f\n",bm_gen,bx,by,i,tx[i],ty[i],a,b0);
            abort();
        }
    }
    printf("Generation %d block %d,%d: %d physical trees retain identity and ground height after recentering\n",bm_gen,bx,by,count);
    bore_scene_free(&near);bore_scene_free(&far);
}
// Sample the highest actual rendered triangle. A raised horizontal slab
// would pass a simple vertex-height bound; the centre and eaves must differ.
static float skyline_at(const BoreMesh *mesh,float x,float z){
    float high=-INFINITY;
    for(int i=0;i<mesh->count;i+=3){
        const float *a=mesh->v+6*i,*b=a+6,*c=b+6;
        float u=b[0]-a[0],v=b[2]-a[2],U=c[0]-a[0],V=c[2]-a[2],det=u*V-v*U;
        if(fabsf(det)<1e-6f)continue;
        float p=((x-a[0])*V-(z-a[2])*U)/det,q=(u*(z-a[2])-v*(x-a[0]))/det;
        if(p>=-.00001f&&q>=-.00001f&&p+q<=1.00001f)
            high=fmaxf(high,a[1]+p*(b[1]-a[1])+q*(c[1]-a[1]));
    }
    return high;
}
static int check_roofs(const BoreMesh *m,int cx,int cz){
    int venues=0;
    for(int j=-3;j<=3;j++)for(int i=-3;i<=3;i++){
        BInfo b;LotPlan p;u8 f[5];bm_block(cx+i,cz+j,&b);
        if(!bm_lot_foot(cx+i,cz+j,&b,f,&p))continue;
        int ox=i*BM_BLK-BM_BLK/2,oz=j*BM_BLK-BM_BLK/2;
        int X=ox+(f[4]?p.x0:f[0]),Z=oz+(f[4]?p.y0:f[1]);
        int w=ox+(f[4]&&p.type!=HT_TERRACE?p.x1:f[2])+1-X;
        int d=oz+(f[4]?p.y1:f[3])+1-Z;
        float edge=skyline_at(m,X+.125f,Z+.125f);
        float ridge=skyline_at(m,X+w*.5f,Z+d*.5f);
        assert(isfinite(edge)&&isfinite(ridge)&&ridge>edge+.45f);
        if(f[4]&&p.type==HT_L&&p.wx1){
            int lo=p.wx0<p.x0?p.wx0:p.x1+1,hi=p.wx0<p.x0?p.x0:p.wx1+1;
            float wing=skyline_at(m,ox+(lo+hi)*.5f,oz+(p.wy0+p.wy1+1)*.5f);
            assert(wing>skyline_at(m,ox+lo+.125f,oz+p.wy0+.125f)+.25f);
        }
        venues+=!f[4];
    }
    return venues;
}
int main(void){
    BoreMesh a,b;
    assert(!bore_scene_build(512,512,0,&a)&&!a.v);
    assert(!bore_scene_build(512,512,5,&a)&&!a.v);
    const unsigned seeds[]={1234,9821,34567};unsigned shapes=0, material_coverage=0;
    for(int s=0;s<3;s++){
        uint32_t center=bore_android_init(seeds[s]);
        int x=bore_window_center(center&65535,4,BM_N),z=bore_window_center(center>>16,4,BM_N);
        const Settle *capital=bm_set(bm_capital());
        if(capital)for(int bz=capital->y-capital->r;bz<=capital->y+capital->r;bz++)
          for(int bx=capital->x-capital->r;bx<=capital->x+capital->r;bx++){
            if(bx<0||bz<0||bx>=BM_N||bz>=BM_N)continue;
            BInfo lot;LotPlan plan;u8 ft[5];bm_block(bx,bz,&lot);
            if(!bm_lot_foot(bx,bz,&lot,ft,&plan)||!ft[4]||plan.type!=HT_L||!plan.wx1)continue;
            HouseShapeRect outer={ft[0],ft[1],ft[2]+1,ft[3]+1},body={plan.x0,plan.y0,plan.x1+1,plan.y1+1},
                wing={plan.wx0,plan.wy0,plan.wx1+1,plan.wy1+1},bb,ww;
            if(wing.x0<body.x0)wing.x1=body.x0;else wing.x0=body.x1;
            int code=house_shape_encode(outer,body,wing);
            assert(code>0&&house_shape_decode(outer,code,&bb,&ww));
            assert(house_shape_equal(body,bb)&&house_shape_equal(wing,ww));shapes++;
          }
        assert(bore_scene_build(x,z,4,&a));
        assert(a.count>10000&&a.count<=BORE_SCENE_MAX_VERTICES&&a.count%3==0);
        assert(check_roofs(&a,x,z)>0);
        unsigned materials=0;
        for(int i=0;i<a.count/3;i++){
            assert(a.surface[i]<=BMAT_PAINT);
            materials|=1u<<a.surface[i];
        }
        assert(materials&1u); // surfaces without a building texture
        for(unsigned first=1;first<=7;first+=2)assert(materials&(3u<<first));
        material_coverage|=materials;
        unsigned side=9u*BM_BLK+1u;
        assert(a.height_samples==side*side);
        assert(a.height_samples+a.border_hits==81u*(BM_BLK+1)*(BM_BLK+1));
        assert(a.hill_reads==144u);
        assert(a.height_hits>1000&&a.roof_sections>0&&a.roof_tiles>8*a.roof_sections);
        float lo=1e9f,hi=-1e9f;int walls=0;
        for(int i=0;i<a.count;i++){
            float *p=a.v+i*6;
            for(int j=0;j<6;j++)assert(isfinite(p[j]));
            // A boundary tree canopy may extend slightly beyond its terrain window.
            assert(fabsf(p[0])<=82.0f&&fabsf(p[2])<=82.0f);
            for(int j=3;j<6;j++)assert(p[j]>=0&&p[j]<=1);
            lo=fminf(lo,p[1]);hi=fmaxf(hi,p[1]);
            if(i%3==0){
                const float *q=p+6,*r=p+12;
                if((fabsf(p[0]-q[0])<.0001f&&fabsf(p[0]-r[0])<.0001f)||
                   (fabsf(p[2]-q[2])<.0001f&&fabsf(p[2]-r[2])<.0001f))walls++;
            }
        }
        assert(hi-lo>1.5f&&walls>0);
        assert(bore_scene_build(x,z,4,&b)&&a.count==b.count);
        assert(!memcmp(a.surface,b.surface,(size_t)a.count/3));
        assert(!memcmp(a.v,b.v,(size_t)a.count*6*sizeof(float)));
        printf("seed %u: %d vertices, %d vertical triangles, height %.2f..%.2f\n",seeds[s],a.count,walls,lo,hi);
        assert(a.height_samples==b.height_samples&&a.height_hits==b.height_hits&&a.roof_sections==b.roof_sections&&a.roof_tiles==b.roof_tiles&&a.border_hits==b.border_hits);
        printf("terrain samples %u; shared boundary hits %u; reused height lookups %u; roof sections %u covering %u tiles; generator hill reads %u\n",a.height_samples,a.border_hits,a.height_hits,a.roof_sections,a.roof_tiles,a.hill_reads);
        bore_scene_free(&a);bore_scene_free(&b);
    }
    assert((material_coverage&0x1ffu)==0x1ffu); // both orientations for every material across the three neighborhoods
    for(int tag=BMAT_LAWN;tag<=BMAT_PAINT;tag++)
        if(tag!=BMAT_WATER)assert(material_coverage&(1u<<tag));
    assert(shapes>0);printf("Verified packed skyline shape against %u actual generated L homes\n",shapes);
    assert(bore_scene_build(-500,2000,4,&a)&&a.count>0&&a.hill_reads==144u);
    assert(memchr(a.surface,BMAT_WATER,(size_t)a.count/3));
    bore_scene_free(&a);
    assert(bore_scene_build(512,512,1,&a)&&a.count>0&&a.hill_reads==36u);
    assert(a.height_samples==(3u*BM_BLK+1)*(3u*BM_BLK+1));
    assert(a.height_samples+a.border_hits==9u*(BM_BLK+1)*(BM_BLK+1));
    bore_scene_free(&a);
    for(int gen=8;gen<=BM_GEN_CURRENT;gen++){
        bore_android_init_gen(1234,gen);
        tree_continuity(497,427); /* Real generated park with more than four trees. */
        tree_continuity(493,434); /* Real generated forest with three clear tree cells. */
    }
    puts("Native 3D mesh: deterministic, bounded, finite, volumetric");
    return 0;
}
