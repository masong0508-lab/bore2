package com.bore2.game;

import java.lang.management.ManagementFactory;
import java.util.Arrays;

/** Optional desktop-JVM benchmark of actual production methods, never an Android FPS test. */
public final class ResidentScheduleBenchmark {
    private static final com.sun.management.ThreadMXBean BEAN=
        (com.sun.management.ThreadMXBean)ManagementFactory.getThreadMXBean();
    @SuppressWarnings("deprecation")
    private static final long THREAD=Thread.currentThread().getId();
    private static volatile long sink;
    private static volatile Object retainedGrid;
    private interface Task {long run();}
    private record Sample(long cpuNanos,long wallNanos,long bytes,long checksum){}
    private static Sample measure(Task task){
        long cpu=BEAN.getThreadCpuTime(THREAD),bytes=BEAN.getThreadAllocatedBytes(THREAD),wall=System.nanoTime();
        long checksum=task.run();
        long elapsed=System.nanoTime()-wall,used=BEAN.getThreadAllocatedBytes(THREAD)-bytes,cost=BEAN.getThreadCpuTime(THREAD)-cpu;
        sink=checksum;return new Sample(cost,elapsed,used,checksum);
    }
    private static long mix(long hash,int a,int b,int c){return ((hash*31+a)*31+b)*31+c;}
    private static long located(ResidentSchedule.Grid grid,int[] homes,int rounds){
        long hash=0;
        for(int day=0;day<rounds;day++)for(int minute=0;minute<1440;minute++)for(int home:homes){
            ResidentSchedule.Entry e=grid.located(1234,home,day%7,minute);
            hash=e==null?hash*31-1:mix(hash,e.home,e.location,e.phase);
        }
        return hash;
    }
    private static long located(ResidentScheduleBaseline.Grid grid,int[] homes,int rounds){
        long hash=0;
        for(int day=0;day<rounds;day++)for(int minute=0;minute<1440;minute++)for(int home:homes){
            ResidentScheduleBaseline.Entry e=grid.located(1234,home,day%7,minute);
            hash=e==null?hash*31-1:mix(hash,e.home,e.location,e.phase);
        }
        return hash;
    }
    private static long actors(ResidentSchedule.Grid grid,int[] homes,int rounds){
        long hash=0;
        for(int i=0;i<rounds;i++){
            int minute=420+6*(i%150),day=(i/150)%7,offset=(i%3)-1;
            int[] actors=grid.streetActors(1234,100+offset,100,2,day,minute,homes[0],homes[1],16);
            for(int n:actors)hash=hash*31+n;
        }
        return hash;
    }
    private static long actors(ResidentScheduleBaseline.Grid grid,int[] homes,int rounds){
        long hash=0;
        for(int i=0;i<rounds;i++){
            int minute=420+6*(i%150),day=(i/150)%7,offset=(i%3)-1;
            int[] actors=grid.streetActors(1234,100+offset,100,2,day,minute,homes[0],homes[1],16);
            for(int n:actors)hash=hash*31+n;
        }
        return hash;
    }
    private static long cold(boolean candidate,int[] cells,int[] homes,int rounds,boolean snapshot){
        long hash=0;
        for(int i=0;i<rounds;i++){
            if(candidate){
                ResidentSchedule.Grid grid=ResidentSchedule.Grid.create(100,100,10,cells);retainedGrid=grid;
                if(snapshot){for(int n:grid.streetActors(1234,100,100,2,0,480,homes[0],homes[1],16))hash=hash*31+n;}
                else hash=hash*31+grid.lot(100,100);
            }else{
                ResidentScheduleBaseline.Grid grid=ResidentScheduleBaseline.Grid.create(100,100,10,cells);retainedGrid=grid;
                if(snapshot){for(int n:grid.streetActors(1234,100,100,2,0,480,homes[0],homes[1],16))hash=hash*31+n;}
                else hash=hash*31+grid.lot(100,100);
            }
        }
        return hash;
    }
    private static long median(Sample[] values,int field){
        long[] copy=new long[values.length];
        for(int i=0;i<values.length;i++)copy[i]=field==0?values[i].cpuNanos:field==1?values[i].wallNanos:values[i].bytes;
        Arrays.sort(copy);return copy[copy.length/2];
    }
    private static void report(String name,int operations,Task baseline,Task candidate,boolean last){
        // Alternate order so one implementation does not always get the colder run.
        Sample[] old=new Sample[7],now=new Sample[7];
        for(int i=0;i<old.length;i++){
            if((i&1)==0){old[i]=measure(baseline);now[i]=measure(candidate);}
            else{now[i]=measure(candidate);old[i]=measure(baseline);}
            if(old[i].checksum!=now[i].checksum)throw new AssertionError("Output mismatch in "+name);
        }
        System.out.print("{\"workload\":\""+name+"\",\"operations\":"+operations+",\"checksum\":\""+Long.toUnsignedString(now[0].checksum,16)+"\",\"baseline\":");
        samples(old);System.out.print(",\"candidate\":");samples(now);System.out.println(last?"}":"},");
    }
    private static void samples(Sample[] samples){
        System.out.print("{\"median_cpu_ns\":"+median(samples,0)+",\"median_wall_ns\":"+median(samples,1)+",\"median_allocated_bytes\":"+median(samples,2)+",\"samples\":[");
        for(int i=0;i<samples.length;i++){
            Sample s=samples[i];if(i>0)System.out.print(',');
            System.out.print("{\"cpu_ns\":"+s.cpuNanos+",\"wall_ns\":"+s.wallNanos+",\"allocated_bytes\":"+s.bytes+"}");
        }
        System.out.print("]}");
    }
    public static void main(String[] args){
        if(!BEAN.isThreadAllocatedMemorySupported()||!BEAN.isThreadCpuTimeSupported())throw new IllegalStateException("JVM allocation/CPU counters unavailable");
        BEAN.setThreadAllocatedMemoryEnabled(true);BEAN.setThreadCpuTimeEnabled(true);
        ResidentScheduleCacheTest.Fixture f=new ResidentScheduleCacheTest.Fixture(1);
        for(int i=0;i<4;i++){
            if(located(f.expected,f.homes,20)!=located(f.actual,f.homes,20))throw new AssertionError("Warm-up schedule mismatch");
            if(actors(f.expected,f.homes,500)!=actors(f.actual,f.homes,500))throw new AssertionError("Warm-up snapshot mismatch");
            cold(false,f.cells,f.homes,100,true);cold(true,f.cells,f.homes,100,true);
        }
        System.out.println("{\"runtime\":\""+System.getProperty("java.runtime.version")+"\",\"scope\":\"Desktop JVM production-method CPU and allocation, not phone FPS\",\"sample_count\":7,\"results\":[");
        report("cold_grid_create",2000,()->cold(false,f.cells,f.homes,2000,false),()->cold(true,f.cells,f.homes,2000,false),false);
        report("cold_grid_first_street_snapshot",500,()->cold(false,f.cells,f.homes,500,true),()->cold(true,f.cells,f.homes,500,true),false);
        report("warm_full_day_resident_queries",60*1440*f.homes.length,()->located(f.expected,f.homes,60),()->located(f.actual,f.homes,60),false);
        report("warm_street_snapshots",2000,()->actors(f.expected,f.homes,2000),()->actors(f.actual,f.homes,2000),true);
        System.out.println("]}");
    }
}
