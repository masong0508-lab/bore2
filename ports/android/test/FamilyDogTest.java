package com.bore2.game;

import com.bore2.game.FamilyDog.Action;
import java.util.HashSet;
import java.util.Set;

public final class FamilyDogTest {
    private static int checks;
    private static void check(boolean ok,String why){if(!ok)throw new AssertionError(why);checks++;}
    public static void main(String[] args){
        FamilyDog buddy=FamilyDog.adoptable(0);
        Set<String> names=new HashSet<>();
        for(int i=0;i<FamilyDog.BREEDS.length;i++){
            FamilyDog shown=FamilyDog.adoptable(i);
            check(shown.breed==i&&names.add(shown.name),"distinct catalog dogs");
            check(FamilyDog.apply(null,null,Action.ADOPT,shown,149)==null,"cannot overspend");
            FamilyDog dog=FamilyDog.apply(null,null,Action.ADOPT,shown,150);
            check(dog==shown&&FamilyDog.cost(Action.ADOPT)==150,"adopt exactly the previewed dog");
            check(FamilyDog.apply(dog,null,Action.ADOPT,shown,300)==null,"stale double purchase");
            check(FamilyDog.apply(dog,dog,Action.CREATE,buddy,300)==null,"cannot overwrite existing dog");
            FamilyDog all=dog.elapsed(1438,70),split=dog.elapsed(1438,2).elapsed(0,68);
            check(all.save(1).equals(split.save(1)),"midnight needs split");
            check(all.food==(dog.trait==2?94:92)&&all.happiness==(dog.trait==3?78:76),"trait-specific needs");
        }
        check(names.size()==6,"catalog size");
        FamilyDog own=buddy.customize("  Río,  🐾  ",4,2,3,0);
        check(own.name.equals("Río, 🐾"),"safe Unicode name");
        check(buddy.customize("\u00a0Bore\u00a0",0,1,1,1).name.equals("Bore"),"valid name matches default avatar");
        check(buddy.customize("\u200b",0,1,1,1)==null,"invisible draft name");
        check(FamilyDog.apply(null,null,Action.CREATE,own,0)==own&&FamilyDog.cost(Action.CREATE)==0,"free creator");
        check(buddy.customize(" ",0,1,1,1)==null&&buddy.customize("A",6,0,0,0)==null,"invalid draft");
        check(FamilyDog.apply(own,own,Action.FEED,null,999)==null,"no charge when full");
        FamilyDog played=FamilyDog.apply(own,own,Action.PLAY,null,0);
        check(played.food==94&&played.happiness==100&&FamilyDog.PLAY_MINUTES==15,"play and bounded needs");
        check(played.funGain()==16&&FamilyDog.adoptable(1).socialGain()==12,"play benefits");
        check(FamilyDog.apply(played,played,Action.FEED,null,2)==null,"cannot feed for free");
        check(FamilyDog.apply(played,own,Action.FEED,null,3)==null,"stale care action");
        check(FamilyDog.apply(played,played,Action.FEED,null,3).food==100&&FamilyDog.cost(Action.FEED)==3,"meal");
        FamilyDog hungry=played.elapsed(0,1440*5);
        check(hungry.food==0&&hungry.happiness==0&&FamilyDog.apply(hungry,hungry,Action.PLAY,null,9)==null,"feed before play");
        FamilyDog edited=FamilyDog.apply(hungry,hungry,Action.EDIT,buddy,0);
        check(edited.name.equals(buddy.name)&&edited.food==0&&edited.happiness==0,"editing cannot reset needs");
        for(int seed:new int[]{Integer.MIN_VALUE,0,1234,Integer.MAX_VALUE}){
            String data=played.save(seed);
            check(FamilyDog.load(data,seed).save(seed).equals(data),"save round trip");
            check(FamilyDog.load(data,seed+1)==null,"world identity");
        }
        for(String input:new String[]{null,"","1,8","1,8,0,0,0,4,100,100,Max","1,8,0,0,0,0,-1,50,A",
                "1,8,0,0,0,0,0,101,A","1,8,0,0,0,0,20,50,","1,8,0,0,0,0,20,50, A",
                "1,8,0,0,0,0,20,50,\u0001","1,8,0,0,0,0,20,50,"+"x".repeat(100)})
            check(FamilyDog.load(input,8)==null,"malformed dog record");
        for(int hits=0;hits<=3;hits++){
            FamilyDog ready=FamilyDog.load("1,8,0,0,0,0,18,50,Waffles",8);
            check(ready!=null&&ready.canFetch(6,3),"fetch eligibility boundary");
            FamilyDog after=FamilyDog.fetch(ready,ready,hits,6,3);
            check(after!=null&&after.food==6&&after.happiness==62+6*hits,"fetch costs and reward");
            check(FamilyDog.load(after.save(8),8).save(8).equals(after.save(8)),"fetch saves existing needs");
            check(FamilyDog.fetch(after,ready,hits,100,100)==null,"stale round cannot claim again");
            check(FamilyDog.fetch(ready,ready,hits,5,3)==null&&FamilyDog.fetch(ready,ready,hits,6,2)==null,"player needs guard");
            check(FamilyDog.fetch(ready,ready,-1,100,100)==null&&FamilyDog.fetch(ready,ready,4,100,100)==null,"invalid score");
            check(!after.canFetch(100,100)&&FamilyDog.fetch(after,after,hits,100,100)==null,"dog needs guard");
        }
        System.out.println("FamilyDogTest PASS "+checks+" adoption, editor, needs, care, fetch and save checks");
    }
}
