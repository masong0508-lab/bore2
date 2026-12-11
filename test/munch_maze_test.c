#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/munch_maze.h"
int main(void){
    unsigned routes=0,fruit_cases=0;
    for(int stage=1;stage<=3;stage++){
        const char *const *map=bore_maze_layout(stage);
        unsigned char dist[BORE_MAZE_N];bore_maze_distances(map,dist);
        int dots=0,power=0;
        for(int y=0;y<BORE_MAZE_H;y++){
            assert(strlen(map[y])==BORE_MAZE_W);
            for(int x=0;x<BORE_MAZE_W;x++){
                int cell=y*BORE_MAZE_W+x;
                if(bore_maze_wall(map,x,y)){assert(dist[cell]==255);continue;}
                assert(x>0&&x<BORE_MAZE_W-1&&y>0&&y<BORE_MAZE_H-1&&dist[cell]<255);
                dots++;power+=map[y][x]=='o';
                int cur=cell,steps=0;
                while(cur!=BORE_MAZE_HOME){
                    int d=bore_maze_home_direction(map,dist,cur%BORE_MAZE_W,cur/BORE_MAZE_W);
                    assert(d>=0&&d<4);int next=bore_maze_neighbor(map,cur,d);
                    assert(next>=0&&dist[next]+1==dist[cur]);cur=next;assert(++steps<BORE_MAZE_N);
                }
                assert(steps==dist[cell]);routes++;
            }
        }
        assert(power==4&&dots>2&&dist[BORE_MAZE_START]<255);
        for(int i=0;i<4;i++)assert(!bore_maze_wall(map,5+i,3));
        for(int i=1;i<4;i++)assert(bore_maze_release_delay(i,stage)>bore_maze_release_delay(i-1,stage));
        int initial=dots-2,spawns=0;unsigned flags=0;
        for(int left=initial;left>=0;left--){
            assert(!bore_maze_fruit_ready(left,initial,1,&flags));
            if(bore_maze_fruit_ready(left,initial,0,&flags)){assert(left==initial*2/3||left==initial/3);spawns++;}
            assert(!bore_maze_fruit_ready(left,initial,0,&flags));fruit_cases++;
        }
        assert(spawns==2&&flags==3u);
    }
    assert(bore_maze_release_delay(3,1)==270);
    assert(strcmp(bore_maze_layout(1)[1],bore_maze_layout(2)[1]));
    assert(strcmp(bore_maze_layout(1)[2],bore_maze_layout(3)[2]));
    printf("Munch Maze: %u connected return routes and %u fruit boundaries across three layouts PASS\n",routes,fruit_cases);
    return 0;
}
