package com.bore2.game;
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
        check(loaded.lastTopic(key)==0,"last conversation topic saved");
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
        check(outings.lastTopic(key)==0&&outings.awardActivity(java.util.List.of(free),java.util.List.of(free),place,0,700,6)==null,
            "topic preserved and daily cap shared");
        MobileContacts restored=new MobileContacts();restored.load(outings.save());
        check(restored.affinity(key)==12&&restored.lastTopic(key)==0&&
            restored.awardActivity(java.util.List.of(free),java.util.List.of(free),place,0,720,6)==null,
            "activity contact and cooldown restored without new save fields");
        check(restored.awardActivity(java.util.List.of(free),java.util.List.of(free),place,1,600,6).gain()==6,
            "new day refreshes shared contact budget");
        check(restored.awardActivity(java.util.List.of(free),java.util.List.of(free),place,1,700,99)==null,
            "invalid reward cannot alter affinity");
        System.out.println("Android stable contacts, relationship progression and shared activity rewards PASS");
    }
}
