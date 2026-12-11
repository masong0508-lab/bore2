package com.bore2.game;

import java.util.Arrays;
import java.util.Random;

public final class HomeProjectsTest {
    private static int checks;
    private static void check(boolean ok,String why){checks++;if(!ok)throw new AssertionError(why);}
    private static final class Schedule implements HomeCare.Schedule {
        final int[] phases; final int mode;
        int reads;
        Schedule(int[] phases,int mode){this.phases=phases;this.mode=mode;}
        public int phase(int day,int minute){reads++;return phases[minute];}
        public int stableUntil(int day,int minute,int phase){
            if(mode==0)return minute+1;
            if(mode==2)return minute;
            if(mode==3)return 1441;
            int end=minute+1;while(end<1440&&phases[end]==phase)end++;return end;
        }
    }
    private static HomeCare care(int energy,int food){
        HomeCare c=new HomeCare();c.load("1,1234,100,101,12,"+energy+","+food+",2,3,1",1234,100,101);return c;
    }
    public static void main(String[] args){
        HomeRoutine.Project art=HomeRoutine.Project.ART;
        check(art.minutes==60&&art.energy==8&&art.food==3&&art.fun==25&&art.skill==3&&art.gain==20,"legacy creativity rewards unchanged");
        check(art.playerReady(8,0)&&!art.playerReady(7,100),"legacy solo eligibility");
        for(HomeRoutine.Project p:HomeRoutine.Project.values()){
            check(p.playerReady(p.energy,p.food)&&!p.playerReady(p.energy-1,100),"player energy gate");
            HomeCare c=care(100,100);
            check(c.canShareProject(p,600,4),"rested roommate accepts");
            check(c.spendProject(p,600,4),"shared project consumes effort");
            check(c.energy()==100-p.energy&&c.food()==100-p.food&&c.dirt()==12&&c.chores()==2&&c.meals()==3,"costs only, no invented chores or meals");
            HomeCare restored=new HomeCare();restored.load(c.save(1234,100,101),1234,100,101);
            check(restored.save(1234,100,101).equals(c.save(1234,100,101)),"existing save record preserves needs");
            for(HomeCare blocked:new HomeCare[]{care(10,100),care(100,20),care(100,55)}){
                String before=blocked.save(1234,100,101);
                check(!blocked.spendProject(p,600,4)&&before.equals(blocked.save(1234,100,101)),"refusal is read only");
            }
            int[] phases=new int[1440];Arrays.fill(phases,HomeCare.HOME);
            Schedule s=new Schedule(phases,1);
            check(HomeRoutine.projectWindow(2,600,p,s)&&s.reads==1,"whole certified home interval");
            phases[600+p.minutes]=HomeCare.COMMUTE;
            check(!HomeRoutine.projectWindow(2,600,p,new Schedule(phases,1)),"departure at finish prevents project");
            check(!HomeRoutine.projectWindow(2,1440-p.minutes,p,s),"no shared project over midnight");
        }
        Random rng=new Random(20261210L);int[] phases=new int[1440];int cases=0;
        for(int trial=0;trial<128;trial++){
            for(int t=0;t<1440;){int end=Math.min(1440,t+1+rng.nextInt(160));Arrays.fill(phases,t,end,rng.nextBoolean()?HomeCare.HOME:rng.nextInt(6));t=end;}
            for(HomeRoutine.Project p:HomeRoutine.Project.values())for(int k=0;k<8;k++){
                int minute=rng.nextInt(1440);boolean expected=minute+p.minutes<1440;
                for(int t=minute;expected&&t<=minute+p.minutes;t++)expected=phases[t]==HomeCare.HOME;
                for(int mode=0;mode<4;mode++){
                    check(HomeRoutine.projectWindow(2,minute,p,new Schedule(phases,mode))==expected,"schedule oracle");cases++;
                }
            }
        }
        System.out.println("Home projects: "+cases+" schedule comparisons, "+checks+" total checks PASS");
    }
}
