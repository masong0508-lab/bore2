package com.bore2.game;

import java.util.ArrayList;
import java.util.List;

public final class VenueAttendanceTest {
    private static final int SEED=1234, HOTEL=28312050, WES=28377585, BEA=28312047;
    private static final int WEDNESDAY=2, OTHER_VENUE=28312051;

    public static void main(String[] args){
        reservesOnlyThePlannedContactDuringOverlap();
        rejectsInvalidVenueAndClock();
        admitsFreeGuestsAtThisVenueWithoutMutatingTheSnapshot();
        rejectsIneligibleStartingGuestsFromAnAward();
        awardsOnlyGuestsFreeAtBothHotelEndpoints();
        requiresFullAttendance();
        awardsEligibleGuestBeyondEight();
        usesCompletionTimeForCooldown();
        chosenGuest();
        communityIntroductions();
        respectsDailyLimitAndFullBook();
        System.out.println("Venue attendance: uncapped admission, meetup reservation and shared activity rewards PASS");
    }

    private static void reservesOnlyThePlannedContactDuringOverlap(){
        var wes=entry(WES,HOTEL,ResidentSchedule.LUNCH);
        var bea=entry(BEA,HOTEL,ResidentSchedule.LEISURE);
        var present=List.of(wes,bea);
        var meetup=loadMeetup(HOTEL,WEDNESDAY);
        // Actual meetup arrival runs from 750 through 780, inclusive.
        int[][] overlapping={{720,750},{780,810},{740,790},{760,770},{730,760},{770,800}};
        for(int[] times:overlapping){
            check(VenueAttendance.admit(present,HOTEL,WEDNESDAY,times[0],times[1],meetup).equals(List.of(bea)),
                "reserve Wes alone when the meetup overlaps "+times[0]+"–"+times[1]);
        }
        var contacts=new MobileContacts();
        check(award(contacts,List.of(wes),List.of(wes),WEDNESDAY,730,760,3,meetup)==null&&contacts.save().isEmpty(),
            "a reserved contact cannot earn an activity award");
        check(VenueAttendance.admit(present,HOTEL,WEDNESDAY,720,749,meetup).equals(present),"meetup starts after finish");
        check(VenueAttendance.admit(present,HOTEL,WEDNESDAY,781,810,meetup).equals(present),"meetup ends before start");
        check(VenueAttendance.admit(present,HOTEL,WEDNESDAY,740,790,loadMeetup(OTHER_VENUE,WEDNESDAY)).equals(present),
            "meetup at another venue leaves the guest available");
        check(VenueAttendance.admit(present,HOTEL,WEDNESDAY,740,790,loadMeetup(HOTEL,WEDNESDAY+1)).equals(present),
            "meetup on another life day leaves the guest available");
    }

    private static void rejectsInvalidVenueAndClock(){
        var present=List.of(entry(WES,HOTEL,ResidentSchedule.LEISURE));
        check(VenueAttendance.admit(List.of(entry(WES,-1,ResidentSchedule.LEISURE)),-1,2,732,777,null).isEmpty(),
            "invalid venue key cannot admit a matching entry");
        int[][] invalid={{-1,732,777},{1_000_001,732,777},{2,-1,777},{2,1440,1440},{2,777,732},{2,1400,1440}};
        for(int[] times:invalid){
            check(VenueAttendance.admit(present,HOTEL,times[0],times[1],times[2],null).isEmpty(),
                "reject invalid life day or interval "+times[0]+"/"+times[1]+"–"+times[2]);
        }
        check(VenueAttendance.admit(present,HOTEL,0,0,1439,null).equals(present),"first day and last minute are valid");
        check(VenueAttendance.admit(present,HOTEL,1_000_000,732,777,null).equals(present),"last supported life day is valid");
    }

    private static void admitsFreeGuestsAtThisVenueWithoutMutatingTheSnapshot(){
        var wes=entry(WES,HOTEL,ResidentSchedule.LUNCH);
        var bea=entry(BEA,HOTEL,ResidentSchedule.LEISURE);
        var present=new ArrayList<>(List.of(
            entry(LifeRules.pack(490,432),HOTEL,ResidentSchedule.WORK),wes,
            entry(LifeRules.pack(491,432),HOTEL,ResidentSchedule.SLEEP),
            entry(LifeRules.pack(492,432),HOTEL,ResidentSchedule.HOME),
            entry(LifeRules.pack(493,432),HOTEL,ResidentSchedule.COMMUTE),
            entry(LifeRules.pack(494,432),OTHER_VENUE,ResidentSchedule.LEISURE),bea));
        var original=List.copyOf(present);
        var admitted=VenueAttendance.admit(present,HOTEL,WEDNESDAY,732,777,null);
        check(admitted.equals(List.of(wes,bea)),"admit only the on-site lunch and leisure guests in snapshot order");
        admitted.clear();
        check(present.equals(original),"the caller's snapshot survives filtering and changes to the returned list");
        check(VenueAttendance.admit(List.of(),HOTEL,WEDNESDAY,732,777,null).isEmpty(),"no guests produces an empty admission");
    }

    private static void rejectsIneligibleStartingGuestsFromAnAward(){
        var excludedStarts=List.of(
            entry(WES,HOTEL,ResidentSchedule.WORK),
            entry(WES,HOTEL,ResidentSchedule.SLEEP),
            entry(WES,HOTEL,ResidentSchedule.HOME),
            entry(WES,OTHER_VENUE,ResidentSchedule.LEISURE));
        var finish=List.of(entry(WES,HOTEL,ResidentSchedule.LEISURE));
        var contacts=new MobileContacts();
        String previous="28377585,40,1,2,730,5";
        contacts.load(previous);
        for(var start:excludedStarts){
            var reward=award(contacts,List.of(start),finish,WEDNESDAY,732,777,3,null);
            check(reward==null&&contacts.save().equals(previous),
                "ineligible start phase "+start.phase+" at place "+start.location+" leaves the guest's contact unchanged");
        }
    }

    private static void awardsOnlyGuestsFreeAtBothHotelEndpoints(){
        var hotel=generatedHotelSchedule();
        var start=hotelSnapshot(hotel,WEDNESDAY,732);
        var finish=hotelSnapshot(hotel,WEDNESDAY,777);
        check(start.size()==1&&has(start,WES,ResidentSchedule.LUNCH),"only Wes is at the hotel at 732");
        check(finish.size()==2&&has(finish,BEA,ResidentSchedule.LUNCH)&&has(finish,WES,ResidentSchedule.LUNCH),
            "lower-key Bea arrives for lunch after the activity starts");
        var contacts=new MobileContacts();
        contacts.load("28377585,40,1,2,730,5");
        var reward=award(contacts,start,finish,WEDNESDAY,732,777,3,null);
        check(new MobileContacts.ActivityReward(WES,3).equals(reward)&&contacts.affinity(BEA)==0,
            "Wednesday 732–777 credits only Wes with +3");
        check(contacts.save().equals("28377585,43,2,1,777,5"),"award consumes one use without replacing the Books memory");
        check(contacts.nextConversationMinute(WES,WEDNESDAY,777)==807,"shared activity cooldown starts at completion");

        var afterLunch=hotelSnapshot(hotel,WEDNESDAY,780);
        check(afterLunch.size()==2&&has(afterLunch,BEA,ResidentSchedule.COMMUTE)&&has(afterLunch,WES,ResidentSchedule.COMMUTE),
            "both guests are still on the venue block at 780 but commuting");
        var cutoff=new MobileContacts();
        check(award(cutoff,hotelSnapshot(hotel,WEDNESDAY,735),afterLunch,WEDNESDAY,735,780,3,null)==null&&cutoff.save().isEmpty(),
            "Wednesday 735–780 pays no contact reward");

        var community=new MobileContacts();
        check(new MobileContacts.ActivityReward(WES,6).equals(award(community,hotelSnapshot(hotel,1,735),
            hotelSnapshot(hotel,1,770),1,735,770,6,null))&&community.affinity(WES)==6,"Tuesday 735–770 credits Wes with +6");
    }

    private static void requiresFullAttendance(){
        var wes=entry(WES,HOTEL,ResidentSchedule.LEISURE);
        var bea=entry(BEA,HOTEL,ResidentSchedule.LEISURE);
        var present=List.of(wes,bea);
        var admitted=VenueAttendance.admitThroughout(present,HOTEL,WEDNESDAY,732,777,null,
            key->(day,minute)->key==WES&&minute==750?
                entry(key,OTHER_VENUE,ResidentSchedule.LEISURE):entry(key,HOTEL,ResidentSchedule.LEISURE));
        check(admitted.equals(List.of(bea))&&present.equals(List.of(wes,bea)),
            "a returning guest is excluded, other guests and input snapshot are retained");
        check(VenueAttendance.admitThroughout(present,HOTEL,WEDNESDAY,732,777,null,
            key->null).isEmpty(),"unavailable schedules cannot earn credit");
        var hotel=generatedHotelSchedule();
        java.util.function.IntFunction<MeetupPlan.Schedule> schedules=key->new MeetupPlan.Schedule(){
            public ResidentSchedule.Entry at(int day,int minute){return hotel.located(SEED,key,day,minute);}
            public int stableUntil(int day,int minute,ResidentSchedule.Entry e){return hotel.stableUntil(minute,e);}
        };
        var real=VenueAttendance.admitThroughout(hotelSnapshot(hotel,WEDNESDAY,732),
            HOTEL,WEDNESDAY,732,777,null,schedules);
        check(real.size()==1&&real.get(0).home==WES,"actual native fixture still admits Wes throughout lunch");
        check(VenueAttendance.admitThroughout(hotelSnapshot(hotel,WEDNESDAY,735),
            HOTEL,WEDNESDAY,735,780,null,schedules).isEmpty(),"departure at endpoint refuses credit");
    }

    private static void awardsEligibleGuestBeyondEight(){
        var present=new ArrayList<ResidentSchedule.Entry>();
        for(int y=430;y<=431;y++){
            for(int x=497;x<=499;x++)present.add(entry(LifeRules.pack(x,y),HOTEL,ResidentSchedule.LEISURE));
        }
        present.add(entry(BEA,HOTEL,ResidentSchedule.LEISURE));
        present.add(entry(LifeRules.pack(497,432),HOTEL,ResidentSchedule.LEISURE));
        var ninth=entry(WES,HOTEL,ResidentSchedule.LEISURE);
        present.add(ninth);
        var before=List.copyOf(present);
        var finish=new ArrayList<>(List.of(ninth));
        var contacts=new MobileContacts();
        var reward=award(contacts,present,finish,WEDNESDAY,732,777,3,null);
        check(new MobileContacts.ActivityReward(WES,3).equals(reward),"ninth starting guest wins when the first eight leave");
        check(before.equals(present)&&finish.equals(List.of(ninth)),"reward leaves both ordered caller snapshots untouched");
    }

    private static void usesCompletionTimeForCooldown(){
        var guests=List.of(entry(WES,HOTEL,ResidentSchedule.LEISURE));
        var contacts=new MobileContacts();
        String previous="28377585,40,2,1,730,5";
        contacts.load(previous);
        check(award(contacts,guests,guests,WEDNESDAY,732,759,3,null)==null&&contacts.save().equals(previous),
            "a finish one minute before cooldown expiry changes nothing");
        check(new MobileContacts.ActivityReward(WES,3).equals(award(contacts,guests,guests,WEDNESDAY,732,760,3,null)),
            "cooldown still active at admission can expire exactly at completion");
        check(contacts.save().equals("28377585,43,2,2,760,5"),"existing same-day count increases once and Books stays remembered");
    }

    private static void chosenGuest(){
        var wes=entry(WES,HOTEL,ResidentSchedule.LEISURE);
        var bea=entry(BEA,HOTEL,ResidentSchedule.LUNCH);
        var both=List.of(bea,wes);
        var contacts=new MobileContacts();
        String original="28377585,98,2,1,747,5";
        contacts.load(original);
        check(contacts.activityGain(WES,WEDNESDAY,776,6)==0,"cooldown still running");
        check(contacts.activityGain(WES,WEDNESDAY,777,6)==2,"preview caps at 100");
        var admitted=VenueAttendance.admit(both,HOTEL,WEDNESDAY,732,777,null);
        check(VenueAttendance.keepGuest(admitted,contacts,WES,WEDNESDAY,777,6)&&
                admitted.equals(List.of(wes))&&contacts.save().equals(original),"choice is read only and pins Wes");
        check(contacts.awardActivity(admitted,List.of(bea),HOTEL,WEDNESDAY,777,6)==null&&contacts.save().equals(original),
                "no silent substitution if Wes leaves");
        var reserved=VenueAttendance.admit(both,HOTEL,WEDNESDAY,732,777,loadMeetup(HOTEL,WEDNESDAY));
        check(!VenueAttendance.keepGuest(reserved,contacts,WES,WEDNESDAY,777,6),"cannot spend a planned meetup");
        var reward=contacts.awardActivity(admitted,both,HOTEL,WEDNESDAY,777,6);
        check(new MobileContacts.ActivityReward(WES,2).equals(reward)&&contacts.affinity(BEA)==0&&
                contacts.lastTopic(WES)==5,"chosen guest beats lower key without changing a remembered topic");
        check(!VenueAttendance.keepGuest(admitted,contacts,WES,WEDNESDAY,777,6),"cannot replay the award");
    }

    private static void communityIntroductions(){
        var wes=entry(WES,HOTEL,ResidentSchedule.LEISURE);
        var bea=entry(BEA,HOTEL,ResidentSchedule.LUNCH);
        var both=List.of(wes,bea);
        var contacts=new MobileContacts();
        var history=new LocalResidents.PeerHistory();
        var all=VenueAttendance.admit(both,HOTEL,WEDNESDAY,732,777,null);
        var selected=new ArrayList<>(all);
        check(VenueAttendance.keepGuest(selected,contacts,WES,WEDNESDAY,777,6),"selected only Wes");
        var reward=contacts.awardActivity(selected,both,HOTEL,WEDNESDAY,777,6);
        check(VenueAttendance.introduce(history,SEED,WEDNESDAY,HOTEL,3,reward,all,both)<0,"ordinary activity");
        check(VenueAttendance.introduce(history,SEED,WEDNESDAY,HOTEL,6,null,all,both)<0,"no primary guest");
        check(VenueAttendance.introduce(history,SEED,WEDNESDAY,HOTEL,6,reward,selected,both)<0,"late arrival");
        check(VenueAttendance.introduce(history,SEED,WEDNESDAY,HOTEL,6,reward,all,List.of(wes))<0,"other guest left");
        check(VenueAttendance.introduce(history,SEED,WEDNESDAY,HOTEL,6,reward,all,List.of(bea))<0,"selected guest left");
        check(VenueAttendance.introduce(history,SEED,WEDNESDAY,HOTEL,6,reward,all,both)==BEA,"two guests meet");
        check(VenueAttendance.introduce(history,SEED,WEDNESDAY,HOTEL,6,reward,all,both)<0,"no double credit");
        check(contacts.affinity(BEA)==0&&contacts.affinity(WES)==6,"only Wes gains player affinity");
        var book=new MobileContacts();
        book.load(contacts.save());
        var replay=new LocalResidents.PeerHistory();
        check(replay.load(history.save(SEED),SEED,WEDNESDAY),"same-day reload");
        check(replay.mutualContact(SEED,BEA,book)==WES&&replay.mutualContact(SEED+1,BEA,book)<0,
                "only an actual acquaintance from this world can introduce the guest");
        var stranger=new MobileContacts.Resident(SEED,BEA);
        var hello=new ResidentDialogue(stranger.trait,stranger.favorite,0,ResidentSchedule.LEISURE,"Hotel",-1,false);
        check(hello.reply(0,"Wes").contains("Wes")&&hello.reply(6,"Wes").equals(hello.reply(6)),"named hello only");
        check(book.converse(stranger,0,WEDNESDAY,780,true,0,SEED,replay)<0&&book.affinity(BEA)==0,
                "knowing someone in common cannot bypass phone restrictions");
        check(book.converse(stranger,0,WEDNESDAY,780,false,0,SEED,replay)==7&&book.affinity(BEA)==7,
                "in-person first hello earns two extra points");
        book.load(book.save());
        check(replay.mutualContact(SEED,BEA,book)<0&&book.converse(stranger,0,WEDNESDAY,781,false,0,SEED,replay)<0,
                "no double introduction or cooldown bypass after reload");
        check(book.converse(stranger,0,WEDNESDAY,810,false,0,SEED,replay)==5&&book.affinity(WES)==6,
                "later greetings earn normal gains and leave Wes unchanged");
        var loaded=new LocalResidents.PeerHistory();
        check(loaded.load(history.save(SEED),SEED,WEDNESDAY+1)&&
                loaded.strengthBefore(SEED,BEA,WES,WEDNESDAY+1)==1,"meeting survives reload");
        check(VenueAttendance.introduce(loaded,SEED,WEDNESDAY+1,HOTEL,6,reward,all,both)==BEA&&
                loaded.strengthBefore(SEED,WES,BEA,WEDNESDAY+2)==2,"another day grows familiarity");
        var newcomer=entry(BEA-1,HOTEL,ResidentSchedule.LEISURE);
        var more=List.of(newcomer,bea,wes);
        int day=WEDNESDAY+2;
        check(VenueAttendance.introduce(loaded,SEED,day,HOTEL,6,reward,more,more)==BEA,
                "returning guest seeks an acquaintance before a lower numbered stranger");
        check(VenueAttendance.introduce(loaded,SEED,day,HOTEL,6,reward,more,more)==newcomer.home,
                "already met today, other guests still get a chance");
        check(VenueAttendance.introduce(loaded,SEED,day,HOTEL,6,reward,more,more)<0,
                "nobody left to introduce");
    }

    private static void respectsDailyLimitAndFullBook(){
        var guests=List.of(entry(WES,HOTEL,ResidentSchedule.LEISURE));
        var contacts=new MobileContacts();
        String dailyCap="28377585,40,2,3,700,5";
        contacts.load(dailyCap);
        check(award(contacts,guests,guests,WEDNESDAY,732,777,3,null)==null&&contacts.save().equals(dailyCap),
            "a guest at the daily cap receives no award and keeps their contact record");
        var fullBook=new StringBuilder();
        for(int x=0;x<64;x++){
            if(x>0)fullBook.append(';');
            fullBook.append(LifeRules.pack(x,100)).append(",10,1,1,700,5");
        }
        contacts.load(fullBook.toString());
        check(contacts.keys().length==64,"full book fixture");
        check(award(contacts,guests,guests,WEDNESDAY,732,777,3,null)==null&&contacts.save().equals(fullBook.toString()),
            "a full book cannot add an unknown guest or replace an existing contact");
    }

    private static MobileContacts.ActivityReward award(MobileContacts contacts,List<ResidentSchedule.Entry> before,
            List<ResidentSchedule.Entry> after,int day,int start,int finish,int gain,MeetupPlan meetup){
        return contacts.awardActivity(VenueAttendance.admit(before,HOTEL,day,start,finish,meetup),after,HOTEL,day,finish,gain);
    }

    private static MeetupPlan loadMeetup(int place,int day){
        var plan=MeetupPlan.load("1,1234,28377585,"+place+","+day+",750",SEED,WEDNESDAY,700,
            key->key==WES?40:0,key->key==place?15:-1);
        check(plan!=null,"valid saved meetup");
        return plan;
    }

    private static ResidentSchedule.Grid generatedHotelSchedule(){
        // Radius-six crop of the native seed 1234, generation 9 window around (498,432).
        // The scheduler reads only passability and lot IDs, written here in base 36.
        String lots="""
            ggeei6h9dcf9e
            tc6omg7bntlff
            crf95sepfef9e
            g37dts6lpm6on
            -------------
            b814ggmfen21g
            8g1211fple141
            g31141n7dt121
            100ggg1417114
            0121ggg0g141g
            10141ggg41211
            011211412j14g
            0010100000200
            """;
        int[] tiles=lots.lines().flatMapToInt(String::chars).map(code->code=='-'?0:(Character.digit(code,36)<<3)|1).toArray();
        return ResidentSchedule.Grid.create(498,432,6,tiles);
    }

    private static List<ResidentSchedule.Entry> hotelSnapshot(ResidentSchedule.Grid hotel,int weekday,int minute){
        return hotel.snapshot(SEED,498,432,0,weekday,minute,-1,-1);
    }

    private static boolean has(List<ResidentSchedule.Entry> entries,int guest,int phase){
        return entries.stream().anyMatch(e->e.home==guest&&e.location==HOTEL&&e.phase==phase);
    }

    private static ResidentSchedule.Entry entry(int key,int place,int phase){
        return new ResidentSchedule.Entry(key,place,phase);
    }

    private static void check(boolean condition,String message){
        if(!condition)throw new AssertionError(message);
    }
}
