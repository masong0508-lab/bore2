package com.bore2.game;

/** Pure roommate intentions shared by hourly care and reachable indoor goals. */
final class HomeRoutine {
    static final int IDLE=0,MEAL=1,REST=2,CLEAN=3,HOBBY=4,READ=5,EXERCISE=6,COMPANY=7,RELAX=8,SLEEP=9;
    private static int bounded(int value){return Math.max(0,Math.min(100,value));}
    static int choose(int phase,int minute,int trait,int food,int energy,int dirt){
        if(minute<0||minute>=1440)return IDLE;
        if(phase==HomeCare.SLEEP)return SLEEP;
        if(phase!=HomeCare.HOME&&phase!=HomeCare.LUNCH&&phase!=HomeCare.LEISURE)return IDLE;
        food=bounded(food);energy=bounded(energy);dirt=bounded(dirt);
        if(trait<0||trait>=16)trait=0;
        // Commitments constrain where tasks can happen. Critical hunger wins
        // first; exhaustion at home takes precedence over ordinary appetite.
        if(food<=25)return MEAL;
        if(phase==HomeCare.HOME&&energy<=20)return REST;
        if(food<=(trait==7?65:55))return MEAL;
        if(phase!=HomeCare.HOME)return IDLE;
        if(energy<=(trait==2?60:45))return REST;
        if(dirt>=(trait==10?6:trait==11?30:12))return CLEAN;
        // These settled intentions choose destinations and poses, not extra
        // simulation rewards. In particular, relaxing is not recovery sleep.
        switch(trait){
            case 2:return RELAX;
            case 3:return food>=65&&energy>=65?EXERCISE:RELAX;
            case 4:case 14:return HOBBY;
            case 5:case 8:case 13:return READ;
            case 6:case 9:case 15:return COMPANY;
            default:return ((minute/60)&1)==0?HOBBY:RELAX;
        }
    }
    static String label(int task){
        switch(task){
            case MEAL:return "Get a meal";
            case REST:return "Rest to recover";
            case CLEAN:return "Clean the home";
            case HOBBY:return "Practice a hobby";
            case READ:return "Read at the desk";
            case EXERCISE:return "Stretch and exercise";
            case COMPANY:return "Spend time in the shared room";
            case RELAX:return "Relax in the shared room";
            case SLEEP:return "Sleep";
            default:return "No household task";
        }
    }
    static String reason(int task,int trait,int food,int energy,int dirt){
        switch(task){
            case MEAL:return food<=25?"Food is very low.":trait==7?"Enjoys an earlier meal.":"Feeling hungry.";
            case REST:return energy<=20?"Energy is very low.":trait==2?"Prefers an earlier rest.":"Energy needs recovery.";
            case CLEAN:return dirt>=70?"The home is very untidy.":trait==10?"Likes to keep the home tidy.":"Household chores need attention.";
            case HOBBY:return trait==4?"Enjoys making things.":trait==14?"Enjoys music and hobbies.":"Needs are settled; time for a hobby.";
            case READ:return trait==13?"Enjoys reading.":trait==8?"Prefers a quiet activity.":"Likes learning something new.";
            case EXERCISE:return "Has enough food and energy for exercise.";
            case COMPANY:return trait==15?"Values time in the shared home.":"Likes being around others.";
            case RELAX:return trait==2?"Prefers a relaxed break.":"Taking a quiet break.";
            case SLEEP:return "It is time to sleep.";
            default:return "Following the daily schedule.";
        }
    }
    private HomeRoutine(){}
}
