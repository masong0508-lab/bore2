#pragma once
/* The native active window has four-by-four junctions. Search states
 * include incoming heading, since a legal route cannot U-turn at a
 * junction. No heap, recursion, or persistent per-car storage. */
#define BORE_ROUTE_SIDE 4
#define BORE_ROUTE_N (BORE_ROUTE_SIDE * BORE_ROUTE_SIDE)
typedef unsigned char (*BoreRouteEdges)(void *ctx, int node);
static inline int bore_route_neighbor(int node,int d){
    int x=node%BORE_ROUTE_SIDE,y=node/BORE_ROUTE_SIDE;
    x+=(d==1)-(d==3);y+=(d==0)-(d==2);
    return x<0||y<0||x>=BORE_ROUTE_SIDE||y>=BORE_ROUTE_SIDE?-1:y*BORE_ROUTE_SIDE+x;
}
/* Breadth-first over directed, fully checked lane segments. Return the
 * first straight/right/left move, or -1 if the goal is not reachable.
 * Fixed tie order preserves deterministic route choices. */
static inline int bore_route_turn(int start,int heading,int goal,BoreRouteEdges edges,void *ctx){
    if((unsigned)start>=BORE_ROUTE_N||(unsigned)goal>=BORE_ROUTE_N||
       (unsigned)heading>=4u||start==goal)return -1;
    unsigned char queue[BORE_ROUTE_N*4],first[BORE_ROUTE_N*4];
    for(int i=0;i<BORE_ROUTE_N*4;i++)first[i]=255;
    int head=0,tail=0,s=start*4+heading;
    queue[tail++]=(unsigned char)s;first[s]=3;
    while(head<tail){
        int state=queue[head++],node=state/4,d=state&3;
        unsigned mask=edges(ctx,node);
        for(int m=0;m<3;m++){
            int nd=(d+(m==1?3:m==2?1:0))&3;
            if(!(mask&(1u<<nd)))continue;
            int next=bore_route_neighbor(node,nd);
            if(next<0)continue;
            int ns=next*4+nd;
            if(first[ns]!=255)continue;
            first[ns]=(unsigned char)(state==s?m:first[state]);
            if(next==goal)return first[ns];
            queue[tail++]=(unsigned char)ns;
        }
    }
    return -1;
}
