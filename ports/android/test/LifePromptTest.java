package com.bore2.game;

final class LifePromptTest {
    public static void main(String[] args) {
        int seen=0;
        for(int i=0;i<4096;i++){
            boolean here=(i&1)>0,home=(i&2)>0,has=(i&4)>0,house=(i&8)>0,pay=(i&16)>0;
            int energy=(i&32)>0?12:50,food=(i&64)>0?10:80,fun=(i&128)>0?5:90,
                social=(i&256)>0?16:80,pet=(i&512)>0?2:90;
            int pick=LifePrompt.pick(here,home,has,house,pay,energy,food,fun,social,pet,(i&1024)>0,(i&2048)>0);
            if(LifePrompt.label(pick,"Waffles").isEmpty()||(!here)!=(pick==LifePrompt.TRAVEL)||
                (pick==LifePrompt.MOVE_IN&&(!house||has||!pay))||
                (pick==LifePrompt.FIND_HOME&&(has||!pay))||
                (pick==LifePrompt.PET&&pet>=15)||(here&&energy<15&&pick!=LifePrompt.REST))
                throw new AssertionError("Invalid prompt "+i);
            seen|=1<<pick;
        }
        if(seen!=(1<<12)-1)throw new AssertionError("Unreachable suggestions");
        System.out.println("Life suggestions PASS for 4096 states");
    }
}
