#include <assert.h>
#include <stdio.h>
#include "frame_render_policy.h"
#include "ground_patch.h"
static uint32_t terrain_rng=0xa1050f17u;
static unsigned terrain_next(void){terrain_rng=terrain_rng*1664525u+1013904223u;return terrain_rng>>8;}
static int ground_oracle(int a,int b,int c,int d,int x,int y){
    int64_t n=(int64_t)a*(256-x)*(256-y)+(int64_t)b*x*(256-y)+(int64_t)c*(256-x)*y+(int64_t)d*x*y;
    return (int)(n>=0?n/65536:-((-n+65535)/65536));
}
static void ground_roof_parity(void){
    int heights[][4]={{0,0,0,0},{-32768,32767,32767,-32768},{32767,32767,32767,32767},{-32768,-32768,-32768,-32768},{-1023,525,-205,1499},{99,200,-180,-299},{0,1,0,1},{-1,0,-1,0}};
    unsigned cases=0,old=0,now=0;
    for(unsigned k=0;k<sizeof heights/sizeof heights[0];k++)for(int y=0;y<256;y++)for(int x=0;x<256;x++){
        int *h=heights[k];assert(render_ground_height(h[0],h[1],h[2],h[3],x,y)==ground_oracle(h[0],h[1],h[2],h[3],x,y));cases++;
    }
    for(int k=0;k<400000;k++){
        int a=(int)(terrain_next()%65536)-32768,b=(int)(terrain_next()%65536)-32768,c=(int)(terrain_next()%65536)-32768,d=(int)(terrain_next()%65536)-32768,x=terrain_next()&255,y=terrain_next()&255;
        assert(render_ground_height(a,b,c,d,x,y)==ground_oracle(a,b,c,d,x,y));cases++;
    }
    for(int n=1;n<=4;n*=2)for(int y=0;y<n;y++)for(int x=0;x<n;x++){
        int mask=render_roof_edge_mask(x,y,n),dx[4]={0,1,0,-1},dy[4]={1,0,-1,0};
        if(x==0||y==0||x==n-1||y==n-1)old+=4;
        for(int k=0;k<4;k++){
            int xx=x+dx[k],yy=y+dy[k];
            assert(!!(mask&(1<<k))==(xx<0||yy<0||xx>=n||yy>=n));now+=!!(mask&(1<<k));
        }
    }
    for(int span=2;span<=4;span*=2)for(int x=0;x+span<=80;x+=span){
        uint32_t oldmask=0;
        for(int i=0;i<span;i++)oldmask|=1u<<((x+i)&31);
        assert((x>>5)==((x+span-1)>>5));
        assert(oldmask==((1u<<span)-1u)<<(x&31));
    }
    printf("Terrain: %u exact height cases; merged roof edge probes %u -> %u PASS\n",cases,old,now);
}
int main(void){
    ground_roof_parity();
    for(int mask=0;mask<16;mask++)assert(render_floor_group(mask)==(mask==0?1:mask==15?2:0));
    assert(render_group_fits(0,0,71,71,72,72));
    assert(!render_group_fits(70,71,71,71,72,72));
    assert(!render_group_fits(4,4,4,10,72,72));
    assert(render_eye_close(7,4,10,4,12,8));
    assert(!render_eye_close(6,4,10,4,12,8));
    // A lot crossing dirties ALL three cache pieces at once.
    for(int i=0;i<3;i++){assert(render_piece_dirty(10,11,100,0));assert(!render_piece_dirty(11,11,100,0));}
    assert(render_piece_dirty(11,11,100,1)&&render_piece_dirty(11,11,0,0));
    assert(!render_cache_prefer(1,1,0,0,0,0));
    assert(!render_cache_prefer(1,1,1,1,1,100));
    assert(render_cache_prefer(0,1,1,1,1,100));
    assert(render_cache_prefer(0,0,100,1,1,1));
    assert(!render_cache_prefer(0,1,1,1,0,100));
    assert(render_packet_bytes(5,5)==0&&render_packet_bytes(5,8)==8);
    assert(render_packet_bytes(4,-1)==0&&render_packet_bytes(0,100)==0);
    assert(render_packet_bytes(0x7fffffff,0x7fffffff)==0);
    for(int z=16;z<=16000;z+=16)for(int shift=1;shift<=2;shift++){
        int scaled=z/16,sum=scaled*4,want=(z/4)>>shift;
        assert(render_proxy_slot(sum,4,shift,4096)==(want<1?1:want));
        int tri=(scaled*3*341)>>8;
        assert(render_proxy_slot(scaled*3,3,shift,4096)==((tri>>shift)<1?1:tri>>shift));
    }
    assert(render_proxy_slot(100000,4,2,2044)==2044);
    for(int sh=1;sh<=2;sh++){
        int near=8192>>sh,last=near+252,prior=0;
        for(int depth=0;depth<=450000;depth+=16){
            int q=depth/4,i=render_world_depth_slot(q,sh,near,last);
            assert(i>=prior&&i<=last&&i!=near-3&&i!=near-2&&i!=near-1);
            if(q<8192)assert(i==render_proxy_slot(depth/4,4,sh,near-4));
            assert(render_proxy_depth((depth/16)*4,4)==q);
            prior=i;
        }
        assert(render_world_depth_slot(8191,sh,near,last)==near-4);
        assert(render_world_depth_slot(8192,sh,near,last)==near);
    }
    assert(render_lift_translation(300,1000,4096)==-700);
    assert(render_lift_translation(300,1000,-2048)==800);
    assert(render_lift_translation(300,1000,0)==300);
    int owner=0;
    for(int i=0;i<80;i++){owner=render_house_detail(owner,7+i%2,12,7,0,1);assert(owner);}
    assert(!render_house_detail(owner,10,12,7,0,1));
    assert(render_house_detail(0,25,25,7,1,1));
    assert(render_house_detail(0,25,25,7,0,0));
    assert(render_box_gap(2,4,5,3,9,8)==3);
    assert(render_screen_plane(0,0,100,230,160,120,320,240,1)>0);
    assert(render_screen_plane(-200,0,100,230,160,120,320,240,1)<0);
    assert(render_screen_plane(0,200,100,230,160,120,320,240,4)<0);
    uint8_t mat[324],covered[324];uint32_t patches[324];
    for(int pattern=0;pattern<3;pattern++){
        for(int y=0;y<18;y++)for(int x=0;x<18;x++)
            mat[y*18+x]=(uint8_t)(pattern==0?((x<5||y<5)?20:(x==5||y==5)?15:14):pattern==1?((x+y)&1):((x*31+y*17)%33));
        memset(covered,0,sizeof covered);
        int n=ground_patch_build(mat,patches,324);
        assert(n>0&&n<=324);
        assert(ground_patch_build(mat,patches,64)==n);
        n=ground_patch_build(mat,patches,324);
        for(int i=0;i<n;i++){
            uint32_t p=patches[i];
            for(int y=ground_patch_y(p);y<ground_patch_y(p)+ground_patch_h(p);y++)
                for(int x=ground_patch_x(p);x<ground_patch_x(p)+ground_patch_w(p);x++){
                    assert(x>=0&&x<18&&y>=0&&y<18);int k=y*18+x;
                    assert(!covered[k]&&mat[k]==ground_patch_mat(p));covered[k]=1;
                }
        }
        for(int k=0;k<324;k++)assert(covered[k]);
    }
    int used[75]={0};
    for(int p=-1;p<=3;p++)for(int x=-30;x<=30;x++)for(int z=-30;z<=30;z++){
        int i=render_roof_light_index(p,x,z);
        if(p<0||p>=3||x<-2||x>2||z<-2||z>2)assert(i==-1);
        else {assert(i>=0&&i<75&&!used[i]);used[i]=1;}
    }
    for(int i=0;i<75;i++)assert(used[i]);
    assert(!render_roof_projection_changed(40,170,1,40,170,1));
    assert(render_roof_projection_changed(40,170,1,41,170,1));
    assert(render_roof_projection_changed(40,170,1,40,110,1));
    assert(render_roof_projection_changed(40,170,1,40,170,2));
    for(int n=1;n<=4;n*=2){int count=0;for(int y=0;y<n;y++)for(int x=0;x<n;x++)count+=render_roof_perimeter(x,y,n);assert(count==(n==1?1:4*n-4));}
    unsigned long edges=0,fog=0;
    for(int f=200;f<=320;f++)for(int depth=-8192;depth<=32768;depth+=13)for(int half=120;half<=160;half+=40){
        int expected=depth*half/f;
        for(int q=expected-2;q<=expected+2;q++){
            assert(render_sphere_axis(q+15000,depth,half,15000,f)==(q<=expected));edges++;
        }
        assert(!render_sphere_axis(5000000,depth,half,0,f));
        assert(render_sphere_axis(0,depth,half,5000000,f));edges+=2;
    }
    for(int near=0;near<=4096;near+=127)for(int far=near+1;far<=10000;far+=137)for(int z=-40;z<=18000;z+=37){
        int t=z<=near?0:((z-near)<<8)/(far-near);
        int old=z<=near?256:t>=256?64:256-(t*3>>2);
        assert(render_fog_scale(z,near,far)==old);fog++;
    }
    printf("%lu exact sphere edge comparisons; %lu fog comparisons PASS\n",edges,fog);
    puts("Frame ownership, roof cache context, aligned packets, material-exact terrain and stable silhouettes PASS");
}
