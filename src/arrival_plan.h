#pragma once
#include <stdint.h>
/* Deterministic nearest free arrival, shared by the two console
 * coordinate systems. Pack only real cells; -1 is never a coordinate. */
static inline int bore_arrival_cell(int x,int y,int width,int height,
                                   const uint16_t *used,int n,int (*clear)(int,int)){
    if(width<=0||height<=0||width>65536/height||n<0||(n&&!used)||!clear)return -1;
    if(x<0)x=0;
    if(y<0)y=0;
    if(x>=width)x=width-1;
    if(y>=height)y=height-1;
    int reach_x=x>width-1-x?x:width-1-x;
    int reach_y=y>height-1-y?y:height-1-y;
    for(int d=0;d<=reach_x+reach_y;d++){
        int lo=-d>-y?-d:-y,hi=d<height-1-y?d:height-1-y;
        int min_abs=d>reach_x?d-reach_x:0;
        for(int dy=lo;dy<=hi;dy++){
            // Skip the middle of the diamond when both horizontal arms
            // are outside the map. Keep the original north/east tie order.
            if(dy > -min_abs && dy < min_abs){dy=min_abs;if(dy>hi)break;}
            int cy=y+dy,dx=d-(dy<0?-dy:dy);
            for(int sign=0;sign<(dx?2:1);sign++){
                int cx=x+(sign?-dx:dx);
                if(cx<0||cx>=width)continue;
                int id=cy*width+cx,k=0;
                while(k<n&&used[k]!=id)k++;
                if(k==n&&clear(cx,cy))return id;
            }
        }
    }
    return -1;
}
