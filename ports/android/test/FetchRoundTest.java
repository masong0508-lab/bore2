package com.bore2.game;

public final class FetchRoundTest {
    private static int checks;
    private static void check(boolean ok,String why){if(!ok)throw new AssertionError(why);checks++;}
    public static void main(String[] args){
        for(int trait=0;trait<4;trait++)for(int seed=0;seed<256;seed++)for(int desired=0;desired<=3;desired++){
            FetchRound round=new FetchRound(seed,trait),same=new FetchRound(seed,trait);
            check(round.tolerance()==(trait==0?14:10),"trait tolerance");
            long time=0;int previous=-1;
            for(int i=0;i<3;i++){
                FetchRound.Target target=round.target();
                check(target.equals(same.target())&&target.lane()!=previous,"seeded distinct targets");
                check(target.power()>=30&&target.power()<=85,"reachable power");
                check(round.claim(time)==null&&round.ready(time),"no early reward");
                check(!round.release(-1,time)&&!round.release(3,time),"invalid lanes");
                int lane=i<desired?target.lane():(target.lane()+1)%3;
                long release=time+target.power()*10L;
                check(round.meter(release)==target.power(),"aim meter timing");
                check(round.release(lane,release)&&same.release(lane,release),"legal throw");
                check(round.last().hit()==(i<desired),"aim determines success");
                check(!round.release(lane,release)&&!round.ready(release+FetchRound.RETURN_MS-1),"no duplicate during return");
                check(round.claim(release)==null,"no reward before dog returns");
                time=release+FetchRound.RETURN_MS;previous=target.lane();
            }
            check(round.finished(time)&&!round.release(0,time),"completed round locked");
            FetchRound.Outcome outcome=round.claim(time);
            check(outcome!=null&&outcome.hits()==desired,"correct score");
            check(outcome.playGain()==12+4*desired&&outcome.funGain()==10+4*desired,"bounded gains");
            check(round.claim(time)==null,"exactly once");
        }
        FetchRound round=new FetchRound(19,0);
        check(round.meter(0)==0&&round.meter(1000)==100&&round.meter(2000)==0,"continuous triangular meter");
        check(!round.release(1,Long.MAX_VALUE)&&!round.release(1,-1),"invalid time");
        System.out.println("FetchRound: "+checks+" checks PASS");
    }
}
