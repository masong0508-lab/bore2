package com.bore2.game;

import java.io.File;
import java.util.Arrays;
import java.util.Locale;
import java.util.Scanner;
import java.util.stream.Collectors;

/** Resolve the native-generated rental, contact schedules, appointment and occupied room route. */
public final class AgendaFixture {
    private record Place(int x, int y, int[] route, String name) {
        static Place read(Scanner in) {
            int fromX = in.nextInt(), fromY = in.nextInt(), x = in.nextInt(), y = in.nextInt();
            int[] route = new int[in.nextInt()];
            for (int i = 0; i < route.length; i++) route[i] = in.nextInt();
            if (!LifeRules.validRoute(fromX, fromY, x, y, route)) throw new AssertionError("Invalid native route");
            in.nextLine();
            String name = in.nextLine().split(" \\| ", 2)[0];
            if (!name.matches("[A-Z0-9 ']+")) throw new AssertionError("Unexpected venue name " + name);
            return new Place(x, y, route, name);
        }

        String json() {
            return String.format(Locale.ROOT, "{\"x\":%d,\"y\":%d,\"name\":\"%s\",\"route\":%s}",
                x, y, name, Arrays.toString(route));
        }
    }

    private static String resident(int seed, int key, int day, ResidentAgenda agenda, int... minutes) {
        MobileContacts.Resident r = new MobileContacts.Resident(seed, key);
        int[][] rows = new int[minutes.length][];
        for (int i = 0; i < minutes.length; i++) {
            int t = minutes[i];
            ResidentSchedule.Entry person = agenda.at(day, t);
            rows[i] = new int[]{t, person.home, person.location, person.phase, agenda.stableUntil(day, t, person)};
        }
        return String.format(Locale.ROOT, "{\"id\":%d,\"name\":\"%s\",\"trait\":\"%s\",\"schedule\":%s}",
            key, r.name, MobileContacts.TRAITS[r.trait], Arrays.deepToString(rows));
    }

    public static void main(String[] args) throws Exception {
        try (Scanner input = new Scanner(new File(args[0]), "UTF-8")) {
            int seed = input.nextInt(), generation = input.nextInt(), capitalX = input.nextInt(), capitalY = input.nextInt();
            VenueFixture.Venue inn = VenueFixture.readVenue(input, seed), cafe = VenueFixture.readVenue(input, seed),
                overflow = VenueFixture.readVenue(input, seed);
            Place lunch = Place.read(input), work = Place.read(input), miloCafe = Place.read(input), cleoCafe = Place.read(input);
            if (input.hasNext()) throw new AssertionError("Extra native data");
            int wes = 28377585, milo = 28443128, cleo = 27394542;
            ResidentAgenda wed = new ResidentAgenda(inn.grid(), seed, wes, wes, 2, 2);
            ResidentAgenda mon = new ResidentAgenda(overflow.grid(), seed, milo, milo, 0, 0);
            ResidentAgenda sat = new ResidentAgenda(cafe.grid(), seed, cleo, cleo, 5, 5);
            int place = LifeRules.pack(cafe.x(), cafe.y());
            MobileContacts contacts = new MobileContacts();
            contacts.load("27394542,40,5,1,920,3");
            MeetupPlan plan = MeetupPlan.find(cleo, contacts.affinity(cleo), 5, 1000, sat,
                k -> cafe.grid().lot(LifeRules.x(k), LifeRules.y(k)),
                k -> k == place ? LifeRules.travelMinutes(cleoCafe.route.length) : -1,
                (day, minute) -> contacts.nextConversationMinute(cleo, day, minute));
            if (plan == null) throw new AssertionError("No generated cafe appointment");
            LocalResidents locals = LocalResidents.select(cafe.present(seed, 5, plan.start), place, plan, 5, plan.start, cafe.building(), 0);
            int[] people = locals.entries().stream().mapToInt(e -> e.home).toArray();
            InteriorPlan floor = cafe.building().floor(0);
            int slot = floor.slotFor(VenueRules.MEET);
            IndoorCrowd crowd = VenueFixture.crowd(cafe, floor.entry, people);
            int[] route = crowd.routeToAny(floor.entry, VenueFixture.stations(floor)[slot]);
            int[] clear = java.util.stream.IntStream.range(0,InteriorPlan.N).filter(crowd::clear).toArray();
            String collision = String.format(Locale.ROOT,"{\"clear\":%s,\"walls\":%s}",
                Arrays.toString(clear),Arrays.toString(floor.walls));
            String saveKeys = Arrays.stream(LifeBackup.keys()).map(k -> "\"" + k + "\"").collect(Collectors.joining(","));
            System.out.printf(Locale.ROOT, """
                {"seed":%d,"generation":%d,"capital":[%d,%d],"rental":[497,432,%d],
                 "lunch":%s,"work":%s,"milo_cafe":%s,"cleo_cafe":%s,
                 "wes":%s,"milo":%s,"cleo":%s,
                 "plan":"%s","lot":%d,"entry":%d,"floor":%d,"menu_first":%d,"station":%s,"station_collision":%s,"save_keys":[%s]}
                """, seed, generation, capitalX, capitalY, inn.grid().lot(497, 432),
                lunch.json(), work.json(), miloCafe.json(), cleoCafe.json(),
                resident(seed, wes, 2, wed, 717, 720, 726, 732, 760, 779, 780, 786, 790, 792),
                resident(seed, milo, 0, mon, 719, 720, 779, 780), resident(seed, cleo, 5, sat, 1005, 1035, 1065),
                plan.save(seed), floor.lot, floor.entry, cafe.building().floorFor(VenueRules.MEET),
                locals.menu().get(0).home, VenueFixture.service(floor, slot, route), collision, saveKeys);
        }
    }
}
