package com.bore2.game;
import java.nio.file.Path;
import java.util.*;
public final class SnapshotExactTest {
  static long assertions, snapshots, actors;
  static long digest=0xcbf29ce484222325L;
  static void check(boolean ok,String message){assertions++;if(!ok)throw new AssertionError(message);}
  static void mix(int n){digest=(digest^n)*0x100000001b3L;}
  static void compare(ResidentSchedule.Grid a,ResidentScheduleCandidate.Grid b,int seed,int x,int y,int radius,int day,int minute,int excluded,int roommate,boolean streets){
    var left=a.snapshot(seed,x,y,radius,day,minute,excluded,roommate);
    var right=b.snapshot(seed,x,y,radius,day,minute,excluded,roommate);
    check(left.size()==right.size(),"size");mix(left.size());snapshots++;
    for(int i=0;i<left.size();i++){
      var p=left.get(i);var q=right.get(i);
      check(p.home==q.home&&p.location==q.location&&p.phase==q.phase,"ordered entry "+i+" @ "+x+","+y+" / "+day+" / "+minute);
      mix(p.home);mix(p.location);mix(p.phase);
    }
    if(streets){
      int[] l=a.streetActors(seed,x,y,radius,day,minute,excluded,roommate,16),r=b.streetActors(seed,x,y,radius,day,minute,excluded,roommate,16);
      check(Arrays.equals(l,r),"street identity/position/order");for(int n:l)mix(n);actors++;
    }
  }
  public static void main(String[] args)throws Exception{
    try(Scanner s=new Scanner(Path.of(args[0]))){while(s.hasNextInt()){
      int seed=s.nextInt(),generation=s.nextInt();s.nextLong();int x=s.nextInt(),y=s.nextInt();int[] cells=new int[441];for(int i=0;i<441;i++)cells[i]=(int)s.nextLong();
      var a=ResidentSchedule.Grid.create(x,y,10,cells);var b=ResidentScheduleCandidate.Grid.create(x,y,10,cells);
      for(int day=0;day<7;day++)for(int minute=0;minute<1440;minute++)for(int radius:new int[]{0,2,4}){
        compare(a,b,seed,x,y,radius,day,minute,27787755,27656683,minute%6==0);
        if(x==10||x==1013){int edge=x==10?0:1023;compare(a,b,seed,edge,edge,radius,day,minute,-1,-1,minute%6==0);}
      }
    }}
    for(int kind=0;kind<5;kind++){
      var f=new ResidentScheduleCacheTest.Fixture(kind);var a=f.actual;var b=ResidentScheduleCandidate.Grid.create(f.cx,f.cy,10,f.cells);
      for(int seed:new int[]{0,1234,-173})for(int day:new int[]{0,4,5,6})for(int minute=0;minute<1440;minute+=6)for(int radius=0;radius<=4;radius++){
        int off=4-radius;
        for(int direction:new int[]{-1,0,1})compare(a,b,seed,f.cx+off*direction,f.cy,radius,day,minute,f.homes[0],f.homes[1],true);
      }
      for(int day:new int[]{-1,7})for(int minute:new int[]{Integer.MIN_VALUE,-1,1440,Integer.MAX_VALUE})for(int radius:new int[]{-1,0,2,4,5})
        compare(a,b,1234,f.cx,f.cy,radius,day,minute,f.homes[0],f.homes[1],true);
    }
    System.out.println("Exact ordered comparisons PASS: "+assertions+" assertions; "+snapshots+" snapshots; "+actors+" street arrays; digest "+Long.toUnsignedString(digest,16));
  }
}
