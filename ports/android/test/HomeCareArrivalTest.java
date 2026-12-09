package com.bore2.game;

import static com.bore2.game.HomeCare.*;

public final class HomeCareArrivalTest {
    static final int SEED=1234, RENT=27787755, MEMBER=27656683;
    static final String PREFIX="1,1234,27787755,27656683,";
    static final String START="30,100,26,0,0,0";
    static final Schedule DALE_LUNCH=(day,m)->m<720?WORK:m<756?COMMUTE:m<780?LUNCH:COMMUTE;

    static HomeCare seeded(String suffix){
        HomeCare care=new HomeCare();
        care.load(PREFIX+suffix,SEED,RENT,MEMBER);
        return care;
    }
    static void expect(HomeCare care,String suffix,String why){
        equal(PREFIX+suffix,care.save(SEED,RENT,MEMBER),why);
    }
    static void equal(String want,String got,String why){
        if(!want.equals(got))throw new AssertionError(why+": expected "+want+" got "+got);
    }
    static void advance(HomeCare care,int day,int start,int elapsed,int trait,Schedule schedule){
        care.advance(day,start,elapsed,true,true,trait,schedule);
    }
    private static void dale(){
        HomeCare whole=seeded(START);
        advance(whole,2,719,61,10,DALE_LUNCH);
        expect(whole,"33,84,50,0,1,2","Dale eats at 12:36 between commute hours");
        for(int split=719;split<=780;split++){
            HomeCare first=seeded(START);
            advance(first,2,719,split-719,10,DALE_LUNCH);
            HomeCare loaded=new HomeCare();
            loaded.load(first.save(SEED,RENT,MEMBER),SEED,RENT,MEMBER);
            advance(loaded,2,split,780-split,10,DALE_LUNCH);
            expect(loaded,"33,84,50,0,1,2","Dale split/reload at "+split);
        }
    }
    private static void transition(int before,int after,String initial,String expected){
        HomeCare care=seeded(initial);
        advance(care,2,735,14,10,(d,m)->m<744?before:after);
        expect(care,expected,"off-hour phase "+before+" to "+after);
    }
    private static void controls(){
        String hungry="33,100,10,0,0,0",ate="33,100,50,0,1,2";
        for(int after:new int[]{LUNCH,LEISURE,HOME})transition(COMMUTE,after,hungry,ate);
        for(int after:new int[]{AWAY,SLEEP,WORK,COMMUTE})transition(COMMUTE,after,hungry,hungry);
        for(int before:new int[]{WORK,LEISURE,HOME,LUNCH,SLEEP,AWAY})transition(before,LUNCH,hungry,hungry);
        for(int after:new int[]{HOME,LUNCH,LEISURE})transition(COMMUTE,after,"33,100,90,0,0,0","33,100,90,0,0,0");
        transition(COMMUTE,HOME,"33,20,26,0,0,0","33,20,26,0,0,0");
        transition(COMMUTE,HOME,"33,20,25,0,0,0","33,20,65,0,1,2");
        transition(COMMUTE,LUNCH,"33,20,0,1,1000000,1","33,20,40,1,1000000,2");

        HomeCare one=seeded("30,15,26,0,0,0");
        advance(one,5,525,15,10,(d,m)->m<540?COMMUTE:HOME);
        expect(one,"33,12,58,0,1,2","hourly home arrival debits before choosing once");

        HomeCare invalid=seeded(START);
        Schedule unused=(d,m)->{throw new AssertionError("unnecessary schedule query");};
        invalid.advance(0,719,61,false,true,unused);
        invalid.advance(2,720,35,true,false,unused);
        for(int[] args:new int[][]{{-1,719,61},{7,719,61},{0,-1,61},{0,1440,61},{0,719,0},{0,719,-1}})
            advance(invalid,args[0],args[1],args[2],10,unused);
        expect(invalid,START,"invalid and inactive spans preserve legacy save");
        advance(invalid,2,719,61,10,null);
        expect(invalid,"33,100,26,0,0,0","null schedule retains property condition only");
        HomeCare healthy=seeded("30,100,100,0,0,0");
        advance(healthy,2,725,34,7,unused);
        expect(healthy,"30,100,100,0,0,0","satisfied sub-hour span");
    }
    /** Reference model samples every minute and never consults an interval hint. */
    static final class MinuteOracle {
        int dirt=30,energy=100,food=26,chores,meals,last;

        void run(int weekday,int start,int elapsed,int trait,Schedule points){
            int previous=points.phase(weekday,start);
            for(int i=1;i<=elapsed;i++){
                int t=start+i,minute=t%1440,phase=points.phase((weekday+t/1440)%7,minute);
                if(minute%60==0){
                    if(minute%180==0)dirt=Math.min(100,dirt+3);
                    food=Math.max(0,food-(phase==SLEEP?3:8));
                    if(phase!=SLEEP)energy=Math.max(0,energy-(phase==WORK||phase==COMMUTE?8:3));
                    int choice=HomeRoutine.choose(phase,minute,trait,food,energy,dirt);
                    switch(choice){
                        case HomeRoutine.SLEEP: energy=Math.min(100,energy+12);break;
                        case HomeRoutine.REST: energy=Math.min(100,energy+25);last=3;break;
                        case HomeRoutine.CLEAN:
                            dirt=Math.max(0,dirt-12);energy=Math.max(0,energy-8);chores++;last=1;break;
                        case HomeRoutine.MEAL: eat();break;
                        default: break;
                    }
                }else if(previous==COMMUTE&&(phase==HOME||phase==LEISURE||phase==LUNCH)){
                    if(HomeRoutine.choose(phase,minute,trait,food,energy,dirt)==HomeRoutine.MEAL)eat();
                }
                previous=phase;
            }
        }
        void eat(){food=Math.min(100,food+40);meals++;last=2;}
        String suffix(){return dirt+","+energy+","+food+","+chores+","+meals+","+last;}
    }
    private static void interruptions(){
        for(int hint:new int[]{Integer.MIN_VALUE,-1,0,1,1441,Integer.MAX_VALUE}){
            Schedule interrupted=new Schedule(){
                public int phase(int day,int m){return DALE_LUNCH.phase(day,m);}
                public int stableUntil(int day,int m,int phase){
                    return hint==0?m:hint==1?m+1:hint;
                }
            };
            HomeCare care=seeded(START);
            advance(care,2,719,61,10,interrupted);
            expect(care,"33,84,50,0,1,2","conservative or invalid interval hint "+hint);
        }
        HomeCare foodie=seeded("33,100,65,0,0,0");
        if(!foodie.wantsMeal(7)||foodie.wantsMeal(10))throw new AssertionError("trait-specific appetite");
        advance(foodie,2,744,1,7,(d,m)->m==744?COMMUTE:LEISURE);
        expect(foodie,"33,100,100,0,1,2","Foodie's earlier appetite and bounded meal");
    }
    public static void main(String[] args){
        dale();
        controls();
        interruptions();
        System.out.println("HomeCareArrival: transition controls and all 62 Dale reloads PASS");
    }
}
