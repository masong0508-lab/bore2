package com.bore2.game;

/** Point and interval views of the roommate's schedule at the leased address. */
final class HomeCareSchedule implements HomeCare.Schedule {
    private final ResidentSchedule.Grid grid;
    private final int seed,member,rentedHome;
    private ResidentSchedule.Entry entry;
    private int lastDay,lastMinute,lastPhase;

    HomeCareSchedule(ResidentSchedule.Grid grid,int seed,int member,int rentedHome){
        this.grid=Household.validKey(member)&&Household.validKey(rentedHome)?grid:null;
        this.seed=seed;
        this.member=member;
        this.rentedHome=rentedHome;
    }
    @Override public int phase(int weekday,int minute){
        entry=grid!=null&&weekday>=0&&weekday<7&&minute>=0&&minute<1440
            ?grid.locatedAt(seed,member,rentedHome,weekday,minute):null;
        lastDay=weekday;
        lastMinute=minute;
        lastPhase=entry==null||(entry.phase==ResidentSchedule.HOME&&entry.location!=rentedHome)
            ?HomeCare.AWAY:entry.phase;
        return lastPhase;
    }
    @Override public int stableUntil(int weekday,int minute,int phase){
        if(minute<0||minute>=1440)return -1;
        if(entry!=null&&weekday==lastDay&&minute==lastMinute&&phase==lastPhase){
            int until=grid.stableUntil(minute,entry);
            if(until>minute&&until<=1440)return until;
        }
        return minute+1;
    }

    /** Could a commute end off-hour in (minute, minute+elapsed]? No grid lookup. */
    static boolean mayArrive(int minute,int elapsed){
        if(minute<0||minute>=1440||elapsed<=0)return false;
        int remaining=Math.min(elapsed,10080);
        int step=NeighborhoodMotion.MINUTES_PER_BLOCK;
        int horizon=2*ResidentSchedule.REACH*step;
        while(remaining>0){
            int boundary=NeighborhoodMotion.boundary(minute);
            int next=NeighborhoodMotion.nextBoundary(minute);
            int end=Math.min(next,minute+remaining);
            // locatedAt starts no trip at midnight. Each possible route length
            // gives one completion time, up to its bounded search diameter.
            if(boundary!=0){
                int first=boundary+((minute-boundary)/step+1)*step;
                for(int t=first;t<=end&&t<=boundary+horizon;t+=step){
                    if(t%60!=0)return true;
                }
                // A new schedule segment can also interrupt an ongoing trip.
                if(end==next&&next%60!=0&&next<=boundary+horizon)return true;
            }
            remaining-=end-minute;
            minute=end%1440;
        }
        return false;
    }
}
