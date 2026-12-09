package com.bore2.game;

import java.io.File;
import java.lang.management.ManagementFactory;
import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import java.util.Scanner;

public final class MeetupBenchmark {
    private static final int SEED = 1234;
    private static final int RADIUS = 10;
    private static final int TILE_COUNT = 441;
    private static final int INTERIOR_FIELDS = 327;
    private static final int ACTIVITY_FIELDS = 14;
    private static final int WARMUP_PAIRS = 12;
    private static final int SAMPLE_PAIRS = 9;
    private static final int[] DAYS = {0, 2, 4, 5, 6};
    private static final int[] MINUTES = {419, 600, 719, 737, 960, 1139, 1379, 1439};

    private record Site(int x, int y, int[] tiles) {
        ResidentSchedule.Grid freshGrid() {
            return Objects.requireNonNull(ResidentSchedule.Grid.create(x, y, RADIUS, tiles));
        }
    }

    private record SearchCase(int siteIndex, int home, int day, int minute, int distance, int budget) {}
    private record Callback(int kind, int first, int second) {}
    private record SearchResult(String saved, List<Callback> trace, long reads, long planHash) {}
    private record Equivalence(int offers, long pointReads, long agendaReads, long lotCalls,
                               long travelCalls, long readinessCalls, long savesDigest, long planDigest) {}
    private record Sample(long cpuNs, long allocatedBytes, int offers, long planDigest) {}
    private record Pair(int number, boolean pointFirst, Sample point, Sample agenda) {}

    private static final class Callbacks {
        private final SearchCase search;
        private final ResidentSchedule.Grid grid;
        private final int center;
        private final List<Callback> trace;

        Callbacks(SearchCase search, ResidentSchedule.Grid grid, List<Callback> trace) {
            this.search = search;
            this.grid = grid;
            this.center = ResidentSchedule.pack(grid.cx, grid.cy);
            this.trace = trace;
        }

        private void record(int kind, int first, int second) {
            if (trace != null) trace.add(new Callback(kind, first, second));
        }

        int lot(int key) {
            record(1, key, 0);
            return grid.lot(ResidentSchedule.x(key), ResidentSchedule.y(key));
        }

        int travel(int key) {
            record(2, key, 0);
            return search.distance < 0 ? -1 : search.distance + ResidentSchedule.distance(center, key);
        }

        int ready(int day, int minute) {
            record(3, day, minute);
            return day == search.day && search.budget < 0 ? -1 : minute + search.budget;
        }
    }

    private static final class CountedAgenda implements MeetupPlan.Schedule {
        private final ResidentAgenda agenda;
        long reads;

        CountedAgenda(ResidentAgenda agenda) {
            this.agenda = agenda;
        }

        @Override public ResidentSchedule.Entry at(int day, int minute) {
            reads++;
            return agenda.at(day, minute);
        }

        @Override public int stableUntil(int day, int minute, ResidentSchedule.Entry entry) {
            return agenda.stableUntil(day, minute, entry);
        }
    }

    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }

    private static List<Site> load(String path) throws Exception {
        try (Scanner scanner = new Scanner(new File(path))) {
            check(scanner.nextInt() == SEED && scanner.nextInt() == 9, "unexpected world seed or generation");
            check(scanner.nextInt() == 498 && scanner.nextInt() == 426, "unexpected capital");
            List<Site> sites = new ArrayList<>();
            int[][] centers = {{498, 432}, {497, 418}, {505, 434}};
            for (int[] center : centers) {
                int x = scanner.nextInt();
                int y = scanner.nextInt();
                check(x == center[0] && y == center[1], "unexpected venue center");
                scanner.nextInt(); // Storeys
                int[] tiles = new int[TILE_COUNT];
                for (int i = 0; i < tiles.length; i++) tiles[i] = (int) scanner.nextLong();
                for (int i = 0; i < INTERIOR_FIELDS; i++) scanner.nextInt();
                sites.add(new Site(x, y, tiles));
            }
            for (int i = 0; i < 2 * ACTIVITY_FIELDS; i++) scanner.nextInt();
            check(!scanner.hasNext(), "unexpected trailing native fixture data");
            return sites;
        }
    }

    private static List<SearchCase> matrix(List<Site> sites) {
        List<SearchCase> cases = new ArrayList<>();
        for (int index = 0; index < sites.size(); index++) {
            Site site = sites.get(index);
            ResidentSchedule.Grid grid = site.freshGrid();
            for (int y = site.y - 7; y <= site.y + 7; y++) {
                for (int x = site.x - 7; x <= site.x + 7; x++) {
                    if (!ResidentSchedule.homeLot(grid.lot(x, y))) continue;
                    int home = ResidentSchedule.pack(x, y);
                    int distance = (home & 3) == 0 ? -1 : (home & 3) * 15;
                    int budget = (home & 7) == 1 ? -1 : (home & 7) * 3;
                    for (int day : DAYS) {
                        for (int minute : MINUTES) cases.add(new SearchCase(index, home, day, minute, distance, budget));
                    }
                }
            }
        }
        check(cases.size() == 6920, "historical matrix size changed");
        return cases;
    }

    private static ResidentSchedule.Grid[] freshGrids(List<Site> sites) {
        return sites.stream().map(Site::freshGrid).toArray(ResidentSchedule.Grid[]::new);
    }

    private static ResidentSchedule.Entry point(ResidentSchedule.Grid grid, SearchCase search, int day, int minute) {
        return grid.locatedAt(SEED, search.home, search.home, day % 7, minute);
    }

    private static ResidentAgenda agenda(ResidentSchedule.Grid grid, SearchCase search) {
        return new ResidentAgenda(grid, SEED, search.home, search.home, search.day, search.day % 7);
    }

    private static MeetupPlan find(SearchCase search, MeetupPlan.Schedule schedule, Callbacks callbacks) {
        return MeetupPlan.find(search.home, 40, search.day, search.minute, schedule,
                callbacks::lot, callbacks::travel, callbacks::ready);
    }

    private static long planHash(MeetupPlan plan) {
        if (plan == null) return 0;
        return (((plan.contact * 31L + plan.place) * 31 + plan.day) * 31 + plan.start);
    }

    private static SearchResult checkedSearch(SearchCase search, ResidentSchedule.Grid grid, boolean useAgenda) {
        List<Callback> trace = new ArrayList<>();
        Callbacks callbacks = new Callbacks(search, grid, trace);
        MeetupPlan plan;
        long reads;
        if (useAgenda) {
            CountedAgenda schedule = new CountedAgenda(agenda(grid, search));
            plan = find(search, schedule, callbacks);
            reads = schedule.reads;
        } else {
            long[] count = {0};
            plan = find(search, (day, minute) -> {
                count[0]++;
                return point(grid, search, day, minute);
            }, callbacks);
            reads = count[0];
        }
        return new SearchResult(plan == null ? null : plan.save(SEED), trace, reads, planHash(plan));
    }

    private static void equalResults(SearchCase search, SearchResult point, SearchResult agenda) {
        if (!Objects.equals(point.saved, agenda.saved) || !point.trace.equals(agenda.trace)) {
            throw new AssertionError("differing offer or ordered callbacks for " + search
                    + "\npoint: " + point + "\nagenda: " + agenda);
        }
    }

    private static Equivalence verify(List<Site> sites, List<SearchCase> cases) {
        ResidentSchedule.Grid[] pointGrids = freshGrids(sites);
        ResidentSchedule.Grid[] agendaGrids = freshGrids(sites);
        int offers = 0;
        long pointReads = 0, agendaReads = 0, savesDigest = 0, planDigest = 0;
        long lotCalls = 0, travelCalls = 0, readinessCalls = 0;
        for (SearchCase search : cases) {
            SearchResult point = checkedSearch(search, pointGrids[search.siteIndex], false);
            SearchResult agenda = checkedSearch(search, agendaGrids[search.siteIndex], true);
            equalResults(search, point, agenda);
            check(agenda.reads <= point.reads, "agenda performed extra point reads");
            if (point.saved != null) offers++;
            pointReads += point.reads;
            agendaReads += agenda.reads;
            savesDigest = savesDigest * 31 + (point.saved == null ? 0 : point.saved.hashCode());
            planDigest = planDigest * 31 + point.planHash;
            for (Callback callback : point.trace) {
                switch (callback.kind) {
                    case 1 -> lotCalls++;
                    case 2 -> travelCalls++;
                    case 3 -> readinessCalls++;
                    default -> throw new AssertionError("unknown callback " + callback);
                }
            }
        }
        check(offers == 4472 && savesDigest == 5696325662743426639L, "historical fixture offers changed");
        return new Equivalence(offers, pointReads, agendaReads, lotCalls, travelCalls,
                readinessCalls, savesDigest, planDigest);
    }

    private static void verifyPointFallback() {
        int contact = ResidentSchedule.pack(20, 30);
        int park = ResidentSchedule.pack(21, 30);
        ResidentSchedule.Entry free = new ResidentSchedule.Entry(contact, park, ResidentSchedule.LEISURE);
        for (int gap : new int[] {-1, 600, 601, 629, 660}) {
            MeetupPlan.Schedule points = (day, minute) ->
                    day == 0 && minute >= 600 && minute <= 660 && minute != gap ? free : null;
            MeetupPlan plan = MeetupPlan.find(contact, 40, 0, 600, points, key -> 16, key -> 0);
            check(gap < 0 ? plan != null && plan.start == 600 : plan == null, "one-minute gap " + gap);
        }
    }

    private static SearchResult[] verifyLongSpan(List<Site> sites) {
        SearchCase search = new SearchCase(2, ResidentSchedule.pack(504, 434), 5, 780, 0, 0);
        Site site = sites.get(search.siteIndex);
        SearchResult point = checkedSearch(search, site.freshGrid(), false);
        SearchResult agenda = checkedSearch(search, site.freshGrid(), true);
        equalResults(search, point, agenda);
        check(point.reads == 61 && agenda.reads == 1, "expected a single certified span: " + point + " / " + agenda);
        return new SearchResult[] {point, agenda};
    }

    private static Sample measure(List<Site> sites, List<SearchCase> cases, boolean useAgenda,
                                  com.sun.management.ThreadMXBean bean) {
        ResidentSchedule.Grid[] grids = freshGrids(sites);
        int offers = 0;
        long digest = 0;
        long allocatedStart = bean.getCurrentThreadAllocatedBytes();
        long cpuStart = bean.getCurrentThreadCpuTime();
        for (SearchCase search : cases) {
            ResidentSchedule.Grid grid = grids[search.siteIndex];
            MeetupPlan.Schedule schedule = useAgenda ? agenda(grid, search) :
                    (day, minute) -> point(grid, search, day, minute);
            MeetupPlan plan = find(search, schedule, new Callbacks(search, grid, null));
            if (plan != null) offers++;
            digest = digest * 31 + planHash(plan);
        }
        long cpu = bean.getCurrentThreadCpuTime() - cpuStart;
        long allocated = bean.getCurrentThreadAllocatedBytes() - allocatedStart;
        return new Sample(cpu, allocated, offers, digest);
    }

    private static Pair runPair(List<Site> sites, List<SearchCase> cases, Equivalence expected,
                                com.sun.management.ThreadMXBean bean, int number) {
        boolean pointFirst = number % 2 == 1;
        Sample first = measure(sites, cases, !pointFirst, bean);
        Sample second = measure(sites, cases, pointFirst, bean);
        for (Sample sample : List.of(first, second)) {
            check(sample.offers == expected.offers && sample.planDigest == expected.planDigest,
                    "sample differs from the verified output");
            check(sample.cpuNs > 0 && sample.allocatedBytes > 0, "invalid host measurement");
        }
        return new Pair(number, pointFirst, pointFirst ? first : second, pointFirst ? second : first);
    }

    private static String sampleJson(Sample sample) {
        return "{\"cpu_ns\": " + sample.cpuNs + ", \"thread_allocated_bytes\": " + sample.allocatedBytes
                + ", \"offers\": " + sample.offers + "}";
    }

    private static long median(List<Sample> samples, boolean cpu) {
        return samples.stream().mapToLong(sample -> cpu ? sample.cpuNs : sample.allocatedBytes)
                .sorted().skip(samples.size() / 2).findFirst().orElseThrow();
    }

    private static void writeJson(int cases, Equivalence exact, SearchResult[] span, List<Pair> pairs) {
        System.out.println("{");
        System.out.printf("  \"cases\": %d,%n", cases);
        System.out.printf("  \"exact_checks\": {\"offers\": %d, \"null_offers\": %d, \"saved_digest\": \"%d\"},%n",
                exact.offers, cases - exact.offers, exact.savesDigest);
        System.out.printf("  \"callbacks_per_mode\": {\"lot\": %d, \"travel\": %d, \"readiness\": %d},%n",
                exact.lotCalls, exact.travelCalls, exact.readinessCalls);
        System.out.printf("  \"schedule_at_reads\": {\"point\": %d, \"agenda\": %d},%n", exact.pointReads, exact.agendaReads);
        System.out.printf("  \"long_span\": {\"saved\": \"%s\", \"point_reads\": %d, \"agenda_reads\": %d},%n",
                span[0].saved, span[0].reads, span[1].reads);
        System.out.printf("  \"warmup_pairs\": %d,%n", WARMUP_PAIRS);
        System.out.println("  \"samples\": [");
        for (Pair pair : pairs) {
            System.out.printf("    {\"pair\": %d, \"first\": \"%s\", \"point\": %s, \"agenda\": %s}%s%n",
                    pair.number, pair.pointFirst ? "point" : "agenda", sampleJson(pair.point),
                    sampleJson(pair.agenda), pair.number == pairs.size() ? "" : ",");
        }
        List<Sample> points = pairs.stream().map(Pair::point).toList();
        List<Sample> agendas = pairs.stream().map(Pair::agenda).toList();
        System.out.printf("  ],%n  \"medians\": {%n");
        System.out.printf("    \"point\": {\"cpu_ns\": %d, \"thread_allocated_bytes\": %d},%n",
                median(points, true), median(points, false));
        System.out.printf("    \"agenda\": {\"cpu_ns\": %d, \"thread_allocated_bytes\": %d}%n",
                median(agendas, true), median(agendas, false));
        System.out.println("  }");
        System.out.println("}");
    }

    public static void main(String[] args) throws Exception {
        check(args.length == 1, "usage: MeetupBenchmark native.txt");
        List<Site> sites = load(args[0]);
        List<SearchCase> cases = matrix(sites);
        verifyPointFallback();
        Equivalence exact = verify(sites, cases);
        SearchResult[] span = verifyLongSpan(sites);
        com.sun.management.ThreadMXBean bean =
                (com.sun.management.ThreadMXBean) ManagementFactory.getThreadMXBean();
        check(bean.isCurrentThreadCpuTimeSupported(), "current-thread CPU time is unavailable");
        check(bean.isThreadAllocatedMemorySupported(), "thread allocation is unavailable");
        bean.setThreadCpuTimeEnabled(true);
        bean.setThreadAllocatedMemoryEnabled(true);
        for (int i = 1; i <= WARMUP_PAIRS; i++) runPair(sites, cases, exact, bean, i);
        List<Pair> pairs = new ArrayList<>();
        for (int i = 1; i <= SAMPLE_PAIRS; i++) pairs.add(runPair(sites, cases, exact, bean, i));
        writeJson(cases.size(), exact, span, pairs);
    }
}
