package com.bore2.game;

public final class ResidentAgendaTextTest {
    private static final int HOME=28377585, HOTEL=28312050, CAFE=28443129;

    public static void main(String[] args){
        check(ResidentAgendaText.current(entry(HOTEL,ResidentSchedule.COMMUTE),"a street block").equals(
            "Current routine: On the way somewhere."),"commute copy must not name a waypoint as a destination");
        check(ResidentAgendaText.current(entry(CAFE,ResidentSchedule.WORK),"Perk Up").equals(
            "Current routine: At work at Perk Up."),"working at the cafe has a named workplace");
        check(ResidentAgendaText.next(point(2,720,CAFE,ResidentSchedule.LUNCH),2,"Perk Up").equals(
            "Next routine: Today, 12:00 — Lunch at Perk Up."),"lunch uses a different routine on the same cafe block");
        check(ResidentAgendaText.next(point(3,486,CAFE,ResidentSchedule.WORK),2,"Perk Up").equals(
            "Next routine: Tomorrow, 08:06 — Work at Perk Up."),"next-day forecast uses a 24-hour clock");
        check(ResidentAgendaText.followUp(point(2,792,CAFE,ResidentSchedule.WORK),2,"Perk Up").equals(
            "Today at 13:12, I'll be at work at Perk Up."),"follow-up describes the settled work arrival");
        check(ResidentAgendaText.call(point(3,432,HOME,ResidentSchedule.HOME),2).equals(
            "Next phone opportunity: Tomorrow, 07:12. Calls require being home with enough energy."),
            "next-day availability makes the player's call requirements explicit");
        check(ResidentAgendaText.current(entry(HOME,ResidentSchedule.HOME),"Private residence (497,433)").equals(
            "Current routine: At home."),"current home routine keeps private home coordinates out of the UI");
        check(ResidentAgendaText.followUp(point(2,1266,HOME,ResidentSchedule.HOME),2,"Private residence (497,433)").equals(
            "Today at 21:06, I'll be at home."),"future home routine keeps private home coordinates out of dialogue");
        check(ResidentAgendaText.next(point(2,732,HOTEL,ResidentSchedule.LUNCH),2,null).equals(
            "Next routine: Today, 12:12 — Lunch."),"an actual timed routine can be shown without an unavailable place name");
        check(ResidentAgendaText.current(null,"invented").equals("Current routine unavailable."),"unknown current schedule");
        check(ResidentAgendaText.next(null,2,"invented").equals("Next routine unavailable."),"unknown next routine");
        check(ResidentAgendaText.followUp(null,2,"invented").isEmpty(),"unknown next routine defers to the honest dialogue fallback");
        check(ResidentAgendaText.call(null,2).equals(
            "Next phone opportunity unavailable. Calls require being home with enough energy."),"unknown call opportunity");
        System.out.println("ResidentAgendaText: named routines, phase changes, dates, private locations and unavailable forecasts PASS");
    }

    private static ResidentSchedule.Entry entry(int place,int phase){return new ResidentSchedule.Entry(HOME,place,phase);}
    private static ResidentAgenda.Point point(int day,int minute,int place,int phase){return new ResidentAgenda.Point(day,minute,entry(place,phase));}
    private static void check(boolean condition,String message){if(!condition)throw new AssertionError(message);}
}
