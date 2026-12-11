package com.bore2.game;

/** Clock-driven household condition and one roommate's bounded personal needs. */
final class HomeCare {
    static final int HOME=0,WORK=1,LUNCH=2,LEISURE=3,SLEEP=4,COMMUTE=5,AWAY=-1;
    private static final int NONE=0,CLEANED=1,ATE=2,RESTED=3;
    private int dirt,energy=100,food=100,chores,meals,last;
    @FunctionalInterface
    interface Schedule {
        int phase(int weekday,int minute);
        /** Exclusive local-minute bound for this phase. Point-only schedules certify one minute. */
        default int stableUntil(int weekday,int minute,int phase){return minute+1;}
    }
    static boolean invitationAvailable(int phase){return phase==HOME||phase==LEISURE;}
    /** Earliest available minute today. Never infer availability from a commute. */
    static int nextInvitationMinute(int weekday,int minute,Schedule schedule){
        if(weekday<0||weekday>=7||minute<0||minute>=1440||schedule==null)return -1;
        for(int t=minute;t<1440;){
            int phase=schedule.phase(weekday,t);
            if(invitationAvailable(phase))return t;
            int until=schedule.stableUntil(weekday,t,phase);
            t=until>t&&until<=1440?until:t+1;
        }
        return -1;
    }
    int dirt(){return dirt;}
    int energy(){return energy;}
    int food(){return food;}
    int chores(){return chores;}
    int meals(){return meals;}
    int intention(int phase,int minute,int trait){return HomeRoutine.choose(phase,minute,trait,food,energy,dirt);}
    boolean wantsMeal(int trait){return intention(LUNCH,0,trait)==HomeRoutine.MEAL;}
    String lastTask(){switch(last){case CLEANED:return "Cleaned the home";case ATE:return "Had a meal";case RESTED:return "Rested";default:return "No recent household task";}}
    private static int clamp(int x){return Math.max(0,Math.min(100,x));}
    private static int increment(int n){return Math.min(1_000_000,n+1);}
    void resetMember(){energy=food=100;chores=meals=last=0;}
    void clear(){dirt=0;resetMember();}
    boolean clean(){if(dirt==0)return false;dirt=Math.max(0,dirt-25);return true;}
    int restPenalty(){return dirt>=70?5:0;}
    void sharedMeal(){food=clamp(food+40);meals=increment(meals);last=ATE;}
    boolean canShareProject(HomeRoutine.Project project,int minute,int trait){
        if(project==null||minute<0||minute>=1440||!project.memberReady(energy,food))return false;
        int task=intention(HOME,minute,trait);
        return task!=HomeRoutine.MEAL&&task!=HomeRoutine.REST;
    }
    boolean spendProject(HomeRoutine.Project project,int minute,int trait){
        if(!canShareProject(project,minute,trait))return false;
        energy-=project.energy;food-=project.food;return true;
    }
    void advance(int weekday,int minute,int elapsed,boolean leased,boolean roommate,Schedule schedule){
        advance(weekday,minute,elapsed,leased,roommate,0,schedule);
    }
    void advance(int weekday,int minute,int elapsed,boolean leased,boolean roommate,int trait,Schedule schedule){
        if(!leased||minute<0||minute>=1440||weekday<0||weekday>=7||elapsed<=0)return;
        int end=minute+Math.min(elapsed,10080);
        if(!roommate||schedule==null){
            dirt=clamp(dirt+3*(end/180-minute/180));
            return;
        }
        int nextHour=(minute/60+1)*60;
        if(end<nextHour&&!wantsMeal(trait))return;

        // Seed the phase at the open endpoint. Only read it again when its
        // certified interval expires, including when an hour falls at its end.
        int until=minute,phase=AWAY;
        for(int t=minute;t<=end;t=Math.min(until,nextHour)){
            int local=t%1440,previous=phase;
            if(t==until){
                int day=(weekday+t/1440)%7;
                phase=schedule.phase(day,local);
                int bound=schedule.stableUntil(day,local,phase);
                until=t+(bound>local&&bound<=1440?bound-local:1);
            }
            if(t==nextHour){
                if(t%180==0)dirt=clamp(dirt+3);
                hourly(phase,local,trait);
                nextHour+=60;
            }else if(t>minute&&previous==COMMUTE&&(phase==HOME||phase==LUNCH||phase==LEISURE)){
                if(intention(phase,local,trait)==HomeRoutine.MEAL)sharedMeal();
            }
        }
    }
    private void hourly(int phase,int minute,int trait){
        food=clamp(food-(phase==SLEEP?3:8));
        if(phase!=SLEEP)energy=clamp(energy-(phase==WORK||phase==COMMUTE?8:3));
        // The roommate pays for their own food. Never touch player cash or groceries.
        switch(intention(phase,minute,trait)){
            case HomeRoutine.SLEEP:energy=clamp(energy+12);break;
            case HomeRoutine.MEAL:sharedMeal();break;
            case HomeRoutine.REST:energy=clamp(energy+25);last=RESTED;break;
            case HomeRoutine.CLEAN:dirt=Math.max(0,dirt-12);energy=clamp(energy-8);chores=increment(chores);last=CLEANED;break;
            default:break; // Leisure intentions never award simulation effects from animation.
        }
    }
    String save(int seed,int home,int member){return home<0?"":"1,"+seed+","+home+","+member+","+dirt+","+energy+","+food+","+chores+","+meals+","+last;}
    void load(String data,int seed,int home,int member){
        clear();if(home<0||data==null||data.length()>128)return;
        String[] v=data.split(",",-1);if(v.length!=10||!v[0].equals("1"))return;
        try{
            if(Integer.parseInt(v[1])!=seed||Integer.parseInt(v[2])!=home)return;
            int d=Integer.parseInt(v[4]);if(d<0||d>100)return;dirt=d;
            if(member<0||Integer.parseInt(v[3])!=member)return;
            int e=Integer.parseInt(v[5]),f=Integer.parseInt(v[6]),c=Integer.parseInt(v[7]),m=Integer.parseInt(v[8]),l=Integer.parseInt(v[9]);
            if(e<0||e>100||f<0||f>100||c<0||c>1_000_000||m<0||m>1_000_000||l<0||l>RESTED)return;
            energy=e;food=f;chores=c;meals=m;last=l;
        }catch(NumberFormatException ignored){/* Keep a valid home condition, reset invalid personal state. */}
    }
}
