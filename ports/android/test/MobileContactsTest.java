package com.bore2.game;

import com.bore2.game.MobileContacts.BudgetStatus;

public final class MobileContactsTest {
    static void check(boolean b,String m){if(!b)throw new AssertionError(m);}
    public static void main(String[] args){
        int key=LifeRules.pack(20,30);
        MobileContacts.Resident r=new MobileContacts.Resident(1234,key);
        MobileContacts.Resident same=new MobileContacts.Resident(1234,key);
        check(r.name.equals(same.name)&&r.trait==same.trait&&r.favorite==same.favorite,"stable resident");
        check(!MobileContacts.available(r,true,1,800)&&MobileContacts.available(r,true,1,1140),"weekday resident home schedule");
        MobileContacts b=new MobileContacts();
        check(b.talk(r,0,0,600,true)==-2,"cannot phone stranger");
        check(b.talk(r,0,0,600,false)==3,"first greeting");
        check(b.talk(r,r.favorite,0,610,false)==-1,"anti spam interval");
        check(b.talk(r,r.favorite,0,630,false)==8,"personality-specific topic");
        check(b.talk(r,0,0,660,true)==4,"phone known contact");
        check(b.talk(r,0,0,700,false)==-1,"daily cap");
        check(b.affinity(key)==15,"relationship progress");
        MobileContacts loaded=new MobileContacts();loaded.load(b.save()+";broken;999999999,20,0,0,30");
        check(loaded.affinity(key)==15&&loaded.keys().length==1,"persistence and malformed record guard");
        check(loaded.talk(r,0,1,600,true)==4&&loaded.affinity(key)==19,"next day reset");
        check(loaded.talk(r,0,0,600,false)==-1,"clock cannot go backward");
        check(MobileContacts.isSocialLot(16)&&MobileContacts.isSocialLot(1)&&!MobileContacts.isSocialLot(32),"real lot categories");
        check(loaded.lastTopic(key)==r.favorite,"greetings keep the last interest topic");
        MobileContacts legacy=new MobileContacts();legacy.load(key+",20,0,1,600");
        check(legacy.affinity(key)==20&&legacy.lastTopic(key)==-1,"legacy contacts preserved");
        check(legacy.converse(r,r.favorite,1,600,false,0)==10,"supportive response affects actual affinity");
        check(legacy.converse(r,6,1,610,false,1)==-1,"reaction cannot bypass cooldown");
        check(legacy.lastTopic(key)==r.favorite,"failed conversation does not replace memory");
        MobileContacts resumed=new MobileContacts();resumed.load(legacy.save());
        check(resumed.affinity(key)==30&&resumed.lastTopic(key)==r.favorite,"persist remembered topic");
        MobileContacts outings=new MobileContacts();
        int place=LifeRules.pack(21,30),other=LifeRules.pack(22,30),away=LifeRules.pack(21,31);
        ResidentSchedule.Entry free=new ResidentSchedule.Entry(key,place,ResidentSchedule.LEISURE);
        ResidentSchedule.Entry lunch=new ResidentSchedule.Entry(other,place,ResidentSchedule.LUNCH);
        ResidentSchedule.Entry worker=new ResidentSchedule.Entry(key,place,ResidentSchedule.WORK);
        ResidentSchedule.Entry departed=new ResidentSchedule.Entry(other,away,ResidentSchedule.LEISURE);
        check(outings.awardActivity(java.util.List.of(free,lunch),java.util.List.of(worker,departed),place,0,600,6)==null,
            "no contact if working or departed");
        MobileContacts.ActivityReward reward=outings.awardActivity(java.util.List.of(lunch,free),java.util.List.of(free,lunch),place,0,600,6);
        check(reward!=null&&reward.key()==key&&reward.gain()==6&&outings.affinity(key)==6&&outings.affinity(other)==0,
            "one deterministic real contact, not all participants");
        check(outings.lastTopic(key)==-1,"activity does not invent a conversation");
        check(outings.talk(r,0,0,610,false)==-1,"activity shares ordinary cooldown");
        check(outings.talk(r,0,0,630,false)==3,"ordinary conversation after cooldown");
        check(outings.awardActivity(java.util.List.of(free),java.util.List.of(free),place,0,660,3).gain()==3,
            "ordinary social activity gains");
        check(outings.lastTopic(key)==-1&&outings.awardActivity(java.util.List.of(free),java.util.List.of(free),place,0,700,6)==null,
            "no invented interest and daily cap shared");
        MobileContacts restored=new MobileContacts();restored.load(outings.save());
        check(restored.affinity(key)==12&&restored.lastTopic(key)==-1&&
            restored.awardActivity(java.util.List.of(free),java.util.List.of(free),place,0,720,6)==null,
            "activity contact and cooldown restored without new save fields");
        check(restored.awardActivity(java.util.List.of(free),java.util.List.of(free),place,1,600,6).gain()==6,
            "new day refreshes shared contact budget");
        check(restored.awardActivity(java.util.List.of(free),java.util.List.of(free),place,1,700,99)==null,
            "invalid reward cannot alter affinity");
        rememberedInterests(r);
        cookingRewards();
        projectRewards();
        budgetReasons(r);
        System.out.println("Android contact budgets, remembered interests and shared activity rewards PASS");
    }

    private static void rememberedInterests(MobileContacts.Resident reader){
        MobileContacts contacts=new MobileContacts();
        check(reader.favorite==5,"fixture favorite is Books");
        check(contacts.converse(reader,5,0,600,false,0)==10,"Books conversation earns the original gain");
        check(contacts.sharedMeal(reader,0,630)==2,"meal with non-Cooking favorite keeps the original gain");
        MobileContacts restored=new MobileContacts();
        restored.load(contacts.save());
        check(restored.affinity(reader.key)==12&&restored.lastTopic(reader.key)==5,"Books survives shared cooking and cold load");
        check(restored.talk(reader,0,0,660,false)==3&&restored.lastTopic(reader.key)==5,"greeting retains Books");
        String previous=restored.save();
        check(restored.converse(reader,6,0,700,false,1)==-1&&restored.save().equals(previous),"daily cap leaves save untouched");
        check(restored.converse(reader,6,1,600,false,1)==3&&restored.lastTopic(reader.key)==5,"day check-in retains Books");
        check(restored.converse(reader,4,1,630,true,0)==6&&restored.lastTopic(reader.key)==4,"a later phone interest replaces Books");
        MobileContacts legacy=new MobileContacts();
        for(int topic:new int[]{0,6}){
            legacy.load(reader.key+",30,1,1,600,"+topic);
            check(legacy.lastTopic(reader.key)==topic,"legacy greeting and check-in fields still load");
            check(legacy.sharedMeal(reader,1,630)==2&&legacy.lastTopic(reader.key)==topic,"meal preserves legacy optional topic");
        }
    }

    private static void cookingRewards(){
        MobileContacts.Resident cook=new MobileContacts.Resident(1234,LifeRules.pack(27,30));
        check(cook.favorite==3,"fixture favorite is Cooking");
        MobileContacts contacts=new MobileContacts();
        check(contacts.sharedMeal(cook,0,600)==8&&contacts.affinity(cook.key)==8,"favorite meal gains the original affinity");
        check(contacts.lastTopic(cook.key)==-1,"first shared meal does not invent an interest conversation");
        String before=contacts.save();
        check(contacts.sharedMeal(cook,0,629)==-1&&contacts.save().equals(before),"meal follows ordinary cooldown without mutating contacts");
        check(contacts.talk(cook,3,0,630,false)==8&&contacts.lastTopic(cook.key)==3,"ordinary Cooking interest still gets remembered");
        check(contacts.sharedMeal(cook,0,660)==8&&contacts.lastTopic(cook.key)==3,"second favorite meal keeps original gain and interest");
        before=contacts.save();
        check(contacts.sharedMeal(cook,0,700)==-1&&contacts.save().equals(before),"meal follows ordinary daily cap");
        contacts.load(cook.key+",99,0,1,600,5");
        check(contacts.sharedMeal(cook,0,630)==8&&contacts.affinity(cook.key)==100&&contacts.lastTopic(cook.key)==5,
            "favorite meal keeps the full returned gain at the affinity ceiling");
        check(contacts.sharedMeal(cook,0,660)==8&&contacts.affinity(cook.key)==100,
            "max affinity still gives the same player gain and spends the contact budget");
        budget(contacts,cook.key,0,700,false,BudgetStatus.DAILY_LIMIT,-1);
    }

    private static void projectRewards(){
        for(int topic:new int[]{1,4}){
            MobileContacts.Resident partner=null;
            for(int x=1;x<1024;x++){
                MobileContacts.Resident candidate=new MobileContacts.Resident(1234,LifeRules.pack(x,30));
                if(candidate.favorite==topic){partner=candidate;break;}
            }
            check(partner!=null,"matching hobby fixture");
            MobileContacts book=new MobileContacts();
            book.load(partner.key+",30,0,1,570,5");
            check(MobileContacts.projectGain(partner,topic)==8,"favorite hobby preview");
            check(book.sharedProject(partner,topic,0,600)==8&&book.affinity(partner.key)==38,"shared favorite hobby");
            check(book.lastTopic(partner.key)==5,"hobby preserves conversation memory");
            String saved=book.save();
            check(book.sharedProject(partner,topic,0,629)==-1&&book.save().equals(saved),"cooldown prevents repeated reward");
            check(book.sharedProject(partner,3,0,630)==-3&&book.save().equals(saved),"invalid hobby topic");
            check(book.sharedMeal(partner,0,630)>0,"meal and hobby share budget");
            check(book.sharedProject(partner,topic,0,660)==-1,"daily cap");
            MobileContacts loaded=new MobileContacts();loaded.load(book.save());
            check(loaded.sharedProject(partner,topic,0,700)==-1&&loaded.lastTopic(partner.key)==5,"budget and memory persist");
            check(loaded.sharedProject(partner,topic,1,600)==8,"next day permits another hobby");
        }
    }

    private static void budget(MobileContacts contacts,int key,int day,int minute,boolean phone,BudgetStatus status,int expected){
        String before=contacts.save();
        MobileContacts.ConversationBudget budget=contacts.conversationBudget(key,day,minute,phone);
        check(budget.status()==status&&budget.minute()==expected&&budget.ready()==(status==BudgetStatus.READY),
            "budget reason and minute: expected "+status+"/"+expected+", got "+budget);
        if(!phone)check(contacts.nextConversationMinute(key,day,minute)==expected,"meetup adapter returns the same budget time");
        check(contacts.save().equals(before),"status reads never mutate contacts");
    }

    private static void budgetReasons(MobileContacts.Resident resident){
        int key=resident.key;
        MobileContacts contacts=new MobileContacts();
        budget(contacts,key,0,600,false,BudgetStatus.READY,600);
        budget(contacts,key,0,600,true,BudgetStatus.UNKNOWN_PHONE_CONTACT,-1);
        budget(contacts,-1,0,600,true,BudgetStatus.INVALID_INPUT,-1);
        budget(contacts,key,-1,600,false,BudgetStatus.INVALID_INPUT,-1);
        budget(contacts,key,0,1440,false,BudgetStatus.INVALID_INPUT,-1);
        check(contacts.converse(resident,7,0,600,false,0)==-3&&contacts.keys().length==0,"invalid topic does not add contact");
        check(contacts.talk(resident,5,0,600,true)==-2&&contacts.keys().length==0,"unknown phone refusal does not add contact");

        contacts.load(key+",2,0,1,600,5");
        budget(contacts,key,0,650,true,BudgetStatus.UNKNOWN_PHONE_CONTACT,-1);
        String before=contacts.save();
        check(contacts.talk(resident,5,0,650,true)==-2&&contacts.save().equals(before),"affinity two cannot call or affect save");
        contacts.load(key+",3,0,1,600,5");
        budget(contacts,key,0,599,false,BudgetStatus.COOLDOWN,630);
        budget(contacts,key,0,629,true,BudgetStatus.COOLDOWN,630);
        budget(contacts,key,0,629,false,BudgetStatus.COOLDOWN,630);
        budget(contacts,key,0,630,true,BudgetStatus.READY,630);
        budget(contacts,key,0,630,false,BudgetStatus.READY,630);
        contacts.load(key+",30,2,3,600,5");
        budget(contacts,key,2,601,false,BudgetStatus.DAILY_LIMIT,-1);
        budget(contacts,key,1,601,false,BudgetStatus.INVALID_CLOCK,-1);
        before=contacts.save();
        check(contacts.sharedMeal(resident,1,601)==-1&&contacts.save().equals(before),"a record from a future day blocks meal affinity");
        budget(contacts,key,3,0,true,BudgetStatus.READY,0);
        contacts.load(key+",30,2,1,1430,5");
        budget(contacts,key,2,1435,false,BudgetStatus.COOLDOWN,-1);
        budget(contacts,key,3,0,false,BudgetStatus.READY,0);
        contacts.load(key+",30,2,1,1410,5");
        budget(contacts,key,2,1439,true,BudgetStatus.COOLDOWN,-1);
        contacts.load(key+",30,2,1,1409,5");
        budget(contacts,key,2,1438,true,BudgetStatus.COOLDOWN,1439);
        budget(contacts,key,2,1439,true,BudgetStatus.READY,1439);

        StringBuilder full=new StringBuilder();
        for(int x=1;x<=64;x++){
            if(x>1)full.append(';');
            full.append(LifeRules.pack(x,31)).append(",3,0,1,600,5");
        }
        contacts.load(full.toString());
        check(contacts.keys().length==64,"fixture fills contact book");
        budget(contacts,key,0,630,false,BudgetStatus.BOOK_FULL,-1);
        budget(contacts,key,0,630,true,BudgetStatus.UNKNOWN_PHONE_CONTACT,-1);
        budget(contacts,LifeRules.pack(1,31),0,630,true,BudgetStatus.READY,630);
        check(contacts.converse(resident,5,0,630,false,0)==-3&&contacts.save().equals(full.toString()),"full book refuses local conversation without writing");
        check(contacts.sharedMeal(resident,0,630)==-3&&contacts.save().equals(full.toString()),"full book refuses new contact without writing");
    }
}
