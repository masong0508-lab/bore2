#!/usr/bin/env python3
"""Run the Activity's action clock against a generated household without Android widgets."""
import hashlib
import os
import re
import shutil
import subprocess
import tempfile
from pathlib import Path

from emulator_ai import CPP, JAVA, ROOT, TEST


def activity_methods(source):
    names = {"advanceTime", "commitWait", "waitPreview", "meetupWarning", "resident", "clock", "hasHome", "rentedKey"}
    if "private int rentAccount(" in source:
        names.add("rentAccount")
    methods = {}
    lines = source.splitlines(keepends=True)
    for start, line in enumerate(lines):
        match = re.match(r"    private [\w. ]+ (\w+)\(", line)
        if match is None or match[1] not in names:
            continue
        end = start
        if not line.rstrip().endswith("}"):
            end = next(i for i in range(start + 1, len(lines)) if lines[i].rstrip() == "    }")
        if match[1] in methods:
            raise ValueError(f"Multiple Activity methods matched {match[1]}")
        methods[match[1]] = "".join(lines[start:end + 1])
    if methods.keys() != names:
        raise ValueError(f"Missing Activity methods: {sorted(names - methods.keys())}")
    return "\n".join(methods.values())


def main():
    path = JAVA / "com/bore2/game/MainActivity.java"
    revision = os.environ.get("BORE_ACTIVITY_REVISION")
    activity = (subprocess.check_output(["git", "show", f"{revision}:{path.relative_to(ROOT)}"],
                                        cwd=ROOT, text=True) if revision else path.read_text())
    template = (TEST / "HomeCareActivityTest.java.in").read_text()
    with tempfile.TemporaryDirectory(prefix="bore-homecare-activity-") as folder:
        work = Path(folder)
        generator = work / "ai-fixture"
        subprocess.run(["cc", "-std=gnu11", "-O2", "-I" + str(ROOT / "ports/host/shim"),
                        "-I" + str(ROOT / "src"), "-I" + str(CPP), str(TEST / "ai_fixture.c"),
                        str(CPP / "world_bridge.c"), str(ROOT / "src/bigmap.c"), "-o", str(generator)], check=True)
        native = subprocess.check_output([str(generator)])
        candidates = work / "candidates.txt"
        candidates.write_bytes(native)
        print(f"Native household candidates SHA-256: {hashlib.sha256(native).hexdigest()}", flush=True)
        source = work / "HomeCareActivityTest.java"
        source.write_text(template.replace("    // ACTIVITY_METHODS", activity_methods(activity)))
        compiler = (["javac", "--release", "17"] if shutil.which("javac") else
                    ["java", "-m", "jdk.compiler/com.sun.tools.javac.Main", "-source", "17", "-target", "17"])
        subprocess.run(compiler + ["-Xlint:all", "-sourcepath", str(JAVA), "-d", folder, str(source)], check=True)
        return subprocess.run(["java", "-cp", folder, "com.bore2.game.HomeCareActivityTest", str(candidates)]).returncode


if __name__ == "__main__":
    raise SystemExit(main())
