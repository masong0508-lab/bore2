package com.bore2.game;

import java.util.concurrent.atomic.AtomicInteger;

public final class PreparedSceneTest {
    private static void check(boolean b,String m){if(!b)throw new AssertionError(m);}
    public static void main(String[] args){
        float[] m={0,0,0,1,1,1, 1,0,0,1,1,1, 0,0,1,1,1,1};
        byte[] tags=new byte[m.length/18]; tags[0]=7;
        PreparedScene textured=PreparedScene.build(m,tags,()->true);
        check(textured.gpu.remaining()==m.length/6*16,"compact upload stride");
        for(int k=0;k<3;k++){
            check(textured.gpu.get(16*k+15)==7,"triangle tag");
            check(textured.gpu.getFloat(16*k)==m[6*k],"vertex position");
            check((textured.gpu.get(16*k+12)&255)==Math.round(m[6*k+3]*255),"packed color");
        }
        int size=PreparedScene.SUN_SIZE;
        float[] canopy={0,4,0,1,1,1, 4,4,0,1,1,1, 0,4,4,1,1,1};
        PreparedScene crown=PreparedScene.build(canopy,new byte[]{13},()->true);
        int shadow=(size/2+6)*size+size/2+7;
        check(crown.sun.remaining()==size*size&&(crown.sun.get(shadow)&255)==16,"projected tree height");
        check(crown.sun.get(size/2*size+size/2)==0,"sun direction");
        float[] shifted=canopy.clone();
        for(int i=0;i<shifted.length;i+=6)shifted[i]-=18;
        PreparedScene roof=PreparedScene.build(shifted,new byte[]{1},()->true);
        for(int y=0;y<size;y++)for(int x=45;x<size;x++)
            check(roof.sun.get(y*size+x-45)==crown.sun.get(y*size+x),"streaming preserves projected texture");
        check(PreparedScene.build(canopy,new byte[]{9},()->true).sun.get(shadow)==0,"terrain does not self-shadow");
        check(PreparedScene.build(m,new byte[tags.length+1],()->true)==null,"reject unmatched material stream");
        PreparedScene a=PreparedScene.build(m,()->true);
        check(a!=null&&a.mesh==m&&a.ground!=null&&a.ray!=null,"mesh and both indexes committed as one object");
        check(a.ground.height(.25f,.25f)==0,"ground matches source");
        float[] from={.25f,1,.25f},to={.25f,-1,.25f};
        check(RayIndex.hit(a.mesh,a.ray,from,to)==.5f,"ray matches source");
        float[] n=m.clone();n[1]=n[7]=n[13]=2;
        PreparedScene b=PreparedScene.build(n,()->true);
        check(b!=null&&b.mesh==n&&b.ground.height(.25f,.25f)==2,"replacement has its own ground");
        check(RayIndex.hit(b.mesh,a.ray,from,to)==RayIndex.hit(b.mesh,null,from,to),"mismatched ray falls back");
        for(int limit=1;limit<=3;limit++){
            final int stop=limit;AtomicInteger count=new AtomicInteger();
            check(PreparedScene.build(m,()->count.incrementAndGet()<stop)==null,"superseded preparation "+stop);
            check(count.get()==stop,"stop at cancellation checkpoint");
        }
        float[] huge=m.clone();huge[0]=5000;
        PreparedScene fallback=PreparedScene.build(huge,()->true);
        check(fallback!=null&&fallback.mesh==huge&&fallback.ray==null,"unindexable ray retains scene");
        check(PreparedScene.build(null,()->true)==null&&PreparedScene.build(new float[3],()->true)==null,"reject invalid scene");
        System.out.println("PreparedScene: immutable ownership, replacement, cancellation and scan fallback PASS");
    }
}
