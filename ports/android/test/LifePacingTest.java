package com.bore2.game;

public final class LifePacingTest {
    static void check(boolean ok,String message){if(!ok)throw new AssertionError(message);}
    public static void main(String[] args){
        int minutes=0,remainder=0;
        for(int i=0;i<100;i++){
            int[] t=LifeRules.walkClock(remainder,160);minutes+=t[0];remainder=t[1];
        }
        check(minutes==13&&remainder==400,"split walking must match whole walk");
        int[] whole=LifeRules.walkClock(0,16000);
        check(whole[0]==minutes&&whole[1]==remainder,"walk partition");
        int[] exact=LifeRules.walkClock(1199,1);
        check(exact[0]==1&&exact[1]==0,"walk minute boundary");

        // Short waits must charge crossed clock boundaries, not round each
        // button press down. Otherwise 15-minute waits become a free exploit.
        int[] waited=LifeRules.waitNeeds(600,60,80,90);
        check(waited[0]==79&&waited[1]==88,"one hour has no rest reward and costs one energy/two food");
        int e=80,f=90;
        for(int m=600;m<660;m+=15){int[] n=LifeRules.waitNeeds(m,15,e,f);e=n[0];f=n[1];}
        check(e==79&&f==88,"four short waits cost the same as one hour");
        int[] nearBoundary=LifeRules.waitNeeds(659,1,80,90);
        check(nearBoundary[0]==79&&nearBoundary[1]==89,"one-minute appointment wait still charges crossed boundaries");
        int[] midnight=LifeRules.waitNeeds(1430,30,80,90);
        check(midnight[0]==79&&midnight[1]==89,"midnight charges each boundary once");
        int midnightFun=LifeRules.needAfterTime(35,1430,15,LifeRules.FUN_DECAY_MINUTES);
        int midnightSocial=LifeRules.needAfterTime(0,1430,15,LifeRules.SOCIAL_DECAY_MINUTES);
        int[] partialRent=new Household().rent(5,0,1,LifeRules.pack(500,500));
        check(midnightFun==34&&midnightSocial==0,"midnight passive costs report actual clamped need changes");
        check(partialRent[0]==0&&partialRent[1]==7,"five dollars paid still leaves seven dollars owed");
        int[] exhausted=LifeRules.waitNeeds(600,60,0,1);
        check(exhausted[0]==0&&exhausted[1]==0,"needs remain nonnegative without granting recovery");
        check(LifeRules.waitNeeds(-1,15,80,90)==null,"invalid clock rejected");
        check(LifeRules.waitNeeds(1440,15,80,90)==null,"unwrapped clock rejected");
        check(LifeRules.waitNeeds(600,0,80,90)==null,"zero wait rejected");
        check(LifeRules.waitNeeds(600,61,80,90)==null,"wait cannot skip more than one hour");
        check(LifeRules.waitNeeds(600,Integer.MAX_VALUE,80,90)==null,"unbounded wait rejected before arithmetic");
        int[] workshop={3,1,18,15,12,14,18,0,4,80,45,480,1080};
        check(ActivityOpening.waitMinutes(419,workshop)==0,"opening more than an hour away");
        check(ActivityOpening.waitMinutes(420,workshop)==60,"opening exactly one hour away");
        check(ActivityOpening.waitMinutes(479,workshop)==1,"opening one minute away");
        check(ActivityOpening.waitMinutes(480,workshop)==0,"already open");
        check(ActivityOpening.waitMinutes(1080,workshop)==0,"closed for the day");
        check(ActivityOpening.waitMinutes(1440,workshop)==0,"invalid clock");
        check(ActivityOpening.waitMinutes(465,null)==0,"no activity");
        int cafe=LifeRules.pack(501,414);
        ActivityOpening.At preview=new ActivityOpening.At(1234,9,0,0,465,cafe,0,42);
        check(ActivityOpening.confirms(preview,preview,1,15,workshop),"same workshop, time and station");
        check(!ActivityOpening.confirms(preview,preview,0,15,workshop),"stale activity identity");
        check(!ActivityOpening.confirms(preview,preview,1,14,workshop),"stale duration");
        check(!ActivityOpening.confirms(preview,null,1,15,workshop),"left the station");
        check(!ActivityOpening.confirms(preview,new ActivityOpening.At(1234,9,0,0,465,cafe,0,43),1,15,workshop),"moved to a different station tile");
        check(!ActivityOpening.confirms(preview,new ActivityOpening.At(1234,9,0,0,465,cafe,1,42),1,15,workshop),"moved to a different floor");
        check(!ActivityOpening.confirms(preview,new ActivityOpening.At(1234,9,0,0,465,LifeRules.pack(500,414),0,42),1,15,workshop),"moved to a different venue");
        check(!ActivityOpening.confirms(preview,new ActivityOpening.At(1234,9,7,0,465,cafe,0,42),1,15,workshop),"stale date even on the same weekday");
        check(!ActivityOpening.confirms(preview,new ActivityOpening.At(1234,9,0,0,466,cafe,0,42),1,15,workshop),"clock advanced during preview");
        check(!ActivityOpening.confirms(preview,new ActivityOpening.At(4321,9,0,0,465,cafe,0,42),1,15,workshop),"world changed during preview");
        check(!ActivityOpening.confirms(preview,new ActivityOpening.At(1234,8,0,0,465,cafe,0,42),1,15,workshop),"world generation changed during preview");
        System.out.println("Life pacing: walk fractions, bounded waits, split costs, midnight and activity wait confirmation PASS");
    }
}
