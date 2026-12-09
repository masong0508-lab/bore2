package com.bore2.game;

import java.util.Locale;

/** Presentation for settled resident routines and possible call starts. */
final class ResidentAgendaText {
    private static final String CALL_REQUIREMENTS=" Calls require being home with enough energy.";

    private ResidentAgendaText(){}

    static String current(ResidentSchedule.Entry entry,String place){
        if(entry==null)return "Current routine unavailable.";
        String routine=switch(entry.phase){
            case ResidentSchedule.HOME -> "At home";
            case ResidentSchedule.WORK -> "At work"+at(place);
            case ResidentSchedule.LUNCH -> "Having lunch"+at(place);
            case ResidentSchedule.LEISURE -> "Enjoying free time"+at(place);
            case ResidentSchedule.SLEEP -> "Resting";
            case ResidentSchedule.COMMUTE -> "On the way somewhere";
            default -> "";
        };
        return routine.isEmpty()?"Current routine unavailable.":"Current routine: "+routine+".";
    }

    static String next(ResidentAgenda.Point point,int today,String place){
        if(point==null)return "Next routine unavailable.";
        String routine=switch(point.entry().phase){
            case ResidentSchedule.HOME -> "At home";
            case ResidentSchedule.WORK -> "Work"+at(place);
            case ResidentSchedule.LUNCH -> "Lunch"+at(place);
            case ResidentSchedule.LEISURE -> "Free time"+at(place);
            case ResidentSchedule.SLEEP -> "Rest";
            default -> "";
        };
        return routine.isEmpty()?"Next routine unavailable.":"Next routine: "+date(point,today)+", "+clock(point)+" — "+routine+".";
    }

    static String followUp(ResidentAgenda.Point point,int today,String place){
        if(point==null)return "";
        String plan=switch(point.entry().phase){
            case ResidentSchedule.HOME -> "be at home";
            case ResidentSchedule.WORK -> "be at work"+at(place);
            case ResidentSchedule.LUNCH -> "have lunch"+at(place);
            case ResidentSchedule.LEISURE -> "have some free time"+at(place);
            case ResidentSchedule.SLEEP -> "get some rest";
            default -> "";
        };
        return plan.isEmpty()?"":date(point,today)+" at "+clock(point)+", I'll "+plan+".";
    }

    static String call(ResidentAgenda.Point point,int today){
        String opportunity=point==null?" unavailable":": "+date(point,today)+", "+clock(point);
        return "Next phone opportunity"+opportunity+"."+CALL_REQUIREMENTS;
    }

    private static String date(ResidentAgenda.Point point,int today){return point.day()==today?"Today":"Tomorrow";}
    private static String clock(ResidentAgenda.Point point){return String.format(Locale.US,"%02d:%02d",point.minute()/60,point.minute()%60);}
    private static String at(String place){return place==null||place.trim().isEmpty()?"":" at "+place.trim();}
}
