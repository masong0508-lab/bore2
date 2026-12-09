package com.bore2.game;

import java.util.ArrayList;
import java.util.List;

/** Current floor membership in presentation order. Only the Meet locals menu is capped. */
record LocalResidents(List<ResidentSchedule.Entry> entries, int priority) {
    private static final int MENU_LIMIT = 8;

    static LocalResidents select(List<ResidentSchedule.Entry> present, int place, int readyContact,
                                 BuildingPlan building, int currentFloor) {
        List<ResidentSchedule.Entry> entries = new ArrayList<>();
        int priority = -1;
        for (ResidentSchedule.Entry person : present) {
            if (person.location != place || person.phase == ResidentSchedule.SLEEP ||
                person.phase == ResidentSchedule.COMMUTE) continue;
            boolean planned = person.home == readyContact;
            if (currentFloor >= 0 && floorFor(person, planned, building) != currentFloor) continue;
            if (planned && MeetupPlan.available(person, readyContact, place)) {
                priority = readyContact;
                entries.add(0, person);
            } else {
                entries.add(person);
            }
        }
        return new LocalResidents(entries, priority);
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
