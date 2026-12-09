#!/usr/bin/env python3
"""Re-audit the downloaded 0.41 packages and recorded CI execution, without a device.

Run from any checkout containing the pinned application commit. Inputs are the
eight extracted artifact directories and their original ZIPs; see README.md.
The 0.40 auditor supplies reusable typed-save, PNG, and source-fixture checks.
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

COMMIT = "9786fba94363f83f208318045e0ed64de75c496e"
TREE = "ab2e35b49d67ac892d922706b886437e9b3edf99"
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


@contextmanager
def committed_source(scratch):
    """A detached worktree also supports the shallow, partial source checkout."""
    with tempfile.TemporaryDirectory(prefix="release41-", dir=scratch) as name:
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


def artifact(label, records, base, artifact_name, run_id):
    matches = [a for run in records["runs"] if run["id"] == run_id
               for a in run["artifacts"] if a["name"] == artifact_name]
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
    for key, value in {"package": "com.bore2.game", "versionCode": 41,
                       "versionName": "0.41-household-arrivals", "compileSdkVersion": 35}.items():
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
    old = load(OLD / "upgrade-signers.json")["apks"][1 if tracks == 126 else 2]
    certs = lambda x: [s["certificate_sha256"] for s in x["v2_signers"]]
    old_soundtrack = load(OLD / ("normal-package" if tracks == 126 else "candidate-package") / "soundtrack.json")
    return {"apk_bytes": apk.stat().st_size, "apk_sha256": sha, "manifest": manifest,
            "soundtrack": soundtrack, "bank_bytes": len(bank), "native_alignment": alignment,
            "soundtrack_matches_040": old_soundtrack == soundtrack,
            "public_signer_identity": signers, "previous_040_certificates": certs(old),
            "signer_matches_040": certs(old) == certs(signers)}


def job_log(records, run_id, name, logs):
    run, = [r for r in records["runs"] if r["id"] == run_id]
    job, = [j for j in run["jobs"] if j["name"] == name]
    same("completed", job["status"], name + " status")
    same("success", job["conclusion"], name + " conclusion")
    raw = gzip.decompress((logs / ("job-" + str(job["id"]) + ".log.gz")).read_bytes())
    require(COMMIT in raw.decode(), name + " exact-source checkout absent")
    return job, raw.decode().splitlines(), hashlib.sha256(raw).hexdigest()


def one(lines, marker):
    values = [line for line in lines if marker in line]
    require(len(values) == 1, "expected one log marker " + marker)
    return values[0]


def compat(directory, api, tracks, lines):
    from emulator_compat import page_size_from_auxv, platform_info, require_advance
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
    same(1, music.count("loaded track=1 name="), "score load count")
    focus = [line for line in music.splitlines() if "focus request source=resume result=1" in line]
    require(len(focus) == 2, "two foreground focus grants")
    resumed_at = focus[-1].split()[1]
    progress = []
    for line in music.splitlines():
        found = re.search(r"progress track=(\d+) rendered=(\d+) played=(\d+) peak=(\d+) loops=(\d+)", line)
        if found:
            track, *values = map(int, found.groups())
            same(1, track, "compat track")
            progress.append((line.split()[1], values))
    before = [v for stamp, v in progress if stamp < resumed_at]
    after = [v for stamp, v in progress if stamp > resumed_at]
    same(before[-2:], result["initial_progress"], "initial AudioTrack evidence")
    same(after[:2], result["resumed_progress"], "resumed AudioTrack evidence")
    require_advance(*result["initial_progress"])
    require_advance(*result["resumed_progress"])
    stamp_format = "%H:%M:%S.%f"
    quiet = (datetime.strptime(resumed_at, stamp_format) -
             datetime.strptime(progress[-len(after)-1][0], stamp_format)).total_seconds()
    require(quiet >= 3.5, "background trace too short")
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
            "orbit_changed_fraction": round(changed,4), "audio_quiet_seconds": quiet,
            "same_process_audio_trace_verified": True, "screenshots": images}


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("artifacts", type=Path)
    p.add_argument("--scratch", type=Path, required=True)
    p.add_argument("--output", type=Path, required=True)
    args = p.parse_args()
    require(not sys.flags.optimize, "run without Python optimization")
    args.artifacts, args.scratch = args.artifacts.resolve(), args.scratch.resolve()
    args.scratch.mkdir(parents=True, exist_ok=True)
    records = load(HERE / "ci-records.json")
    same(COMMIT, records["source_commit"], "CI source")
    same(TREE, previous.git_text(REPO, "rev-parse", COMMIT + "^{tree}"), "Git source tree")
    for run in records["runs"]:
        same(COMMIT, run["head_sha"], "workflow source")
        same("completed", run["status"], "workflow status")
        same("success", run["conclusion"], "workflow result")
        require(all(j["conclusion"] == "success" for j in run["jobs"]), "unsuccessful CI job")
    report = {"source_commit": COMMIT, "source_tree": TREE, "passed": False,
              "scope": "Offline audit of CI-installed x86_64 emulator evidence; no local native execution.",
              "ci_jobs_passed": sum(len(r["jobs"]) for r in records["runs"]), "packages": {}}
    with committed_source(args.scratch) as (source, work):
        production = {suite: importlib.import_module("emulator_ai_" + suite)
                      for suite in ("care", "agenda", "venue", "continuity")}
        blob_hashes, all_care_saves = {}, {}
        for variant, tracks, run_id in (("normal",126,48240178718),("full",127,48240178670)):
            print("Auditing", variant, "APK, source manifests and native evidence", flush=True)
            entry = report["packages"][variant] = {"artifacts": {}}
            for suffix, name in (("apk","BORE2-Android-candidate"),("render","BORE2-android-render-evidence"),
                                 ("api24","BORE2-android-api24-page4096-evidence"),
                                 ("api35","BORE2-android-api35-page16384-evidence")):
                entry["artifacts"][suffix] = artifact(variant+"-"+suffix,records,args.artifacts,name,run_id)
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
            entry["api30"] = suites
            prefix = "" if variant == "normal" else "android / "
            job, lines, log_sha = job_log(records,run_id,prefix+"render-qa",HERE/"ci-logs")
            apk_zip_digest = entry["artifacts"]["apk"]["zip_sha256"]
            one(lines,"SHA256 digest of downloaded artifact is "+apk_zip_digest)
            care_line = one(lines,"Installed household Wait, lunch reload and home-arrival controls PASS")
            entry["installed_gate"] = {"job_id":job["id"],"log_sha256":log_sha,"care_pass_line":care_line}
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
            entry["bootstrap"] = {"job_id":bootstrap["id"],"log_sha256":log_sha,
                "toolchain_lines":[line for line in lines if "Path:" in line and "17.0.21" in line and "Temurin" in line],
                "care_test_lines":[line for line in lines if any(marker in line for marker in
                    ("HomeCareArrival:","HomeCareSchedule:","Weekly fixture:","HomeCareActivity:"))],
                "compiler_warning_lines":[line for line in lines if "system modules path not set" in line or "Thread.getId" in line]}
        same(all_care_saves["normal"],all_care_saves["full"],"cross-bank complete care saves")
        report.update(verified_distinct_source_files=len(blob_hashes),cross_bank_care_saves_equal=True,passed=True)
    write(args.output,report)
    print("PASS:",report["ci_jobs_passed"],"CI jobs; both APKs; 42 care captures; four compatibility runs.")


if __name__ == "__main__":
    main()
