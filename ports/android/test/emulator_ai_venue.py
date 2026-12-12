#!/usr/bin/env python3
"""Check shared hotel activities and stable cafe rosters in the installed debug APK."""
import sys

if sys.flags.optimize:
    raise RuntimeError("Venue assertions require Python without -O/-OO or PYTHONOPTIMIZE")

import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

from emulator_ai import CPP, JAVA, ROOT, TEST
from emulator_ai_continuity import cell_center, motion_trace, sha256
from emulator_ai_planning import until, write_json


HOTEL_CONTACT = "28377585,40,1,2,730,5"
PAID_CONTACT = "28377585,43,2,1,777,5"
CAFE_BEFORE = [[27394544, 267], [27460081, 249]]
CAFE_RECREATED = [[27394542, 250], [27394543, 232], [27394544, 266], [27460081, 265]]
OVERFLOW_BEFORE = [[28377593, 285], [28443128, 284]]
OVERFLOW_AFTER = OVERFLOW_BEFORE + [[28246521, 250], [28312056, 232]]
OVERFLOW_IDS = [28246521, 28312056, 28312058, 28377592, 28377593, 28377594, 28377595, 28443127,
                28443128, 28508663, 28574201]
READY_TASTING = ["Tasting table ($14, 45 min)", "11:00–20:00 · Ready", "Guests free for the whole session may join."]
TASTING_ROW = [0, 67, 14, 12, 18, 14, 25, 3, 4, 85, 45, 660, 1200, 3]
APK_INPUTS = (
    "ports/android/app/src", "ports/android/app/build.gradle", "ports/android/build.gradle",
    "ports/android/settings.gradle", "ports/android/gradle.properties", "ports/android/gradle",
    ".github/workflows/build-android.yml", "tools/prepare_android_music.py", "tools/preserve_soundtrack.py",
    "tools/band_score_guard.py", "tools/neighborhood_music.py", "tools/living_score.py",
    "tools/content_spu.c", "tools/dsmusic/adpcm.c", "tools/dsmusic/adpcm.h",
    "src/band_roles.inc", "assets/SONGS.BIN", "assets/songs.inc", "assets/dsmusic.bin",
)
TEST_INPUTS = (
    "venue_fixture.c", "VenueFixture.java", "emulator_ai_venue.py", "test_emulator_ai_venue.py",
    "emulator_ai.py", "emulator_ai_continuity.py", "emulator_ai_planning.py", "emulator_life.py",
    "emulator_backup.py", "emulator_visual.py", "emulator_evidence.py", "fixtures/api30-continuity-pause-logcat.txt",
)
CC_INCLUDES = ("-Iports/host/shim", "-Isrc", "-Iports/android/app/src/main/cpp")
FIXTURE_UNITS = ("ports/android/test/venue_fixture.c", "ports/android/app/src/main/cpp/world_bridge.c", "src/bigmap.c")
EPOCH_LINE = re.compile(r"^[ \t]*(\d+\.\d+)\s+(\d+)\s+\d+\s+([A-Z])\s+Bore2AI[ \t]*:[ \t]*(.*)$")


def git(*args):
    return subprocess.check_output(["git", *args], cwd=ROOT, text=True, timeout=30)


def source_manifest(*extra_tests):
    names = git("ls-files", "-z", "--cached", "--others", "--exclude-standard", "--", *APK_INPUTS)
    paths = set(names.rstrip("\0").split("\0"))
    paths.update(str((TEST / name).relative_to(ROOT)) for name in (*TEST_INPUTS, *extra_tests))
    # The app tree covers JNI sources. Find shared checkout headers used by
    # the production world/mesh and host fixture beyond that source tree.
    deps = subprocess.check_output(
        ["cc", "-MM", "-MT", "fixture", *CC_INCLUDES, *FIXTURE_UNITS,
         str((CPP / "scene_mesh.c").relative_to(ROOT))], cwd=ROOT, text=True, timeout=30)
    paths.update(token for token in deps.split() if token.endswith((".h", ".c")))
    return {path: sha256(ROOT / path) for path in sorted(paths)}


def sources_modified(hashes):
    return bool(git("status", "--porcelain", "--untracked-files=all", "--", *hashes, *APK_INPUTS).strip())


def assert_save(expected, actual):
    differences = {key: (expected.get(key), actual.get(key)) for key in expected.keys() | actual.keys()
                   if key not in expected or key not in actual or type(expected[key]) is not type(actual[key])
                   or expected[key] != actual[key]}
    assert not differences, differences


def assert_activity_save(before, after, *, paid):
    # Fixed literal outcomes from the native row, clock buckets and original
    # contact record. The fixture never runs the activity award helper.
    assert before["minute"] == (732 if paid else 735), before
    assert before["contacts"] == HOTEL_CONTACT, before
    expected = dict(before, minute=777 if paid else 780, funds=86, energy=71,
                    fun=53, social=34, food=75, skill4=85, sessions=1,
                    contacts=PAID_CONTACT if paid else HOTEL_CONTACT)
    assert_save(expected, after)


def roster_map(people):
    by_id = dict(people)
    assert len(by_id) == len(people) <= 4, ("invalid roster size or duplicate ID", people)
    assert len(set(by_id.values())) == len(people), ("duplicate roster cell", people)
    return by_id


def parse_roster(body):
    pairs = body.removeprefix("resident roster people=")
    if not pairs:
        return []
    assert re.fullmatch(r"\d+:\d+(?:,\d+:\d+)*", pairs), ("malformed roster", body)
    people = [list(map(int, pair.split(":"))) for pair in pairs.split(",")]
    roster_map(people)
    return people


def roster_events(trace, marker, pid):
    rows = [match.groups() for line in trace.splitlines() if (match := EPOCH_LINE.fullmatch(line))]
    markers = (marker, marker + "-before-seat", marker + "-complete")
    indices = [i for i, (_, _, priority, body) in enumerate(rows) if priority == "I" and body in markers]
    assert [rows[i][3] for i in indices] == list(markers), ("missing, repeated or unordered markers", marker)
    start, seat, complete = indices

    def snapshot(first, last):
        matches = [(epoch, body) for epoch, process, priority, body in rows[first + 1:last]
                   if int(process) == pid and priority == "D" and body.startswith("resident roster people=")]
        assert len(matches) == 1, ("expected one roster snapshot in each cafe interval", matches)
        epoch, body = matches[0]
        return {"device_epoch": epoch, "pid": pid, "people": parse_roster(body)}

    return {"before": snapshot(start, seat), "after": snapshot(seat, complete)}


def validate_cafe_rosters(cafe, before, after):
    old, new = roster_map(before), roster_map(after)
    assert old == dict(OVERFLOW_BEFORE if cafe.get("x") == 505 else CAFE_BEFORE), ("initial cafe roster", before)
    for resident, cell in old.items():
        assert new.get(resident) == cell, ("cafe incumbent moved or departed", resident, cell, new)
    scheduled = [resident for resident, _, _ in cafe["schedule"]["546"]]
    newcomers = [resident for resident in scheduled if resident not in old][:4 - len(old)]
    assert set(new) == set(old) | set(newcomers), ("wrong scheduled cafe candidates", scheduled, new)
    if cafe.get("x") == 505:
        assert after == OVERFLOW_AFTER, ("overflow cafe seats", after)
    for people in (old, new):
        validate_cafe_cells(cafe, set(people.values()))


def cafe_neighbors(floor, cell):
    walkable, walls = floor["walkable"], floor["walls"]
    for direction, offset in enumerate((1, 18, -1, -18)):
        other = cell + offset
        if other in walkable and abs(other % 18 - cell % 18) + abs(other // 18 - cell // 18) == 1:
            if not (walls[cell] & (1 << direction) or walls[other] & (1 << ((direction + 2) % 4))):
                yield other


def validate_cafe_cells(cafe, occupied):
    floor = cafe["ground"]
    player, entry, stairs = cafe["player"], floor["entry"], cafe["landing"]
    walkable = set(floor["walkable"])
    assert occupied <= walkable - {player, entry, stairs}, ("unsafe cafe cells", occupied)
    reachable = {player}
    pending = [player]
    while pending:
        for cell in cafe_neighbors(floor, pending.pop()):
            if cell not in reachable and cell not in occupied:
                pending.append(cell)
                reachable.add(cell)
    assert reachable == walkable - occupied, ("unsafe cafe seats disconnect the room", occupied)
    assert all(reachable.intersection(station) for station in floor["stations"]), ("unsafe station access", occupied)
    assert all(reachable.intersection(cafe_neighbors(floor, cell)) for cell in occupied), ("unsafe resident access", occupied)


def validate_fixture(f):
    assert (f["seed"], f["generation"], f["capital"]) == (1234, 9, [498, 426]), f["capital"]
    hotel, cafe = f["hotel"], f["cafe"]
    assert (hotel["x"], hotel["y"], hotel["lot"], hotel["levels"]) == (498, 432, 15, 4)
    assert (cafe["x"], cafe["y"], cafe["lot"], cafe["levels"]) == (497, 418, 21, 1)
    assert (hotel["ground"]["entry"], hotel["upper"]["entry"], hotel["landing"]) == (317, 171, 171)
    assert (hotel["meet_floor"], hotel["activity_floor"], hotel["meal_floor"]) == (0, 1, 0)
    assert hotel["stair_route"] == [316, 315, 297, 279, 261, 243, 225, 207, 189, 171]
    assert hotel["activity"] == {"object": 107, "use_cells": [-1, 125, 106, -1],
                                "route": [172, 173, 174, 175, 176, 177, 178, 179, 161, 143, 125]}
    assert hotel["ground_meet"] == {"object": 323, "use_cells": [-1, -1, 322, 305],
                                   "route": [318, 319, 320, 321, 322]}
    assert hotel["upper_meet"] == {"object": 311, "use_cells": [312, -1, -1, 293],
                                  "route": [189, 207, 225, 243, 261, 279, 297, 315, 314, 313, 312]}
    assert hotel["ground_people"] == [[28377585, 305]]
    assert hotel["activity_rows"] == [TASTING_ROW, TASTING_ROW], hotel["activity_rows"]
    wes_lunch, bea_lunch = [28377585, 28312050, 2], [28312047, 28312050, 2]
    assert hotel["schedule"] == {"732": [wes_lunch], "734": [wes_lunch], "735": [wes_lunch],
                                 "777": [bea_lunch, wes_lunch],
                                 "780": [[28312047, 28312050, 5], [28377585, 28312050, 5]]}, hotel["schedule"]
    assert (cafe["ground"]["entry"], cafe["landing"], cafe["player"]) == (263, -1, 209)
    assert cafe["seat"] == {"object": 191, "route": [], "use_cells": [-1, 209, 190, 173]}, cafe["seat"]

    def work_rows(ids):
        return [[resident, 27394545, 1] for resident in ids]

    assert cafe["schedule"] == {"486": work_rows([27394544, 27460081]),
                                "546": work_rows([27394542, 27394543, 27394544, 27460081, 27525617])}, cafe["schedule"]
    assert cafe["recreated"] == CAFE_RECREATED, cafe["recreated"]
    validate_cafe_rosters(cafe, cafe["before"], cafe["reconciled"])

    overflow = f["overflow"]
    assert (overflow["x"], overflow["y"], overflow["lot"], overflow["levels"], overflow["player"]) == (505, 434, 21, 1, 227)
    assert overflow["seat"] == {"object": 209, "route": [], "use_cells": [-1, 227, 208, 191]}
    assert overflow["schedule"] == {"486": [[resident, 28443129, 1] for resident, _ in OVERFLOW_BEFORE],
                                    "546": [[resident, 28443129, 1] for resident in OVERFLOW_IDS]}
    validate_cafe_rosters(overflow, overflow["before"], overflow["reconciled"])
    assert overflow["floor_ids"] == OVERFLOW_IDS and overflow["menu"] == OVERFLOW_IDS[:8], "overflow floor/menu"
    assert overflow["adjacent_talk"] and overflow["distant_access"] == "ABSENT", "overflow conversation access"


def is_ready_tasting(text):
    return text.splitlines() == READY_TASTING


def assert_overflow_menu(rows):
    names = ["Finn Vale · Messy", "Nova Frost · Neat", "Finn Sage · Cheerful", "Milo Marsh · Goofball",
             "Milo Stone · Lazy", "Arlo Dale · Music lover", "Arlo Rowan · Cheerful", "Pearl Woods · Romantic"]
    assert rows == [name + " · relationship 0" for name in names], ("overflow People here menu", rows)


def assert_overflow_conversation(cafe, texts, state):
    assert {"milo west · active", "say hello", "goodbye"} <= {text.casefold() for text in texts}, (
        "missing Milo West topic dialog", texts)
    assert (state["roomFloor"], state["minute"]) == (0, 546), state
    assert state["roomCell"] in cafe_neighbors(cafe["ground"], 284), ("player not adjacent to Milo", state)


def generate_fixture(class_name, *generator_args):
    with tempfile.TemporaryDirectory(prefix="bore-venue-") as directory:
        work = Path(directory)
        generator = work / "venue_fixture"
        subprocess.run(["cc", "-O2", "-std=gnu11", *CC_INCLUDES, *FIXTURE_UNITS, "-o", str(generator)],
                       cwd=ROOT, check=True, timeout=120)
        raw = subprocess.check_output([str(generator), *generator_args], timeout=60)
        native = work / "native.txt"
        native.write_bytes(raw)
        compiler = (["javac", "--release", "17"] if shutil.which("javac") else
                    ["java", "-m", "jdk.compiler/com.sun.tools.javac.Main", "-source", "17", "-target", "17"])
        sources = [str(TEST / "VenueFixture.java")]
        if class_name != "VenueFixture":
            sources.append(str(TEST / (class_name + ".java")))
        subprocess.run(compiler + ["-Xlint:all", "-sourcepath", str(JAVA), "-d", str(work), *sources],
                       check=True, timeout=60)
        data = json.loads(subprocess.check_output(["java", "-cp", str(work), "com.bore2.game." + class_name,
                                                   str(native)], timeout=60))
    return data, hashlib.sha256(raw).hexdigest()


def fixture(output):
    commit = git("rev-parse", "HEAD").strip()
    data, digest = generate_fixture("VenueFixture")
    validate_fixture(data)
    hashes = source_manifest()
    data.update(schedule_columns=["home", "location", "phase"],
                schedule_phases=["HOME", "WORK", "LUNCH", "LEISURE", "SLEEP", "COMMUTE"],
                source_commit=commit, native_fixture_sha256=digest, source_sha256=hashes,
                tested_sources_modified=sources_modified(hashes))
    write_json(output / "venue-fixture.json", data)
    return data


def verify_package(f, results, apk, adb, package):
    # Mirror the continuity gate before settings writes, data seeding, launching
    # the app or writing log markers. A debuggable physical device still fails.
    if adb("shell", "getprop", "ro.kernel.qemu").strip() != b"1":
        raise RuntimeError("Venue fixtures require an emulator")
    adb("shell", "run-as", package, "id")
    paths = adb("shell", "pm", "path", package).decode().splitlines()
    base, = [line.removeprefix("package:") for line in paths if line.startswith("package:")
             and line.endswith("/base.apk")]
    installed = adb("shell", "sha256sum", base).decode().split()[0]
    packaged = sha256(apk)
    results.update(installed_apk_sha256=installed, packaged_apk_sha256=packaged,
                   android_sdk=adb("shell", "getprop", "ro.build.version.sdk").decode().strip())
    assert re.fullmatch(r"[0-9a-f]{64}", installed) and installed == packaged, ("installed/package APK mismatch", results)
    built = apk.with_name("source-commit.txt").read_text().strip()
    checkout = git("rev-parse", "HEAD").strip()
    assert built == checkout == f["source_commit"], ("package/checkout/fixture commit mismatch", built, checkout,
                                                     f["source_commit"])
    assert not f["tested_sources_modified"] and not sources_modified(f["source_sha256"]), (
        "local test/production tree differs from packaged commit")
    results["verified_packaged_commit"] = built


def venue_seed(f, venue, day, minute, cell, contacts):
    x, y = venue["x"], venue["y"]
    return dict(seed=f["seed"], worldGeneration=f["generation"], radius=8, view3d=False,
                crowdMotion=False, weekend=False, insideHome=False, insideVenue=True,
                x=x, lifeX=x, insideX=x, y=y, lifeY=y, insideY=y, insideLot=venue["lot"],
                roomFloor=0, roomCell=cell, day=day, lifeDay=day, minute=minute,
                homeX=-1, homeY=-1, rentDebt=0, funds=100, energy=80, fun=35, social=20, food=50,
                contacts=contacts, sessions=0, skill4=0, meetup="", meetupsDone=0)


def cutaway(ns):
    return next((n for n in ns if n.get("content-desc", "").startswith("Venue cutaway.")), None)


def room_control(ns, label, bounds):
    view = cutaway(ns)
    if view is None or not (box := bounds(view)):
        return None
    # Only a room's tray contains the street exit or stairs. Outdoor actions
    # can have exactly the same names but must never satisfy this test.
    matches = []
    for panel in ns:
        if panel.get("class") != "android.widget.ScrollView" or not (area := bounds(panel)) or area[1] < box[3]:
            continue
        room = list(panel.iter("node"))
        if not any(n.get("text") in ("Exit building", "Downstairs") for n in room):
            continue
        matches.extend(b for n in room if n.get("text") == label and n.get("class") == "android.widget.Button"
                       and n.get("enabled") == "true" and (b := bounds(n)) and area[1] <= b[1] < b[3] <= area[3])
    assert len(matches) <= 1, ("ambiguous room control", label, matches)
    return matches[0] if matches else None


def native(f, output, results, apk):
    from emulator_backup import bounds, read_preferences, write_preferences
    from emulator_life import enter_game, nodes, tap, text_tap
    from emulator_visual import PACKAGE, adb, set_rotation

    verify_package(f, results, apk, adb, PACKAGE)
    set_rotation(0)
    cases = results["cases"] = {}
    hotel, cafe = f["hotel"], f["cafe"]

    def read_world():
        return read_preferences("world_preview")

    def seed_world(values):
        adb("shell", "am", "force-stop", PACKAGE)
        assert adb("shell", "pm", "clear", PACKAGE).strip() == b"Success"
        adb("shell", "run-as", PACKAGE, "mkdir", "-p", "shared_prefs")
        write_preferences("world_preview", values)

    def room(venue, floor):
        suffix = f' · Floor {floor + 1}/{venue["levels"]}'
        return until(nodes, lambda ns: cutaway(ns) is not None and
                     any(n.get("text", "").endswith(suffix) for n in ns), "venue cutaway" + suffix)

    def saved(phase, floor, cell, minute):
        # avatarName is written by the app's canonical save, never by the seed.
        return until(read_world, lambda s: "avatarName" in s and s.get("roomFloor") == floor
                     and s.get("roomCell") == cell and s.get("minute") == minute, phase)

    def launch(venue, floor, cell, minute, phase, initial=None):
        adb("shell", "am", "start", "-W", "-n", PACKAGE + "/.MainActivity")
        enter_game()
        results["native_runtime_executed"] = True
        room(venue, floor)
        state = saved(phase, floor, cell, minute)
        if initial is not None:
            assert_save(initial, {key: state[key] for key in initial})
        return state

    def press_room(label):
        x, y, right, bottom = until(lambda: room_control(nodes(), label, bounds), bool, "room " + label)
        adb("shell", "input", "tap", str((x + right) // 2), str((y + bottom) // 2))

    def capture(case, phase, state):
        name = f"venue-{case}-{phase}.png"
        (output / name).write_bytes(adb("exec-out", "screencap", "-p"))
        cases.setdefault(case, {})[phase] = {"save": state, "screenshot": name}

    def activity_menu():
        press_room("Activities")
        until(nodes, lambda ns: any(n.get("text") == "Local activities" for n in ns)
              and any(is_ready_tasting(n.get("text", "")) for n in ns), "ready Tasting table menu")

    def hotel_activity(paid):
        case = "hotel-paid" if paid else "hotel-refusal"
        start, finish = (732, 777) if paid else (735, 780)
        ground, landing, station = hotel["ground"]["entry"], hotel["landing"], hotel["activity"]["route"][-1]
        values = venue_seed(f, hotel, 2, start - 2, ground, HOTEL_CONTACT)
        seed_world(values)
        initial = launch(hotel, 0, ground, start - 2, case + " ground", values)
        press_room("Upstairs")
        room(hotel, 1)
        upper = saved(case + " stair arrival", 1, landing, start)
        assert_save(dict(initial, roomFloor=1, roomCell=landing, minute=start), upper)
        cases[case] = {"initial": {"save": initial}, "upstairs": {"save": upper}}
        activity_menu()
        before = saved(case + " activity station", 1, station, start)
        assert_save(dict(upper, roomCell=station), before)
        capture(case, "ready", before)
        if paid:
            text_tap("Close")
            room(hotel, 1)
            cancelled = read_world()
            assert_save(before, cancelled)
            capture(case, "cancelled", cancelled)
            activity_menu()
            assert_save(before, read_world())
        tap(is_ready_tasting, READY_TASTING[0])
        complete = saved(case + " completion", 1, station, finish)
        room(hotel, 1)
        assert_activity_save(before, complete, paid=paid)
        capture(case, "complete", complete)
        if paid:
            adb("shell", "am", "force-stop", PACKAGE)
            reloaded = launch(hotel, 1, station, finish, case + " cold reload")
            assert_save(complete, reloaded)
            capture(case, "reloaded", reloaded)
            activity_menu()
            assert_save(complete, read_world())
            text_tap("Close")
            room(hotel, 1)
            assert_save(complete, read_world())

    hotel_activity(paid=True)
    hotel_activity(paid=False)

    case = "hotel-locals"
    ground, landing = hotel["ground"]["entry"], hotel["landing"]
    values = venue_seed(f, hotel, 2, 732, ground, HOTEL_CONTACT)
    seed_world(values)
    initial = launch(hotel, 0, ground, 732, case + " ground", values)
    press_room("Meet locals")

    def wes_local(n):
        return re.fullmatch(r"Wes Brook · .+ · relationship 40", n.get("text", ""))

    locals_menu = until(nodes, lambda ns: any(n.get("text") == "People here" for n in ns)
                        and any(wes_local(n) for n in ns), "ground floor Wes Brook listing")
    ground_station = hotel["ground_meet"]["route"][-1]
    ground_local = saved("ground floor Meet locals arrival", 0, ground_station, 732)
    assert_save(dict(initial, roomCell=ground_station), ground_local)
    capture(case, "ground", ground_local)
    cases[case]["ground"]["wes_listing"] = next(n.get("text") for n in locals_menu if wes_local(n))
    text_tap("Close")
    room(hotel, 0)
    press_room("Upstairs")
    room(hotel, 1)
    upper = saved("locals stair arrival", 1, landing, 734)
    assert_save(dict(ground_local, roomFloor=1, roomCell=landing, minute=734), upper)
    press_room("Meet locals")
    upper_station = hotel["upper_meet"]["route"][-1]
    upper_local = saved("upper floor Meet locals arrival", 1, upper_station, 734)
    assert_save(dict(upper, roomCell=upper_station), upper_local)
    visible = room(hotel, 1)
    assert not any(n.get("text") == "People here" or "Wes Brook" in n.get("text", "") for n in visible)
    capture(case, "upper", upper_local)

    def cafe_seat(case, cafe):
        player = cafe["player"]
        values = venue_seed(f, cafe, 0, 486, player, "")
        seed_world(values)
        trace_case = "venue-" + case
        with motion_trace(output, trace_case, adb) as (_, marker):
            before = launch(cafe, 0, player, 486, case + " before Seat", values)
            pid = int(adb("shell", "pidof", PACKAGE).strip())
            capture(case, "before", before)
            adb("shell", "log", "-t", "Bore2AI", marker + "-before-seat")
            press_room("Seat")
            after = saved(case + " after Seat", 0, player, 546)
            room(cafe, 0)
            assert_save(dict(before, minute=546, energy=92, food=47, fun=34, social=20), after)
            capture(case, "after", after)
        log = output / f"continuity-{trace_case}-logcat.txt"
        roster = roster_events(log.read_text(errors="replace"), marker, pid)
        cases[case].update(log=log.name, marker=marker, roster=roster)
        validate_cafe_rosters(cafe, roster["before"]["people"], roster["after"]["people"])

    cafe_seat("cafe", cafe)
    overflow = f["overflow"]
    case = "cafe-overflow"
    cafe_seat(case, overflow)
    press_room("Meet locals")
    menu = until(nodes, lambda ns: any(n.get("text") == "People here" for n in ns), "overflow People here")
    # Eight entries may span multiple viewports. Visit the bottom so a ninth row cannot hide offscreen.
    rows = []
    last_page = None
    for _ in range(8):
        listing = next(n for n in menu if n.get("class") == "android.widget.ListView")
        visible = [n.get("text") for n in listing.iter("node") if n.get("text")]
        if visible == last_page:
            break
        last_page = visible
        overlap = min(len(rows), len(visible))
        while overlap and rows[-overlap:] != visible[:overlap]:
            overlap -= 1
        rows.extend(visible[overlap:])
        if listing.get("scrollable") != "true":
            break
        x, y, right, bottom = bounds(listing)
        middle = str((x + right) // 2)
        adb("shell", "input", "swipe", middle, str(y + (bottom - y) * 3 // 4),
            middle, str(y + (bottom - y) // 4), "350")
        menu = nodes()
    assert_overflow_menu(rows)
    capture(case, "menu", read_world())
    cases[case]["menu"]["rows"] = rows
    text_tap("Close")

    pane = cutaway(room(overflow, 0))
    density = int(re.findall(r"(?:Physical|Override) density: (\d+)", adb("shell", "wm", "density").decode())[-1])
    point = cell_center(overflow, bounds(pane), density, 284)
    adb("shell", "input", "tap", *map(str, point))
    dialog = until(nodes, lambda ns: any(n.get("text") == "Say hello" for n in ns), "direct cafe conversation")
    texts = [n.get("text") for n in dialog if n.get("text")]
    adjacent = until(read_world, lambda s: s["roomCell"] in cafe_neighbors(overflow["ground"], 284),
                     "direct talk arrival")
    assert_overflow_conversation(overflow, texts, adjacent)
    capture(case, "talk", adjacent)
    cases[case]["talk"].update(resident=28443128, cell=284, tap=point, dialog=texts)
    text_tap("Say hello")
    text_tap("I'm glad we ran into each other.")
    complete = saved("overflow conversation complete", 0, adjacent["roomCell"], 576)
    assert complete["contacts"] == "28443128,5,0,1,546,-1", ("overflow conversation contact", complete)
    capture(case, "complete", complete)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fixture-only", action="store_true")
    parser.add_argument("--output", type=Path)
    parser.add_argument("--apk", type=Path, help="Packaged APK with adjacent source-commit.txt")
    args = parser.parse_args()
    if not args.fixture_only and args.apk is None:
        parser.error("--apk and its adjacent source-commit.txt are required for an installed-APK run")
    if args.apk is not None and not (args.apk.is_file() and args.apk.with_name("source-commit.txt").is_file()):
        parser.error("--apk and its adjacent source-commit.txt must both exist")
    output = args.output
    if output is None:
        if args.fixture_only:
            output = Path(tempfile.mkdtemp(prefix="venue-evidence-"))
        else:
            from emulator_visual import OUT
            output = OUT
    output.mkdir(parents=True, exist_ok=True)
    results = {"native_runtime_executed": False}
    try:
        f = fixture(output)
        results.update(source_commit=f["source_commit"], fixture_validated=True, fixture="venue-fixture.json")
        if args.fixture_only:
            print("Host venue fixture validated. Installed APK not exercised.", output)
            return
        native(f, output, results, args.apk)
        results["passed"] = True
        print("Installed Android venue regression PASS:", results["verified_packaged_commit"], results["installed_apk_sha256"])
    except Exception as error:
        results.update(passed=False, error=repr(error))
        if results.get("verified_packaged_commit"):
            from emulator_backup import dump_ui
            from emulator_visual import adb
            for name, read in (("png", lambda: adb("exec-out", "screencap", "-p")), ("xml", dump_ui),
                               ("logcat.txt", lambda: adb("logcat", "-d", "-t", "1800"))):
                try:
                    (output / ("venue-failure." + name)).write_bytes(read())
                except (subprocess.SubprocessError, OSError):
                    pass
        raise
    finally:
        write_json(output / "venue-results.json", results)


if __name__ == "__main__":
    main()
