package com.bore2.game;

import java.util.LinkedHashMap;
import java.util.Map;

/** Mobile-only resident identities anchored to generated residential blocks. */
final class MobileContacts {
    static final String[] TRAITS={"Cheerful","Grumpy","Lazy","Active","Creative","Geek","Romantic","Foodie","Loner","Outgoing","Neat","Messy","Goofball","Bookworm","Music lover","Family-oriented"};
    static final String[] TOPICS=ResidentDialogue.TOPICS.clone();
    private static final String[] FIRST={"Ada","Alf","Arlo","Bea","Ben","Cleo","Dale","Ella","Finn","Hazel","Ivy","Jax","Juno","Kai","Leo","Luna","Mae","Milo","Nell","Nova","Otis","Pearl","Quinn","Rosa","Ruby","Sid","Sky","Sunny","Tess","Toby","Wes","Zora"};
    private static final String[] LAST={"Ash","Baker","Brook","Cedar","Clarke","Dale","Ellis","Frost","Grove","Hall","Hayes","Hill","Lane","Marsh","Moss","Reed","Rowan","Sage","Shaw","Stone","Vale","West","Woods","Young"};
    private static final int[] FAVORITES={1,5,4,2,1,4,1,3,5,3,3,4,4,5,1,3};
    static int favoriteForTrait(int trait){return FAVORITES[trait&15];}
    private static int mix(int v){v^=v>>>16;v*=0x7feb352d;v^=v>>>15;v*=0x846ca68b;return v^(v>>>16);}
    static final class Resident {
        final int key,trait,favorite;final String name;
        Resident(int seed,int key){this.key=key;int h=mix(seed^key);trait=h&15;favorite=FAVORITES[trait];name=FIRST[(h>>>4)&31]+" "+LAST[(h>>>9)%LAST.length];}
    }
    static boolean isSocialLot(int lot){return LifeRules.isHome(lot)||LifeRules.isVenue(lot)||lot==7||lot==17||lot==18||lot==22||lot==25;}
    static boolean available(Resident r,boolean atResidence,int weekday,int minute){
        if(minute<420||minute>=1320)return false;
        boolean free=weekday>=5||minute<480||minute>=1020;
        if(atResidence)return free;
        return minute>=540&&free;
    }
    private static final class Entry {int affinity,day=-1,count,minute,lastTopic=-1;}
    private final LinkedHashMap<Integer,Entry> entries=new LinkedHashMap<>();
    int affinity(int key){Entry e=entries.get(key);return e==null?0:e.affinity;}
    int lastTopic(int key){Entry e=entries.get(key);return e==null?-1:e.lastTopic;}
    int[] keys(){int[] a=new int[entries.size()];int i=0;for(int key:entries.keySet())a[i++]=key;return a;}
    private static boolean validConversationTime(int key,int day,int minute){
        return Household.validKey(key)&&day>=0&&minute>=0&&minute<1440;
    }

    enum BudgetStatus { READY, COOLDOWN, DAILY_LIMIT, INVALID_CLOCK, UNKNOWN_PHONE_CONTACT, BOOK_FULL, INVALID_INPUT }

    /** The first legal budget minute today, or -1 when the budget will not open today. */
    record ConversationBudget(BudgetStatus status,int minute) {
        boolean ready(){return status==BudgetStatus.READY;}
        int refusal(){
            return switch(status){
                case COOLDOWN, DAILY_LIMIT, INVALID_CLOCK -> -1;
                case UNKNOWN_PHONE_CONTACT -> -2;
                case BOOK_FULL, INVALID_INPUT -> -3;
                case READY -> throw new IllegalStateException("Conversation is ready");
            };
        }
    }

    ConversationBudget conversationBudget(int key,int day,int minute,boolean phone){
        if(!validConversationTime(key,day,minute))return new ConversationBudget(BudgetStatus.INVALID_INPUT,-1);
        Entry e=entries.get(key);
        if(phone&&(e==null||e.affinity<3))return new ConversationBudget(BudgetStatus.UNKNOWN_PHONE_CONTACT,-1);
        if(e==null&&entries.size()>=64)return new ConversationBudget(BudgetStatus.BOOK_FULL,-1);
        if(e==null||e.day<day)return new ConversationBudget(BudgetStatus.READY,minute);
        if(e.day>day)return new ConversationBudget(BudgetStatus.INVALID_CLOCK,-1);
        if(e.count>=3)return new ConversationBudget(BudgetStatus.DAILY_LIMIT,-1);
        int ready=e.minute+30;
        if(minute<ready)return new ConversationBudget(BudgetStatus.COOLDOWN,ready<1440?ready:-1);
        return new ConversationBudget(BudgetStatus.READY,minute);
    }

    /** Earliest in-person conversation that day, without recording an interaction. */
    int nextConversationMinute(int key,int day,int minute){
        return conversationBudget(key,day,minute,false).minute();
    }

    // Positive = affinity gain. -1 budget unavailable, -2 unknown call, -3 book full/invalid.
    int talk(Resident r,int topic,int day,int minute,boolean phone){return converse(r,topic,day,minute,phone,-1);}
    int converse(Resident r,int topic,int day,int minute,boolean phone,int reaction){
        return converse(r,topic,day,minute,phone,reaction,0,null);
    }
    int converse(Resident r,int topic,int day,int minute,boolean phone,int reaction,
                 int seed,LocalResidents.PeerHistory history){
        if(r==null||topic<0||topic>=TOPICS.length)return -3;
        int gain=ResidentDialogue.adjustGain(baseConversationGain(r,topic,phone),reaction);
        if(!phone&&topic==0&&history!=null&&history.mutualContact(seed,r.key,this)>=0)gain+=2;
        return recordInteraction(r.key,day,minute,phone,gain,topic);
    }

    /** Share the conversation budget and Cooking gain while preserving the remembered topic. */
    int sharedMeal(Resident r,int day,int minute){
        if(r==null)return -3;
        return recordInteraction(r.key,day,minute,false,baseConversationGain(r,3,false),-1);
    }

    /** A hobby shares the ordinary social cooldown and remembers no fictitious conversation. */
    static int projectGain(Resident resident,int topic){
        return resident==null||(topic!=1&&topic!=4)?0:baseConversationGain(resident,topic,false);
    }
    int sharedProject(Resident resident,int topic,int day,int minute){
        int gain=projectGain(resident,topic);
        return gain==0?-3:recordInteraction(resident.key,day,minute,false,gain,-1);
    }

    private static int baseConversationGain(Resident r,int topic,boolean phone){
        if(phone)return 4;
        if(topic==0||topic==6)return 3;
        return topic==r.favorite?8:2;
    }

    private int recordInteraction(int key,int day,int minute,boolean phone,int gain,int topic){
        ConversationBudget budget=conversationBudget(key,day,minute,phone);
        if(!budget.ready())return budget.refusal();
        Entry e=entries.computeIfAbsent(key,k->new Entry());
        if(e.day!=day)e.count=0;
        e.day=day;
        e.minute=minute;
        e.count++;
        if(topic>=1&&topic<=5)e.lastTopic=topic;
        e.affinity=Math.min(100,e.affinity+gain);
        return gain;
    }
    record ActivityReward(int key,int gain){}
    /** Read-only offer, using the same completion-time budget as the award. */
    int activityGain(int key,int day,int minute,int gain){
        if((gain!=3&&gain!=6)||!conversationBudget(key,day,minute,false).ready())return 0;
        return Math.min(100-affinity(key),gain);
    }
    /** Award once to a real local resident who was free at both endpoints.
     * The ordinary contact budget is shared; do not invent a conversation topic. */
    ActivityReward awardActivity(java.util.List<ResidentSchedule.Entry> before,
                                 java.util.List<ResidentSchedule.Entry> after,
                                 int place,int day,int minute,int gain){
        if(before==null||after==null||!Household.validKey(place)||day<0||
                minute<0||minute>=1440||(gain!=3&&gain!=6))return null;
        int best=-1;
        for(ResidentSchedule.Entry a:before){
            if(a==null||!MeetupPlan.available(a,a.home,place)||activityGain(a.home,day,minute,gain)==0)continue;
            if(best>=0&&a.home>=best)continue;
            for(ResidentSchedule.Entry b:after)if(MeetupPlan.available(b,a.home,place)){best=a.home;break;}
        }
        if(best<0)return null;
        Entry e=entries.get(best);
        if(e==null){e=new Entry();entries.put(best,e);}
        int awarded=Math.min(100-e.affinity,gain);
        if(e.day!=day)e.count=0;
        e.day=day;e.minute=minute;e.count++;e.affinity+=awarded;
        return new ActivityReward(best,awarded);
    }
    String save(){StringBuilder s=new StringBuilder();for(Map.Entry<Integer,Entry> item:entries.entrySet()){
        Entry e=item.getValue();if(s.length()>0)s.append(';');s.append(item.getKey()).append(',').append(e.affinity).append(',').append(e.day).append(',').append(e.count).append(',').append(e.minute).append(',').append(e.lastTopic);
    }return s.toString();}
    void load(String data){entries.clear();if(data==null||data.length()>8192)return;
        for(String line:data.split(";")){if(entries.size()>=64)break;String[] v=line.split(",",-1);if(v.length!=5&&v.length!=6)continue;
            try{int key=Integer.parseInt(v[0]),aff=Integer.parseInt(v[1]),day=Integer.parseInt(v[2]),count=Integer.parseInt(v[3]),min=Integer.parseInt(v[4]);
                if(!LifeRules.inside(LifeRules.x(key),LifeRules.y(key))||aff<1||aff>100||day<0||count<1||count>3||min<0||min>=1440)continue;
                Entry e=new Entry();e.affinity=aff;e.day=day;e.count=count;e.minute=min;
                if(v.length==6){int topic=Integer.parseInt(v[5]);if(topic>=0&&topic<TOPICS.length)e.lastTopic=topic;}
                entries.put(key,e);
            }catch(NumberFormatException ignored){}
        }
    }
}
