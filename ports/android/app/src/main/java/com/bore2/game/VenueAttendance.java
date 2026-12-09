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

    private VenueAttendance(){}
}
