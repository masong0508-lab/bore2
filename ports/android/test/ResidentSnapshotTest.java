package com.bore2.game;

import java.util.ArrayList;
import java.util.Arrays;

/** Run through run_resident_snapshot.py; its counter is injected into temporary source only. */
public final class ResidentSnapshotTest {
    static int scheduleEvaluations;
    private static int checks;

    private static void check(boolean condition,String message){
        checks++;
        if(!condition)throw new AssertionError(message);
    }

    private static int key(int x,int y){return x|(y<<16);}

    private static int snapshot(int cx,int cy,int x,int y,int radius,int excluded,int roommate){
        int[] cells=new int[441];
        Arrays.fill(cells,2|(1<<3));
        ResidentSchedule.Grid grid=ResidentSchedule.Grid.create(cx,cy,10,cells);
        boolean shared=Household.local(roommate,excluded);
        int expectedCalls=shared?1:0;
        ArrayList<Integer> expected=new ArrayList<>();

        // Exhaust the terrain independently of the production scan. A home
        // matters only when its nearest point in the view is within REACH.
        for(int homeY=cy-10;homeY<=cy+10;homeY++)for(int homeX=cx-10;homeX<=cx+10;homeX++){
            int home=key(homeX,homeY);
            if(home==excluded||(shared&&home==roommate))continue;
            int dx=Math.max(0,Math.abs(homeX-x)-radius);
            int dy=Math.max(0,Math.abs(homeY-y)-radius);
            if(dx+dy<=ResidentSchedule.REACH)expectedCalls++;
            if(Math.abs(homeX-x)<=radius&&Math.abs(homeY-y)<=radius)expected.add(home);
        }
        if(shared&&Math.abs(ResidentSchedule.x(excluded)-x)<=radius&&
                Math.abs(ResidentSchedule.y(excluded)-y)<=radius)expected.add(roommate);

        scheduleEvaluations=0;
        var roster=grid.snapshot(1234,x,y,radius,0,450,excluded,roommate);
        check(scheduleEvaluations==expectedCalls,"schedule evaluations r="+radius+" @ "+x+","+y+
                ": expected "+expectedCalls+" got "+scheduleEvaluations);
        check(roster.size()==expected.size(),"literal roster size");
        for(int i=0;i<roster.size();i++){
            var entry=roster.get(i);
            int home=expected.get(i),location=shared&&home==roommate?excluded:home;
            check(entry.home==home&&entry.location==location&&entry.phase==ResidentSchedule.HOME,
                    "literal ordered resident identity/location/phase");
        }
        return scheduleEvaluations;
    }

    public static void main(String[] args){
        check(snapshot(100,100,100,100,0,-1,-1)==25,"venue snapshot evaluates 25 homes");
        check(snapshot(100,100,100,100,2,-1,-1)==97,"street snapshot evaluates 97 homes");
        for(int radius=0;radius<=4;radius++){
            snapshot(100,100,100,100,radius,-1,-1);
            snapshot(100,100,100,100,radius,key(100,100),-1);
            snapshot(100,100,100,100,radius,key(100,100),key(101,100));
            snapshot(10,10,0,0,radius,-1,-1);
            snapshot(10,10,0,10,radius,-1,-1);
            snapshot(1013,1013,1023,1023,radius,-1,-1);
            snapshot(1013,1013,1023,1013,radius,-1,-1);
        }
        System.out.println("Resident snapshot operation bound: "+checks+
                " checks PASS (25 venue / 97 street evaluations; literal rosters, leases, roommates and edges)");
    }
}
