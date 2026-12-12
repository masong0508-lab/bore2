package com.bore2.game;

import java.util.Arrays;

/** Local tile routing, in absolute world tile coordinates. The native mask owns collision. */
final class OutdoorPath {
    static final int SIDE=54,N=SIDE*SIDE,WORLD=1024*18;
    private final int ox,oy;
    private final int[] cells,heights;
    private OutdoorPath(int ox,int oy,int[] cells,int[] heights){
        this.ox=ox;this.oy=oy;this.cells=cells.clone();this.heights=heights.clone();
    }
    static OutdoorPath create(int ox,int oy,int[] cells){return create(ox,oy,cells,new int[N]);}
    static OutdoorPath create(int ox,int oy,int[] cells,int[] heights){
        if(ox<0||oy<0||ox>WORLD-SIDE||oy>WORLD-SIDE||cells==null||cells.length!=N||heights==null||heights.length!=N)return null;
        for(int h:heights)if(h<0||h>6144)return null;
        return new OutdoorPath(ox,oy,cells,heights);
    }
    static boolean valid(int x,int y){return x>=0&&y>=0&&x<WORLD&&y<WORLD;}
    static int pack(int x,int y){return x|(y<<16);}
    static int x(int q){return q&65535;}
    static int y(int q){return q>>>16;}
    static boolean adjacent(int a,int b){return valid(x(a),y(a))&&valid(x(b),y(b))&&Math.abs(x(a)-x(b))+Math.abs(y(a)-y(b))==1;}
    private int index(int q){int x=x(q)-ox,y=y(q)-oy;return x>=0&&x<SIDE&&y>=0&&y<SIDE?y*SIDE+x:-1;}
    private int cell(int i){return pack(ox+i%SIDE,oy+i/SIDE);}
    boolean open(int q){int i=index(q);return i>=0&&cells[i]==1;}
    private int grade(int a,int b){return Math.abs(heights[a]-heights[b])*100;}
    private static int cost(int g){return g<=10*256?3:g<=25*256?4:g<=40*256?6:12;}
    private static boolean less(int a,int b,int[] score){
        return score[a]<score[b]||(score[a]==score[b]&&a<b);
    }
    private static void swap(int[] heap,int[] pos,int a,int b){
        int k=heap[a];heap[a]=heap[b];heap[b]=k;pos[heap[a]]=a;pos[heap[b]]=b;
    }
    private static void up(int[] heap,int[] pos,int at,int[] score){
        while(at>0){int p=(at-1)/2;if(!less(heap[at],heap[p],score))break;swap(heap,pos,at,p);at=p;}
    }
    private static void down(int[] heap,int[] pos,int size,int[] score){
        int at=0;
        while(2*at+1<size){
            int k=2*at+1;if(k+1<size&&less(heap[k+1],heap[k],score))k++;
            if(!less(heap[k],heap[at],score))break;swap(heap,pos,at,k);at=k;
        }
    }
    private boolean pass(int a,int b){return a>=0&&b>=0&&cells[a]==1&&cells[b]==1&&grade(a,b)<=43*256;}
    boolean canStep(int a,int b){return adjacent(a,b)&&pass(index(a),index(b));}
    int duration(int a,int b,int baseMs){
        if(!adjacent(a,b)||baseMs<=0)return 0;
        int i=index(a),j=index(b);
        if(i<0||j<0||cells[i]!=1||cells[j]!=1)return 0;
        int g=grade(i,j);if(g>43*256)return 0;
        int pace=g<=10*256?4:g<=25*256?3:g<=40*256?2:1;
        return (int)Math.min(Integer.MAX_VALUE,((long)baseMs*4+pace-1)/pace);
    }
    private int nearestWithin(int q,int x0,int y0,int x1,int y1){
        int qx=x(q)-ox,qy=y(q)-oy;
        if(qx>=x0&&qx<x1&&qy>=y0&&qy<y1&&cells[qy*SIDE+qx]==1)return q;
        int best=-1,d=Integer.MAX_VALUE;
        for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++)if(cells[y*SIDE+x]==1){
            int n=Math.abs(qx-x)+Math.abs(qy-y);if(n<d){best=pack(ox+x,oy+y);d=n;}
        }
        return best;
    }
    int nearest(int q){return nearestWithin(q,0,0,SIDE,SIDE);}
    /** A saved position may be blocked; never spawn into a different lot. */
    int nearestInBlock(int q,int bx,int by){
        if(bx<0||bx>=1024||by<0||by>=1024)return -1;
        int x0=Math.max(0,bx*18-ox),y0=Math.max(0,by*18-oy);
        int x1=Math.min(SIDE,bx*18+18-ox),y1=Math.min(SIDE,by*18+18-oy);
        return nearestWithin(q,x0,y0,x1,y1);
    }
    // The renderer and timer already own the step to 'from' during a
    // redirect. Retain it at the front so it lands and is charged exactly once.
    int[] walkingRoute(int from,int to,boolean direct,boolean inFlight){
        int[] tail=direct?(canStep(from,to)?new int[]{to}:null):route(from,to);
        if(tail==null||!inFlight)return tail;
        int[] path=new int[tail.length+1];
        path[0]=from;
        System.arraycopy(tail,0,path,1,tail.length);
        return path;
    }
    int[] route(int from,int to){
        if(!open(from)||!open(to))return null;
        int start=index(from),goal=index(to),size=1;
        if(start==goal)return new int[0];
        // A* on walking time. Store f=g+h directly: every cardinal move
        // changes the Manhattan heuristic by exactly +3 or -3. Heap
        // comparisons no longer divide coordinates or recompute distance.
        int gx=goal%SIDE,gy=goal/SIDE;
        int[] parent=new int[N],score=new int[N],heap=new int[N],pos=new int[N];
        Arrays.fill(pos,-1);
        parent[start]=start;score[start]=3*(Math.abs(start%SIDE-gx)+Math.abs(start/SIDE-gy));heap[0]=start;pos[start]=0;
        while(size>0){
            int i=heap[0],x=i%SIDE,y=i/SIDE;pos[i]=-2;
            if(i==goal)break;
            size--;if(size>0){heap[0]=heap[size];pos[heap[0]]=0;down(heap,pos,size,score);}
            for(int d=0;d<4;d++){
                int j=d==0?(x+1<SIDE?i+1:-1):d==1?(y+1<SIDE?i+SIDE:-1):d==2?(x>0?i-1:-1):(y>0?i-SIDE:-1);
                if(j<0||pos[j]==-2||cells[j]!=1)continue;
                int g=grade(i,j);if(g>43*256)continue;
                int change=(d==0?x<gx:d==1?y<gy:d==2?x>gx:y>gy)?-3:3;
                int next=score[i]+cost(g)+change;
                if(pos[j]>=0&&next>=score[j])continue;
                score[j]=next;parent[j]=i;
                if(pos[j]<0){pos[j]=size;heap[size++]=j;}
                up(heap,pos,pos[j],score);
            }
        }
        if(pos[goal]!=-2)return null;
        int n=0;for(int i=goal;i!=start;i=parent[i])n++;
        int[] path=new int[n];for(int i=goal,k=n-1;k>=0;k--,i=parent[i])path[k]=cell(i);
        return path;
    }
}
