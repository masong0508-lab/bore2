#!/usr/bin/env python3
"""Play through both ways to get a dog on a fresh CI emulator."""
import json
import re
import subprocess
import time
import xml.etree.ElementTree as ET

from emulator_life import buy_first_home, load_legacy_homeless_fixture, nodes, enter_game, scroll_tap, open_tab, press, rect, state, wait_state
from emulator_visual import OUT, PACKAGE, adb, set_rotation, wait_view


def launch(clear=False, title_only=False):
    adb("shell", "am", "force-stop", PACKAGE)
    if clear:
        adb("shell", "pm", "clear", PACKAGE)
    adb("shell", "am", "start", "-W", "-n", PACKAGE + "/.MainActivity")
    if title_only:
        return
    enter_game(expected="Create a Bore" if clear else "Continue")
    wait_view(False)


def capture(name):
    (OUT / ("pets-" + name + ".png")).write_bytes(adb("exec-out", "screencap", "-p"))


def box(node):
    return tuple(map(int, re.findall(r"-?\d+", node.get("bounds", ""))))


def choose(label):
    """Find the visible part of a control even on a short portrait display."""
    for _ in range(8):
        time.sleep(.45)
        try:
            screen = nodes()
        except (subprocess.CalledProcessError, ET.ParseError):
            continue
        panels = []
        for item in screen:
            rect = box(item)
            if len(rect) != 4 or item.get("package") != PACKAGE:
                continue
            x, y, right, bottom = rect
            if right <= x or bottom <= y:
                continue
            if item.get("class") == "android.widget.ScrollView":
                panels.append(rect)
            if item.get("text", "").casefold() == label.casefold() and item.get("enabled") == "true":
                adb("shell", "input", "tap", str((x+right)//2), str((y+bottom)//2))
                return
        if panels:
            x, y, right, bottom = panels[-1]
            mid = str((x+right)//2)
            adb("shell", "input", "swipe", mid, str(y+(bottom-y)*4//5),
                mid, str(y+(bottom-y)//4), "380")
    raise AssertionError("Missing pet control " + label)


def saved(funds, pet):
    deadline = time.monotonic() + 20
    last = None
    while time.monotonic() < deadline:
        try:
            raw = adb("shell", "run-as", PACKAGE, "cat", "shared_prefs/world_preview.xml")
            life = {n.get("name"): n.get("value", n.text) for n in ET.fromstring(raw)}
            expected = "1," + life["seed"] + "," + pet if pet else None
            last = [life.get("funds"), life.get("familyDog")]
            if last == [str(funds), expected]:
                return last
        except (subprocess.CalledProcessError, ET.ParseError, KeyError):
            pass
        time.sleep(.25)
    raise AssertionError(("Unexpected balance or saved dog", last, funds, pet))


def run():
    result = {}
    set_rotation(0)
    launch(clear=True)
    load_legacy_homeless_fixture()
    # A new world is first written by an action or onPause. Checkpoint
    # before opening the center so that Back can be tested against a save.
    adb("shell", "input", "keyevent", "KEYCODE_HOME")
    result["start"] = saved(250, None)
    launch()
    scroll_tap("Pet Center")
    time.sleep(.7)
    capture("center")
    choose("Review adoption · $150")
    time.sleep(.7)
    capture("review")
    choose("Back")
    result["cancel"] = saved(250, None)
    choose("Review adoption · $150")
    choose("Adopt for $150")
    result["adoption"] = saved(100, "0,0,0,0,100,80,Waffles")
    launch()
    result["reload"] = saved(100, "0,0,0,0,100,80,Waffles")
    scroll_tap("Pet Center")
    time.sleep(.7)
    capture("care")
    choose("Play · 15 min")
    result["play"] = saved(100, "0,0,0,0,94,100,Waffles")
    scroll_tap("Pet Center")
    choose("Feed · $3")
    result["feed"] = saved(97, "0,0,0,0,100,100,Waffles")

    launch(clear=True)
    load_legacy_homeless_fixture()
    scroll_tap("Character")
    choose("Pet Center · Adopt or create a dog")
    choose("Create a dog · Free")
    time.sleep(.7)
    capture("editor")
    choose("Keep dog · Free")
    result["create"] = saved(250, "0,0,0,0,100,80,Waffles")
    launch()
    result["created_reload"] = saved(250, "0,0,0,0,100,80,Waffles")
    # A new household can preview the first lease, back out of the trip,
    # go through with it, and meet its companion in the real generated home.
    scroll_tap("Home")
    time.sleep(.6)
    capture("rentals")
    homes = [n for n in nodes() if n.get("content-desc", "").endswith(". Preview trip")
             and n.get("clickable") == "true" and rect(n)]
    assert homes, "No reachable rental in the starting neighborhood"
    press(homes[0])
    time.sleep(.6)
    capture("trip")
    choose("Stay here")
    assert state()["funds"] == 250 and state().get("trips", 0) == 0
    choose("Preview route and arrival time")
    choose("Leave now")
    wait_state(lambda data: data.get("trips") == 1)
    scroll_tap("Home")
    time.sleep(.6)
    capture("lease")
    choose("Move in")
    wait_state(lambda data: data.get("homeX", -1) >= 0 and data["funds"] == 175)
    scroll_tap("Home")
    time.sleep(.7)
    capture("home")
    assert any(n.get("text") == "Exit home" for n in nodes()), "Home did not open"
    result["at_home"] = state()["funds"]
    choose("Menu")
    time.sleep(.6)
    capture("pause")
    choose("Resume")
    launch(clear=True, title_only=True)
    choose("Create a Bore")
    time.sleep(.7)
    capture("family-new")
    choose("Next")
    choose("Add dog · Free")
    time.sleep(.7)
    capture("family-dog")
    choose("Review family")
    time.sleep(.7)
    capture("family-review")
    choose("Start life")
    buy_first_home()
    wait_view(False)
    funds = state()["funds"]
    assert 0 < funds < 250
    result["starting_dog"] = saved(funds, "0,0,0,0,100,80,Waffles")
    time.sleep(.5)
    capture("family-live")
    launch()
    result["starting_dog_reload"] = saved(funds, "0,0,0,0,100,80,Waffles")
    (OUT / "pets.json").write_text(json.dumps(result, indent=2))
    print("Android Pet Center, care, creation and reload passed", flush=True)


if __name__ == "__main__":
    try:
        run()
    except Exception:
        capture("failure")
        raise
