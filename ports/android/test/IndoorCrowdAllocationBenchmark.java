package com.bore2.game;

import java.lang.management.ManagementFactory;

/** Host-JVM allocation probe; never a physical-phone frame-rate claim. */
public final class IndoorCrowdAllocationBenchmark {
    private static volatile long sink;
    private static final int ITERATIONS=6000;
    private static long movement(IndoorCrowdTraceTest.Room room,int iterations){
        long checksum=0;int moved=0;
        for(int tick=0;tick<iterations;tick++){
            IndoorCrowd.Step step=room.step(tick);
            if(step!=null){moved++;checksum=checksum*31+step.index*324L+step.to;}
        }
        sink=checksum;return moved;
    }
    private static long routes(IndoorCrowdTraceTest.Room room,int iterations){
        long total=0;
        for(int tick=0;tick<iterations;tick++){
            int[] route=room.crowd.routeToAny(room.player,room.stations[tick&1]);
            total+=route==null?-1:route.length;
        }
        sink=total;return total;
    }
    @SuppressWarnings("deprecation") // getId is available on the actual Java 17 CI runtime.
    public static void main(String[] args){
        java.lang.management.ThreadMXBean base=ManagementFactory.getThreadMXBean();
        if(!(base instanceof com.sun.management.ThreadMXBean))throw new IllegalStateException("thread allocation measurement unavailable");
        com.sun.management.ThreadMXBean bean=(com.sun.management.ThreadMXBean)base;
        if(!bean.isThreadAllocatedMemorySupported())throw new IllegalStateException("thread allocation measurement unsupported");
        if(!bean.isCurrentThreadCpuTimeSupported())throw new IllegalStateException("current-thread CPU measurement unsupported");
        if(!bean.isThreadCpuTimeEnabled())bean.setThreadCpuTimeEnabled(true);
        bean.setThreadAllocatedMemoryEnabled(true);long thread=Thread.currentThread().getId();
        if(bean.getCurrentThreadCpuTime()<0)throw new IllegalStateException("current-thread CPU measurement unavailable");
        for(int round=0;round<3;round++){
            movement(new IndoorCrowdTraceTest.Room(1),ITERATIONS);
            routes(new IndoorCrowdTraceTest.Room(),ITERATIONS);
        }
        long bytes0=bean.getThreadAllocatedBytes(thread),cpu0=bean.getCurrentThreadCpuTime(),time0=System.nanoTime();
        for(int i=0;i<100;i++)sink=new IndoorCrowdTraceTest.Room().crowd.size();
        long coldNanos=System.nanoTime()-time0,coldCpuNanos=bean.getCurrentThreadCpuTime()-cpu0,coldBytes=bean.getThreadAllocatedBytes(thread)-bytes0;
        IndoorCrowdTraceTest.Room moving=new IndoorCrowdTraceTest.Room(1);
        bytes0=bean.getThreadAllocatedBytes(thread);cpu0=bean.getCurrentThreadCpuTime();time0=System.nanoTime();
        long moved=movement(moving,ITERATIONS),moveNanos=System.nanoTime()-time0,moveCpuNanos=bean.getCurrentThreadCpuTime()-cpu0,moveBytes=bean.getThreadAllocatedBytes(thread)-bytes0;
        long movementChecksum=sink;
        IndoorCrowdTraceTest.Room routing=new IndoorCrowdTraceTest.Room();
        bytes0=bean.getThreadAllocatedBytes(thread);cpu0=bean.getCurrentThreadCpuTime();time0=System.nanoTime();
        long routeLength=routes(routing,ITERATIONS),routeNanos=System.nanoTime()-time0,routeCpuNanos=bean.getCurrentThreadCpuTime()-cpu0,routeBytes=bean.getThreadAllocatedBytes(thread)-bytes0;
        System.out.println("{\"iterations\":"+ITERATIONS+",\"cold_rooms\":100,\"cold_allocated_bytes\":"+coldBytes+
            ",\"cold_nanos\":"+coldNanos+",\"cold_cpu_nanos\":"+coldCpuNanos+",\"movement_count\":"+moved+",\"movement_checksum\":"+movementChecksum+
            ",\"movement_allocated_bytes\":"+moveBytes+",\"movement_nanos\":"+moveNanos+",\"movement_cpu_nanos\":"+moveCpuNanos+
            ",\"total_route_length\":"+routeLength+",\"route_allocated_bytes\":"+routeBytes+",\"route_nanos\":"+routeNanos+",\"route_cpu_nanos\":"+routeCpuNanos+"}");
    }
}
