package com.bore2.game;

import java.lang.management.ManagementFactory;

/** Synthetic host-only comparison of legacy rebuilding and same-room reconciliation. */
public final class BoreRosterBenchmark {
    private static volatile IndoorCrowd sink;
    private static final int[][] ROSTERS={{1,2,3,4,5},{4,3,2,1,5},{1,2,3,6,5},{6,3,2,1,5}};
    private static int cell(int x,int y){return y*18+x;}
    private static final class Fixture {
        final boolean[] floor=new boolean[324];
        final int[] walls=new int[324];
        final int[][] stations={{cell(10,5),cell(11,5)},{cell(4,5),cell(4,6)}};
        final int entry=cell(2,2),stairs=cell(11,2),player=cell(3,3),preferred=cell(5,4);
        Fixture(){for(int y=2;y<=8;y++)for(int x=2;x<=11;x++)floor[cell(x,y)]=true;}
        IndoorCrowd create(int[] ids){return IndoorCrowd.create(floor,walls,stations,entry,stairs,player,ids,preferred);}
    }
    private static long run(Fixture f,boolean reconcile,int iterations){
        IndoorCrowd crowd=f.create(ROSTERS[0]);long checksum=0;
        for(int i=0;i<iterations;i++){
            int[] ids=ROSTERS[i&3];
            if(reconcile)crowd.reconcile(f.player,f.entry,f.stairs,f.stations,ids,f.preferred,-1,null);
            else crowd=f.create(ids);
            if(crowd.size()!=4)throw new AssertionError("expected four safe residents");
            checksum=31*checksum+crowd.cell(0)+crowd.id(3);sink=crowd;
        }
        return checksum;
    }
    @SuppressWarnings("deprecation")
    public static void main(String[] args){
        com.sun.management.ThreadMXBean bean=(com.sun.management.ThreadMXBean)ManagementFactory.getThreadMXBean();
        if(!bean.isThreadAllocatedMemorySupported()||!bean.isCurrentThreadCpuTimeSupported())throw new IllegalStateException("measurement unavailable");
        bean.setThreadAllocatedMemoryEnabled(true);bean.setThreadCpuTimeEnabled(true);
        Fixture f=new Fixture();long thread=Thread.currentThread().getId();
        for(int i=0;i<3;i++){run(f,false,1200);run(f,true,1200);}
        for(boolean reconcile:new boolean[]{false,true}){
            long bytes=bean.getThreadAllocatedBytes(thread),cpu=bean.getCurrentThreadCpuTime(),time=System.nanoTime();
            long checksum=run(f,reconcile,6000);
            long elapsed=System.nanoTime()-time,cpuUsed=bean.getCurrentThreadCpuTime()-cpu,allocated=bean.getThreadAllocatedBytes(thread)-bytes;
            System.out.println("{\"mode\":\""+(reconcile?"reconcile":"rebuild")+"\",\"updates\":6000,\"allocated_bytes\":"+allocated+",\"cpu_ns\":"+cpuUsed+",\"elapsed_ns\":"+elapsed+",\"checksum\":"+checksum+",\"final_size\":"+sink.size()+"}");
        }
    }
}
