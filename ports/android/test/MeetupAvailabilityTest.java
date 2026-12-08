package com.bore2.game;

import java.util.List;
import java.util.function.IntBinaryOperator;

public final class MeetupAvailabilityTest {
    private static final int CONTACT=LifeRules.pack(20,30), PARK=LifeRules.pack(21,30);
    private static final MobileContacts.Resident RESIDENT=new MobileContacts.Resident(1234,CONTACT);
    private static final ResidentSchedule.Entry FREE=new ResidentSchedule.Entry(CONTACT,PARK,ResidentSchedule.LEISURE);
    private static final MeetupPlan.Schedule FIRST_DAY=(d,m)->d==0&&m>=600&&m<=660?FREE:null;
    private static final MeetupPlan.Schedule BOTH_DAYS=(d,m)->m>=600&&m<=660?FREE:null;

    private static void check(boolean ok,String message){
        if(!ok)throw new AssertionError(message);
    }
    private static IntBinaryOperator readiness(MobileContacts contacts){
        return (day,minute)->contacts.nextConversationMinute(CONTACT,day,minute);
    }
    private static MeetupPlan find(MobileContacts contacts,MeetupPlan.Schedule schedule,int travel){
        return MeetupPlan.find(CONTACT,contacts.affinity(CONTACT),0,600,schedule,k->16,k->travel,readiness(contacts));
    }
    private static MobileContacts loaded(String fields){
        MobileContacts contacts=new MobileContacts();
        contacts.load(CONTACT+","+fields);
        return contacts;
    }
    private static void readinessBoundaries(){
        MobileContacts contacts=loaded("100,0,1,600,2");
        String before=contacts.save();
        check(contacts.nextConversationMinute(CONTACT,0,629)==630,"cooldown still applies at 29 minutes");
        check(contacts.nextConversationMinute(CONTACT,0,630)==630,"full-affinity resident ready at exactly 30 minutes");
        check(contacts.nextConversationMinute(CONTACT,0,650)==650,"already ready returns the requested minute");
        check(contacts.nextConversationMinute(CONTACT,1,0)==0,"next day resets cooldown and budget");
        check(contacts.nextConversationMinute(CONTACT,Integer.MAX_VALUE,0)==0,"conversation accepts any nonnegative day");
        check(contacts.nextConversationMinute(PARK,0,600)==600,"unknown contact can converse in person");
        check(contacts.nextConversationMinute(-1,0,600)==-1&&
                contacts.nextConversationMinute(LifeRules.pack(1024,0),0,600)==-1&&
                contacts.nextConversationMinute(LifeRules.pack(0,1024),0,600)==-1,"invalid coordinates");
        check(contacts.nextConversationMinute(CONTACT,-1,0)==-1&&
                contacts.nextConversationMinute(CONTACT,0,-1)==-1&&
                contacts.nextConversationMinute(CONTACT,0,1440)==-1,"invalid date and minute");
        check(loaded("20,2,1,600").nextConversationMinute(CONTACT,1,900)==-1,"future-dated interaction");
        check(loaded("20,0,1,1410").nextConversationMinute(CONTACT,0,1439)==-1,"cooldown ending at midnight");
        check(loaded("20,0,1,1409").nextConversationMinute(CONTACT,0,1438)==1439,"last valid minute");
        check(before.equals(contacts.save()),"readiness leaves serialized history intact");
        check(contacts.converse(RESIDENT,0,0,629,false,-1)==-1,"same refusal during actual cooldown");
        check(contacts.converse(RESIDENT,0,0,630,false,-1)==3&&contacts.affinity(CONTACT)==100,
                "full-affinity conversation retains gain and capped affinity");

        StringBuilder full=new StringBuilder();
        for(int x=0;x<64;x++){
            if(x>0)full.append(';');
            full.append(LifeRules.pack(x,30)).append(",12,0,1,600,-1");
        }
        contacts.load(full.toString());
        int unknown=LifeRules.pack(64,30);
        check(contacts.nextConversationMinute(CONTACT,0,630)==630,"known contact ready with full book");
        check(contacts.nextConversationMinute(unknown,1,630)==-1,"unknown contact cannot fit in full book");
        check(contacts.converse(new MobileContacts.Resident(1234,unknown),0,1,630,false,-1)==-3,"full book status");
        check(contacts.converse(new MobileContacts.Resident(1234,unknown),0,1,630,true,-1)==-2,"unknown call status");
        check(full.toString().equals(contacts.save()),"full book queries and rejected calls leave history intact");
    }
    private static void arrivalWindow(){
        MobileContacts contacts=loaded("20,0,1,591");
        MeetupPlan inside=find(contacts,FIRST_DAY,10);
        check(inside!=null&&inside.start==600&&inside.firstConversationMinute(0,610,readiness(contacts))==621,
                "travel and cooldown can resolve inside the arrival window");
        check(inside.waitMinutesAt(PARK,0,610,readiness(contacts))==11,"wait out cooldown inside a ready window");
        check(inside.waitMinutesAt(PARK,0,561,readiness(contacts))==60&&
                inside.waitMinutesAt(PARK,0,560,readiness(contacts))==0,"wait capped at 60 minutes");
        check(inside.waitMinutesAt(CONTACT,0,610,readiness(contacts))==0&&
                inside.waitMinutesAt(PARK,0,610,(d,m)->-1)==0&&
                inside.waitMinutesAt(PARK,0,621,readiness(contacts))==0&&
                inside.waitMinutesAt(PARK,0,631,readiness(contacts))==0,
                "wait unavailable at wrong venue, without eligibility, when ready now or when missed");
        MeetupPlan last=find(loaded("20,0,1,600"),FIRST_DAY,30);
        check(last!=null&&last.start==600&&last.firstConversationMinute(0,630,(d,m)->m)==630,
                "travel and cooldown allow the last arrival minute");
        check(find(loaded("20,0,1,600"),FIRST_DAY,31)==null,"route arrives after the last minute");
        check(find(loaded("20,0,1,601"),FIRST_DAY,0)==null,"cooldown resolves after the last minute");
        check(find(contacts,FIRST_DAY,Integer.MAX_VALUE)==null,"extreme travel does not wrap into the window");
        check(inside.firstConversationMinute(0,631,(d,m)->m)==-1&&
                inside.firstConversationMinute(1,0,(d,m)->m)==-1,"missed plans have no readiness");
        check(inside.firstConversationMinute(0,615,(d,m)->m-1)==-1&&
                inside.firstConversationMinute(0,615,(d,m)->m+16)==-1,"malformed callback cannot grant a time");
        int[] scans={0};
        MeetupPlan.Schedule counted=(d,m)->{
            if(m%15!=0)scans[0]++;
            return FIRST_DAY.at(d,m);
        };
        check(MeetupPlan.find(CONTACT,20,0,600,counted,k->16,k->0,(d,m)->m-1)==null&&scans[0]==0,
                "reject invalid readiness before scanning schedule");
        check(MeetupPlan.find(CONTACT,20,0,600,counted,k->16,k->Integer.MAX_VALUE,(d,m)->{
            throw new AssertionError("unreachable arrival queried readiness");
        })==null&&scans[0]==0,"reject impossible travel before readiness and schedule scan");
        check(find(contacts,(d,m)->m==660?null:FIRST_DAY.at(d,m),0)==null,
                "schedule interruption at the final minute still prevents booking");
    }
    private static void dailyBudgetAndOldSave(){
        MobileContacts contacts=new MobileContacts();
        for(int minute=510;minute<=570;minute+=30)
            check(contacts.talk(RESIDENT,RESIDENT.favorite,0,minute,false)>0,"fixture conversation succeeds");
        check(contacts.converse(RESIDENT,0,0,600,false,-1)==-1,"same-day completion would fail");
        String before=contacts.save();
        int[] routeQueries={0};
        MeetupPlan tomorrow=MeetupPlan.find(CONTACT,contacts.affinity(CONTACT),0,600,BOTH_DAYS,k->16,k->{
            routeQueries[0]++;
            return 0;
        },readiness(contacts));
        check(tomorrow!=null&&tomorrow.day==1&&tomorrow.start==600,"daily cap moves the offer to tomorrow");
        check(routeQueries[0]==1,"routes cached per destination across appointment windows and days");
        check(tomorrow.firstConversationMinute(0,1439,readiness(contacts))==600,"upcoming plan checks the planned day");
        check(tomorrow.waitMinutesAt(PARK,0,1439,readiness(contacts))==0,"no wait tonight for tomorrow's appointment");
        check(find(contacts,FIRST_DAY,0)==null,"no offer when tomorrow has no public window");
        check(before.equals(contacts.save()),"planner leaves conversation ledger untouched");

        MobileContacts outings=loaded("20,0,2,570,2");
        String oldSave="1,1234,"+CONTACT+","+PARK+",0,600";
        MeetupPlan saved=MeetupPlan.load(oldSave,1234,0,599,outings::affinity,k->16);
        check(saved!=null&&oldSave.equals(saved.save(1234)),"old v1 save round-trips unchanged");
        String overflowedStart="1,1234,"+CONTACT+","+PARK+",0,2147483595";
        check(MeetupPlan.load(overflowedStart,1234,0,599,outings::affinity,k->16)==null,
                "v1 start must remain within the day even when adding its duration would overflow");
        check(saved.firstConversationMinute(0,599,readiness(outings))==600,"old plan reports current readiness");
        check(outings.awardActivity(List.of(FREE),List.of(FREE),PARK,0,600,6)!=null,
                "existing activity reward consumes last daily interaction");
        String after=outings.save();
        check(saved.firstConversationMinute(0,600,readiness(outings))==-1,"later activity makes saved plan stale");
        MeetupPlan resumed=MeetupPlan.load(oldSave,1234,0,600,outings::affinity,k->16);
        check(resumed!=null&&oldSave.equals(resumed.save(1234)),"transient unavailability does not invalidate old save");
        MeetupPlan later=find(outings,BOTH_DAYS,0);
        check(later!=null&&later.day==1&&after.equals(outings.save()),
                "activity consumes planning budget without queries changing history");
    }
    public static void main(String[] args){
        readinessBoundaries();
        arrivalWindow();
        dailyBudgetAndOldSave();
        System.out.println("MeetupAvailability: shared conversation budget, eligible arrival, stale plans and save compatibility PASS");
    }
}
