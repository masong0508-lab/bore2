#!/usr/bin/env python3
"""Count actual resident-schedule evaluations without production test hooks."""
import hashlib
import os
import shutil
import subprocess
import tempfile
from pathlib import Path

TEST = Path(__file__).resolve().parent
ROOT = Path(os.environ.get("BORE_TEST_ROOT", TEST.parents[2]))
JAVA = ROOT / "ports/android/app/src/main/java"


def instrument(source):
    marker = "        Entry locatedAt(int seed,int home,int residence,int day,int minute){\n"
    if source.count(marker) != 1:
        raise ValueError("Expected exactly one ResidentSchedule.Grid.locatedAt method")
    return source.replace(marker, marker + "            ResidentSnapshotTest.scheduleEvaluations++;\n")


def main():
    path = JAVA / "com/bore2/game/ResidentSchedule.java"
    relative = path.relative_to(ROOT)
    revision = os.environ.get("BORE_SNAPSHOT_REVISION")
    if revision:
        commit = subprocess.check_output(["git", "rev-parse", "--verify", revision + "^{commit}"],
                                         cwd=ROOT, text=True).strip()
        source = subprocess.check_output(["git", "show", f"{commit}:{relative}"], cwd=ROOT, text=True)
        identity = f"{commit}:{relative}"
    else:
        source = path.read_text()
        identity = f"worktree:{relative}"
    print("Resident snapshot source:", identity, flush=True)
    print("Resident snapshot source SHA-256:", hashlib.sha256(source.encode()).hexdigest(), flush=True)
    with tempfile.TemporaryDirectory(prefix="bore-resident-snapshot-") as folder:
        generated = Path(folder) / "ResidentSchedule.java"
        generated.write_text(instrument(source))
        compiler = (["javac", "--release", "17"] if shutil.which("javac") else
                    ["java", "-m", "jdk.compiler/com.sun.tools.javac.Main", "-source", "17", "-target", "17"])
        subprocess.run(compiler + ["-Xlint:all", "-sourcepath", str(JAVA), "-d", folder,
                                   str(generated), str(TEST / "ResidentSnapshotTest.java")], check=True)
        return subprocess.run(["java", "-cp", folder, "com.bore2.game.ResidentSnapshotTest"]).returncode


if __name__ == "__main__":
    raise SystemExit(main())
