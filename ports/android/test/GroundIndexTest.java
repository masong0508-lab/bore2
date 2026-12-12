package com.bore2.game;
import java.util.Random;
public final class GroundIndexTest {
    static void check(boolean b,String m){if(!b)throw new AssertionError(m);}
    static void tri(float[] m,int i,float x,float z,float h,float size){float[] v={x,h,z,1,1,1,x+size,h+1,z,1,1,1,x,h+2,z+size,1,1,1};System.arraycopy(v,0,m,i,v.length);}
    public static void main(String[] args){
        float[] m=new float[18*400];Random r=new Random(17);
        for(int i=0;i<400;i++)tri(m,i*18,r.nextInt(157)-80,r.nextInt(157)-80,r.nextInt(30),1+r.nextInt(22));
        GroundIndex g=GroundIndex.build(m),coarse=GroundIndex.build(m,9);check(g!=null&&coarse!=null,"indexes built");
        for(int i=1;i<m.length;i+=6)check(g.minY<=m[i]&&g.maxY>=m[i]&&coarse.minY<=m[i]&&coarse.maxY>=m[i],"motion heights include every vertex");
        long fineWork=0,coarseWork=0;
        for(int i=0;i<10000;i++){float x=r.nextFloat()*162-81,z=r.nextFloat()*162-81;float expected=GroundIndex.scan(m,x,z),actual=g.height(x,z);check(Float.floatToIntBits(expected)==Float.floatToIntBits(actual),"exact indexed height");check(Float.floatToIntBits(expected)==Float.floatToIntBits(coarse.height(x,z)),"exact coarse height");fineWork+=g.candidateTriangles(x,z);coarseWork+=coarse.candidateTriangles(x,z);}
        for(int x=-81;x<=81;x+=6)for(int z=-81;z<=81;z+=6)check(Float.floatToIntBits(g.height(x,z))==Float.floatToIntBits(GroundIndex.scan(m,x,z)),"boundary height");
        check(g.maxBucket()<400&&fineWork<coarseWork,"bounded and reduced query cost");check(GroundIndex.build(new float[3])==null,"bad mesh");
        float[] large=new float[18*1500];for(int i=0;i<1500;i++)tri(large,i*18,-81,-81,i%12,162);
        check(GroundIndex.build(large,27)==null,"fine index exceeds bounded reference budget");
        GroundIndex fallback=GroundIndex.build(large);check(fallback!=null&&fallback.height(0,0)==GroundIndex.scan(large,0,0),"coarse fallback preserves exact height");
        System.out.println("GroundIndex: exact heights and fine/coarse fallback; candidates "+fineWork+" vs "+coarseWork);
    }
}
