#!/usr/bin/env python3
"""Capture actual APK-rendered pixels and reject a blank or static 3D surface."""
import os
import io
import re
import subprocess
import time
import xml.etree.ElementTree as ET
from pathlib import Path
from PIL import Image, ImageChops
from emulator_evidence import PACKAGE, launcher_anr_close_button

OUT=Path(os.environ.get("BORE_VISUAL_DIR","android-render-evidence"))
OUT.mkdir(parents=True,exist_ok=True)

def adb(*args,timeout=45):
    # A blocked activity/UI dump must leave diagnostics instead of occupying
    # the entire CI job indefinitely. Normal startup and UI calls are shorter.
    return subprocess.run(["adb",*args],check=True,stdout=subprocess.PIPE,stderr=subprocess.PIPE,timeout=timeout).stdout

def bounds():
    adb("shell","uiautomator","dump","/sdcard/bore-ui.xml")
    xml=adb("exec-out","cat","/sdcard/bore-ui.xml")
    root=ET.fromstring(xml)
    close_button = launcher_anr_close_button(root)
    if close_button:
        (OUT / "launcher-anr.xml").write_bytes(xml)
        print("Closing a Pixel Launcher ANR dialog over the game", flush=True)
        adb("shell", "input", "tap", *map(str, close_button))
        return None
    ready=any("Drag to orbit" in n.get("text","") for n in root.iter("node"))
    node=next((n for n in root.iter("node") if n.get("content-desc","").startswith("San Boreas 3D neighborhood.")),None)
    if not ready or node is None:return None
    vals=[int(x) for x in re.findall(r"\d+",node.get("bounds",""))]
    if len(vals)!=4 or vals[2]-vals[0]<100 or vals[3]-vals[1]<100:return None
    return tuple(vals),xml

def wait_view(wide=None):
    until=time.monotonic()+70
    while time.monotonic()<until:
        try:
            r=bounds()
            if r:
                if wide is not None:
                    with Image.open(io.BytesIO(adb("exec-out","screencap","-p"))) as pic:
                        if (pic.width>pic.height)!=wide:
                            time.sleep(1);continue
                return r
        except (subprocess.CalledProcessError,ET.ParseError,OSError):pass
        time.sleep(1)
    # Preserve the failing view instead of reporting an unexplained timeout.
    try:
        (OUT/"timeout.png").write_bytes(adb("exec-out","screencap","-p"))
        adb("shell","uiautomator","dump","/sdcard/bore-ui.xml")
        (OUT/"timeout.xml").write_bytes(adb("exec-out","cat","/sdcard/bore-ui.xml"))
        (OUT/"timeout-logcat.txt").write_bytes(adb("logcat","-d","-t","1000"))
    except (subprocess.CalledProcessError,OSError): pass
    raise AssertionError("3D scene did not become ready; see timeout evidence")

def capture(name,box,xml):
    raw=adb("exec-out","screencap","-p")
    file=OUT/(name+".png");file.write_bytes(raw)
    (OUT/(name+".xml")).write_bytes(xml)
    image=Image.open(file).convert("RGB")
    x,y,X,Y=box
    assert 0<=x<X<=image.width and 0<=y<Y<=image.height,(box,image.size)
    pic=image.crop(box)
    # Color histogram in a small spatially representative sample, not the
    # text or controls. Detect sky-only clear, black surface and uniform map.
    reduced=pic.resize((160,120))
    bins={}
    for r,g,b in reduced.getdata():
        key=(r//16,g//16,b//16)
        bins[key]=bins.get(key,0)+1
    colors=sum(n>=8 for n in bins.values())
    dominant=max(bins.values())/(160*120)
    assert colors>=12,(name,"too few material colors",colors)
    assert dominant<.90,(name,"surface mostly uniform",dominant)
    print(name,"viewport",pic.size,"material bins",colors,"dominant",round(dominant,3))
    return pic

def set_rotation(rotation):
    """Control the display itself; a settings database write alone can be ignored."""
    adb("shell","settings","put","system","accelerometer_rotation","0")
    adb("shell","settings","put","system","user_rotation",str(rotation))
    for command in (("shell","wm","fixed-to-user-rotation","enabled"),
                    ("shell","wm","user-rotation","lock",str(rotation))):
        try:
            print("rotation command",command,adb(*command).decode(errors="replace").strip())
        except subprocess.CalledProcessError as exc:
            print("optional rotation command unavailable",command,exc.stderr.decode(errors="replace"))
    print("requested rotation",rotation)
    deadline=time.monotonic()+20
    while time.monotonic()<deadline:
        try:
            with Image.open(io.BytesIO(adb("exec-out","screencap","-p"))) as pic:
                if (pic.width>pic.height)==(rotation%2==1):
                    print("display rotation confirmed",pic.size);return
        except (subprocess.CalledProcessError,OSError):pass
        time.sleep(.5)
    (OUT/"rotation-failure.png").write_bytes(adb("exec-out","screencap","-p"))
    (OUT/"rotation-display.txt").write_bytes(adb("shell","dumpsys","window","displays"))
    (OUT/"rotation-settings.txt").write_bytes(adb("shell","settings","get","system","user_rotation"))
    raise AssertionError("Emulator display did not rotate to requested orientation; see rotation diagnostics")

def check_title(orientation):
    from emulator_life import control, nodes, rect
    deadline = time.monotonic() + 45
    actions = ("Create a Bore", "Worlds", "Life saves", "Settings")
    while time.monotonic() < deadline:
        try:
            snapshot = nodes()
        except (subprocess.CalledProcessError, ET.ParseError):
            time.sleep(.3)
            continue
        artwork = next((rect(n) for n in snapshot if n.get("package") == PACKAGE and
                        n.get("content-desc", "").startswith("BORE 2. San Boreas harbor")), None)
        if artwork and all(control(snapshot, label) is not None for label in actions):
            assert control(snapshot, "Continue") is None, "Empty save offered Continue"
            positions = [rect(control(snapshot, label)) for label in actions]
            for i, (x, y, right, bottom) in enumerate(positions):
                for a, b, c, d in positions[:i]:
                    assert right <= a or bottom <= b or c <= x or d <= y, ("overlapping title controls", positions)
            capture("title-" + orientation, artwork, ET.tostring(snapshot[0]))
            return
        time.sleep(.25)
    raise AssertionError(("Missing harbor artwork or start controls", orientation))

def check_settings(large):
    """Change a visible setting on the title, then change it back from pause."""
    from emulator_life import nodes, save_screen, text_tap
    text_tap("Settings")
    choices = {"Show camera tips": "true", "Larger dashboard labels": str(large).lower(), "Music playback": "true"}
    for stage in ("before", "after"):
        snapshot = nodes()
        observed = {n.get("text"): n.get("checked") for n in snapshot if n.get("checkable") == "true"}
        assert observed == choices, ("settings", stage, choices, observed)
        if stage == "before":
            text_tap("Larger dashboard labels")
            choices["Larger dashboard labels"] = str(not large).lower()
    save_screen("pause-settings" if large else "title-settings", snapshot)
    text_tap("Done")

def check_pause():
    from emulator_life import enter_game, nodes, save_screen, state, text_tap
    before = state()
    text_tap("Menu")
    snapshot = nodes()
    labels = {n.get("text") for n in snapshot}
    assert {"Resume", "Resident journal", "Save now", "Music", "Settings", "How to play", "Save and title"} <= labels, labels
    save_screen("pause", snapshot)
    text_tap("Resume")
    wait_view(False)
    text_tap("Menu")
    check_settings(True)
    text_tap("Menu")
    text_tap("How to play")
    text_tap("Settle in")
    topic = nodes()
    assert any("Bore City" in n.get("text", "") for n in topic), "Help did not show the selected topic"
    save_screen("pause-help", topic)
    text_tap("Got it")
    text_tap("Menu")
    text_tap("Save and title")
    enter_game(shot="title-saved", expected="Continue")
    wait_view(False)
    after = state()
    for key in ("seed", "worldGeneration", "lifeX", "lifeY", "minute", "day", "funds", "energy", "food", "social", "fun"):
        assert before[key] == after[key], ("menu changed life", key, before[key], after[key])

def check_tray(orientation):
    """Reach every outdoor tray through the actual tab bar, with the scene visible."""
    from emulator_life import TABS, open_tab, rect, save_screen
    for tab in ("Places", "My day", "People", "Game", "Live"):
        snapshot = open_tab(tab)
        labels = {node.get("text") for node in snapshot if node.get("package") == PACKAGE
                  and node.get("clickable") == "true" and rect(node)}
        assert set(TABS) <= labels, ("missing outdoor tabs", orientation, tab, labels)
        expected = TABS[tab][0]
        assert expected in labels, ("missing tray action", tab, expected, labels)
        hidden = {items[0] for name, items in TABS.items() if name != tab}
        assert not (hidden & labels), ("inactive tray still visible", tab, hidden & labels)
        selected = {node.get("text") for node in snapshot if node.get("selected") == "true"
                    and node.get("text") in TABS}
        assert selected == {tab}, ("incorrect selected tab", tab, selected)
        for need in ("Energy", "Food", "Fun", "Social"):
            assert any(n.get("clickable") == "true" and rect(n) and
                       re.match(need + r" (?:100|[0-9]{1,2}) of 100\b", n.get("content-desc", ""))
                       for n in snapshot), ("missing resident need", tab, need)
        assert any(n.get("content-desc", "").startswith("San Boreas 3D neighborhood.") and
                   rect(n) for n in snapshot), ("world disappeared", orientation, tab)
        stem = orientation + "-tray-" + tab.lower().replace(" ", "-")
        save_screen(stem, snapshot)
        # A centered TextView can keep its label and touch area on screen
        # while scrolling custom icon art outside the view. Check pixels too.
        with Image.open(OUT / (stem + ".png")) as screen:
            for node in snapshot:
                if node.get("text") not in TABS or node.get("package") != PACKAGE:
                    continue
                x, y, right, bottom = rect(node)
                icon = screen.crop((x, y, right, (y+bottom)//2)).convert("RGB")
                assert sum(r>100 and g>120 and b>60 for r,g,b in icon.getdata())>=5, (
                    "Tab icon missing", orientation, tab, node.get("text"))

def check_worlds():
    from emulator_backup import click, read_preferences, require_game_text, ui_node, wait_for
    from emulator_life import enter_game, finish_first_life, nodes, save_screen, scroll_tap, text_tap

    def title():
        text_tap("Menu")
        text_tap("Save and title")

    def world_button(description):
        return ui_node(lambda n: n.get("package") == PACKAGE and n.get("enabled") == "true"
                       and n.get("content-desc") == description, description)

    title()
    text_tap("Worlds")
    world_button("Play world 1")
    save_screen("world-library", nodes())
    click(world_button("Create world 2"))
    require_game_text("Create world 2")
    text_tap("Back")
    original = read_preferences("world_preview")
    assert original["seed"] == 1234
    click(world_button("Create world 2"))
    click(require_game_text("New map"))
    save_screen("world-setup", nodes())
    text_tap("Create a Bore")
    finish_first_life()
    generated = wait_for(lambda: read_preferences("world_2"),
                         lambda save: save.get("seed") != 1234 and save.get("radius") == 8,
                         "generated world save")
    assert generated["worldGeneration"] == 9 and 0 < generated["funds"] < 250 and generated["ownsHome"], generated
    wait_view(False)
    assert read_preferences("world_preview") == original, "New world changed the original save"

    adb("shell", "am", "force-stop", PACKAGE)
    adb("shell", "am", "start", "-W", "-n", PACKAGE + "/.MainActivity")
    enter_game(expected="Continue")
    wait_view(False)
    scroll_tap("Life goals")
    require_game_text("1 of 9 goals complete")
    save_screen("life-goals", nodes())
    click(ui_node(lambda n: n.get("package") == PACKAGE and n.get("enabled") == "true"
                  and n.get("text", "").startswith("Earn your first paycheck"), "paycheck goal"))
    require_game_text("No regular job yet")
    ui_node(lambda n: n.get("package") == PACKAGE and n.get("enabled") == "true"
            and n.get("text", "").casefold() == "find workplaces", "Career workplace finder")
    save_screen("life-goals-career", nodes())
    text_tap("Close")
    assert read_preferences("play_options")["worldSlot"] == 1, "Continue lost the selected world"
    assert read_preferences("world_2")["seed"] == generated["seed"], "Continue regenerated the map"

    title()
    text_tap("Worlds")
    click(world_button("Play world 1"))
    wait_for(lambda: read_preferences("play_options"), lambda options: options.get("worldSlot") == 0,
             "original world selection")
    wait_view(False)
    assert read_preferences("world_preview") == original, "Switching worlds changed the original save"
    assert read_preferences("world_2")["seed"] == generated["seed"], "Switching worlds lost the generated map"
    print("Android world creation, cancellation, cold Continue and isolated save switching PASS", flush=True)

def main():
    from emulator_life import enter_game
    adb("shell","am","force-stop",PACKAGE)
    adb("shell","pm","clear",PACKAGE)
    set_rotation(0)
    adb("shell","am","start","-W","-n",PACKAGE+"/.MainActivity")
    check_title("portrait")
    check_settings(False)
    set_rotation(1)
    check_title("landscape")
    set_rotation(0)
    enter_game(expected="Create a Bore")
    check_pause()
    box,xml=wait_view(False)
    time.sleep(2)
    a=capture("portrait",box,xml)
    x,y,X,Y=box
    adb("shell","input","swipe",str(x+(X-x)*3//4),str(y+(Y-y)//2),
        str(x+(X-x)//4),str(y+(Y-y)*3//5),"500")
    time.sleep(1)
    box2,xml2=wait_view(False)
    b=capture("portrait-orbit",box2,xml2)
    assert a.size==b.size
    diff=ImageChops.difference(a,b).resize((160,120))
    changed=sum(max(pixel)>12 for pixel in diff.getdata())/(160*120)
    assert changed>.04,("orbit did not visibly move the scene",changed)
    print("orbit changed pixel fraction",round(changed,3))
    check_tray("portrait")
    set_rotation(1)
    box,xml=wait_view(True)
    time.sleep(2)
    capture("landscape",box,xml)
    check_tray("landscape")
    set_rotation(0)
    box,xml=wait_view(False)
    time.sleep(1)
    capture("portrait-return",box,xml)
    check_worlds()
    print("Native Android renderer portrait/orbit/landscape/return regression passed")

if __name__=="__main__":main()
