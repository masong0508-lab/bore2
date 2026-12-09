package com.bore2.game;

import java.nio.file.Path;
import java.util.Arrays;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Scanner;
import java.util.stream.Collectors;

/** Dale's generated household, real schedule and portable saves for the APK Wait regression. */
public final class CareFixture {
    private static final int SEED = 1234, HOME = 27787755, MEMBER = 27656683, WED = 2;
    private static final String PREFIX = "1," + SEED + "," + HOME + "," + MEMBER + ",";

    private static void require(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }

    private static String json(Object value) {
        if (value instanceof Map<?, ?> map)
            return map.entrySet().stream().map(e -> json(e.getKey()) + ":" + json(e.getValue()))
                .collect(Collectors.joining(",", "{", "}"));
        if (value instanceof String s) return "\"" + s.replace("\\", "\\\\").replace("\"", "\\\"") + "\"";
        if (value instanceof int[] row) return Arrays.toString(row);
        if (value instanceof int[][] rows) return Arrays.deepToString(rows);
        if (value instanceof Number || value instanceof Boolean) return value.toString();
        throw new IllegalArgumentException("Unsupported fixture value " + value);
    }

    private static int[] readInts(Scanner in, int count) {
        int[] row = new int[count];
        for (int i = 0; i < count; i++) row[i] = (int)in.nextLong();
        return row;
    }

    private static Map<String, Object> outside(BuildingPlan building, String household) {
        Map<String, Object> save = new LinkedHashMap<>();
        for (String key : LifeBackup.keys()) save.put(key, 0);
        for (String key : List.of("jobKey", "jobLot", "lastShiftDay", "insideLot", "insideX", "insideY",
                                  "roomCell", "roomFloor")) save.put(key, -1);
        for (String key : List.of("insideHome", "insideVenue", "view3d", "weekend", "crowdMotion")) save.put(key, false);
        for (String key : List.of("lifeX", "homeX", "x")) save.put(key, 491);
        for (String key : List.of("lifeY", "homeY", "y")) save.put(key, 424);
        save.put("tileX", 491 * 18 + 2);
        save.put("tileY", 424 * 18 + 2);
        save.put("radius", 8);
        save.put("day", WED);
        save.put("lifeDay", WED);
        save.put("seed", SEED);
        save.put("worldGeneration", 9);
        save.put("avatarStyle", AvatarStyle.defaults().encode());
        save.put("avatarName", "Bore");
        save.put("upgradeHome", HOME);
        save.put("roommate", MEMBER);
        save.put("household", household);
        save.put("contacts", MEMBER + ",60,0,1,0,3");
        save.put("meetup", "");
        save.put("career", "");
        save.put("homeDecor", HomeDecor.create(building, SEED, HOME, "").save());
        save.put("funds", 317);
        save.put("supplyStock", 5);
        save.put("energy", 100);
        save.put("food", 100);
        save.put("fun", 70);
        save.put("social", 70);
        return save;
    }

    private static void series(Map<String, Object> states, Map<String, Object> baseline,
                               HomeCareSchedule schedule, String name, int start, String suffix, int... ends)
            throws Exception {
        Map<String, Object> save = new LinkedHashMap<>(baseline);
        HomeCare care = new HomeCare();
        care.load(PREFIX + suffix, SEED, HOME, MEMBER);
        require(care.save(SEED, HOME, MEMBER).equals(PREFIX + suffix), "care load " + name);
        int minute = start;
        for (int end : ends) {
            int elapsed = end - minute;
            int[] needs = LifeRules.waitNeeds(minute, elapsed, (int)save.get("energy"), (int)save.get("food"));
            if (elapsed > 0) {
                save.put("energy", needs[0]);
                save.put("food", needs[1]);
                save.put("fun", LifeRules.needAfterTime((int)save.get("fun"), minute, elapsed, LifeRules.FUN_DECAY_MINUTES));
                save.put("social", LifeRules.needAfterTime((int)save.get("social"), minute, elapsed, LifeRules.SOCIAL_DECAY_MINUTES));
                care.advance(WED, minute, elapsed, true, true, 10, schedule);
            }
            save.put("minute", end);
            save.put("homeDirt", care.dirt());
            save.put("homeCare", care.save(SEED, HOME, MEMBER));
            Map<String, Object> portable = LifeBackup.decode(LifeBackup.encode(save));
            require(save.size() == 60 && save.equals(portable), "complete typed portable save");
            states.put(name + "-" + end, portable);
            minute = end;
        }
    }

    private static String effect(HomeCareSchedule schedule, int day, int minute, int elapsed, String suffix) {
        HomeCare care = new HomeCare();
        care.load(PREFIX + suffix, SEED, HOME, MEMBER);
        care.advance(day, minute, elapsed, true, true, 10, schedule);
        return care.save(SEED, HOME, MEMBER);
    }

    private static Map<String, Object> fixture(Scanner in) throws Exception {
        while (in.hasNextInt()) {
            int seed = in.nextInt(), gen = in.nextInt(), x = in.nextInt(), y = in.nextInt();
            int member = in.nextInt(), floors = in.nextInt(), steps = in.nextInt();
            require(steps > 0 && steps <= 1089, "real native route length");
            int[] route = readInts(in, steps), cells = readInts(in, 441), raw = readInts(in, InteriorPlan.N + 3);
            int home = LifeRules.pack(x, y);
            if (home != HOME || member != MEMBER) continue;
            ResidentSchedule.Grid grid = ResidentSchedule.Grid.create(x, y, 10, cells);
            BuildingPlan building = BuildingPlan.create(raw, seed ^ home, floors, false);
            require(grid != null && building != null && seed == SEED && gen == 9, "Dale world and building");
            require(LifeRules.isHome(grid.lot(x, y)) && LifeRules.isHome(grid.lot(LifeRules.x(member), LifeRules.y(member)))
                    && LifeRules.validRoute(x, y, LifeRules.x(member), LifeRules.y(member), route), "two real residences and route");
            Household household = new Household();
            household.load("1," + seed + "," + home + "," + member, seed, home, 60, true);
            require(household.member() == member, "leased household accepted");
            MobileContacts.Resident resident = new MobileContacts.Resident(seed, member);
            Map<String, Object> f = new LinkedHashMap<>();
            f.putAll(Map.of("seed", seed, "generation", gen, "home", home, "member", member, "entry", building.floor(0).entry,
                            "lot", building.floor(0).lot, "floors", building.count(), "route", route, "name", resident.name));
            f.put("trait", MobileContacts.TRAITS[resident.trait]);
            f.put("household", household.save(seed));
            int[] minutes = {719, 738, 741, 755, 756, 779, 780, 786, 1257, 1260, 1271, 1272};
            int[][] schedule = new int[minutes.length][4];
            for (int i = 0; i < minutes.length; i++) {
                int t = minutes[i];
                ResidentSchedule.Entry e = grid.locatedAt(seed, member, home, WED, t);
                require(e != null && e.home == MEMBER, "resident identity at " + t);
                schedule[i] = new int[]{t, e.location, e.phase, grid.stableUntil(t, e)};
            }
            f.put("schedule", schedule);
            HomeCareSchedule adapter = new HomeCareSchedule(grid, seed, member, home);
            Map<String, Object> states = new LinkedHashMap<>(), baseline = outside(building, household.save(seed));
            series(states, baseline, adapter, "lunch", 726, "33,92,10,0,0,0", 726, 741, 756, 786);
            series(states, baseline, adapter, "long", 726, "33,92,10,0,0,0", 786);
            series(states, baseline, adapter, "dirty", 726, "33,100,100,0,0,0", 726, 741, 756, 786);
            series(states, baseline, adapter, "home", 1257, "30,100,10,0,0,0", 1257, 1272);
            series(states, baseline, adapter, "healthy", 1257, "6,100,100,0,0,0", 1257, 1272);
            f.put("states", states);
            f.put("effects", Map.of("historical", effect(adapter, WED, 719, 61, "30,100,26,0,0,0"),
                "critical-meal", effect(adapter, 5, 525, 15, "30,15,26,0,0,0"),
                "exhausted-rest", effect(adapter, 5, 525, 15, "30,15,40,0,0,0"),
                "neat-clean", effect(adapter, 5, 525, 15, "6,100,100,0,0,0")));
            return f;
        }
        throw new AssertionError("Dale household missing from real C candidates");
    }

    public static void main(String[] args) throws Exception {
        try (Scanner in = new Scanner(Path.of(args[0]))) {
            System.out.println(json(fixture(in)));
        }
    }
}
