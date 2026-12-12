#include <assert.h>
#include <stdio.h>
#include "traffic_continuity.h"
int main(void){
    unsigned n=0;
    for(int d=0;d<4;d++)for(int x=-2;x<58;x++)for(int y=-2;y<58;y++){
        int expected=0;
        for(int a=0;a<3;a++)for(int b=0;b<3;b++)for(int k=7;k<=15;k++){
            int lane=(d==1||d==2)?4:1;
            int gx=a*18+((d&1)?k:lane),gy=b*18+((d&1)?lane:k);
            expected|=x==gx&&y==gy;
        }
        assert(bore_traffic_midgate(x,y,d,3,18,5)==expected);n++;
    }
    assert(!bore_traffic_midgate(8,4,4,3,18,5));
    unsigned pcount=0;
    for(int p=0;p<2048;p+=3)for(int v=0;v<=160;v++){
        int next=-1,gate=bore_traffic_coarse_progress(p,v,8,2048,&next);
        assert(gate==(p+8*v>=2048));
        assert(next>=0&&next<2048&&next+gate*2048==p+8*v);pcount++;
    }
    printf("Traffic continuity: %u lane gates and %u coarse progress cases PASS\n",n,pcount);
    return 0;
}
