package com.bore2.game;

/** Actual task choice, trait effects and saved-state invariance. */
public final class HomeRoutineTest {
    private static int checks;
    private static void check(boolean value,String reason){checks++;if(!value)throw new AssertionError(reason);}
    private static int task(int trait,int food,int energy,int dirt){
        return HomeRoutine.choose(HomeCare.HOME,900,trait,food,energy,dirt);
    }
    private static HomeCare state(int dirt,int energy,int food){
        HomeCare care=new HomeCare();
        care.load("1,1234,500,501,"+dirt+","+energy+","+food+",0,0,0",1234,500,501);
        return care;
    }
    private static HomeCare hour(int trait,int dirt,int energy,int food){
        HomeCare care=state(dirt,energy,food);
        care.advance(0,0,60,true,true,trait,(day,minute)->HomeCare.HOME);
        return care;
    }
    public static void main(String[] args){
        for(int trait=0;trait<16;trait++){
            check(task(trait,20,10,100)==HomeRoutine.MEAL,"critical hunger wins even over personality and chores");
            check(task(trait,50,10,100)==HomeRoutine.REST,"critical exhaustion wins over ordinary hunger");
            check(HomeRoutine.choose(HomeCare.SLEEP,0,trait,0,0,100)==HomeRoutine.SLEEP,"sleep remains a commitment");
            for(int phase:new int[]{HomeCare.WORK,HomeCare.COMMUTE,HomeCare.AWAY})
                check(HomeRoutine.choose(phase,900,trait,0,0,100)==HomeRoutine.IDLE,"no household task away from home");
            check(HomeRoutine.choose(HomeCare.LUNCH,720,trait,20,10,100)==HomeRoutine.MEAL,"lunch can feed self");
            int leisure=HomeRoutine.choose(HomeCare.LEISURE,1100,trait,100,10,100);
            check(leisure==HomeRoutine.IDLE,"a resident out at leisure has no shared-room destination");
            check(HomeRoutine.choose(HomeCare.LUNCH,720,trait,100,100,0)==HomeRoutine.IDLE,"a satisfied lunch resident has no household destination");
            check(HomeRoutine.choose(HomeCare.HOME,-1,trait,0,0,100)==HomeRoutine.IDLE,"negative clock rejected");
            check(HomeRoutine.choose(HomeCare.HOME,1440,trait,0,0,100)==HomeRoutine.IDLE,"clock beyond day rejected");
            check(HomeRoutine.choose(99,900,trait,0,0,100)==HomeRoutine.IDLE,"unknown phase rejected");
            for(int minute=900;minute<960;minute++)
                check(HomeRoutine.choose(HomeCare.HOME,minute,trait,100,100,0)==
                      HomeRoutine.choose(HomeCare.HOME,900,trait,100,100,0),"healthy goals stable within a game hour");
        }
        check(task(7,62,90,0)==HomeRoutine.MEAL&&task(0,62,90,0)!=HomeRoutine.MEAL,"Foodie eats earlier");
        check(task(2,90,57,0)==HomeRoutine.REST&&task(0,90,57,0)!=HomeRoutine.REST,"Lazy rests earlier");
        check(task(10,90,90,6)==HomeRoutine.CLEAN&&task(0,90,90,6)!=HomeRoutine.CLEAN,"Neat keeps a cleaner home");
        check(task(11,90,90,20)!=HomeRoutine.CLEAN&&task(0,90,90,20)==HomeRoutine.CLEAN,"Messy tolerates more dirt");
        check(task(11,90,90,30)==HomeRoutine.CLEAN,"Messy still cleans a dirty home");
        check(task(13,100,100,0)==HomeRoutine.READ&&task(5,100,100,0)==HomeRoutine.READ,"Bookworm and Geek read");
        check(task(8,100,100,0)==HomeRoutine.READ,"Loner has a quiet activity");
        check(task(3,100,100,0)==HomeRoutine.EXERCISE,"Active chooses exercise when ready");
        check(task(3,60,50,0)!=HomeRoutine.EXERCISE,"Active does not exercise while low on reserves");
        check(task(4,100,100,0)==HomeRoutine.HOBBY,"Creative chooses a hobby");
        check(task(9,100,100,0)==HomeRoutine.COMPANY&&task(15,100,100,0)==HomeRoutine.COMPANY,"social traits seek company");
        check(task(2,100,100,0)==HomeRoutine.RELAX,"healthy relaxing is separate from need recovery");
        for(int task=HomeRoutine.IDLE;task<=HomeRoutine.SLEEP;task++){
            check(HomeRoutine.label(task)!=null&&!HomeRoutine.label(task).isEmpty(),"task has a readable label");
            check(HomeRoutine.reason(task,10,20,20,50)!=null&&!HomeRoutine.reason(task,10,20,20,50).isEmpty(),"task has a reason");
        }
        HomeCare neat=hour(10,6,100,100),ordinary=hour(0,6,100,100);
        check(neat.dirt()==0&&neat.chores()==1&&ordinary.dirt()==6&&ordinary.chores()==0,"Neat choice performs real cleaning");
        HomeCare messy=hour(11,20,100,100),cleaner=hour(0,20,100,100);
        check(messy.dirt()==20&&messy.chores()==0&&cleaner.dirt()==8&&cleaner.chores()==1,"Messy threshold affects actual chores");
        HomeCare foodie=hour(7,0,100,70),normalMeal=hour(0,0,100,70);
        check(foodie.food()==100&&foodie.meals()==1&&normalMeal.food()==62&&normalMeal.meals()==0,"Foodie choice performs real meal");
        HomeCare lazy=hour(2,0,60,100),normalRest=hour(0,0,60,100);
        check(lazy.energy()==82&&normalRest.energy()==57,"Lazy threshold affects real recovery");
        HomeCare relaxed=hour(2,0,100,100);
        check(relaxed.energy()==97&&relaxed.lastTask().equals("No recent household task"),"healthy relaxation grants no recovery or completed task");
        for(int trait=0;trait<16;trait++){
            HomeCare whole=state(45,30,50),chunked=state(45,30,50);
            HomeCare.Schedule schedule=(day,minute)->minute<420||minute>=1320?HomeCare.SLEEP:
                day<5&&minute>=480&&minute<1020?(minute>=720&&minute<780?HomeCare.LUNCH:HomeCare.WORK):HomeCare.HOME;
            whole.advance(6,1435,3017,true,true,trait,schedule);
            int elapsed=0,part=0;int[] parts={5,59,2,75,131,1,60};
            while(elapsed<3017){int count=Math.min(parts[part++%parts.length],3017-elapsed),clock=1435+elapsed;
                chunked.advance((6+clock/1440)%7,clock%1440,count,true,true,trait,schedule);elapsed+=count;}
            check(whole.save(1234,500,501).equals(chunked.save(1234,500,501)),"trait schedule invariant across midnight, week rollover and time chunks");
            String saved=whole.save(1234,500,501);String[] fields=saved.split(",",-1);
            check(fields.length==10&&fields[0].equals("1")&&saved.length()<=128,"v1 save contract unchanged");
            HomeCare restored=new HomeCare();restored.load(saved,1234,500,501);
            check(restored.save(1234,500,501).equals(saved),"existing fields survive reload exactly");
            check(restored.intention(HomeCare.HOME,900,trait)==whole.intention(HomeCare.HOME,900,trait),"derived intent survives reload");
            restored.load(saved,1234,500,502);
            check(restored.energy()==100&&restored.food()==100&&restored.meals()==0&&restored.chores()==0,"changed roommate starts fresh");
            check(restored.dirt()==whole.dirt(),"home condition belongs to the home");
        }
        HomeCare legacy=state(7,80,90);
        check(legacy.save(1234,500,501).equals("1,1234,500,501,7,80,90,0,0,0"),"unchanged legacy save reads and writes byte-for-byte");
        System.out.println("HomeRoutine: "+checks+" urgent choices, trait effects, stable goals, clock and legacy-save checks PASS");
    }
}
