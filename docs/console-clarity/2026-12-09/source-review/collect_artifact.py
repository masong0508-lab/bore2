#!/usr/bin/env python3
"""Verify one downloaded GitHub artifact and extract it into a new directory.

No network access. Metadata is one exact artifact object from GitHub's API.
Usage: collect_artifact.py ZIP METADATA DEST RECEIPT --source COMMIT --run RUN_ID
"""
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import shutil
import stat
import zipfile


def require(ok, message):
    if not ok:
        raise ValueError(message)


def digest(path):
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def main():
    p = argparse.ArgumentParser(description=__doc__)
    for name in ("archive", "metadata", "destination", "receipt"):
        p.add_argument(name, type=Path)
    p.add_argument("--source", required=True)
    p.add_argument("--run", required=True, type=int)
    a = p.parse_args()
    metadata = json.loads(a.metadata.read_text())
    require(len(a.source) == 40 and all(c in "0123456789abcdef" for c in a.source), "Expected full lowercase source SHA")
    require(metadata["workflow_run"]["head_sha"] == a.source, "Artifact source does not match selected commit")
    require(metadata["workflow_run"]["id"] == a.run, "Artifact does not belong to selected run")
    require(metadata.get("expired") is False, "Artifact is expired or its expiry state is absent")
    require(a.archive.stat().st_size == metadata["size_in_bytes"], "Archive byte count differs from API metadata")
    archive_hash = digest(a.archive)
    require(metadata["digest"] == "sha256:" + archive_hash, "Archive SHA256 differs from API metadata")
    require(not a.destination.exists(), "Destination already exists; refusing to overwrite evidence")
    require(not a.receipt.exists(), "Receipt already exists; refusing to overwrite evidence")
    records = []
    with zipfile.ZipFile(a.archive) as z:
        infos = z.infolist()
        require(infos, "Archive is empty")
        require(sum(i.file_size for i in infos) <= 2 * 1024 ** 3, "Archive exceeds the 2 GiB extraction limit")
        seen, files = set(), set()
        entries = []
        for info in infos:
            raw = info.filename.rstrip("/")
            path = PurePosixPath(raw)
            require(raw and not path.is_absolute() and "\\" not in raw, "Unsafe archive member path")
            require(raw == str(path) and all(p not in ("", ".", "..") for p in path.parts), "Non-canonical archive member path")
            require(path.parts[0].find(":") < 0 and "\0" not in raw, "Unsafe archive member name")
            require(raw.casefold() not in seen, "Duplicate or case-colliding archive member")
            seen.add(raw.casefold())
            mode = info.external_attr >> 16
            require(stat.S_IFMT(mode) in (0, stat.S_IFREG, stat.S_IFDIR), "Link or special file in artifact")
            require(not info.flag_bits & 1, "Encrypted artifact member")
            if not info.is_dir():
                files.add(raw.casefold())
            entries.append((info, path))
        for _, path in entries:
            require(not any(str(p).casefold() in files for p in path.parents if str(p) != "."), "File used as parent directory in artifact")
        a.destination.mkdir(parents=True)
        for info, relative in entries:
            out = a.destination.joinpath(*relative.parts)
            if info.is_dir():
                out.mkdir(parents=True, exist_ok=True)
                continue
            out.parent.mkdir(parents=True, exist_ok=True)
            with z.open(info) as src, out.open("xb") as dst:
                shutil.copyfileobj(src, dst, 1024 * 1024)
            require(out.stat().st_size == info.file_size, "Extracted member size mismatch")
            records.append({"path": str(relative), "bytes": info.file_size, "sha256": digest(out), "zip_crc32": f"{info.CRC:08x}"})
    receipt = {"source_commit": a.source, "workflow_run_id": a.run,
               "artifact_id": metadata["id"], "artifact_name": metadata["name"],
               "archive": str(a.archive.resolve()), "archive_bytes": metadata["size_in_bytes"],
               "archive_sha256": archive_hash, "destination": str(a.destination.resolve()), "members": records}
    a.receipt.parent.mkdir(parents=True, exist_ok=True)
    with a.receipt.open("x") as stream:
        json.dump(receipt, stream, indent=2)
        stream.write("\n")
    print(f"VERIFIED artifact {metadata['id']} ({metadata['name']}): {len(records)} files, SHA256 {archive_hash}")


if __name__ == "__main__":
    main()
