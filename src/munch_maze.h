// Shared cabinet layout, return-home routing and fruit progression. No save changes.
#pragma once
#define BORE_MAZE_W 15
#define BORE_MAZE_H 9
#define BORE_MAZE_N (BORE_MAZE_W * BORE_MAZE_H)
#define BORE_MAZE_HOME (3 * BORE_MAZE_W + 7)
#define BORE_MAZE_START (5 * BORE_MAZE_W + 7)
#define BORE_MAZE_UNREACHABLE 255
static const char *const bore_maze_maps[3][BORE_MAZE_H] = {
    {"###############", "#o.....#.....o#", "#.###.#.#.###.#", "#.............#", "#.##.#####.##.#", "#.............#", "#.###.#.#.###.#", "#o.....#.....o#", "###############"},
    {"###############", "#o...........o#", "#.##.#####.##.#", "#.............#", "###.#.###.#.###", "#.............#", "#.##.#####.##.#", "#o...........o#", "###############"},
    {"###############", "#o.....#.....o#", "#.#.##.#.##.#.#", "#.............#", "#.###.#.#.###.#", "#.............#", "#.#.##.#.##.#.#", "#o.....#.....o#", "###############"}
};
static const signed char bore_maze_dx[4] = {1,0,-1,0}, bore_maze_dy[4] = {0,1,0,-1};
static inline const char *const *bore_maze_layout(int stage) {
    return bore_maze_maps[stage < 1 ? 0 : stage > 3 ? 2 : stage - 1];
}
static inline int bore_maze_wall(const char *const *map,int x,int y) {
    return x < 0 || x >= BORE_MAZE_W || y < 0 || y >= BORE_MAZE_H || map[y][x] == '#';
}
static inline int bore_maze_neighbor(const char *const *map,int cell,int direction) {
    int x=cell%BORE_MAZE_W+bore_maze_dx[direction], y=cell/BORE_MAZE_W+bore_maze_dy[direction];
    return bore_maze_wall(map,x,y)?-1:y*BORE_MAZE_W+x;
}
// Once per stage, build exact shortest distances to the ghost house.
static inline void bore_maze_distances(const char *const *map,unsigned char *dist) {
    unsigned char queue[BORE_MAZE_N]; int head=0,tail=0;
    for(int i=0;i<BORE_MAZE_N;i++)dist[i]=BORE_MAZE_UNREACHABLE;
    dist[BORE_MAZE_HOME]=0;queue[tail++]=BORE_MAZE_HOME;
    while(head<tail){int cell=queue[head++];for(int d=0;d<4;d++){
        int next=bore_maze_neighbor(map,cell,d);
        if(next>=0&&dist[next]==BORE_MAZE_UNREACHABLE){dist[next]=dist[cell]+1;queue[tail++]=(unsigned char)next;}
    }}
}
static inline int bore_maze_home_direction(const char *const *map,const unsigned char *dist,int x,int y) {
    if(bore_maze_wall(map,x,y))return -1;
    int cell=y*BORE_MAZE_W+x,best=-1,value=dist[cell];
    for(int d=0;d<4;d++){int next=bore_maze_neighbor(map,cell,d);if(next>=0&&dist[next]<value){best=d;value=dist[next];}}
    return best;
}
static inline int bore_maze_release_delay(int ghost,int stage) {
    int delay=ghost*90-(stage-1)*20;return delay>0?delay:0;
}
// Two fruit opportunities per board, even when a player waits at a threshold.
static inline int bore_maze_fruit_ready(int left,int initial,int active,unsigned *used) {
    if(active||initial<=0||left<=0)return 0;
    if(!(*used&1u)&&left<=initial*2/3){*used|=1u;return 1;}
    if(!(*used&2u)&&left<=initial/3){*used|=2u;return 1;}
    return 0;
}
