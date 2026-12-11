package com.bore2.game;

import java.util.Arrays;
import java.util.Random;

public final class SharedMealWindowTest {
    private static void check(boolean ok,String why){if(!ok)throw new AssertionError(why);}
    private static final class Schedule implements HomeCare.Schedule {
        final int[] phases;
        final int mode;
        int reads;
        Schedule(int[] phases,int mode){this.phases=phases;this.mode=mode;}
        public int phase(int day,int minute){check(day==2&&minute>=0&&minute<1440,"valid schedule query");reads++;return phases[minute];}
        public int stableUntil(int day,int minute,int phase){
            if(mode==0)return minute+1;
            if(mode==2)return minute;
            if(mode==3)return 1441;
            int end=minute+1;while(end<1440&&phases[end]==phase)end++;
            return end;
        }
    }
    private static int reference(int[] phases,int minute,int wait){
        for(int start=minute;start<=minute+wait&&start+30<1440;start++){
            boolean free=true;
            for(int t=start;t<=start+30;t++)if(phases[t]!=HomeCare.HOME){free=false;break;}
            if(free)return start;
        }
        return -1;
    }
    public static void main(String[] args){
        int[] phases=new int[1440];Arrays.fill(phases,HomeCare.WORK);
        Arrays.fill(phases,620,651,HomeCare.HOME);
        Schedule point=new Schedule(phases,0),interval=new Schedule(phases,1);
        check(HomeSupplies.nextSharedStart(2,600,60,point)==620,"wait 20 minutes");
        check(HomeSupplies.nextSharedStart(2,600,60,interval)==620,"certified arrival");
        check(point.reads==51&&interval.reads==2,"lookup reduction "+point.reads+" to "+interval.reads);
        System.out.println("Upcoming shared meal: "+point.reads+" -> "+interval.reads+" schedule reads");
        check(HomeSupplies.nextSharedStart(2,600,19,interval)==-1,"not within wait budget");
        check(HomeSupplies.nextSharedStart(2,620,0,interval)==620,"available now");
        phases[650]=HomeCare.COMMUTE;
        check(HomeSupplies.nextSharedStart(2,600,60,new Schedule(phases,1))==-1,"final minute is required");
        Arrays.fill(phases,HomeCare.HOME);
        check(HomeSupplies.nextSharedStart(2,1409,60,new Schedule(phases,1))==1409,"last same-day meal");
        check(HomeSupplies.nextSharedStart(2,1410,60,new Schedule(phases,1))==-1,"midnight excluded");
        check(HomeSupplies.nextSharedStart(7,600,60,interval)==-1&&HomeSupplies.nextSharedStart(2,600,61,interval)==-1,"invalid bounds");
        check(!HomeSupplies.sharedWindow(Integer.MAX_VALUE,m->true),"overflowed minute rejected");
        Random rng=new Random(20261210L);int checks=0;
        for(int trial=0;trial<256;trial++){
            for(int m=0;m<1440;){int end=Math.min(1440,m+1+rng.nextInt(120));Arrays.fill(phases,m,end,rng.nextBoolean()?HomeCare.HOME:rng.nextInt(6));m=end;}
            for(int i=0;i<8;i++){
                int minute=rng.nextInt(1440),wait=rng.nextInt(61),expected=reference(phases,minute,wait);
                for(int mode=0;mode<4;mode++){
                    check(HomeSupplies.nextSharedStart(2,minute,wait,new Schedule(phases,mode))==expected,"window parity "+trial+":"+i+":"+mode);checks++;
                }
            }
        }
        System.out.println("Shared meals: "+checks+" exact schedule comparisons PASS");
    }
}
