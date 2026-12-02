package com.bore2.game;

import java.util.function.BiPredicate;

/** A regular employer is tied to the generated address; casual work remains possible. */
final class Career {
    private static final int LIMIT=1_000_000;
    private static final int[] PROMOTION={3,7,12,18};
    private static final String[] RANK={"Trainee","Associate","Experienced","Senior","Lead"};
    private int employer=-1,lot=-1,shifts,lastDay=-1;
    int employer(){return employer;}
    int lot(){return lot;}
    int shifts(){return shifts;}
    int lastDay(){return lastDay;}
    boolean employed(){return employer>=0;}
    static boolean validKey(int key){return key>=0&&(key&65535)<1024&&(key>>>16)<1024;}
    static boolean workLot(int lot){switch(lot){case 6:case 7:case 8:case 9:case 14:case 20:case 21:case 25:case 27:case 29:case 30:case 31:return true;default:return false;}}
    boolean matches(int key,int type){return employed()&&key==employer&&type==lot;}
    boolean hire(int key,int type){
        if(employed()||!validKey(key)||!workLot(type))return false;
        employer=key;lot=type;shifts=0;return true;
    }
    void quit(){employer=lot=-1;shifts=0;}
    void reset(){quit();lastDay=-1;}
    int level(){int n=0;while(n<PROMOTION.length&&shifts>=PROMOTION[n])n++;return n;}
    String rank(){return RANK[level()];}
    int bonus(){return employed()?level()*10:0;}
    int nextPromotion(){int level=level();return level<PROMOTION.length?PROMOTION[level]-shifts:0;}
    boolean canWork(int day){return day>=0&&day<=LIMIT&&day>lastDay;}
    /** The exact gross wage, without consuming a shift or changing employer rank. */
    int previewPay(int key,int type,int day,int basePay,int experience){
        if(!validKey(key)||!workLot(type)||!canWork(day)||basePay<=0||basePay>1000)return -1;
        return basePay+LifeRules.payBonus(experience)+(matches(key,type)?bonus():0);
    }
    int work(int key,int type,int day,int basePay,int experience){
        int pay=previewPay(key,type,day,basePay,experience);
        if(pay<0)return -1;
        if(matches(key,type))shifts=Math.min(LIMIT,shifts+1);
        lastDay=day;return pay;
    }
    static final int SHIFT_OK=0, SHIFT_CLOSED=1, SHIFT_TIRED=2, SHIFT_HUNGRY=3;
    static final int SHIFT_MINUTES=1, SHIFT_PAY=2, SHIFT_ENERGY=3, SHIFT_FOOD=4,
        SHIFT_SKILL=5, SHIFT_GAIN=6, SHIFT_OPENS=7, SHIFT_CLOSES=8;
    static boolean validShift(int[] v){
        return v!=null&&v.length==9&&v[0]>=SHIFT_OK&&v[0]<=SHIFT_HUNGRY&&
            v[SHIFT_MINUTES]>0&&v[SHIFT_MINUTES]<=1440&&v[SHIFT_PAY]>0&&v[SHIFT_PAY]<=1000&&
            v[SHIFT_ENERGY]>=0&&v[SHIFT_ENERGY]<=100&&v[SHIFT_FOOD]>=0&&v[SHIFT_FOOD]<=100&&
            v[SHIFT_SKILL]>=0&&v[SHIFT_SKILL]<7&&v[SHIFT_GAIN]>=0&&v[SHIFT_GAIN]<=4400&&
            v[SHIFT_OPENS]>=0&&v[SHIFT_OPENS]<1440&&v[SHIFT_CLOSES]>=0&&v[SHIFT_CLOSES]<=1440&&
            (v[SHIFT_CLOSES]==0?v[0]==SHIFT_CLOSED:v[SHIFT_CLOSES]>=v[SHIFT_OPENS]+v[SHIFT_MINUTES]);
    }
    static int waitMinutes(int minute,int[] v,int energy,int food){
        if(!validShift(v)||v[0]!=SHIFT_CLOSED||v[SHIFT_CLOSES]==0||minute<0||minute>=1440)return 0;
        int wait=v[SHIFT_OPENS]-minute;
        int[] needs=LifeRules.waitNeeds(minute,wait,energy,food);
        return needs!=null&&needs[0]>=v[SHIFT_ENERGY]&&needs[1]>=v[SHIFT_FOOD]?wait:0;
    }
    String save(int seed){return employed()?"1,"+seed+","+employer+","+lot+","+shifts:"";}
    void load(String data,int seed,int day,int savedLastDay,BiPredicate<Integer,Integer> siteValid){
        reset();lastDay=Math.max(-1,Math.min(Math.max(0,day),savedLastDay));
        if(data==null||data.length()>100||siteValid==null)return;
        String[] v=data.split(",",-1);if(v.length!=5||!v[0].equals("1"))return;
        try{
            int key=Integer.parseInt(v[2]),type=Integer.parseInt(v[3]),count=Integer.parseInt(v[4]);
            if(Integer.parseInt(v[1])!=seed||count<0||count>LIMIT||!validKey(key)||!workLot(type)||!siteValid.test(key,type))return;
            employer=key;lot=type;shifts=count;
        }catch(NumberFormatException ignored){/* Old or damaged record: no active job. */}
    }
}
