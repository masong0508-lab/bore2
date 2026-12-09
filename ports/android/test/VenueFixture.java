package com.bore2.game;

import java.io.File;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.Locale;
import java.util.Scanner;
import java.util.StringJoiner;
import java.util.stream.IntStream;

/** Generate room and schedule evidence from the same classes as the installed app. */
public final class VenueFixture {
    private static final int RADIUS = 10;

    private record Venue(int x, int y, int[] tiles, int[] raw, BuildingPlan building,
                         ResidentSchedule.Grid grid) {
        ArrayList<ResidentSchedule.Entry> present(int seed, int day, int minute) {
            return grid.snapshot(seed, x, y, 0, day, minute, -1, -1);
        }
    }

    private static int[] ints(Scanner input, int fields) {
        int[] row = new int[fields];
        for (int i = 0; i < fields; i++) row[i] = (int) input.nextLong();
        return row;
    }

    private static Venue readVenue(Scanner input, int seed) {
        int x = input.nextInt(), y = input.nextInt(), levels = input.nextInt();
        int[] tiles = ints(input, (2 * RADIUS + 1) * (2 * RADIUS + 1));
        int[] raw = ints(input, InteriorPlan.N + 3);
        BuildingPlan building = BuildingPlan.create(raw, seed ^ LifeRules.pack(x, y), levels, true);
        ResidentSchedule.Grid grid = ResidentSchedule.Grid.create(x, y, RADIUS, tiles);
        if (building == null || grid == null) throw new IllegalStateException("Invalid generated venue");
        return new Venue(x, y, tiles, raw, building, grid);
    }

    private static int[][] stations(InteriorPlan floor) {
        int[][] cells = new int[floor.actionCount()][4];
        for (int slot = 0; slot < cells.length; slot++) {
            for (int direction = 0; direction < 4; direction++) {
                int cell = InteriorPlan.neighbor(floor.objects[slot], direction);
                cells[slot][direction] = floor.canUse(cell, slot) ? cell : -1;
            }
        }
        return cells;
    }

    private static String geometry(InteriorPlan floor) {
        int[] walkable = IntStream.range(0, InteriorPlan.N).filter(floor::walkable).toArray();
        int[] objects = Arrays.copyOf(floor.objects, floor.actionCount());
        int[] actions = IntStream.range(0, floor.actionCount()).map(floor::actionAt).toArray();
        return String.format(Locale.ROOT,
            "{\"entry\":%d,\"walkable\":%s,\"walls\":%s,\"objects\":%s,\"actions\":%s,\"stations\":%s}",
            floor.entry, Arrays.toString(walkable), Arrays.toString(floor.walls),
            Arrays.toString(objects), Arrays.toString(actions), Arrays.deepToString(stations(floor)));
    }

    private static String service(InteriorPlan floor, int slot, int[] route) {
        if (slot < 0 || route == null) throw new IllegalStateException("Missing generated station route");
        return String.format(Locale.ROOT, "{\"object\":%d,\"use_cells\":%s,\"route\":%s}",
            floor.objects[slot], Arrays.toString(stations(floor)[slot]), Arrays.toString(route));
    }

    private static String schedule(Venue venue, int seed, int day, int... minutes) {
        StringJoiner values = new StringJoiner(",", "{", "}");
        for (int minute : minutes) {
            int[][] entries = venue.present(seed, day, minute).stream()
                .map(entry -> new int[]{entry.home, entry.location, entry.phase}).toArray(int[][]::new);
            values.add("\"" + minute + "\":" + Arrays.deepToString(entries));
        }
        return values.toString();
    }

    private static int[] ids(List<ResidentSchedule.Entry> entries) {
        return entries.stream().mapToInt(entry -> entry.home).toArray();
    }

    private static IndoorCrowd crowd(Venue venue, int player, int[] people) {
        InteriorPlan floor = venue.building.floor(0);
        int preferred = floor.objects[floor.slotFor(VenueRules.MEET)];
        boolean[] walkable = new boolean[InteriorPlan.N];
        for (int i = 0; i < walkable.length; i++) walkable[i] = floor.walkable(i);
        return IndoorCrowd.create(walkable, floor.walls, stations(floor), floor.entry,
            venue.building.landing, player, people, preferred);
    }

    private static String seats(IndoorCrowd crowd) {
        int[][] seats = new int[crowd.size()][2];
        for (int i = 0; i < seats.length; i++) {
            seats[i][0] = crowd.id(i);
            seats[i][1] = crowd.cell(i);
        }
        return Arrays.deepToString(seats);
    }

    private static String hotel(Venue venue, int seed, int[][] activityRows) {
        BuildingPlan building = venue.building;
        InteriorPlan ground = building.floor(0), upper = building.floor(1);
        int groundMeet = ground.slotFor(VenueRules.MEET), upperMeet = upper.slotFor(VenueRules.MEET);
        int activity = upper.slotFor(VenueRules.ACTIVITY);
        IndoorCrowd locals = crowd(venue, ground.entry, ids(venue.present(seed, 2, 732)));
        return String.format(Locale.ROOT, """
            {"x":%d,"y":%d,"lot":%d,"levels":%d,"landing":%d,"tile_window":%s,"raw_interior":%s,
             "ground":%s,"upper":%s,"stair_route":%s,"meet_floor":%d,"activity_floor":%d,"meal_floor":%d,
             "ground_meet":%s,"upper_meet":%s,"activity":%s,"activity_rows":%s,"ground_people":%s,
             "schedule":%s}
            """, venue.x, venue.y, ground.lot, building.count(), building.landing,
            Arrays.toString(venue.tiles), Arrays.toString(venue.raw), geometry(ground), geometry(upper),
            Arrays.toString(ground.route(ground.entry, building.landing)), building.floorFor(VenueRules.MEET),
            building.floorFor(VenueRules.ACTIVITY), building.floorFor(VenueRules.MEAL),
            service(ground, groundMeet, locals.routeToAny(ground.entry, stations(ground)[groundMeet])),
            service(upper, upperMeet, upper.routeToObject(building.landing, upperMeet)),
            service(upper, activity, upper.routeToObject(building.landing, activity)),
            Arrays.deepToString(activityRows), seats(locals), schedule(venue, seed, 2, 732, 734, 735, 777, 780));
    }

    private static String cafe(Venue venue, int seed, int player, int talkTarget) {
        InteriorPlan floor = venue.building.floor(0);
        int seat = floor.slotFor(VenueRules.WAIT);
        int place = LifeRules.pack(venue.x, venue.y);
        LocalResidents beforeFloor = LocalResidents.select(venue.present(seed, 0, 486), place, -1, venue.building, 0);
        LocalResidents afterFloor = LocalResidents.select(venue.present(seed, 0, 546), place, -1, venue.building, 0);
        int[] before = ids(beforeFloor.entries()), after = ids(afterFloor.entries());
        IndoorCrowd people = crowd(venue, player, before);
        String startingSeats = seats(people);
        people.reconcile(player, floor.entry, venue.building.landing, stations(floor), after,
            floor.objects[floor.slotFor(VenueRules.MEET)], -1, null);
        String overflow = "";
        if (talkTarget >= 0) {
            int[] route = people.routeToPerson(player, talkTarget);
            int arrival = route == null || route.length == 0 ? player : route[route.length - 1];
            boolean adjacent = route != null && people.adjacent(arrival, talkTarget);
            ContactReadiness.LocalAccess direct = afterFloor.access(talkTarget, false, adjacent);
            boolean canTalk = ContactReadiness.evaluate(false, false, direct, null,
                new MobileContacts().conversationBudget(talkTarget, 0, 546, false), 92).ready();
            overflow = String.format(Locale.ROOT,
                ",\"menu\":%s,\"floor_ids\":%s,\"adjacent_talk\":%b,\"distant_access\":\"%s\"",
                Arrays.toString(ids(afterFloor.menu())), Arrays.toString(after), canTalk,
                afterFloor.access(talkTarget, true, false));
        }
        return String.format(Locale.ROOT, """
            {"x":%d,"y":%d,"lot":%d,"levels":%d,"landing":%d,"player":%d,"tile_window":%s,"raw_interior":%s,
             "ground":%s,"seat":%s,"schedule":%s,"before":%s,"reconciled":%s,"recreated":%s%s}
            """, venue.x, venue.y, floor.lot, venue.building.count(), venue.building.landing, player,
            Arrays.toString(venue.tiles), Arrays.toString(venue.raw), geometry(floor),
            service(floor, seat, floor.routeToObject(player, seat)), schedule(venue, seed, 0, 486, 546),
            startingSeats, seats(people), seats(crowd(venue, player, after)), overflow);
    }

    public static void main(String[] args) throws Exception {
        try (Scanner input = new Scanner(new File(args[0]), "UTF-8")) {
            int seed = input.nextInt(), generation = input.nextInt();
            int[] capital = ints(input, 2);
            Venue hotel = readVenue(input, seed), cafe = readVenue(input, seed), overflow = readVenue(input, seed);
            int[][] activity = {ints(input, 14), ints(input, 14)};
            if (input.hasNext()) throw new IllegalStateException("Unexpected native fixture data");
            System.out.printf(Locale.ROOT, "{\"seed\":%d,\"generation\":%d,\"capital\":%s,\"hotel\":%s,\"cafe\":%s,\"overflow\":%s}%n",
                seed, generation, Arrays.toString(capital), hotel(hotel, seed, activity), cafe(cafe, seed, 209, -1), cafe(overflow, seed, 227, 28443128));
        }
    }
}
