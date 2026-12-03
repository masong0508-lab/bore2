package com.bore2.game;

import java.util.concurrent.atomic.AtomicInteger;

public final class PreparedSceneTest {
    private static void check(boolean b,String m){if(!b)throw new AssertionError(m);}
    public static void main(String[] args){
        float[] m={0,0,0,1,1,1, 1,0,0,1,1,1, 0,0,1,1,1,1};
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
