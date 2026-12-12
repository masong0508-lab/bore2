package com.bore2.game;

import java.util.Arrays;
import java.util.function.IntBinaryOperator;

/** Deterministic game-clock commutes and bounded exterior animation. */
final class NeighborhoodMotion {
    static final int REACH=3, MINUTES_PER_BLOCK=6;
    private static final int[] BOUNDARIES={0,420,480,540,600,660,720,780,960,1020,1140,1260,1320,1380};
    static int pack(int x,int y){return x|(y<<16);}
    static int x(int p){return p&65535;}
    static int y(int p){return p>>>16;}
    static int distance(int a,int b){return Math.abs(x(a)-x(b))+Math.abs(y(a)-y(b));}
    private static boolean inside(int x,int y){return x>=0&&y>=0&&x<1024&&y<1024;}
    static int boundary(int minute){int b=0;for(int t:BOUNDARIES){if(t>minute)break;b=t;}return b;}
    static int nextBoundary(int minute){
        for(int boundary:BOUNDARIES)if(boundary>minute)return boundary;
        return 1440;
    }
    static int[] route(IntBinaryOperator lot,int home,int from,int to){
        int hx=x(home),hy=y(home);
        if(!inside(hx,hy)||!inside(x(from),y(from))||!inside(x(to),y(to))||distance(home,from)>REACH||distance(home,to)>REACH||lot.applyAsInt(x(from),y(from))<0||lot.applyAsInt(x(to),y(to))<0)return null;
        int start=(y(from)-hy+3)*7+x(from)-hx+3,end=(y(to)-hy+3)*7+x(to)-hx+3;
        int[] parent=new int[49],queue=new int[49];Arrays.fill(parent,-1);
        int head=0,tail=1;queue[0]=start;parent[start]=start;
        while(head<tail&&parent[end]<0){int at=queue[head++],u=at%7,v=at/7;
            for(int d=0;d<4;d++){
                int U=u+(d==0?1:d==2?-1:0),V=v+(d==1?1:d==3?-1:0);
                if(U<0||V<0||U>=7||V>=7||Math.abs(U-3)+Math.abs(V-3)>REACH)continue;
                int next=V*7+U,X=hx+U-3,Y=hy+V-3;
                if(parent[next]<0&&inside(X,Y)&&lot.applyAsInt(X,Y)>=0){parent[next]=at;queue[tail++]=next;}
            }
        }
        if(parent[end]<0)return null;
        int n=1;for(int i=end;i!=start;i=parent[i])n++;
        int[] path=new int[n];for(int i=end,k=n-1;k>=0;k--,i=parent[i])path[k]=pack(hx+i%7-3,hy+i/7-3);
        return path;
    }
    static int blockAt(int[] path,int elapsed){return path[Math.min(path.length-1,Math.max(0,elapsed)/MINUTES_PER_BLOCK)];}
    // Same four exterior tile centres and six-second round trip. The half
    // second at each endpoint plants the feet and turns the entire model.
    static final int LANE_PERIOD=6000, TURN_HALF_MS=250;
    private static final float PI=(float)Math.PI;
    private static int lanePhase(int id,long ms){
        long offset=((long)id*137)&4095;
        return (int)((Math.floorMod(ms,(long)LANE_PERIOD)+offset)%LANE_PERIOD);
    }
    private static float smooth(float u){u=Math.max(0f,Math.min(1f,u));return u*u*(3f-2f*u);}
    private static float travel(int phase){
        return Math.max(0f,Math.min(1f,(phase%3000-TURN_HALF_MS)/2500f));
    }
    private static float position(int phase,float progress){return 3f*(phase<3000?progress:1f-progress);}
    private static float turn(int phase){
        if(phase<TURN_HALF_MS)return PI*(1f+smooth((phase+TURN_HALF_MS)/500f));
        if(phase<3000-TURN_HALF_MS)return 0f;
        if(phase<3000+TURN_HALF_MS)return PI*smooth((phase-3000+TURN_HALF_MS)/500f);
        if(phase<LANE_PERIOD-TURN_HALF_MS)return PI;
        return PI*(1f+smooth((phase-LANE_PERIOD+TURN_HALF_MS)/500f));
    }
    private static float envelope(float u){
        return Math.max(0f,Math.min(1f,8f*Math.min(u,1f-u)));
    }
    private static float stride(float u,float progress){
        if(u<=0f||u>=1f)return 0f;
        return (float)Math.sin(progress*6f*Math.PI)*.42f*envelope(u);
    }
    static float pace(int id,long ms){int phase=lanePhase(id,ms);return position(phase,smooth(travel(phase)));}
    static float facing(int id,long ms){return turn(lanePhase(id,ms));}
    static float swing(int id,long ms){float u=travel(lanePhase(id,ms));return stride(u,smooth(u));}
    // Renderer samples all three from one phase and reuses its output array.
    static void lanePose(int id,long ms,float[] out){
        int phase=lanePhase(id,ms);float u=travel(phase),progress=smooth(u);
        out[0]=position(phase,progress);out[1]=turn(phase);out[2]=stride(u,progress);
        // Positive clearance lifts the right leg. The sign follows the
        // forward velocity of that shoe, a quarter cycle ahead of swing.
        out[3]=-(float)Math.cos(progress*6f*Math.PI)*.105f*envelope(u);
    }
    /** Render-thread clock: freeze the last active pose, without catch-up. */
    static final class LaneClock {
        private boolean active,started;
        private long held,since;
        void setActive(boolean enabled,long now){
            if(active==enabled)return;
            if(enabled){if(!started){held=now;started=true;}since=now;}
            else held=time(now);
            active=enabled;
        }
        boolean started(){return started;}
        long time(long now){return active?held+Math.max(0L,now-since):held;}
    }
    // A step starts when the UI schedules it, not when the GL queue drains.
    static float walkProgress(long issued,long now,int duration){
        if(duration<=0)return 1f;
        if(now<=issued)return 0f;
        return Math.min(1f,(now-issued)/(float)duration);
    }
    // Complete the shortest turn during the first half of a walking step.
    static float walkFacing(float from,float to,float progress){
        if(progress<=0f)return from;
        if(progress>=.5f)return to;
        float delta=to-from;
        if(delta>PI)delta-=2f*PI;
        else if(delta<-PI)delta+=2f*PI;
        float angle=from+delta*smooth(progress*2f);
        if(angle>PI)angle-=2f*PI;
        else if(angle<-PI)angle+=2f*PI;
        return angle;
    }
    // Ease from a neutral stance and return to it at each tile boundary.
    static void walkPose(float t,int parity,float[] out){
        if(t<=0f||t>=1f){out[0]=out[1]=0f;return;}
        float direction=(parity&1)==0?1f:-1f;
        out[0]=direction*.48f*(float)Math.sin(t*Math.PI);
        out[1]=-direction*.12f*(float)Math.sin(2*t*Math.PI);
    }
    static float[] light(int minute){
        int m=Math.floorMod(minute,1440);
        float day=Math.max(0f,Math.min(1f,Math.min((m-300)/180f,(1260-m)/180f)));
        float t=day*day*(3-2*day),warm=(float)Math.sin(Math.PI*t);
        // Warm low-angle light on buildings, cooler open sky after dark.
        return new float[]{.12f+.56f*t+.26f*warm,.18f+.61f*t+.04f*warm,.31f+.58f*t-.09f*warm,
                           .45f+.55f*t+.22f*t*(1f-t),.52f+.48f*t,.69f+.31f*t-.17f*warm};
    }
    private NeighborhoodMotion(){}
}
