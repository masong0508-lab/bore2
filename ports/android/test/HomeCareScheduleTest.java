package com.bore2.game;

import static com.bore2.game.HomeCare.*;
import static com.bore2.game.HomeCareArrivalTest.*;

public final class HomeCareScheduleTest {
    private static void check(boolean value,String reason){if(!value)throw new AssertionError(reason);}

    // Radius-three lots around Dale's lease, from ai_fixture.c, seed 1234 / generation 9.
    private static ResidentSchedule.Grid daleGrid(){
        int[] lots={
            1,1,0,2,20,0,4, 0,2,3,4,3,21,14, 20,0,16,3,16,3,29,
            20,0,3,4,3,5,15, 2,20,4,3,5,3,21, 1,0,3,16,16,16,14, 16,1,11,8,29,12,6
        };
        for(int i=0;i<lots.length;i++)lots[i]=2|(lots[i]<<3);
        return ResidentSchedule.Grid.create(491,424,3,lots);
    }
    private static void fixture(ResidentSchedule.Grid grid){
        HomeCareSchedule adapter=new HomeCareSchedule(grid,SEED,MEMBER,RENT);
        for(int[] row:new int[][]{
            {719,WORK,488,424},{738,COMMUTE,491,424},{755,COMMUTE,493,424},
            {756,LUNCH,494,424},{779,LUNCH,494,424},{780,COMMUTE,494,424},{1272,HOME,491,424}
        }){
            ResidentSchedule.Entry e=grid.locatedAt(SEED,MEMBER,RENT,2,row[0]);
            check(e.home==MEMBER&&e.location==ResidentSchedule.pack(row[2],row[3]),"Dale identity and waypoint "+row[0]);
            check(adapter.phase(2,row[0])==row[1],"Dale phase "+row[0]);
        }
        HomeCare actual=seeded(START);
        advance(actual,2,719,61,10,adapter);
        expect(actual,"33,84,50,0,1,2","real-grid historical Dale lunch");
        for(int m=719;m<=780;m++){
            HomeCare first=seeded(START);
            advance(first,2,719,m-719,10,adapter);
            HomeCare loaded=new HomeCare();
            loaded.load(first.save(SEED,RENT,MEMBER),SEED,RENT,MEMBER);
            advance(loaded,2,m,780-m,10,new HomeCareSchedule(grid,SEED,MEMBER,RENT));
            expect(loaded,"33,84,50,0,1,2","production interval split/reload "+m);
        }

        for(String[] control:new String[][]{
            {"30,100,10,0,0,0","33,92,42,0,1,2"},
            {"6,100,100,0,0,0","9,92,92,0,0,0"},
            {"6,15,50,0,0,0","9,7,42,0,0,0"}
        }){
            HomeCare home=seeded(control[0]);
            advance(home,2,1257,15,10,adapter);
            expect(home,control[1],"21:12 home arrival");
        }
        HomeCare installed=seeded("33,92,10,0,0,0");
        advance(installed,2,726,15,10,adapter);
        expect(installed,"33,92,10,0,0,0","12:21 rental waypoint");
        advance(installed,2,741,15,10,adapter);
        expect(installed,"33,92,50,0,1,2","12:36 actual lunch");
        advance(installed,2,756,30,10,adapter);
        expect(installed,"33,84,42,0,1,2","13:06 no replay");

        check(adapter.phase(2,756)==LUNCH&&adapter.stableUntil(2,756,LUNCH)==780,"lunch interval");
        check(adapter.stableUntil(3,756,LUNCH)==757&&adapter.stableUntil(2,757,LUNCH)==758
            &&adapter.stableUntil(2,756,HOME)==757,"mismatched interval request");
        check(adapter.phase(7,756)==AWAY&&adapter.phase(2,1440)==AWAY,"invalid date");
        for(HomeCareSchedule missing:new HomeCareSchedule[]{
            new HomeCareSchedule(null,SEED,MEMBER,RENT), new HomeCareSchedule(grid,SEED,-1,RENT),
            new HomeCareSchedule(grid,SEED,MEMBER,ResidentSchedule.pack(500,500))
        }){
            check(missing.phase(2,756)==AWAY&&missing.stableUntil(2,756,AWAY)==757,"missing location");
        }
    }
    private static void guard(){
        for(int[] row:new int[][]{
            {754,1,0},{754,2,1},{755,1,1},{756,1,0},{756,23,0},{779,7,1},
            {1439,426,0},{1439,427,1},{0,425,0},{0,426,1},{-1,3600,0},
            {1440,1,0},{755,0,0},{755,-1,0},{1439,Integer.MAX_VALUE,1}
        })check(HomeCareSchedule.mayArrive(row[0],row[1])==(row[2]==1),"arrival clock at "+row[0]+" + "+row[1]);
    }
    private static final class Counting implements Schedule {
        final Schedule source;
        int calls;
        Counting(Schedule source){this.source=source;}
        public int phase(int d,int m){calls++;return source.phase(d,m);}
        public int stableUntil(int d,int m,int p){return source.stableUntil(d,m,p);}
    }
    private static void weekly(ResidentSchedule.Grid grid){
        int min=Integer.MAX_VALUE,max=0,arrivals=0,total=0,pointTotal=0;
        for(int trait=0;trait<16;trait++){
            int seed=0;
            while(ResidentSchedule.trait(seed,MEMBER)!=trait)seed++;
            final int world=seed;
            Schedule point=(d,m)->grid.locatedAt(world,MEMBER,RENT,d,m).phase;
            int previous=point.phase(6,1439);
            for(int d=0;d<7;d++)for(int m=0;m<1440;m++){
                int p=point.phase(d,m);
                if(m%60!=0&&previous==COMMUTE&&(p==HOME||p==LUNCH||p==LEISURE)){
                    check(HomeCareSchedule.mayArrive(m-1,1),"pruned actual off-hour arrival");
                    arrivals++;
                }
                previous=p;
            }
            Schedule adapter=new HomeCareSchedule(grid,world,MEMBER,RENT);
            Schedule interrupted=new Schedule(){
                public int phase(int d,int m){return adapter.phase(d,m);}
                public int stableUntil(int d,int m,int p){
                    // Providers may stop early, even after one minute of a long settled span.
                    return Math.min(adapter.stableUntil(d,m,p),m+1+(d*11+m*3)%17);
                }
            };
            Counting optimized=new Counting(adapter),points=new Counting(point);
            MinuteOracle oracle=new MinuteOracle();
            HomeCare whole=seeded(START),baseline=seeded(START),chunked=seeded(START);
            advance(whole,6,1435,Integer.MAX_VALUE,trait,optimized);
            advance(baseline,6,1435,10080,trait,points);
            for(int elapsed=0;elapsed<10080;){
                int size=Math.min(10080-elapsed,1+(elapsed+31*trait)%89);
                int t=1435+elapsed,d=(6+t/1440)%7,m=t%1440;
                oracle.run(d,m,size,trait,point);
                advance(chunked,d,m,size,trait,interrupted);
                expect(chunked,oracle.suffix(),"weekly partition trait "+trait+" minute "+t);
                elapsed+=size;
            }
            expect(whole,oracle.suffix(),"capped week with interval hints trait "+trait);
            expect(baseline,oracle.suffix(),"point-only week trait "+trait);
            check(optimized.calls<=700&&points.calls==10081,"weekly point lookup budget");
            min=Math.min(min,optimized.calls);max=Math.max(max,optimized.calls);
            total+=optimized.calls;pointTotal+=points.calls;
        }
        check(arrivals>0,"weekly matrix covers arrivals");
        System.out.println("Weekly fixture: "+arrivals+" actual off-hour arrivals allowed; 16 weeks, interval points "
            +min+".."+max+" ("+total+" total), point-only "+pointTotal);
    }
    private static void settled(){
        int[] cells=new int[49];
        cells[24]=2|(4<<3);
        ResidentSchedule.Grid grid=ResidentSchedule.Grid.create(491,424,3,cells);
        Counting adapter=new Counting(new HomeCareSchedule(grid,SEED,MEMBER,RENT));
        HomeCare care=seeded(START);
        advance(care,0,0,419,10,adapter);
        expect(care,"36,100,8,0,0,0","settled sleep across six hourly decisions");
        check(adapter.calls==1,"one settled point covers all hours before 07:00");
    }
    public static void main(String[] args){
        ResidentSchedule.Grid grid=daleGrid();
        fixture(grid);guard();weekly(grid);settled();
        System.out.println("HomeCareSchedule: effective residence, stable bounds, guard and minute oracle PASS");
    }
}
