package com.bore2.game;

public final class ResidentTurnTest {
    private static long checks;
    private static void check(boolean b,String message){checks++;if(!b)throw new AssertionError(message);}
    private static double angleDistance(float a,float b){return Math.abs(Math.atan2(Math.sin(a-b),Math.cos(a-b)));}
    public static void main(String[] args){
        float[] a=new float[4],b=new float[4];
        for(int id:new int[]{0,1,9,19,39,65537,1234567,Integer.MAX_VALUE,Integer.MIN_VALUE}){
            for(long t=-6000;t<12000;t+=1){
                NeighborhoodMotion.lanePose(id,t,a);NeighborhoodMotion.lanePose(id,t+1,b);
                check(a[0]>=0&&a[0]<=3&&Float.isFinite(a[0]),"lane bounds");
                check(Math.abs(a[0]-b[0])<=.002f,"position continuity");
                check(angleDistance(a[1],b[1])<.011,"turn continuity including wrap");
                check(Math.abs(a[2]-b[2])<=.006f&&Math.abs(a[2])<=.421f,"stride continuity");
                check(Math.abs(a[3])<=.105f&&Math.abs(a[3]-b[3])<.002f,"foot clearance continuity");
                check(a[0]==NeighborhoodMotion.pace(id,t)&&a[1]==NeighborhoodMotion.facing(id,t)&&a[2]==NeighborhoodMotion.swing(id,t),"one phase matches separate samplers");
                long phase=(Math.floorMod(t,6000L)+(((long)id*137)&4095))%6000;
                if(phase<=250||phase>=5750||(phase>=2750&&phase<=3250)){
                    check(a[2]==0f&&a[3]==0f&&(a[0]==0f||a[0]==3f),"feet plant throughout turn");
                }
            }
        }
        for(int tick=0;tick<=1000;tick++){
            float t=tick/1000f;
            NeighborhoodMotion.walkPose(t,0,a);NeighborhoodMotion.walkPose(t,1,b);
            check(a[0]==-b[0]&&a[1]==-b[1],"alternate feet");
            if(t==0||t==1)check(a[0]==0&&a[1]==0,"neutral at rest");
            else if(t!=.5f)check(t<.5f?a[1]<0:a[1]>0,"lift the passing foot");
        }
        NeighborhoodMotion.LaneClock clock=new NeighborhoodMotion.LaneClock();
        check(!clock.started()&&clock.time(300)==0,"initial static state");
        clock.setActive(true,1000);check(clock.started()&&clock.time(1200)==1200,"first start");
        clock.setActive(true,1100);check(clock.time(1200)==1200,"repeat start leaves phase");
        clock.setActive(false,1300);check(clock.time(10000)==1300,"pause freezes phase");
        NeighborhoodMotion.lanePose(7,clock.time(10000),a);
        clock.setActive(true,10000);NeighborhoodMotion.lanePose(7,clock.time(10000),b);
        check(java.util.Arrays.equals(a,b),"no teleport or pose change on resume");
        check(clock.time(10300)==1600,"paused duration not replayed");
        clock.setActive(false,10300);clock.setActive(false,20000);
        check(clock.time(20000)==1600,"repeat stop leaves phase");
        for(int i=0;i<1000;i++){
            long now=30000L+i*1000;
            long before=clock.time(now);
            clock.setActive(true,now);check(clock.time(now)==before,"resume preserves pose");
            clock.setActive(false,now+173);check(clock.time(now+999)==before+173,"active time only");
        }
        System.out.println("Resident turns: "+checks+" position, angle, stride and clock checks PASS");
    }
}
