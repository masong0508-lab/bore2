package com.bore2.game;

/** A recommendation on the Live page. Visiting and leasing are always separate decisions. */
final class LifePrompt {
    static final int TRAVEL=0,FIND_HOME=1,MOVE_IN=2,HOME=3,WORK=4,PET=5,FRIENDS=6,
            PLAN=7,REST=8,MEAL=9,PLAY=10,CALENDAR=11,GOALS=12;
    static int pick(boolean here,boolean atHome,boolean hasHome,boolean residential,
                    boolean canRent,int energy,int food,int fun,int social,int petFood,
                    boolean employed,boolean meeting){
        if(!here)return TRAVEL;
        if(energy<15)return REST;
        if(food<20)return MEAL;
        if(petFood<15)return PET;
        if(meeting)return PLAN;
        if(!hasHome&&canRent)return residential?MOVE_IN:FIND_HOME;
        if(social<25)return FRIENDS;
        if(fun<25)return PLAY;
        if(!employed&&!atHome)return WORK;
        if(atHome)return HOME;
        return CALENDAR;
    }
    static String label(int option,String name){
        switch(option){
            case TRAVEL:return "Preview route and arrival time";
            case REST:return "Low energy  ·  Find a place to rest";
            case MEAL:return "Feeling hungry?  Find a meal";
            case PET:return name+" is hungry  ·  Dog care";
            case PLAN:return "See your next meetup";
            case MOVE_IN:return "Review lease  ·  $"+LifeRules.LEASE+" to move in";
            case FIND_HOME:return "Find your first home  ·  $"+LifeRules.LEASE+" to move in";
            case FRIENDS:return "Meet someone nearby";
            case PLAY:return "Find something fun to do";
            case WORK:return "Find work nearby";
            case HOME:return "Step inside your home";
            case GOALS:return "Choose what to do today";
            default:return "See today’s activities";
        }
    }
    private LifePrompt(){}
}
