package com.bore2.game;

public final class CareerTest {
    private static void check(boolean ok,String why){if(!ok)throw new AssertionError(why);}
    private static int key(int x,int y){return x|(y<<16);}
    public static void main(String[] args){
        int shop=key(500,423),office=key(501,423),park=key(502,423);
        Career c=new Career();
        check(!c.hire(park,16)&&!c.hire(-1,6),"only actual supported job types and valid addresses");
        check(c.work(shop,6,0,70,0)==70,"casual shifts still available");
        check(c.work(shop,6,0,70,1)==-1,"one shift per game day");
        check(c.hire(shop,6)&&!c.hire(office,9),"one regular employer at a time");
        check(c.work(shop,6,0,70,1)==-1,"hiring cannot bypass daily limit");
        check(c.work(office,9,1,100,0)==100&&c.shifts()==0,"casual work elsewhere does not promote employer");
        for(int d=2;d<=4;d++)check(c.work(shop,6,d,70,0)==70,"entry wages before first promotion");
        check(c.level()==1&&c.bonus()==10&&c.shifts()==3,"three shifts earn first promotion");
        check(c.previewPay(shop,6,5,70,10)==100,"preview includes both wage bonuses");
        check(c.lastDay()==4&&c.shifts()==3,"preview is read only");
        check(c.previewPay(office,9,5,100,10)==120,"unrelated workplace gets only experience bonus");
        check(c.previewPay(shop,6,4,70,10)==-1,"preview honors daily limit");
        check(c.work(shop,6,5,70,10)==100,"career and established experience bonuses");
        check(c.work(shop,9,6,100,0)==100&&c.shifts()==4,"different lot type does not count as same employer");
        check(c.work(shop,6,5,70,0)==-1,"clock rollback cannot pay twice");
        String saved=c.save(1234);Career restored=new Career();
        restored.load(saved,1234,6,6,(place,lot)->place==shop&&lot==6);
        check(restored.employer()==shop&&restored.lot()==6&&restored.shifts()==4&&restored.lastDay()==6,"career and daily shift restore");
        check(restored.work(shop,6,6,70,0)==-1,"reload cannot repeat work");
        restored.quit();check(!restored.employed()&&restored.lastDay()==6,"quit does not reset daily limit");
        check(restored.hire(office,9)&&restored.work(office,9,6,100,0)==-1,"switching employers cannot repeat shift");
        restored.load(saved,1235,6,6,(place,lot)->true);check(!restored.employed()&&restored.lastDay()==6,"wrong world drops job but not daily limit");
        restored.load(saved,1234,6,6,(place,lot)->false);check(!restored.employed(),"changed actual workplace drops job");
        restored.load("1,1234,32768500,6,999999999",1234,6,6,(place,lot)->true);check(!restored.employed(),"corrupt record rejected");
        restored.load("",1234,2,99,(place,lot)->true);check(restored.lastDay()==2&&!restored.canWork(2),"future saved day clamped safely");
        restored.load("",1234,5,4,(place,lot)->true);check(restored.canWork(5)&&restored.lastDay()==4,"old save keeps shift history");
        restored.reset();check(!restored.employed()&&restored.lastDay()==-1,"new world resets employment and history");
        check(restored.hire(shop,6),"new contract");
        for(int d=0;d<100;d++)check(restored.work(shop,6,d,70,10000)>0,"bounded progression");
        check(restored.level()==4&&restored.bonus()==40&&restored.shifts()==100,"five levels, capped salary bonus");
        check(restored.work(shop,6,100,70,1_000_000_000)==160,"extreme experience cannot overflow wage");
        int[] cafe={Career.SHIFT_CLOSED,180,80,24,15,4,40,420,1260};
        check(Career.validShift(cafe),"native shift response");
        check(Career.waitMinutes(405,cafe,80,90)==15,"wait to actual cafe opening");
        check(Career.waitMinutes(360,cafe,25,17)==60,"opening exactly one hour away");
        check(Career.waitMinutes(359,cafe,80,90)==0,"no unbounded wait");
        check(Career.waitMinutes(419,cafe,24,100)==0,"wait cannot leave energy below shift cost");
        check(Career.waitMinutes(419,cafe,100,15)==0,"wait cannot leave food below shift cost");
        check(Career.waitMinutes(1081,cafe,80,90)==0,"too late for a full shift");
        check(Career.waitMinutes(420,cafe,80,90)==0,"already open");
        int[] weekend={Career.SHIFT_CLOSED,180,100,24,15,1,40,540,0};
        check(Career.validShift(weekend)&&Career.waitMinutes(525,weekend,80,90)==0,"weekend office has no shifts");
        check(!Career.validShift(new int[7]),"reject old/truncated schedule");
        int[] broken=cafe.clone();broken[8]=500;
        check(!Career.validShift(broken),"reject impossibly short opening window");
        System.out.println("Career: wage preview, employer identity, promotion, daily limit, shift opening and restore PASS");
    }
}
