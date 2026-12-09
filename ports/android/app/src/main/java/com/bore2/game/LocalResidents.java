package com.bore2.game;

import java.util.ArrayList;
import java.util.List;

/** Current floor membership in presentation order. Only the Meet locals menu is capped. */
record LocalResidents(List<ResidentSchedule.Entry> entries, int priority) {
    private static final int MENU_LIMIT = 8;

    enum MeetupAccess { ENTER, APPROACH, READY, UNAVAILABLE }

    static boolean readyAppointment(MeetupPlan plan, ResidentSchedule.Entry person, int place, int day, int minute) {
        return plan != null && person != null && plan.completeAt(person.home, place, day, minute) &&
            MeetupPlan.available(person, plan.contact, place);
    }

    static MeetupAccess meetupAccess(MeetupPlan plan, ResidentSchedule.Entry person, int place, int day, int minute,
                                     int lot, boolean indoors, boolean atStation, boolean adjacent) {
        if (!readyAppointment(plan, person, place, day, minute)) return MeetupAccess.UNAVAILABLE;
        if (!VenueRules.has(lot, VenueRules.MEET)) return MeetupAccess.READY;
        if (!indoors) return MeetupAccess.ENTER;
        return atStation || adjacent ? MeetupAccess.READY : MeetupAccess.APPROACH;
    }

    static LocalResidents select(List<ResidentSchedule.Entry> present, int place, MeetupPlan plan, int day, int minute,
                                 BuildingPlan building, int currentFloor) {
        List<ResidentSchedule.Entry> entries = new ArrayList<>();
        int priority = -1;
        for (ResidentSchedule.Entry person : present) {
            if (person.location != place || person.phase == ResidentSchedule.SLEEP ||
                person.phase == ResidentSchedule.COMMUTE) continue;
            boolean planned = readyAppointment(plan, person, place, day, minute);
            if (currentFloor >= 0 && floorFor(person, planned, building) != currentFloor) continue;
            if (planned) {
                priority = person.home;
                entries.add(0, person);
            } else {
                entries.add(person);
            }
        }
        return new LocalResidents(entries, priority);
    }

    int venueRole(ResidentSchedule.Entry person, boolean hasActivity) {
        if (person.home == priority) return VenueRules.MEET;
        if (person.phase == ResidentSchedule.WORK) return VenueRules.WORK;
        if (person.phase == ResidentSchedule.LUNCH) return VenueRules.MEAL;
        return hasActivity ? VenueRules.ACTIVITY : VenueRules.MEET;
    }

    private static int floorFor(ResidentSchedule.Entry person, boolean planned, BuildingPlan building) {
        if (building == null || !building.floor(0).commercial) return 0;
        int service = VenueRules.MEET;
        if (!planned && person.phase == ResidentSchedule.WORK) service = VenueRules.WORK;
        if (!planned && person.phase == ResidentSchedule.LUNCH) service = VenueRules.MEAL;
        int floor = building.floorFor(service);
        return floor >= 0 ? floor : Math.max(0, building.floorFor(VenueRules.MEET));
    }

    List<ResidentSchedule.Entry> menu() {
        return entries.subList(0, Math.min(entries.size(), MENU_LIMIT));
    }

    ContactReadiness.LocalAccess access(int key, boolean canUseMenu, boolean adjacent) {
        for (int i = 0; i < entries.size(); i++) {
            if (entries.get(i).home != key) continue;
            if (adjacent) return ContactReadiness.LocalAccess.PRESENT;
            if (i >= MENU_LIMIT) return ContactReadiness.LocalAccess.ABSENT;
            return canUseMenu ? ContactReadiness.LocalAccess.PRESENT : ContactReadiness.LocalAccess.APPROACH_RESIDENT;
        }
        return ContactReadiness.LocalAccess.ABSENT;
    }
}
