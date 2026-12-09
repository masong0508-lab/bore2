#!/usr/bin/env python3
"""Offline checks for the installed 0.43 player-route continuity evidence.

This consumes recorded evidence only. The caller separately verifies the APK,
native result identity and regenerated source fixture with the shared auditor.
"""
import hashlib
import re
import xml.etree.ElementTree as ET


def initial_values(fixture):
    x, y = fixture["home"] & 65535, fixture["home"] >> 16
    return {
        "seed": fixture["seed"], "worldGeneration": fixture["generation"],
        "x": x, "y": y, "radius": 8, "lifeX": x, "lifeY": y,
        "homeX": x, "homeY": y, "day": 5, "lifeDay": 5, "minute": 600,
        "funds": 317, "energy": 100, "food": 35, "fun": 70, "social": 70,
        "skill3": 17, "supplyStock": 1, "roommate": -1, "household": "",
        "contacts": "", "homeDirt": 6,
        "homeCare": f'1,{fixture["seed"]},{fixture["home"]},-1,6,100,100,0,0,0',
        "view3d": True, "crowdMotion": False, "insideHome": True,
        "roomFloor": 0, "roomCell": fixture["player"], "homeDecor": fixture["decor"],
    }


def trace_records(raw, production, check):
    """Require one complete marker interval and four same-thread player events."""
    rows = []
    pattern = re.compile(r"^\s*(\d+\.\d+)\s+(\d+)\s+(\d+)\s+([A-Z])\s+Bore2AI\s*:\s*(.*?)\s*$")
    for index, line in enumerate(raw.splitlines()):
        match = pattern.fullmatch(line)
        if match:
            stamp, pid, tid, priority, body = match.groups()
            rows.append((index, float(stamp), int(pid), int(tid), priority, body))
    starts = [row for row in rows if re.fullmatch(r"player-continuity-\d+", row[5])]
    check.require(len(starts) == 1, "one player trace start marker")
    start = starts[0]
    marker = start[5]
    ends = [row for row in rows if row[5] == marker + "-complete"]
    check.require(len(ends) == 1 and ends[0][0] > start[0], "one ordered player trace completion marker")
    end = ends[0]
    selected = [row for row in rows if start[0] < row[0] < end[0] and row[5].startswith("player ")]
    check.require(len(selected) == 4, "four player trace records")
    check.require(len({(row[2], row[3]) for row in selected}) == 1,
                  "player trace records must share a process and thread")
    check.require(all(row[2] > 0 and row[3] > 0 and row[4] == "D" for row in selected),
                  "player trace record identity")
    stamps = [start[1], *(row[1] for row in selected), end[1]]
    check.require(all(a < b for a, b in zip(stamps, stamps[1:])), "ordered player trace timestamps")
    events = []
    for row in selected:
        match = re.fullmatch(r"player (start|paused|resumed|arrived) action=(-?\d+) cell=(-?\d+) "
                             r"segment=(\d+) steps=(\d+) elapsed=(\d+)", row[5])
        check.require(match is not None, "unparsed player trace record")
        event, *values = match.groups()
        events.append(dict(device_epoch=row[1], event=event,
                           **dict(zip(("action", "cell", "segment", "steps", "elapsed"), map(int, values)))))
    check.same(events, production.player_events(raw, marker), "production player trace parser")
    return marker, events, selected[0][2], selected[0][3]


def _button(tree, label, check):
    for node in tree.iter():
        if node.get("text", "").casefold() == label.casefold() and node.get("enabled") == "true":
            match = re.fullmatch(r"\[(\d+),(\d+)\]\[(\d+),(\d+)\]", node.get("bounds", ""))
            if match:
                box = list(map(int, match.groups()))
                if box[0] < box[2] and box[1] < box[3]:
                    return box
    check.require(False, "missing enabled player UI control " + label)


def audit(directory, fixture, result, schema, production, check):
    for flag in ("coordinates_from_single_snapshot", "action_silent_while_modal", "exact_once_completion"):
        check.same(True, result.get(flag), "player result." + flag)
    saves = {}
    for name in ("before", "during", "during_later", "after", "after_observation"):
        # This dialog probe never requests an Activity-pause checkpoint. The
        # shared validator permits only the legacy weekend key to be unwritten;
        # complete comparisons below still require identical key presence.
        saves[name] = check.typed_save(result[name], schema, "player " + name, pre_pause=True)
    before = saves["before"]
    for key, value in initial_values(fixture).items():
        check.same(value, before[key], "player initial " + key)
    check.require(before["insideLot"] in range(1, 6), "player initial generated interior")
    for name in ("during", "during_later"):
        check.same(before, saves[name], "player complete save while Music is open: " + name)

    raw = check.read_text(directory, "player-continuity-logcat.txt")
    marker, events, pid, tid = trace_records(raw, production, check)
    check.same(events, result["events"], "player saved events versus raw trace")
    timing = production.completed_route(events, before["roomCell"], fixture["stations"][production.HOBBY])
    for name, value in timing.items():
        check.same(value, result[name], "player measured " + name)
    expected = production.expected_hobby(before, events[-1]["cell"])
    for name in ("after", "after_observation"):
        check.same(expected, saves[name], "player exactly-once complete save: " + name)

    captures, trees = {}, {}
    for name in ("before", "paused", "arrived"):
        stem = "player-continuity-" + name
        captures[name] = check.screenshot(directory, stem + ".png")
        path = check.file_at(directory, stem + "-ui.xml")
        trees[name] = ET.parse(path)
        captures[name]["ui_sha256"] = check.file_sha(path)
    for label, key in (("Desk", "hobby_tap"), ("Music", "music_tap")):
        box = _button(trees["before"], label, check)
        width, height = captures["before"]["pixels"]
        check.require(0 <= box[0] < box[2] <= width and 0 <= box[1] < box[3] <= height,
                      "player initial control inside screenshot")
        check.same(list(production.center(box)), result[key], "player touch from the captured idle UI: " + key)
    _button(trees["paused"], "Close", check)
    check.require(any(node.get("content-desc") == "Music volume" for node in trees["paused"].iter()),
                  "player suspended capture must show Music dialog")
    _button(trees["arrived"], "Desk", check)
    return {
        "passed": True, "typed_full_saves": len(saves), "typed_keys": len(before),
        "canonical_keys": len(schema), "missing_unwritten_view_keys": sorted(schema.keys() - before.keys()),
        "exact_once_complete_save_verified": True, "modal_complete_saves_unchanged": True,
        "trace_marker": marker, "trace_player_pid": pid, "trace_player_tid": tid,
        "trace_sha256": hashlib.sha256(raw.encode()).hexdigest(),
        "trace_events_verified": len(events), "same_thread_player_events": True,
        "suspended_wall_ms": round((events[2]["device_epoch"] - events[1]["device_epoch"]) * 1000),
        **timing, "captures": captures,
    }
