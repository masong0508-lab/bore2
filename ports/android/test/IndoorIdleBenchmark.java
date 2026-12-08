package com.bore2.game;

/** Synthetic host workload. Times repeated settled queries, outside view scheduling. */
public final class IndoorIdleBenchmark {
    public static void main(String[] args){
        boolean[] floor=new boolean[324];java.util.Arrays.fill(floor,true);
        int[][] stations={{10,11},{300,301}};
        IndoorCrowd crowd=IndoorCrowd.create(floor,new int[324],stations,0,1,0,new int[]{1,2,3,4},162);
        int[][] goals=new int[crowd.size()][];
        for(int i=0;i<crowd.size();i++)goals[i]=new int[]{crowd.cell(i)};
        long checksum=0;
        for(int sample=-1;sample<5;sample++){
            long start=System.nanoTime();
            for(int tick=0;tick<5000;tick++){
                if(crowd.advanceTowardWithTransit(0,0,1,stations,goals,tick)!=null)throw new AssertionError("settled resident moved");
                checksum+=crowd.cell(tick%crowd.size());
            }
            if(sample>=0)System.out.println("sample="+sample+" ns="+(System.nanoTime()-start)+" checksum="+checksum);
        }
    }
}
