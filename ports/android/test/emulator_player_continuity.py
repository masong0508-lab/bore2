#!/usr/bin/env python3
"""Verify a real player furnishing route pauses behind the installed APK's Music dialog."""
import sys

if sys.flags.optimize:
    raise RuntimeError("Player continuity assertions require Python without -O/-OO or PYTHONOPTIMIZE")

import argparse
from contextlib import contextmanager
from pathlib import Path
import re
import subprocess
import tempfile
import time
import xml.etree.ElementTree as ET

from emulator_ai import ROOT, TEST
from emulator_ai_continuity import center, check_active_time, equal_except, fixture as continuity_fixture, sha256
from emulator_ai_planning import until, write_json


STEP_MS = 145
HOBBY = 2


def desk_start(f):
    # A real floor tile far from every usable side of the desk. The original
    # six steps could end before Android finished opening its first dialog.
    # Manhattan distance is a lower bound; the game still routes around walls.
    targets = [c for c in f["stations"][HOBBY] if c >= 0]
    floor = set(f["walkable"])
    assert targets and set(targets) <= floor
    def distance(cell):
        return min(abs(cell % 18 - t % 18) + abs(cell // 18 - t // 18) for t in targets)
    choices = floor - {f["entry"], f["stairs"]}
    cell = max(sorted(choices), key=distance)
    assert distance(cell) * STEP_MS >= 1500, ("insufficient travel time", cell, targets)
    return cell, distance(cell)


def tap_desk_then_music(adb, desk, music):
    # Both coordinates were read before the route. Avoid a second host round
    # trip while moving, preserving the real APK's touch and focus handling.
    adb("shell", "input tap %d %d && input tap %d %d" % (*desk, *music))


def fixture(output):
    # Keep the established continuity fixture file/schema intact. The new check
    # retains its own source manifest and reuses the same native generated home.
    with tempfile.TemporaryDirectory(prefix="bore-player-fixture-") as directory:
        selected = continuity_fixture(Path(directory))
    hashes = selected["source_sha256"]
    for name in ("emulator_player_continuity.py", "test_emulator_player_continuity.py",
                 "PlayerContinuityViewTest.java", "run_player_continuity.py"):
        path = TEST / name
        hashes[str(path.relative_to(ROOT))] = sha256(path)
    selected["tested_sources_modified"] |= bool(subprocess.check_output(
        ["git", "status", "--porcelain", "--untracked-files=all", "--", *hashes], cwd=ROOT).strip())
    selected["desk_start"], selected["desk_min_steps"] = desk_start(selected)
    write_json(output / "player-continuity-fixture.json", selected)
    return selected


def player_events(trace, marker):
    assert marker in trace, ("missing player trace marker", marker)
    current = trace.split(marker, 1)[1].split(marker + "-complete", 1)[0]
    pattern = (r"^[ \t]*(\d+\.\d+).*?\bplayer (start|paused|resumed|arrived) "
               r"action=(-?\d+) cell=(-?\d+) segment=(\d+) steps=(\d+) elapsed=(\d+)\b")
    return [dict(device_epoch=float(row[0]), event=row[1],
                 **dict(zip(("action", "cell", "segment", "steps", "elapsed"), map(int, row[2:]))))
            for row in re.findall(pattern, current, flags=re.M)]


def paused_route(events, start_cell):
    assert [event["event"] for event in events] == ["start", "paused"], events
    start, paused = events
    assert start["action"] == paused["action"] == HOBBY, events
    assert start["cell"] == start_cell and start["segment"] == start["elapsed"] == 0, events
    assert start["steps"] == paused["steps"] and start["steps"] > 1, events
    assert 0 <= paused["segment"] < paused["steps"] and paused["elapsed"] >= 0, events
    active = paused["segment"] * STEP_MS + paused["elapsed"]
    remaining = max(0, paused["steps"] * STEP_MS - active)
    assert active > 0 and remaining > 0, ("Music must interrupt a live route", events)
    return active, remaining


def completed_route(events, start_cell, use_cells):
    assert [event["event"] for event in events] == ["start", "paused", "resumed", "arrived"], events
    active, remaining = paused_route(events[:2], start_cell)
    _, paused, resumed, arrived = events
    for field in ("action", "cell", "segment", "steps", "elapsed"):
        assert paused[field] == resumed[field], ("resume changed suspended route", field, events)
    assert arrived["action"] == HOBBY and arrived["cell"] in use_cells, events
    assert arrived["steps"] == paused["steps"] and arrived["segment"] == arrived["steps"], events
    assert arrived["elapsed"] == 0, events
    assert (resumed["device_epoch"] - paused["device_epoch"]) * 1000 > paused["steps"] * STEP_MS, events
    return {"active_before_pause_ms": active, "remaining_active_ms": remaining,
            "observed_start_to_pause_ms": check_active_time(events[0], paused, active),
            "observed_resume_to_arrival_ms": check_active_time(resumed, arrived, remaining)}


def expected_hobby(before, cell):
    # The fixture starts at 10:00 without a roommate. This one-hour action
    # crosses neither a fun/social decay bucket nor a three-hour dirt bucket.
    assert before["minute"] == 600 and before["roommate"] == -1, before
    return dict(before, minute=660, energy=before["energy"]-8, food=before["food"]-3,
                fun=min(100, before["fun"]+25), skill3=min(4400, before["skill3"]+20), roomCell=cell)


@contextmanager
def player_trace(output, adb):
    path = output / "player-continuity-logcat.txt"
    marker = "player-continuity-" + str(time.monotonic_ns())
    with path.open("wb") as sink:
        process = subprocess.Popen(["adb", "logcat", "-T", "200", "-v", "epoch", "Bore2AI:D", "*:S"],
                                   stdout=sink, stderr=subprocess.STDOUT)

        def read():
            text = path.read_text(errors="replace")
            if process.poll() is not None:
                raise AssertionError("player logcat stopped: " + text)
            return text

        def wait(event, timeout=15):
            return until(lambda: player_events(read(), marker),
                         lambda rows: any(row["event"] == event for row in rows),
                         "player " + event, timeout=timeout)

        try:
            adb("shell", "log", "-t", "Bore2AI", marker)
            until(read, lambda text: marker in text, "player trace marker", timeout=5)
            yield wait, read, marker
            adb("shell", "log", "-t", "Bore2AI", marker + "-complete")
            until(read, lambda text: marker + "-complete" in text, "player trace end", timeout=5)
        finally:
            process.terminate()
            try:
                process.wait(timeout=5)
            except subprocess.TimeoutExpired:
                process.kill();process.wait(timeout=5)


def native(f, output, results, apk):
    from emulator_backup import bounds, read_preferences, write_preferences
    from emulator_life import enter_game, nodes
    from emulator_visual import PACKAGE, adb, set_rotation

    if adb("shell", "getprop", "ro.kernel.qemu").strip() != b"1":
        raise RuntimeError("Player continuity fixture is restricted to an Android emulator")
    adb("shell", "run-as", PACKAGE, "id")
    installed = adb("shell", "pm", "path", PACKAGE).decode().splitlines()
    base = next(line.removeprefix("package:") for line in installed if line.endswith("/base.apk"))
    digest = adb("shell", "sha256sum", base).decode().split()[0]
    results.update(installed_apk_sha256=digest, packaged_apk_sha256=sha256(apk),
                   android_sdk=adb("shell", "getprop", "ro.build.version.sdk").decode().strip())
    assert re.fullmatch("[0-9a-f]{64}", digest) and digest == results["packaged_apk_sha256"], results
    packaged_commit = apk.with_name("source-commit.txt").read_text().strip()
    checkout = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    assert packaged_commit == checkout == f["source_commit"], (packaged_commit, checkout, f["source_commit"])
    assert not f["tested_sources_modified"], "Local test/production tree differs from packaged commit"
    results["verified_packaged_commit"] = packaged_commit
    set_rotation(0)
    adb("shell", "am", "force-stop", PACKAGE)
    adb("shell", "pm", "clear", PACKAGE)
    adb("shell", "run-as", PACKAGE, "mkdir", "-p", "shared_prefs")
    x, y = f["home"] & 65535, f["home"] >> 16
    values = {"seed": f["seed"], "worldGeneration": f["generation"], "x": x, "y": y, "radius": 8,
              "lifeX": x, "lifeY": y, "homeX": x, "homeY": y, "day": 5, "lifeDay": 5, "minute": 600,
              "funds": 317, "energy": 100, "food": 35, "fun": 70, "social": 70, "skill3": 17,
              "supplyStock": 1, "roommate": -1, "household": "", "contacts": "", "homeDirt": 6,
              "homeCare": f'1,{f["seed"]},{f["home"]},-1,6,100,100,0,0,0',
              "view3d": True, "crowdMotion": False, "insideHome": True, "roomFloor": 0, "roomCell": f["desk_start"]}
    write_preferences("world_preview", values)
    adb("shell", "am", "start", "-W", "-n", PACKAGE + "/.MainActivity")
    enter_game()
    results["native_runtime_executed"] = True
    until(nodes, lambda ns: any(n.get("text") == "Home care" for n in ns), "restored player test home")

    def world():
        return read_preferences("world_preview")

    def button(snapshot, label):
        return next((node for node in snapshot if node.get("text", "").casefold() == label.casefold()
                     and node.get("enabled") == "true" and bounds(node)), None)

    def capture(label, snapshot):
        (output / ("player-continuity-" + label + "-ui.xml")).write_bytes(ET.tostring(snapshot[0]))
        (output / ("player-continuity-" + label + ".png")).write_bytes(adb("exec-out", "screencap", "-p"))

    # Music stays in the room header. Expose Desk in the tray first,
    # then derive BOTH touch coordinates from one idle snapshot.
    snapshot = None
    for attempt in range(7):
        snapshot = nodes()
        if button(snapshot, "Desk") is not None and button(snapshot, "Music") is not None:
            break
        if attempt == 6:
            raise AssertionError("Desk and Music controls unavailable in one pre-action UI snapshot")
        panel = next(node for node in snapshot if node.get("class") == "android.widget.ScrollView" and bounds(node))
        left, top, right, bottom = bounds(panel)
        adb("shell", "input", "swipe", str((left+right)//2), str(top+(bottom-top)*4//5),
            str((left+right)//2), str(top+(bottom-top)//5), "400")
    hobby_point = center(bounds(button(snapshot, "Desk")))
    music_point = center(bounds(button(snapshot, "Music")))
    capture("before", snapshot)
    before = until(world, lambda state: state.get("insideLot", -1) in range(1, 6), "validated player test interior")
    for key, value in values.items():
        assert before[key] == value, (key, value, before[key])
    assert before["homeDecor"] == f["decor"], "generated player fixture furniture changed"
    results.update(before=before, hobby_tap=hobby_point, music_tap=music_point,
                   coordinates_from_single_snapshot=True)

    with player_trace(output, adb) as (wait, read, marker):
        tap_desk_then_music(adb, hobby_point, music_point)
        # No UI dump, screenshot, preference read, sleep or log wait separates
        # the two taps. The captured pause event proves the route was still live.
        paused = wait("paused")
        active, remaining = paused_route(paused, before["roomCell"])
        assert paused[0]["steps"] >= f["desk_min_steps"], paused
        modal = until(nodes, lambda ns: button(ns, "Close") is not None
                      and any(n.get("content-desc") == "Music volume" for n in ns), "Music dialog owns focus")
        close_point = center(bounds(button(modal, "Close")))
        capture("paused", modal)
        during = world();equal_except(before, during)
        # Observe for longer than the entire unpaused route. A hidden action
        # would already have changed this complete persisted state on old code.
        time.sleep(max(1.2, paused[0]["steps"] * STEP_MS / 1000 + .3))
        during_later = world();equal_except(before, during_later)
        paused_route(player_events(read(), marker), before["roomCell"])
        results.update(during=during, during_later=during_later, action_silent_while_modal=True,
                       active_before_pause_ms=active, remaining_active_ms=remaining)
        adb("shell", "input", "tap", *map(str, close_point))
        ordered = wait("arrived")
        results.update(completed_route(ordered, before["roomCell"], f["stations"][HOBBY]))
        arrived = dict(before, roomCell=ordered[-1]["cell"])
        choices = until(nodes, lambda ns: any(n.get("text") == "Hobby desk" for n in ns), "hobby choices after route")
        equal_except(arrived, until(world, lambda state: state.get("roomCell") == arrived["roomCell"], "saved desk arrival"))
        def tap_row(snapshot, prefix):
            item = next(n for n in snapshot if n.get("text", "").startswith(prefix)
                        and n.get("enabled") == "true" and bounds(n))
            adb("shell", "input", "tap", *map(str, center(bounds(item))))
        capture("hobby-choices", choices)
        tap_row(choices, "Creative workshop ·")
        confirm = until(nodes, lambda ns: button(ns, "Do alone") is not None, "creative workshop confirmation")
        equal_except(arrived, world())
        tap_row(confirm, "Do alone")
        expected = expected_hobby(before, ordered[-1]["cell"])
        after = until(world, lambda state: state.get("minute") == 660, "exactly one HOBBY action saved")
        equal_except(expected, after)
        completed = until(nodes, lambda ns: button(ns, "Desk") is not None, "home after player arrival")
        capture("arrived", completed)
        stable = world();equal_except(expected, stable)
        ordered = player_events(read(), marker)
        completed_route(ordered, before["roomCell"], f["stations"][HOBBY])
        results.update(after=after, after_observation=stable, events=ordered, exact_once_completion=True)

    # Exercise the new playable activity in the same real installed APK.
    # It must not debit the life while choosing, solving or cancelling.
    def tap_exact(label):
        snapshot = until(nodes, lambda ns: button(ns, label) is not None, label)
        adb("shell", "input", "tap", *map(str, center(bounds(button(snapshot, label)))))

    def open_puzzle():
        tap_exact("Desk")
        choices = until(nodes, lambda ns: any(n.get("text") == "Hobby desk" for n in ns), "hobby choices")
        tap_row(choices, "Puzzle challenge ·")
        tap_exact("Do alone")
        return until(nodes, lambda ns: any(n.get("text") == "Lights out puzzle" for n in ns), "puzzle board")

    def board(snapshot):
        tiles = {}
        for node in snapshot:
            match = re.fullmatch(r"Tile ([1-9]): (on|off)", node.get("content-desc", ""))
            if match and bounds(node):
                tiles[int(match[1])-1] = (match[2] == "on", node)
        assert len(tiles) == 9, ("nine accessible tiles", tiles)
        return sum(1 << i for i, (lit, _) in tiles.items() if lit), tiles

    def flip(i):
        return sum(1 << j for j in range(9)
                   if abs(i%3-j%3) + abs(i//3-j//3) <= 1)

    def solve(mask):
        for size in range(8):
            for candidate in range(512):
                if candidate.bit_count() != size:
                    continue
                remaining = mask
                for i in range(9):
                    if candidate & (1 << i):
                        remaining ^= flip(i)
                if not remaining:
                    return [i for i in range(9) if candidate & (1 << i)]
        raise AssertionError("No solution within seven moves")

    puzzle_before = world()
    first = open_puzzle()
    initial, _ = board(first)
    assert initial and button(first, "Finish") is None, "unfinished puzzle cannot award rewards"
    equal_except(puzzle_before, world())
    tap_exact("Cancel")
    until(nodes, lambda ns: button(ns, "Desk") is not None, "home after puzzle cancellation")
    equal_except(puzzle_before, world())
    snapshot = open_puzzle()
    mask, tiles = board(snapshot)
    assert mask == initial, "cancelled round must not change the seeded puzzle"
    capture("puzzle-before", snapshot)
    moves = solve(mask)
    for cell in moves:
        adb("shell", "input", "tap", *map(str, center(bounds(tiles[cell][1]))))
        mask ^= flip(cell)
        snapshot = until(nodes, lambda ns: board(ns)[0] == mask, "puzzle move")
        _, tiles = board(snapshot)
        equal_except(puzzle_before, world())
    assert mask == 0 and button(snapshot, "Finish") is not None, "solved round can finish"
    capture("puzzle-solved", snapshot)
    tap_exact("Finish")
    expected_puzzle = dict(puzzle_before, minute=705,
                           energy=puzzle_before["energy"]-6, food=puzzle_before["food"]-3,
                           fun=min(100, puzzle_before["fun"]+18),
                           skill1=min(4400, puzzle_before["skill1"]+34))
    puzzle_after = until(world, lambda state: state.get("minute") == 705, "solved puzzle reward")
    equal_except(expected_puzzle, puzzle_after)
    until(nodes, lambda ns: button(ns, "Desk") is not None, "home after puzzle")
    equal_except(expected_puzzle, world())
    results.update(puzzle_before=puzzle_before, puzzle_after=puzzle_after,
                   puzzle_moves=len(moves), puzzle_cancel_preserved=True, puzzle_reward_once=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fixture-only", action="store_true")
    parser.add_argument("--output", type=Path)
    parser.add_argument("--apk", type=Path, help="Installed APK and adjacent source-commit.txt must match this checkout")
    args = parser.parse_args()
    if not args.fixture_only and args.apk is None:
        parser.error("--apk and its adjacent source-commit.txt are required for an installed-APK run")
    output = args.output
    if output is None:
        if args.fixture_only:
            output = Path(tempfile.mkdtemp(prefix="player-continuity-evidence-"))
        else:
            from emulator_visual import OUT
            output = OUT
    output.mkdir(parents=True, exist_ok=True)
    results = {"native_runtime_executed": False}
    try:
        f = fixture(output)
        results.update(source_commit=f["source_commit"], fixture_validated=True, fixture="player-continuity-fixture.json")
        if args.fixture_only:
            print("Generated player-continuity fixture validated; installed APK not exercised.")
            return
        native(f, output, results, args.apk)
        results["passed"] = True
        print("Installed Android player continuity PASS:", results["verified_packaged_commit"], results["installed_apk_sha256"])
    except Exception as error:
        results.update(passed=False, error=repr(error))
        if results.get("verified_packaged_commit"):
            from emulator_backup import dump_ui
            from emulator_visual import adb
            for name, command in (("failure.png", ("exec-out", "screencap", "-p")),
                                  ("failure-logcat.txt", ("logcat", "-d", "-t", "1800"))):
                try:
                    (output / ("player-continuity-" + name)).write_bytes(adb(*command))
                except (subprocess.SubprocessError, OSError):
                    pass
            try:
                (output / "player-continuity-failure-ui.xml").write_bytes(dump_ui())
            except (subprocess.SubprocessError, OSError):
                pass
        raise
    finally:
        write_json(output / "player-continuity-results.json", results)


if __name__ == "__main__":
    main()
