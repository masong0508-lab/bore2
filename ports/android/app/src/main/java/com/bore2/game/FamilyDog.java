package com.bore2.game;

/** An immutable draft or one family's dog. Only an accepted draft enters a life. */
final class FamilyDog {
    static final String KEY="familyDog";
    static final int FEE=150, MEAL=3, PLAY_MINUTES=15;
    static final int FETCH_MINUTES=30,FETCH_ENERGY=6,FETCH_PLAYER_FOOD=3,FETCH_DOG_FOOD=12;
    static final String[] BREEDS={"Corgi","Husky","Bulldog","Shepherd","Dachshund","Terrier"};
    static final String[] COATS={"Tan","Grey","Cream","Brown","Black","White"};
    static final String[] COLLARS={"Red","Blue","Green","Gold","Violet"};
    static final String[] TRAITS={"Playful","Loyal","Lazy","Brave"};
    static final String[] TEMPERAMENT={
        "Loves a game of fetch. Playing gives you extra fun.",
        "Always close by. Playing gives you extra social time.",
        "Happy to nap beside you. Gets hungry more slowly.",
        "Ready for a new trail. Stays happy longer between games."};
    private static final String[] NAMES={"Waffles","Luna","Bear","Scout","Noodle","Pepper"};
    private static final int[] COLORS={0,1,2,3,3,5}, BANDS={0,1,3,2,4,0}, TRAIT={0,1,2,3,1,0};

    final String name;
    final int breed,coat,collar,trait,food,happiness;

    private FamilyDog(String name,int breed,int coat,int collar,int trait,int food,int happiness){
        this.name=name;this.breed=breed;this.coat=coat;this.collar=collar;
        this.trait=trait;this.food=food;this.happiness=happiness;
    }

    static FamilyDog adoptable(int index){
        return new FamilyDog(NAMES[index],index,COLORS[index],BANDS[index],TRAIT[index],100,80);
    }

    FamilyDog customize(String name,int breed,int coat,int collar,int trait){
        if(breed<0||breed>=BREEDS.length||coat<0||coat>=COATS.length||
           collar<0||collar>=COLLARS.length||trait<0||trait>=TRAITS.length)return null;
        String clean=AvatarStyle.cleanName(name,"");
        if(clean.isEmpty())return null;
        return new FamilyDog(clean,breed,coat,collar,trait,food,happiness);
    }

    String summary(){return name+" · "+BREEDS[breed]+" · "+TRAITS[trait];}
    String needs(){return "Food "+food+"/100  ·  Happiness "+happiness+"/100";}
    int funGain(){return trait==0?16:12;}
    int socialGain(){return trait==1?12:6;}

    FamilyDog elapsed(int minute,int elapsed){
        if(elapsed<=0)return this;
        int hours=LifeRules.elapsedBuckets(minute,elapsed,60);
        if(hours==0)return this;
        return needs(food-hours*(trait==2?3:4), happiness-hours*(trait==3?1:2));
    }
    private FamilyDog needs(int food,int mood){
        return new FamilyDog(name,breed,coat,collar,trait,
            Math.max(0,Math.min(100,food)),Math.max(0,Math.min(100,mood)));
    }
    enum Action { ADOPT, CREATE, EDIT, FEED, PLAY }
    static int cost(Action action){return action==Action.ADOPT?FEE:action==Action.FEED?MEAL:0;}

    // Every accepted action produces a new identity. An old dialog cannot bill
    // twice, replace an existing pet, or refill needs by changing appearance.
    static FamilyDog apply(FamilyDog current,FamilyDog expected,Action action,FamilyDog choice,int funds){
        if(current!=expected||funds<cost(action))return null;
        switch(action){
            case ADOPT: case CREATE: return current==null?choice:null;
            case EDIT: return current==null||choice==null?null:choice.needs(current.food,current.happiness);
            case FEED: return current==null||current.food==100?null:current.needs(100,current.happiness+5);
            case PLAY: return current==null||current.food<10?null:current.needs(current.food-6,current.happiness+20);
            default: return null;
        }
    }

    boolean canFetch(int playerEnergy,int playerFood){
        return food>=FETCH_DOG_FOOD+6&&playerEnergy>=FETCH_ENERGY&&playerFood>=FETCH_PLAYER_FOOD;
    }
    /** No new save data: the accepted round changes existing needs only. */
    static FamilyDog fetch(FamilyDog current,FamilyDog expected,int hits,int playerEnergy,int playerFood){
        if(current==null||current!=expected||hits<0||hits>3||!current.canFetch(playerEnergy,playerFood))return null;
        return current.needs(current.food-FETCH_DOG_FOOD,current.happiness+12+6*hits);
    }

    // Keep the name last so commas and Unicode names survive a round trip.
    String save(int seed){
        return "1,"+seed+","+breed+","+coat+","+collar+","+trait+","+food+","+happiness+","+name;
    }
    static FamilyDog load(String data,int seed){
        if(data==null||data.length()>96)return null;
        String[] parts=data.split(",",9);
        if(parts.length!=9||!parts[0].equals("1"))return null;
        try{
            int b=Integer.parseInt(parts[2]),c=Integer.parseInt(parts[3]);
            int band=Integer.parseInt(parts[4]),t=Integer.parseInt(parts[5]);
            int food=Integer.parseInt(parts[6]),mood=Integer.parseInt(parts[7]);
            if(food<0||food>100||mood<0||mood>100)return null;
            FamilyDog d=adoptable(0).customize(parts[8],b,c,band,t);
            if(d==null)return null;
            d=d.needs(food,mood);
            return data.equals(d.save(seed))?d:null;
        }catch(NumberFormatException malformed){return null;}
    }
}
