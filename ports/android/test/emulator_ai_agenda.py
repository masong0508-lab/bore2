#!/usr/bin/env python3
"""Verify generated contact forecasts, a phone call and a ready cafe appointment in the installed APK."""
import sys

if sys.flags.optimize:
    raise RuntimeError("Agenda assertions require Python without -O/-OO or PYTHONOPTIMIZE")

import argparse
from pathlib import Path
import re
import subprocess
import tempfile

from emulator_ai_planning import until, write_json
from emulator_ai_venue import (HOTEL_CONTACT, assert_save, cutaway, generate_fixture, git, source_manifest,
                               sources_modified, verify_package)

CLEO_CONTACT = "27394542,40,5,1,920,3"
CLEO_PLAN = "1,1234,27394542,27394545,5,1005"
WORK = "Current routine: At work at THE DIPPER DINER."
LUNCH = "Current routine: Having lunch at THE SLEEPY INN."
NEXT_LUNCH = "Next routine: Today, 12:12 — Lunch at THE SLEEPY INN."
NEXT_WORK = "Next routine: Today, 13:12 — Work at THE DIPPER DINER."
CALL_REPLY = "Today at 13:12, I'll be at work at THE DIPPER DINER."


def lines(nodes):
    return [line for n in nodes for line in n.get("text", "").splitlines() if line]


def require_lines(nodes, *expected):
    actual = lines(nodes)
    assert set(expected) <= set(actual), (expected, actual)


def assert_details(nodes, case):
    identity = "Cleo Woods" if case == "appointment" else "Wes Brook"
    require_lines(nodes, identity + " · 40/100")
    if case == "appointment":
        require_lines(nodes, "Local conversation", "Ready to talk.", "Use the Meet locals station inside for this meetup.",
                      "Current routine: Enjoying free time at PERK UP.")
        action = "talk here"
    else:
        required = {
            "working": ("They're at work right now.", WORK, NEXT_LUNCH, "12:12"),
            "lunch": ("Ready to talk.", LUNCH, NEXT_WORK, "12:12"),
            "before-call": ("Ready to talk.", LUNCH, NEXT_WORK, "12:40"),
        }
        status, current, upcoming, clock = required[case]
        require_lines(nodes, "Phone call", status, current, upcoming,
                      f"Next phone opportunity: Today, {clock}. Calls require being home with enough energy.")
        action = "call now"
    matches = [n.get("enabled") for n in nodes if n.get("text", "").casefold() == action
               and n.get("class") == "android.widget.Button"]
    assert matches == ["false" if case == "working" else "true"], (action, matches)


def assert_call_reply(nodes):
    require_lines(nodes, "Wes Brook", CALL_REPLY, "Relationship: 44/100")


def assert_call(before, after):
    assert (before["lifeDay"], before["minute"], before["contacts"]) == (2, 760, HOTEL_CONTACT)
    assert_save(dict(before, minute=790, energy=78, fun=36, social=32, skill6=4,
                     contacts="28377585,44,2,1,760,5"), after)


def assert_station(f, before, after):
    station = f["station"]["route"][-1]
    assert before["insideVenue"] is False and before["roomCell"] == -1
    assert station in f["station"]["use_cells"] and station >= 0
    assert_save(dict(before, insideVenue=True, insideX=f["cleo_cafe"]["x"], insideY=f["cleo_cafe"]["y"],
                     insideLot=f["lot"], roomFloor=f["floor"], roomCell=station), after)


def assert_meetup(before, after):
    assert (before["lifeDay"], before["minute"], before["contacts"], before["meetup"]) == (5, 1005, CLEO_CONTACT, CLEO_PLAN)
    assert_save(dict(before, minute=1035, energy=78, fun=36, social=33, skill6=5,
                     meetup="", meetupsDone=1, contacts="27394542,45,5,2,1005,3"), after)


def assert_result(fixture, results, *, fixture_only):
    assert results["fixture_validated"] is True
    assert results["native_runtime_executed"] is (not fixture_only)
    if fixture_only:
        assert "passed" not in results and "verified_packaged_commit" not in results, "false native pass"
        return
    commit = results.get("verified_packaged_commit", "")
    assert re.fullmatch(r"[0-9a-f]{40}", commit) and commit == fixture["source_commit"]
    digest = results.get("installed_apk_sha256", "")
    assert re.fullmatch(r"[0-9a-f]{64}", digest) and digest == results.get("packaged_apk_sha256")
    assert fixture["tested_sources_modified"] is False
    assert {"working", "phone-wait-preview", "busy-cancelled", "lunch", "lunch-cancelled", "phone-wait-complete", "before-call", "call-complete",
            "call-reloaded", "appointment", "station", "meetup-complete", "meetup-reloaded"} <= results["captures"].keys()


def validate_station_route(entry, station, collision):
    # The roster can change while the room geometry stays identical.
    # Check the generated route against an independent shortest-path search.
    from collections import deque
    clear = set(collision["clear"])
    walls = collision["walls"]
    assert len(walls) == 324 and all(0 <= c < 324 for c in clear)
    assert entry in clear and station["object"] not in clear
    goals = {c for c in station["use_cells"] if c in clear}
    assert goals
    def adjacent(a, b):
        dx, dy = b % 18 - a % 18, b // 18 - a // 18
        direction = {(1,0):0,(0,1):1,(-1,0):2,(0,-1):3}.get((dx,dy))
        return direction is not None and not (walls[a] & (1 << direction)) and not (walls[b] & (1 << ((direction+2)&3)))
    route = station["route"]
    assert route and route[-1] in goals
    at = entry
    for c in route:
        assert c in clear and adjacent(at,c), (at,c,route)
        at = c
    q = deque([entry])
    distance = {entry:0}
    while q:
        at = q.popleft()
        for c in (at+1,at+18,at-1,at-18):
            if c in clear and c not in distance and adjacent(at,c):
                distance[c] = distance[at]+1
                q.append(c)
    assert len(route) == min(distance[c] for c in goals if c in distance)


def validate_fixture(f):
    assert (f["seed"], f["generation"], f["capital"], f["rental"]) == (1234, 9, [498, 426], [497, 432, 1])
    for key, place in {"lunch": (498, 432, "THE SLEEPY INN", [28312050]),
                       "work": (499, 433, "THE DIPPER DINER", [28312050, 28312051, 28377587]),
                       "milo_cafe": (505, 434, "PERK UP", []), "cleo_cafe": (497, 418, "PERK UP", [])}.items():
        assert tuple(f[key][k] for k in ("x", "y", "name", "route")) == place, (key, f[key])
    diner, inn, milo_cafe, cleo_cafe = 28377587, 28312050, 28443129, 27394545
    for key, resident, name, trait, expected in (
        ("wes", 28377585, "Wes Brook", "Active", [
            [717, diner, 1, 720], [720, diner, 5, 726], [726, 28377586, 5, 732], [732, inn, 2, 780],
            [760, inn, 2, 780], [779, inn, 2, 780], [780, inn, 5, 786], [786, 28312051, 5, 792],
            [790, 28312051, 5, 792], [792, diner, 1, 960]]),
        ("milo", 28443128, "Milo West", "Active", [
            [719, milo_cafe, 1, 720], [720, milo_cafe, 2, 780], [779, milo_cafe, 2, 780], [780, milo_cafe, 1, 960]]),
        ("cleo", 27394542, "Cleo Woods", "Music lover", [
            [1005, cleo_cafe, 3, 1020], [1035, cleo_cafe, 3, 1140], [1065, cleo_cafe, 3, 1140]]),
    ):
        assert (f[key]["id"], f[key]["name"], f[key]["trait"]) == (resident, name, trait)
        assert f[key]["schedule"] == [[t, resident, location, phase, end] for t, location, phase, end in expected], f[key]
    assert (f["plan"], f["lot"], f["entry"], f["floor"], f["menu_first"]) == (CLEO_PLAN, 21, 263, 0, 27394542)
    station = f["station"]
    assert (station["object"],station["use_cells"]) == (268,[-1,-1,267,250]), station
    validate_station_route(f["entry"],station,f["station_collision"])


def fixture(output):
    commit = git("rev-parse", "HEAD").strip()
    f, digest = generate_fixture("AgendaFixture", "agenda")
    validate_fixture(f)
    hashes = source_manifest("AgendaFixture.java", "emulator_ai_agenda.py", "test_emulator_ai_agenda.py")
    f.update(source_commit=commit, source_sha256=hashes, tested_sources_modified=sources_modified(hashes),
             native_fixture_sha256=digest, schedule_columns=["minute", "identity", "location", "phase", "exclusive_end"],
             phases=["HOME", "WORK", "LUNCH", "LEISURE", "SLEEP", "COMMUTE"])
    write_json(output / "agenda-fixture.json", f)
    return f


def outside_seed(f, day, minute, appointment=False):
    home_x, home_y, _ = f["rental"]
    x, y = (f["cleo_cafe"]["x"], f["cleo_cafe"]["y"]) if appointment else (home_x, home_y)
    return dict(seed=f["seed"], worldGeneration=f["generation"], radius=8, view3d=False, crowdMotion=False,
                weekend=day == 5, day=day, lifeDay=day, minute=minute, lifeX=x, lifeY=y, x=x, y=y,
                homeX=home_x, homeY=home_y, insideHome=False, insideVenue=False, roomCell=-1, roomFloor=-1,
                funds=100, energy=80, fun=35, social=20, food=50, skill6=0, meetupsDone=0,
                contacts=CLEO_CONTACT if appointment else HOTEL_CONTACT, meetup=f["plan"] if appointment else "")


def native(f, output, results, apk):
    from emulator_backup import read_preferences, start_game, write_preferences
    from emulator_life import is_playing, nodes, scroll_tap, tap, text_tap
    from emulator_visual import PACKAGE, adb, set_rotation

    verify_package(f, results, apk, adb, PACKAGE)
    set_rotation(0)
    captures = results["captures"] = {}

    def world():
        return read_preferences("world_preview", allowed_tags={"int", "boolean", "string"})

    def dialog(title):
        return until(nodes, lambda ns: title in lines(ns), title)

    def capture(label, ui, state):
        prefix = "agenda-" + label
        (output / (prefix + ".png")).write_bytes(adb("exec-out", "screencap", "-p"))
        (output / (prefix + ".txt")).write_text("\n".join(lines(ui)) + "\n")
        buttons = {n.get("text"): n.get("enabled") == "true" for n in ui if n.get("class") == "android.widget.Button"}
        captures[label] = dict(save=state, buttons=buttons, screenshot=prefix + ".png", text=prefix + ".txt")

    def checkpoint():
        # Force pending in-memory changes through the ordinary onPause save.
        adb("shell", "input", "keyevent", "KEYCODE_HOME")
        until(nodes, lambda ns: bool(ns) and all(n.get("package") != PACKAGE for n in ns), "background checkpoint")
        return until(world, lambda s: "avatarName" in s, "complete canonical world")

    def install(values):
        adb("shell", "am", "force-stop", PACKAGE)
        assert adb("shell", "pm", "clear", PACKAGE).strip() == b"Success"
        adb("shell", "run-as", PACKAGE, "mkdir", "-p", "shared_prefs")
        write_preferences("world_preview", values)
        start_game()
        results["native_runtime_executed"] = True
        original = checkpoint()
        assert original.keys() == set(f["save_keys"]), ("incomplete initial save", original.keys() ^ set(f["save_keys"]))
        assert_save(values, {k: original[k] for k in values})
        start_game(resume=True)
        return original

    def details(name, case):
        scroll_tap("Contacts")
        dialog("Your contacts")
        tap(lambda t: t.startswith(name + " · "), name)
        ui = dialog(name + " · 40/100")
        assert_details(ui, case)
        return ui

    def cancel_details(label, previous):
        text_tap("Back")
        dialog("Your contacts")
        text_tap("Close")
        until(nodes, lambda ns: any(map(is_playing, ns)), "closed details")
        state = checkpoint()
        assert_save(previous, state)
        start_game(resume=True)
        capture(label, nodes(), state)

    busy = install(outside_seed(f, 2, 717))
    ui = details("Wes Brook", "working")
    assert_save(busy, world())
    capture("working", ui, busy)
    text_tap("Wait until 12:12")
    preview = dialog("Wait for Wes Brook")
    require_lines(preview, "15 minutes · 12:12", "Energy −1 · Food −1 · Fun −1 · Social −1")
    assert_save(busy, world())
    capture("phone-wait-preview", preview, busy)
    text_tap("Cancel")
    assert_details(dialog("Wes Brook · 40/100"), "working")
    assert_save(busy, world())
    cancel_details("busy-cancelled", busy)
    # Cold-load the saved life, then switch from Live to the My day tray.
    adb("shell", "am", "force-stop", PACKAGE)
    start_game()
    scroll_tap("Wait")
    options = dialog("Wait here")
    require_lines(options, "15 minutes · 12:12")
    text_tap("Wait")
    lunch = until(world, lambda s: s.get("minute") == 732, "lunch arrival")
    assert_save(dict(busy, minute=732, energy=79, food=49, fun=34, social=19, homeDirt=3,
                     homeCare="1,1234,28312049,-1,3,100,100,0,0,0"), lunch)
    ui = details("Wes Brook", "lunch")
    assert_save(lunch, world())
    capture("lunch", ui, lunch)
    text_tap("Call now")
    ui = dialog("Wes Brook · Active")
    require_lines(ui, "How is your day?")
    text_tap("Goodbye")
    until(nodes, lambda ns: any(map(is_playing, ns)), "cancelled call")
    cancelled = checkpoint()
    assert_save(lunch, cancelled)
    start_game(resume=True)
    capture("lunch-cancelled", nodes(), cancelled)

    # Cross the same noon boundary with a non-preset wait. The entire save
    # must equal the manual wait above, including the unspent conversation.
    short = install(outside_seed(f, 2, 719))
    details("Wes Brook", "working")
    text_tap("Wait until 12:12")
    preview = dialog("Wait for Wes Brook")
    require_lines(preview, "13 minutes · 12:12", "Energy −1 · Food −1 · Fun −1 · Social −1")
    assert_save(short, world())
    text_tap("Wait")
    reached = until(world, lambda v: v.get("minute") == 732, "exact contact wait")
    assert_save(lunch, reached)
    ui = dialog("Wes Brook · 40/100")
    assert_details(ui, "lunch")
    capture("phone-wait-complete", ui, reached)
    assert_save(reached, checkpoint())

    before = install(outside_seed(f, 2, 760))
    ui = details("Wes Brook", "before-call")
    assert_save(before, world())
    capture("before-call", ui, before)
    text_tap("Call now")
    ui = dialog("Wes Brook · Active")
    assert any("I remember talking about books with you." in line for line in lines(ui)), lines(ui)
    text_tap("How is your day?")
    dialog("What are you doing after this?")
    assert_save(before, world())
    text_tap("What are you doing after this?")
    reply = dialog("Wes Brook")
    assert_call_reply(reply)
    after = until(world, lambda s: s.get("minute") == 790, "call completed at 13:10")
    assert_call(before, after)
    capture("call-complete", reply, after)
    adb("shell", "am", "force-stop", PACKAGE)
    start_game()
    scroll_tap("Contacts")
    text_tap("Wes Brook · Active · 44/100")
    ui = dialog("Wes Brook · 44/100")
    require_lines(ui, "Current routine: On the way somewhere.", NEXT_WORK)
    capture("call-reloaded", ui, world())
    assert_save(after, captures["call-reloaded"]["save"])
    assert_save(after, checkpoint())

    outside = install(outside_seed(f, 5, 1005, appointment=True))
    ui = details("Cleo Woods", "appointment")
    assert_save(outside, world())
    capture("appointment", ui, outside)
    text_tap("Talk here")
    menu = dialog("People here")
    listing = next(n for n in menu if n.get("class") == "android.widget.ListView")
    rows = [n.get("text") for n in listing.iter("node") if n.get("text")]
    assert rows[0] == "Cleo Woods · Music lover · relationship 40", rows
    station = f["station"]["route"][-1]
    ready = until(world, lambda s: s.get("roomCell") == station, "occupied cafe Meet station arrival")
    assert_station(f, outside, ready)
    capture("station", menu, ready)
    text_tap(rows[0])
    ui = dialog("Cleo Woods · Music lover")
    require_lines(ui, "Say hello")
    assert_save(ready, world())
    text_tap("Say hello")
    dialog("I'm glad we ran into each other.")
    assert_save(ready, world())
    text_tap("I'm glad we ran into each other.")
    reply = dialog("Cleo Woods")
    require_lines(reply, "Meetup completed!", "Relationship: 45/100")
    completed = until(world, lambda s: s.get("minute") == 1035, "completed cafe appointment")
    assert_meetup(ready, completed)
    capture("meetup-complete", reply, completed)
    adb("shell", "am", "force-stop", PACKAGE)
    start_game()
    ui = until(nodes, lambda ns: cutaway(ns) is not None, "reloaded cafe")
    assert_save(completed, world())
    capture("meetup-reloaded", ui, world())
    assert_save(completed, checkpoint())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--fixture-only", action="store_true")
    mode.add_argument("--apk", type=Path, help="Packaged APK with adjacent source-commit.txt")
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    if args.apk and not (args.apk.is_file() and args.apk.with_name("source-commit.txt").is_file()):
        parser.error("--apk and adjacent source-commit.txt must both exist")
    output = args.output
    if output is None:
        if args.fixture_only:
            output = Path(tempfile.mkdtemp(prefix="agenda-evidence-"))
        else:
            from emulator_visual import OUT
            output = OUT
    output.mkdir(parents=True, exist_ok=True)
    results = {"native_runtime_executed": False}
    try:
        f = fixture(output)
        results.update(source_commit=f["source_commit"], fixture="agenda-fixture.json", fixture_validated=True)
        if args.apk:
            native(f, output, results, args.apk)
        assert_result(f, results, fixture_only=args.fixture_only)
        if args.fixture_only:
            print("Host agenda fixture validated. Installed APK not exercised.", output)
        else:
            results["passed"] = True
            print("Installed agenda regression PASS", results["verified_packaged_commit"], results["installed_apk_sha256"])
    except Exception as error:
        results.update(passed=False, error=repr(error))
        if results.get("verified_packaged_commit"):
            from emulator_backup import dump_ui
            from emulator_visual import adb
            for suffix, read in (("png", lambda: adb("exec-out", "screencap", "-p")), ("xml", dump_ui),
                                 ("logcat.txt", lambda: adb("logcat", "-d", "-t", "1800"))):
                try:
                    (output / ("agenda-failure." + suffix)).write_bytes(read())
                except (OSError, subprocess.SubprocessError):
                    pass
        raise
    finally:
        write_json(output / "agenda-results.json", results)


if __name__ == "__main__":
    main()
