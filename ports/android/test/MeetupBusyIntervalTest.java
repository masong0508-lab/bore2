package com.bore2.game;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.Random;

/** Exercise the production planner with both point and certified interval providers. */
public final class MeetupBusyIntervalTest {
    private static final int CONTACT=100|(100<<16),PARK=101|(100<<16),CAFE=100|(101<<16);
    private static final ResidentSchedule.Entry WORK=new ResidentSchedule.Entry(CONTACT,PARK,ResidentSchedule.WORK);
    private static final ResidentSchedule.Entry FREE=new ResidentSchedule.Entry(CONTACT,PARK,ResidentSchedule.LEISURE);
    private static final ResidentSchedule.Entry LUNCH=new ResidentSchedule.Entry(CONTACT,CAFE,ResidentSchedule.LUNCH);
    private static final ResidentSchedule.Entry TRIP=new ResidentSchedule.Entry(CONTACT,CAFE,ResidentSchedule.COMMUTE);
    private static final ResidentSchedule.Entry[] CHOICES={WORK,FREE,LUNCH,TRIP,null};
    private static final class Schedule implements MeetupPlan.Schedule {
        final ResidentSchedule.Entry[][] entries;
        final int mode;
        int reads;
        Schedule(ResidentSchedule.Entry[][] entries,int mode){this.entries=entries;this.mode=mode;}
        public ResidentSchedule.Entry at(int d,int m){reads++;return entries[d][m];}
        public int stableUntil(int d,int m,ResidentSchedule.Entry e){
            if(mode==0)return m+1;
            if(mode==2)return m;
            if(mode==3)return 1441;
            int until=m+1;while(until<1440&&entries[d][until]==e)until++;
            return until;
        }
    }
    private record Result(String plan,List<String> calls){}
    private static Result find(Schedule schedule,int minute,int policy){
        List<String> calls=new ArrayList<>();
        MeetupPlan plan=MeetupPlan.find(CONTACT,30,0,minute,schedule,k->{calls.add("lot "+k);return 16;},k->{calls.add("travel "+k);return policy==1&&k==CAFE?-1:15;},(d,m)->{
            calls.add("budget "+d+" "+m);return policy==2&&d==0?-1:m;
        });
        return new Result(plan==null?null:plan.save(1234),calls);
    }
    private static void check(boolean ok,String why){if(!ok)throw new AssertionError(why);}
    public static void main(String[] args){
        ResidentSchedule.Entry[][] entries=new ResidentSchedule.Entry[2][1440];
        for(ResidentSchedule.Entry[] day:entries)Arrays.fill(day,WORK);
        Schedule points=new Schedule(entries,0),certified=new Schedule(entries,1);
        check(find(points,420,0).equals(find(certified,420,0)),"busy day parity");
        check(points.reads==128&&certified.reads==2,"busy day reads "+points.reads+" -> "+certified.reads);
        System.out.println("All-day unavailable search: "+points.reads+" -> "+certified.reads+" schedule reads");
        Random rng=new Random(20261210L);int count=0;
        for(int trial=0;trial<128;trial++){
            for(ResidentSchedule.Entry[] day:entries)for(int m=0;m<1440;){
                int end=Math.min(1440,m+1+rng.nextInt(200));
                Arrays.fill(day,m,end,CHOICES[rng.nextInt(CHOICES.length)]);m=end;
            }
            for(int policy=0;policy<3;policy++){
                int minute=rng.nextInt(1440);
                Result expected=find(new Schedule(entries,0),minute,policy);
                for(int mode=1;mode<=3;mode++){
                    check(expected.equals(find(new Schedule(entries,mode),minute,policy)),"offer or callback parity "+trial+":"+policy+":"+mode);count++;
                }
            }
        }
        System.out.println("Meetup busy intervals: "+count+" exact plan and callback comparisons PASS");
    }
}
