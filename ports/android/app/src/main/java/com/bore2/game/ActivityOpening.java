package com.bore2.game;

/** The opening window from the native calendar and the place a wait was offered. */
final class ActivityOpening {
    static final int ID = 1;
    static final int OPENS = 11;
    static final int CLOSES = 12;

    record At(int seed, int generation, int day, int weekday, int minute, int place, int floor, int cell) {}

    static int waitMinutes(int minute, int[] activity) {
        if (activity == null || activity.length <= CLOSES || minute < 0 || minute >= 1440) return 0;
        int opens = activity[OPENS], closes = activity[CLOSES];
        if (opens < 0 || closes > 1440 || opens >= closes) return 0;
        int remaining = opens - minute;
        return remaining >= 1 && remaining <= 60 ? remaining : 0;
    }

    static boolean confirms(At offered, At current, int id, int elapsed, int[] activity) {
        return offered.equals(current) && elapsed > 0 &&
                waitMinutes(current.minute(), activity) == elapsed && activity[ID] == id;
    }

    private ActivityOpening() {}
}
