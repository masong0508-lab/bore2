package com.bore2.game;

public final class PlayerVisualStepTest {
    private static int checks;
    private static void check(boolean ok,String why){if(!ok)throw new AssertionError(why);checks++;}
    private static double distance(float a,float b){return Math.abs(Math.atan2(Math.sin(a-b),Math.cos(a-b)));}
    public static void main(String[] args){
        for(int ms:new int[]{145,160,214,320,640})for(int delay=0;delay<=ms+80;delay++){
            long issue=10_000,arrival=issue+delay;
            float expected=Math.min(1f,delay/(float)ms);
            check(NeighborhoodMotion.walkProgress(issue,arrival,ms)==expected,"GL delay does not restart a step");
            check(NeighborhoodMotion.walkProgress(issue,issue+ms,ms)==1f,"arrived exactly at deadline");
        }
        check(NeighborhoodMotion.walkProgress(50,49,160)==0f&&NeighborhoodMotion.walkProgress(50,49,0)==1f,"early or instant step");
        float[] angles={-(float)Math.PI,-(float)Math.PI/2,0,(float)Math.PI/2,(float)Math.PI};
        for(float a:angles)for(float b:angles){
            float previous=a;
            for(int i=0;i<=1000;i++){
                float t=i/1000f,angle=NeighborhoodMotion.walkFacing(a,b,t);
                check(Float.isFinite(angle)&&Math.abs(angle)<=Math.PI+1e-6,"bounded angle");
                check(distance(previous,angle)<.011,"no snap across angle wrap");
                if(i>=500)check(angle==b,"faces direction by mid-step");
                check(distance(a,angle)+distance(angle,b)<=distance(a,b)+1e-5,"shortest turn");
                previous=angle;
            }
        }
        System.out.println("Player visual step: "+checks+" timing and rotation checks PASS");
    }
}
