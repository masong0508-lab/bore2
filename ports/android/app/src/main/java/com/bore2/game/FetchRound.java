package com.bore2.game;

/** Three timed, aimed throws. Animation time is supplied by the visible view. */
final class FetchRound {
    static final int THROWS=3, RETURN_MS=1800, METER_MS=2000;
    record Target(int lane,int power){}
    record Throw(Target target,int lane,int power,boolean hit,long time){}
    record Outcome(int hits){
        Outcome{if(hits<0||hits>THROWS)throw new IllegalArgumentException("hits");}
        int playGain(){return 12+hits*4;}
        int funGain(){return 10+hits*4;}
    }
    private final Target[] targets=new Target[THROWS];
    private final int tolerance;
    private int count,hits;
    private long readyAt;
    private boolean claimed;
    private Throw last;
    FetchRound(long seed,int trait){
        java.util.Random random=new java.util.Random(seed);
        tolerance=trait==0?14:10;
        for(int i=0;i<THROWS;i++){
            int lane=random.nextInt(3);
            if(i>0&&lane==targets[i-1].lane())lane=(lane+1+random.nextInt(2))%3;
            targets[i]=new Target(lane,30+random.nextInt(56));
        }
    }
    int count(){return count;}
    int hits(){return hits;}
    int tolerance(){return tolerance;}
    Target target(){return targets[Math.min(count,THROWS-1)];}
    Throw last(){return last;}
    boolean ready(long now){return count<THROWS&&now>=readyAt;}
    boolean finished(long now){return count==THROWS&&now>=readyAt;}
    int meter(long now){
        long phase=Math.max(0,now-readyAt)%METER_MS;
        return (int)(Math.min(phase,METER_MS-phase)*100/(METER_MS/2));
    }
    boolean release(int lane,long now){return release(lane,now,now);}
    // Score the marker that was drawn, but start the retrieval at the input time.
    // A sample from an earlier throw or a future frame must never be accepted.
    boolean canRelease(long now,long presented){
        return now>=0&&now<=Long.MAX_VALUE-RETURN_MS&&ready(now)&&presented>=readyAt&&presented<=now;
    }
    boolean release(int lane,long now,long presented){
        if(lane<0||lane>=3||!canRelease(now,presented))return false;
        Target target=target();int power=meter(presented);
        boolean hit=lane==target.lane()&&Math.abs(power-target.power())<=tolerance;
        last=new Throw(target,lane,power,hit,now);count++;if(hit)hits++;
        readyAt=now+RETURN_MS;return true;
    }
    Outcome claim(long now){
        if(claimed||!finished(now))return null;
        claimed=true;return new Outcome(hits);
    }
}
