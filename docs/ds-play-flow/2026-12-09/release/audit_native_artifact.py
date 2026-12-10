#!/usr/bin/env python3
"""Read-only identity/receipt audit of a relocated DS play-flow CI artifact.

Use --bank for the independently verified local bank. The original manifest's
bank_path is retained as provenance and is never dereferenced or rewritten.
This audits archived evidence; it does not rerun native gameplay acceptance.
"""
import argparse
import gzip
import hashlib
import json
from pathlib import Path
import re
import struct
import subprocess
import sys
import zlib


def sha(data):
    return hashlib.sha256(data).hexdigest()


def file_sha(path):
    return sha(path.read_bytes())


def load(path):
    return json.loads(path.read_text())


def git(repo, *args):
    return subprocess.check_output(["git", "-C", str(repo), *args])


def local_file(root, name):
    # Receipts describe files at the evidence root, never external paths.
    if not isinstance(name, str) or Path(name).name != name or name in ("", ".", ".."):
        raise ValueError(f"Unexpected evidence filename: {name!r}")
    return root / name


def audit(args):
    evidence = args.evidence.resolve()
    manifest = load(evidence / "manifest.json")
    results = load(evidence / "results.json")
    failures = []

    def check(ok, label):
        if not ok:
            failures.append(label)

    commit = git(args.repo, "rev-parse", "--verify", args.expect_commit + "^{commit}").decode().strip()
    check(manifest["commit"] == commit, "manifest commit differs from expected CI commit")
    check(results.get("passed") is True, "native results do not report PASS")
    checks = results.get("checks", [])
    check(len(checks) >= 65 and all(c.get("passed") is True for c in checks), "native checks missing or failed")
    for key in ("commit", "rom_sha256", "elf_sha256", "bank_tracks", "bank_sha256", "save_scope"):
        check(results.get(key) == manifest[key], f"result/manifest identity mismatch: {key}")
    check(manifest["bank_tracks"] == args.tracks, "selected track count differs from expected edition")

    rom = args.rom.read_bytes()
    music = args.bank.read_bytes()
    elf = args.elf or evidence / "bore.elf"
    check(sha(rom) == manifest["rom_sha256"], "ROM hash mismatch")
    check(file_sha(elf) == manifest["elf_sha256"], "ELF hash mismatch")
    check(file_sha(evidence / "bore.elf") == manifest["elf_sha256"], "retained ELF hash mismatch")
    check(sha(music) == manifest["bank_sha256"], "explicit local bank hash mismatch")
    check(struct.unpack_from("<4sIII", music) == (b"BDM2", args.tracks, 96, 16), "bank header mismatch")
    matches = []
    for marker in re.finditer(rb"BMDA(.{8})BDM\.", rom, re.S):
        offset, size = struct.unpack("<II", marker[1])
        if offset and offset + size <= len(rom) and rom[offset:offset + size] == music:
            matches.append({"offset": offset, "bytes": size})
    check(len(matches) == 1 and matches[0] == manifest["embedded_music"], "complete embedded bank differs from receipt")

    # Compare Git blobs from the expected commit, without checkout or worktree edits.
    roots = ("ports/dsi/source", "src", "tools/dsbuild", "tools/dsemu/run.cpp",
             "tools/neighborhood_music.py", "tools/preserve_soundtrack.py")
    paths = set(git(args.repo, "ls-tree", "-r", "--name-only", commit, "--", *roots).decode().splitlines())
    paths.update(("ports/dsi/test/ds_play_flow_smoke.sh", "ports/dsi/test/ds_play_flow_check.py",
                  "ports/dsi/test/ds_modal_input_check.py"))
    recorded = manifest["source_sha256"]
    check(paths == set(recorded), "source manifest does not contain the complete expected input set")
    for name in sorted(paths & set(recorded)):
        check(sha(git(args.repo, "show", f"{commit}:{name}")) == recorded[name], f"source hash mismatch: {name}")

    runs = manifest["runs"]
    check(set(runs) == {"play", "resume", "family", "travel"}, "expected native runs are missing")
    expected_shots = {f"{run}_{frame}.ppm" for run, spec in runs.items() for frame in spec["shots"]}
    captures = results["screenshots"]
    check(len(captures) == len(expected_shots) and {c["ppm"] for c in captures} == expected_shots,
          "screenshot inventory differs from declared replay")
    for capture in captures:
        raw = local_file(evidence, capture["ppm"]).read_bytes()
        check(sha(raw) == capture["sha256"], f"screenshot hash mismatch: {capture['ppm']}")
        check(raw.startswith(b"P6\n256 384\n255\n") and len(raw) == 15 + 256 * 384 * 3,
              f"native screenshot dimensions/header mismatch: {capture['ppm']}")
        check(local_file(evidence, capture["png"]).read_bytes().startswith(b"\x89PNG\r\n\x1a\n"),
              f"PNG missing or invalid signature: {capture['png']}")

    expected_ram = {f"{run}-ram_{frame}.bin.gz" for run, spec in runs.items() for frame in spec["ram"]}
    archives = load(evidence / "ram-archive.json")
    check(len(archives) == len(expected_ram) and {a["file"] for a in archives} == expected_ram,
          "RAM archive inventory differs from declared replay")
    for archive in archives:
        compressed = local_file(evidence, archive["file"]).read_bytes()
        raw = gzip.decompress(compressed)
        check(sha(compressed) == archive["compressed_sha256"], f"compressed RAM hash mismatch: {archive['file']}")
        check(len(raw) == 4 * 1024 * 1024 and sha(raw) == archive["raw_sha256"],
              f"full raw RAM hash/length mismatch: {archive['file']}")

    check(set(results["save_sha256"]) == set(runs), "save receipt inventory differs from replay")
    for run in runs:
        check(file_sha(evidence / f"{run}.sav") == results["save_sha256"].get(run), f"save hash mismatch: {run}")
        spec = runs[run]
        for suffix, expected in (("route", ";".join(spec["route"])), ("frames", str(spec["frames"])),
                                 ("shots", ",".join(map(str, spec["shots"]))),
                                 ("ram", ",".join(map(str, spec["ram"])))):
            check((evidence / f"{run}-{suffix}.txt").read_text().strip() == expected,
                  f"replay input receipt mismatch: {run}-{suffix}")
        check((evidence / f"{run}.log").stat().st_size > 0, f"emulator log missing: {run}")
    fixture = load(evidence / "fixture.json")
    check(file_sha(evidence / "play.sav") == fixture["origin_save_sha256"], "fixture origin save mismatch")
    check(file_sha(evidence / "fixture-input.sav") == fixture["fixture_save_sha256"], "fixture input save mismatch")
    check(fixture["rom_sha256"] == manifest["rom_sha256"] and fixture["source_sha256"] == recorded,
          "fixture source/build identity mismatch")

    return {"passed": not failures, "scope": "read-only archived identity/receipt audit; no native rerun",
            "commit": commit, "evidence": str(evidence), "rom": str(args.rom.resolve()),
            "rom_sha256": sha(rom), "rom_bytes": len(rom), "bank_tracks": args.tracks,
            "bank_sha256": sha(music), "verified_local_bank": str(args.bank.resolve()),
            "recorded_bank_path_preserved": manifest["bank_path"],
            "source_files": len(recorded), "native_checks": len(checks),
            "screenshots": len(captures), "ram_archives": len(archives), "failures": failures}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("evidence", type=Path, help="extracted play-flow evidence directory")
    parser.add_argument("--rom", type=Path, required=True, help="actual downloaded or packaged ROM")
    parser.add_argument("--bank", type=Path, required=True, help="independently verified local dsmusic.bin")
    parser.add_argument("--tracks", type=int, choices=(126, 127), required=True)
    parser.add_argument("--expect-commit", required=True, help="exact CI head SHA")
    parser.add_argument("--repo", type=Path, default=Path(__file__).resolve().parents[2])
    parser.add_argument("--elf", type=Path, help="optional separate build ELF; retained ELF is always checked")
    args = parser.parse_args()
    try:
        report = audit(args)
    except (OSError, EOFError, ValueError, KeyError, TypeError, struct.error, zlib.error,
            subprocess.CalledProcessError) as error:
        report = {"passed": False, "failures": [str(error)]}
    print(json.dumps(report, indent=2))
    return 0 if report["passed"] else 1


if __name__ == "__main__":
    sys.exit(main())
