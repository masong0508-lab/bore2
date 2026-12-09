package com.bore2.game;

import java.util.ArrayList;
import java.util.List;

import static com.bore2.game.ContactReadiness.LocalAccess.*;

public final class LocalResidentsTest {
    private static final int PLACE = 28443129;

    public static void main(String[] args) {
        List<ResidentSchedule.Entry> schedule = new ArrayList<>();
        for (int id = 1; id <= 11; id++) schedule.add(new ResidentSchedule.Entry(id, PLACE, ResidentSchedule.WORK));
        LocalResidents locals = LocalResidents.select(schedule, PLACE, -1, null, 0);
        check(locals.entries().size() == 11, "floor lost an eligible resident: " + locals.entries().size());
        check(locals.menu().size() == 8 && locals.menu().get(7).home == 8, "menu cap and order");
        check(locals.access(9, false, true) == PRESENT, "adjacent overflow worker may converse");
        check(locals.access(9, true, false) == ABSENT, "Meet station cannot reach a distant overflow worker");
        check(locals.access(8, false, false) == APPROACH_RESIDENT, "listed worker needs approach");
        check(locals.access(8, true, false) == PRESENT, "Meet station reaches a listed worker");

        schedule.set(8, new ResidentSchedule.Entry(9, PLACE, ResidentSchedule.COMMUTE));
        check(LocalResidents.select(schedule, PLACE, -1, null, 0).access(9, false, true) == ABSENT,
            "adjacency cannot revive a commuter");
        schedule.set(8, new ResidentSchedule.Entry(9, PLACE, ResidentSchedule.SLEEP));
        check(LocalResidents.select(schedule, PLACE, -1, null, 0).access(9, false, true) == ABSENT,
            "adjacency cannot revive a sleeper");
        check(LocalResidents.select(schedule, PLACE, -1, null, 1).access(1, false, true) == ABSENT,
            "adjacency cannot cross home floors");

        schedule.set(8, new ResidentSchedule.Entry(9, PLACE, ResidentSchedule.LUNCH));
        locals = LocalResidents.select(schedule, PLACE, 9, null, 0);
        check(locals.priority() == 9 && locals.menu().get(0).home == 9 && locals.menu().get(1).home == 1
            && locals.entries().size() == 11, "READY lunch guest is first and appears once");
        check(LocalResidents.select(schedule, PLACE, 11, null, 0).priority() == -1,
            "READY priority still requires a free guest");
        BuildingPlan tower = BuildingPlan.create(BuildingPlanTest.raw(21, 7, 8, false), 12, 2, true);
        check(tower.floorFor(VenueRules.WORK) == 1 && tower.floorFor(VenueRules.MEAL) == 0,
            "two distinct cafe service floors");
        check(LocalResidents.select(schedule, PLACE, -1, tower, 0).access(1, false, true) == ABSENT,
            "a nearby-looking upstairs worker is absent on the dining floor");
        check(LocalResidents.select(schedule, PLACE, -1, tower, 1).access(1, false, true) == PRESENT,
            "worker on the actual work floor");
        check(LocalResidents.select(schedule, PLACE, 9, tower, 1).priority() == -1,
            "ground floor meetup does not receive priority upstairs");
        check(LocalResidents.select(schedule, PLACE, 9, tower, 0).priority() == 9,
            "ground floor meetup receives priority on its floor");
        check(LocalResidents.select(schedule, PLACE, -1, tower, -1).entries().size() == 11,
            "outside the building floor filtering is disabled");
        check(LocalResidents.select(schedule, PLACE + 1, -1, tower, 0).access(9, false, true) == ABSENT,
            "an adjacent-looking guest elsewhere is absent");
        System.out.println("LocalResidents floor, menu, adjacency and priority checks passed");
    }

    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }
}
