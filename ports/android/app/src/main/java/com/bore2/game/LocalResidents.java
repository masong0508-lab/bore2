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
    // Townie-to-townie acquaintance history. A day can add
    // at most one meeting per pair. Read yesterday's strength for the
    // whole day so recording an arrival cannot change the current plan.
    static final class PeerHistory {
        static final String KEY="peerHistory";
        private static final int CAPACITY=16, MAX_TEXT=640;
        private record Meeting(int first,int second,int day,int strength,int previous){}
        private final ArrayList<Meeting> recent=new ArrayList<>(CAPACITY);
        private int world;
        // A completed outing can immediately inform a first hello. Scheduled
        // activities still use strengthBefore so an arrival cannot reroute itself.
        int mutualContact(int seed,int who,MobileContacts contacts){
            if(world!=seed||contacts.affinity(who)!=0)return -1;
            int best=-1,strength=0;
            for(Meeting m:recent){
                int other=who==m.first?m.second:who==m.second?m.first:-1;
                if(other<0||contacts.affinity(other)<=0)continue;
                if(m.strength>strength||(m.strength==strength&&other<best)){
                    best=other;strength=m.strength;
                }
            }
            return best;
        }
        int companionStrength(int seed,int a,int b,int day){
            if(a==b)return -1;
            if(world!=seed)return 0;
            int first=Math.min(a,b),second=Math.max(a,b);
            for(Meeting m:recent)if(m.first==first&&m.second==second)
                return m.day>=day?-1:m.strength;
            return 0;
        }
        int strengthBefore(int seed,int a,int b,int day){
            if(world!=seed||day<0||a==b)return 0;
            int first=Math.min(a,b),second=Math.max(a,b);
            for(Meeting m:recent)if(m.first==first&&m.second==second){
                if(day<m.day)return 0;
                return day==m.day?m.previous:m.strength;
            }
            return 0;
        }
        boolean met(int seed,int a,int b,int day){
            if(day<0||day>LifeRules.LIMIT||a==b||!Household.validKey(a)||!Household.validKey(b))return false;
            if(world!=seed){recent.clear();world=seed;}
            int first=Math.min(a,b),second=Math.max(a,b);
            for(int i=0;i<recent.size();i++){
                Meeting m=recent.get(i);
                if(m.first==first&&m.second==second){
                    if(day<=m.day)return false;
                    recent.set(i,new Meeting(first,second,day,Math.min(3,m.strength+1),m.strength));
                    return true;
                }
            }
            if(recent.size()==CAPACITY){
                // Protect today's meetings. A reunion buys three extra days
                // of retention under pressure, up to six days per pair.
                int oldest=-1,earliest=Integer.MAX_VALUE;
                for(int i=0;i<recent.size();i++){
                    Meeting m=recent.get(i);
                    int priority=m.day+3*(m.strength-1);
                    if(m.day<day&&priority<earliest){oldest=i;earliest=priority;}
                }
                if(oldest<0)return false;
                recent.remove(oldest);
            }
            recent.add(new Meeting(first,second,day,1,0));
            return true;
        }
        String save(int seed){
            if(world!=seed||recent.isEmpty())return "";
            StringBuilder out=new StringBuilder("1,").append(seed);
            for(Meeting m:recent)out.append(';').append(m.first).append(',').append(m.second)
                .append(',').append(m.day).append(',').append(m.strength).append(',').append(m.previous);
            return out.toString();
        }
        // Parse all records before admitting any. An old or missing record
        // means an empty history; a damaged record never partly restores.
        boolean load(String data,int seed,int currentDay){
            recent.clear();world=seed;
            if(data==null||data.isEmpty())return true;
            if(data.length()>MAX_TEXT||currentDay<0||currentDay>LifeRules.LIMIT)return false;
            String[] rows=data.split(";",-1);
            if(rows.length<2||rows.length>CAPACITY+1||!rows[0].equals("1,"+seed))return false;
            ArrayList<Meeting> restored=new ArrayList<>(CAPACITY);
            try{
                for(int i=1;i<rows.length;i++){
                    String[] v=rows[i].split(",",-1);
                    if(v.length!=5)return false;
                    int a=Integer.parseInt(v[0]),b=Integer.parseInt(v[1]),day=Integer.parseInt(v[2]),
                        strength=Integer.parseInt(v[3]),previous=Integer.parseInt(v[4]);
                    if(!Household.validKey(a)||!Household.validKey(b)||a>=b||day<0||day>currentDay
                        ||previous<0||previous>3||strength!=Math.min(3,previous+1))return false;
                    for(Meeting old:restored)if(old.first==a&&old.second==b)return false;
                    restored.add(new Meeting(a,b,day,strength,previous));
                }
            }catch(NumberFormatException ex){return false;}
            recent.addAll(restored);
            if(!save(seed).equals(data)){recent.clear();return false;}
            return true;
        }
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
        return socialPair(seed,day,minute,meetingSpace,null);
    }
    SocialPair socialPair(int seed,int day,int minute,boolean meetingSpace,PeerHistory history){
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
                int known=history==null?0:history.strengthBefore(seed,a.home,b.home,day);
                boolean quiet=known==0&&(ta==1||ta==3||tb==1||tb==3);
                if((pairHash(sa,sb,slot)&7)>=(quiet?1:4+known))continue;
                int rank=(pairHash(sa,sb,0)&15)*8+(ta==tb?12:0)
                    +(interest==MobileContacts.favoriteForTrait(sb&15)?32:0)+known*24;
                int first=Math.min(a.home,b.home),second=Math.max(a.home,b.home);
                if(rank>bestRank||(rank==bestRank&&(first<best.first()||(first==best.first()&&second<best.second())))){
                    bestRank=rank;best=new SocialPair(first,second);
                }
            }
        }
        return best;
    }
    /** Established acquaintances may choose a shared service instead of
     * another greeting. Never route a pair upstairs to an absent service,
     * into a closed meal window, or monopolize the player's last approach. */
    static int sharedService(SocialPair pair,PeerHistory history,int seed,int day,int minute,InteriorPlan floor,int landing){
        if(pair==null||history==null||floor==null||!floor.commercial||day<0||minute<0||minute>=1440)
            return VenueRules.MEET;
        int known=history.strengthBefore(seed,pair.first(),pair.second(),day);
        if(known<2||!ResidentSchedule.openAt(floor.lot,minute))return VenueRules.MEET;
        int a=ResidentSchedule.trait(seed,pair.first()),b=ResidentSchedule.trait(seed,pair.second());
        int interestA=MobileContacts.favoriteForTrait(a),interestB=MobileContacts.favoriteForTrait(b);
        boolean sharedInterest=interestA==interestB;
        // Keep ordinary chats in rotation; long-term preferences remain
        // deterministic across scene refresh, menu opening and reload.
        int choice=pairHash(pair.first(),pair.second(),day*48+minute/30)&3;
        if(choice==0)return VenueRules.MEET;
        if(choice==1&&VenueRules.mealOpen(floor.lot,minute)&&pairSeats(floor,VenueRules.MEAL,landing)!=null)
            return VenueRules.MEAL;
        if(sharedInterest&&pairSeats(floor,VenueRules.ACTIVITY,landing)!=null)return VenueRules.ACTIVITY;
        if(known>=3&&VenueRules.mealOpen(floor.lot,minute)&&pairSeats(floor,VenueRules.MEAL,landing)!=null)
            return VenueRules.MEAL;
        return VenueRules.MEET;
    }
    // Pick one actual service approach and an adjacent companion cell.
    // Leave a different service approach for the player. The real crowd
    // solver still checks reachability of every committed movement step.
    static int[] pairSeats(InteriorPlan floor,int service,int landing){
        if(floor==null)return null;
        int slot=floor.slotFor(service);
        if(slot<0)return null;
        int object=floor.objects[slot];
        for(int d=0;d<4;d++){
            int a=InteriorPlan.neighbor(object,d);
            if(a==floor.entry||a==landing||!floor.canUse(a,slot))continue;
            for(int k=0;k<4;k++){
                int b=InteriorPlan.neighbor(a,k);
                if(b==floor.entry||b==landing||!floor.canStep(a,b)||floor.canUse(b,slot))continue;
                for(int r=0;r<4;r++){
                    int spare=InteriorPlan.neighbor(object,r);
                    if(spare!=a&&spare!=b&&floor.canUse(spare,slot))return new int[]{a,b};
                }
            }
        }
        return null;
    }
    static boolean peerService(int service){
        return service==VenueRules.MEET||service==VenueRules.MEAL||service==VenueRules.ACTIVITY;
    }
    static String peerActivity(int service){
        return service==VenueRules.MEAL?"sharing a meal":service==VenueRules.ACTIVITY?"sharing an activity":"meeting";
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
