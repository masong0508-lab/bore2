#!/usr/bin/env python3
"""Exercise a generated home doorway and conversation-limited offers on a debug emulator."""
import sys

if sys.flags.optimize:
    raise RuntimeError("AI fixtures require assertions; run Python without -O/-OO and unset PYTHONOPTIMIZE")

import argparse
import hashlib
import json
import re
import shutil
import subprocess
import tempfile
import time
import xml.etree.ElementTree as ET
from pathlib import Path

from emulator_ai import CPP, JAVA, ROOT, TEST


def write_json(path, value):
    path.write_text(json.dumps(value, indent=2, sort_keys=True) + "\n")


def fixture(output):
    with tempfile.TemporaryDirectory(prefix="bore-planning-") as directory:
        work = Path(directory)
        for name in ("ai_fixture", "planning_route_fixture"):
            subprocess.run(["cc", "-std=gnu11", "-O2", "-I" + str(ROOT / "ports/host/shim"),
                            "-I" + str(ROOT / "src"), "-I" + str(CPP), str(TEST / (name + ".c")),
                            str(CPP / "world_bridge.c"), str(ROOT / "src/bigmap.c"), "-o", str(work / name)],
                           check=True, timeout=120)
        native = subprocess.check_output([str(work / "ai_fixture")], timeout=60)
        candidates = work / "candidates"
        candidates.write_bytes(native)
        compiler = (["javac", "--release", "17"] if shutil.which("javac") else
                    ["java", "-m", "jdk.compiler/com.sun.tools.javac.Main", "-source", "17", "-target", "17"])
        subprocess.run(compiler + ["-Xlint:all", "-sourcepath", str(JAVA), "-d", str(work),
                                   str(TEST / "NavigationFixture.java")], check=True, timeout=60)
        selected = json.loads(subprocess.check_output(["java", "-cp", str(work), "com.bore2.game.NavigationFixture",
                                                       str(candidates), str(work / "planning_route_fixture")], timeout=60))
    validate_path(selected, selected["host_path"])
    selected["native_candidates_sha256"] = hashlib.sha256(native).hexdigest()
    selected["source_commit"] = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    files = [TEST / "ai_fixture.c", TEST / "planning_route_fixture.c", TEST / "NavigationFixture.java",
             TEST / "emulator_ai.py", Path(__file__).resolve(), ROOT / "src/bigmap.c", CPP / "world_bridge.c",
             ROOT / "ports/android/app/build.gradle", *sorted((JAVA / "com/bore2/game").glob("*.java"))]
    selected["source_sha256"] = {str(p.relative_to(ROOT)): hashlib.sha256(p.read_bytes()).hexdigest() for p in files}
    selected["tested_sources_modified"] = bool(subprocess.check_output(
        ["git", "status", "--porcelain", "--", *selected["source_sha256"]], cwd=ROOT).strip())
    write_json(output / "planning-fixture.json", selected)
    return selected


def validate_path(f, path):
    floor = set(f["walkable"])
    reserved = {f[k] for k in ("player", "entry", "stairs")}

    def neighbors(cell):
        for d, offset in enumerate((1, 18, -1, -18)):
            dest = cell + offset
            if dest not in floor or abs(dest % 18 - cell % 18) + abs(dest // 18 - cell // 18) != 1:
                continue
            if not (f["walls"][cell] & (1 << d) or f["walls"][dest] & (1 << ((d + 2) % 4))):
                yield dest

    def safe(blocked):
        seen = {f["player"]}
        pending = list(seen)
        while pending:
            for dest in neighbors(pending.pop()):
                if dest != blocked and dest not in seen:
                    seen.add(dest)
                    pending.append(dest)
        return (seen == floor - {blocked} and reserved <= seen and any(n in seen for n in neighbors(blocked))
                and all(seen.intersection(station) for station in f["stations"]))

    assert 3 <= len(path) <= 5 and set(path) <= floor and not {f["player"], f["stairs"]}.intersection(path), path
    assert f["entry"] in path[1:-1] and (path[0] % 18 <= f["split"]) != (path[-1] % 18 <= f["split"]), path
    assert len(set(path)) == len(path) and all(b in neighbors(a) for a, b in zip(path, path[1:])), path
    assert safe(path[0]) and safe(path[-1]) and all(not safe(cell) for cell in path[1:-1]), path


def until(read, predicate, label, timeout=35):
    end = time.monotonic() + timeout
    while time.monotonic() < end:
        try:
            value = read()
            if predicate(value):
                return value
        except (subprocess.CalledProcessError, ET.ParseError):
            pass
        time.sleep(.15)
    raise AssertionError("Timed out waiting for " + label)


def native(f, output, results):
    from emulator_backup import read_preferences, write_preferences
    from emulator_life import nodes, scroll_tap, tap, text_tap
    from emulator_visual import PACKAGE, adb, set_rotation

    if adb("shell", "getprop", "ro.kernel.qemu").strip() != b"1":
        raise RuntimeError("Seeding requires an emulator")
    set_rotation(0)
    results["native_runtime_executed"] = True
    package_path = adb("shell", "pm", "path", PACKAGE).decode().splitlines()[0].removeprefix("package:").strip()
    results["installed_apk_sha256"] = adb("shell", "sha256sum", package_path).decode().split()[0]
    results["android_sdk"] = adb("shell", "getprop", "ro.build.version.sdk").decode().strip()

    def world():
        return read_preferences("world_preview")

    def launch():
        adb("shell", "am", "start", "-W", "-n", PACKAGE + "/.MainActivity")
        until(nodes, lambda ns: any(n.get("text", "").startswith("BORE 2") for n in ns), "loaded game")

    def shot(name):
        (output / (name + ".png")).write_bytes(adb("exec-out", "screencap", "-p"))

    def panel(name, *expected):
        def read():
            return "\n".join(n.get("text", "") for n in nodes())
        value = until(read, lambda s: all(fragment in s for fragment in expected), name)
        (output / (name + ".txt")).write_text(value + "\n")
        shot(name)
        return value

    def install(count):
        adb("shell", "am", "force-stop", PACKAGE)
        adb("shell", "pm", "clear", PACKAGE)
        adb("shell", "run-as", PACKAGE, "mkdir", "-p", "shared_prefs")
        x, y = f["home"] & 65535, f["home"] >> 16
        contacts = f'{f["member"]},60,0,1,0,3;{f["contact"]},60,5,{count},405,2'
        values = {"seed": f["seed"], "worldGeneration": f["generation"], "x": x, "y": y, "radius": 8,
                  "lifeX": x, "lifeY": y, "homeX": x, "homeY": y, "day": 5, "lifeDay": 5, "minute": 480,
                  "funds": 317, "energy": 100, "food": 100, "fun": 70, "social": 70, "supplyStock": 5,
                  "roommate": f["member"], "household": f'1,{f["seed"]},{f["home"]},{f["member"]}',
                  "contacts": contacts, "homeCare": f'1,{f["seed"]},{f["home"]},{f["member"]},6,100,100,0,0,0',
                  "homeDirt": 6, "view3d": True, "crowdMotion": True,
                  "insideHome": True, "roomFloor": 0, "roomCell": f["player"]}
        write_preferences("world_preview", values)
        launch()
        state = until(world, lambda s: s.get("insideLot", -1) in range(1, 6), "validated home")
        for k in ("roommate", "homeCare", "household", "contacts", "roomCell"):
            assert state[k] == values[k], (k, state)
        assert state["homeDecor"] == f["decor"], "APK default furniture differs from generated fixture"
        return state

    def equal_except(a, b, allowed):
        diff = {k: (a.get(k), b.get(k)) for k in a.keys() | b.keys() if a.get(k) != b.get(k)}
        assert diff.keys() <= allowed, (diff, allowed)

    marker = "planning-fixture-" + str(time.monotonic_ns())

    def logs():
        trace = adb("logcat", "-d", "-v", "brief", "Bore2AI:D", "*:S").decode(errors="replace")
        return trace.partition(marker)[2]

    initial = install(3)
    text_tap("Home care")
    panel("planning-clean-intention", f["name"], "Next: " + f["clean_label"], "Cleanliness: 94/100")
    adb("shell", "log", "-t", "Bore2AI", marker)
    text_tap("Clean home")
    cleaned = until(world, lambda s: s.get("minute") == 510, "08:30 after Clean")
    assert cleaned["energy"] == 94 and cleaned["homeDirt"] == 0
    assert cleaned["homeCare"] == initial["homeCare"].replace(",6,100,100,", ",0,100,100,")
    equal_except(initial, cleaned, {"minute", "energy", "homeCare", "homeDirt"})
    member = f["member"]
    start = re.compile(rf"transit start id={member} from=(\d+) to=(\d+) hops=(\d+) path=([\d,]+)")
    until(logs, start.search, "resident transit start")
    shot("planning-passage")
    goal = re.compile(rf"resident goal id={member} cell=(\d+) service=2\b")
    trace = until(logs, goal.search, "resident arrival at hobby desk")
    (output / "planning-navigation-logcat.txt").write_text(trace)
    event = start.search(trace)
    path = [int(c) for c in event[4].split(",")]
    validate_path(f, path)
    assert (int(event[1]), int(event[2]), int(event[3])) == (path[0], path[-1], len(path)-1)
    arrival = re.search(rf"transit arrived id={member} to={path[-1]}\b", trace[event.end():])
    assert arrival and event.end() + arrival.end() <= goal.search(trace).start(), trace
    goal_cell = int(goal.search(trace)[1])
    assert goal_cell in f["stations"][2]
    shot("planning-hobby-arrival")
    text_tap("Home care")
    panel("planning-hobby-intention", f["name"], "Next: " + f["hobby_label"], "Cleanliness: 100/100")
    adb("shell", "input", "keyevent", "KEYCODE_BACK")
    # onPause commits in-memory state after the actual animation.
    adb("shell", "input", "keyevent", "KEYCODE_HOME")
    after = until(world, lambda s: s.get("weekend") is True, "onPause view and life checkpoint")
    equal_except(cleaned, after, {"weekend"})
    assert cleaned["day"] == after["day"] == 5
    results["navigation"] = {"path": path, "goal": goal_cell, "before": initial, "cleaned": cleaned, "after": after}

    def offer(count, date):
        install(count)
        text_tap("Exit home")
        before = until(world, lambda s: not s.get("insideHome"), "return to neighborhood")
        scroll_tap("Contacts")
        tap(lambda t: t.startswith(f["contact_name"] + " · "), "generated contact")
        text_tap("Arrange a meetup")
        text = panel("planning-offer-" + date.lower(), f["contact_name"], date + ",")
        equal_except(before, world(), set())
        return before, text

    control, today_text = offer(2, "Today")
    text_tap("Cancel")
    equal_except(control, world(), set())
    before, tomorrow_text = offer(3, "Tomorrow")
    text_tap("Confirm meetup")
    confirmed = until(world, lambda s: bool(s.get("meetup")), "saved meetup")
    assert confirmed["meetup"] == f["tomorrow_control"], confirmed
    equal_except(before, confirmed, {"meetup"})

    def offer_text(text, serialized):
        _, _, contact, place, _, start = map(int, serialized.split(","))
        assert contact == f["contact"]
        assert f"Block {place & 65535}, {place >> 16}" in text and f"{start//60:02}:{start%60:02}" in text, text

    offer_text(today_text, f["today_control"])
    offer_text(tomorrow_text, confirmed["meetup"])
    adb("shell", "am", "force-stop", PACKAGE)
    launch()
    scroll_tap("Contacts")
    text_tap("Meetup plan")
    restored = panel("planning-reloaded-plan", f["contact_name"], "Tomorrow,")
    offer_text(restored, confirmed["meetup"])
    text_tap("Cancel meetup")
    cancelled = until(world, lambda s: s.get("meetup") == "", "saved cancellation")
    equal_except(before, cancelled, set())
    adb("shell", "am", "force-stop", PACKAGE)
    launch()
    scroll_tap("Contacts")
    contact_list = panel("planning-reloaded-cancellation", "Your contacts", f["contact_name"])
    assert "meetup plan" not in contact_list.casefold()
    results["meetup"] = {"control": f["today_control"], "before": before, "confirmed": confirmed, "cancelled": cancelled}
    print("Android installed-APK planning PASS: generated doorway", path, "and tomorrow meetup", confirmed["meetup"], flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fixture-only", action="store_true")
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    output = args.output
    if output is None:
        if args.fixture_only:
            output = Path(tempfile.mkdtemp(prefix="planning-evidence-"))
        else:
            from emulator_visual import OUT
            output = OUT
    output.mkdir(parents=True, exist_ok=True)
    results = {"native_runtime_executed": False}
    try:
        selected = fixture(output)
        results["fixture_validated"] = True
        if args.fixture_only:
            print("Host planning fixture validated:", selected["name"], selected["host_path"],
                  selected["today_control"], selected["tomorrow_control"], flush=True)
        else:
            native(selected, output, results)
            results["passed"] = True
    except Exception as exc:
        results.update(passed=False, error=repr(exc))
        if results["native_runtime_executed"]:
            from emulator_visual import adb
            for name, cmd in [("planning-failure.png", ("exec-out", "screencap", "-p")),
                              ("planning-failure-logcat.txt", ("logcat", "-d", "-t", "1800"))]:
                try:
                    (output / name).write_bytes(adb(*cmd))
                except Exception:
                    pass
        raise
    finally:
        write_json(output / "planning-results.json", results)


if __name__ == "__main__":
    main()
