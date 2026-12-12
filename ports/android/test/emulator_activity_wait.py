#!/usr/bin/env python3
"""Verify a neutral wait and a separate paid outing at an actual cafe station."""

import subprocess
import xml.etree.ElementTree as ET

from emulator_life import enter_game, nodes, scroll_tap, state, tap, text_tap, wait_state
from emulator_visual import OUT, PACKAGE, adb, set_rotation


def install_fixture(day=0, minute=465):
    adb("shell", "am", "force-stop", PACKAGE)
    adb("shell", "pm", "clear", PACKAGE)
    set_rotation(0)
    # The native world bridge verifies that seed 1234 generation 9 has a
    # one-floor cafe at this address, with a Monday workshop opening at 08:00.
    values = {
        "seed": 1234, "worldGeneration": 9, "day": day, "lifeDay": day,
        "x": 501, "y": 414, "lifeX": 501, "lifeY": 414, "minute": minute,
        "funds": 100, "energy": 80, "food": 90, "fun": 35, "social": 20,
    }
    snapshot = ET.Element("map")
    for name, value in values.items():
        ET.SubElement(snapshot, "int", {"name": name, "value": str(value)})
    for name in ("view3d", "crowdMotion"):
        ET.SubElement(snapshot, "boolean", {"name": name, "value": "false"})
    adb("shell", "run-as", PACKAGE, "mkdir", "-p", "shared_prefs")
    subprocess.run(
        ["adb", "shell", "-T", "run-as", PACKAGE, "tee", "shared_prefs/world_preview.xml"],
        input=ET.tostring(snapshot, encoding="utf-8", xml_declaration=True),
        stdout=subprocess.DEVNULL, check=True, timeout=45,
    )
    adb("shell", "am", "start", "-W", "-n", PACKAGE + "/.MainActivity")
    enter_game()


def closed_workshop():
    label = tap(lambda text: text.startswith("Baking workshop") and "Wait until opening" in text,
                "closed Baking workshop with an opening wait")
    assert "08:00–18:00" in label, label
    assert "Not open at this hour" in label, label
    texts = [node.get("text", "") for node in nodes()]
    assert any("15 minutes · 08:00" in text for text in texts), texts
    assert any("Energy −1 · Food −1 · Fun −0 · Social −1" in text for text in texts), texts


def saved_life():
    return ET.fromstring(adb("exec-out", "run-as", PACKAGE, "cat", "shared_prefs/world_preview.xml"))


def calendar_preview():
    install_fixture(4)  # Friday; Tomorrow must use the actual weekend activities.
    before = saved_life()
    scroll_tap("Find places")
    text_tap("Activity calendar")
    assert any("Baking workshop" in n.get("text", "") for n in nodes()), "weekday calendar missing the local workshop"
    text_tap("Tomorrow")
    label = tap(lambda text: "Brunch club" in text and "Bread for neighbors" in text,
                "weekend cafe calendar")
    assert "08:00–14:00" in label and "$12" in label, label
    texts = [n.get("text", "") for n in nodes()]
    assert any("Already at this venue" in t and "different from this trip" in t for t in texts), texts
    (OUT / "activity-calendar-weekend.png").write_bytes(adb("exec-out", "screencap", "-p"))
    text_tap("Back")
    text_tap("Today")
    tap(lambda text: "Coffee tasting" in text and "Baking workshop" in text, "weekday cafe calendar")
    texts = [n.get("text", "") for n in nodes()]
    assert any("On arrival" in t and "Baking workshop: Not open at this hour" in t for t in texts), texts
    text_tap("Select venue")
    after = saved_life()
    for key in ("lifeDay", "day", "minute", "funds", "energy", "food", "lifeX", "lifeY"):
        assert before.find(f"./int[@name='{key}']").get("value") == after.find(f"./int[@name='{key}']").get("value"), key
    print("Android calendar weekday/weekend, actual arrival preview and free venue selection PASS")


def work_opening():
    install_fixture(minute=405)  # Cafe opens at 07:00.
    scroll_tap("Work shift")
    before = wait_state(lambda s: s.get("insideLot") == 21 and s.get("roomCell", -1) >= 0
                        and s.get("roomCell") != 155)
    assert any("Wait until work opens" in n.get("text", "") for n in nodes()), "work opening dialog missing"
    before_xml = ET.tostring(saved_life())
    text_tap("Cancel")
    assert ET.tostring(saved_life()) == before_xml, "cancel changed life"
    text_tap("Work counter")
    assert any("15 minutes · 07:00" in n.get("text", "") for n in nodes()), "wrong opening preview"
    (OUT / "career-wait-preview.png").write_bytes(adb("exec-out", "screencap", "-p"))
    text_tap("Wait")
    waited = wait_state(lambda s: s.get("minute") == 420)
    assert waited == dict(before, minute=420, energy=79, food=89), (waited, before)
    text_tap("Work counter")
    texts = [n.get("text", "") for n in nodes()]
    assert any("Gross pay: $80" in s and "Last shift starts 18:00" in s for s in texts), texts
    (OUT / "career-shift-preview.png").write_bytes(adb("exec-out", "screencap", "-p"))
    text_tap("Casual shift")
    paid = wait_state(lambda s: s.get("careerShifts") == 1)
    assert paid["minute"] == 600 and paid["funds"] == 180 and paid["energy"] == 55 and paid["food"] == 74, paid
    assert paid["skill4"] == 40 and paid["lastShiftDay"] == 0 and paid["jobKey"] == -1, paid
    text_tap("Work counter")
    assert state() == paid, "repeated shift changed save"
    print("Android actual workplace opening wait, wage preview and separate single paid shift PASS")


def midweek_activity():
    install_fixture(2)
    scroll_tap("Find places")
    text_tap("Activity calendar")
    assert any("Tea tasting" in n.get("text", "") and "Pastry lab" in n.get("text", "") for n in nodes()), "Wednesday calendar missing"
    text_tap("Close")
    scroll_tap("Activities")
    before = wait_state(lambda s: s.get("insideLot") == 21 and s.get("roomCell", -1) >= 0 and s["roomCell"] != 155)
    label = tap(lambda text: text.startswith("Tea tasting") and "Ready" in text, "Wednesday tea tasting")
    assert "$6" in label and "07:00–19:00" in label, label
    paid = wait_state(lambda s: s.get("sessions") == 1)
    expected = dict(before, minute=500, funds=94, energy=76, food=96, fun=49, social=29, skill4=30, sessions=1)
    assert paid == expected, (paid, expected)
    print("Android Wednesday calendar and actual paid appended activity PASS")


def tuesday_activity():
    install_fixture(1, minute=495)
    scroll_tap("Find places")
    text_tap("Activity calendar")
    tap(lambda s: "Soup kitchen" in s and "Recipe swap" in s, "Tuesday cafe calendar")
    texts = [n.get("text", "") for n in nodes()]
    assert any("Prepare simple meals for neighbors." in s and "Potential local contact gain: +6" in s for s in texts), texts
    (OUT / "activity-tuesday-preview.png").write_bytes(adb("exec-out", "screencap", "-p"))
    text_tap("Select venue")
    scroll_tap("Activities")
    before = wait_state(lambda s: s.get("insideLot") == 21 and s.get("roomCell", -1) >= 0 and s["roomCell"] != 155)
    label = tap(lambda s: s.startswith("Soup kitchen") and "Ready" in s, "Tuesday community activity")
    assert "$0" in label and "08:00–18:00" in label, label
    joined = wait_state(lambda s: s.get("sessions") == 1)
    expected = dict(before, minute=540, energy=62, food=100, fun=48, social=45, skill4=70, sessions=1)
    assert joined == expected, (joined, expected)
    print("Android Tuesday activity details and free community session PASS")


def thursday_activity():
    install_fixture(3, minute=540)
    scroll_tap("Find places")
    text_tap("Activity calendar")
    tap(lambda s: "Breakfast crew" in s and "Bread lab" in s, "Thursday cafe calendar")
    text_tap("Select venue")
    scroll_tap("Activities")
    before = wait_state(lambda s: s.get("insideLot") == 21 and s.get("roomCell", -1) >= 0 and s["roomCell"] != 155)
    label = tap(lambda s: s.startswith("Bread lab") and "Ready" in s, "Thursday paid bread lab")
    assert "$12" in label and "08:00–18:00" in label, label
    paid = wait_state(lambda s: s.get("sessions") == 1)
    assert paid["minute"] == before["minute"] + 40, paid
    assert paid["funds"] == before["funds"] - 12 and paid["skill4"] == before["skill4"] + 80, paid
    print("Android Thursday calendar and paid bread lab PASS")


def main():
    work_opening()
    midweek_activity()
    tuesday_activity()
    thursday_activity()
    calendar_preview()
    install_fixture()
    scroll_tap("Activities")
    before = wait_state(lambda data: data.get("insideLot") == 21 and
                        data.get("roomFloor") == 0 and data.get("roomCell", -1) >= 0 and
                        data["roomCell"] != 155)  # Native front door is cell 155.
    assert (before["lifeX"], before["lifeY"], before["minute"]) == (501, 414, 465), before
    assert before["sessions"] == before["trips"] == before["skill4"] == 0, before
    before_xml = saved_life()
    closed_workshop()
    (OUT / "activity-wait-preview.png").write_bytes(adb("exec-out", "screencap", "-p"))
    text_tap("Cancel")
    assert ET.tostring(saved_life()) == ET.tostring(before_xml), "cancel changed the saved life"
    closed_workshop()
    text_tap("Wait")
    waited = wait_state(lambda data: data.get("minute") == 480)
    expected = dict(before, minute=480, energy=79, food=89, social=19)
    assert waited == expected, (waited, expected)
    assert saved_life().find("./boolean[@name='insideVenue']").get("value") == "true"
    (OUT / "activity-wait-open.png").write_bytes(adb("exec-out", "screencap", "-p"))
    tap(lambda text: text.startswith("Baking workshop") and "Ready" in text,
        "open Baking workshop")
    joined = wait_state(lambda data: data.get("sessions") == 1)
    expected = dict(waited, sessions=1, minute=525, funds=82, energy=64,
                    food=100, fun=47, social=33, skill4=80)
    assert joined == expected, (joined, expected)
    print("Android real UI activity opening wait, cancellation, retained station and paid join PASS")


if __name__ == "__main__":
    try:
        main()
    except Exception:
        try:
            (OUT / "activity-wait-failure.png").write_bytes(adb("exec-out", "screencap", "-p"))
            (OUT / "activity-wait-failure-logcat.txt").write_bytes(adb("logcat", "-d", "-t", "1000"))
        except Exception:
            pass
        raise
