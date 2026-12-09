package com.bore2.game;

import java.util.Arrays;

/** Bounded indoor residents. Placement never sacrifices access to the room. */
final class IndoorCrowd {
    private static final int SIDE=18,N=SIDE*SIDE;
    static final int MAX=4;
    private final boolean[] floor,blocked=new boolean[N];
    private final int[] walls,ids=new int[MAX],cells=new int[MAX];
    // Per-room scratch is never returned to callers. A rejected candidate's
    // safety search must not overwrite the goal distances used by the next.
    private final int[] distances=new int[N],parents=new int[N],queue=new int[N];
    private static final int MAX_HOPS=4;
    // At most 1+4+8+12+16 distinct cells within four cardinal edges.
    private final int[] transitQueue=new int[41],transitParent=new int[N];
    private int size;
    private IndoorCrowd(boolean[] floor,int[] walls){this.floor=floor.clone();this.walls=walls.clone();}
    static IndoorCrowd create(boolean[] floor,int[] walls,int[][] stations,int entry,int stairs,int player,int[] people,int preferred){
        if(floor==null||walls==null||floor.length!=N||walls.length!=N)throw new IllegalArgumentException("room dimensions");
        IndoorCrowd room=new IndoorCrowd(floor,walls);
        room.reconcile(player,entry,stairs,stations,people,preferred,-1,null);
        return room;
    }
    private static boolean contains(int[] people,int id){
        if(people!=null)for(int person:people)if(person==id)return true;
        return false;
    }
    // Survivors keep their order and blockers, including the mover's committed endpoint.
    Step reconcile(int player,int entry,int stairs,int[][] stations,int[] people,int preferred,int priorityId,Step transit){
        int mover=transit==null?-1:id(transit.index);
        int kept=0;
        for(int i=0;i<size;i++){
            if(contains(people,ids[i])){ids[kept]=ids[i];cells[kept++]=cells[i];}
            else blocked[cells[i]]=false;
        }
        size=kept;
        if(index(mover)<0)transit=null;
        if(people!=null&&stations!=null&&clear(player)&&clear(entry)){
            if(priorityId>=0&&contains(people,priorityId)&&index(priorityId)<0){
                if(size<MAX)admit(priorityId,preferred,player,entry,stairs,stations,transit);
                else for(int i=size-1;i>=0;i--){
                    if(ids[i]==mover)continue;
                    int former=cells[i];
                    blocked[former]=false;
                    int seat=place(priorityId,preferred,player,entry,stairs,stations,transit);
                    if(seat>=0){
                        System.arraycopy(ids,i+1,ids,i,size-i-1);
                        System.arraycopy(cells,i+1,cells,i,size-i-1);
                        ids[size-1]=priorityId;cells[size-1]=seat;
                        break;
                    }
                    blocked[former]=true;
                }
            }
            for(int id:people){
                if(size==MAX)break;
                if(id>=0&&id!=priorityId&&index(id)<0)admit(id,preferred,player,entry,stairs,stations,transit);
            }
        }
        if(transit==null||id(transit.index)==mover)return transit;
        return new Step(index(mover),transit.from,transit.to,transit.path);
    }
    private void admit(int id,int preferred,int player,int entry,int stairs,int[][] stations,Step transit){
        int seat=place(id,preferred,player,entry,stairs,stations,transit);
        if(seat>=0){ids[size]=id;cells[size++]=seat;}
    }
    // Reserve waypoints only for placement. They remain open to reachability searches.
    private int place(int id,int preferred,int player,int entry,int stairs,int[][] stations,Step transit){
        boolean[] tried=new boolean[N];
        if(transit!=null)for(int i=0;i<=transit.hops();i++)tried[transit.cellAt(i)]=true;
        for(int attempt=0;attempt<N;attempt++){
            int best=-1,score=Integer.MAX_VALUE;
            for(int at=0;at<N;at++)if(!tried[at]&&clear(at)&&at!=entry&&at!=stairs&&at!=player){
                int distance=preferred>=0&&preferred<N?Math.abs(at%SIDE-preferred%SIDE)+Math.abs(at/SIDE-preferred/SIDE):0;
                int s=distance*16+((at*31^id*17)&15);
                if(s<score){score=s;best=at;}
            }
            if(best<0)break;
            tried[best]=true;blocked[best]=true;
            if(safe(player,entry,stairs,stations))return best;
            blocked[best]=false;
        }
        return -1;
    }
    static final class Step {
        final int index,from,to;
        private final int[] path;
        Step(int index,int from,int to){this(index,from,to,null);}
        private Step(int index,int from,int to,int[] path){
            this.index=index;this.from=from;this.to=to;this.path=path;
        }
        int hops(){return path==null?1:path.length-1;}
        int cellAt(int waypoint){
            if(path!=null)return path[waypoint];
            if(waypoint==0)return from;
            if(waypoint==1)return to;
            throw new IndexOutOfBoundsException();
        }
        private float distance(float progress){return Math.max(0f,Math.min(1f,progress))*hops();}
        private int segment(float distance){return Math.min((int)distance,hops()-1);}
        private float coordinate(float progress,boolean horizontal){
            float d=distance(progress);int segment=segment(d),a=cellAt(segment),b=cellAt(segment+1);
            int start=horizontal?a%SIDE:a/SIDE,end=horizontal?b%SIDE:b/SIDE;
            return start+(end-start)*(d-segment);
        }
        float x(float progress){return coordinate(progress,true);}
        float y(float progress){return coordinate(progress,false);}
        int facing(float progress){
            int s=segment(distance(progress));return Integer.signum(cellAt(s+1)%SIDE-cellAt(s)%SIDE);
        }
        int visibleCell(float progress){return cellAt(Math.round(distance(progress)));}
    }
    // Only one resident moves per tick. Validate the entire post-step room
    // before committing occupancy; failed candidates leave everything intact.
    Step advance(int player,int entry,int stairs,int[][] stations,int tick){
        if(size==0||!clear(player)||!clear(entry)||stations==null)return null;
        int first=Math.floorMod(tick,size);
        for(int n=0;n<size;n++){
            int i=(first+n)%size,from=cells[i],hash=(ids[i]*31)^(tick*0x9e3779b9);
            int direction=(hash^(hash>>>16))&3;
            for(int d=0;d<4;d++){
                int to=neighbor(from,(direction+d)&3);
                if(!clear(to)||to==player||to==entry||to==stairs||!edge(from,to))continue;
                blocked[from]=false;blocked[to]=true;
                if(safe(player,entry,stairs,stations)){cells[i]=to;return new Step(i,from,to);}
                blocked[to]=false;blocked[from]=true;
            }
        }
        return null;
    }
    // Route residents toward actual activity cells, without pushing the player
    // aside or committing a step that would break the room's reachability.
    Step advanceToward(int player,int entry,int stairs,int[][] stations,int[][] goals,int tick){
        if(size==0||!clear(player)||!clear(entry)||stations==null||goals==null||goals.length!=size)return null;
        int first=Math.floorMod(tick,size);
        for(int n=0;n<size;n++){
            int i=(first+n)%size,from=cells[i];if(!needsMove(from,goals[i]))continue;
            blocked[from]=false;
            int[] dist=goalDistances(goals[i],player,entry,stairs,false);
            int direction=(ids[i]^(tick*31))&3;
            if(dist[from]>0)for(int d=0;d<4;d++){
                int to=neighbor(from,(direction+d)&3);
                if(to<0||dist[to]<0||dist[to]>=dist[from]||!canStep(from,to))continue;
                blocked[to]=true;
                if(safe(player,entry,stairs,stations)){cells[i]=to;return new Step(i,from,to);}
                blocked[to]=false;
            }
            blocked[from]=true;
        }
        return null;
    }
    private boolean needsMove(int from,int[] goals){
        if(goals==null||goals.length==0)return false;
        for(int goal:goals)if(goal==from)return false;
        return true;
    }
    Step advanceTowardWithTransit(int player,int entry,int stairs,int[][] stations,int[][] goals,int tick){
        Step ordinary=advanceToward(player,entry,stairs,stations,goals,tick);
        if(ordinary!=null||size==0||!clear(player)||!clear(entry)||stations==null||goals==null||goals.length!=size)return ordinary;
        int first=Math.floorMod(tick,size);
        for(int n=0;n<size;n++){
            int i=(first+n)%size,from=cells[i];
            if(!needsMove(from,goals[i]))continue;
            blocked[from]=false;
            goalDistances(goals[i],player,entry,stairs,true);
            if(distances[from]>0){
                Step step=transit(i,player,entry,stairs,stations,(ids[i]^(tick*31))&3);
                if(step!=null)return step;
            }
            blocked[from]=true;
        }
        return null;
    }
    // Breadth-first search returns the nearest safe landing. Goal distances
    // exclude reserved cells and occupied tiles. Only strictly descending
    // edges are eligible, so depth is the distance lost since the origin.
    private Step transit(int index,int player,int entry,int stairs,int[][] stations,int direction){
        int from=cells[index],head=0,tail=1;
        Arrays.fill(transitParent,-1);transitParent[from]=from;transitQueue[0]=from;
        while(head<tail){
            int at=transitQueue[head++];
            for(int d=0;d<4;d++){
                int next=neighbor(at,(direction+d)&3);
                if(next<0||distances[next]!=distances[at]-1||distances[next]<0||transitParent[next]>=0||!edge(at,next))continue;
                int hops=distances[from]-distances[next];transitParent[next]=at;
                // Entry can connect a new route even before it is within four hops.
                if(next!=entry){
                    blocked[next]=true;
                    if(safe(player,entry,stairs,stations)){
                        cells[index]=next;
                        if(hops==1)return new Step(index,from,next);
                        int[] path=new int[hops+1];int cell=next;
                        for(int k=hops;k>=0;k--){path[k]=cell;cell=transitParent[cell];}
                        return new Step(index,from,next,path);
                    }
                    blocked[next]=false;
                }
                if(hops<MAX_HOPS)transitQueue[tail++]=next;
            }
        }
        return null;
    }
    private boolean npcClear(int at,int player,int entry,int stairs){
        return at!=player&&at!=entry&&at!=stairs&&clear(at);
    }
    private int[] goalDistances(int[] goals,int player,int entry,int stairs,boolean throughEntry){
        int[] dist=distances;Arrays.fill(dist,-1);int head=0,tail=0;
        for(int goal:goals)if(npcClear(goal,player,entry,stairs)&&dist[goal]<0){dist[goal]=0;queue[tail++]=goal;}
        while(head<tail){int at=queue[head++];for(int d=0;d<4;d++){
            int next=neighbor(at,d);
            if(npcClear(next,player,throughEntry?-1:entry,stairs)&&dist[next]<0&&edge(at,next)){dist[next]=dist[at]+1;queue[tail++]=next;}
        }}
        return dist;
    }
    int size(){return size;}
    int id(int i){return i>=0&&i<size?ids[i]:-1;}
    int cell(int i){return i>=0&&i<size?cells[i]:-1;}
    int index(int id){for(int i=0;i<size;i++)if(ids[i]==id)return i;return -1;}
    int personAt(int at){for(int i=0;i<size;i++)if(cells[i]==at)return ids[i];return -1;}
    boolean clear(int at){return at>=0&&at<N&&floor[at]&&!blocked[at];}
    private static int neighbor(int at,int d){
        if(at<0||at>=N)return -1;
        int x=at%SIDE,y=at/SIDE;
        x+=d==0?1:d==2?-1:0;y+=d==1?1:d==3?-1:0;
        return x>=0&&x<SIDE&&y>=0&&y<SIDE?y*SIDE+x:-1;
    }
    private boolean edge(int a,int b){
        if(a<0||a>=N||b<0||b>=N||!floor[a]||!floor[b])return false;
        for(int d=0;d<4;d++)if(neighbor(a,d)==b)return (walls[a]&(1<<d))==0&&(walls[b]&(1<<((d+2)&3)))==0;
        return false;
    }
    boolean canStep(int a,int b){return clear(a)&&clear(b)&&edge(a,b);}
    private int[] search(int start){
        int[] parent=parents;Arrays.fill(parent,-1);
        if(!clear(start))return parent;
        int head=0,tail=0;parent[start]=start;queue[tail++]=start;
        while(head<tail){int at=queue[head++];for(int d=0;d<4;d++){
            int next=neighbor(at,d);if(next>=0&&parent[next]<0&&canStep(at,next)){parent[next]=at;queue[tail++]=next;}
        }}return parent;
    }
    private boolean safe(int player,int entry,int stairs,int[][] stations){
        int[] parent=search(player);
        if(parent[entry]<0||(stairs>=0&&(stairs>=N||parent[stairs]<0)))return false;
        for(int i=0;i<N;i++)if(clear(i)&&parent[i]<0)return false;
        for(int[] station:stations){boolean ok=false;if(station!=null)for(int at:station)if(at>=0&&at<N&&parent[at]>=0){ok=true;break;}if(!ok)return false;}
        // Everyone must still have a reachable standing tile next to them.
        for(int i=0;i<N;i++)if(blocked[i]){boolean ok=false;for(int d=0;d<4;d++){int at=neighbor(i,d);if(at>=0&&parent[at]>=0&&edge(at,i)){ok=true;break;}}if(!ok)return false;}
        return true;
    }
    private int[] path(int start,int goal,int[] parent){
        if(goal<0||goal>=N||parent[goal]<0)return null;
        int n=0;for(int i=goal;i!=start;i=parent[i])n++;
        int[] out=new int[n];for(int i=goal,k=n-1;k>=0;i=parent[i],k--)out[k]=i;
        return out;
    }
    int[] route(int start,int goal){return path(start,goal,search(start));}
    int[] routeToAny(int start,int[] goals){
        if(goals==null)return null;
        int[] parent=search(start);int best=-1,length=Integer.MAX_VALUE;
        for(int goal:goals)if(goal>=0&&goal<N&&parent[goal]>=0){
            int n=0;for(int at=goal;at!=start;at=parent[at])n++;
            if(n<length){best=goal;length=n;}
        }
        return path(start,best,parent);
    }
    boolean adjacent(int at,int id){int i=index(id);return i>=0&&clear(at)&&edge(at,cells[i]);}
    int[] routeToPerson(int start,int id){
        int i=index(id);if(i<0)return null;
        int[] goals=new int[4];for(int d=0;d<4;d++){int at=neighbor(cells[i],d);goals[d]=adjacent(at,id)?at:-1;}
        return routeToAny(start,goals);
    }
}
