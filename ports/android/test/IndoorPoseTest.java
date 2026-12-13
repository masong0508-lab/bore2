package com.bore2.game;
import java.util.Arrays;
public final class IndoorPoseTest {
    private static void check(boolean ok,String why){if(!ok)throw new AssertionError(why);}
    private static float[] frame(int mode,int facing,float wave){float[] p=new float[IndoorPose.SIZE];IndoorPose.sample(mode,facing,wave,p);return p;}
    public static void main(String[] args){
        int[] expected={IndoorPose.REST,IndoorPose.COOK,IndoorPose.WORK,IndoorPose.TALK,IndoorPose.REST,IndoorPose.WORK,IndoorPose.EAT,IndoorPose.WORK,IndoorPose.TALK,IndoorPose.REST,IndoorPose.READ,IndoorPose.EXERCISE};
        for(int action=0;action<expected.length;action++)check(IndoorPose.forAction(action)==expected[action],"station action maps to its own pose");
        check(IndoorPose.forAction(-1)==IndoorPose.IDLE&&IndoorPose.forAction(100)==IndoorPose.IDLE,"unknown action remains idle");
        check(!IndoorPose.atGoal(25,new int[]{24,26,-1})&&IndoorPose.atGoal(26,new int[]{24,26,-1})&&!IndoorPose.atGoal(-1,new int[]{-1}),"pose only after reaching actual goal");
        int[] seats={24,26,-1};
        check(IndoorPose.peerSettled(24,26,3,3,seats,seats),"both social partners at distinct seats");
        check(!IndoorPose.peerSettled(24,25,3,3,seats,seats),"no conversation before partner arrival");
        check(!IndoorPose.peerSettled(24,26,3,4,seats,seats),"different stations cannot chat as a pair");
        check(!IndoorPose.peerSettled(24,24,3,3,seats,seats),"no stacked actors");
        check(IndoorPose.peerFacing(24,26)==1&&IndoorPose.peerFacing(26,24)==-1,"partners face each other");
        check(IndoorPose.peerFacing(24,42)==0&&IndoorPose.peerFacing(-1,24)==0,"vertical or invalid facing is neutral");
        for(int ms=-1;ms<=1200;ms++){
            boolean a=IndoorPose.peerSpeaking(10,10,20,ms),b=IndoorPose.peerSpeaking(20,10,20,ms);
            check(a==(ms>=0&&ms<600)&&b==(ms>=600&&ms<1200),"exact speaker turn");
            check(!IndoorPose.peerSpeaking(30,10,20,ms),"unrelated actor cannot join conversation");
        }
        long end=IndoorPose.pairUntil(5000,0);
        check(end==6200&&IndoorPose.pairUntil(5750,end)==end,"other arrivals preserve the reply");
        check(IndoorPose.pairUntil(6300,end)==7500,"next exchange can start");
        for(int ms=-1;ms<=1200;ms++){
            float w=IndoorPose.peerGesture(ms);
            check(w>=0f&&w<=1f&&Math.abs(w-IndoorPose.peerGesture(ms-1))<.006f,"smooth handoff");
            if(ms%600==0)check(w==0f,"neutral at each handoff");
        }
        check(IndoorPose.peerGesture(300)==1&&IndoorPose.peerGesture(900)==1,"matching gesture peaks");
        for(int facing=-1;facing<=1;facing++){
            float[] neutral=frame(IndoorPose.IDLE,facing,0);
            float[] listener=frame(IndoorPose.LISTEN,facing,1);
            float[] speaker=frame(IndoorPose.SPEAK,facing,1);
            check(Arrays.equals(neutral,frame(IndoorPose.LISTEN,facing,0))&&Arrays.equals(neutral,frame(IndoorPose.SPEAK,facing,0)),"no pose jump between turns");
            check(listener[IndoorPose.HEAD_Y]>neutral[IndoorPose.HEAD_Y]&&listener[IndoorPose.LEFT_Y]==neutral[IndoorPose.LEFT_Y]&&listener[IndoorPose.RIGHT_Y]==neutral[IndoorPose.RIGHT_Y],"listener nods without waving");
            int hand=facing<0?IndoorPose.LEFT_Y:IndoorPose.RIGHT_Y;
            check(speaker[hand]<neutral[hand]-.2f,"speaker gestures toward partner");
        }
        check(Arrays.equals(frame(IndoorPose.IDLE,0,-1),frame(IndoorPose.IDLE,0,1)),"idle never animates");
        float[] standing=frame(IndoorPose.IDLE,0,0),rest=frame(IndoorPose.REST,1,0),eat=frame(IndoorPose.EAT,1,0);
        check(rest[IndoorPose.BODY_Y]>standing[IndoorPose.BODY_Y]+.08f,"rest lowers body");
        check(eat[IndoorPose.RIGHT_Y]<standing[IndoorPose.RIGHT_Y]-.15f,"eating lifts hand toward mouth");
        float[] mirrorEat=frame(IndoorPose.EAT,-1,0);
        check(mirrorEat[IndoorPose.LEFT_Y]==eat[IndoorPose.RIGHT_Y]&&mirrorEat[IndoorPose.RIGHT_Y]==eat[IndoorPose.LEFT_Y],"left-facing meal lifts the near arm rather than crossing both arms");
        check(!Arrays.equals(frame(IndoorPose.COOK,1,1),frame(IndoorPose.COOK,1,-1)),"cooking moves arms");
        check(!Arrays.equals(frame(IndoorPose.WALK,1,1),frame(IndoorPose.WALK,1,-1)),"walking alternates feet");
        float[] right=frame(IndoorPose.CLEAN,1,.6f),left=frame(IndoorPose.CLEAN,-1,.6f);
        check(Math.abs(right[IndoorPose.BODY_X]+left[IndoorPose.BODY_X])<.0001f,"cleaning follows station direction");
        int n=0;
        for(int mode=0;mode<=IndoorPose.LISTEN;mode++)for(int facing=-1;facing<=1;facing++)for(int t=-20;t<=20;t++){
            float[] p=frame(mode,facing,t/20f);
            for(float v:p)check(Float.isFinite(v)&&Math.abs(v)<.5f,"pose remains within tile");n++;
        }
        check(Arrays.equals(frame(IndoorPose.WALK,1,Float.NaN),frame(IndoorPose.WALK,1,0)),"invalid phase falls back safely");
        System.out.println("IndoorPose: "+n+" bounded poses, action mapping, arrival gating, distinct animations and direction PASS");
    }
}
