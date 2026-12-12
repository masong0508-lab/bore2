package com.bore2.game;

import java.util.ArrayList;
import java.util.List;

/** Free guests who may join a venue activity, independent of the floor roster. */
final class VenueAttendance {
    static ArrayList<ResidentSchedule.Entry> admit(List<ResidentSchedule.Entry> present,
            int place,int day,int start,int finish,MeetupPlan meetup){
        ArrayList<ResidentSchedule.Entry> admitted=new ArrayList<>();
        if(present==null||!Household.validKey(place)||day<0||day>LifeRules.LIMIT||
                start<0||finish<start||finish>=1440)return admitted;

        int reserved=-1;
        if(meetup!=null&&meetup.place==place&&meetup.day==day&&
                start<=meetup.start+MeetupPlan.ARRIVAL&&finish>=meetup.start)reserved=meetup.contact;
        for(ResidentSchedule.Entry guest:present){
            if(guest!=null&&guest.home!=reserved&&MeetupPlan.available(guest,guest.home,place))admitted.add(guest);
        }
        return admitted;
    }

    /** Keep only guests who can actually stay through the entire event.
     * The same-day grid/agenda provides certified exclusive phase bounds. */
    static ArrayList<ResidentSchedule.Entry> admitThroughout(List<ResidentSchedule.Entry> present,
            int place,int day,int start,int finish,MeetupPlan meetup,
            java.util.function.IntFunction<MeetupPlan.Schedule> schedules){
        ArrayList<ResidentSchedule.Entry> admitted=admit(present,place,day,start,finish,meetup);
        if(schedules==null){admitted.clear();return admitted;}
        admitted.removeIf(guest->{
            MeetupPlan.Schedule schedule=schedules.apply(guest.home);
            if(schedule==null)return true;
            ResidentSchedule.Entry[] current={null};
            return !VenueWindow.covers(start,finish,t->{
                current[0]=schedule.at(day,t);
                return MeetupPlan.available(current[0],guest.home,place);
            },t->schedule.stableUntil(day,t,current[0]));
        });
        return admitted;
    }

    /** The player may choose one guest instead of automatic matchmaking.
     * Check the whole session again before charging. A stale choice must
     * never transfer its reward to a different person. */
    static boolean keepGuest(List<ResidentSchedule.Entry> admitted,MobileContacts contacts,
            int guest,int day,int finish,int gain){
        if(admitted==null||contacts.activityGain(guest,day,finish,gain)==0)return false;
        admitted.removeIf(entry->entry.home!=guest);
        return !admitted.isEmpty();
    }

    private VenueAttendance(){}
}
