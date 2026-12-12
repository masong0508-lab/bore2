#!/usr/bin/env python3
"""Check interrupted resident motion, queued talk and social memory in the installed debug APK."""
import sys

if sys.flags.optimize:
    raise RuntimeError("Continuity assertions require Python without -O/-OO or PYTHONOPTIMIZE")

import argparse
from contextlib import contextmanager
import hashlib
from pathlib import Path
import re
import subprocess
import tempfile
import time

from emulator_ai import ROOT, TEST, fixture as household_fixture
from emulator_ai_planning import fixture as doorway_fixture, until, validate_path, write_json


def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def fixture(output):
    with tempfile.TemporaryDirectory(prefix="bore-continuity-") as directory:
        household = household_fixture(Path(directory))
        doorway = doorway_fixture(Path(directory))
    for key in ("seed", "generation", "home", "member", "name", "source_commit", "native_candidates_sha256"):
        assert household[key] == doorway[key], (key, household[key], doorway[key])
    assert (doorway["seed"], doorway["generation"], household["trait"]) == (1234, 9, 10)
    hashes = {**household["source_sha256"], **doorway["source_sha256"]}
    # Cover APK source sets (Java, JNI, resources, CMake), Gradle configuration,
    # and the packaged soundtrack's inputs. Build and evidence directories sit
    # outside these source paths and do not affect the dirty-source check.
    apk_inputs = [
        "ports/android/app/src", "ports/android/app/build.gradle", "ports/android/build.gradle",
        "ports/android/settings.gradle", "ports/android/gradle.properties", "ports/android/gradle",
        ".github/workflows/build-android.yml", "tools/prepare_android_music.py", "tools/preserve_soundtrack.py",
        "tools/band_score_guard.py", "tools/neighborhood_music.py", "tools/living_score.py",
        "tools/content_spu.c", "tools/dsmusic/adpcm.c", "tools/dsmusic/adpcm.h",
        "src/band_roles.inc", "assets/SONGS.BIN", "assets/songs.inc", "assets/dsmusic.bin",
    ]
    names = subprocess.check_output(
        ["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard", "--", *apk_inputs], cwd=ROOT)
    for name in names.decode().split("\0"):
        if name:
            hashes[name] = sha256(ROOT / name)
    # Discover shared headers outside the app tree from the fixture and production
    # native units. jni_world.c only includes local headers from its own source set
    # and the NDK's jni.h, which is not part of this checkout.
    deps = subprocess.check_output(
        ["cc", "-MM", "-MT", "fixture", "-Iports/host/shim", "-Isrc", "-Iports/android/app/src/main/cpp",
         "ports/android/test/ai_fixture.c", "ports/android/test/planning_route_fixture.c",
         "ports/android/app/src/main/cpp/world_bridge.c", "ports/android/app/src/main/cpp/scene_mesh.c",
         "src/bigmap.c"], cwd=ROOT, text=True, timeout=30)
    for token in deps.split():
        if token.endswith((".h", ".c")):
            hashes[token] = sha256(ROOT / token)
    for name in ("emulator_ai_continuity.py", "emulator_life.py", "emulator_backup.py",
                 "emulator_visual.py", "emulator_evidence.py"):
        path = TEST / name
        hashes[str(path.relative_to(ROOT))] = sha256(path)
    doorway.update(source_sha256=hashes, household=household["household"], trait=household["trait"])
    doorway["tested_sources_modified"] = bool(subprocess.check_output(
        ["git", "status", "--porcelain", "--untracked-files=all", "--", *hashes, *apk_inputs], cwd=ROOT).strip())
    write_json(output / "continuity-fixture.json", doorway)
    return doorway


def center(box):
    x, y, right, bottom = box
    return (x + right) // 2, (y + bottom) // 2


def cell_center(f, box, density, cell):
    # InteriorView.open measures the whole generated floor, including furniture.
    floor = [i for i, value in enumerate(f["raw_interior"][3:]) if value == 1]
    xs, ys = [i % 18 for i in floor], [i // 18 for i in floor]
    cols, rows = max(xs) - min(xs) + 1, max(ys) - min(ys) + 1
    left, top, right, bottom = box
    pad = max(10, density * 12 / 160)
    tile = min((right - left - 2 * pad) / cols, (bottom - top - 2 * pad) / rows)
    assert cell in floor and tile > 0, (cell, box, density)
    return (round((left + right) / 2 + tile * (cell % 18 - min(xs) + 0.5 - cols / 2)),
            round((top + bottom) / 2 + tile * (cell // 18 - min(ys) + 0.5 - rows / 2)))


def equal_except(before, after, allowed=()):
    delta = {k: (before.get(k), after.get(k)) for k in before.keys() | after.keys()
             if before.get(k) != after.get(k)}
    assert set(delta) <= set(allowed), (delta, allowed)


def check_clean(before, after, f, walked):
    expected = dict(before, minute=510, energy=94, homeDirt=0,
                    homeCare=f'1,{f["seed"]},{f["home"]},{f["member"]},0,100,100,0,0,0')
    equal_except(expected, after, {"roomCell"} if walked else set())


@contextmanager
def motion_trace(output, case, adb):
    """Read the narrow tag continuously. Never launch an adb/UI dump to detect a frame."""
    path = output / ("continuity-" + case + "-logcat.txt")
    marker = "continuity-" + case + "-" + str(time.monotonic_ns())
    with path.open("wb") as sink:
        process = subprocess.Popen(["adb", "logcat", "-T", "200", "-v", "epoch",
                                    "Bore2AI:D", "*:S"], stdout=sink, stderr=subprocess.STDOUT)
        def read():
            return path.read_text(errors="replace")

        def wait(pattern, timeout=20, after=0):
            expression = re.compile(pattern)
            end = time.monotonic() + timeout
            while time.monotonic() < end:
                trace = read()
                if process.poll() is not None:
                    raise AssertionError(f"logcat stopped during {case}: {trace}")
                match = expression.search(trace.partition(marker)[2], after)
                if match:
                    return match
                time.sleep(.008)
            raise AssertionError(f"Timed out in {case} waiting for {pattern}. Trace: {read()}")

        try:
            adb("shell", "log", "-t", "Bore2AI", marker)
            until(read, lambda trace: marker in trace, case + " logcat marker", timeout=5)
            yield wait, marker
            adb("shell", "log", "-t", "Bore2AI", marker + "-complete")
            wait(re.escape(marker + "-complete"), timeout=5)
        finally:
            process.terminate()
            try:
                process.wait(timeout=5)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait(timeout=5)


def events(output, case, member, marker):
    trace = (output / ("continuity-" + case + "-logcat.txt")).read_text()
    trace = trace.split(marker, 1)[1].split(marker + "-complete", 1)[0]
    expression = rf"^[ \t]*(\d+\.\d+).*?\btransit (\w+) id={member}\b([^\n]*)"
    return [{"device_epoch": float(timestamp), "event": name, "data": payload.strip()}
            for timestamp, name, payload in re.findall(expression, trace, flags=re.M)]


def visible(path, elapsed):
    return path[min(len(path) - 1, (elapsed + 160) // 320)]


def queue_tap_plan(path, sent_ms, queued_elapsed_ms, observed_ms):
    # All host times are offsets from observing this step's start. Subtracting
    # the first tap's actual send time from its device elapsed time accounts for
    # both log observation and input delivery, without comparing clock origins.
    offset = queued_elapsed_ms - sent_ms
    assert 0 <= sent_ms <= observed_ms and offset >= 0, ("invalid touch calibration", sent_ms, queued_elapsed_ms, observed_ms)
    # Use the last interior waypoint. Its nearest-cell interval spans +/-160 ms.
    # Allow one 80 ms drawing callback for the new waypoint to have been painted.
    center = (len(path) - 2) * 320
    window = [center - 160 + 80, center + 160]
    # A late observation can still hit the same waypoint before it changes.
    send = max(observed_ms, sum(window) // 2 - offset)
    assert send + offset < window[1], ("no time to aim second tap on this transit", observed_ms, send, window, offset)
    return {"tapped_cell": path[-2], "input_offset_ms": offset, "expected_painted_window_ms": window,
            "planned_send_ms": send}


def check_active_time(start, end, expected_ms):
    actual_ms = round((end["device_epoch"] - start["device_epoch"]) * 1000)
    # Log emission can straddle the uptime sample. Allow 10 ms early and 250 ms
    # late for emulator scheduling (about three 80 ms animation callbacks).
    assert expected_ms - 10 <= actual_ms <= expected_ms + 250, (start, end, actual_ms, expected_ms)
    return actual_ms


def native(f, output, results, apk):
    from emulator_backup import bounds, read_preferences, write_preferences
    from emulator_life import enter_game, nodes, tap, text_tap
    from emulator_visual import PACKAGE, adb, set_rotation

    # Never clear or seed a physical device, even if a debuggable package is installed.
    if adb("shell", "getprop", "ro.kernel.qemu").strip() != b"1":
        raise RuntimeError("Continuity fixtures require an emulator")
    adb("shell", "run-as", PACKAGE, "id")
    paths = adb("shell", "pm", "path", PACKAGE).decode().splitlines()
    base = next(line.removeprefix("package:") for line in paths if line.endswith("/base.apk"))
    digest = adb("shell", "sha256sum", base).decode().split()[0]
    assert re.fullmatch("[0-9a-f]{64}", digest), digest
    results.update(installed_apk_sha256=digest, android_sdk=adb(
        "shell", "getprop", "ro.build.version.sdk").decode().strip())
    results["packaged_apk_sha256"] = sha256(apk)
    packaged_commit = apk.with_name("source-commit.txt").read_text().strip()
    checkout = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    assert digest == results["packaged_apk_sha256"], ("installed/package APK mismatch", digest, results)
    assert packaged_commit == checkout == f["source_commit"], ("package/checkout/fixture commit mismatch",
                                                               packaged_commit, checkout, f["source_commit"])
    assert not f["tested_sources_modified"], "Local test/production tree differs from packaged commit"
    results["verified_packaged_commit"] = packaged_commit
    set_rotation(0)
    density = int(re.findall(r"(?:Physical|Override) density: (\d+)", adb("shell", "wm", "density").decode())[-1])
    member, name = f["member"], f["name"]
    contact, contact_name = f["contact"], f["contact_name"]
    memory = "I remember talking about books with you."

    def world():
        return read_preferences("world_preview")

    def launch(*, resume=False):
        adb("shell", "am", "start", "-W", "-n", PACKAGE + "/.MainActivity")
        enter_game(resume=resume)
        results["native_runtime_executed"] = True
        until(nodes, lambda ns: any(n.get("text", "") == "Home care" for n in ns), "restored home controls")

    def install(minute=480, meal=False, contact_record="60,5,3,405,2"):
        adb("shell", "am", "force-stop", PACKAGE)
        adb("shell", "pm", "clear", PACKAGE)
        adb("shell", "run-as", PACKAGE, "mkdir", "-p", "shared_prefs")
        x, y = f["home"] & 65535, f["home"] >> 16
        care = f'1,{f["seed"]},{f["home"]},{member},6,100,{51 if meal else 100},0,0,0'
        values = {"seed": f["seed"], "worldGeneration": f["generation"], "x": x, "y": y,
                  "radius": 8, "lifeX": x, "lifeY": y, "homeX": x, "homeY": y, "day": 5, "lifeDay": 5,
                  "minute": minute, "funds": 317, "energy": 100, "food": 35, "fun": 70, "social": 70,
                  "supplyStock": 1, "roommate": member, "household": f["household"], "homeCare": care,
                  "contacts": f"{member},60,4,1,405,5;{contact},{contact_record}", "homeDirt": 6,
                  "view3d": True, "crowdMotion": not meal, "insideHome": True, "roomFloor": 0, "roomCell": f["player"]}
        write_preferences("world_preview", values)
        launch()
        state = until(world, lambda s: s.get("insideLot", -1) in range(1, 6), "validated interior")
        for key in values:
            assert state[key] == values[key], (key, values[key], state[key])
        assert state["homeDecor"] == f["decor"]
        return state

    def shot(label):
        (output / ("continuity-" + label + ".png")).write_bytes(adb("exec-out", "screencap", "-p"))

    def panel(label, *fragments):
        def text(ns):
            return "\n".join(n.get("text", "") for n in ns if n.get("text"))
        snapshot = until(nodes, lambda ns: all(s.casefold() in text(ns).casefold() for s in fragments), label)
        (output / ("continuity-" + label + ".txt")).write_text(text(snapshot) + "\n")
        shot(label)
        return snapshot

    def button(ns, label):
        return next(n for n in ns if n.get("text", "").casefold() == label.casefold() and bounds(n))

    def at(point):
        adb("shell", "input", "tap", *map(str, point))

    def checkpoint():
        adb("shell", "input", "keyevent", "KEYCODE_HOME")
        return until(world, lambda s: s.get("weekend") is True, "onPause save")

    def motion(case):
        initial = install()
        home = nodes()
        care_point = center(bounds(button(home, "Home care")))
        interior = next(n for n in home if n.get("content-desc", "").startswith("Home cutaway."))
        box = bounds(interior)
        assert box
        at(care_point)
        dialog = panel(case + "-before", name, "Next: " + f["clean_label"], "Cleanliness: 94/100")
        clean_point = center(bounds(button(dialog, "Clean home")))
        record = results[case] = {"before": initial, "care_button": care_point, "cutaway": box,
                                   "display_density_dpi": density}
        with motion_trace(output, case, adb) as (wait, marker):
            at(clean_point)
            start = wait(rf"transit start id={member} from=(\d+) to=(\d+) hops=(\d+) path=([\d,]+)")
            observed = time.monotonic()
            path = [int(v) for v in start[4].split(",")]
            assert (int(start[1]), int(start[2]), int(start[3])) == (path[0], path[-1], len(path)-1)
            validate_path(f, path)
            record["path"] = path
            duration = (len(path)-1) * 320
            arrival = rf"transit arrived id={member} to={path[-1]}\b"
            if case == "pause":
                at(care_point)
                paused = wait(rf"transit paused id={member} elapsed=(\d+) cell=(\d+)")
                elapsed, cell = map(int, paused.groups())
                assert 0 < elapsed < duration and visible(path, elapsed) == cell, (path, paused.group())
                panel("paused-home-care", name, "Next: " + f["hobby_label"], "Cleanliness: 100/100")
                check_clean(initial, world(), f, False)
                text_tap("Close")
                wait(rf"transit resumed id={member} elapsed={elapsed} cell={cell}\b")
                arrived = wait(arrival)
                goal = wait(rf"resident goal id={member} cell=(\d+) service=2\b", after=arrived.end())
                assert int(goal[1]) in f["stations"][2], goal.group()
                record["goal"] = int(goal[1])
                shot("resumed-arrival")
                record.update(paused_elapsed_ms=elapsed, paused_cell=cell)
            else:
                # Queue a walk to the player's own tile. It remains pending
                # while we measure its real touch delivery and replace it with TALK.
                def host_ms():
                    return round((time.monotonic() - observed) * 1000)

                queue_event = rf"transit queued id={member} elapsed=(\d+) cell=(-?\d+) action=(-?\d+) target=(-?\d+)\b"
                player = initial["roomCell"]
                walk_point = cell_center(f, box, density, player)
                calibration = record["calibration_walk"] = {"target": player, "tap_coordinates": walk_point}
                calibration["host_send_ms"] = host_ms()
                at(walk_point)
                calibration["host_return_ms"] = host_ms()
                walk = wait(queue_event, after=start.end())
                walk_elapsed, walk_cell, action, target = map(int, walk.groups())
                calibration.update(host_observed_ms=host_ms(), device_elapsed_ms=walk_elapsed, painted_cell=walk_cell,
                                   queued_action=action, queued_target=target)
                assert 0 <= walk_elapsed < duration and walk_cell in path and (action, target) == (-1, player), walk.group()
                plan = queue_tap_plan(path, calibration["host_send_ms"], walk_elapsed, calibration["host_observed_ms"])
                record.update(plan)
                target = plan["tapped_cell"]
                point = cell_center(f, box, density, target)
                record["tap_coordinates"] = point
                send_at = observed + plan["planned_send_ms"] / 1000
                time.sleep(max(0, send_at - time.monotonic()))
                record["talk_host_send_ms"] = host_ms()
                predicted = record["talk_host_send_ms"] + plan["input_offset_ms"]
                assert predicted < plan["expected_painted_window_ms"][1], ("missed second tap deadline", record)
                at(point)
                record["talk_host_return_ms"] = host_ms()
                queued = wait(queue_event, after=walk.end())
                elapsed, cell, action, resident = map(int, queued.groups())
                record.update(queued_elapsed_ms=elapsed, painted_cell=cell, queued_action=action, queued_target=resident)
                # The actual painted cell and queued identity prove the hit.
                assert walk_elapsed <= elapsed < duration and cell == target and (action, resident) == (-5, member), queued.group()
                wait(arrival)
                wait(rf"transit dispatch id={member} elapsed={duration} cell={path[-1]} action=-5 target={member}\b")
                panel("queued-conversation", name + " · Neat", memory, "Books and stories", "Goodbye")
                before_cancel = world()
                check_clean(initial, before_cancel, f, True)
                text_tap("Goodbye")
                panel("queue-cancelled", "Home care", "Exit home")
                equal_except(before_cancel, world())
            after = checkpoint()
            assert after["weekend"] is True
            check_clean(dict(initial, weekend=True), after, f, case == "queue")
            record["after"] = after
        ordered = events(output, case, member, marker)
        record["events"] = ordered
        wanted = ["start", "paused", "resumed", "arrived"] if case == "pause" else ["start", "queued", "queued", "arrived", "dispatch"]
        assert [e["event"] for e in ordered] == wanted, ordered
        if case == "pause":
            assert 1000 * (ordered[2]["device_epoch"] - ordered[1]["device_epoch"]) > duration, ordered
            record["start_to_pause_ms"] = check_active_time(ordered[0], ordered[1], record["paused_elapsed_ms"])
            record["resume_to_arrival_ms"] = check_active_time(ordered[2], ordered[3], duration - record["paused_elapsed_ms"])
        else:
            record["start_to_arrival_ms"] = check_active_time(ordered[0], ordered[3], duration)

    motion("pause")
    motion("queue")

    def contact_detail(label, who, affinity, local, reason, enabled, greeting=None):
        approach = world()
        text_tap("Phone")
        until(nodes, lambda ns: any(n.get("text") == "Your contacts" for n in ns), "phone contact list")
        saved = world()
        equal_except(approach, saved, {"roomCell"})
        tap(lambda text: text.startswith(who + " · "), "contact " + who)
        channel, action = ("Local conversation", "Talk here") if local else ("Phone call", "Call now")
        snapshot = panel(label, f"{who} · {affinity}/100", channel, reason, "Arrange a meetup")
        assert button(snapshot, action).get("enabled") == str(enabled).lower(), (label, action)
        equal_except(saved, world())
        if enabled:
            text_tap(action)
            panel(label + "-conversation", who + " · ", greeting, "Books and stories", "Goodbye")
            text_tap("Goodbye")
        else:
            text_tap("Back")
            text_tap("Close")
        panel(label + "-cancelled", "Home care", "Exit home")
        equal_except(saved, world())
        results.setdefault("readiness", {})[label] = {"channel": channel, "reason": reason,
                                                     "enabled": enabled, "cancel_save_unchanged": True}

    # Reuse the queue household's exhausted non-roommate contact.
    launch(resume=True)
    contact_detail("daily-limit", contact_name, 60, False, "Daily conversation limit reached.", False)
    install(meal=True, contact_record="60,5,1,470,2")
    contact_detail("cooldown", contact_name, 60, False, "Conversation cooldown until 08:20.", False)
    text_tap("Kitchen")
    panel("meal-options", "Cook at home", "Cook with " + name)
    before = world()
    text_tap("Cancel")
    panel("meal-cancelled", "Home care", "Exit home")
    equal_except(before, world())
    text_tap("Kitchen")
    text_tap("Cook with " + name)
    after = until(world, lambda s: s.get("minute") == 510, "shared meal committed at 08:30")
    # One pantry serving + $5 buys the second. The generated Neat resident
    # favors Cooking (+8). 08:00–08:30 crosses no passive decay boundary.
    expected = dict(before, minute=510, funds=312, supplyStock=0, food=80, fun=75, social=86,
                    skill4=before["skill4"] + 12, skill6=before["skill6"] + 8,
                    contacts=f"{member},68,5,1,480,5;{contact},60,5,1,470,2",
                    homeCare=f'1,{f["seed"]},{f["home"]},{member},6,100,91,0,1,2')
    equal_except(expected, after)
    saved = checkpoint()
    equal_except(after, saved, {"weekend"})
    adb("shell", "am", "force-stop", PACKAGE)
    launch()
    equal_except(saved, world())
    text_tap("Home care")
    panel("reloaded-meal", name, "Food 91/100", "Meals: 1", "Last task: Had a meal")
    text_tap("Close")
    contact_detail("reloaded-memory", name, 68, True, "Ready to talk.", True, memory)
    # This contact is already a friend and remembers the exercise conversation.
    contact_detail("ready-phone", contact_name, 60, False, "Ready to talk.", True,
                   "It's good to catch up on the phone. I remember talking about exercise with you.")
    after_reload = world()
    equal_except(saved, after_reload, {"roomCell"})
    results["shared_meal"] = {"before": before, "after": after, "reloaded": after_reload}
    install(minute=120, meal=True, contact_record="60,4,1,405,2")
    contact_detail("sleeping", contact_name, 60, False, "They're sleeping right now.", False)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fixture-only", action="store_true")
    parser.add_argument("--output", type=Path)
    parser.add_argument("--apk", type=Path, help="Verify the installed APK against this package and its adjacent source-commit.txt")
    args = parser.parse_args()
    if not args.fixture_only and args.apk is None:
        parser.error("--apk and its adjacent source-commit.txt are required for an installed-APK run")
    output = args.output
    if output is None:
        if args.fixture_only:
            output = Path(tempfile.mkdtemp(prefix="continuity-evidence-"))
        else:
            from emulator_visual import OUT
            output = OUT
    output.mkdir(parents=True, exist_ok=True)
    results = {"native_runtime_executed": False}
    try:
        f = fixture(output)
        results.update(source_commit=f["source_commit"], fixture_validated=True, fixture="continuity-fixture.json")
        if args.fixture_only:
            print("Host continuity fixture validated. Installed APK not exercised.", f["name"], f["host_path"])
            return
        native(f, output, results, args.apk)
        results["passed"] = True
        print("Installed Android continuity PASS:", results["verified_packaged_commit"], results["installed_apk_sha256"])
    except Exception as error:
        results.update(passed=False, error=repr(error))
        if results.get("verified_packaged_commit"):
            from emulator_backup import dump_ui
            from emulator_visual import adb
            for filename, command in (("failure.png", ("exec-out", "screencap", "-p")),
                                      ("failure-logcat.txt", ("logcat", "-d", "-t", "1800"))):
                try:
                    (output / ("continuity-" + filename)).write_bytes(adb(*command))
                except (subprocess.SubprocessError, OSError):
                    pass
            try:
                (output / "continuity-failure-ui.xml").write_bytes(dump_ui())
            except (subprocess.SubprocessError, OSError):
                pass
        raise
    finally:
        write_json(output / "continuity-results.json", results)


if __name__ == "__main__":
    main()
