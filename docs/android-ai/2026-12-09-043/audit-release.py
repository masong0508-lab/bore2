#!/usr/bin/env python3
"""Re-audit the downloaded 0.43 packages and recorded CI execution, without a device.

Run from any checkout containing the pinned application commit. Inputs are the
eight extracted artifact directories and their original ZIPs; see README.md.
The 0.40 auditor supplies reusable typed-save, PNG, and source-fixture checks.
The required --pins file rejects unpublished source/run placeholders.
"""
import argparse
from contextlib import contextmanager
from collections import Counter
from datetime import datetime
import gzip
import hashlib
import importlib
import importlib.util
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET
import zipfile

from PIL import Image, ImageChops

COMMIT = None
TREE = None
VERSION_CODE = None
VERSION_NAME = None
RUN_IDS = None
HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
OLD = HERE.with_name("2026-12-08-040")
sys.dont_write_bytecode = True
sys.path.insert(0, str(OLD / "api30"))
import audit as previous
import supplemental


def load(path):
    return previous.load_json(path.read_text())


def write(path, value):
    path.write_text(json.dumps(value, indent=2, ensure_ascii=False) + "\n")


def require(ok, message):
    previous.require(ok, message)


def same(expected, actual, label):
    previous.same(expected, actual, label)


def digest(path):
    return previous.file_sha(path)


def module(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    value = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(value)
    return value


def validate_pins(value):
    require(type(value) is dict, "release pins must be an object")
    same({"source_commit", "source_tree", "version_code", "version_name", "runs", "run_attempts"},
         set(value), "release pin fields")
    for key in ("source_commit", "source_tree"):
        require(type(value[key]) is str and re.fullmatch(r"[0-9a-f]{40}", value[key]) is not None,
                "release pin is pending or invalid: " + key)
    same(43, value["version_code"], "release version code")
    same("0.43-resident-focus", value["version_name"], "release version name")
    require(type(value["runs"]) is dict, "release run pins must be an object")
    same({"normal", "build", "full"}, set(value["runs"]), "release run roles")
    require(all(type(run) is int and run > 0 for run in value["runs"].values()),
            "release workflow IDs are pending or invalid")
    require(len(set(value["runs"].values())) == 3, "release workflow IDs must be distinct")
    require(type(value["run_attempts"]) is dict, "release run attempts must be an object")
    same({"normal", "build", "full"}, set(value["run_attempts"]), "release attempt roles")
    require(all(type(attempt) is int and attempt > 0 for attempt in value["run_attempts"].values()),
            "release workflow attempts are pending or invalid")
    return value


def validate_run_attempt(run, pins):
    roles = [role for role, run_id in pins["runs"].items() if run_id == run["id"]]
    require(len(roles) == 1, "workflow run is not uniquely pinned")
    role = roles[0]
    same(pins["runs"][role], run["id"], "workflow ID " + role)
    same(pins["run_attempts"][role], run["run_attempt"], "pinned workflow attempt " + role)


def artifact_selection(path):
    selected = {}
    for row in path.read_text().splitlines():
        parts = row.split()
        require(len(parts) == 2 and parts[1].isdigit(), "invalid artifact selection row")
        label, number = parts[0], int(parts[1])
        require(label not in selected and number > 0, "duplicate or invalid artifact selection")
        selected[label] = number
    expected = {variant+"-"+suffix for variant in ("normal","full") for suffix in ("apk","render","api24","api35")}
    same(expected, set(selected), "complete artifact selection")
    same(8, len(set(selected.values())), "distinct selected artifact IDs")
    return selected


@contextmanager
def committed_source(scratch):
    """A detached worktree also supports the shallow, partial source checkout."""
    with tempfile.TemporaryDirectory(prefix="release43-", dir=scratch) as name:
        work = Path(name)
        source = work / "source"
        previous.git(REPO,"-c","core.hooksPath=/dev/null","worktree","add","--quiet","--detach",str(source),COMMIT)
        old_tmp, old_tempdir = os.environ.get("TMPDIR"), tempfile.tempdir
        os.environ["TMPDIR"], tempfile.tempdir = name, name
        try:
            sparse = subprocess.run(["git","-C",str(source),"config","--get","core.sparseCheckout"],
                                    stdout=subprocess.PIPE,check=False,text=True)
            if sparse.stdout.strip() == "true":
                previous.git(source,"sparse-checkout","add",
                             "/assets/SONGS.BIN","/assets/dsmusic.bin","/assets/songs.inc")
            same(COMMIT,previous.git_text(source,"rev-parse","HEAD"),"detached source")
            same("",previous.git_text(source,"status","--porcelain","--untracked-files=all"),"clean source")
            sys.path[:0] = [str(source/"ports/android/test"),str(source/"tools")]
            yield source,work
        finally:
            tempfile.tempdir = old_tempdir
            if old_tmp is None:
                os.environ.pop("TMPDIR",None)
            else:
                os.environ["TMPDIR"] = old_tmp
            previous.git(REPO,"worktree","remove",str(source))


def artifact(label, records, base, artifact_name, run_id, artifact_id):
    matches = [a for run in records["runs"] if run["id"] == run_id
               for a in run["artifacts"] if a["name"] == artifact_name and a["id"] == artifact_id]
    require(len(matches) == 1, "ambiguous artifact " + label)
    item = matches[0]
    same(COMMIT, item["workflow_run"]["head_sha"], label + " source")
    archive = base / (label + ".zip")
    same(item["size_in_bytes"], archive.stat().st_size, label + " ZIP bytes")
    same(item["digest"], "sha256:" + digest(archive), label + " ZIP digest")
    with zipfile.ZipFile(archive) as zipped:
        members = [entry for entry in zipped.infolist() if not entry.is_dir()]
        require(len({entry.filename for entry in members}) == len(members), "duplicate ZIP member")
        for entry in members:
            name = Path(entry.filename)
            require(not name.is_absolute() and ".." not in name.parts, "invalid member path")
            same(zipped.read(entry), (base / label / name).read_bytes(), label + " extracted " + str(name))
    return {"id": item["id"], "name": item["name"], "run_id": run_id,
            "zip_bytes": item["size_in_bytes"], "zip_sha256": digest(archive),
            "verified_extracted_files": len(members)}


def package(directory, tracks):
    apk = directory / "BORE2-Android.apk"
    sha = digest(apk)
    same(COMMIT, (directory / "source-commit.txt").read_text().strip(), "package source")
    same(sha, (directory / "apk.sha256").read_text().split()[0], "APK checksum sidecar")
    manifest = json.loads(subprocess.check_output(
        [sys.executable, "-I", "-B", str(OLD / "api30/read-apk-manifest.py"), str(apk)]))
    for key, value in {"package": "com.bore2.game", "versionCode": VERSION_CODE,
                       "versionName": VERSION_NAME, "compileSdkVersion": 35}.items():
        same(value, manifest["manifest"][key], "manifest " + key)
    same({"minSdkVersion": 24, "targetSdkVersion": 35}, manifest["uses-sdk"], "SDK levels")
    with zipfile.ZipFile(apk) as zipped:
        require(zipped.testzip() is None, "APK ZIP CRC")
        require(len(zipped.namelist()) == len(set(zipped.namelist())), "duplicate APK member")
        same(zipfile.ZIP_STORED, zipped.getinfo("assets/dsmusic.bin").compress_type, "bank storage")
        bank = zipped.read("assets/dsmusic.bin")
        soundtrack = previous.load_json(zipped.read("assets/soundtrack.json"))
    same(load(directory / "soundtrack.json"), soundtrack, "soundtrack sidecar")
    same({"count": tracks, "archive_count": 74, "sha256": hashlib.sha256(bank).hexdigest(), "format": "BDM2",
          "source": "full baseline" if tracks == 126 else "validated recovery"}, soundtrack, "bank metadata")
    importlib.import_module("preserve_soundtrack").ds_records(bank, tracks)
    alignment = importlib.import_module("verify_android_package").verify_apk(apk)
    same(dict(alignment, apk="app-debug.apk"), load(directory / "native-alignment.json"), "native package sidecar")
    signers = module("signers", OLD / "read-apk-signers.py").read(apk)
    signers.pop("apk")
    old = load(HERE.with_name("2026-12-09-042") / "release-audit.json")["packages"][
        "normal" if tracks == 126 else "full"]["package"]
    certs = lambda x: [s["certificate_sha256"] for s in x["v2_signers"]]
    old_soundtrack = old["soundtrack"]
    return {"apk_bytes": apk.stat().st_size, "apk_sha256": sha, "manifest": manifest,
            "soundtrack": soundtrack, "bank_bytes": len(bank), "native_alignment": alignment,
            "soundtrack_matches_042": old_soundtrack == soundtrack,
            "public_signer_identity": signers, "previous_042_certificates": certs(old["public_signer_identity"]),
            "signer_matches_042": certs(old["public_signer_identity"]) == certs(signers)}


def job_log(records, run_id, name, logs):
    run, = [r for r in records["runs"] if r["id"] == run_id]
    job, = [j for j in run["jobs"] if j["name"] == name]
    same("completed", job["status"], name + " status")
    same("success", job["conclusion"], name + " conclusion")
    raw = gzip.decompress((logs / ("job-" + str(job["id"]) + ".log.gz")).read_bytes())
    require(COMMIT in raw.decode(), name + " exact-source checkout absent")
    return job, raw.decode().splitlines(), hashlib.sha256(raw).hexdigest()


def source_equivalence(source, blob_hashes):
    """Tie all preserved host inputs and the new query/player tests to CI HEAD."""
    manifest_path = HERE / "host-source-manifest.json"
    relative = manifest_path.relative_to(REPO).as_posix()
    same(manifest_path.read_bytes(), previous.git(source,"cat-file","blob",COMMIT+":"+relative),
         "preserved host manifest at published source")
    manifest = load(manifest_path)
    same("finalized-after-passing-host-gate", manifest["status"], "finalized host input manifest")
    files = manifest["files"]
    for path, expected in files.items():
        raw = previous.git(source,"cat-file","blob",COMMIT+":"+path)
        actual = hashlib.sha256(raw).hexdigest()
        same(expected,actual,"host/CI source equivalence " + path)
        if path in blob_hashes:
            same(blob_hashes[path],actual,"fixture/host source equivalence " + path)
        blob_hashes[path] = actual
    names = ("ResidentSnapshotTest.java", "run_resident_snapshot.py", "PlayerContinuityViewTest.java",
             "run_player_continuity.py", "emulator_player_continuity.py", "test_emulator_player_continuity.py")
    new_tests = {"ports/android/test/"+name: files["ports/android/test/"+name] for name in names}
    stubs = {path: sha for path,sha in files.items() if path.startswith("ports/android/test/continuity_stubs/")}
    same(8, len(stubs), "production View regression stub inputs")
    for name in ("IndoorContinuityViewTest.java", "NavigationFixture.java", "ai_fixture.c", "planning_route_fixture.c",
                 "ResidentGridActivityTest.java.in", "resident_grid_fixture.c", "run_resident_grid_activity.py"):
        require("ports/android/test/"+name in files, "missing host fixture input " + name)
    workflow = previous.git(source,"cat-file","blob",COMMIT+":.github/workflows/build-android.yml").decode()
    for command in ("run: python3 -B ports/android/test/run_resident_grid_activity.py",
                    "run: python3 -B ports/android/test/run_resident_snapshot.py",
                    "run: python3 -B ports/android/test/run_player_continuity.py",
                    "python3 -B -m unittest discover -s ports/android/test -p test_emulator_player_continuity.py -v",
                    "python3 -B ports/android/test/emulator_player_continuity.py --fixture-only",
                    "&& /usr/bin/python3 ports/android/test/emulator_player_continuity.py --apk /tmp/bore-apk/BORE2-Android.apk"):
        require(command in workflow, "required regression absent from published workflow: " + command)
    gate = manifest["host_gate"]
    gate_path = REPO / gate["path"]
    same(gate["sha256"], digest(gate_path), "preserved full host log")
    same(gate_path.read_bytes(), previous.git(source,"cat-file","blob",COMMIT+":"+gate["path"]),
         "full host log at published source")
    same(24, gate["portable_steps"], "complete local host gate steps")
    same(0, gate["exit_code"], "complete local host gate exit")
    require("HOST GATE PASS: 24 portable workflow steps." in gate_path.read_text() and
            "HOST_GATE_EXIT=0" in gate_path.read_text(), "complete local host gate markers")
    return {"passed": True, "source_commit": COMMIT, "source_tree": TREE,
            "host_manifest_sha256": digest(manifest_path), "host_input_files_verified":len(files),
            "new_regression_files":new_tests, "continuity_stub_files":stubs,
            "host_gate":gate,
            "native_fixture_sha256":"c77607533c90370496089b6f6d061808d769bc1534cedeae831e3c281c8cd7f0"}


def one(lines, marker):
    values = [line for line in lines if marker in line]
    require(len(values) == 1, "expected one log marker " + marker)
    return values[0]


def audit_audio_trace(music, result, background):
    """Validate two foreground sessions and the recorded same-process audio trace."""
    from emulator_compat import require_advance
    same(1, music.count("loaded track=1 name="), "score load count")
    # Startup can gain focus from the existing finite foreground-recovery path.
    # Count actual grants, rather than requiring a particular callback to win.
    requests = [(line, re.search(r"focus request source=([\w-]+) result=(\d+)",line))
                for line in music.splitlines() if "focus request source=" in line]
    require(all(match is not None for _,match in requests), "unparsed focus request")
    sessions = []
    allowed = {"resume", "top-resumed", "window-focus", "foreground-delay"}
    for line,match in requests:
        source,status = match.groups()
        require(source in allowed, "unexpected foreground grant source")
        require(status in ("0","1"), "unexpected focus request result")
        if source == "resume":
            sessions.append([])
        require(sessions, "focus trace starts without resume")
        sessions[-1].append((line,source,status))
    same(2,len(sessions),"two foreground sessions")
    focus,sources,retries = [],[],[]
    for session in sessions:
        grants = [entry for entry in session if entry[2] == "1"]
        same(1,len(grants),"one actual focus grant per foreground session")
        same(grants[0],session[-1],"focus requests stop after grant")
        attempts = sum(entry[1] == "foreground-delay" for entry in session)
        require(attempts <= 3,"foreground recovery retry budget exceeded")
        retries.append(attempts)
        focus.append(grants[0][0])
        sources.append(grants[0][1])
    require(music.index(focus[0]) < music.index("loaded track=1 name="), "score loaded before startup focus")
    startup_at = focus[0].split()[1]
    resumed_at = focus[-1].split()[1]
    progress = []
    for line in music.splitlines():
        found = re.search(r"progress track=(\d+) rendered=(\d+) played=(\d+) peak=(\d+) loops=(\d+)", line)
        if found:
            track, *values = map(int, found.groups())
            same(1, track, "compat track")
            progress.append((line.split()[1], values))
    require(all(stamp > startup_at for stamp,_ in progress), "audio progressed before startup focus")
    before = [v for stamp, v in progress if stamp < resumed_at]
    after = [v for stamp, v in progress if stamp > resumed_at]
    same(before[-2:], result["initial_progress"], "initial AudioTrack evidence")
    same(after[:2], result["resumed_progress"], "resumed AudioTrack evidence")
    require_advance(*result["initial_progress"])
    require_advance(*result["resumed_progress"])
    background_rows = [list(map(int, match)) for match in re.findall(
        r"progress track=1 rendered=(\d+) played=(\d+) peak=(\d+) loops=(\d+)",background)]
    same(before,background_rows,"background diagnostic contains the exact pre-resume progress")
    stamp_format = "%H:%M:%S.%f"
    quiet = (datetime.strptime(resumed_at, stamp_format) -
             datetime.strptime(progress[-len(after)-1][0], stamp_format)).total_seconds()
    require(quiet >= 3.5, "background trace too short")
    return {"audio_quiet_seconds":quiet,"focus_grant_sources":sources,
            "foreground_retry_attempts":retries,
            "denied_focus_requests":sum(match[2]=="0" for _,match in requests)}


def compat(directory, api, tracks, lines):
    from emulator_compat import page_size_from_auxv, platform_info
    from emulator_log import process_log, require_healthy_app
    result = load(directory / "compat-results.json")
    device = load(directory / "compat-device.json")
    require(result["result"] == "PASS" and result["phase"] == "complete" and "error" not in result, "compat success")
    same(device, result["device"], "compat device evidence")
    pages = 4096 if api == 24 else 16384
    expected = platform_info(device["api_raw"], device["page_size_raw"], device["abi"], str(api), str(pages))
    same(expected, {k: device[k] for k in expected}, "runtime device facts")
    same("x86_64", device["abi"], "runtime ABI")
    if api == 24:
        same(4096, page_size_from_auxv(bytes.fromhex(device["auxv_hex"]), "x86_64"), "AT_PAGESZ")
    same(tracks, result["bank_count"], "runtime bank count")
    same(74, result["archive_count"], "runtime archive count")
    same(True, result["background_paused"], "background pause")
    raw = (directory / "music-raw-1.log").read_text(errors="replace")
    music = (directory / "compat-music-logcat.txt").read_text()
    same(music, process_log(raw, "com.bore2.game", result["pid"]), "process-scoped audio trace")
    require_healthy_app(music)
    same([(str(tracks), "74")], re.findall(r"catalog count=(\d+) archive=(\d+)", music), "logged catalog")
    background = process_log((directory / "compat-background-logcat.txt").read_text(errors="replace"),
                             "com.bore2.game", result["pid"])
    audio = audit_audio_trace(music,result,background)
    crops, images = {}, {}
    for name in ("compat-world", "compat-orbit", "compat-resumed-world"):
        nodes = ET.parse(directory / (name + ".xml"))
        view, = [n for n in nodes.iter("node")
                 if n.get("content-desc", "").startswith("San Boreas 3D neighborhood.")]
        box = list(map(int, re.findall(r"\d+", view.get("bounds", ""))))
        images[name] = previous.screenshot(directory, name + ".png")
        with Image.open(directory / (name + ".png")) as picture:
            x,y,X,Y = box
            require(0 <= x < X <= picture.width and 0 <= y < Y <= picture.height, "viewport bounds")
            crops[name] = picture.convert("RGB").crop(box)
        if name != "compat-resumed-world":
            same(result["baseline_viewport" if name == "compat-world" else "orbit_viewport"], box, "viewport")
    same(result["baseline_viewport"], result["orbit_viewport"], "stable orbit viewport")
    diff = ImageChops.difference(crops["compat-world"], crops["compat-orbit"]).resize((160,120))
    changed = sum(max(pixel) > 12 for pixel in diff.get_flattened_data()) / (160*120)
    require(changed > .04, "world did not orbit")
    same(round(changed,4), result["orbit_changed_fraction"], "measured orbit change")
    logged = json.loads(one(lines, "Android compatibility PASS {").split("Android compatibility PASS ",1)[1])
    same(result, logged, "workflow and saved compatibility results")
    require(not (directory / "compat-failure.png").exists(), "compatibility failure capture")
    return {"passed": True, "api": api, "page_bytes": pages, "abi": device["abi"],
            "orbit_changed_fraction": round(changed,4), **audio,
            "same_process_audio_trace_verified": True, "screenshots": images}


def main():
    global COMMIT, TREE, VERSION_CODE, VERSION_NAME, RUN_IDS
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("artifacts", type=Path)
    p.add_argument("--scratch", type=Path, required=True)
    p.add_argument("--output", type=Path, required=True)
    p.add_argument("--pins", type=Path, required=True)
    args = p.parse_args()
    require(not sys.flags.optimize, "run without Python optimization")
    pins = validate_pins(load(args.pins))
    COMMIT, TREE = pins["source_commit"], pins["source_tree"]
    VERSION_CODE, VERSION_NAME, RUN_IDS = pins["version_code"], pins["version_name"], pins["runs"]
    args.artifacts, args.scratch = args.artifacts.resolve(), args.scratch.resolve()
    args.scratch.mkdir(parents=True, exist_ok=True)
    records = load(HERE / "ci-records.json")
    selected_artifacts = artifact_selection(HERE / "artifact-downloads.tsv")
    same(COMMIT, records["source_commit"], "CI source")
    same(TREE, records["source_tree"], "recorded source tree")
    same(TREE, previous.git_text(REPO, "rev-parse", COMMIT + "^{tree}"), "Git source tree")
    expected_jobs = {
        RUN_IDS["normal"]: {"bootstrap", "render-qa", "API 24 / 4096-byte pages", "API 35 / 16384-byte pages"},
        RUN_IDS["build"]: {"Generated-world map/lot coherence", "disc"},
        RUN_IDS["full"]: {"native-banks", "ds-disc", "dreamcast-disc", "ps1-runtime", "ps1-disc",
                     "android / bootstrap", "android / render-qa", "android / API 24 / 4096-byte pages",
                     "android / API 35 / 16384-byte pages"},
    }
    same(sorted(expected_jobs), sorted(r["id"] for r in records["runs"]), "all three workflows")
    for run in records["runs"]:
        same(COMMIT, run["head_sha"], "workflow source")
        same(TREE, run["head_tree"], "workflow source tree")
        same("main", run["head_branch"], "published source branch")
        same("push", run["event"], "source push workflow")
        validate_run_attempt(run,pins)
        same("completed", run["status"], "workflow status")
        same("success", run["conclusion"], "workflow result")
        same(sorted(expected_jobs[run["id"]]), sorted(j["name"] for j in run["jobs"]), "complete job set")
        require(all(j["conclusion"] == "success" for j in run["jobs"]), "unsuccessful CI job")
        for job in run["jobs"]:
            same(COMMIT,job["head_sha"],"individual job source")
    report = {"source_commit": COMMIT, "source_tree": TREE, "passed": False,
              "release_pins_sha256":digest(args.pins), "version_code":VERSION_CODE, "version_name":VERSION_NAME,
              "workflow_run_attempts":pins["run_attempts"],
              "artifact_selection_sha256":digest(HERE / "artifact-downloads.tsv"),
              "scope": "Offline audit of CI-installed x86_64 Android emulator evidence; no local Android runtime execution.",
              "ci_jobs_passed": sum(len(r["jobs"]) for r in records["runs"]), "packages": {}}
    with committed_source(args.scratch) as (source, work):
        production = {suite: importlib.import_module("emulator_ai_" + suite)
                      for suite in ("care", "agenda", "venue", "continuity")}
        production["player-continuity"] = importlib.import_module("emulator_player_continuity")
        player_audit = module("player_audit", HERE / "audit-player.py")
        blob_hashes, all_care_saves, all_player_saves = {}, {}, {}
        for variant, tracks, run_id in (("normal",126,RUN_IDS["normal"]),("full",127,RUN_IDS["full"])):
            print("Auditing", variant, "APK, source manifests and native evidence", flush=True)
            entry = report["packages"][variant] = {"artifacts": {}}
            for suffix, name in (("apk","BORE2-Android-candidate"),("render","BORE2-android-render-evidence"),
                                 ("api24","BORE2-android-api24-page4096-evidence"),
                                 ("api35","BORE2-android-api35-page16384-evidence")):
                label = variant+"-"+suffix
                entry["artifacts"][suffix] = artifact(label,records,args.artifacts,name,run_id,selected_artifacts[label])
            entry["package"] = pack = package(args.artifacts / (variant+"-apk"), tracks)
            directory = args.artifacts / (variant+"-render")
            fixtures, results, suites = {}, {}, {}
            for suite, prod in production.items():
                results[suite] = previous.audit_native_result(directory,suite,COMMIT,pack["apk_sha256"])
                fixtures[suite], suites[suite] = previous.audit_fixture(directory,suite,prod,source,COMMIT,work,blob_hashes)
            schema = previous.save_schema(source,fixtures["agenda"]["save_keys"])
            for suite, check in (("agenda",lambda: previous.audit_agenda(directory,fixtures["agenda"],results["agenda"],schema,production["agenda"],production["venue"])),
                                 ("venue",lambda: previous.audit_venue(directory,fixtures["venue"],results["venue"],schema,production["venue"])),
                                 ("continuity",lambda: previous.audit_continuity(directory,fixtures["continuity"],results["continuity"],schema,production["continuity"],production["venue"]))):
                detail = check()
                count = detail.get("typed_save_snapshots", detail.get("typed_full_saves"))
                require(type(count) is int and count > 0, "missing typed save count for " + suite)
                suites[suite].update(passed=True,typed_save_snapshots=count)
            care = production["care"]
            care.assert_result(fixtures["care"],results["care"],fixture_only=False)
            captures = {}
            for name, capture in results["care"]["captures"].items():
                previous.typed_save(capture["save"],schema,"care "+name)
                same(capture["ui"],previous.read_text(directory,capture["text"]).splitlines(),"care text "+name)
                captures[name] = previous.screenshot(directory,capture["screenshot"])
            suites["care"].update(passed=True,fixture_save_count=len(fixtures["care"]["states"]),
                                 capture_save_count=len(captures),typed_keys=len(schema),
                                 reload_pids=results["care"]["reloads"],captures=captures)
            all_care_saves[variant] = {k:v["save"] for k,v in results["care"]["captures"].items()}
            old_care = load(HERE.with_name("2026-12-09-042")/"runtime"/variant/"care-results.json")
            same({k:v["save"] for k,v in old_care["captures"].items()},all_care_saves[variant],
                 variant + " care behavior unchanged from 0.42")
            suites["care"]["complete_saves_equal_042"] = True
            suites["player-continuity"].update(player_audit.audit(
                directory,fixtures["player-continuity"],results["player-continuity"],schema,
                production["player-continuity"],previous))
            all_player_saves[variant] = {name:results["player-continuity"][name]
                                        for name in ("before","during","during_later","after","after_observation")}
            entry["api30"] = suites
            prefix = "" if variant == "normal" else "android / "
            job, lines, log_sha = job_log(records,run_id,prefix+"render-qa",HERE/"ci-logs")
            apk_zip_digest = entry["artifacts"]["apk"]["zip_sha256"]
            one(lines,"SHA256 digest of downloaded artifact is "+apk_zip_digest)
            care_line = one(lines,"Installed household Wait, lunch reload and home-arrival controls PASS")
            player_line = one(lines,"Installed Android player continuity PASS: "+COMMIT+" "+pack["apk_sha256"])
            entry["installed_gate"] = {"job_id":job["id"],"log_sha256":log_sha,"care_pass_line":care_line,
                                       "player_continuity_pass_line":player_line}
            extra = {
                "backup": supplemental.check_backup(load(directory/"backup-results.json")),
                "music": supplemental.check_music(load(directory/"music-results.json"),tracks),
                "ai": supplemental.check_ai(directory,load(directory/"ai-results.json"),source,COMMIT),
                "planning": supplemental.check_planning(directory,load(directory/"planning-results.json"),source,COMMIT,pack["apk_sha256"]),
                "gl-failure": supplemental.check_gl(directory,load(directory/"gl-failure-results.json")),
            }
            for name, files in supplemental.STEPS.items():
                for filename in files:
                    previous.file_at(directory,filename)
            failures = [f.name for f in directory.iterdir() if re.search(r"(?:-failure[.\-]|^timeout[.\-])",f.name)
                        and f.name != "gl-failure-results.json"]
            same([],failures,"harness failure files")
            entry["existing_api30_checks"] = {k:"pass" for k in extra}
            entry["existing_api30_checks"].update({k:"capture files present; installed command chain passed" for k in supplemental.STEPS})
            entry["compatibility"] = {}
            for api in (24,35):
                pages = 4096 if api == 24 else 16384
                job, lines, log_sha = job_log(records,run_id,prefix+f"API {api} / {pages}-byte pages",HERE/"ci-logs")
                one(lines,"SHA256 digest of downloaded artifact is "+apk_zip_digest)
                install = lines.index(one(lines,"Performing Streamed Install"))
                require(lines[install+1].endswith("Z Success"),"Android install did not succeed")
                detail = compat(args.artifacts/(variant+f"-api{api}"),api,tracks,lines)
                entry["compatibility"][str(api)] = dict(detail,job_id=job["id"],log_sha256=log_sha)
            bootstrap, lines, log_sha = job_log(records,run_id,prefix+"bootstrap",HERE/"ci-logs")
            cache_step, = [s for s in bootstrap["steps"] if s["name"] ==
                           "Verify bounded resident map reuse through the production Activity"]
            same("success",cache_step["conclusion"],"resident cache regression CI step")
            cache_pass = one(lines,"Resident Activity grid: 61 checks; populated split-wait loads 7 -> 2;")
            require(cache_pass.endswith("controls PASS"),"resident cache regression result")
            fixture_pass = one(lines,"Native resident windows SHA-256: c77607533c90370496089b6f6d061808d769bc1534cedeae831e3c281c8cd7f0")
            for step_name in ("Verify bounded resident snapshot queries",
                              "Verify player walk suspension and resident continuity",
                              "Verify player continuity fixtures and native evidence checks"):
                step, = [step for step in bootstrap["steps"] if step["name"] == step_name]
                same("success",step["conclusion"],"new regression CI step " + step_name)
            snapshot_pass = one(lines,"Resident snapshot operation bound: 888 checks PASS (25 venue / 97 street evaluations; literal rosters, leases, roommates and edges)")
            player_pass = one(lines,"Player continuity PASS: 151 checks; frozen position/cell/callbacks/actions, frame-bounded resume, dialog requests, cancellation and resident handoff")
            schedule_hash = digest(source/"ports/android/app/src/main/java/com/bore2/game/ResidentSchedule.java")
            view_hash = digest(source/"ports/android/app/src/main/java/com/bore2/game/InteriorView.java")
            snapshot_source = one(lines,"Resident snapshot source SHA-256: "+schedule_hash)
            player_source = one(lines,"InteriorView SHA-256: "+view_hash)
            entry["bootstrap"] = {"job_id":bootstrap["id"],"log_sha256":log_sha,
                "toolchain_lines":[line for line in lines if "Path:" in line and "17.0.21" in line and "Temurin" in line],
                "resident_cache_regression":{"checks":61,"native_loads_before":7,"native_loads_after":2,
                                             "pass_line":cache_pass,"native_fixture_line":fixture_pass},
                "resident_snapshot_regression":{"checks":888,"venue_evaluations":25,"street_evaluations":97,
                                                "pass_line":snapshot_pass,"source_line":snapshot_source},
                "player_continuity_regression":{"checks":151,"pass_line":player_pass,"source_line":player_source},
                "care_test_lines":[line for line in lines if any(marker in line for marker in
                    ("HomeCareArrival:","HomeCareSchedule:","Weekly fixture:","Activity actual-method",
                     "Activity native grid requests:","Activity midnight,"))],
                "compiler_warning_lines":[line for line in lines if "system modules path not set" in line or "Thread.getId" in line]}
            require(entry["bootstrap"]["toolchain_lines"],"expected JDK 17 CI toolchain absent")
            same([],entry["bootstrap"]["compiler_warning_lines"],"CI compiler warnings")
        same(all_care_saves["normal"],all_care_saves["full"],"cross-bank complete care saves")
        same(all_player_saves["normal"],all_player_saves["full"],"cross-bank complete player-continuity saves")
        report["fixture_source_files_verified"] = len(blob_hashes)
        report["source_equivalence"] = source_equivalence(source,blob_hashes)
        report.update(verified_distinct_source_files=len(blob_hashes),cross_bank_care_saves_equal=True,
                      cross_bank_player_saves_equal=True,passed=True)
    write(args.output,report)
    print("PASS:",report["ci_jobs_passed"],"CI jobs; both APKs; 42 care captures; 10 player saves; four compatibility runs.")


if __name__ == "__main__":
    main()
