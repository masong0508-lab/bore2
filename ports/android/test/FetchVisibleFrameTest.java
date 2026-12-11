package com.bore2.game;

public final class FetchVisibleFrameTest {
    private static int checks;
    private static void check(boolean b,String why){if(!b)throw new AssertionError(why);checks++;}
    public static void main(String[] args){
        for(int seed=0;seed<256;seed++)for(int trait=0;trait<4;trait++)for(int delay:new int[]{0,16,40,125,250,500,1000}){
            FetchRound game=new FetchRound(seed,trait);
            long ready=0;
            for(int throwIndex=0;throwIndex<3;throwIndex++){
                FetchRound.Target target=game.target();
                long drawn=ready+target.power()*10L,now=drawn+delay;
                check(!game.release(target.lane(),now,ready-1),"previous frame rejected");
                check(!game.release(target.lane(),now,now+1),"future frame rejected");
                check(game.count()==throwIndex,"invalid inputs do not consume a throw");
                check(game.canRelease(now,drawn)&&game.release(target.lane(),now,drawn),"visible target accepted");
                FetchRound.Throw result=game.last();
                check(result.power()==target.power()&&result.hit()&&result.time()==now,"score visible meter, animate from touch");
                check(!game.canRelease(now+FetchRound.RETURN_MS-1,drawn),"retrieval blocks next throw");
                ready=now+FetchRound.RETURN_MS;
                check(!game.canRelease(ready,drawn),"stale sample cannot release next throw");
            }
            check(game.finished(ready)&&game.claim(ready).hits()==3&&game.claim(ready)==null,"one finished reward");
        }
        FetchRound miss=new FetchRound(17,0);
        FetchRound.Target target=miss.target();
        check(miss.release(target.lane(),target.power()*10L,0)&&!miss.last().hit(),"cannot score invisible later marker");
        System.out.println("FetchVisibleFrame: "+checks+" visible input, latency and once-only reward checks PASS");
    }
}
