package com.bore2.game;

import java.util.Arrays;
import java.util.Comparator;
import java.util.PriorityQueue;
import java.util.Random;

/** Independent A* queue (duplicate entries) and lot-local spawn oracle. */
public final class OutdoorRouteParityTest {
    private static final int S=OutdoorPath.SIDE,N=S*S;
    private record Node(int index,int distance,int priority){}
    private static void check(boolean ok,String why){if(!ok)throw new AssertionError(why);}
    private static int pack(int i,int ox,int oy){return OutdoorPath.pack(ox+i%S,oy+i/S);}
    private static int heuristic(int a,int b){return 3*(Math.abs(a%S-b%S)+Math.abs(a/S-b/S));}
    private static int[] reference(int[] cells,int[] heights,int start,int goal,int ox,int oy){
        if(cells[start]!=1||cells[goal]!=1)return null;
        int[] dist=new int[N],parent=new int[N];Arrays.fill(dist,Integer.MAX_VALUE);
        PriorityQueue<Node> queue=new PriorityQueue<>(Comparator.comparingInt(Node::priority).thenComparingInt(Node::index));
        dist[start]=0;queue.add(new Node(start,0,heuristic(start,goal)));
        while(!queue.isEmpty()){
            Node node=queue.remove();int i=node.index();if(node.distance()!=dist[i])continue;
            if(i==goal){int n=0;for(int k=goal;k!=start;k=parent[k])n++;
                int[] result=new int[n];for(int k=goal,j=n-1;j>=0;j--,k=parent[k])result[j]=pack(k,ox,oy);return result;}
            int x=i%S,y=i/S;
            for(int j:new int[]{x<S-1?i+1:-1,y<S-1?i+S:-1,x>0?i-1:-1,y>0?i-S:-1}){
                if(j<0||cells[j]!=1)continue;
                int g=Math.abs(heights[i]-heights[j])*100;if(g>43*256)continue;
                int d=dist[i]+(g<=2560?3:g<=6400?4:g<=10240?6:12);
                if(d<dist[j]){dist[j]=d;parent[j]=i;queue.add(new Node(j,d,d+heuristic(j,goal)));}
            }
        }
        return null;
    }
    private static int spawn(int[] cells,int q,int bx,int by,int ox,int oy){
        int best=-1,d=Integer.MAX_VALUE;
        for(int i=0;i<N;i++)if(cells[i]==1){
            int x=ox+i%S,y=oy+i/S;
            if(x/18!=bx||y/18!=by)continue;
            int n=Math.abs(x-OutdoorPath.x(q))+Math.abs(y-OutdoorPath.y(q));
            if(n<d){best=OutdoorPath.pack(x,y);d=n;}
        }
        return best;
    }
    public static void main(String[] args){
        Random rng=new Random(20261210L);int checks=0;
        int[] cells=new int[N],heights=new int[N];int ox=18,oy=36;
        cells[17]=cells[20]=1;
        OutdoorPath map=OutdoorPath.create(ox,oy,cells,heights);
        int q=OutdoorPath.pack(ox+18,oy);
        check(map.nearest(q)==pack(17,ox,oy),"neighbor is globally nearer");
        check(map.nearestInBlock(q,2,2)==pack(20,ox,oy),"recover safe tile in original lot");
        check(map.nearestInBlock(q,0,2)==-1,"lot outside map");
        check(map.nearestInBlock(q,3,3)==-1,"blocked lot");
        check(map.nearestInBlock(q,-1,2)==-1&&map.nearestInBlock(q,1024,2)==-1,"invalid lot");
        for(int trial=0;trial<96;trial++){
            ox=trial%3==0?0:trial%3==1?OutdoorPath.WORLD-S:18;
            oy=trial%2==0?0:OutdoorPath.WORLD-S;
            for(int i=0;i<N;i++){cells[i]=rng.nextInt(8)==0?0:1;heights[i]=trial%4==0?0:rng.nextInt(150);}
            map=OutdoorPath.create(ox,oy,cells,heights);
            for(int pair=0;pair<12;pair++){
                int start=rng.nextInt(N),goal=rng.nextInt(N);
                int[] actual=map.route(pack(start,ox,oy),pack(goal,ox,oy));
                check(Arrays.equals(actual,reference(cells,heights,start,goal,ox,oy)),"route parity "+trial+":"+pair);checks++;
                int bx=ox/18+rng.nextInt(5)-1,by=oy/18+rng.nextInt(5)-1;
                q=pack(start,ox,oy);
                check(map.nearestInBlock(q,bx,by)==spawn(cells,q,bx,by,ox,oy),"spawn parity "+trial+":"+pair);checks++;
            }
        }
        System.out.println("Outdoor walking: "+checks+" exact route and lot-local spawn comparisons PASS");
    }
}
