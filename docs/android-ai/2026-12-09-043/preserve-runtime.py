#!/usr/bin/env python3
"""Preserve selected installed evidence only after the complete release audit passes."""
import argparse
import hashlib
import json
from pathlib import Path
import zipfile


HERE = Path(__file__).resolve().parent
COMMON = ("care-fixture.json", "player-continuity-fixture.json")
PER_VARIANT = (
    "care-results.json", "care-split-care.png", "care-split-care.txt",
    "care-split-household.png", "care-split-household.txt",
    "player-continuity-results.json", "player-continuity-logcat.txt",
    "player-continuity-before.png", "player-continuity-before-ui.xml",
    "player-continuity-paused.png", "player-continuity-paused-ui.xml",
    "player-continuity-arrived.png", "player-continuity-arrived-ui.xml",
)


def require(ok, message):
    if not ok:
        raise ValueError(message)


def sha(raw):
    return hashlib.sha256(raw).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("artifacts", type=Path)
    parser.add_argument("--audit", type=Path, required=True)
    parser.add_argument("--destination", type=Path, default=HERE / "runtime")
    args = parser.parse_args()
    audit_bytes = args.audit.read_bytes()
    report = json.loads(audit_bytes)
    pins_bytes = (HERE / "release-pins.json").read_bytes()
    pins = json.loads(pins_bytes)
    require(report.get("passed") is True, "Complete release audit has not passed")
    require(report["source_commit"] == pins["source_commit"] and report["source_tree"] == pins["source_tree"],
            "Passed audit differs from the release source pins")
    require(report.get("release_pins_sha256") == sha(pins_bytes), "Release pins changed after the passed audit")
    require(report.get("ci_jobs_passed") == 15 and report.get("cross_bank_player_saves_equal") is True,
            "Missing complete native release evidence")
    evidence, provenance = {}, {}
    for variant in ("normal", "full"):
        artifact = report["packages"][variant]["artifacts"]["render"]
        archive = args.artifacts / (variant + "-render.zip")
        archive_bytes = archive.read_bytes()
        require(sha(archive_bytes) == artifact["zip_sha256"], variant + " render archive changed after audit")
        with zipfile.ZipFile(archive) as zipped:
            for member in (*COMMON, *PER_VARIANT):
                raw = zipped.read(member)
                require(raw == (args.artifacts / (variant + "-render") / member).read_bytes(),
                        variant + " extracted evidence differs from ZIP: " + member)
                relative = member if member in COMMON else variant + "/" + member
                if relative in evidence:
                    require(evidence[relative] == raw, "Common installed fixture differs between packages: " + member)
                evidence[relative] = raw
                provenance.setdefault(relative, []).append({
                    "variant": variant, "artifact_id": artifact["id"], "run_id": artifact["run_id"],
                    "archive_sha256": artifact["zip_sha256"], "member": member,
                })
    index = {"source_commit": report["source_commit"], "source_tree": report["source_tree"],
             "release_audit_sha256": sha(audit_bytes),
             "scope": "Selected verified installed results, all player proof captures/traces, and representative care panels. Original artifacts remain necessary for the complete package audit.",
             "files": {}}
    for relative, raw in sorted(evidence.items()):
        destination = args.destination / relative
        destination.parent.mkdir(parents=True, exist_ok=True)
        destination.write_bytes(raw)
        index["files"][relative] = {"bytes": len(raw), "sha256": sha(raw), "sources": provenance[relative]}
    (args.destination / "index.json").write_text(json.dumps(index, indent=2) + "\n")
    print("Preserved", len(evidence), "audited runtime files and their original-artifact provenance:", args.destination)


if __name__ == "__main__":
    main()
