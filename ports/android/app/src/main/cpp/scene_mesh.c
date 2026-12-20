#include "scene_mesh.h"
#include "mesh_footprint.h"
#include "roof_profile.h"
#include "venue_footprint.h"
#include "scene_surface.h"
#include "park_plan.h"
#include "parcel_plan.h"
#include "bigmap.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>
extern void bm_hill_center(int bx,int by);

typedef struct {float x,y,z;} Point;
typedef struct {float r,g,b;} Color;
#define HILL_SIDE (2*BORE_SCENE_RADIUS+4)
typedef struct {
    BoreMesh *m; unsigned char surface; int ox,oz,bx,bz,hx,hz,hn,patch_x,patch_z,patch_valid;
    BoreLandPatch patch;
    float ground[BM_BLK+1][BM_BLK+1];
    // Rolling bottom boundary of the preceding block row; the right edge
    // of ground itself supplies the next block's left edge.
    float border[(2*BORE_SCENE_RADIUS+1)*BM_BLK+1];
    // The world generator's block-center samples already encode a town
    // pad flag. Cache the small halo once for all interpolated corners.
    u16 hills[HILL_SIDE][HILL_SIDE];
} Scene;
static Point P(float x,float y,float z){return (Point){x,y,z};}
static Color C(unsigned c){return (Color){((c>>16)&255)/255.f,((c>>8)&255)/255.f,(c&255)/255.f};}
static Color lit(Color c,float s){return (Color){fminf(1,c.r*s),fminf(1,c.g*s),fminf(1,c.b*s)};}
static int reserve(BoreMesh *m,int n){
    if(m->failed||n>BORE_SCENE_MAX_VERTICES-m->count){m->failed=1;return 0;}
    if(m->count+n<=m->capacity)return 1;
    int cap=m->capacity?m->capacity:4096;
    while(cap<m->count+n)cap=cap>BORE_SCENE_MAX_VERTICES/2?BORE_SCENE_MAX_VERTICES:cap*2;
    float *p=realloc(m->v,(size_t)cap*6*sizeof(float));
    if(!p){m->failed=1;return 0;}
    m->v=p;
    unsigned char *materials=realloc(m->surface,(size_t)(cap+2)/3);
    if(!materials){m->failed=1;return 0;}
    m->surface=materials;m->capacity=cap;return 1;
}
static void vertex(float **dst,const Scene *s,Point p,Color k){
    float *v=*dst;
    v[0]=p.x-s->ox;v[1]=p.y;v[2]=p.z-s->oz;
    v[3]=k.r;v[4]=k.g;v[5]=k.b;*dst=v+6;
}
static void triangle(Scene *s,Point a,Point b,Point c,Color ca,Color cb,Color cc){
    if(!reserve(s->m,3))return;
    float *v=s->m->v+s->m->count*6;
    vertex(&v,s,a,ca);vertex(&v,s,b,cb);vertex(&v,s,c,cc);
    s->m->surface[s->m->count/3]=s->surface;
    s->m->count+=3;
}
static void tri(Scene *s,Point a,Point b,Point c,Color k){triangle(s,a,b,c,k,k,k);}
static void quad(Scene *s,Point a,Point b,Point c,Point d,Color k){tri(s,a,b,c,k);tri(s,a,c,d,k);}
static float shade(Point a,Point b,Point c){
    float x=b.x-a.x,y=b.y-a.y,z=b.z-a.z,X=c.x-a.x,Y=c.y-a.y,Z=c.z-a.z;
    float nx=y*Z-z*Y,ny=z*X-x*Z,nz=x*Y-y*X;
    if(ny<0){nx=-nx;ny=-ny;nz=-nz;}
    float len=sqrtf(nx*nx+ny*ny+nz*nz);
    return len>0?.72f+.28f*fmaxf(0,(-.42f*nx+.83f*ny-.36f*nz)/len):1;
}
static void slope(Scene*s,Point a,Point b,Point c,Point d,Color k){
    tri(s,a,b,c,lit(k,shade(a,b,c)));tri(s,a,c,d,lit(k,shade(a,c,d)));
}
static void scene_hills(Scene*s,int cx,int cy,int radius){
    s->hx=cx-radius-1;s->hz=cy-radius-1;s->hn=2*radius+4;
    for(int z=0;z<s->hn;z++)for(int x=0;x<s->hn;x++){
        int town=0,h=bm_hill_t(s->hx+x,s->hz+z,&town);
        s->hills[z][x]=(u16)(h|(town?0x8000:0));s->m->hill_reads++;
    }
}
static int scene_hill(Scene*s,int bx,int bz,int*town){
    int x=bx-s->hx,z=bz-s->hz;
    if((unsigned)x>=(unsigned)s->hn||(unsigned)z>=(unsigned)s->hn){
        s->m->hill_reads++;return bm_hill_t(bx,bz,town);
    }
    u16 packed=s->hills[z][x];int h=packed&0x7fff;
    if(town)*town=packed>>15;
#ifdef BORE_MESH_VERIFY_HILL_CACHE
    // Host-only equivalence assertion; production avoids the extra call.
    int check_town=0,check_h=bm_hill_t(bx,bz,&check_town);
    if(check_h!=h||check_town!=(packed>>15))abort();
#endif
    return h;
}
// Single world-coordinate height function: all adjacent blocks use the very
// same corner values. Town lots are level pads, street strips blend them.
// This follows world.c gh_raw0 rather than inventing a second elevation map.
static float height_raw(Scene*s,int ax,int az){
    s->m->height_samples++;
    // The bounded scene may include ocean beyond the finite world. Keep its
    // height consistent with bm_ground_corner instead of dividing negative
    // tile coordinates into a different in-world interpolation patch.
    if(ax<0||az<0||ax>BM_N*BM_BLK||az>BM_N*BM_BLK)return 0;
    int bx=ax/BM_BLK,bz=az/BM_BLK,lx=ax%BM_BLK,lz=az%BM_BLK;
    if(bx==BM_N){bx--;lx=BM_BLK;}
    if(bz==BM_N){bz--;lz=BM_BLK;}
    if(!s->patch_valid||bx!=s->patch_x||bz!=s->patch_z){
        uint16_t h[9];
        for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
            int pad=0,z=scene_hill(s,bx+i,bz+j,&pad);
            h[(j+1)*3+i+1]=(uint16_t)(z|(pad?BORE_LAND_PAD:0));
        }
        bore_land_build(&s->patch,h);s->patch_valid=1;s->patch_x=bx;s->patch_z=bz;
    }
    return bore_land_sample(&s->patch,lx,lz)/(float)TILE;
}
static float height_at(Scene*s,int x,int z){
    int dx=x-s->bx,dz=z-s->bz;
    if((unsigned)dx<=BM_BLK&&(unsigned)dz<=BM_BLK){
        s->m->height_hits++;return s->ground[dz][dx];
    }
    return height_raw(s,x,z);
}
static void flat(Scene*s,float x,float z,float X,float Z,float y,Color c){
    quad(s,P(x,y,z),P(X,y,z),P(X,y,Z),P(x,y,Z),c);
}
static void band(Scene *s,Point a,Point b,Point c,Point d,Color lower,Color upper){
    triangle(s,a,b,c,lower,lower,upper);
    triangle(s,a,c,d,lower,upper,upper);
}
static void box(Scene*s,float x,float z,float X,float Z,float base,float top,Color c){
    Point corners[]={P(x,base,z),P(X,base,z),P(X,base,Z),P(x,base,Z)};
    static const float light[]={.82f,.67f,.92f,.78f};
    for(int i=0;i<4;i++){
        Point a=corners[i],b=corners[(i+1)%4];
        Color face=lit(c,light[i]);
        band(s,a,b,P(b.x,top,b.z),P(a.x,top,a.z),lit(face,.80f),face);
    }
    flat(s,x,z,X,Z,top,c);
}
static void tree(Scene*s,int x,int z,unsigned seed){
    float h=(height_at(s,x,z)+height_at(s,x+1,z+1))*.5f;
    float X=x+.5f,Z=z+.5f,base=h+.95f;
    box(s,X-.12f,Z-.12f,X+.12f,Z+.12f,h,base,C(0x67513e));
    unsigned shape=seed^(unsigned)x*2654435761u^(unsigned)z*2246822519u;
    int pine=(shape&3)==0;
    float r=.78f+((shape>>2)&3)*.09f,lean=((int)((shape>>4)&3)-1)*.06f;
    Color leaf=C(pine?0x476e58:(shape&64)?0x679051:0x537f50);
    static const float dx[]={1,.5f,-.5f,-1,-.5f,.5f};
    static const float dz[]={0,.866f,.866f,0,-.866f,-.866f};
    static const float side[]={.84f,1.f,1.04f,.95f,.80f,.74f};
    Point low[6],mid[6],high[6];
    for(int i=0;i<6;i++){
        float radius=r*(1.f-.045f*((shape>>(i+5))&3));
        low[i]=P(X+dx[i]*radius*(pine?1.f:.68f),base-.12f,Z+dz[i]*radius*(pine?1.f:.68f));
        mid[i]=P(X+dx[i]*radius*(pine?.52f:1.f),base+.56f,Z+dz[i]*radius*(pine?.52f:1.f));
        high[i]=P(X+lean+dx[i]*radius*(pine?.67f:.68f),base+(pine?.58f:1.22f),Z+dz[i]*radius*(pine?.67f:.68f));
    }
    Point tip=P(X+lean,base+(pine?2.03f:1.52f),Z);
    Point underside=P(X,base-.26f,Z);
    s->surface=BMAT_CANOPY;
    for(int i=0;i<6;i++){
        int j=(i+1)%6;
        Color light=lit(leaf,side[i]);
        tri(s,underside,low[j],low[i],lit(light,.61f));
        band(s,low[i],low[j],mid[j],mid[i],lit(light,.72f),light);
        band(s,mid[i],mid[j],high[j],high[i],lit(light,pine?.66f:1.f),lit(light,pine?.82f:1.06f));
        triangle(s,high[i],high[j],tip,light,light,lit(light,1.14f));
    }
    s->surface=BMAT_PLAIN;
}
static Color wallcolor(const LotPlan*p,int lot,unsigned hash){
    // The same six planned material averages as DS PWALL15/world.c.
    static const unsigned houses[]={0xa55a42,0xd6d6b5,0xd6b584,0x8c6b4a,0xcec6b5,0x736b63};
    static const unsigned other[]={0xe2d6be,0xb0604c,0xeceae2,0xd6be96,0xa0a0a4,0xb4c8d6,0xbaceaa,0xe2b4b4,0x788ca0};
    if(lot>=LOT_HOUSE&&lot<=LOT_TWO&&p->pal!=255)
        return C(houses[(p->pal*2u+p->wall)%6]);
    return C(other[lot==LOT_TOWER?8:(hash>>20)%8u]);
}
// Emit the four roof planes directly. Half-tile ridges remain sharp on odd
// footprints; adjoining sections meet at their wall line without overhang.
static Point between(Point a,Point b,float t){
    return P(a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t);
}
// Perimeter order is north, east, south, west. UV orientation follows the
// eave, so courses or metal seams turn with each face.
static void roof_planes(Scene *s,const Point rim[4],const Point ridge[4],Color tile,
                        Color wall,int roofMat,int wallMat){
    for(int k=0;k<4;k++){
        int n=(k+1)%4;
        Point a=rim[k],b=rim[n],c=ridge[n],d=ridge[k];
        int end=(k&1)?a.x==d.x:a.z==d.z;
        s->surface=(unsigned char)((end?wallMat:roofMat)+(k&1));
        Color col=end?lit(wall,(k&1)?.78f:.89f):lit(tile,shade(a,b,c));
        tri(s,a,b,c,col);
        if(c.x!=d.x||c.z!=d.z)tri(s,a,c,d,col);
    }
    s->surface=BMAT_PLAIN;
}
static void roof_rect(Point out[4],float l,float n,float r,float f,float y){
    out[0]=P(l,y,n);out[1]=P(r,y,n);out[2]=P(r,y,f);out[3]=P(l,y,f);
}
static void monitor_roof(Scene *s,const Point rim[4],Color roof,Color wall,int detail){
    float w=rim[1].x-rim[0].x,d=rim[3].z-rim[0].z,y=rim[0].y;
    int along=w>=d;
    // A warehouse monitor has shallow metal shoulders and a raised glazed
    // strip. The upper roof closes against the strip along all four edges.
    float ix=along?w*.13f:w*.29f,iz=along?d*.29f:d*.13f;
    float l=rim[0].x+ix,r=rim[1].x-ix,n=rim[0].z+iz,f=rim[3].z-iz;
    Point curb[4],cap[4],ridge[4];
    roof_rect(curb,l,n,r,f,y+.55f);
    roof_rect(cap,l,n,r,f,y+1.24f);
    roof_rect(ridge,along?l:(l+r)*.5f,along?(n+f)*.5f:n,
                    along?r:(l+r)*.5f,along?(n+f)*.5f:f,y+1.91f);
    roof_planes(s,rim,curb,roof,wall,BMAT_METAL,BMAT_BRICK);
    for(int k=0;k<4;k++){
        int j=(k+1)%4;
        Point a=curb[k],b=curb[j],A=cap[k],B=cap[j];
        Color frame=lit(roof,.66f);
        quad(s,a,b,B,A,frame);
        int bays=detail?(int)ceilf((fabsf(a.x-b.x)+fabsf(a.z-b.z))/1.55f):1;
        for(int i=0;i<bays;i++){
            Point g=between(a,b,(i+.045f)/bays),h=between(a,b,(i+.955f)/bays);
            const float ox=k==1?.012f:k==3?-.012f:0,oz=k==2?.012f:k==0?-.012f:0;
            g.x+=ox;h.x+=ox;g.z+=oz;h.z+=oz;
            band(s,P(g.x,g.y+.12f,g.z),P(h.x,h.y+.12f,h.z),
                 P(h.x,B.y-.09f,h.z),P(g.x,A.y-.09f,g.z),C(0x485e67),C(0x90afb5));
        }
    }
    roof_planes(s,cap,ridge,lit(roof,1.06f),wall,BMAT_METAL,BMAT_SIDING);
}
static Point dormer_point(int along,float center,float front,float across,float into,float y){
    return along?P(center+across,y,front-into):P(front-into,y,center+across);
}
static void dormer(Scene *s,int along,float center,float front,float y,float slope,
                   Color tile,Color wall,int roofMat,int wallMat){
    float sill=.62f,half=.68f,foot=y+sill*slope,ledge=foot+.52f,peak=ledge+.38f;
    // Where each horizontal dormer eave and ridge actually meets the main
    // pitch. The two cut lines define closed valleys with no buried back wall.
    float eaveEnd=sill+.52f/slope,ridgeEnd=sill+.90f/slope;
    Point l=dormer_point(along,center,front,-half,sill,foot);
    Point r=dormer_point(along,center,front,half,sill,foot);
    Point L=P(l.x,ledge,l.z),R=P(r.x,ledge,r.z);
    Point top=dormer_point(along,center,front,0,sill,peak);
    Point bl=dormer_point(along,center,front,-half,eaveEnd,ledge);
    Point br=dormer_point(along,center,front,half,eaveEnd,ledge);
    Point bt=dormer_point(along,center,front,0,ridgeEnd,peak);
    s->surface=(unsigned char)(wallMat+!along);
    quad(s,l,r,R,L,wall);tri(s,L,R,top,wall);
    s->surface=(unsigned char)(wallMat+along);
    tri(s,l,L,bl,lit(wall,.77f));tri(s,r,R,br,lit(wall,.88f));
    s->surface=(unsigned char)(roofMat+along);
    quad(s,L,bl,bt,top,lit(tile,.86f));quad(s,top,bt,br,R,lit(tile,1.04f));
    s->surface=BMAT_PLAIN;
    for(int pane=0;pane<2;pane++){
        float from=pane?.035f:-.47f,to=pane?.47f:-.035f;
        Point a=dormer_point(along,center,front,from,sill-.016f,foot+.09f);
        Point b=dormer_point(along,center,front,to,sill-.016f,foot+.09f);
        band(s,a,b,P(b.x,ledge-.05f,b.z),P(a.x,ledge-.05f,a.z),C(0x365360),C(0x88a6ac));
    }
}
static void roof_section(Scene *s,int x0,int z0,int x1,int z1,float y,
                         int style,float pitch,Color tile,Color plaster,int join,int detail,
                         int roofMat,int wallMat,int monitor,int dormers){
    float left=x0-(join==1?0.f:.16f),right=x1+(join==2?0.f:.16f);
    float near=z0-.16f,far=z1+.16f,width=right-left,depth=far-near;
    int along=style!=3&&width>=depth;
    float run=(style==3?width:fminf(width,depth))*.5f;
    float rise=fminf(run,3.15f)*pitch;
    float rx=along?(style==0?run*.5f:0.f):run;
    float rz=along?run:(style==0?run*.5f:0.f);
    float cx=(left+right)*.5f,cz=(near+far)*.5f,top=y+.13f+rise;
    Point foot[4],rim[4],walltop[4],ridge[4];
    roof_rect(foot,left,near,right,far,y);
    roof_rect(rim,left,near,right,far,y+.13f);
    roof_rect(walltop,x0,z0,x1,z1,y);
    roof_rect(ridge,along?left+rx:cx,along?cz:near+rz,
                    along?right-rx:cx,along?cz:far-rz,top);
    for(int k=0;k<4;k++)if((k&1)==0 || (k==1?join!=2:join!=1)){
        int n=(k+1)%4;
        quad(s,walltop[k],walltop[n],foot[n],foot[k],lit(plaster,.62f));
        quad(s,foot[k],foot[n],rim[n],rim[k],lit(plaster,.86f));
    }
    if(monitor)monitor_roof(s,rim,tile,plaster,detail);
    else{
        roof_planes(s,rim,ridge,tile,plaster,roofMat,wallMat);
        if(detail){
            Point a=ridge[0],b=ridge[2];
            float dx=along?0:.075f,dz=along?.075f:0,lip=top-.075f*rise/run+.009f;
            Point A=P(a.x,top+.035f,a.z),B=P(b.x,top+.035f,b.z);
            quad(s,P(a.x-dx,lip,a.z-dz),P(b.x-dx,lip,b.z-dz),B,A,lit(tile,.74f));
            quad(s,A,B,P(b.x+dx,lip,b.z+dz),P(a.x+dx,lip,a.z+dz),lit(tile,.96f));
        }
        if(dormers && rise*(1.f-.62f/run)>.99f){
            float length=along?width:depth,center=along?cx:cz;
            int pair=length>=9.5f;
            for(int i=0;i<=pair;i++)
                dormer(s,along,center+(pair?(i?.20f:-.20f)*length:0),along?far:right,
                       rim[0].y,rise/run,tile,plaster,roofMat,wallMat);
        }
    }
    s->m->roof_sections++;s->m->roof_tiles+=(unsigned)((x1-x0)*(z1-z0));
}
static void facade_patch(Scene *s,float ax,float az,float bx,float bz,float from,float to,
                         float lo,float hi,int dx,int dz,float depth,Color c){
    float x=ax+(bx-ax)*from+dx*depth,z=az+(bz-az)*from+dz*depth;
    float X=ax+(bx-ax)*to+dx*depth,Z=az+(bz-az)*to+dz*depth;
    quad(s,P(x,lo,z),P(X,lo,Z),P(X,hi,Z),P(x,hi,z),c);
}
// Wall tiles have real edge positions; the common wall of a wing is omitted.
static void wall(Scene*s,const LotPlan*p,int ix,int iz,int x,int z,int dx,int dz,float base,int floors,Color c,int home,int detail,int venueFront,int wallMat){
    int ax=ix+(dx>0),az=iz+(dz>0),bx=ax+(dz!=0),bz=az+(dx!=0);
    float A=x+ax,B=z+az,X=x+bx,Z=z+bz;
    float f1=height_at(s,x+ax,z+az),f2=height_at(s,x+bx,z+bz);
    Color k=lit(c,dx<0?.82f:dx>0?.70f:dz<0?.86f:1.f);
    if(base>f1+.02f||base>f2+.02f)
        quad(s,P(A,fminf(f1,base),B),P(X,fminf(f2,base),Z),P(X,base,Z),P(A,base,B),lit(c,.55f));
    s->surface=(unsigned char)(wallMat+(dx!=0));
    band(s,P(A,base,B),P(X,base,Z),P(X,base+2.f*floors,Z),P(A,base+2.f*floors,B),lit(k,.78f),lit(k,1.04f));
    s->surface=BMAT_PLAIN;
    int door=(home&&dz&&iz==p->dy&&(ix==p->dx||(p->d2x&&ix==p->d2x)))||(!home&&venueFront&&dz==venueFront&&iz==p->dy&&ix==p->dx);
    if(!detail&&!door)return;
    // Frames are raised slightly from the solid wall, never coplanar.
    float off=.027f;
    A+=dx*off;X+=dx*off;B+=dz*off;Z+=dz*off;
    float a=A+(X-A)*.16f,b=B+(Z-B)*.16f,x1=A+(X-A)*.84f,z1=B+(Z-B)*.84f;
    for(int level=0;level<floors;level++){
        int isDoor=door&&level==0;
        if(!isDoor&&((ix+iz)&1))continue;
        float y=base+level*2.f,lo=y+(isDoor?.04f:.76f),hi=y+1.57f;
        Color frame=lit(C(isDoor?0xe0c8a5:0xf5e8d3),.85f);
        Color glass=lit(C(isDoor?(home?0x4a695f:0x395754):0x436777),.92f);
        quad(s,P(a,lo,b),P(x1,lo,z1),P(x1,hi,z1),P(a,hi,b),frame);
        // Stable world coordinates keep the same apartments lit after streaming.
        if(!isDoor){
            unsigned light=bm_hash(x+ix,z+iz,bm_seed()^(unsigned)level*0x9e3779b9u);
            s->surface=(light%5u<3u)?BMAT_LIT_GLASS:BMAT_GLASS;
        }
        facade_patch(s,a,b,x1,z1,.09f,.91f,lo+.07f,hi-.07f,dx,dz,.012f,glass);
        s->surface=BMAT_PLAIN;
        if(isDoor){
            facade_patch(s,a,b,x1,z1,.02f,.98f,lo-.02f,lo+.066f,dx,dz,.018f,lit(frame,.72f));
            if(detail){
                facade_patch(s,a,b,x1,z1,.22f,.78f,lo+.17f,lo+.65f,dx,dz,.020f,lit(glass,.76f));
                facade_patch(s,a,b,x1,z1,.22f,.78f,lo+.84f,hi-.22f,dx,dz,.020f,lit(glass,.79f));
                facade_patch(s,a,b,x1,z1,.68f,.83f,lo+.70f,lo+.755f,dx,dz,.030f,C(0xcba66f));
            }
        }else if(home&&detail){
            facade_patch(s,a,b,x1,z1,.47f,.53f,lo+.06f,hi-.06f,dx,dz,.020f,frame);
            facade_patch(s,a,b,x1,z1,.07f,.93f,(lo+hi)*.5f-.022f,(lo+hi)*.5f+.022f,dx,dz,.021f,frame);
            facade_patch(s,a,b,x1,z1,0.f,1.f,lo+.015f,lo+.068f,dx,dz,.030f,lit(frame,.82f));
        }
    }
}
static void building(Scene*s,const BInfo*b,int bx,int bz,int detail){
    LotPlan p;u8 f[5];if(!bm_lot_foot(bx,bz,b,f,&p))return;
    BoreFoot foot={f[0],f[1],f[2],f[3],0,0,0,0};
    if(f[4])foot=(BoreFoot){p.x0,p.y0,p.x1,p.y1,p.wx0,p.wy0,p.wx1,p.wy1};
    int x=bx*BM_BLK,z=bz*BM_BLK;
    int venueFront=0,doorX=0,doorY=0;
    if(!f[4]&&bore_venue_supported(b->lot)){venueFront=bore_venue_entry(&foot,p.face,&doorX,&doorY);if(venueFront){p.dx=(u8)doorX;p.dy=(u8)doorY;}}
    int floors=CLAMP(bm_storeys(b),1,6);
    unsigned dice=bm_hash(x+f[0],z+f[1],bm_seed()^0x500fu);
    int style=bore_generated_roof(dice,f[2]-f[0]+1,f[3]-f[1]+1,floors-1);
    unsigned roof_color=(dice>>4)%6;
    float pitch=(dice&(1u<<8))?.94f:.66f;
    if(f[4]){
        style=p.roof==RF_HIP||p.type==HT_MANSION?0:
            p.roof==RF_FRONT&&(p.type==HT_COMPACT||p.type==HT_BOX||p.type==HT_TWO)?3:1;
        roof_color=(p.pal+p.rcol*3u)%6;
        pitch=p.type>HT_RANCH?.94f:.66f;
    }
    // Each building is planted on one continuous foundation; the visible
    // outside skirt meets terrain even along sloped or irregular lots.
    float base=height_at(s,x+BM_LOT0,z+BM_LOT0);
    for(int iz=BM_LOT0;iz<BM_BLK;iz++)for(int ix=BM_LOT0;ix<BM_BLK;ix++)if(bore_foot_has(&foot,ix,iz)){
        base=fmaxf(base,height_at(s,x+ix,z+iz));base=fmaxf(base,height_at(s,x+ix+1,z+iz));
        base=fmaxf(base,height_at(s,x+ix,z+iz+1));base=fmaxf(base,height_at(s,x+ix+1,z+iz+1));
    }
    base+=.018f;float y=base+floors*2.f;
    static const unsigned roofs[]={0xad614b,0x536071,0x855e4a,0x58736d,0x47576c,0x9e8974};
    Color c=wallcolor(&p,b->lot,b->h),roof=C(roofs[roof_color]);
    int house=f[4],monitor=!house&&(floors>=3||b->lot==LOT_SHOP||b->lot==LOT_GYM||
        b->lot==LOT_ARCADE||b->lot==LOT_CONV||b->lot==LOT_GALLERY);
    int wallMat=house&&((p.pal*2u+p.wall)%6!=0)?BMAT_SIDING:BMAT_BRICK;
    int roofMat=!house&&(monitor||(dice&4u))?BMAT_METAL:BMAT_SLATE;
    if(monitor){
        static const unsigned metal[]={0x536872,0x6e7976,0x6d797e,0x586d6d};
        roof=C(metal[(dice>>4)&3u]);
    }
    if(!house)pitch*=.77f;
    int dormers=house&&p.type!=HT_RANCH;
    if(f[4] && p.wx1 && p.type!=HT_TERRACE){
        int west=p.wx0<p.x0;
        roof_section(s,x+p.x0,z+p.y0,x+p.x1+1,z+p.y1+1,y,style,pitch,roof,c,west?1:2,detail,roofMat,wallMat,0,dormers);
        roof_section(s,x+(west?p.wx0:p.x1+1),z+p.wy0,x+(west?p.x0:p.wx1+1),z+p.wy1+1,
                     y,1,pitch*.78f,roof,c,west?2:1,detail,roofMat,wallMat,0,0);
    }else roof_section(s,x+f[0],z+f[1],x+f[2]+1,z+f[3]+1,y,style,pitch,roof,c,0,detail,roofMat,wallMat,monitor,dormers);
    for(int iz=BM_LOT0;iz<BM_BLK;iz++)for(int ix=BM_LOT0;ix<BM_BLK;ix++)if(bore_foot_has(&foot,ix,iz)){
        if(bore_foot_edge(&foot,ix,iz,-1,0))wall(s,&p,ix,iz,x,z,-1,0,base,floors,c,f[4],detail,venueFront,wallMat);
        if(bore_foot_edge(&foot,ix,iz,1,0))wall(s,&p,ix,iz,x,z,1,0,base,floors,c,f[4],detail,venueFront,wallMat);
        if(bore_foot_edge(&foot,ix,iz,0,-1))wall(s,&p,ix,iz,x,z,0,-1,base,floors,c,f[4],detail,venueFront,wallMat);
        if(bore_foot_edge(&foot,ix,iz,0,1))wall(s,&p,ix,iz,x,z,0,1,base,floors,c,f[4],detail,venueFront,wallMat);
    }
    if(venueFront && detail){
        // A fabric canopy spans the entrance and its two display bays.
        int fabric=b->lot==LOT_SHOP||b->lot==LOT_DINER||b->lot==LOT_CAFE||
                   b->lot==LOT_RESTAURANT||b->lot==LOT_CONV||b->lot==LOT_ARCADE;
        float left=x+doorX-.85f,right=x+doorX+1.85f;
        float back=z+doorY+(venueFront>0)+venueFront*.035f;
        float front=back+venueFront*(fabric?.66f:.28f);
        Color cover=C(fabric?(b->lot==LOT_DINER||b->lot==LOT_RESTAURANT?0xb85640:0x34776c):0x586975);
        int panels=fabric?5:1;
        for(int i=0;i<panels;i++){
            float l=left+(right-left)*i/panels,r=left+(right-left)*(i+1)/panels;
            Color col=(fabric&&(i&1))?C(0xefdcb5):cover;
            Point a=P(l,base+1.88f,back),b0=P(r,base+1.88f,back);
            Point c0=P(r,base+1.70f,front),d=P(l,base+1.70f,front);
            quad(s,a,b0,c0,d,col);
            quad(s,d,c0,P(r,base+1.58f,front),P(l,base+1.58f,front),lit(col,.72f));
        }
    }

}
static void block(Scene*s,int bx,int bz,int detail){
    BInfo b;bm_block(bx,bz,&b);int x=bx*BM_BLK,z=bz*BM_BLK;
    BoreTrail trail;bm_trail_plan(bx,bz,&b,&trail);
    static const unsigned terrain[]={0x548a9d,0xdac5a0,0x7e9b68,0x537749,0xb8a078,0x8f958a};
    Color ground=C(terrain[MIN(b.terrain,5)]);
    // A single stitched mesh, including roads and water. Merge only flat
    // rectangles of identical material; all nonflat cells retain their
    // exact corner heights, so building foundations sit on the actual mesh.
    s->bx=x;s->bz=z;
    float (*h)[BM_BLK+1]=s->ground;
    unsigned char mat[BM_BLK][BM_BLK],done[BM_BLK][BM_BLK]={{0}};
    int has_left=bx>s->hx+1,has_top=bz>s->hz+1;
    int row_off=(bx-s->hx-1)*BM_BLK;
    for(int j=0;j<=BM_BLK;j++)for(int i=0;i<=BM_BLK;i++){
        // Left-first at a shared corner: the previous block may already
        // have overwritten that position of the rolling bottom boundary.
        if(has_left&&i==0)h[j][i]=h[j][BM_BLK];
        else if(has_top&&j==0)h[j][i]=s->border[row_off+i];
        else {h[j][i]=height_raw(s,x+i,z+j);continue;}
        s->m->border_hits++;
#ifdef BORE_MESH_VERIFY_HILL_CACHE
        // Verify every reused value against the exact uncached interpolation.
        float check=height_raw(s,x+i,z+j);s->m->height_samples--;
        if(check!=h[j][i])abort();
#endif
    }
    memcpy(s->border+row_off,h[BM_BLK],sizeof h[0]);
    int garden=(b.lot==LOT_PARK||b.lot==LOT_SQUARE)&&b.terrain!=BT_SEA;
    LotPlan plan={0};
    if(b.terrain!=BT_SEA&&(garden||b.lot==LOT_POOL||b.lot==LOT_FARM||(b.lot>=LOT_HOUSE&&b.lot<=LOT_TWO)))
        bm_lot_plan(bx,bz,&b,&plan);
    int north=garden&&bm_gen>=7&&!(b.road&BR_MEGA)&&plan.face==LF_NORTH;
    if(garden)ground=C(0x7e9b68);
    LotPlan border=plan;int planted=0;
    if(bm_gen>=9&&plan.type&&plan.type!=HT_TERRACE&&plan.face!=LF_NONE){
        int kind=bm_nb(bx,bz);
        planted=kind==NK_SUBURB||kind==NK_ESTATE||kind==NK_GREEN;
        if(plan.face==LF_NORTH)border.dy=22-plan.dy;
        if(border.dy>13)planted=0;
    }
    // Park materials are part of the stitched mesh, not coplanar overlays.
    for(int j=0;j<BM_BLK;j++)for(int i=0;i<BM_BLK;i++){
        int m=bore_lot_surface(&b,&plan,i,j);
        if(garden&&m==BS_LAND&&i>=BM_LOT0&&j>=BM_LOT0){
            int p=park_surface(b.h,b.lot==LOT_SQUARE,north,i-BM_LOT0,j-BM_LOT0);
            if(p==PARK_PATH)m=BS_PAVING;
            else if(p==PARK_WATER)m=BS_WATER;
            else if(p==PARK_SOIL)m=BS_SOIL;
            else if(p==PARK_PATIO)m=BS_PATIO;
        }
        if(m==BS_LAND&&planted&&i>=6&&i<=17&&!bore_parcel_gate(&border,i)&&
           (plan.face==LF_NORTH?22-j:j)==bore_parcel_row(&border,i))m=BS_SOIL;
        if(m==BS_LAND&&bore_trail_cell(&trail,i,j))m=BS_SOIL;
        mat[j][i]=(unsigned char)m;
    }
    const Color surface[]={ground,C(0x555d61),C(0xb6b9af),C(0x5b91a2),C(0x95764d),C(0xc8bda6),C(0x718a49),C(0x66b6c1)};
    for(int j=0;j<BM_BLK;j++)for(int i=0;i<BM_BLK;i++){
        if(done[j][i])continue;
        int w=1,d=1;float y=h[j][i];unsigned m=mat[j][i];
        #define FLATCELL(I,J) (!done[J][I]&&mat[J][I]==m&&h[J][I]==y&&h[J+1][I]==y&&h[J][I+1]==y&&h[J+1][I+1]==y)
        if(FLATCELL(i,j)){
            while(i+w<BM_BLK&&FLATCELL(i+w,j))w++;
            while(j+d<BM_BLK){
                int k=0;while(k<w&&FLATCELL(i+k,j+d))k++;
                if(k<w)break;d++;
            }
        }
        #undef FLATCELL
        for(int v=0;v<d;v++)for(int u=0;u<w;u++)done[j+v][i+u]=1;
        static const unsigned char tags[]={BMAT_LAWN,BMAT_ASPHALT,BMAT_PAVERS,BMAT_WATER,
                                            BMAT_LAWN,BMAT_PAVERS,BMAT_LAWN,BMAT_WATER};
        s->surface=tags[m];
        slope(s,P(x+i,h[j][i],z+j),P(x+i+w,h[j][i+w],z+j),
              P(x+i+w,h[j+d][i+w],z+j+d),P(x+i,h[j+d][i],z+j+d),surface[m]);
    }
    s->surface=BMAT_PAINT;
    int roads=bore_surface_road_edges(&b);
    for(int axis=0;axis<2;axis++)if(roads&(1<<axis)){
        for(int lane=0;lane<5;lane++)for(int t=0;t<BM_BLK;t++){
            int cross=roads==3 && b.set!=255 && t==6;
            if(!cross && (lane!=2 || t%3!=1 || (roads==3 && t<8)))continue;
            int i=axis?lane:t,j=axis?t:lane;
            if(mat[j][i]!=BS_ROAD)continue;
            float h0=h[j][i],sx=h[j][i+1]-h0,sz=h[j+1][i]-h0;
            if(fabsf(h[j+1][i+1]-h0-sx-sz)>.004f)continue;
            float l=cross?.20f:.08f,r=cross?.74f:.92f;
            float n=cross?.14f:.435f,f0=cross?.86f:.565f;
            float u=axis?n:l,U=axis?f0:r,v=axis?l:n,V=axis?r:f0;
            float y=h0+.015f;
            quad(s,P(x+i+u,y+sx*u+sz*v,z+j+v),P(x+i+U,y+sx*U+sz*v,z+j+v),
                   P(x+i+U,y+sx*U+sz*V,z+j+V),P(x+i+u,y+sx*u+sz*V,z+j+V),
                   C(cross?0xd9d6c4:0xe5bb73));
        }
    }
    s->surface=BMAT_PLAIN;
    if(b.terrain==BT_SEA||b.lot==LOT_RIVER)return;
    building(s,&b,bx,bz,detail);
    if(garden){
        // These trees also occupy the shared walk mask. Keep each physical
        // silhouette when the mesh window recenters; facade detail may vary,
        // but a collidable tree must never disappear at the detail boundary.
        for(int i=0,tx,tz;park_tree_at(b.h,b.lot==LOT_SQUARE,north,i,&tx,&tz);i++)
            tree(s,x+BM_LOT0+tx,z+BM_LOT0+tz,b.h);
        // A simple fountain silhouette marks formal gardens and squares.
        if(b.lot==LOT_SQUARE||park_variant(b.h)==0){
            float y=height_at(s,x+11,z+11);
            Color rim=C(0x969b98);
            box(s,x+10.2f,z+10.2f,x+11.8f,z+10.4f,y,y+.24f,rim);
            box(s,x+10.2f,z+11.6f,x+11.8f,z+11.8f,y,y+.24f,rim);
            box(s,x+10.2f,z+10.4f,x+10.4f,z+11.6f,y,y+.24f,rim);
            box(s,x+11.6f,z+10.4f,x+11.8f,z+11.6f,y,y+.24f,rim);
            s->surface=BMAT_WATER;
            flat(s,x+10.4f,z+10.4f,x+11.6f,z+11.6f,y+.19f,C(0x68a8b8));
            s->surface=BMAT_PLAIN;
        }
    }else if(b.terrain==BT_FOREST&&b.lot==LOT_WILD){
        // Coherent clusters rather than the same three locations per block.
        int tx=7+(int)(b.h&3u),tz=7+(int)((b.h>>2)&3u);
        if(!bore_trail_cell(&trail,tx,tz))tree(s,x+tx,z+tz,b.h);
        if(!bore_trail_cell(&trail,tx+4,tz+4))tree(s,x+tx+4,z+tz+4,b.h>>3);
        if(!bore_trail_cell(&trail,tx+4,tz))tree(s,x+tx+4,z+tz,b.h>>7);
    }
}
int bore_scene_build(int cx,int cy,int r,BoreMesh *out){
    if(!out)return 0;
    memset(out,0,sizeof *out);
    if(r<1||r>BORE_SCENE_RADIUS)return 0;
    // Preserve the requested world origin near an edge. The map window has
    // its own radius clamp; moving this 9x9 mesh independently would misplace
    // every actor, ground query and pick that uses the supplied origin.
    cx=CLAMP(cx,0,BM_N-1);cy=CLAMP(cy,0,BM_N-1);
    bm_hill_center(cx,cy);
    Scene s={.m=out,.ox=cx*BM_BLK+BM_BLK/2,.oz=cy*BM_BLK+BM_BLK/2};
    scene_hills(&s,cx,cy,r);
    for(int z=-r;z<=r;z++)for(int x=-r;x<=r;x++)
        block(&s,cx+x,cy+z,ABS(x)<=2&&ABS(z)<=2);
    if(out->failed||!out->count){bore_scene_free(out);return 0;}
    return 1;
}
void bore_scene_free(BoreMesh*m){if(m){free(m->v);free(m->surface);memset(m,0,sizeof *m);}}
