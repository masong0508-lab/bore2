package com.bore2.game;

/** Presents a real household intention without changing simulation state. */
final class HomeRoutineView {
    static int intention(HomeCare care,ResidentSchedule.Entry resident,int member,int home,int minute,int trait){
        if(care==null||resident==null||!Household.local(member,home)||resident.home!=member||
                resident.location!=home||resident.phase!=ResidentSchedule.HOME)return HomeRoutine.IDLE;
        return care.intention(resident.phase,minute,trait);
    }
    static int service(int task){
        switch(task){
            case HomeRoutine.MEAL:return InteriorPlan.KITCHEN;
            case HomeRoutine.SLEEP:return InteriorPlan.BED;
            case HomeRoutine.HOBBY:case HomeRoutine.READ:case HomeRoutine.EXERCISE:return InteriorPlan.HOBBY;
            default:return InteriorPlan.SOFA;
        }
    }
    static int pose(int task){
        switch(task){
            case HomeRoutine.MEAL:return IndoorPose.COOK;
            case HomeRoutine.REST:case HomeRoutine.RELAX:case HomeRoutine.SLEEP:return IndoorPose.REST;
            case HomeRoutine.CLEAN:return IndoorPose.CLEAN;
            case HomeRoutine.HOBBY:return IndoorPose.WORK;
            case HomeRoutine.READ:return IndoorPose.READ;
            case HomeRoutine.EXERCISE:return IndoorPose.EXERCISE;
            default:return IndoorPose.IDLE;
        }
    }
    static String dialogue(int task){
        switch(task){
            case HomeRoutine.MEAL:return "I'm going to get something to eat.";
            case HomeRoutine.REST:return "I'm tired, so I'm going to rest for a while.";
            case HomeRoutine.CLEAN:return "I'm going to tidy our shared space.";
            case HomeRoutine.HOBBY:return "I'm going to spend some time on my hobby.";
            case HomeRoutine.READ:return "I'm going to settle down with something to read.";
            case HomeRoutine.EXERCISE:return "I'm going to stretch and get a little exercise.";
            case HomeRoutine.COMPANY:return "I'll be in the shared room if you'd like some company.";
            case HomeRoutine.RELAX:return "I'm going to relax in the shared room.";
            case HomeRoutine.SLEEP:return "I'm ready to get some sleep.";
            default:return "";
        }
    }
    private HomeRoutineView(){}
}
