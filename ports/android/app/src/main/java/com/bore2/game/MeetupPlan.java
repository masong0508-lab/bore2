package com.bore2.game;

import java.util.HashMap;
import java.util.function.IntBinaryOperator;
import java.util.function.IntUnaryOperator;

/** A bounded arrangement to meet a known resident at their normal public destination. */
final class MeetupPlan {
    static final int UPCOMING=0,READY=1,MISSED=2;
    static final int MIN_AFFINITY=10,ARRIVAL=30,DURATION=30;
    final int contact,place,day,start;
    @FunctionalInterface
    interface Schedule {
        ResidentSchedule.Entry at(int day,int minute);
        /** Exclusive end of the interval certified for the paired at result. */
        default int stableUntil(int day,int minute,ResidentSchedule.Entry entry){return minute+1;}
    }
    private MeetupPlan(int contact,int place,int day,int start){this.contact=contact;this.place=place;this.day=day;this.start=start;}
    static boolean publicLot(int lot){switch(lot){case 7:case 8:case 10:case 11:case 13:case 15:case 16:case 17:case 18:case 21:case 22:case 23:case 25:case 27:case 28:case 29:case 33:case 34:return true;default:return false;}}
    static boolean available(ResidentSchedule.Entry e,int contact,int place){return e!=null&&e.home==contact&&e.location==place&&(e.phase==ResidentSchedule.LEISURE||e.phase==ResidentSchedule.LUNCH);}
    int state(int nowDay,int minute){if(nowDay<day||(nowDay==day&&minute<start))return UPCOMING;return nowDay==day&&minute<=start+ARRIVAL?READY:MISSED;}
    // The final minute in the arrival window is inclusive. Only warn
    // when this action would take a live plan past that deadline.
    boolean missedBy(int nowDay,int minute,int elapsed){
        if(elapsed<=0||nowDay<0||minute<0||minute>=1440||state(nowDay,minute)==MISSED)return false;
        return (long)minute+elapsed > (day-nowDay)*1440L+start+ARRIVAL;
    }
    boolean completeAt(int person,int location,int nowDay,int minute){return person==contact&&location==place&&state(nowDay,minute)==READY;}
    int waitMinutesAt(int location,int nowDay,int minute){
        return waitMinutesAt(location,nowDay,minute,(d,m)->m);
    }
    int waitMinutesAt(int location,int nowDay,int minute,IntBinaryOperator nextConversation){
        if(location!=place||nowDay<0||nowDay>1_000_000||minute<0||minute>=1440)return 0;
        int ready=firstConversationMinute(nowDay,minute,nextConversation);
        if(ready<0)return 0;
        long remaining=((long)day-nowDay)*1440+ready-minute;
        return remaining>0&&remaining<=60?(int)remaining:0;
    }
    /** Earliest conversation during this appointment, using the current contact budget. */
    int firstConversationMinute(int nowDay,int minute,IntBinaryOperator nextConversation){
        if(nowDay<0||nowDay>day||minute<0||minute>=1440||nextConversation==null)return -1;
        int earliest=nowDay==day?Math.max(start,minute):start;
        return eligibleArrival(day,earliest,start+ARRIVAL,nextConversation);
    }
    private static int eligibleArrival(int day,long earliest,int last,IntBinaryOperator nextConversation){
        if(earliest>last)return -1;
        int ready=nextConversation.applyAsInt(day,(int)earliest);
        return ready>=earliest&&ready<=last?ready:-1;
    }
    private static boolean availableThrough(Schedule schedule,int day,int minute,int end,ResidentSchedule.Entry entry){
        int contact=entry.home,place=entry.location;
        while(minute<end){
            int until=schedule.stableUntil(day,minute,entry);
            minute=until>minute&&until<=1440?until:minute+1;
            if(minute>end)return true;
            entry=schedule.at(day,minute);
            if(!available(entry,contact,place))return false;
        }
        return true;
    }
    static MeetupPlan find(int contact,int affinity,int day,int minute,Schedule schedule,IntUnaryOperator lot,IntUnaryOperator travel){
        return find(contact,affinity,day,minute,schedule,lot,travel,(d,m)->m);
    }
    static MeetupPlan find(int contact,int affinity,int day,int minute,Schedule schedule,IntUnaryOperator lot,IntUnaryOperator travel,
                           IntBinaryOperator nextConversation){
        if(!Household.validKey(contact)||affinity<MIN_AFFINITY||day<0||day>=1_000_000||minute<0||minute>=1440||schedule==null||lot==null||travel==null||nextConversation==null)return null;
        HashMap<Integer,Integer> routes=new HashMap<>();
        for(int delta=0;delta<=1;delta++){
            int candidateDay=day+delta;
            int first=delta==0?Math.max(420,((minute+14)/15)*15):420;
            for(int t=first;t<=1440-ARRIVAL-DURATION-1;t+=15){
                ResidentSchedule.Entry e=schedule.at(candidateDay,t);
                if(e==null)continue;
                if(!Household.validKey(e.location)||!available(e,contact,e.location)){
                    // A certified unavailable interval cannot contain an offer.
                    // Skip only its quarter-hour starts, not the boundary itself.
                    // Null entries and invalid hints keep the point-only search.
                    int until=schedule.stableUntil(candidateDay,t,e);
                    if(until>t&&until<=1440)t+=15*((until-t-1)/15);
                    continue;
                }
                if(!publicLot(lot.applyAsInt(e.location)))continue;
                int cost=routes.computeIfAbsent(e.location,travel::applyAsInt);
                if(cost<0)continue;
                long earliest=Math.max(t,(long)minute+cost-delta*1440L);
                if(eligibleArrival(candidateDay,earliest,t+ARRIVAL,nextConversation)<0)continue;
                if(availableThrough(schedule,candidateDay,t,t+ARRIVAL+DURATION,e))
                    return new MeetupPlan(contact,e.location,candidateDay,t);
            }
        }
        return null;
    }
    String save(int seed){return "1,"+seed+","+contact+","+place+","+day+","+start;}
    static MeetupPlan load(String data,int seed,int day,int minute,IntUnaryOperator affinity,IntUnaryOperator lot){
        if(data==null||data.length()>128||day<0||day>1_000_000||minute<0||minute>=1440||affinity==null||lot==null)return null;
        String[] v=data.split(",",-1);if(v.length!=6||!v[0].equals("1"))return null;
        try{
            int contact=Integer.parseInt(v[2]),place=Integer.parseInt(v[3]),d=Integer.parseInt(v[4]),t=Integer.parseInt(v[5]);
            if(Integer.parseInt(v[1])!=seed||!Household.validKey(contact)||!Household.validKey(place)||d<day||d>day+1||t<420||t>=1440-ARRIVAL-DURATION||t%15!=0||affinity.applyAsInt(contact)<MIN_AFFINITY||!publicLot(lot.applyAsInt(place)))return null;
            MeetupPlan p=new MeetupPlan(contact,place,d,t);return p.state(day,minute)==MISSED?null:p;
        }catch(NumberFormatException ignored){return null;}
    }
}
