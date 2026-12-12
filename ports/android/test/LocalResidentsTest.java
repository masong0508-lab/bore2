package com.bore2.game;

import java.util.ArrayList;
import java.util.List;

import static com.bore2.game.ContactReadiness.LocalAccess.*;

public final class LocalResidentsTest {
    private static final int PLACE = 28443129, DAY = 2, MINUTE = 750, CAFE = 21;

    public static void main(String[] args) {
        List<ResidentSchedule.Entry> schedule = new ArrayList<>();
        for (int id = 1; id <= 11; id++) schedule.add(new ResidentSchedule.Entry(id, PLACE, ResidentSchedule.WORK));
        LocalResidents locals = select(schedule, PLACE, null, null, 0);
        check(locals.entries().size() == 11, "floor lost an eligible resident: " + locals.entries().size());
        check(locals.menu().size() == 8 && locals.menu().get(7).home == 8, "menu cap and order");
        check(locals.access(9, false, true) == PRESENT, "adjacent overflow worker may converse");
        check(locals.access(9, true, false) == ABSENT, "Meet station cannot reach a distant overflow worker");
        check(locals.access(8, false, false) == APPROACH_RESIDENT, "listed worker needs approach");
        check(locals.access(8, true, false) == PRESENT, "Meet station reaches a listed worker");

        schedule.set(8, new ResidentSchedule.Entry(9, PLACE, ResidentSchedule.COMMUTE));
        check(select(schedule, PLACE, null, null, 0).access(9, false, true) == ABSENT,
            "adjacency cannot revive a commuter");
        schedule.set(8, new ResidentSchedule.Entry(9, PLACE, ResidentSchedule.SLEEP));
        check(select(schedule, PLACE, null, null, 0).access(9, false, true) == ABSENT,
            "adjacency cannot revive a sleeper");
        check(select(schedule, PLACE, null, null, 1).access(1, false, true) == ABSENT,
            "adjacency cannot cross home floors");

        schedule.set(8, new ResidentSchedule.Entry(9, PLACE, ResidentSchedule.LUNCH));
        MeetupPlan lunch = plan(9);
        locals = select(schedule, PLACE, lunch, null, 0);
        check(locals.priority() == 9 && locals.menu().get(0).home == 9 && locals.menu().get(1).home == 1
            && locals.entries().size() == 11, "READY lunch guest is first and appears once");
        MeetupPlan working = plan(11);
        check(select(schedule, PLACE, working, null, 0).priority() == -1,
            "READY priority still requires a free guest");
        BuildingPlan tower = BuildingPlan.create(BuildingPlanTest.raw(21, 7, 8, false), 12, 2, true);
        check(tower.floorFor(VenueRules.WORK) == 1 && tower.floorFor(VenueRules.MEAL) == 0,
            "two distinct cafe service floors");
        check(select(schedule, PLACE, null, tower, 0).access(1, false, true) == ABSENT,
            "a nearby-looking upstairs worker is absent on the dining floor");
        check(select(schedule, PLACE, null, tower, 1).access(1, false, true) == PRESENT,
            "worker on the actual work floor");
        check(select(schedule, PLACE, lunch, tower, 1).priority() == -1,
            "ground floor meetup does not receive priority upstairs");
        check(select(schedule, PLACE, lunch, tower, 0).priority() == 9,
            "ground floor meetup receives priority on its floor");
        check(select(schedule, PLACE, null, tower, -1).entries().size() == 11,
            "outside the building floor filtering is disabled");
        check(select(schedule, PLACE + 1, null, tower, 0).access(9, false, true) == ABSENT,
            "an adjacent-looking guest elsewhere is absent");
        check(select(schedule, PLACE, working, tower, 1).access(11, false, true) == PRESENT,
            "a ready saved plan cannot move a working contact off the work floor");
        check(select(schedule, PLACE, working, tower, 0).access(11, false, true) == ABSENT,
            "a ready saved plan cannot move a working contact to the Meet floor");
        meetupStation(tower);
        socialPairs();
        sharedActivities();
        peerHistory();
        System.out.println("LocalResidents floor, menu, adjacency, priority and autonomous social pair checks passed");
    }

    private static void socialPairs(){
        List<ResidentSchedule.Entry> people=new ArrayList<>();
        for(int id=1;id<=6;id++)people.add(new ResidentSchedule.Entry(id,PLACE,ResidentSchedule.LEISURE));
        people.add(new ResidentSchedule.Entry(7,PLACE,ResidentSchedule.WORK));
        people.add(new ResidentSchedule.Entry(8,PLACE,ResidentSchedule.LUNCH));
        LocalResidents local=new LocalResidents(people,-1);
        List<ResidentSchedule.Entry> reversed=new ArrayList<>(people);
        java.util.Collections.reverse(reversed);
        LocalResidents other=new LocalResidents(reversed,-1);
        int encounters=0;
        for(int day=0;day<7;day++)for(int minute=0;minute<1440;minute+=30){
            LocalResidents.SocialPair p=local.socialPair(1234,day,minute,true);
            check(java.util.Objects.equals(p,other.socialPair(1234,day,minute,true)),"order independent pair");
            check(java.util.Objects.equals(p,local.socialPair(1234,day,minute+29,true)),"stable social interval");
            check(local.socialPair(1234,day,minute,false)==null,"no meeting space");
            check(new LocalResidents(people,1).socialPair(1234,day,minute,true)==null,"appointment priority");
            if(p!=null){
                check(p.first()!=p.second()&&p.first()>=1&&p.second()<=6,"free-time people only");
                check(p.partner(p.first())==p.second()&&p.partner(p.second())==p.first()&&p.partner(7)==-1,"mutual pair");
                encounters++;
            }
        }
        check(encounters>0,"venue encounters occur");
        check(new LocalResidents(List.of(people.get(6),people.get(7)),-1).socialPair(1234,0,720,true)==null,"no on-shift or eating pair");
    }

    private static void peerHistory(){
        LocalResidents.PeerHistory h=new LocalResidents.PeerHistory();
        check(h.strengthBefore(1234,1,2,0)==0,"unmet pair");
        h.met(1234,1,2,0);h.met(1234,2,1,0);
        check(h.strengthBefore(1234,2,1,0)==0,"current-day plan remains unchanged");
        check(h.strengthBefore(1234,2,1,1)==1,"first real meeting remembered");
        h.met(1234,2,1,1);h.met(1234,1,2,1);
        check(h.strengthBefore(1234,1,2,1)==1,"same-day meetings cannot farm familiarity");
        check(h.strengthBefore(1234,1,2,2)==2,"second day increases familiarity");
        h.met(1234,1,2,2);h.met(1234,1,2,3);
        check(h.strengthBefore(1234,1,2,4)==3,"bounded familiarity");
        check(h.strengthBefore(1234,1,3,4)==0,"unrelated identity unaffected");
        String saved=h.save(1234);
        LocalResidents.PeerHistory restored=new LocalResidents.PeerHistory();
        check(restored.load(saved,1234,4)&&restored.save(1234).equals(saved),"canonical history round trip");
        check(restored.strengthBefore(1234,1,2,4)==3,"reload preserves familiarity");
        check(!restored.load(saved+";1,2,4,3,2",1234,4)&&restored.save(1234).isEmpty(),"duplicate record rejected atomically");
        check(!restored.load(saved,999,4)&&restored.save(999).isEmpty(),"foreign world history rejected");
        check(!restored.load(saved,1234,0),"future history rejected");
        check(restored.load("",1234,4)&&restored.save(1234).isEmpty(),"legacy life starts with no history");
        check(h.strengthBefore(999,1,2,4)==0,"world isolation");
        h.met(999,1,2,4);
        check(h.strengthBefore(1234,1,2,5)==0,"new world clears old history");
        for(int i=0;i<16;i++)h.met(999,10+i,50+i,5);
        check(h.strengthBefore(999,1,2,6)==0,"bounded history evicts oldest");
        for(int i=0;i<16;i++)check(h.strengthBefore(999,10+i,50+i,6)==1,"recent pair retained");
        h.met(999,80,81,5);
        check(h.strengthBefore(999,80,81,6)==0,"same-day capacity remains stable");
        var keep=new LocalResidents.PeerHistory();
        for(int d=0;d<3;d++)keep.met(1234,1,2,d);
        for(int i=0;i<15;i++)keep.met(1234,10+i,50+i,3);
        check(keep.met(1234,90,91,4)&&keep.strengthBefore(1234,1,2,5)==3,"retain a recurring bond over a passing greeting");
        for(int i=0;i<16;i++)check(keep.met(1234,100+i,150+i,30),"old records eventually give way");
        check(keep.strengthBefore(1234,1,2,31)==0,"no permanent locked slots");
        int quiet=1;
        while(ResidentSchedule.trait(1234,quiet)!=8&&ResidentSchedule.trait(1234,quiet)!=13)quiet++;
        int other=quiet+1;
        LocalResidents pair=new LocalResidents(List.of(
            new ResidentSchedule.Entry(quiet,PLACE,ResidentSchedule.LEISURE),
            new ResidentSchedule.Entry(other,PLACE,ResidentSchedule.LEISURE)), -1);
        LocalResidents.PeerHistory known=new LocalResidents.PeerHistory();
        known.met(1234,quiet,other,0);
        int strangers=0,familiar=0;
        for(int minute=0;minute<1440;minute+=30){
            if(pair.socialPair(1234,1,minute,true)!=null)strangers++;
            if(pair.socialPair(1234,1,minute,true,known)!=null)familiar++;
        }
        check(familiar>strangers,"quiet resident becomes more willing to greet familiar company");
    }

    private static void sharedActivities(){
        final int seed=1234;
        int a=1,b=2;
        while(MobileContacts.favoriteForTrait(ResidentSchedule.trait(seed,a))!=MobileContacts.favoriteForTrait(ResidentSchedule.trait(seed,b)))b++;
        LocalResidents.SocialPair pair=new LocalResidents.SocialPair(a,b);
        LocalResidents.PeerHistory history=new LocalResidents.PeerHistory();
        history.met(seed,a,b,0);history.met(seed,a,b,1);history.met(seed,a,b,2);
        int meals=0,activities=0,chats=0;
        for(int world=0;world<48;world++){
            InteriorPlan floor=BuildingPlan.create(BuildingPlanTest.raw(21,7,8,false),world,1,true).floor(0);
            for(int day=3;day<8;day++)for(int minute=0;minute<1440;minute+=30){
                int s=LocalResidents.sharedService(pair,history,seed,day,minute,floor,-1);
                check(s==LocalResidents.sharedService(pair,history,seed,day,minute+1,floor,-1),"stable shared service interval");
                check(LocalResidents.sharedService(pair,null,seed,day,minute,floor,-1)==VenueRules.MEET,"unfamiliar pair chats");
                check(LocalResidents.sharedService(null,history,seed,day,minute,floor,-1)==VenueRules.MEET,"no phantom pair");
                if(s==VenueRules.MEET){chats++;continue;}
                int slot=floor.slotFor(s),free=0;
                check(slot>=0&&ResidentSchedule.openAt(floor.lot,minute),"shared service exists and open");
                int[] seats=LocalResidents.pairSeats(floor,s,-1);
                check(seats!=null&&seats[0]!=floor.entry&&seats[1]!=floor.entry&&floor.canUse(seats[0],slot)
                      &&floor.canStep(seats[0],seats[1])&&!floor.canUse(seats[1],slot),"valid adjacent companion cells");
                for(int d=0;d<4;d++){
                    int cell=InteriorPlan.neighbor(floor.objects[slot],d);
                    if(cell!=seats[0]&&cell!=seats[1]&&floor.canUse(cell,slot))free++;
                }
                check(free>=1,"two residents leave a player approach");
                int[] landingSeats=LocalResidents.pairSeats(floor,s,seats[1]);
                check(landingSeats==null||landingSeats[0]!=seats[1]&&landingSeats[1]!=seats[1],"do not reserve a stair landing");
                if(s==VenueRules.MEAL){
                    check(VenueRules.mealOpen(floor.lot,minute),"meal service is open");
                    meals++;
                }else {check(s==VenueRules.ACTIVITY,"only supported shared activities");activities++;}
            }
        }
        check(chats>0&&meals>0&&activities>0,"shared meals, hobbies and chats all occur");
        check(LocalResidents.sharedService(pair,history,seed,0,720,null,-1)==VenueRules.MEET,"missing floor safe");
        System.out.println("Townie shared activities: "+meals+" meal, "+activities+" hobby, "+chats+" chat choices");
    }

    private static LocalResidents select(List<ResidentSchedule.Entry> entries,int place,MeetupPlan plan,BuildingPlan building,int floor){
        return LocalResidents.select(entries,place,plan,DAY,MINUTE,building,floor);
    }

    private static MeetupPlan plan(int contact){
        MeetupPlan plan=MeetupPlan.load("1,1234,"+contact+","+PLACE+",2,750",1234,DAY,MINUTE,k->40,k->CAFE);
        check(plan!=null,"saved cafe meetup fixture");
        return plan;
    }

    private static void meetupStation(BuildingPlan tower){
        ResidentSchedule.Entry worker=new ResidentSchedule.Entry(11,PLACE,ResidentSchedule.WORK);
        ResidentSchedule.Entry guest=new ResidentSchedule.Entry(11,PLACE,ResidentSchedule.LUNCH);
        MeetupPlan plan=plan(11);
        LocalResidents floor=select(List.of(worker),PLACE,plan,tower,1);
        check(floor.priority()==-1&&floor.venueRole(worker,true)==VenueRules.WORK,
            "the on-shift appointment contact keeps their work role and floor");
        floor=select(List.of(guest),PLACE,plan,tower,0);
        check(floor.priority()==11&&floor.venueRole(guest,false)==VenueRules.MEET,
            "an available appointment contact takes the ground-floor Meet role");
        floor=LocalResidents.select(List.of(guest),PLACE,plan,DAY,MINUTE-1,tower,0);
        check(floor.priority()==-1&&floor.venueRole(guest,false)==VenueRules.MEAL,
            "an early arrival keeps the resident's lunch role until the window opens");
        check(LocalResidents.meetupAccess(plan,guest,PLACE,DAY,MINUTE,CAFE,false,false,false)==LocalResidents.MeetupAccess.ENTER,
            "a ready appointment outside a supported venue must enter before talking");
        check(LocalResidents.meetupAccess(plan,guest,PLACE,DAY,MINUTE,CAFE,true,false,false)==LocalResidents.MeetupAccess.APPROACH,
            "entering the venue alone does not allow an appointment chat");
        check(LocalResidents.meetupAccess(plan,guest,PLACE,DAY,MINUTE,CAFE,true,true,false)==LocalResidents.MeetupAccess.READY,
            "a free guest becomes reachable at the Meet station");
        check(LocalResidents.meetupAccess(plan,guest,PLACE,DAY,MINUTE,CAFE,true,false,true)==LocalResidents.MeetupAccess.READY,
            "existing direct indoor resident access also allows an appointment chat");
        check(LocalResidents.meetupAccess(plan,guest,PLACE,DAY,MINUTE,11,false,false,false)==LocalResidents.MeetupAccess.READY,
            "a public venue without an interior station still allows an outdoor meetup");
        check(LocalResidents.meetupAccess(plan,worker,PLACE,DAY,MINUTE,CAFE,true,true,false)==LocalResidents.MeetupAccess.UNAVAILABLE,
            "the station cannot authorize a chat after the contact starts working");
        check(!LocalResidents.readyAppointment(plan,new ResidentSchedule.Entry(12,PLACE,ResidentSchedule.LUNCH),PLACE,DAY,MINUTE)
            &&!LocalResidents.readyAppointment(plan,new ResidentSchedule.Entry(11,PLACE+1,ResidentSchedule.LUNCH),PLACE,DAY,MINUTE)
            &&!LocalResidents.readyAppointment(plan,guest,PLACE+1,DAY,MINUTE)
            &&!LocalResidents.readyAppointment(plan,guest,PLACE,DAY+1,MINUTE)
            &&LocalResidents.readyAppointment(plan,guest,PLACE,DAY,780)
            &&!LocalResidents.readyAppointment(plan,guest,PLACE,DAY,781),
            "appointment priority requires exact contact, place, day and arrival minute");
    }

    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }
}
