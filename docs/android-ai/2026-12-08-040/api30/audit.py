#!/usr/bin/env python3
"""Audit the BORE 2 Android 0.40 package and API 30 artifacts offline."""

import argparse
from contextlib import contextmanager
import hashlib
import importlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile
import traceback
import zipfile
import zlib


APK_NAME = "BORE2-Android.apk"
BANK_NAME = "assets/dsmusic.bin"
MANIFEST_NAME = "AndroidManifest.xml"
SUITES = ("agenda", "venue", "continuity")
AGENDA_CAPTURES = (
    "working", "busy-cancelled", "lunch", "lunch-cancelled", "before-call", "call-complete",
    "call-reloaded", "appointment", "station", "meetup-complete", "meetup-reloaded",
)
VENUE_CAPTURES = {
    "cafe": ("before", "after"),
    "cafe-overflow": ("before", "after", "menu", "talk", "complete"),
    "hotel-locals": ("ground", "upper"),
    "hotel-paid": ("ready", "cancelled", "complete", "reloaded"),
    "hotel-refusal": ("ready", "complete"),
}
CONTINUITY_PANELS = (
    "pause-before", "queue-before", "paused-home-care", "queued-conversation", "queue-cancelled",
    "daily-limit", "daily-limit-cancelled", "cooldown", "cooldown-cancelled", "meal-options",
    "meal-cancelled", "reloaded-meal", "reloaded-memory", "reloaded-memory-conversation",
    "reloaded-memory-cancelled", "ready-phone", "ready-phone-conversation", "ready-phone-cancelled",
    "sleeping", "sleeping-cancelled",
)
LIMITS = (
    "This offline audit checks the supplied APK and recorded API 30 evidence. CI run provenance and "
    "terminal job status require workflow records.",
    "PNG integrity and recorded UI text are checked. Visual readability and placement require image inspection.",
    "API 24 and 35 runtime compatibility and the other platform builds require their own evidence.",
)


def require(ok, message):
    if not ok:
        raise ValueError(message)


def same(expected, actual, label):
    require(type(expected) is type(actual),
            f"{label}: expected {type(expected).__name__}, found {type(actual).__name__}")
    if isinstance(expected, dict):
        require(expected.keys() == actual.keys(),
                f"{label}: missing {sorted(expected.keys() - actual.keys())}, extra {sorted(actual.keys() - expected.keys())}")
        for key, value in expected.items():
            same(value, actual[key], f"{label}.{key}")
    elif isinstance(expected, list):
        require(len(expected) == len(actual), f"{label}: expected {len(expected)} values, found {len(actual)}")
        for index, (value, observed) in enumerate(zip(expected, actual)):
            same(value, observed, f"{label}[{index}]")
    else:
        require(expected == actual, f"{label}: expected {expected!r}, found {actual!r}")


def load_json(raw):
    def pairs(items):
        result = {}
        for key, value in items:
            require(key not in result, f"duplicate JSON key {key!r}")
            result[key] = value
        return result

    def invalid(value):
        raise ValueError(f"invalid JSON constant {value}")

    return json.loads(raw, object_pairs_hook=pairs, parse_constant=invalid)


def file_at(directory, name):
    require(isinstance(name, str) and Path(name).name == name and name not in ("", ".", ".."),
            f"invalid artifact filename: {name!r}")
    path = directory / name
    require(not path.is_symlink() and path.is_file() and path.stat().st_size > 0,
            f"missing, empty or symbolic-link artifact: {path}")
    return path


def read_json(directory, name):
    return load_json(file_at(directory, name).read_text(encoding="utf-8"))


def read_text(directory, name):
    value = file_at(directory, name).read_text(encoding="utf-8")
    require(value.strip(), f"{name}: no text")
    return value


def sha(raw):
    return hashlib.sha256(raw).hexdigest()


def file_sha(path):
    with path.open("rb") as source:
        return hashlib.file_digest(source, "sha256").hexdigest()


def git(repo, *args):
    return subprocess.check_output(["git", "-C", str(repo), *args], timeout=90)


def git_text(repo, *args):
    return git(repo, *args).decode("utf-8").strip()


@contextmanager
def committed_checkout(repo, commit, scratch):
    previous_tmp = os.environ.get("TMPDIR")
    previous_tempdir = tempfile.tempdir
    with tempfile.TemporaryDirectory(prefix="audit-", dir=scratch) as name:
        work = Path(name)
        checkout = work / "source"
        os.environ["TMPDIR"] = name
        tempfile.tempdir = name
        try:
            subprocess.run(["git", "-c", "core.hooksPath=/dev/null", "clone", "--quiet", "--local", "--shared",
                            "--no-checkout", str(repo), str(checkout)], check=True, timeout=90)
            git(checkout, "-c", "core.hooksPath=/dev/null", "checkout", "--quiet", "--detach", commit)
            same(commit, git_text(checkout, "rev-parse", "HEAD"), "audit checkout")
            same("", git_text(checkout, "status", "--porcelain", "--untracked-files=all"), "audit checkout state")
            sys.path[:0] = [str(checkout / "ports/android/test"), str(checkout / "tools")]
            yield checkout, work
        finally:
            tempfile.tempdir = previous_tempdir
            if previous_tmp is None:
                os.environ.pop("TMPDIR", None)
            else:
                os.environ["TMPDIR"] = previous_tmp


def audit_package(directory, commit, tracks, manifest_reader):
    apk = file_at(directory, APK_NAME)
    checksum = read_text(directory, "apk.sha256").strip()
    pattern = r"([0-9a-f]{64}) [ *](?:android-package/)?" + re.escape(APK_NAME)
    record = re.fullmatch(pattern, checksum)
    require(record is not None, "apk.sha256: expected one SHA-256 record for " + APK_NAME)
    digest = file_sha(apk)
    same(record[1], digest, "APK SHA-256")
    same(commit, read_text(directory, "source-commit.txt").strip(), "APK source sidecar")

    with zipfile.ZipFile(apk) as archive:
        names = archive.namelist()
        for name in (MANIFEST_NAME, BANK_NAME, "assets/soundtrack.json"):
            require(names.count(name) == 1, f"APK must contain one {name}")
        manifest = load_json(subprocess.check_output([sys.executable, "-I", "-B", str(manifest_reader), str(apk)],
                                                     timeout=30))
        bank_entry = archive.getinfo(BANK_NAME)
        require(bank_entry.compress_type == zipfile.ZIP_STORED, f"{BANK_NAME} must be stored")
        bank = archive.read(bank_entry)
        embedded_soundtrack = load_json(archive.read("assets/soundtrack.json"))
    for key, value in {"package": "com.bore2.game", "versionCode": 40, "versionName": "0.40-resident-agendas",
                       "compileSdkVersion": 35}.items():
        same(value, manifest["manifest"][key], "AndroidManifest.xml." + key)
    for key, value in {"minSdkVersion": 24, "targetSdkVersion": 35}.items():
        same(value, manifest["uses-sdk"][key], "AndroidManifest.xml." + key)

    soundtrack = read_json(directory, "soundtrack.json")
    same(soundtrack, embedded_soundtrack, "embedded soundtrack sidecar")
    same({"count": tracks, "archive_count": 74, "sha256": sha(bank), "format": "BDM2",
          "source": "full baseline" if tracks == 126 else "validated recovery"}, soundtrack, "soundtrack sidecar")
    importlib.import_module("preserve_soundtrack").ds_records(bank, tracks)
    alignment = importlib.import_module("verify_android_package").verify_apk(apk)
    # CI inspects the Gradle output before renaming it for distribution.
    same(dict(alignment, apk="app-debug.apk"), read_json(directory, "native-alignment.json"),
         "static native-alignment sidecar")
    return {
        "apk": APK_NAME,
        "apk_bytes": apk.stat().st_size,
        "apk_sha256": digest,
        "manifest_reader_sha256": file_sha(manifest_reader),
        "manifest": manifest["manifest"],
        "sdk": manifest["uses-sdk"],
        "soundtrack": {**soundtrack, "entry": BANK_NAME, "bytes": len(bank)},
        "native_alignment": alignment,
    }


def audit_native_result(directory, suite, commit, digest):
    result = read_json(directory, suite + "-results.json")
    for key, value in {"passed": True, "fixture_validated": True, "native_runtime_executed": True,
                       "source_commit": commit, "verified_packaged_commit": commit, "android_sdk": "30",
                       "installed_apk_sha256": digest, "packaged_apk_sha256": digest,
                       "fixture": suite + "-fixture.json"}.items():
        same(value, result.get(key), f"{suite} result.{key}")
    require("error" not in result, f"{suite} result contains an error")
    return result


def audit_fixture(directory, suite, production, source, commit, work, blob_hashes):
    observed = read_json(directory, suite + "-fixture.json")
    same(commit, observed.get("source_commit"), f"{suite} fixture source")
    same(False, observed.get("tested_sources_modified"), f"{suite} fixture dirty-source flag")
    hashes = observed.get("source_sha256")
    require(type(hashes) is dict and hashes, f"{suite} source hash manifest is empty")
    for path, digest in hashes.items():
        require(path and not path.startswith("/") and all(part not in ("", ".", "..") for part in path.split("/")),
                f"{suite}: invalid source path {path!r}")
        if path not in blob_hashes:
            listed = git(source, "ls-tree", "-z", commit, "--", path)
            require(listed.count(b"\0") == 1 and b" blob " in listed and
                    listed.split(b"\t", 1)[1] == os.fsencode(path) + b"\0", f"{suite}: not a Git source blob: {path!r}")
            blob_hashes[path] = sha(git(source, "cat-file", "blob", f"{commit}:{path}"))
        same(blob_hashes[path], digest, f"{suite} source SHA-256 {path}")

    expected = production.fixture(work)
    same(expected, observed, f"{suite} regenerated fixture")
    return observed, {
        "source_file_count": len(hashes),
        "fixture_sha256": file_sha(file_at(directory, suite + "-fixture.json")),
        "generated_fixture_sha256": observed.get("native_fixture_sha256", observed.get("native_candidates_sha256")),
        "typed_fixture_values_match": True,
    }


def save_schema(source, canonical_keys):
    java = (source / "ports/android/app/src/main/java/com/bore2/game/LifeBackup.java").read_text()
    types = {}
    for name, pattern, kind in (("INTS", r'new IntField\("([A-Za-z0-9]+)"', int),
                                ("BOOLEANS", r'"([A-Za-z0-9]+)"', bool),
                                ("STRINGS", r'new TextField\("([A-Za-z0-9]+)"', str)):
        block = re.search(r"\b" + name + r"\s*=\s*\{([^}]+)\};", java)
        require(block is not None, f"canonical Java save schema missing {name}")
        types.update(dict.fromkeys(re.findall(pattern, block[1]), kind))
    same(canonical_keys, list(types), "canonical Java save schema keys")
    return types


def typed_save(state, schema, label, pre_pause=False):
    require(type(state) is dict, f"{label}: expected save object")
    expected = schema.keys() - {"weekend"} if pre_pause and "weekend" not in state else schema.keys()
    require(state.keys() == expected,
            f"{label}: missing {sorted(expected - state.keys())}, extra {sorted(state.keys() - expected)}")
    for key, value in state.items():
        require(type(value) is schema[key], f"{label}.{key}: expected {schema[key].__name__}, found {type(value).__name__}")
    return state


def screenshot(directory, name):
    raw = file_at(directory, name).read_bytes()
    require(raw.startswith(b"\x89PNG\r\n\x1a\n"), f"{name}: invalid PNG signature")
    offset, dimensions, chunks = 8, None, set()
    while offset + 12 <= len(raw):
        length, kind = struct.unpack_from(">I4s", raw, offset)
        end = offset + 12 + length
        require(end <= len(raw), f"{name}: truncated PNG {kind!r}")
        crc = struct.unpack_from(">I", raw, end - 4)[0]
        require(zlib.crc32(raw[offset + 4:end - 4]) == crc, f"{name}: invalid PNG CRC for {kind!r}")
        if offset == 8:
            require(kind == b"IHDR" and length == 13, f"{name}: invalid PNG header")
            dimensions = struct.unpack_from(">II", raw, offset + 8)
            require(all(dimensions), f"{name}: invalid PNG dimensions")
        chunks.add(kind)
        offset = end
        if kind == b"IEND":
            require(length == 0 and offset == len(raw) and b"IDAT" in chunks, f"{name}: incomplete PNG")
            return {"filename": name, "sha256": sha(raw), "pixels": list(dimensions)}
    raise ValueError(f"{name}: missing PNG end")


def subset_save(expected, state, assert_save):
    assert_save(expected, {key: state[key] for key in expected})


def audit_agenda(directory, f, result, schema, agenda, venue):
    agenda.assert_result(f, result, fixture_only=False)
    captures = result["captures"]
    require(set(AGENDA_CAPTURES) <= captures.keys(), "agenda capture set is incomplete")
    states, texts, images = {}, {}, {}
    for label, capture in captures.items():
        prefix = "agenda-" + label
        same(prefix + ".png", capture["screenshot"], "agenda screenshot filename")
        same(prefix + ".txt", capture["text"], "agenda text filename")
        images[label] = screenshot(directory, capture["screenshot"])
        texts[label] = read_text(directory, capture["text"]).splitlines()
        states[label] = typed_save(capture["save"], schema, prefix)
        buttons = capture["buttons"]
        require(type(buttons) is dict and all(type(enabled) is bool for enabled in buttons.values()),
                f"{prefix}: invalid button state capture")

    for label, seed in {"working": agenda.outside_seed(f, 2, 717), "before-call": agenda.outside_seed(f, 2, 760),
                        "appointment": agenda.outside_seed(f, 5, 1005, appointment=True)}.items():
        subset_save(seed, states[label], venue.assert_save)
    for label in ("working", "lunch", "before-call", "appointment"):
        ui = [{"text": line} for line in texts[label]]
        for text, enabled in captures[label]["buttons"].items():
            if text.casefold() in {"call now", "talk here"}:
                require(text in texts[label], f"{label}: button missing from UI text: {text!r}")
                ui.append({"text": text, "enabled": str(enabled).lower(), "class": "android.widget.Button"})
        agenda.assert_details(ui, label)

    eq = venue.assert_save
    eq(states["working"], states["busy-cancelled"])
    eq(dict(states["working"], minute=732, energy=79, food=49, fun=34, social=19, homeDirt=3,
            homeCare="1,1234,28312049,-1,3,100,100,0,0,0"), states["lunch"])
    eq(states["lunch"], states["lunch-cancelled"])
    agenda.assert_call(states["before-call"], states["call-complete"])
    eq(states["call-complete"], states["call-reloaded"])
    agenda.assert_station(f, states["appointment"], states["station"])
    agenda.assert_meetup(states["station"], states["meetup-complete"])
    eq(states["meetup-complete"], states["meetup-reloaded"])

    agenda.assert_call_reply([{"text": line} for line in texts["call-complete"]])
    agenda.require_lines([{"text": line} for line in texts["call-reloaded"]],
                         "Current routine: On the way somewhere.", agenda.NEXT_WORK)
    agenda.require_lines([{"text": line} for line in texts["station"]], "People here")
    people = [line for line in texts["station"] if re.fullmatch(r".+ · relationship \d+", line)]
    require(people and people[0] == "Cleo Woods · Music lover · relationship 40",
            f"agenda station: first resident is not Cleo Woods: {people}")
    agenda.require_lines([{"text": line} for line in texts["meetup-complete"]],
                         "Cleo Woods", "Meetup completed!", "Relationship: 45/100")
    return {
        "canonical_save_key_count": len(schema),
        "typed_full_saves": len(states),
        "captures": {label: {"screenshot": image, "text": captures[label]["text"],
                             "text_sha256": file_sha(file_at(directory, captures[label]["text"])),
                             "life_day": states[label]["lifeDay"], "minute": states[label]["minute"],
                             "room_cell": states[label]["roomCell"]} for label, image in images.items()},
    }


def audit_venue(directory, f, result, schema, venue):
    cases = result["cases"]
    same(sorted(VENUE_CAPTURES), sorted(cases), "venue cases")
    images = []
    saves = {}
    for case, phases in VENUE_CAPTURES.items():
        saved = saves[case] = {}
        for phase in phases:
            item = cases[case][phase]
            name = f"venue-{case}-{phase}.png"
            same(name, item["screenshot"], f"{case}.{phase} screenshot")
            images.append(screenshot(directory, name))
            saved[phase] = typed_save(item["save"], schema, f"{case}.{phase}")

    eq = venue.assert_save
    hotel = f["hotel"]
    for paid in (True, False):
        case = "hotel-paid" if paid else "hotel-refusal"
        states = saves[case]
        for phase in ("initial", "upstairs"):
            states[phase] = typed_save(cases[case][phase]["save"], schema, f"{case}.{phase}")
        minute = 732 if paid else 735
        ground = hotel["ground"]["entry"]
        subset_save(venue.venue_seed(f, hotel, 2, minute - 2, ground, venue.HOTEL_CONTACT), states["initial"], eq)
        eq(dict(states["initial"], roomFloor=1, roomCell=hotel["landing"], minute=minute), states["upstairs"])
        eq(dict(states["upstairs"], roomCell=hotel["activity"]["route"][-1]), states["ready"])
        venue.assert_activity_save(states["ready"], states["complete"], paid=paid)
        if paid:
            eq(states["ready"], states["cancelled"])
            eq(states["complete"], states["reloaded"])

    ground, upper = (saves["hotel-locals"][phase] for phase in ("ground", "upper"))
    subset_save(venue.venue_seed(f, hotel, 2, 732, hotel["ground_meet"]["route"][-1], venue.HOTEL_CONTACT), ground, eq)
    eq(dict(ground, roomFloor=1, roomCell=hotel["upper_meet"]["route"][-1], minute=734), upper)
    require(re.fullmatch(r"Wes Brook · .+ · relationship 40", cases["hotel-locals"]["ground"]["wes_listing"]),
            "hotel-locals: expected Wes Brook listing")

    traces = {}
    for case, cafe in (("cafe", f["cafe"]), ("cafe-overflow", f["overflow"])):
        before, after = (saves[case][phase] for phase in ("before", "after"))
        subset_save(venue.venue_seed(f, cafe, 0, 486, cafe["player"], ""), before, eq)
        eq(dict(before, minute=546, energy=92, food=47, fun=35, social=19), after)
        recorded = cases[case]
        name = "continuity-venue-" + case + "-logcat.txt"
        same(name, recorded["log"], f"{case} trace filename")
        trace = read_text(directory, name)
        roster = venue.roster_events(trace, recorded["marker"], recorded["roster"]["before"]["pid"])
        same(roster, recorded["roster"], case + " recorded roster")
        venue.validate_cafe_rosters(cafe, roster["before"]["people"], roster["after"]["people"])
        traces[case] = {"filename": name, "sha256": file_sha(file_at(directory, name)), "roster": roster}

    overflow = cases["cafe-overflow"]
    venue.assert_overflow_menu(overflow["menu"]["rows"])
    talk, complete = (saves["cafe-overflow"][phase] for phase in ("talk", "complete"))
    same(28443128, overflow["talk"]["resident"], "overflow target")
    same(284, overflow["talk"]["cell"], "overflow resident cell")
    venue.assert_overflow_conversation(f["overflow"], overflow["talk"]["dialog"], talk)
    subset_save({"contacts": "28443128,5,0,1,546,-1", "minute": 576, "roomFloor": 0, "roomCell": talk["roomCell"]},
                complete, eq)
    return {"typed_full_saves": sum(map(len, saves.values())), "screenshots": images, "roster_traces": traces}


def audit_continuity(directory, f, result, schema, continuity, venue):
    images = [screenshot(directory, f"continuity-{label}.png") for label in (*CONTINUITY_PANELS, "resumed-arrival")]
    panels = {}
    for label in CONTINUITY_PANELS:
        name = f"continuity-{label}.txt"
        read_text(directory, name)
        panels[label] = {"filename": name, "sha256": file_sha(file_at(directory, name))}

    traces = {}
    for case in ("pause", "queue"):
        record = result[case]
        before = typed_save(record["before"], schema, case + ".before", pre_pause=True)
        after = typed_save(record["after"], schema, case + ".after")
        same(True, after["weekend"], case + " checkpoint weekend")
        after = {key: value for key, value in after.items() if key in before}
        continuity.check_clean(before, after, f, case == "queue")
        expected = {**before, "minute": 510, "energy": 94, "homeDirt": 0,
                    "homeCare": f'1,{f["seed"]},{f["home"]},{f["member"]},0,100,100,0,0,0'}
        if case == "queue":
            expected["roomCell"] = after["roomCell"]
        venue.assert_save(expected, after)

        name = f"continuity-{case}-logcat.txt"
        trace = read_text(directory, name)
        markers = re.findall(rf"Bore2AI\s*:\s*(continuity-{case}-\d+)\s*$", trace, re.M)
        require(len(markers) == 1 and trace.count(markers[0] + "-complete") == 1, f"{name}: missing trace boundaries")
        events = continuity.events(directory, case, f["member"], markers[0])
        same(events, record["events"], case + " recorded events")
        path = record["path"]
        continuity.validate_path(f, path)
        duration = (len(path) - 1) * 320
        same(f"from={path[0]} to={path[-1]} hops={len(path) - 1} path={','.join(map(str, path))}",
             events[0]["data"], f"{case} trace path")
        if case == "pause":
            same(["start", "paused", "resumed", "arrived"], [event["event"] for event in events], "pause trace order")
            elapsed, cell = record["paused_elapsed_ms"], record["paused_cell"]
            require(0 < elapsed < duration and continuity.visible(path, elapsed) == cell, "invalid paused route position")
            same(f"elapsed={elapsed} cell={cell}", events[1]["data"], "pause trace position")
            same(events[1]["data"], events[2]["data"], "resumed trace position")
            require((events[2]["device_epoch"] - events[1]["device_epoch"]) * 1000 > duration, "insufficient pause")
            require(record["goal"] in f["stations"][2], "pause trace goal outside hobby station")
            same(record["start_to_pause_ms"], continuity.check_active_time(events[0], events[1], elapsed), "pause timing")
            same(record["resume_to_arrival_ms"], continuity.check_active_time(events[2], events[3], duration - elapsed),
                 "resumed timing")
        else:
            wanted = ["start", "queued", "queued", "arrived", "dispatch"]
            same(wanted, [event["event"] for event in events], "queue trace order")
            calibration = record["calibration_walk"]
            walk_elapsed, walk_cell = calibration["device_elapsed_ms"], calibration["painted_cell"]
            same(f"elapsed={walk_elapsed} cell={walk_cell} action=-1 target={before['roomCell']}", events[1]["data"],
                 "queued walk trace")
            plan = continuity.queue_tap_plan(path, calibration["host_send_ms"], walk_elapsed,
                                             calibration["host_observed_ms"])
            same(plan, {key: record[key] for key in plan}, "calibrated queue tap plan")
            require(0 <= walk_elapsed <= record["queued_elapsed_ms"] < duration and walk_cell in path,
                    "invalid queue elapsed positions")
            same(plan["tapped_cell"], record["painted_cell"], "queued talk painted cell")
            same(-5, record["queued_action"], "queued talk action")
            same(f["member"], record["queued_target"], "queued talk target")
            same(f"elapsed={record['queued_elapsed_ms']} cell={record['painted_cell']} action=-5 target={f['member']}",
                 events[2]["data"], "queued talk trace")
            same(f"elapsed={duration} cell={path[-1]} action=-5 target={f['member']}",
                 events[4]["data"], "queued talk dispatch")
            same(record["start_to_arrival_ms"], continuity.check_active_time(events[0], events[3], duration),
                 "queue arrival timing")
        same(f"to={path[-1]}", events[3]["data"], f"{case} trace arrival")
        traces[case] = {"filename": name, "sha256": file_sha(file_at(directory, name)), "event_count": len(events)}

    meal = result["shared_meal"]
    before, after = (typed_save(meal[phase], schema, "meal." + phase, pre_pause=True) for phase in ("before", "after"))
    reload = typed_save(meal["reloaded"], schema, "meal.reloaded")
    expected = dict(before, minute=510, funds=312, supplyStock=0, food=80, fun=75, social=86,
                    skill4=before["skill4"] + 12, skill6=before["skill6"] + 8,
                    contacts=f'{f["member"]},68,5,1,480,5;{f["contact"]},60,5,1,470,2',
                    homeCare=f'1,{f["seed"]},{f["home"]},{f["member"]},6,100,91,0,1,2')
    venue.assert_save(expected, after)
    venue.assert_save(dict(after, roomCell=reload["roomCell"], weekend=True), reload)
    readiness = {}
    for label, channel, reason, enabled in (
        ("cooldown", "Phone call", "Conversation cooldown until 08:20.", False),
        ("daily-limit", "Phone call", "Daily conversation limit reached.", False),
        ("ready-phone", "Phone call", "Ready to talk.", True),
        ("reloaded-memory", "Local conversation", "Ready to talk.", True),
        ("sleeping", "Phone call", "They're sleeping right now.", False),
    ):
        readiness[label] = dict(channel=channel, reason=reason, enabled=enabled, cancel_save_unchanged=True)
        lines = read_text(directory, panels[label]["filename"])
        require(channel in lines and reason in lines, f"continuity {label}: channel or reason missing from text")
    same(readiness, result["readiness"], "continuity readiness")
    return {"typed_save_snapshots": 7, "screenshots": images, "text_panels": panels, "motion_traces": traces}


def audit(args, report):
    commit = args.commit
    require(re.fullmatch(r"[0-9a-f]{40}", commit), "supply the full lowercase published commit SHA")
    same(commit, git_text(args.repo, "rev-parse", "--verify", f"{commit}^{{commit}}"), "Git commit")
    report["source_tree"] = git_text(args.repo, "rev-parse", f"{commit}^{{tree}}")
    report["stage"] = "source checkout"
    with committed_checkout(args.repo, commit, args.scratch) as (source, work):
        production = {suite: importlib.import_module("emulator_ai_" + suite) for suite in SUITES}

        report["stage"] = "APK package"
        package = report["package"] = audit_package(args.apk_dir, commit, args.tracks, args.manifest_reader)
        results, fixtures, blob_hashes = {}, {}, {}
        reports = report["api30"] = {}
        for suite in SUITES:
            report["stage"] = f"{suite} installed result"
            result = results[suite] = audit_native_result(args.evidence_dir, suite, commit, package["apk_sha256"])
            reports[suite] = {"native_runtime_executed": True, "android_sdk": 30, "verified_packaged_commit": commit,
                              "installed_apk_sha256": result["installed_apk_sha256"]}
            report["stage"] = f"{suite} fixture and Git source hashes"
            fixtures[suite], observed = audit_fixture(args.evidence_dir, suite, production[suite], source, commit,
                                                      work, blob_hashes)
            reports[suite].update(observed)

        report["stage"] = "agenda save schema"
        schema = save_schema(source, fixtures["agenda"]["save_keys"])
        venue = production["venue"]
        checks = {
            "agenda": lambda: audit_agenda(args.evidence_dir, fixtures["agenda"], results["agenda"],
                                          schema, production["agenda"], venue),
            "venue": lambda: audit_venue(args.evidence_dir, fixtures["venue"], results["venue"], schema, venue),
            "continuity": lambda: audit_continuity(args.evidence_dir, fixtures["continuity"], results["continuity"],
                                                   schema, production["continuity"], venue),
        }
        for suite in SUITES:
            report["stage"] = f"{suite} captures and save invariants"
            reports[suite].update(checks[suite]())
            reports[suite]["passed"] = True
        report["verified_distinct_source_files"] = len(blob_hashes)
    report["stage"] = "complete"


def concise(report):
    if report["passed"]:
        output = ["# Android 0.40 artifact audit passed", "",
                  f"Source commit `{report['source_commit']}`",
                  f"APK SHA-256 `{report['package']['apk_sha256']}`",
                  f"BDM2 bank with {report['package']['soundtrack']['count']} tracks and 74 archive tracks.",
                  f"Installed API 30 agenda, venue and continuity evidence matched the APK and "
                  f"{report['verified_distinct_source_files']} distinct source files.", ""]
    else:
        output = ["# Android 0.40 artifact audit failed", "",
                  f"Source commit `{report['source_commit']}`",
                  f"Stage `{report['stage']}`", "", report["error"], ""]
    return "\n".join(output + ["## Scope", "", *("- " + item for item in LIMITS), ""])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("commit")
    parser.add_argument("apk_dir", type=Path)
    parser.add_argument("evidence_dir", type=Path)
    parser.add_argument("--repo", type=Path, default=Path.cwd())
    parser.add_argument("--manifest-reader", type=Path, default=Path("/tmp/bore40-apk-manifest.py"))
    parser.add_argument("--scratch", type=Path, default=Path("/tmp/bore40-audit"))
    parser.add_argument("--tracks", type=int, choices=(126, 127), default=126)
    parser.add_argument("--json-out", type=Path)
    parser.add_argument("--report-out", type=Path)
    args = parser.parse_args()
    if sys.flags.optimize:
        parser.error("Production assertions require Python without -O/-OO or PYTHONOPTIMIZE")
    sys.dont_write_bytecode = True
    args.scratch.mkdir(parents=True, exist_ok=True)
    args.repo = args.repo.resolve()
    args.scratch = args.scratch.resolve()
    args.json_out = args.json_out or (args.scratch / "verification.json")
    args.report_out = args.report_out or (args.scratch / "verification.md")
    report = {"passed": False, "source_commit": args.commit, "stage": "commit verification", "limits": LIMITS}
    try:
        audit(args, report)
    except Exception as error:
        report["error"] = str(error) or error.__class__.__name__
        report["error_type"] = type(error).__name__
        frame = traceback.extract_tb(error.__traceback__)[-1]
        report["error_location"] = f"{Path(frame.filename).name}:{frame.lineno}"
    else:
        report["passed"] = True
    args.json_out.write_text(json.dumps(report, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    summary = concise(report)
    args.report_out.write_text(summary, encoding="utf-8")
    print(summary, end="")
    return 0 if report["passed"] else 1


if __name__ == "__main__":
    sys.exit(main())
