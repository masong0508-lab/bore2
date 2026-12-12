package com.bore2.game;

import java.util.Arrays;
import java.util.function.IntBinaryOperator;

public final class ResidentAgendaTest {
    private static final int SEED=1234, DAY=40, LAST_DAY=1_000_000;
    private static final int HOME=ResidentSchedule.pack(100,100), CAFE=ResidentSchedule.pack(101,101);

    private static void check(boolean ok,String message){
        if(!ok)throw new AssertionError(message);
    }

    private static boolean same(ResidentSchedule.Entry a,ResidentSchedule.Entry b){
        return a!=null&&b!=null&&a.home==b.home&&a.location==b.location&&a.phase==b.phase;
    }

    private static ResidentSchedule.Grid cafeGrid(boolean includeCafe){
        int[] cells=new int[441];
        Arrays.fill(cells,2);
        ResidentScheduleTest.put(cells,100,100,1);
        if(includeCafe)ResidentScheduleTest.put(cells,101,101,21);
        return ResidentSchedule.Grid.create(100,100,10,cells);
    }

    private static void certifiedIntervals(){
        int minutesChecked=0, commuteIntervals=0;
        for(int terrain:new int[]{0,2,3,4}){
            ResidentScheduleCacheTest.Fixture fixture=new ResidentScheduleCacheTest.Fixture(terrain);
            ResidentSchedule.Grid grid=fixture.actual;
            for(int seed:new int[]{0,SEED,-173})for(int weekday=0;weekday<7;weekday++){
                for(int identity:new int[]{fixture.homes[0],fixture.homes[1]}){
                    int residence=fixture.homes[0];
                    ResidentAgenda agenda=new ResidentAgenda(grid,seed,identity,residence,DAY,weekday);
                    for(int from=0;from<1440;){
                        ResidentSchedule.Entry entry=agenda.at(DAY,from);
                        check(entry!=null&&entry.home==identity,"interval retains resident identity");
                        int until=agenda.stableUntil(DAY,from,entry);
                        check(until>from&&until<=1440,"interval has a forward exclusive end");
                        check(until==grid.stableUntil(from,entry),"agenda uses the grid's certification");
                        if(entry.phase==ResidentSchedule.COMMUTE)commuteIntervals++;
                        for(int m=from;m<until;m++){
                            if(!same(entry,grid.locatedAt(seed,identity,residence,weekday,m)))
                                throw new AssertionError("unstable interval: terrain="+terrain+", seed="+seed
                                        +", weekday="+weekday+", from="+from+", until="+until+", minute="+m);
                            minutesChecked++;
                        }
                        from=until;
                    }
                }
            }
        }
        check(minutesChecked==241_920&&commuteIntervals>0,"covers every minute including commutes");
        check(NeighborhoodMotion.nextBoundary(419)==420&&NeighborhoodMotion.nextBoundary(420)==480
                &&NeighborhoodMotion.nextBoundary(1439)==1440,"nominal boundaries strictly advance through day end");
        ResidentAgenda agenda=new ResidentAgenda(cafeGrid(true),SEED,HOME,HOME,DAY,0);
        check(agenda.stableUntil(DAY,481,agenda.at(DAY,481))==486,"commute certification ends at waypoint");
        check(agenda.stableUntil(DAY,492,agenda.at(DAY,492))==540,"settled certification ends at next boundary");
        check(agenda.stableUntil(DAY,492,new ResidentSchedule.Entry(HOME,CAFE,-1))==493,
                "uncertified phase only advances one minute");
        System.out.println("ResidentAgenda interval coverage: "+minutesChecked+" minutes");
    }

    private static void point(ResidentAgenda.Point point,int day,int minute,int phase,int location){
        check(point!=null&&point.day()==day&&point.minute()==minute&&point.entry().home==HOME
                &&point.entry().phase==phase&&point.entry().location==location,
                "expected day "+day+" minute "+minute+" phase "+phase+" location "+location);
    }

    private static void nextSettledChange(){
        ResidentSchedule.Grid grid=cafeGrid(true);
        ResidentAgenda monday=new ResidentAgenda(grid,SEED,HOME,HOME,DAY,0);
        point(monday.next(DAY,450),DAY,492,ResidentSchedule.WORK,CAFE);
        check(monday.at(DAY,487).phase==ResidentSchedule.COMMUTE,"fixture is between commute waypoints");
        point(monday.next(DAY,487),DAY,492,ResidentSchedule.WORK,CAFE);
        point(monday.next(DAY,492),DAY,720,ResidentSchedule.LUNCH,CAFE);
        point(monday.next(DAY,720),DAY,780,ResidentSchedule.WORK,CAFE);

        ResidentAgenda sunday=new ResidentAgenda(grid,SEED,HOME,HOME,DAY,6);
        check(sunday.at(DAY,540).phase==ResidentSchedule.HOME,"Sunday morning is at home");
        check(sunday.at(DAY+1,540).phase==ResidentSchedule.WORK,"Sunday rolls over to Monday work");
        point(sunday.next(DAY,1439),DAY+1,420,ResidentSchedule.HOME,HOME);
        point(sunday.next(DAY+1,420),DAY+1,492,ResidentSchedule.WORK,CAFE);
        check(sunday.next(DAY+1,1439)==null,"forecast ends at tomorrow's midnight");

        ResidentAgenda isolated=new ResidentAgenda(cafeGrid(false),SEED,HOME,HOME,DAY,0);
        point(isolated.next(DAY,450),DAY,1320,ResidentSchedule.SLEEP,HOME);
    }

    private static void unavailableSchedulesAndClockBounds(){
        ResidentSchedule.Grid grid=cafeGrid(true);
        for(ResidentAgenda unavailable:new ResidentAgenda[]{
                new ResidentAgenda(null,SEED,HOME,HOME,DAY,0),
                new ResidentAgenda(grid,SEED,-1,HOME,DAY,0),
                new ResidentAgenda(grid,SEED,ResidentSchedule.pack(1024,0),HOME,DAY,0),
                new ResidentAgenda(grid,SEED,HOME,ResidentSchedule.pack(0,1024),DAY,0),
                new ResidentAgenda(grid,SEED,HOME,CAFE,DAY,0),
                new ResidentAgenda(grid,SEED,HOME,ResidentSchedule.pack(200,200),DAY,0),
                new ResidentAgenda(grid,SEED,HOME,HOME,-1,0),
                new ResidentAgenda(grid,SEED,HOME,HOME,LAST_DAY+1,0),
                new ResidentAgenda(grid,SEED,HOME,HOME,DAY,-1),
                new ResidentAgenda(grid,SEED,HOME,HOME,DAY,7)}){
            check(unavailable.at(DAY,450)==null&&unavailable.next(DAY,450)==null,"unavailable captured schedule");
            check(unavailable.nextPhone(DAY,450,(d,m)->{throw new AssertionError("unavailable schedule checked budget");})==null,
                    "unavailable schedule has no phone prediction");
            check(unavailable.stableUntil(DAY,450,null)==451,"unavailable certification steps one minute");
        }
        ResidentAgenda agenda=new ResidentAgenda(grid,SEED,HOME,HOME,DAY,0);
        check(new ResidentAgenda(grid,SEED,HOME,HOME,-1,0).at(0,450)==null,
                "a valid query day cannot rescue an invalid captured day");
        for(int day:new int[]{-1,DAY-1,DAY+2,Integer.MAX_VALUE}){
            check(agenda.at(day,450)==null&&agenda.next(day,450)==null&&agenda.nextPhone(day,450,(d,m)->m)==null,
                    "query day outside the forecast");
        }
        for(int minute:new int[]{-1,1440,Integer.MAX_VALUE}){
            check(agenda.at(DAY,minute)==null&&agenda.next(DAY,minute)==null&&agenda.nextPhone(DAY,minute,(d,m)->m)==null,
                    "query minute outside the day");
        }
        ResidentAgenda last=new ResidentAgenda(grid,SEED,HOME,HOME,LAST_DAY,0);
        point(last.next(LAST_DAY,419),LAST_DAY,420,ResidentSchedule.HOME,HOME);
        ResidentAgenda penultimate=new ResidentAgenda(grid,SEED,HOME,HOME,LAST_DAY-1,6);
        check(penultimate.at(LAST_DAY,540).phase==ResidentSchedule.WORK,"last supported day can be forecast tomorrow");
        check(last.at(LAST_DAY,1439).phase==ResidentSchedule.SLEEP&&last.next(LAST_DAY,1439)==null,
                "last supported day remains readable without rolling further");
        check(last.at(LAST_DAY+1,0)==null&&last.nextPhone(LAST_DAY,1439,(d,m)->m)==null,
                "forecast cannot extend past the last supported day");
    }

    private static MobileContacts contacts(int affinity,int day,int count,int minute){
        MobileContacts contacts=new MobileContacts();
        contacts.load(HOME+","+affinity+","+day+","+count+","+minute+",2");
        return contacts;
    }

    private static IntBinaryOperator phoneBudget(MobileContacts contacts){
        return (day,minute)->contacts.conversationBudget(HOME,day,minute,true).minute();
    }

    private static void phoneIntersectsScheduleAndBudget(){
        ResidentAgenda agenda=new ResidentAgenda(cafeGrid(true),SEED,HOME,HOME,DAY,0);
        MobileContacts cooling=contacts(20,DAY,1,449);
        String before=cooling.save();
        point(agenda.nextPhone(DAY,450,phoneBudget(cooling)),DAY,479,ResidentSchedule.HOME,HOME);
        check(before.equals(cooling.save()),"forecast leaves contact history untouched");
        point(agenda.nextPhone(DAY,450,phoneBudget(contacts(20,DAY,1,450))),DAY,720,ResidentSchedule.LUNCH,CAFE);
        point(agenda.nextPhone(DAY,730,phoneBudget(cooling)),DAY,730,ResidentSchedule.LUNCH,CAFE);
        point(agenda.nextPhone(DAY,800,phoneBudget(cooling)),DAY,1020,ResidentSchedule.LEISURE,CAFE);
        point(agenda.nextPhone(DAY,450,phoneBudget(contacts(20,DAY,3,449))),DAY+1,420,ResidentSchedule.HOME,HOME);
        point(agenda.nextPhone(DAY,450,phoneBudget(contacts(20,DAY+1,1,420))),DAY+1,450,ResidentSchedule.HOME,HOME);
        check(agenda.nextPhone(DAY,450,phoneBudget(contacts(20,DAY+2,1,420)))==null,"future history blocks both days");
        check(agenda.nextPhone(DAY,450,phoneBudget(contacts(2,DAY,1,420)))==null,"low affinity blocks a phone forecast");

        MobileContacts full=new MobileContacts();
        StringBuilder entries=new StringBuilder();
        for(int x=0;x<64;x++){
            if(x>0)entries.append(';');
            entries.append(ResidentSchedule.pack(x,100)).append(",20,40,1,420,-1");
        }
        full.load(entries.toString());
        check(agenda.nextPhone(DAY,450,(d,m)->full.nextConversationMinute(HOME,d,m))==null,
                "full contact book leaves no budget for another resident");
        check(entries.toString().equals(full.save()),"forecast leaves a full contact book untouched");

        check(agenda.nextPhone(DAY,450,null)==null,"missing budget yields no forecast");
        for(IntBinaryOperator malformed:new IntBinaryOperator[]{(d,m)->m-1,(d,m)->1440,(d,m)->Integer.MAX_VALUE}){
            check(agenda.nextPhone(DAY,450,malformed)==null,"malformed budget yields no forecast");
        }
    }

    private static void waitingForACall(){
        ResidentAgenda agenda=new ResidentAgenda(cafeGrid(true),SEED,HOME,HOME,DAY,0);
        MobileContacts cooling=contacts(20,DAY,1,449);
        String before=cooling.save();
        var budget=phoneBudget(cooling);
        var free=agenda.nextPhone(DAY,450,budget);
        check(ResidentAgenda.phoneWait(free,DAY,450,2,50,null)==29,"exact minute cooldown clears");
        var lunch=agenda.nextPhone(DAY,660,budget);
        check(ResidentAgenda.phoneWait(lunch,DAY,660,3,50,null)==60,"lunch wait includes the hour boundary");
        check(ResidentAgenda.phoneWait(lunch,DAY,659,80,50,null)==0,"no long skips");
        check(ResidentAgenda.phoneWait(lunch,DAY,719,3,1,null)==1,"just enough energy after waiting one minute");
        check(ResidentAgenda.phoneWait(lunch,DAY,719,2,50,null)==0,"would be too tired when lunch begins");
        check(ResidentAgenda.phoneWait(lunch,DAY,720,80,50,null)==0,"call now instead");
        check(ResidentAgenda.phoneWait(null,DAY,660,80,50,null)==0,"no invented opening");
        var tomorrow=agenda.nextPhone(DAY,450,phoneBudget(contacts(20,DAY,3,449)));
        check(ResidentAgenda.phoneWait(tomorrow,DAY,450,80,50,null)==0,"no midnight skip");
        var appointment=MeetupPlan.load("1,1234,"+HOME+","+CAFE+","+DAY+",705",SEED,DAY,660,k->25,k->21);
        check(appointment!=null&&ResidentAgenda.phoneWait(lunch,DAY,660,80,50,appointment)==0,
                "a planned meetup takes priority");
        check(before.equals(cooling.save()),"waiting preview leaves relationship history unchanged");
    }

    private static void gridMeetupsMatchPointQueries(){
        ResidentScheduleCacheTest.Fixture fixture=new ResidentScheduleCacheTest.Fixture(2);
        ResidentSchedule.Grid grid=fixture.actual;
        for(int seed:new int[]{0,SEED,-173})for(int weekday=0;weekday<7;weekday++){
            for(int home:new int[]{fixture.homes[0],fixture.homes[1]}){
                ResidentAgenda agenda=new ResidentAgenda(grid,seed,home,fixture.homes[0],DAY,weekday);
                for(int minute:new int[]{419,719,960,1300}){
                    MeetupIntervalTest.compare(home,DAY,minute,agenda,agenda::at,k->grid.lot(ResidentSchedule.x(k),ResidentSchedule.y(k)),seed);
                }
            }
        }
    }

    public static void main(String[] args){
        certifiedIntervals();
        nextSettledChange();
        unavailableSchedulesAndClockBounds();
        phoneIntersectsScheduleAndBudget();
        waitingForACall();
        gridMeetupsMatchPointQueries();
        System.out.println("ResidentAgenda: exact intervals, settled changes, clock bounds, phone budget and grid meetups PASS");
    }
}
