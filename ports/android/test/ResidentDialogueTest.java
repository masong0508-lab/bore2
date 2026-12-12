package com.bore2.game;

import com.bore2.game.ContactReadiness.Block;
import com.bore2.game.ContactReadiness.LocalAccess;

public final class ResidentDialogueTest {
    static void check(boolean ok,String why){if(!ok)throw new AssertionError(why);}
    public static void main(String[] args){
        ResidentDialogue atWork=new ResidentDialogue(3,2,35,1,"the office",2,false);
        check(atWork.greeting().contains("I remember talking about exercise with you.")&&atWork.greeting().contains("work"),
            "recall an interest without implying it was the latest interaction");
        check(atWork.reply(6).contains("the office"),"day question uses actual workplace");
        check(atWork.reply(2).contains("walking"),"active resident answers relevant favorite topic");
        check(atWork.followUps(2)[0].contains("walk"),"exercise follow-up is contextual");
        check(!atWork.close(2,0).equals(atWork.close(2,1)),"responses differ by selected reaction");
        ResidentDialogue atLunch=new ResidentDialogue(7,3,0,2,"the diner",-1,true);
        check(atLunch.greeting().contains("phone")&&atLunch.reply(6).contains("lunch"),"phone and lunch context");
        check(atLunch.reply(3).contains("cooking")&&atLunch.followUps(3)[1].contains("recipe"),"food conversation stays on topic");
        for(int affinity:new int[]{49,50,60}){
            String greeting=new ResidentDialogue(0,1,affinity,ResidentSchedule.HOME,"home",2,true).greeting();
            String opening=affinity<50?"Thanks for calling.":"It's good to catch up on the phone.";
            check(greeting.startsWith(opening)&&greeting.contains("I remember talking about exercise with you."),
                    "phone greeting and remembered topic at affinity "+affinity);
        }
        ResidentDialogue unknown=new ResidentDialogue(0,1,0,-1,null,-1,true);
        check(!unknown.reply(6).contains("work")&&!unknown.reply(6).contains("null"),"unknown schedule not invented");
        String plan="I'm going to get something to eat.";
        ResidentDialogue roommate=new ResidentDialogue(7,3,30,ResidentSchedule.HOME,"our home",3,false,plan);
        check(roommate.greeting().contains(plan)&&roommate.reply(6).contains(plan),"roommate explains the actual need-driven intention");
        check(roommate.close(6,1).equals(plan),"follow-up agrees with real household plan");
        ResidentDialogue working=new ResidentDialogue(7,3,30,ResidentSchedule.WORK,"the shop",3,false,plan);
        check(!working.reply(6).contains(plan)&&!working.close(6,1).contains(plan),"stale home intention cannot override workplace context");
        ResidentDialogue blank=new ResidentDialogue(0,1,0,ResidentSchedule.HOME,"home",-1,false,"  ");
        check(!blank.greeting().contains("null")&&blank.reply(6).equals("I'm at home."),"empty plans preserve legacy dialogue");
        for(int pastTopic:new int[]{-1,0,6}){
            ResidentDialogue legacy=new ResidentDialogue(3,2,35,ResidentSchedule.HOME,"home",pastTopic,false);
            check(!legacy.greeting().contains("I remember talking about"),"legacy topic does not invent an interest");
        }
        for(int t=0;t<16;t++)for(int topic=0;topic<7;topic++){
            ResidentDialogue d=new ResidentDialogue(t,1,20,3,"the park",-1,false);
            check(!d.reply(topic).isEmpty()&&d.followUps(topic).length==3,"complete topic coverage");
            for(int k=0;k<3;k++)check(!d.close(topic,k).isEmpty(),"every reaction closes coherently");
        }
        check(ResidentDialogue.adjustGain(8,0)==10&&ResidentDialogue.adjustGain(8,1)==8&&ResidentDialogue.adjustGain(8,2)==6,"reaction affects relationship gain");
        check(ResidentDialogue.adjustGain(2,2)==1&&ResidentDialogue.adjustGain(-1,0)==-1,"respectful disagreement and cooldown bounds");
        for(int trait=0;trait<16;trait++){
            String stranger=new ResidentDialogue(trait,1,0,ResidentSchedule.HOME,"home",-1,false).greeting();
            String known=new ResidentDialogue(trait,1,15,ResidentSchedule.HOME,"home",-1,false).greeting();
            String friend=new ResidentDialogue(trait,1,70,ResidentSchedule.HOME,"home",-1,false).greeting();
            check(!stranger.equals(known)&&!known.equals(friend)&&!stranger.equals(friend),"relationship tiers differ for every temperament");
            check(known.contains("again")&&known.contains("I'm at home."),"acquaintance remembers identity and current schedule");
            check(!known.contains("I remember talking about"),"no invented topic history");
        }
        futurePlans();
        readiness();
        System.out.println("ResidentDialogue: readiness, remembered topics, grounded schedules, 112 topic/trait combinations, 336 follow-ups PASS");
    }

    private static void futurePlans(){
        String home="I'm going to get something to eat.";
        String next="Today at 13:12, I'll be at work at Dipper Diner.";
        ResidentDialogue roommate=new ResidentDialogue(7,3,30,ResidentSchedule.HOME,null,3,false,home,next);
        check(roommate.close(6,1).equals(home),"current household intention takes priority over the next routine");
        ResidentDialogue commuter=new ResidentDialogue(7,3,30,ResidentSchedule.COMMUTE,null,3,true,home,next);
        check(commuter.close(6,1).equals(next),"a real arrival takes priority over a stale household intention");
        check(commuter.close(6,0).equals("Thanks. I appreciate you asking."),"the plan applies only to the day-plan follow-up");
        ResidentDialogue withoutIntention=new ResidentDialogue(7,3,30,ResidentSchedule.HOME,null,3,false,"  ",next);
        check(withoutIntention.close(6,1).equals(next),"at-home contact can describe a next routine without a household intention");
        check(new ResidentDialogue(7,3,30,ResidentSchedule.COMMUTE,null,3,true).close(6,1).equals(
            "I'll be able to talk more when I arrive."),"legacy constructor keeps its commute fallback");
        check(new ResidentDialogue(7,3,30,-1,null,3,true,null,"  ").close(6,1).equals(
            "I haven't made a definite plan yet."),"unavailable next plan keeps the honest fallback");
    }

    private static void readiness(){
        int key=LifeRules.pack(20,30),place=LifeRules.pack(21,30);
        MobileContacts contacts=new MobileContacts();
        contacts.load(key+",3,0,1,600,5");
        String before=contacts.save();
        MobileContacts.ConversationBudget ready=contacts.conversationBudget(key,0,630,true);
        ResidentSchedule.Entry working=new ResidentSchedule.Entry(key,place,ResidentSchedule.WORK);
        check(ContactReadiness.evaluate(false,false,LocalAccess.PRESENT,working,ready,2).ready(),"local workers stay eligible");
        check(ContactReadiness.evaluate(false,true,LocalAccess.PRESENT,null,ready,2).ready(),"local contact is eligible at home");
        check(ContactReadiness.evaluate(false,false,LocalAccess.ABSENT,null,ready,2).block()==Block.ABSENT,"away local contact is absent");
        check(ContactReadiness.evaluate(false,false,LocalAccess.APPROACH_RESIDENT,working,ready,2).block()==Block.APPROACH_RESIDENT,
            "local contact requires actual interior access");
        check(ContactReadiness.evaluate(false,false,LocalAccess.PRESENT,working,ready,1).block()==Block.LOW_ENERGY,
            "local energy threshold is two");
        check(ContactReadiness.evaluate(true,false,LocalAccess.PRESENT,null,ready,2).block()==Block.PHONE_FROM_HOME,
            "phone calls require home even for reachable locals");
        check(ContactReadiness.evaluate(true,true,LocalAccess.ABSENT,null,ready,2).ready(),"phone preserves unknown schedule eligibility");
        check(ContactReadiness.evaluate(true,true,LocalAccess.ABSENT,null,ready,1).block()==Block.LOW_ENERGY,
            "phone energy threshold is two");

        int[] phases={ResidentSchedule.HOME,ResidentSchedule.WORK,ResidentSchedule.LUNCH,ResidentSchedule.LEISURE,
            ResidentSchedule.SLEEP,ResidentSchedule.COMMUTE};
        Block[] outcomes={Block.READY,Block.WORKING,Block.READY,Block.READY,Block.SLEEPING,Block.COMMUTING};
        for(int i=0;i<phases.length;i++){
            ResidentSchedule.Entry schedule=new ResidentSchedule.Entry(key,place,phases[i]);
            ContactReadiness status=ContactReadiness.evaluate(true,true,LocalAccess.ABSENT,schedule,ready,2);
            check(status.block()==outcomes[i],"phone readiness uses actual phase "+phases[i]);
        }
        MobileContacts.ConversationBudget cooldown=contacts.conversationBudget(key,0,629,true);
        ContactReadiness waiting=ContactReadiness.evaluate(true,true,LocalAccess.ABSENT,null,cooldown,2);
        check(waiting.block()==Block.CONTACT_BUDGET&&waiting.budget().minute()==630,"readiness keeps only the budget time");
        ContactReadiness occupied=ContactReadiness.evaluate(true,true,LocalAccess.ABSENT,working,cooldown,2);
        check(occupied.block()==Block.WORKING&&!occupied.ready(),"a budget minute does not imply a phone availability window");
        MobileContacts.ConversationBudget unfamiliar=contacts.conversationBudget(place,0,630,true);
        ContactReadiness unknown=ContactReadiness.evaluate(true,true,LocalAccess.ABSENT,null,unfamiliar,2);
        check(unknown.block()==Block.CONTACT_BUDGET&&unknown.budget().status()==MobileContacts.BudgetStatus.UNKNOWN_PHONE_CONTACT,
            "readiness reports unknown phone contact instead of offering a topic");
        check(contacts.save().equals(before),"readiness checks do not write contacts");
    }
}
