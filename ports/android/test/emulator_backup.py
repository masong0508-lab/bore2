#!/usr/bin/env python3
"""Round-trip a world save through the installed Android document picker."""

import hashlib
import json
import re
import subprocess
import time
import uuid
import xml.etree.ElementTree as ET
import zlib

from emulator_life import enter_game, is_playing, open_tab, scroll_tap, text_tap
from emulator_visual import OUT, PACKAGE, adb, set_rotation


TOKEN = uuid.uuid4().hex[:10]
FILENAME = f"BORE2-life-{TOKEN}.bore2save"
DOWNLOAD = f"/sdcard/Download/{FILENAME}"
UI_DUMP = f"/sdcard/bore-backup-ui-{TOKEN}.xml"
DEFAULT_FILENAME = "BORE2-life.bore2save"
EXTRA_KEY = "backupTestUnrelated"
EXPORTED_MARKER = "unrelated value before export"
CURRENT_MARKER = "unrelated value to retain on restore"
WORLD = {
    "seed": 1234, "worldGeneration": 9, "day": 4, "lifeDay": 4, "minute": 1055,
    "x": 501, "y": 414, "lifeX": 501, "lifeY": 414, "radius": 8,
    "homeX": 498, "homeY": 414, "homeNights": 2, "funds": 317, "energy": 73,
    "food": 82, "fun": 59, "social": 68, "skill4": 181, "skill6": 35,
    "sessions": 2, "trips": 6, "supplyStock": 5, "furnitureUpgrades": 4,
    "upgradeHome": 498 | (414 << 16), "avatarStyle": 0x10008A, "avatarName": "Harbor Sage",
    "view3d": False, "crowdMotion": False, EXTRA_KEY: EXPORTED_MARKER,
}
OLD_MUSIC = {"track": 52, "volume": 39, "enabled": False, "archive": True,
             "backupTestMusicMarker": "separate soundtrack before export"}
NEW_MUSIC = {"track": 6, "volume": 27, "enabled": False, "archive": False,
             "backupTestMusicMarker": "separate soundtrack to retain"}


def dump_ui():
    adb("shell", "uiautomator", "dump", UI_DUMP)
    return adb("exec-out", "cat", UI_DUMP)


def bounds(node):
    values = tuple(map(int, re.findall(r"\d+", node.get("bounds", ""))))
    return values if len(values) == 4 and values[2] > values[0] and values[3] > values[1] else None


def wait_for(read, test, label, timeout=30):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        try:
            value = read()
            if test(value):
                return value
        except (ET.ParseError, subprocess.CalledProcessError):
            pass
        time.sleep(.25)
    raise AssertionError("Timed out waiting for " + label)


def ui_node(test, label):
    def find():
        return next((node for node in ET.fromstring(dump_ui()).iter("node")
                     if bounds(node) and test(node)), None)
    return wait_for(find, lambda node: node is not None, label)


def click(node):
    x, y, right, bottom = bounds(node)
    adb("shell", "input", "tap", str((x + right) // 2), str((y + bottom) // 2))


def is_picker(node):
    return node.get("package", "").endswith(".documentsui")


def require_game_text(fragment):
    return ui_node(lambda node: node.get("package") == PACKAGE and fragment in node.get("text", ""),
                   fragment)


def require_live_details(life):
    # All three fields must be on the same gameplay screen. A resident name
    # in the title card or the restore preview alone cannot satisfy this.
    hour, minute = divmod(life["minute"], 60)
    day = ("Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun")[life["day"]]
    expected = {life["avatarName"], f"{day} {hour:02}:{minute:02}", f"${life['funds']}"}

    def visible(raw):
        nodes = [n for n in ET.fromstring(raw).iter("node")
                 if n.get("package") == PACKAGE and bounds(n)]
        labels = {" ".join(n.get("text", "").split()) for n in nodes}
        return any(map(is_playing, nodes)) and expected <= labels

    wait_for(dump_ui, visible, "resident, day, time and funds " + str(sorted(expected)))


def open_life_action(action):
    ui_node(is_playing, "the game")
    scroll_tap("Life saves")
    text_tap(action)


def open_downloads():
    show = {"Show roots", "Open navigation drawer"}
    hide = {"Hide roots", "Close navigation drawer"}

    def download_location(node):
        return is_picker(node) and node.get("resource-id") == "android:id/title" and node.get("text") == "Downloads"

    entry = ui_node(lambda node: download_location(node)
                    or (is_picker(node) and node.get("content-desc") in show | hide),
                    "the Android file picker's location drawer")
    if not download_location(entry):
        if entry.get("content-desc") in show:
            click(entry)
        entry = ui_node(download_location, "the Downloads location")
    click(entry)


def cancel_picker():
    for _ in range(4):
        page = ui_node(lambda node: is_playing(node) or is_picker(node), "game or document picker")
        if is_playing(page):
            return
        # The first Back can dismiss a keyboard or the location drawer.
        adb("shell", "input", "keyevent", "KEYCODE_BACK")
    ui_node(is_playing, "the game after cancelling the document picker")


def filename_field(name):
    return ui_node(lambda node: is_picker(node) and node.get("class") == "android.widget.EditText"
                   and node.get("text") == name, "the document filename " + name)


def save_download():
    open_life_action("Export life")
    open_downloads()
    click(filename_field(DEFAULT_FILENAME))
    adb("shell", "input", "keyevent", "KEYCODE_MOVE_END", *["KEYCODE_DEL"] * len(DEFAULT_FILENAME))
    adb("shell", "input", "text", FILENAME)
    filename_field(FILENAME)
    click(ui_node(lambda node: is_picker(node) and node.get("text", "").casefold() == "save"
                  and node.get("enabled") == "true", "the document picker's Save button"))
    require_game_text("Life exported")
    capture("backup-exported")
    text_tap("OK")


def picker_file_row(root, filename, require_focus=False):
    for directory in root.iter("node"):
        if not is_picker(directory) or not directory.get("resource-id", "").endswith(":id/dir_list"):
            continue
        for row in directory.findall("node"):
            if not bounds(row) or row.get("enabled") != "true":
                continue
            if require_focus and row.get("focused") != "true":
                continue
            if any(node.get("resource-id") == "android:id/title" and node.get("text") == filename
                   and node.get("enabled") == "true" for node in row.iter("node")):
                return row
    return None


def pick_backup():
    open_life_action("Restore life")
    open_downloads()
    # On this picker the shell-injected taps left both the grid and list
    # open. Use the document's regular keyboard activation instead.
    mode = ui_node(lambda node: is_picker(node) and node.get("content-desc") in {"List view", "Grid view"},
                   "the Android file picker view control")
    if mode.get("content-desc") == "List view":
        click(mode)
        ui_node(lambda node: is_picker(node) and node.get("content-desc") == "Grid view",
                "the file picker in list view")
    row = wait_for(lambda: picker_file_row(ET.fromstring(dump_ui()), FILENAME),
                   lambda value: value is not None, "the exported backup row in the Downloads list")
    if row.get("focused") != "true":
        # Try directional focus first, then the picker's normal Tab order.
        for key in ("KEYCODE_DPAD_DOWN",) * 4 + ("KEYCODE_TAB",) * 16:
            adb("shell", "input", "keyevent", key)
            if picker_file_row(ET.fromstring(dump_ui()), FILENAME, require_focus=True) is not None:
                break
        else:
            raise AssertionError("Could not focus the exact enabled Downloads backup using the keyboard")
    print("Android SAF: keyboard focus verified for the exact Downloads backup", flush=True)
    adb("shell", "input", "keyevent", "KEYCODE_DPAD_CENTER")
    ui_node(lambda node: node.get("package") == PACKAGE,
            "the game after keyboard activation of the focused Downloads backup")


def restore_preview():
    require_game_text("Restore this life?")
    preview = require_game_text("Harbor Sage").get("text")
    for value in ("17:35", "Funds $317", "Home at 498, 414"):
        assert value in preview, preview


def read_preferences(name, *, allowed_tags=None):
    raw = adb("exec-out", "run-as", PACKAGE, "cat", f"shared_prefs/{name}.xml")
    fields = ET.fromstring(raw)
    if allowed_tags is not None:
        assert all(node.tag in allowed_tags for node in fields), [(node.get("name"), node.tag) for node in fields]
    converters = {"boolean": lambda s: s == "true", "int": int, "long": int, "float": float}
    return {node.get("name"): (node.text or "") if node.tag == "string"
            else converters[node.tag](node.get("value")) for node in fields}


def write_device_file(data, *command):
    subprocess.run(["adb", "shell", "-T", *command], input=data, stdout=subprocess.DEVNULL,
                   check=True, timeout=45)


def write_preferences(name, values):
    root = ET.Element("map")
    for key, value in values.items():
        if isinstance(value, str):
            ET.SubElement(root, "string", {"name": key}).text = value
        elif isinstance(value, bool):
            ET.SubElement(root, "boolean", {"name": key, "value": str(value).lower()})
        else:
            ET.SubElement(root, "int", {"name": key, "value": str(value)})
    write_device_file(ET.tostring(root, encoding="utf-8", xml_declaration=True),
                      "run-as", PACKAGE, "tee", f"shared_prefs/{name}.xml")


def saved_world():
    return read_preferences("world_preview")


def assert_world(expected):
    actual = saved_world()
    differences = {key: (expected.get(key), actual.get(key)) for key in expected.keys() | actual.keys()
                   if expected.get(key) != actual.get(key)}
    assert not differences, differences


def start_game(*, resume=False):
    adb("shell", "am", "start", "-W", "-n", PACKAGE + "/.MainActivity")
    enter_game(resume=resume)


def capture(name):
    (OUT / (name + ".png")).write_bytes(adb("exec-out", "screencap", "-p"))
    (OUT / (name + ".xml")).write_bytes(dump_ui())


def install_fixture():
    adb("shell", "am", "force-stop", PACKAGE)
    adb("shell", "pm", "clear", PACKAGE)
    set_rotation(0)
    adb("shell", "run-as", PACKAGE, "mkdir", "-p", "shared_prefs")
    write_preferences("world_preview", WORLD)
    write_preferences("soundtrack", OLD_MUSIC)
    start_game()
    # Let the ordinary pause checkpoint fill every canonical world key
    # before comparing the portable export against the current saved life.
    adb("shell", "input", "keyevent", "KEYCODE_HOME")
    original = wait_for(saved_world, lambda data: len(data) == 61, "60 saved world keys and the unrelated marker")
    for key, value in WORLD.items():
        assert original[key] == value, (key, original[key], value)
    start_game(resume=True)
    require_live_details(original)
    return original


def change_life(original):
    scroll_tap("New life")
    require_game_text("Create a Bore")
    text_tap("Next")
    require_game_text("Family dog")
    text_tap("Review family")
    require_game_text("Your family")
    text_tap("Continue")
    require_game_text("Replace saved life?")
    assert_world(original)
    capture("backup-replace-confirmation")
    text_tap("Back")
    require_game_text("Your family")
    assert_world(original)
    text_tap("Continue")
    require_game_text("Replace saved life?")
    text_tap("Start life")
    replacement = wait_for(saved_world, lambda data: data.get("seed") != original["seed"],
                           "the new life's seed")
    assert (replacement["minute"], replacement["funds"], replacement["homeX"], replacement["skill4"]) == (600, 250, -1, 0)
    adb("shell", "am", "force-stop", PACKAGE)
    # Set independent marker, appearance and music values while the app is
    # stopped. All restore operations below use the real document picker.
    replacement.update(avatarName="Second Harbor", avatarStyle=0x10004A)
    replacement[EXTRA_KEY] = CURRENT_MARKER
    write_preferences("world_preview", replacement)
    write_preferences("soundtrack", NEW_MUSIC)
    start_game()
    require_live_details(replacement)
    return replacement


def verify_export():
    backup = adb("exec-out", "head", "-c", "32769", DOWNLOAD)
    assert 16 <= len(backup) <= 32768, len(backup)
    assert backup[:12] == b"BORE2LIF\x00\x00\x00\x01", backup[:12]
    assert zlib.crc32(backup[:-4]) == int.from_bytes(backup[-4:], "big"), "export checksum mismatch"
    assert b"Harbor Sage" in backup
    for excluded in (EXPORTED_MARKER, OLD_MUSIC["backupTestMusicMarker"]):
        assert excluded.encode() not in backup, excluded
    return backup


def main(results):
    original = install_fixture()
    open_life_action("Export life")
    filename_field(DEFAULT_FILENAME)
    cancel_picker()
    assert_world(original)
    results["cancel_export_picker"] = True

    save_download()
    backup = verify_export()
    assert_world(original)
    assert read_preferences("soundtrack") == OLD_MUSIC
    results["export"] = {"bytes": len(backup), "sha256": hashlib.sha256(backup).hexdigest()}

    replacement = change_life(original)
    open_life_action("Restore life")
    ui_node(is_picker, "the Android open document picker")
    cancel_picker()
    assert_world(replacement)
    results["cancel_restore_picker"] = True

    pick_backup()
    restore_preview()
    assert_world(replacement)
    capture("backup-restore-preview")
    text_tap("Cancel")
    assert_world(replacement)
    results["cancel_restore_preview"] = True

    # Rewrite only our own exported test file in place, leaving its Downloads
    # entry registered so the invalid copy is opened through the same picker.
    corrupt = backup[:-1] + bytes([backup[-1] ^ 1])
    write_device_file(corrupt, "tee", DOWNLOAD)
    assert adb("exec-out", "cat", DOWNLOAD) == corrupt
    pick_backup()
    require_game_text("Could not read life backup")
    capture("backup-corrupt-rejected")
    text_tap("OK")
    assert_world(replacement)
    assert read_preferences("soundtrack") == NEW_MUSIC
    results["reject_corrupt"] = True

    write_device_file(backup, "tee", DOWNLOAD)
    assert adb("exec-out", "cat", DOWNLOAD) == backup
    pick_backup()
    restore_preview()
    assert_world(replacement)
    text_tap("Replace life")
    open_tab("Live")
    require_live_details(original)
    expected = dict(original)
    expected[EXTRA_KEY] = CURRENT_MARKER
    assert_world(expected)
    assert read_preferences("soundtrack") == NEW_MUSIC
    results["replace_life"] = True

    adb("shell", "input", "keyevent", "KEYCODE_HOME")
    adb("shell", "am", "force-stop", PACKAGE)
    start_game()
    require_live_details(expected)
    assert_world(expected)
    assert read_preferences("soundtrack") == NEW_MUSIC
    capture("backup-cold-relaunch")
    results["cold_relaunch"] = {
        "seed": expected["seed"], "minute": expected["minute"], "funds": expected["funds"],
        "home": [expected["homeX"], expected["homeY"]], "avatar": expected["avatarName"],
        "style": expected["avatarStyle"], "cooking_skill": expected["skill4"],
        "unrelated_preserved": True, "music_preserved": True,
    }
    print("Android real document-picker export, cancel, corrupt rejection, restore and cold relaunch PASS")


if __name__ == "__main__":
    results = {}
    try:
        main(results)
        results["status"] = "pass"
    except Exception as error:
        results.update(status="fail", error=str(error))
        for suffix, read in (("png", lambda: adb("exec-out", "screencap", "-p")), ("xml", dump_ui)):
            try:
                (OUT / ("backup-failure." + suffix)).write_bytes(read())
            except (OSError, subprocess.SubprocessError):
                pass
        raise
    finally:
        (OUT / "backup-results.json").write_text(json.dumps(results, indent=2) + "\n")
        try:
            (OUT / "backup-logcat.txt").write_bytes(adb("logcat", "-d", "-t", "2000"))
        except (OSError, subprocess.SubprocessError) as error:
            print("Could not capture backup logcat", error)
        try:
            adb("shell", "rm", "-f", DOWNLOAD, UI_DUMP)
        except (OSError, subprocess.SubprocessError) as error:
            print("Could not remove synthetic backup test files", error)
