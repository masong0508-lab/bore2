#!/usr/bin/env python3
"""Verify actual household arrivals, Wait partitions and a cold reload in the packaged APK."""
import sys

if sys.flags.optimize:
    raise RuntimeError("Care assertions require Python without -O/-OO or PYTHONOPTIMIZE")

import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess

from emulator_ai import generate_household
from emulator_ai_agenda import lines
from emulator_ai_planning import until, write_json
from emulator_ai_venue import assert_save, git, source_manifest, sources_modified, verify_package

EXTRA_INPUTS = ("ai_fixture.c", "AIFixture.java", "CareFixture.java", "emulator_ai_care.py",
                "test_emulator_ai_care.py", "emulator_ai_agenda.py")
NATIVE_DIGEST = "c1db4235a6a11a4ad2934659923564a77d14260cf9f22cb6ecf5914a2c86be8f"
HOUSEHOLD = "1,1234,27787755,27656683"
# Literal oracle independent of HomeCare, the schedule adapter and LifeRules.waitNeeds.
# Each row gives the six care fields, then the player's energy, food, fun and social.
OUTCOMES = {
    "lunch-726": ("33,92,10,0,0,0", 100, 100, 70, 70),
    "lunch-741": ("33,92,10,0,0,0", 100, 100, 70, 70),
    "lunch-756": ("33,92,50,0,1,2", 100, 99, 70, 70),
    "lunch-786": ("33,84,42,0,1,2", 99, 98, 70, 70),
    "long-786": ("33,84,42,0,1,2", 99, 98, 70, 70),
    "dirty-726": ("33,100,100,0,0,0", 100, 100, 70, 70),
    "dirty-741": ("33,100,100,0,0,0", 100, 100, 70, 70),
    "dirty-756": ("33,100,100,0,0,0", 100, 99, 70, 70),
    "dirty-786": ("33,92,92,0,0,0", 99, 98, 70, 70),
    "home-1257": ("30,100,10,0,0,0", 100, 100, 70, 70),
    "home-1272": ("33,92,42,0,1,2", 99, 99, 70, 69),
    "healthy-1257": ("6,100,100,0,0,0", 100, 100, 70, 70),
    "healthy-1272": ("9,92,92,0,0,0", 99, 99, 70, 69),
}
CAPTURES = {
    "long-start": "lunch-726", "long-preview": "lunch-726", "long-end": "long-786",
    "long-normalized": "long-786", "split-start": "lunch-726", "split-waypoint": "lunch-741",
    "split-preview": "lunch-741", "split-arrived": "lunch-756", "split-reloaded": "lunch-756",
    "split-household": "lunch-756-inside", "split-care": "lunch-756-inside",
    "split-normalized": "lunch-756", "split-end": "lunch-786",
    "dirty-start": "dirty-726", "dirty-waypoint": "dirty-741", "dirty-lunch": "dirty-756",
    "dirty-end": "dirty-786", "home-start": "home-1257", "home-end": "home-1272",
    "healthy-start": "healthy-1257", "healthy-end": "healthy-1272",
}
PANELS = {
    "long-preview": ("Wait here", "60 minutes · 13:06", "Energy −1 · Food −2 · Fun −0 · Social −0"),
    "split-preview": ("Wait here", "15 minutes · 12:36", "Energy −0 · Food −1 · Fun −0 · Social −0"),
    "split-household": ("Household", "Dale Dale · Neat", "Lunch · Block 494, 424", "Relationship 60/100",
                        "Rent: $8/day after roommate contribution."),
    "split-care": ("Home care", "Cleanliness: 67/100", "Home comfort is normal.", "Dale Dale",
                   "Energy 92/100 · Food 50/100", "Chores completed: 0 · Meals: 1", "Last task: Had a meal",
                   "Roommates manage their own meals and contribute to cleaning while at home."),
}


def validate_fixture(f):
    assert (f["seed"], f["generation"], f["home"], f["lot"], f["entry"], f["floors"],
            f["member"], f["name"], f["trait"], f["household"], f["route"]) == (
        1234, 9, 27787755, 4, 282, 2, 27656683, "Dale Dale", "Neat", HOUSEHOLD, [27722219, 27656683])
    assert f["schedule"] == [
        [719, 27787752, 1, 720], [738, 27787755, 5, 744], [741, 27787755, 5, 744], [755, 27787757, 5, 756],
        [756, 27787758, 2, 780], [779, 27787758, 2, 780], [780, 27787758, 5, 786], [786, 27787757, 5, 792],
        [1257, 27722218, 3, 1260], [1260, 27722218, 5, 1266], [1271, 27722219, 5, 1272], [1272, 27787755, 0, 1320]]
    assert f["effects"] == {k: HOUSEHOLD + "," + suffix for k, suffix in {
        "historical": "33,84,50,0,1,2", "critical-meal": "33,12,58,0,1,2",
        "exhausted-rest": "33,37,32,0,0,3", "neat-clean": "0,89,92,1,0,1"}.items()}
    assert set(f["states"]) == set(OUTCOMES)
    base = f["states"]["lunch-726"]
    assert len(base) == 60
    pins = dict(seed=1234, worldGeneration=9, day=2, lifeDay=2, homeX=491, homeY=424, lifeX=491, lifeY=424,
                insideHome=False, insideVenue=False, roomCell=-1, roomFloor=-1, funds=317, supplyStock=5,
                household=HOUSEHOLD, roommate=27656683, contacts="27656683,60,0,1,0,3")
    assert_save(pins, {k: base[k] for k in pins})
    for key, (suffix, energy, food, fun, social) in OUTCOMES.items():
        minute = int(key.split("-")[1])
        assert_save(dict(base, minute=minute, homeCare=HOUSEHOLD + "," + suffix, homeDirt=int(suffix.split(",")[0]),
                         energy=energy, food=food, fun=fun, social=social), f["states"][key])


def fixture(output):
    f, digest = generate_household("CareFixture")
    validate_fixture(f)
    assert digest == NATIVE_DIGEST, digest
    hashes = source_manifest(*EXTRA_INPUTS)
    f.update(source_commit=git("rev-parse", "HEAD").strip(), source_sha256=hashes,
             native_candidates_sha256=digest, tested_sources_modified=sources_modified(hashes),
             schedule_columns=["minute", "location", "phase", "exclusive_end"],
             phases=["HOME", "WORK", "LUNCH", "LEISURE", "SLEEP", "COMMUTE"])
    write_json(output / "care-fixture.json", f)
    return f


def host_result(f):
    manifest = json.dumps(f["source_sha256"], sort_keys=True, separators=(",", ":")).encode()
    return dict(fixture="care-fixture.json", fixture_validated=True, native_runtime_executed=False,
                source_commit=f["source_commit"], source_manifest_sha256=hashlib.sha256(manifest).hexdigest())


def expected_save(f, state):
    base = f["states"][state.removesuffix("-inside")]
    if state.endswith("-inside"):
        return dict(base, insideHome=True, insideX=491, insideY=424, insideLot=f["lot"], roomFloor=0, roomCell=f["entry"])
    return base.copy()


def assert_result(f, results, *, fixture_only):
    validate_fixture(f)
    expected = host_result(f)
    expected["native_runtime_executed"] = not fixture_only
    assert_save(expected, {k: results[k] for k in expected})
    assert re.fullmatch(r"[0-9a-f]{40}", f["source_commit"])
    assert f["native_candidates_sha256"] == NATIVE_DIGEST
    assert f["source_sha256"] and all(re.fullmatch(r"[0-9a-f]{64}", d) for d in f["source_sha256"].values())
    if fixture_only:
        assert set(results) == set(expected), "fixture-only results cannot carry native evidence"
        return
    assert results.get("passed") is True and results.get("qemu") is True and results.get("android_sdk") == "30"
    assert f["tested_sources_modified"] is False and results["verified_packaged_commit"] == f["source_commit"]
    apk = results["packaged_apk_sha256"]
    assert re.fullmatch(r"[0-9a-f]{64}", apk) and results["installed_apk_sha256"] == apk
    assert results["reloads"].keys() == {"long", "split"}
    for pair in results["reloads"].values():
        assert len(pair) == 2 and all(type(pid) is int and pid > 0 for pid in pair) and pair[0] != pair[1]
    captures = results["captures"]
    assert captures.keys() == CAPTURES.keys(), (captures.keys() ^ CAPTURES.keys())
    for label, state in CAPTURES.items():
        c = captures[label]
        assert_save(expected_save(f, state), c["save"])
        assert c["screenshot"] == "care-" + label + ".png" and c["text"] == "care-" + label + ".txt"
        assert isinstance(c["ui"], list) and c["ui"] and all(isinstance(line, str) and line for line in c["ui"])
        assert set(PANELS.get(label, ())) <= set(c["ui"]), (label, c["ui"])
        if label in ("split-household", "split-care"):
            assert not any(line.startswith(("Next:", "Why:")) for line in c["ui"]), c["ui"]
    assert_save(captures["long-normalized"]["save"], captures["split-end"]["save"])
    assert_save(captures["split-arrived"]["save"], captures["split-normalized"]["save"])


def verify_device(f, results, apk, adb, package):
    hashes = source_manifest(*EXTRA_INPUTS)
    assert_save(f["source_sha256"], hashes)
    sdk = adb("shell", "getprop", "ro.build.version.sdk").decode().strip()
    assert sdk == "30", ("API 30 care fixture required", sdk)
    verify_package(f, results, apk, adb, package)
    assert results["android_sdk"] == sdk
    results["qemu"] = True


def native(f, output, results, apk):
    from emulator_backup import click, is_game_title, read_preferences, start_game, ui_node, write_preferences
    from emulator_life import nodes, scroll_tap, text_tap
    from emulator_visual import PACKAGE, adb, set_rotation

    verify_device(f, results, apk, adb, PACKAGE)
    set_rotation(0)
    captures = results["captures"] = {}

    def world():
        return read_preferences("world_preview", allowed_tags={"int", "boolean", "string"})

    def saved(state):
        expected = expected_save(f, state)
        actual = until(world, lambda s: (s.get("minute"), s.get("insideHome")) ==
                       (expected["minute"], expected["insideHome"]), state)
        assert_save(expected, actual)
        return actual

    def capture(label, ui=None):
        state = saved(CAPTURES[label])
        if ui is None:
            ui = until(nodes, lambda ns: any(is_game_title(n) for n in ns), label)
        text = lines(ui)
        assert set(PANELS.get(label, ())) <= set(text), (label, text)
        stem = "care-" + label
        png = adb("exec-out", "screencap", "-p")
        assert png.startswith(b"\x89PNG\r\n\x1a\n"), label
        (output / (stem + ".png")).write_bytes(png)
        (output / (stem + ".txt")).write_text("\n".join(text) + "\n")
        captures[label] = dict(save=state, ui=text, screenshot=stem + ".png", text=stem + ".txt")

    def pause(state):
        adb("shell", "input", "keyevent", "KEYCODE_HOME")
        until(nodes, lambda ns: ns and all(n.get("package") != PACKAGE for n in ns), "ordinary activity pause")
        return saved(state)

    def install(label):
        state = CAPTURES[label]
        adb("shell", "am", "force-stop", PACKAGE)
        assert adb("shell", "pm", "clear", PACKAGE).strip() == b"Success"
        adb("shell", "run-as", PACKAGE, "mkdir", "-p", "shared_prefs")
        write_preferences("world_preview", expected_save(f, state))
        start_game()
        results["native_runtime_executed"] = True
        pause(state)
        start_game()
        capture(label)

    def wait(minutes, end_label, preview=None):
        state = CAPTURES[end_label]
        end = expected_save(f, state)["minute"]
        row = f"{minutes} minutes · {end // 60:02}:{end % 60:02}"
        scroll_tap("Wait")
        until(nodes, lambda ns: "Wait here" in lines(ns), "Wait dialog")
        def is_choice(node):
            return node.get("class") == "android.widget.CheckedTextView" and node.get("text", "").split("\n")[0] == row
        click(ui_node(is_choice, "duration row " + row))
        chosen = until(nodes, lambda ns: any(is_choice(n) and n.get("checked") == "true" for n in ns),
                       "selected duration " + row)
        if preview:
            capture(preview, chosen)
        # Match the positive dialog button specifically, including its parent-window ID.
        click(ui_node(lambda n: n.get("resource-id") == "android:id/button1" and n.get("text", "").casefold() == "wait",
                      "confirm selected Wait"))
        saved(state)
        capture(end_label)

    def reload_and_visit(state, split):
        paused = pause(state)
        old_pid = adb("shell", "pidof", PACKAGE).decode().strip()
        adb("shell", "am", "force-stop", PACKAGE)
        start_game()
        new_pid = adb("shell", "pidof", PACKAGE).decode().strip()
        assert old_pid.isdigit() and new_pid.isdigit() and new_pid != old_pid, (old_pid, new_pid)
        results.setdefault("reloads", {})["split" if split else "long"] = [int(old_pid), int(new_pid)]
        if split:
            capture("split-reloaded")
        scroll_tap("Sleep")  # The normal outdoor home-entry shortcut, with no clock advance.
        inside = saved(state + "-inside")
        if split:
            for button, label, dismiss in (("Household", "split-household", "Cancel"), ("Home care", "split-care", "Close")):
                text_tap(button)
                ui = until(nodes, lambda ns: set(PANELS[label]) <= set(lines(ns)), button)
                capture(label, ui)
                text_tap(dismiss)
                until(nodes, lambda ns: any(n.get("text") == "Exit home" for n in ns), "closed " + button)
                assert_save(inside, saved(state + "-inside"))
        text_tap("Exit home")
        assert_save(paused, saved(state))
        capture("split-normalized" if split else "long-normalized")

    install("long-start")
    wait(60, "long-end", "long-preview")
    reload_and_visit("long-786", False)
    install("split-start")
    wait(15, "split-waypoint")
    wait(15, "split-arrived", "split-preview")
    reload_and_visit("lunch-756", True)
    wait(30, "split-end")
    assert_save(captures["long-normalized"]["save"], pause("lunch-786"))

    install("dirty-start")
    wait(15, "dirty-waypoint")
    wait(15, "dirty-lunch")
    wait(30, "dirty-end")
    for name in ("home", "healthy"):
        install(name + "-start")
        wait(15, name + "-end")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--fixture-only", action="store_true")
    mode.add_argument("--apk", type=Path, help="Packaged APK with adjacent source-commit.txt")
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    if args.apk and not (args.apk.is_file() and args.apk.with_name("source-commit.txt").is_file()):
        parser.error("--apk and adjacent source-commit.txt must both exist")
    if args.output:
        output = args.output
    else:
        # Keep host fixture mode independent of adb and Pillow.
        import os
        output = Path(os.environ.get("BORE_VISUAL_DIR", "android-render-evidence"))
    output.mkdir(parents=True, exist_ok=True)
    results = {"native_runtime_executed": False}
    try:
        f = fixture(output)
        results = host_result(f)
        if args.apk:
            native(f, output, results, args.apk)
            assert_result(f, dict(results, passed=True), fixture_only=False)
            results["passed"] = True
            print("Installed household Wait, lunch reload and home-arrival controls PASS", output)
        else:
            assert_result(f, results, fixture_only=True)
            print("Generated household, 13 complete typed saves and hourly priorities PASS. Installed APK untested.", output)
    except Exception as error:
        results["failure"] = repr(error)
        # UIAutomator writes a dump to the device. Only collect this after all identity gates.
        if args.apk and results.get("qemu") is True:
            from emulator_backup import dump_ui
            from emulator_visual import adb
            for suffix, read in (("png", lambda: adb("exec-out", "screencap", "-p")), ("xml", dump_ui),
                                 ("logcat.txt", lambda: adb("logcat", "-d", "-t", "1800"))):
                try:
                    (output / ("care-failure." + suffix)).write_bytes(read())
                except (OSError, subprocess.SubprocessError):
                    pass
        raise
    finally:
        write_json(output / "care-results.json", results)


if __name__ == "__main__":
    main()
