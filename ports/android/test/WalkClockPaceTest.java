package com.bore2.game;

import java.util.Random;

public final class WalkClockPaceTest {
    private static void check(boolean ok,String why){if(!ok)throw new AssertionError(why);}
    public static void main(String[] args){
        int[] divisors={1,2,4,10},durations={160,214,320,640};
        int checks=0;
        for(int pace=0;pace<4;pace++){
            int divisor=divisors[pace];
            check(LifeRules.walkClockMs(pace)==1200*divisor,"label rate");
            for(int ms=0;ms<=640;ms++){
                int units=LifeRules.walkClockUnits(ms,pace);
                check(Math.abs(units*divisor-ms)*2<=divisor,"round once per step");checks++;
            }
            Random rng=new Random(20261210L);
            for(int trial=0;trial<256;trial++){
                int start=rng.nextInt(1200),total=0,remainder=start,minutes=0,pending=0;
                for(int step=0;step<128;step++){
                    int ms=durations[rng.nextInt(durations.length)];
                    int units=LifeRules.walkClockUnits(ms,pace);
                    total+=units;pending+=units;
                    if(rng.nextBoolean()||step==127){
                        int[] result=LifeRules.walkClock(remainder,pending);
                        minutes+=result[0];remainder=result[1];pending=0;
                    }
                }
                check(minutes==(start+total)/1200&&remainder==(start+total)%1200,"route partitions and legacy save fraction");checks++;
            }
        }
        for(int pace=0;pace<4;pace++){
            int[] result=LifeRules.walkClock(1199,LifeRules.walkClockUnits(160,pace));
            check(result[0]==1&&result[1]==LifeRules.walkClockUnits(160,pace)-1,"pace switch preserves earned fractional minute");
            check(LifeRules.walkClockUnits(-1,pace)==0,"negative duration");
            check(LifeRules.walkClockUnits(Integer.MAX_VALUE,pace)>0,"bounded conversion");
        }
        check(LifeRules.walkPace(-1)==0&&LifeRules.walkPace(4)==0&&LifeRules.walkPace(Integer.MAX_VALUE)==0,"invalid preference fallback");
        System.out.println("Walking clock: "+checks+" pacing and partition comparisons PASS");
    }
}
