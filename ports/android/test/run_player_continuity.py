#!/usr/bin/env python3
"""Exercise player and resident suspension against the generated production home."""
import os
import shutil
import subprocess
import tempfile
from pathlib import Path

from emulator_ai_planning import JAVA, TEST, fixture


def main():
    with tempfile.TemporaryDirectory(prefix="bore-player-continuity-") as folder:
        work = Path(folder)
        room = fixture(work)
        assert (room["seed"], room["generation"], room["home"], room["member"]) == (
            1234, 9, 27263466, 27329001)
        compiler = (["javac", "--release", "17"] if shutil.which("javac") else
                    ["java", "-m", "jdk.compiler/com.sun.tools.javac.Main", "-source", "17", "-target", "17"])
        sources = os.pathsep.join(map(str, (JAVA, TEST / "continuity_stubs")))
        tests = ("PlayerContinuityViewTest", "IndoorContinuityViewTest")
        subprocess.run(compiler + ["-Xlint:all", "-sourcepath", sources, "-d", folder,
                                   *(str(TEST / (test + ".java")) for test in tests)], check=True, timeout=60)
        print("Generated player-continuity source:", room["source_commit"], flush=True)
        print("InteriorView SHA-256:", room["source_sha256"][
            "ports/android/app/src/main/java/com/bore2/game/InteriorView.java"], flush=True)
        for test in tests:
            subprocess.run(["java", "-cp", folder, "com.bore2.game." + test,
                            *map(str, room["raw_interior"])], check=True, timeout=60)


if __name__ == "__main__":
    main()
