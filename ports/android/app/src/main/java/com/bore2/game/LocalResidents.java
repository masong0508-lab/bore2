package com.bore2.game;

import java.util.ArrayList;
import java.util.List;

/** Current floor membership in presentation order. Only the Meet locals menu is capped. */
record LocalResidents(List<ResidentSchedule.Entry> entries, int priority) {
    private static final int MENU_LIMIT = 8;

    enum MeetupAccess { ENTER, APPROACH, READY, UNAVAILABLE }

    static boolean readyAppointment(MeetupPlan plan, ResidentSchedule.Entry person, int place, int day, int minute) {
        return plan != null && person != null && plan.completeAt(person.home, place, day, minute) &&
            MeetupPlan.available(person, plan.contact, place);
    }

    static MeetupAccess meetupAccess(MeetupPlan plan, ResidentSchedule.Entry person, int place, int day, int minute,
                                     int lot, boolean indoors, boolean atStation, boolean adjacent) {
        if (!readyAppointment(plan, person, place, day, minute)) return MeetupAccess.UNAVAILABLE;
        if (!VenueRules.has(lot, VenueRules.MEET)) return MeetupAccess.READY;
        if (!indoors) return MeetupAccess.ENTER;
        return atStation || adjacent ? MeetupAccess.READY : MeetupAccess.APPROACH;
    }

    static LocalResidents select(List<ResidentSchedule.Entry> present, int place, MeetupPlan plan, int day, int minute,
                                 BuildingPlan building, int currentFloor) {
        List<ResidentSchedule.Entry> entries = new ArrayList<>();
        int priority = -1;
        for (ResidentSchedule.Entry person : present) {
            if (person.location != place || person.phase == ResidentSchedule.SLEEP ||
                person.phase == ResidentSchedule.COMMUTE) continue;
            boolean planned = readyAppointment(plan, person, place, day, minute);
            if (currentFloor >= 0 && floorFor(person, planned, building) != currentFloor) continue;
            if (planned) {
                priority = person.home;
                entries.add(0, person);
            } else {
                entries.add(person);
            }
        }
        return new LocalResidents(entries, priority);
    }

    /** One mutually exclusive, deterministic free-time encounter per floor.
     * A scheduled player appointment always has first claim on the station. */
    record SocialPair(int first,int second) {
        int partner(int id){return id==first?second:id==second?first:-1;}
    }
    private static int tone(int seed,int home){
        int trait=ResidentSchedule.trait(seed,home);
        return trait==1?1:trait==6?2:trait==8||trait==13?3:0;
    }
    private static int pairHash(int a,int b,int slot){
        if((a^Integer.MIN_VALUE)>(b^Integer.MIN_VALUE)){int q=a;a=b;b=q;}
        int h=a*0x9e3779b9+b*0x85ebca6b+slot*0xc2b2ae35;
        h^=h>>>16;h*=0x7feb352d;return h^(h>>>15);
    }
    SocialPair socialPair(int seed,int day,int minute,boolean meetingSpace){
        if(!meetingSpace||priority>=0||day<0||minute<0||minute>=1440)return null;
        int count=Math.min(entries.size(),MENU_LIMIT),slot=day*48+minute/30;
        SocialPair best=null;int bestRank=Integer.MIN_VALUE;
        for(int i=0;i<count;i++){
            ResidentSchedule.Entry a=entries.get(i);
            if(a.phase!=ResidentSchedule.LEISURE)continue;
            int sa=ResidentSchedule.mix(seed^a.home),ta=tone(seed,a.home);
            int interest=MobileContacts.favoriteForTrait(sa&15);
            for(int k=i+1;k<count;k++){
                ResidentSchedule.Entry b=entries.get(k);
                if(b.phase!=ResidentSchedule.LEISURE||a.home==b.home||a.location!=b.location)continue;
                int sb=ResidentSchedule.mix(seed^b.home),tb=tone(seed,b.home);
                boolean quiet=ta==1||ta==3||tb==1||tb==3;
                if((pairHash(sa,sb,slot)&7)>=(quiet?1:4))continue;
                int rank=(pairHash(sa,sb,0)&15)*8+(ta==tb?12:0)
                    +(interest==MobileContacts.favoriteForTrait(sb&15)?32:0);
                int first=Math.min(a.home,b.home),second=Math.max(a.home,b.home);
                if(rank>bestRank||(rank==bestRank&&(first<best.first()||(first==best.first()&&second<best.second())))){
                    bestRank=rank;best=new SocialPair(first,second);
                }
            }
        }
        return best;
    }
    int venueRole(ResidentSchedule.Entry person, boolean hasActivity) {
        if (person.home == priority) return VenueRules.MEET;
        if (person.phase == ResidentSchedule.WORK) return VenueRules.WORK;
        if (person.phase == ResidentSchedule.LUNCH) return VenueRules.MEAL;
        return hasActivity ? VenueRules.ACTIVITY : VenueRules.MEET;
    }

    private static int floorFor(ResidentSchedule.Entry person, boolean planned, BuildingPlan building) {
        if (building == null || !building.floor(0).commercial) return 0;
        int service = VenueRules.MEET;
        if (!planned && person.phase == ResidentSchedule.WORK) service = VenueRules.WORK;
        if (!planned && person.phase == ResidentSchedule.LUNCH) service = VenueRules.MEAL;
        int floor = building.floorFor(service);
        return floor >= 0 ? floor : Math.max(0, building.floorFor(VenueRules.MEET));
    }

    List<ResidentSchedule.Entry> menu() {
        return entries.subList(0, Math.min(entries.size(), MENU_LIMIT));
    }

    ContactReadiness.LocalAccess access(int key, boolean canUseMenu, boolean adjacent) {
        for (int i = 0; i < entries.size(); i++) {
            if (entries.get(i).home != key) continue;
            if (adjacent) return ContactReadiness.LocalAccess.PRESENT;
            if (i >= MENU_LIMIT) return ContactReadiness.LocalAccess.ABSENT;
            return canUseMenu ? ContactReadiness.LocalAccess.PRESENT : ContactReadiness.LocalAccess.APPROACH_RESIDENT;
        }
        return ContactReadiness.LocalAccess.ABSENT;
    }
}
