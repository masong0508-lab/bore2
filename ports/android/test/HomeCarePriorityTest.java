package com.bore2.game;

/** An exhausted roommate must recover before addressing ordinary hunger. */
public final class HomeCarePriorityTest {
    private static void check(boolean value,String reason){if(!value)throw new AssertionError(reason);}
    public static void main(String[] args){
        HomeCare care=new HomeCare();
        care.load("1,1234,500,501,36,20,50,0,0,0",1234,500,501);
        care.advance(0,0,60,true,true,(day,minute)->HomeCare.HOME);
        check(care.energy()==42,"critical exhaustion must recover before ordinary hunger");
        check(care.food()==42&&care.meals()==0,"ordinary hunger waits for urgent recovery");
        check(care.dirt()==36&&care.chores()==0,"exhausted roommate must not clean");
        check(care.lastTask().equals("Rested"),"completed history records actual rest");
        System.out.println("HomeCarePriority: urgent recovery before ordinary hunger PASS");
    }
}
