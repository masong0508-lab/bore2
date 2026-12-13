/* Exercise the real catalogue, material IDs and cap decisions with the C GTE. */
#include <assert.h>
#include "../src/items.c"

static u16 paint[128*64];
static int uploads,cap_y;
u16 *atlas_scratch_hi(void){return paint;}
TexRef atlas_add_spill(int w,int h,const u16 *px){
    assert(px==paint && w>0 && h>0 && w<=32 && h<=32);
    return (TexRef){++uploads,0,0,w,h,w};
}
int world_nc_need(const XV *a,const XV *b,const XV *c,const XV *d){return 1;}
void world_nc_quad(const SVECTOR *a,const SVECTOR *b,const SVECTOR *c,const SVECTOR *d,
                   const u32 *col,int tex,u16 page,const u32 *uv,int cull){
    assert(!cap_y && a->vy==b->vy && b->vy==c->vy && c->vy==d->vy);
    cap_y=a->vy;
}

static const Mat *seen[MAXMAT];
static int unique;
static int reference_id(const Mat *m){
    if(!m)return 0;
    for(int i=0;i<unique;i++)if(seen[i]==m)return i+1;
    assert(unique<MAXMAT);
    seen[unique++]=m;
    return unique;
}

static void catalogue(void){
    memset(paint,0xa5,sizeof paint);
    uploads=unique=0;
    items_init();
    // No render-time reference may depend on the temporary upload buffer.
    memset(paint,0,sizeof paint);
    int count=0;
    for(int i=0;i<NDEFS;i++)for(int pass=0;pass<2;pass++){
        const ItemDef *d=&defs[i];
        const IBox *boxes=pass?d->bv:d->b;
        if(!boxes)continue;
        ItemBounds bound=item_bounds[i];
        int n=pass?d->nv:d->n;
        assert(box_base[i][pass]==count&&count+n<=MAXBOX);
        for(int j=0;j<n;j++){
            const IBox *b=&boxes[j];
            const BoxMaterials *ref=&box_ref[count++];
            for(int k=0;k<4;k++){
                const ItemTex *t=side_tex(ref,k);
                const Mat *m=b->m[k];
                assert(t->tpage==reference_id(m));
                if(m)assert(t->w==MIN(32,m->w)&&t->h==MIN(32,m->h));
            }
            assert(ref->top==reference_id(b->m[4]));
            for(int r=0;r<4;r++)for(int k=0;k<8;k++){
                int u,v;
                rotPt(r,(k&1)?b->a0:b->a1,(k&2)?b->b0:b->b1,&u,&v);
                int x=(u-4)*IUNIT,z=(v-4)*IUNIT,y=((k&4)?b->z0:b->z1)*IZ-bound.mid;
                assert(x*x+y*y+z*z<=bound.radius*bound.radius);
                if(b->z0<=2){
                    x=ABS(x)+36;z=ABS(z)+36;
                    assert(x*x+z*z+bound.mid*bound.mid<=bound.radius*bound.radius);
                }
            }
        }
    }
    assert(count==nbox&&unique==nmat&&unique==uploads);
}

int main(void){
    catalogue();
    catalogue();
    InitGeom();gfx_set_focal(260);
    cam.view=(MATRIX){{{4096,0,0},{0,4096,0},{0,0,4096}},{0,0,0}};
    cam.eye=(VECTOR){128,-240,-128};
    assert(items_prop_visible('+',65,65,0)&&items_prop_visible('|',65,65,0));
    assert(!items_prop_visible('h',65,65,0));
    const IBox box={0,0,8,8,4,8,{0}};
    const BoxMaterials ref={.top=1};
    const int lift[]={0,108,256},face[]={-8*IZ,0,-4*IZ};
    for(int i=0;i<3;i++){
        cap_y=0;gfx_lift=lift[i];gfx_set_identity();
        draw_box(&box,&ref,0,0,0,0);
        assert(cap_y==face[i]);
    }
    printf("Prop rotations, shadow bounds, elevated caps, %d boxes and %d unique material IDs PASS\n",nbox,nmat);
}
