package com.bore2.game;

import java.util.function.IntBinaryOperator;

/** Read-only agenda bound to a resident's schedule today and tomorrow. */
final class ResidentAgenda implements MeetupPlan.Schedule {
    private static final int DAY_MINUTES=1440, MAX_DAY=1_000_000;
    private final ResidentSchedule.Grid grid;
    private final int seed,identity,residence,day,weekday,lastDay;

    record Point(int day,int minute,ResidentSchedule.Entry entry){}

    ResidentAgenda(ResidentSchedule.Grid grid,int seed,int identity,int residence,int day,int weekday){
        this.grid=Household.validKey(identity)&&Household.validKey(residence)
                &&day>=0&&day<=MAX_DAY&&weekday>=0&&weekday<7?grid:null;
        this.seed=seed;
        this.identity=identity;
        this.residence=residence;
        this.day=day;
        this.weekday=weekday;
        this.lastDay=day<MAX_DAY?day+1:MAX_DAY;
    }

    private boolean validQuery(int day,int minute){
        return grid!=null&&day>=this.day&&day<=lastDay&&minute>=0&&minute<DAY_MINUTES;
    }

    @Override public ResidentSchedule.Entry at(int day,int minute){
        if(!validQuery(day,minute))return null;
        return grid.locatedAt(seed,identity,residence,(weekday+day-this.day)%7,minute);
    }

    @Override public int stableUntil(int day,int minute,ResidentSchedule.Entry entry){
        if(validQuery(day,minute)&&entry!=null&&entry.home==identity){
            int until=grid.stableUntil(minute,entry);
            if(until>minute&&until<=DAY_MINUTES)return until;
        }
        return MeetupPlan.Schedule.super.stableUntil(day,minute,entry);
    }

    Point next(int day,int minute){
        ResidentSchedule.Entry current=at(day,minute);
        if(current==null)return null;
        int from=stableUntil(day,minute,current);
        for(int d=day;d<=lastDay;d++,from=0){
            while(from<DAY_MINUTES){
                ResidentSchedule.Entry entry=at(d,from);
                if(entry==null)return null;
                if(entry.phase!=ResidentSchedule.COMMUTE&&(entry.phase!=current.phase||entry.location!=current.location))
                    return new Point(d,from,entry);
                from=stableUntil(d,from,entry);
            }
        }
        return null;
    }

    /** A short wait ends at the first callable minute. Keep the actual call optional. */
    static int phoneWait(Point opportunity,int today,int now,int energy,int food,MeetupPlan plan){
        if(opportunity==null||opportunity.day()!=today||opportunity.minute()>=DAY_MINUTES)return 0;
        int target=opportunity.minute(),elapsed=target-now;
        if(plan!=null&&plan.day==today&&plan.start<=target&&plan.state(today,now)!=MeetupPlan.MISSED)return 0;
        int[] needs=LifeRules.waitNeeds(now,elapsed,energy,food);
        return needs!=null&&needs[0]>=ContactReadiness.ENERGY_COST?elapsed:0;
    }

    /** Find a free minute with budget, without predicting the player's ability to call. */
    Point nextPhone(int day,int minute,IntBinaryOperator nextConversation){
        if(!validQuery(day,minute)||nextConversation==null)return null;
        for(int d=day;d<=lastDay;d++,minute=0){
            while(minute<DAY_MINUTES){
                ResidentSchedule.Entry entry=at(d,minute);
                if(entry==null)return null;
                int until=stableUntil(d,minute,entry);
                if(entry.phase==ResidentSchedule.HOME||entry.phase==ResidentSchedule.LUNCH||entry.phase==ResidentSchedule.LEISURE){
                    int ready=nextConversation.applyAsInt(d,minute);
                    if(ready>=minute&&ready<until)return new Point(d,ready,entry);
                }
                minute=until;
            }
        }
        return null;
    }
}
