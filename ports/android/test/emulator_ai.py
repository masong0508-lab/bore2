#!/usr/bin/env python3
"""Actual APK household AI: real world fixture, UI waits, needs, intentions and reload.

Only the debug emulator's initial save is seeded. Every measured effect is
committed by the installed application's ordinary Wait action. No result fields
or test-only decision APIs are added to the game.
"""
import sys

if sys.flags.optimize:
    raise RuntimeError("AI fixtures require assertions; run Python without -O/-OO and unset PYTHONOPTIMIZE")

import argparse
import hashlib
import json
import shutil
import subprocess
import tempfile
import time
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
TEST = ROOT / "ports/android/test"
JAVA = ROOT / "ports/android/app/src/main/java"
CPP = ROOT / "ports/android/app/src/main/cpp"


def generate_household(class_name):
    """Run a Java household fixture against the real native candidates."""
    with tempfile.TemporaryDirectory(prefix="bore-ai-fixture-") as temporary:
        work = Path(temporary)
        executable = work / "ai-fixture"
        command = ["cc", "-std=gnu11", "-O2", "-I" + str(ROOT / "ports/host/shim"),
                   "-I" + str(ROOT / "src"), "-I" + str(CPP), str(TEST / "ai_fixture.c"),
                   str(CPP / "world_bridge.c"), str(ROOT / "src/bigmap.c"), "-o", str(executable)]
        subprocess.run(command, check=True, timeout=120, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        native = subprocess.run([str(executable)], check=True, timeout=60, stdout=subprocess.PIPE).stdout
        candidates = work / "candidates.txt"
        candidates.write_bytes(native)
        if shutil.which("javac"):
            compiler = ["javac", "--release", "17"]
        else:
            # This workspace has jdk.compiler without a javac executable or
            # ct.sym; CI uses the real JDK17 --release compilation above.
            compiler = ["java", "-m", "jdk.compiler/com.sun.tools.javac.Main", "-source", "17", "-target", "17"]
        compile_java = compiler + ["-Xlint:all", "-sourcepath", str(JAVA), "-d", str(work), str(TEST / (class_name + ".java"))]
        subprocess.run(compile_java, check=True, timeout=60, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        result = subprocess.run(["java", "-cp", str(work), "com.bore2.game." + class_name, str(candidates)],
                                check=True, timeout=30, stdout=subprocess.PIPE).stdout
        selected = json.loads(result)
    return selected, hashlib.sha256(native).hexdigest()


def fixture(output):
    output.mkdir(parents=True, exist_ok=True)
    selected, digest = generate_household("AIFixture")
    selected["native_candidates_sha256"] = digest
    selected["source_commit"] = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    relevant = [TEST / "ai_fixture.c", TEST / "AIFixture.java", Path(__file__).resolve(),
                CPP / "world_bridge.c", ROOT / "src/bigmap.c", ROOT / "ports/android/app/build.gradle"]
    relevant += [JAVA / "com/bore2/game" / (name + ".java") for name in
                 ("ResidentSchedule", "NeighborhoodMotion", "Household", "HomeCare", "HomeCareSchedule", "HomeRoutine", "HomeRoutineView", "IndoorCrowd", "IndoorPose",
                  "ResidentAgenda", "ResidentAgendaText", "MobileContacts", "ContactReadiness", "MeetupPlan",
                  "ResidentDialogue", "LifeRules", "BuildingPlan", "InteriorPlan", "VenueRules",
                  "MainActivity", "InteriorView", "LocalResidents")]
    selected["source_sha256"] = {str(path.relative_to(ROOT)): hashlib.sha256(path.read_bytes()).hexdigest() for path in relevant}
    selected["tested_sources_modified"] = bool(subprocess.check_output(
        ["git", "status", "--porcelain", "--", *selected["source_sha256"]], cwd=ROOT, text=True).strip())
    (output / "ai-fixture.json").write_text(json.dumps(selected, indent=2) + "\n")
    return selected


def care_state(world, selected):
    data = world.get("homeCare", "")
    assert isinstance(data, str) and len(data) <= 128, ("invalid homeCare storage", data)
    parts = [int(value) for value in data.split(",")]
    assert len(parts) == 10 and parts[:4] == [1, selected["seed"], selected["home"], selected["member"]], parts
    return dict(zip(("dirt", "energy", "food", "chores", "meals", "last"), parts[4:]))


def run_native(selected, output, results):
    # Existing utilities only execute their main functions under __main__.
    from emulator_backup import read_preferences, write_preferences
    from emulator_life import nodes, scroll_tap, text_tap
    from emulator_visual import adb, set_rotation

    package = "com.bore2.game"
    if adb("shell", "getprop", "ro.kernel.qemu").strip() != b"1":
        raise RuntimeError("AI fixture is restricted to an Android emulator")
    set_rotation(0)
    results["native_runtime_executed"] = True

    def wait_for(read, accept, description, timeout=30):
        until = time.monotonic() + timeout
        while time.monotonic() < until:
            try:
                value = read()
                if accept(value):
                    return value
            except (subprocess.CalledProcessError, ET.ParseError):
                pass
            time.sleep(.25)
        raise AssertionError("Timed out waiting for " + description)

    def world():
        return read_preferences("world_preview")

    def capture(name):
        (output / (name + ".png")).write_bytes(adb("exec-out", "screencap", "-p"))
        adb("shell", "uiautomator", "dump", "/sdcard/bore-ai-ui.xml")
        (output / (name + ".xml")).write_bytes(adb("exec-out", "cat", "/sdcard/bore-ai-ui.xml"))

    def launch():
        adb("shell", "am", "start", "-W", "-n", package + "/.MainActivity")
        wait_for(nodes, lambda ns: any(n.get("text", "").startswith("BORE 2") for n in ns), "game title")

    def install(day, minute, dirt, energy, food):
        adb("shell", "am", "force-stop", package)
        adb("shell", "pm", "clear", package)
        adb("shell", "run-as", package, "mkdir", "-p", "shared_prefs")
        values = {"seed": selected["seed"], "worldGeneration": selected["generation"],
                  "x": selected["home_x"], "y": selected["home_y"], "radius": 8,
                  "lifeX": selected["home_x"], "lifeY": selected["home_y"],
                  "homeX": selected["home_x"], "homeY": selected["home_y"],
                  "day": day, "lifeDay": day, "minute": minute, "funds": 317,
                  "energy": 100, "food": 100, "fun": 70, "social": 70, "supplyStock": 5,
                  "roommate": selected["member"], "household": selected["household"],
                  "contacts": f'{selected["member"]},60,0,1,0,3',
                  "homeCare": f'1,{selected["seed"]},{selected["home"]},{selected["member"]},{dirt},{energy},{food},0,0,0',
                  "homeDirt": dirt, "view3d": True, "crowdMotion": True,
                  "insideHome": True, "roomFloor": 0, "roomCell": selected["entry"]}
        write_preferences("world_preview", values)
        launch()
        installed = wait_for(world, lambda s: s.get("insideHome") and s.get("insideLot", -1) in range(1, 6), "validated home interior")
        assert installed["roommate"] == selected["member"], ("APK rejected generated roommate", installed)
        assert care_state(installed, selected) == {"dirt": dirt, "energy": energy, "food": food, "chores": 0, "meals": 0, "last": 0}, installed
        return installed

    def panel(name, label, capture_name):
        text_tap(name)
        snapshot = wait_for(nodes, lambda ns: any("Next: " + label in node.get("text", "") for node in ns), "actual AI intention panel")
        text = "\n".join(node.get("text", "") for node in snapshot)
        assert "Next: " + label in text and "Why: " in text, ("missing actual intention/reason", label, text)
        assert text.split("Why: ", 1)[1].splitlines()[0].strip(), ("empty intention reason", text)
        assert selected["name"] in text, ("wrong household identity", text)
        capture(capture_name)
        # BACK dismisses either panel without invoking Chat/Clean/Move out.
        adb("shell", "input", "keyevent", "KEYCODE_BACK")
        return text

    def working_panels():
        # An away resident has no household plan. Verify their actual schedule
        # instead of demanding a fabricated Next/Why home intention.
        workplace = selected["workplace"]
        expected = f"Working · Block {workplace & 65535}, {workplace >> 16}"
        text_tap("Household")
        snapshot = wait_for(nodes, lambda ns: any(expected in node.get("text", "") for node in ns), "real working destination")
        household_text = "\n".join(node.get("text", "") for node in snapshot)
        assert selected["name"] in household_text, ("wrong working resident", household_text)
        assert "Next:" not in household_text and "Why:" not in household_text, ("fabricated away home plan", household_text)
        capture("ai-working-away-household")
        adb("shell", "input", "keyevent", "KEYCODE_BACK")
        text_tap("Home care")
        snapshot = wait_for(nodes, lambda ns: any("Chores completed:" in node.get("text", "") for node in ns), "away resident needs")
        care_text = "\n".join(node.get("text", "") for node in snapshot)
        for value in (selected["name"], "Cleanliness: 94/100", "Energy 100/100", "Food 100/100", "Chores completed: 0", "Meals: 0"):
            assert value in care_text, ("away care state", value, care_text)
        assert "Next:" not in care_text and "Why:" not in care_text, ("fabricated away care plan", care_text)
        capture("ai-working-away-care")
        adb("shell", "input", "keyevent", "KEYCODE_BACK")
        return {"household": household_text, "home_care": care_text}

    def exit_home():
        text_tap("Exit home")
        return wait_for(world, lambda s: not s.get("insideHome") and s.get("roomCell") == -1, "home exit")

    def wait_fifteen(before):
        exit_home()
        scroll_tap("Wait")
        options = nodes()
        assert any(n.get("text", "").startswith("15 minutes · ") for n in options), "normal short wait missing"
        text_tap("Wait")
        after = wait_for(world, lambda s: s.get("minute") == before["minute"] + 15, "real UI time advance")
        assert after["funds"] == before["funds"] and after["supplyStock"] == before["supplyStock"], ("AI spent player resources", before, after)
        for key in ("lifeX", "lifeY", "day", "lifeDay", "roommate", "household", "contacts", "careerShifts", "sessions", "trips",
                    *(f"skill{i}" for i in range(7))):
            assert after.get(key) == before.get(key), ("unrelated gameplay reward/state changed", key, before, after)
        # 09:00 crosses a social decay boundary. 10:00 crosses a fun decay boundary.
        wait_costs = {
            525: {"energy": 1, "food": 1, "fun": 0, "social": 1},
            585: {"energy": 1, "food": 1, "fun": 1, "social": 0},
        }
        for key, cost in wait_costs[before["minute"]].items():
            assert after[key] == before[key] - cost, ("unexpected player need after Wait", key, cost, before, after)
        return after

    cases = [
        ("neat-clean", 5, 525, 6, 100, 100, "clean_label", {"dirt": 0, "energy": 89, "food": 92, "chores": 1, "meals": 0, "last": 1}),
        ("urgent-meal", 5, 525, 30, 15, 20, "meal_label", {"dirt": 33, "energy": 12, "food": 52, "chores": 0, "meals": 1, "last": 2}),
        ("urgent-rest", 5, 525, 30, 15, 100, "rest_label", {"dirt": 33, "energy": 37, "food": 92, "chores": 0, "meals": 0, "last": 3}),
        ("working-away", 0, 585, 6, 100, 100, None, {"dirt": 6, "energy": 92, "food": 92, "chores": 0, "meals": 0, "last": 0}),
    ]
    for name, day, minute, dirt, energy, food, label, expected in cases:
        before = install(day, minute, dirt, energy, food)
        intention = working_panels() if name == "working-away" else panel("Home care", selected[label], "ai-" + name + "-intention")
        if name == "neat-clean":
            panel("Household", selected[label], "ai-household-intention")
        after = wait_fifteen(before)
        actual = care_state(after, selected)
        assert actual == expected, (name, "actual production HomeCare differs", expected, actual)
        (output / ("ai-" + name + "-state.json")).write_text(json.dumps(after, indent=2, sort_keys=True) + "\n")
        results[name] = {"passed": True, "before": care_state(before, selected), "after": actual,
                         "minute_before": before["minute"], "minute_after": after["minute"],
                         "player_funds": after["funds"], "player_groceries": after["supplyStock"], "panel": intention}
        if name == "neat-clean":
            adb("shell", "input", "keyevent", "KEYCODE_HOME")
            checkpoint = world()
            adb("shell", "am", "force-stop", package)
            launch()
            # Opening the home commits the freshly loaded in-memory state.
            # Merely rereading unchanged preferences could hide a broken load.
            # This outdoor control calls enterHome(-1); only the bed's actual
            # furniture action sleeps. Check that opening costs no game time.
            scroll_tap("Sleep")
            reloaded = wait_for(world, lambda s: s.get("insideHome") and s.get("roomCell", -1) >= 0, "cold-reloaded home")
            for key in ("homeCare", "homeDirt", "household", "roommate", "contacts", "minute", "day", "lifeDay", "funds", "supplyStock", "homeNights", "energy", "food", "fun", "social"):
                assert reloaded.get(key) == checkpoint.get(key), ("AI reload lost saved state", key, checkpoint, reloaded)
            assert care_state(reloaded, selected) == expected
            text_tap("Home care")
            restored_panel = wait_for(nodes, lambda ns: any("Chores completed: 1" in node.get("text", "") for node in ns), "restored in-memory chores")
            restored_text = "\n".join(node.get("text", "") for node in restored_panel)
            for value in ("Cleanliness: 100/100", "Energy 89/100", "Food 92/100", "Meals: 0", "Next:", "Why:"):
                assert value in restored_text, ("restored care status", value, restored_text)
            capture("ai-clean-reloaded")
            adb("shell", "input", "keyevent", "KEYCODE_BACK")
            results["cold_reload"] = {"passed": True, "homeCare": reloaded["homeCare"]}
        print("Android installed-APK AI", name, "PASS", actual, flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fixture-only", action="store_true", help="Validate real generated household using host C/Java only")
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    if args.output is not None:
        output = args.output
    elif args.fixture_only:
        output = Path(tempfile.mkdtemp(prefix="bore-ai-fixture-evidence-"))
    else:
        from emulator_visual import OUT
        output = OUT
    output.mkdir(parents=True, exist_ok=True)
    results = {"native_runtime_executed": False}
    try:
        selected = fixture(output)
        results["fixture"] = selected
        results["fixture_validated"] = True
        if args.fixture_only:
            print("Generated household fixture validated with real C/Java production rules:", selected, flush=True)
            return
        run_native(selected, output, results)
        results["passed"] = True
    except Exception as error:
        results["passed"] = False
        results["error"] = str(error)
        if isinstance(error, subprocess.CalledProcessError):
            results["command"] = error.cmd
            for field in ("stdout", "stderr"):
                value = getattr(error, field, None)
                if value:
                    results[field] = value.decode(errors="replace") if isinstance(value, bytes) else value
        if results["native_runtime_executed"]:
            from emulator_visual import adb
            for filename, command in (("ai-failure.png", ("exec-out", "screencap", "-p")),
                                      ("ai-failure-logcat.txt", ("logcat", "-d", "-t", "1000"))):
                try:
                    (output / filename).write_bytes(adb(*command))
                except Exception:
                    pass
        raise
    finally:
        (output / "ai-results.json").write_text(json.dumps(results, indent=2, sort_keys=True) + "\n")


if __name__ == "__main__":
    main()
