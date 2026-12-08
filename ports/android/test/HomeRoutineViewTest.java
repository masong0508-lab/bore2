package com.bore2.game;

/** Real need choice -> furnishing approach -> safe resident arrival. */
public final class HomeRoutineViewTest {
    private static void check(boolean ok,String why){if(!ok)throw new AssertionError(why);}
    private static int[] goals(InteriorPlan p,int slot){
        int[] out=new int[4];
        for(int d=0;d<4;d++){int cell=InteriorPlan.neighbor(p.objects[slot],d);out[d]=p.canUse(cell,slot)?cell:-1;}
        return out;
    }
    private static HomeCare care(int dirt,int energy,int food,int member,int home){
        HomeCare care=new HomeCare();care.load("1,1234,"+home+","+member+","+dirt+","+energy+","+food+",0,0,0",1234,home,member);return care;
    }
    public static void main(String[] args){
        int home=ResidentSchedule.pack(30,30),member=ResidentSchedule.pack(31,30);
        ResidentSchedule.Entry here=new ResidentSchedule.Entry(member,home,ResidentSchedule.HOME);
        HomeCare hungry=care(0,80,20,member,home);
        check(HomeRoutineView.intention(hungry,here,member,home,600,0)==HomeRoutine.MEAL,"morning hunger chooses food instead of a clock-only hobby");
        check(HomeRoutineView.intention(hungry,new ResidentSchedule.Entry(member,home,ResidentSchedule.WORK),member,home,600,0)==HomeRoutine.IDLE,"work commitment cannot become a household plan");
        check(HomeRoutineView.intention(hungry,new ResidentSchedule.Entry(member,member,ResidentSchedule.HOME),member,home,600,0)==HomeRoutine.IDLE,"old residence cannot use shared-home needs");
        check(HomeRoutineView.intention(hungry,new ResidentSchedule.Entry(member+1,home,ResidentSchedule.HOME),member,home,600,0)==HomeRoutine.IDLE,"other people cannot inherit roommate needs");
        check(HomeRoutineView.intention(hungry,null,member,home,600,0)==HomeRoutine.IDLE,"missing resident has no invented plan");
        check(HomeRoutineView.intention(care(0,15,100,member,home),here,member,home,600,0)==HomeRoutine.REST,"exhausted roommate chooses recovery");
        check(HomeRoutineView.intention(care(6,100,100,member,home),here,member,home,600,10)==HomeRoutine.CLEAN,"Neat roommate chooses actual tidying");
        int arrived=0;
        int[] tasks={HomeRoutine.MEAL,HomeRoutine.REST,HomeRoutine.CLEAN,HomeRoutine.HOBBY,HomeRoutine.READ,HomeRoutine.EXERCISE,HomeRoutine.COMPANY,HomeRoutine.RELAX};
        for(int seed=0;seed<4;seed++)for(int task:tasks){
            InteriorPlan p=InteriorPlan.create(InteriorPlanTest.shape(6,6,10,10,false),seed);
            check(p!=null,"furnished home exists");
            boolean[] floor=new boolean[324];for(int i=0;i<324;i++)floor[i]=p.walkable(i);
            int[][] stations=new int[p.actionCount()][];for(int i=0;i<stations.length;i++)stations[i]=goals(p,i);
            int slot=p.slotFor(HomeRoutineView.service(task));check(slot>=0,"real furnishing for intention");
            int preferred=p.objects[p.slotFor(InteriorPlan.SOFA)];
            IndoorCrowd crowd=IndoorCrowd.create(floor,p.walls,stations,p.entry,-1,p.entry,new int[]{member},preferred);
            check(crowd.size()==1,"roommate placed without blocking home");
            int[][] target={stations[slot]};
            for(int tick=0;tick<96&&!IndoorPose.atGoal(crowd.cell(0),target[0]);tick++){
                int from=crowd.cell(0);IndoorCrowd.Step step=crowd.advanceToward(p.entry,p.entry,-1,stations,target,tick);
                if(step!=null)check(Math.abs(from%18-step.to%18)+Math.abs(from/18-step.to/18)==1,"no intention teleport");
                check(crowd.route(p.entry,p.entry)!=null&&crowd.routeToPerson(p.entry,member)!=null,"resident remains approachable");
                for(int[] station:stations)check(crowd.routeToAny(p.entry,station)!=null,"all player services remain reachable");
            }
            check(IndoorPose.atGoal(crowd.cell(0),target[0])&&p.canUse(crowd.cell(0),slot),"reached actual intention station: seed="+seed+" task="+task+" cell="+crowd.cell(0)+" goals="+java.util.Arrays.toString(target[0]));
            check(crowd.advanceToward(p.entry,p.entry,-1,stations,target,97)==null,"arrival stops route work");
            check(!HomeRoutineView.dialogue(task).isEmpty(),"resident can explain the actual plan");arrived++;
        }
        check(HomeRoutineView.pose(HomeRoutine.CLEAN)==IndoorPose.CLEAN,"tidying beside sofa must not appear as resting");
        check(HomeRoutineView.pose(HomeRoutine.READ)==IndoorPose.READ,"reading at hobby desk has reading pose");
        check(HomeRoutineView.pose(HomeRoutine.COMPANY)==IndoorPose.IDLE&&HomeRoutineView.service(HomeRoutine.COMPANY)!=InteriorPlan.PHONE,"seeking company cannot invent a phone call");
        InteriorPlan narrow=InteriorPlan.create(InteriorPlanTest.shape(3,3,14,14,false),0);
        boolean[] narrowFloor=new boolean[324];for(int i=0;i<324;i++)narrowFloor[i]=narrow.walkable(i);
        int[][] stations=new int[narrow.actionCount()][];for(int i=0;i<stations.length;i++)stations[i]=goals(narrow,i);
        IndoorCrowd waiting=IndoorCrowd.create(narrowFloor,narrow.walls,stations,narrow.entry,-1,narrow.entry,new int[]{member},narrow.objects[narrow.slotFor(InteriorPlan.SOFA)]);
        int[][] mealGoal={stations[narrow.slotFor(InteriorPlan.KITCHEN)]};
        boolean crossed=false;
        for(int tick=0;tick<96;tick++){
            IndoorCrowd.Step step=waiting.advanceTowardWithTransit(narrow.entry,narrow.entry,-1,stations,mealGoal,tick);
            if(step==null)break;
            crossed|=step.hops()>1;
            for(int k=1;k<=step.hops();k++)check(narrow.canStep(step.cellAt(k-1),step.cellAt(k))&&step.cellAt(k)!=narrow.entry,"legal generated doorway edge");
            for(int cell=0;cell<324;cell++)if(waiting.clear(cell))check(waiting.route(narrow.entry,cell)!=null,"all floor reachable after each commit");
            for(int[] station:stations)check(waiting.routeToAny(narrow.entry,station)!=null,"all services accessible after each commit");
            check(waiting.routeToPerson(narrow.entry,member)!=null,"roommate remains approachable");
        }
        check(crossed&&IndoorPose.atGoal(waiting.cell(0),mealGoal[0]),"generated partition crossing reaches kitchen");
        System.out.println("HomeRoutineView: "+arrived+" furnishing arrivals and partitioned-home kitchen arrival PASS");
    }
}
