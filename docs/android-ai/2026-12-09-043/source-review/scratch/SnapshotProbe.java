package com.bore2.game;
import java.lang.management.ManagementFactory;
import java.nio.file.Path;
import java.util.*;
public final class SnapshotProbe {
  static final com.sun.management.ThreadMXBean BEAN=(com.sun.management.ThreadMXBean)ManagementFactory.getThreadMXBean();
  static final long THREAD=Thread.currentThread().getId();
  static volatile long sink;
  record Fixture(int seed,int x,int y,int[] cells,ResidentSchedule.Grid before,ResidentScheduleCandidate.Grid after){}
  static final ArrayList<Fixture> fixtures=new ArrayList<>();
  static long hash(long h,int a,int b,int c){return ((h*31+a)*31+b)*31+c;}
  static long snapshot(Fixture f,boolean candidate,int x,int y,int radius,int day,int minute,int excluded,int roommate){
    long h=0;
    if(candidate)for(var e:f.after.snapshot(f.seed,x,y,radius,day,minute,excluded,roommate))h=hash(h,e.home,e.location,e.phase);
    else for(var e:f.before.snapshot(f.seed,x,y,radius,day,minute,excluded,roommate))h=hash(h,e.home,e.location,e.phase);
    return h;
  }
  static long work(boolean candidate,int radius,int rounds,boolean actors){
    long h=0;
    for(int i=0;i<rounds;i++){
      Fixture f=fixtures.get(i%fixtures.size());
      int minute=6*((i/fixtures.size())%240),day=(i/(fixtures.size()*240))%7;
      int x=f.x,y=f.y,excluded=27787755,roommate=27656683;
      if(actors){
        int[] out=candidate?f.after.streetActors(f.seed,x,y,radius,day,minute,excluded,roommate,16):f.before.streetActors(f.seed,x,y,radius,day,minute,excluded,roommate,16);
        for(int n:out)h=h*31+n;
      }else h=h*31+snapshot(f,candidate,x,y,radius,day,minute,excluded,roommate);
    }
    return h;
  }
  static long[] measure(boolean candidate,int radius,int rounds,boolean actors){
    long cpu=BEAN.getThreadCpuTime(THREAD),bytes=BEAN.getThreadAllocatedBytes(THREAD),h=work(candidate,radius,rounds,actors);
    long used=BEAN.getThreadAllocatedBytes(THREAD)-bytes,cost=BEAN.getThreadCpuTime(THREAD)-cpu;sink=h;
    return new long[]{cost,used,h};
  }
  public static void main(String[] args)throws Exception{
    try(Scanner s=new Scanner(Path.of(args[0]))){while(s.hasNextInt()){
      int seed=s.nextInt(),generation=s.nextInt();s.nextLong();int x=s.nextInt(),y=s.nextInt();int[] cells=new int[441];for(int i=0;i<441;i++)cells[i]=(int)s.nextLong();
      fixtures.add(new Fixture(seed,x,y,cells,ResidentSchedule.Grid.create(x,y,10,cells),ResidentScheduleCandidate.Grid.create(x,y,10,cells)));
    }}
    long checks=0,digest=0;
    for(Fixture f:fixtures)for(int day=0;day<7;day++)for(int minute=0;minute<1440;minute++)for(int radius:new int[]{0,2,4}){
      for(int offset:new int[]{0}){
        int x=f.x+offset,y=f.y,excluded=27787755,roommate=27656683;
        long a=snapshot(f,false,x,y,radius,day,minute,excluded,roommate),b=snapshot(f,true,x,y,radius,day,minute,excluded,roommate);
        if(a!=b)throw new AssertionError("Mismatch at "+x+","+y+" / "+day+" / "+minute+" / "+radius);
        digest=digest*31+a;checks++;
      }
    }
    System.out.println("Differential native snapshots: "+checks+", digest "+Long.toUnsignedString(digest,16));
    BEAN.setThreadAllocatedMemoryEnabled(true);BEAN.setThreadCpuTimeEnabled(true);
    for(int radius:new int[]{0,2})for(boolean actors:new boolean[]{false,true}){
      for(int i=0;i<4;i++){work(false,radius,20000,actors);work(true,radius,20000,actors);}
      long[][] old=new long[7][],now=new long[7][];
      for(int i=0;i<7;i++){
        if(i%2==0){old[i]=measure(false,radius,100000,actors);now[i]=measure(true,radius,100000,actors);}
        else{now[i]=measure(true,radius,100000,actors);old[i]=measure(false,radius,100000,actors);}
        if(old[i][2]!=now[i][2])throw new AssertionError("Workload output mismatch");
      }
      System.out.println("radius="+radius+" actors="+actors+" baseline="+Arrays.deepToString(old)+" candidate="+Arrays.deepToString(now));
    }
  }
}
