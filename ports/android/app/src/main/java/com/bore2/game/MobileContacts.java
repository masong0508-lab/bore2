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
    private int nextConversationMinute(Entry e,int day,int minute){
        if(e==null)return entries.size()<64?minute:-1;
        if(e.day>day)return -1;
        if(e.day<day)return minute;
        if(e.count>=3)return -1;
        int ready=Math.max(minute,e.minute+30);
        return ready<1440?ready:-1;
    }
    /** Earliest in-person conversation that day, without recording an interaction. */
    int nextConversationMinute(int key,int day,int minute){
        return validConversationTime(key,day,minute)?nextConversationMinute(entries.get(key),day,minute):-1;
    }
    // Positive = affinity gain. -1 cooldown, -2 unknown call, -3 book full/invalid.
    int talk(Resident r,int topic,int day,int minute,boolean phone){return converse(r,topic,day,minute,phone,-1);}
    int converse(Resident r,int topic,int day,int minute,boolean phone,int reaction){
        if(r==null||topic<0||topic>=TOPICS.length||!validConversationTime(r.key,day,minute))return -3;
        Entry e=entries.get(r.key);
        if(phone&&(e==null||e.affinity<3))return -2;
        if(nextConversationMinute(e,day,minute)!=minute)return e==null?-3:-1;
        if(e==null){e=new Entry();entries.put(r.key,e);}
        int gain=ResidentDialogue.adjustGain(phone?4:topic==0||topic==6?3:topic==r.favorite?8:2,reaction);
        if(e.day!=day)e.count=0;
        e.day=day;e.minute=minute;e.count++;e.lastTopic=topic;e.affinity=Math.min(100,e.affinity+gain);
        return gain;
    }
    record ActivityReward(int key,int gain){}
    private boolean activityEligible(int key,int day,int minute){
        if(!Household.validKey(key))return false;
        Entry e=entries.get(key);
        return (e==null||e.affinity<100)&&nextConversationMinute(e,day,minute)==minute;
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
            if(a==null||!MeetupPlan.available(a,a.home,place)||!activityEligible(a.home,day,minute))continue;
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
