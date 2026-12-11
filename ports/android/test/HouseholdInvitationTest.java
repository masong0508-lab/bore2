package com.bore2.game;

import java.util.Arrays;
import java.util.Random;

public final class HouseholdInvitationTest {
    private static void check(boolean ok,String why){if(!ok)throw new AssertionError(why);}
    private static final class Schedule implements HomeCare.Schedule {
        final int[] phases;
        final int mode;
        int reads;
        Schedule(int[] phases,int mode){this.phases=phases;this.mode=mode;}
        public int phase(int day,int minute){check(day==2&&minute>=0&&minute<1440,"valid query");reads++;return phases[minute];}
        public int stableUntil(int day,int minute,int phase){
            if(mode==0)return minute+1;
            if(mode==2)return minute;
            if(mode==3)return 1441;
            int end=minute+1;while(end<1440&&phases[end]==phase)end++;
            return end;
        }
    }
    private static int reference(int[] phases,int minute){
        for(int t=minute;t<1440;t++)if(phases[t]==HomeCare.HOME||phases[t]==HomeCare.LEISURE)return t;
        return -1;
    }
    public static void main(String[] args){
        int[] phases=new int[1440];Arrays.fill(phases,HomeCare.WORK);
        Arrays.fill(phases,720,750,HomeCare.COMMUTE);Arrays.fill(phases,750,840,HomeCare.LEISURE);
        Schedule points=new Schedule(phases,0),intervals=new Schedule(phases,1);
        check(Household.nextInvitationMinute(2,600,points)==750,"first free minute");
        check(Household.nextInvitationMinute(2,600,intervals)==750,"certified free minute");
        check(points.reads==151&&intervals.reads==3,"busy schedule reads "+points.reads+" -> "+intervals.reads);
        check(Household.invitationWait(690,750)==60&&Household.invitationWait(689,750)==0,"one hour wait limit");
        check(Household.invitationWait(750,750)==0&&Household.invitationWait(1400,1440)==0,"no rewind or midnight wait");
        check(Household.nextInvitationMinute(2,1439,intervals)==-1,"no free minute today");
        phases[1439]=HomeCare.HOME;
        check(Household.nextInvitationMinute(2,1439,intervals)==1439,"last minute valid");
        check(Household.nextInvitationMinute(-1,600,intervals)==-1&&Household.nextInvitationMinute(2,1440,intervals)==-1&&Household.nextInvitationMinute(2,600,null)==-1,"invalid inputs");
        Random rng=new Random(20261210L);int checks=0;
        for(int trial=0;trial<256;trial++){
            for(int t=0;t<1440;){int end=Math.min(1440,t+1+rng.nextInt(120));Arrays.fill(phases,t,end,rng.nextInt(7)-1);t=end;}
            for(int i=0;i<8;i++){
                int minute=rng.nextInt(1440),expected=reference(phases,minute);
                for(int mode=0;mode<4;mode++){
                    check(Household.nextInvitationMinute(2,minute,new Schedule(phases,mode))==expected,"schedule parity "+trial+":"+i+":"+mode);checks++;
                }
            }
        }
        int home=100|(100<<16),friend=101|(100<<16);Household h=new Household();
        check(h.canInvite(friend,home,30,0,true)&&h.member()==-1,"eligibility preview is read only");
        check(!h.invite(friend,home,30,0,true,false)&&h.member()==-1,"unavailable invitation cannot move in");
        check(h.invite(friend,home,30,0,true,true)&&!h.canInvite(friend,home,100,0,true),"explicit acceptance respects capacity");
        check(h.dailyRent(home)==8,"shared rent");
        System.out.println("Household invitation: "+checks+" exact schedule comparisons PASS; fixture lookups 151 -> 3");
    }
}
