package com.bore2.game;

import java.util.ArrayList;
import java.util.Arrays;

/** Differential checks against the production implementation preceding the cache. */
public final class ResidentScheduleCacheTest {
    private static long checks,hash=0xcbf29ce484222325L;
    private static int key(int x,int y){return x|(y<<16);}
    private static int code(int lot){return 2|(lot<<3);}
    private static void check(boolean ok,String message){checks++;if(!ok)throw new AssertionError(message);}
    private static void digest(int n){hash=(hash^n)*0x100000001b3L;}
    static final class Fixture {
        final int cx,cy;
        final int[] cells,homes;
        final ResidentSchedule.Grid actual;
        final ResidentScheduleBaseline.Grid expected;
        Fixture(int kind){
            cx=kind==3?10:kind==4?1013:100;cy=cx;cells=new int[441];
            int[] lots={0,0,0,1,2,3,4,5,6,7,8,9,10,11,13,16,17,18,20,21,22,23,25,27,29,30,31,33,34};
            for(int y=0;y<21;y++)for(int x=0;x<21;x++){
                int h=ResidentSchedule.mix(key(cx+x-10,cy+y-10)^42);
                cells[y*21+x]=kind==0?code(0):(h&15)==0?0:code(lots[(h>>>4)%lots.length]);
                if(kind==2&&x==11&&y!=10)cells[y*21+x]=0;
            }
            int x=kind==3?0:kind==4?1020:100,y=x;
            homes=new int[]{key(x,y),key(x+3,y),key(x,y+3),key(x+1,y+1),key(x+2,y+2)};
            if(kind==0){
                put(100,98,9);put(101,99,6);put(99,99,21);put(99,100,27);
                put(101,100,16);put(100,102,22);put(98,101,11);put(102,101,23);
            }
            for(int home:homes)put(ResidentSchedule.x(home),ResidentSchedule.y(home),1);
            actual=ResidentSchedule.Grid.create(cx,cy,10,cells);
            expected=ResidentScheduleBaseline.Grid.create(cx,cy,10,cells);
            check(actual!=null&&expected!=null,"fixture grid");
        }
        private void put(int x,int y,int lot){cells[(y-cy+10)*21+x-cx+10]=code(lot);}
        void point(int seed,int identity,int residence,int day,int minute){
            same(actual.whereAt(seed,identity,residence,day,minute),expected.whereAt(seed,identity,residence,day,minute),"destination");
            same(actual.locatedAt(seed,identity,residence,day,minute),expected.locatedAt(seed,identity,residence,day,minute),"commute");
        }
    }
    private static void same(ResidentSchedule.Entry a,ResidentScheduleBaseline.Entry b,String what){
        check((a==null)==(b==null),what+" null status");
        if(a==null){digest(-1);return;}
        check(a.home==b.home&&a.location==b.location&&a.phase==b.phase,what+" identity/location/phase");
        digest(a.home);digest(a.location);digest(a.phase);
    }
    private static void snapshots(Fixture f,int seed,int x,int y,int radius,int day,int minute,int excluded,int roommate){
        ArrayList<ResidentSchedule.Entry> a=f.actual.snapshot(seed,x,y,radius,day,minute,excluded,roommate);
        ArrayList<ResidentScheduleBaseline.Entry> b=f.expected.snapshot(seed,x,y,radius,day,minute,excluded,roommate);
        check(a.size()==b.size(),"snapshot size");
        for(int i=0;i<a.size();i++)same(a.get(i),b.get(i),"snapshot order");
        int[] av=f.actual.streetActors(seed,x,y,radius,day,minute,excluded,roommate,16);
        int[] bv=f.expected.streetActors(seed,x,y,radius,day,minute,excluded,roommate,16);
        check(Arrays.equals(av,bv),"street identities/positions/order");
        for(int n:av)digest(n);
        // Output arrays still belong to the caller; mutating one must not poison a cache.
        if(av.length>0){av[0]=-1;check(Arrays.equals(f.actual.streetActors(seed,x,y,radius,day,minute,excluded,roommate,16),bv),"caller-owned street snapshot");}
    }
    public static void main(String[] args){
        int[] seeds={0,1234,-173};
        for(int kind=0;kind<5;kind++){
            Fixture f=new Fixture(kind);
            for(int seed:seeds)for(int day=0;day<7;day++)for(int minute=0;minute<1440;minute++)
                for(int home:f.homes)f.point(seed,home,home,day,minute);
            // The same identity moves, returns, changes seed and switches weekdays.
            for(int seed:seeds)for(int day=0;day<7;day++)for(int minute=0;minute<1440;minute+=3){
                int identity=f.homes[1],residence=f.homes[0];
                f.point(seed,identity,residence,day,minute);
                f.point(seed^117,identity,residence,(day+2)%7,minute);
                f.point(seed,f.homes[2],residence,day,minute);
                f.point(seed,identity,residence,day,minute);
                f.point(seed,identity,identity,day,minute);
            }
            for(int day:new int[]{0,6})for(int minute:new int[]{419,420,479,480,486,515,540,599,600,659,660,719,720,726,779,780,786,959,960,1019,1020,1026,1139,1140,1146,1259,1260,1266,1319,1320,1380})
                for(int offset:new int[]{-2,0,2})for(int radius:new int[]{0,2})
                    snapshots(f,1234,f.cx+offset,f.cy,radius,day,minute,f.homes[0],f.homes[1]);
            for(int minute:new int[]{Integer.MIN_VALUE,-1,0,1439,1440,Integer.MAX_VALUE})
                for(int day:new int[]{Integer.MIN_VALUE,-1,0,6,7,Integer.MAX_VALUE})
                    f.point(1234,f.homes[0],f.homes[0],day,minute);
            for(int residence:new int[]{-1,key(1024,1024),key(f.cx+10,f.cy+10)})f.point(1234,f.homes[0],residence,0,1026);
            // A fresh terrain snapshot must not reuse decisions from an older grid.
            int[] empty=new int[441];
            ResidentSchedule.Grid cleared=ResidentSchedule.Grid.create(f.cx,f.cy,10,empty);
            check(cleared.located(1234,f.homes[0],0,540)==null,"replaced terrain invalidates residency");
        }
        check(ResidentSchedule.Grid.create(100,100,2,new int[25])==null,"small grid rejected");
        check(ResidentSchedule.Grid.create(100,100,17,new int[1225])==null,"large grid rejected");
        System.out.println("ResidentSchedule cache: "+checks+" exact checks, digest "+Long.toUnsignedString(hash,16)+" PASS");
    }
}
