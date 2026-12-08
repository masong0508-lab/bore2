#!/usr/bin/env python3
"""Exercise the production view on the same generated home as the APK planning regression."""
import os
import shutil
import subprocess
import tempfile
from pathlib import Path

from emulator_ai_planning import JAVA, TEST, fixture


def main():
    with tempfile.TemporaryDirectory(prefix="bore-indoor-continuity-") as folder:
        work = Path(folder)
        room = fixture(work)
        assert (room["seed"], room["generation"], room["home"], room["member"]) == (
            1234, 9, 27263466, 27329001)
        compiler = (["javac", "--release", "17"] if shutil.which("javac") else
                    ["java", "-m", "jdk.compiler/com.sun.tools.javac.Main", "-source", "17", "-target", "17"])
        sources = os.pathsep.join(map(str, (JAVA, TEST / "continuity_stubs")))
        subprocess.run(compiler + ["-Xlint:all", "-sourcepath", sources, "-d", folder,
                                   str(TEST / "IndoorContinuityViewTest.java")], check=True)
        subprocess.run(["java", "-cp", folder, "com.bore2.game.IndoorContinuityViewTest",
                        *map(str, room["raw_interior"])], check=True)


if __name__ == "__main__":
    main()
