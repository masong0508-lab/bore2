package com.bore2.game;

import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import java.util.function.IntBinaryOperator;
import java.util.function.IntUnaryOperator;

public final class MeetupIntervalTest {
    private static final int CONTACT=ResidentSchedule.pack(100,100), PARK=ResidentSchedule.pack(101,100);
    private static final int CAFE=ResidentSchedule.pack(100,101);
    private static final ResidentSchedule.Entry FREE=new ResidentSchedule.Entry(CONTACT,PARK,ResidentSchedule.LEISURE);
    private static final ResidentSchedule.Entry LUNCH=new ResidentSchedule.Entry(CONTACT,CAFE,ResidentSchedule.LUNCH);

    private static void check(boolean ok,String message){
        if(!ok)throw new AssertionError(message);
    }

    private static final class CountingSchedule implements MeetupPlan.Schedule {
        private final MeetupPlan.Schedule points;
        private final IntBinaryOperator intervals;
        int reads;

        CountingSchedule(MeetupPlan.Schedule points,IntBinaryOperator intervals){
            this.points=points;
            this.intervals=intervals;
        }

        @Override public ResidentSchedule.Entry at(int day,int minute){
            reads++;
            return points.at(day,minute);
        }

        @Override public int stableUntil(int day,int minute,ResidentSchedule.Entry entry){
            return intervals.applyAsInt(day,minute);
        }
    }

    private record SearchResult(String saved,List<String> callbacks){}

    private static SearchResult search(int contact,int day,int minute,MeetupPlan.Schedule schedule,IntUnaryOperator lot,int policy){
        List<String> callbacks=new ArrayList<>();
        MeetupPlan plan=MeetupPlan.find(contact,30,day,minute,schedule,k->{
            callbacks.add("lot "+k);
            return policy==3&&k==PARK?9:lot.applyAsInt(k);
        },k->{
            callbacks.add("travel "+k);
            return policy==2&&k==CAFE?-1:10+Math.floorMod(policy,35);
        },(d,m)->{
            callbacks.add("budget "+d+" "+m);
            if(policy==1&&d==day)return -1;
            return policy==4&&d==day?Math.max(m,735):m;
        });
        return new SearchResult(plan==null?null:plan.save(1234),callbacks);
    }

    static String compare(int contact,int day,int minute,MeetupPlan.Schedule interval,MeetupPlan.Schedule generic,
                          IntUnaryOperator lot,int policy){
        SearchResult prior=search(contact,day,minute,generic,lot,policy);
        SearchResult optimized=search(contact,day,minute,interval,lot,policy);
        check(prior.equals(optimized),"offer or callback order differed at day "+day+" minute "+minute+" policy "+policy);
        return optimized.saved;
    }

    private static void syntheticMatrix(){
        MeetupPlan.Schedule points=(d,m)->m>=600&&m<660?LUNCH:m>=680&&m<815?FREE:null;
        MeetupPlan.Schedule intervals=new CountingSchedule(points,(d,m)->m<660?660:815);
        for(int minute:new int[]{435,600,625,680,740,1410})for(int policy=0;policy<=4;policy++){
            compare(CONTACT,0,minute,intervals,points,k->k==CAFE?21:16,policy);
        }
        check(Objects.equals(compare(CONTACT,0,600,intervals,points,k->k==CAFE?21:16,0),
                "1,1234,"+CONTACT+","+PARK+",0,690"),"lunch that is one minute too short yields a later park offer");
        SearchResult deferred=search(CONTACT,0,600,intervals,k->k==CAFE?21:16,1);
        check(Objects.equals(deferred.saved,"1,1234,"+CONTACT+","+PARK+",1,690"),"readiness can move an offer to tomorrow");
        check(deferred.callbacks.stream().filter(call->call.equals("travel "+PARK)).count()==1,
                "travel remains cached per venue across both days");
    }

    private static MeetupPlan find(MeetupPlan.Schedule schedule,int minute){
        return MeetupPlan.find(CONTACT,30,0,minute,schedule,k->16,k->0);
    }

    private static void oneMinuteGapsRejectGenericOffers(){
        MeetupPlan.Schedule free=(d,m)->d==0&&m>=600&&m<=660?FREE:null;
        MeetupPlan plan=find(free,600);
        check(plan!=null&&plan.start==600,"inclusive final minute completes an otherwise exact-length offer");
        for(int gap:new int[]{600,601,629,660}){
            check(find((d,m)->m==gap?null:free.at(d,m),600)==null,"one-minute absence invalidates offer at "+gap);
        }
        check(find(null,600)==null,"no offer without a schedule");
    }

    private static void availabilityCanSpanAdjacentCertifiedIntervals(){
        ResidentSchedule.Entry lunchAtPark=new ResidentSchedule.Entry(CONTACT,PARK,ResidentSchedule.LUNCH);
        MeetupPlan.Schedule points=(d,m)->d!=0||m<600||m>660?null:m<630?lunchAtPark:FREE;
        CountingSchedule intervals=new CountingSchedule(points,(d,m)->m<630?630:661);
        MeetupPlan plan=find(intervals,600);
        check(plan!=null&&plan.start==600,"a same-place phase change can keep an offer available");
        check(intervals.reads==2,"both certified intervals are sampled");
    }

    private static void malformedHintsFallBackToSingleMinutes(){
        MeetupPlan.Schedule complete=(d,m)->d==0&&m>=1365?FREE:null;
        MeetupPlan.Schedule gap=(d,m)->m==1425?null:complete.at(d,m);
        for(IntBinaryOperator hint:new IntBinaryOperator[]{(d,m)->m,(d,m)->m-2,(d,m)->1441,(d,m)->Integer.MAX_VALUE}){
            CountingSchedule broken=new CountingSchedule(gap,hint);
            check(find(broken,1365)==null,"invalid interval hint cannot hide the final required minute");
            check(broken.reads<200,"invalid interval hint must keep advancing");
            MeetupPlan plan=find(new CountingSchedule(complete,hint),1365);
            check(plan!=null&&plan.start==1365,"invalid interval hint still allows a valid late offer");
        }
    }

    private static void certifiedFreeSpanReducesScheduleReads(){
        MeetupPlan.Schedule longSpan=(d,m)->d==0&&m>=600&&m<900?FREE:null;
        CountingSchedule generic=new CountingSchedule(longSpan,(d,m)->m+1);
        CountingSchedule interval=new CountingSchedule(longSpan,(d,m)->900);
        String saved=compare(CONTACT,0,600,interval,generic::at,k->16,0);
        check(Objects.equals(saved,"1,1234,"+CONTACT+","+PARK+",0,600"),"long certified span preserves the offer");
        check(generic.reads==61&&interval.reads*4<=generic.reads,
                "interval should substantially reduce schedule reads: "+generic.reads+" -> "+interval.reads);
        System.out.println("MeetupInterval schedule reads: "+generic.reads+" -> "+interval.reads);
    }

    public static void main(String[] args){
        syntheticMatrix();
        oneMinuteGapsRejectGenericOffers();
        malformedHintsFallBackToSingleMinutes();
        certifiedFreeSpanReducesScheduleReads();
        availabilityCanSpanAdjacentCertifiedIntervals();
        System.out.println("MeetupInterval: saved offers, callback order, minute gaps and malformed hints PASS");
    }
}
