package com.bore2.game;

/** The opening window from the native calendar and the place a wait was offered. */
final class ActivityOpening {
    static final int ID = 1;
    static final int OPENS = 11;
    static final int CLOSES = 12;
    // Keep aligned with the shared native LIVING_OUTING_COUNT; bridge tests cover all days.
    static final int ACTIVITY_COUNT = 120;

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

    /** A read-only projection of the existing native-route travel transaction. */
    record Arrival(int weekday, int minute, int days, int elapsed, int energyCost,
                   int funds, int energy) {}

    static boolean validEntry(int[] activity) {
        return activity != null && activity.length > CLOSES &&
                activity[ID] >= 0 && activity[ID] < ACTIVITY_COUNT &&
                activity[2] >= 0 && activity[10] > 0 &&
                activity[OPENS] >= 0 && activity[CLOSES] <= 1440 &&
                activity[OPENS] < activity[CLOSES];
    }

    static int contactGain(int[] activity){
        if(!validEntry(activity)||activity.length<14)return 0;
        int gain=activity[13];return gain==3||gain==6?gain:0;
    }

    static Arrival arrival(int weekday, int minute, int blocks, int funds, int energy,
                           int debt, int home, Household household) {
        if (weekday < 0 || weekday > 6 || minute < 0 || minute >= 1440 ||
                blocks < 0 || blocks > 1089 || funds < 0 || funds > LifeRules.LIMIT ||
                energy < 0 || energy > 100 || debt < 0 || household == null) return null;
        int elapsed = LifeRules.travelMinutes(blocks), cost = LifeRules.travelEnergy(blocks);
        if (energy < cost) return null;
        int total = minute + elapsed, days = total / 1440;
        // The real trip does not advance the clock or collect debt when already here.
        int remaining = blocks == 0 ? funds : household.rent(funds, debt, days, home)[0];
        return new Arrival((weekday + days) % 7, total % 1440, days, elapsed, cost, remaining, energy - cost);
    }

    private ActivityOpening() {}
}
