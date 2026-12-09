"""Run selected production Activity method bodies with host-only Android seams."""
from pathlib import Path
import re
import subprocess
import tempfile

java = Path("ports/android/app/src/main/java")
activity = (java / "com/bore2/game/MainActivity.java").read_text()
names = ("householdRole", "updateIndoorResidents", "checkConversationReady",
         "appointmentHere", "meetupAccess", "meetupAccessStatus", "talkFromContacts", "finishDialogue")
methods = []
for name in names:
    found = re.findall(r"(?ms)^    private [^\n]+ " + name + r"\([^\n]+\{.*?^    \}", activity)
    assert len(found) == (2 if name == "checkConversationReady" else 1), name
    methods.extend(found)
harness = """
package com.bore2.game;

import java.util.List;

final class Task2ActivityCalls {
    private static final int CAFE=21, PLACE=28443129, KEY=28443128;
    int seed=1234, lifeDay=2, minute=750, lifeX=LifeRules.x(PLACE), lifeY=LifeRules.y(PLACE), roomFloor;
    int routes, requestedService, opens, saves, social=70, fun=70, energy=100, meetupsDone;
    int[] skills=new int[7];
    boolean inInterior, decorating, atStation, routable=true;
    Object travelRoute;
    String notice="";
    MobileContacts contacts=new MobileContacts();
    InteriorPlan interiorPlan;
    BuildingPlan buildingPlan;
    ResidentSchedule.Entry current=new ResidentSchedule.Entry(KEY,PLACE,ResidentSchedule.LUNCH);
    MeetupPlan meetup=MeetupPlan.load("1,1234,28443128,28443129,2,750",1234,lifeDay,minute,k->40,k->CAFE);
    InteriorView interiorView=new InteriorView();

    final class InteriorView {
        int[] roles=new int[0], keys=new int[0];
        int priority=-1;
        boolean nearResident(int key){return false;}
        boolean canRefreshPeople(){return true;}
        void setPeople(int s,int[] k,int[] r){setPeople(s,k,r,new int[0],-1);}
        void setPeople(int s,int[] k,int[] r,int[] n,int p){keys=k;roles=r;priority=p;}
    }

    boolean atSelected(){return true;}
    boolean atService(int service){return inInterior&&atStation&&service==VenueRules.MEET;}
    int selectedLot(){return CAFE;}
    ResidentSchedule.Entry currentResident(MobileContacts.Resident r){return current;}
    boolean requestVenueService(int service){routes++;requestedService=service;return routable;}
    void openConversation(MobileContacts.Resident r,boolean phone,MeetupPlan plan){
        if(checkConversationReady(r,phone,plan))opens++;
    }
    LocalResidents localEntries(){
        return LocalResidents.select(List.of(current),PLACE,meetup,lifeDay,minute,buildingPlan,inInterior?roomFloor:-1);
    }
    int roommateIntention(ResidentSchedule.Entry person){return HomeRoutine.IDLE;}
    ContactReadiness conversationReadiness(MobileContacts.Resident r,boolean phone){
        var access=localEntries().access(r.key,!inInterior||atStation,false);
        return ContactReadiness.evaluate(phone,false,access,current,contacts.conversationBudget(r.key,lifeDay,minute,phone),energy);
    }
    String conversationStatus(ContactReadiness ready){return ready.block().name();}
    void notice(String s){notice=s;}
    int clamp100(int v){return Math.min(100,v);}
    void advanceTime(int t){minute+=t;}
    void updateDetails(){}
    void saveLife(){saves++;}
    ResidentDialogue residentDialogue(MobileContacts.Resident r,boolean phone){
        return new ResidentDialogue(r.trait,r.favorite,contacts.affinity(r.key),current.phase,"Perk Up",-1,phone);
    }
    static final class AlertDialog {
        static final class Builder {
            Builder(Task2ActivityCalls a){}
            Builder setTitle(String s){return this;}
            Builder setMessage(String s){return this;}
            Builder setPositiveButton(String s,Object click){return this;}
            void show(){}
        }
    }

    static void check(boolean ok,String message){if(!ok)throw new AssertionError(message);}
    public static void main(String[] args) {
        var a=new Task2ActivityCalls();
        var person=new MobileContacts.Resident(a.seed,KEY);
        var flow=a.residentDialogue(person,false);
        a.contacts.load(KEY+",40,1,1,0,5");
        var plan=a.appointmentHere(KEY);
        check(plan!=null,"loaded the ready cafe appointment");
        a.talkFromContacts(person,false,plan);
        check(a.routes==1&&a.requestedService==VenueRules.MEET&&a.opens==0,"Talk here dispatches only existing station navigation");
        a.routable=false;
        a.talkFromContacts(person,false,plan);
        check(a.routes==2&&a.opens==0,"missing station cannot fall through to dialogue");
        String before=a.contacts.save();
        a.finishDialogue(person,6,1,false,flow,plan);
        check(a.meetup==plan&&a.contacts.save().equals(before)&&a.minute==750&&a.energy==100&&a.saves==0,
            "direct exterior commit cannot spend conversation budget or player needs");

        a.inInterior=true;
        a.atStation=true;
        a.buildingPlan=BuildingPlan.create(BuildingPlanTest.raw(CAFE,7,8,false),12,2,true);
        a.interiorPlan=a.buildingPlan.floor(0);
        a.updateIndoorResidents();
        check(a.interiorView.priority==KEY&&a.interiorView.roles[0]==VenueRules.MEET,"Activity submits the free guest as the priority Meet role");
        a.current=new ResidentSchedule.Entry(KEY,PLACE,ResidentSchedule.WORK);
        a.updateIndoorResidents();
        check(a.interiorView.priority==-1&&a.interiorView.keys.length==0,"working contact is absent from the Meet floor");
        a.finishDialogue(person,6,1,false,flow,plan);
        check(a.meetup==plan&&a.contacts.save().equals(before)&&a.saves==0,"commit rejects a newly unavailable contact at the station");
        a.roomFloor=1;
        a.interiorPlan=a.buildingPlan.floor(1);
        a.updateIndoorResidents();
        check(a.interiorView.keys[0]==KEY&&a.interiorView.priority==-1&&a.interiorView.roles[0]==VenueRules.WORK,
            "Activity submits the stale appointment worker on the work floor with their normal role");
        a.roomFloor=0;
        a.interiorPlan=a.buildingPlan.floor(0);
        a.current=new ResidentSchedule.Entry(KEY,PLACE,ResidentSchedule.LUNCH);
        a.talkFromContacts(person,false,plan);
        check(a.opens==1&&a.routes==2,"a ready contact at the station opens one conversation");
        a.finishDialogue(person,6,1,false,flow,plan);
        check(a.meetup==null&&a.meetupsDone==1&&a.energy==98&&a.minute==780&&a.saves==1&&!a.contacts.save().equals(before),
            "station conversation completes and charges exactly once");
        a.finishDialogue(person,6,1,false,flow,plan);
        check(a.meetupsDone==1&&a.saves==1,"a stale appointment callback cannot charge a second time");

        var ordinary=new Task2ActivityCalls();
        ordinary.meetup=null;
        ordinary.contacts.load(before);
        ordinary.talkFromContacts(person,false,null);
        check(ordinary.opens==1&&ordinary.routes==0,"ordinary outdoor contact chat stays in place");
        System.out.println("Production Activity caller bodies: station routing, role submission, revalidation and single completion PASS");
    }
"""
with tempfile.TemporaryDirectory(prefix="bore-android40-activity-calls-") as temp:
    source = Path(temp) / "Task2ActivityCalls.java"
    source.write_text(harness + "\n".join(methods) + "\n}\n")
    subprocess.run(["java", "-XX:-UsePerfData", "-m", "jdk.compiler/com.sun.tools.javac.Main", "-source", "17",
                    "-target", "17", "-Xlint:all", "-sourcepath", str(java), "-d", temp, str(source),
                    "ports/android/test/BuildingPlanTest.java"], check=True)
    subprocess.run(["java", "-XX:-UsePerfData", "-cp", temp, "com.bore2.game.Task2ActivityCalls"], check=True)
