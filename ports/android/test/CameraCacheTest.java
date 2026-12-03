package com.bore2.game;
public final class CameraCacheTest {
    private static void check(boolean b,String m){if(!b)throw new AssertionError(m);}
    public static void main(String[] args){
        CameraCache c=new CameraCache();
        check(c.update(320,379,12,22,33,0,1,0),"first frame");
        int rebuilt=1;
        for(int i=0;i<600;i++)if(c.update(320,379,12,22,33,0,1,0))rebuilt++;
        check(rebuilt==1,"stationary resident animation must not recalculate camera");
        check(c.update(320,379,13,22,33,0,1,0),"orbit invalidates");
        check(c.update(320,379,13,22,33,0,1,1),"moving target invalidates");
        check(c.update(640,300,13,22,33,0,1,1),"rotation invalidates");
        c.invalidate();check(c.update(640,300,13,22,33,0,1,1),"context or mesh replacement");
        check(!c.update(640,300,13,22,33,0,1,1),"stable after replacement");
        check(c.update(640,300,13,22,33,0,1,-0f),"bit-distinct input invalidates");
        check(c.update(640,300,13,22,33,0,1,0f),"signed zero change");
        System.out.println("CameraCache: 1 calculation for 601 stationary frames; motion, rotation and invalidation PASS");
    }
}
