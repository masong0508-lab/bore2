#!/usr/bin/env python3
"""Exercise the exact Activity's bounded resident grids with generated native windows."""
import hashlib
import os
import re
import shutil
import subprocess
import tempfile
from pathlib import Path

TEST=Path(__file__).resolve().parent
ROOT=Path(os.environ.get("BORE_TEST_ROOT",TEST.parents[2]))
JAVA=ROOT/"ports/android/app/src/main/java"
CPP=ROOT/"ports/android/app/src/main/cpp"


def activity_methods(source):
    names={"residentGridAt","streetResidents","resetNative","advanceTime","hasHome","rentedKey"}
    if "private int rentAccount(" in source:
        names.add("rentAccount")
    methods={}
    lines=source.splitlines(keepends=True)
    for start,line in enumerate(lines):
        match=re.match(r"    private [\w.\[\] ]+ (\w+)\(",line)
        if match is None or match[1] not in names:continue
        end=start
        if not line.rstrip().endswith("}"):
            end=next(i for i in range(start+1,len(lines)) if lines[i].rstrip()=="    }")
        if match[1] in methods:raise ValueError("Duplicate Activity method "+match[1])
        methods[match[1]]="".join(lines[start:end+1])
    if methods.keys()!=names:raise ValueError("Missing Activity methods: "+str(sorted(names-methods.keys())))
    return "\n".join(methods.values())


def main():
    path=JAVA/"com/bore2/game/MainActivity.java"
    revision=os.environ.get("BORE_ACTIVITY_REVISION")
    activity=(subprocess.check_output(["git","show",f"{revision}:{path.relative_to(ROOT)}"],cwd=ROOT,text=True)
              if revision else path.read_text())
    with tempfile.TemporaryDirectory(prefix="bore-resident-grid-") as folder:
        work=Path(folder)
        generator=work/"resident-grid-fixture"
        subprocess.run(["cc","-std=gnu11","-O2","-I"+str(ROOT/"ports/host/shim"),"-I"+str(ROOT/"src"),
                        "-I"+str(CPP),str(TEST/"resident_grid_fixture.c"),str(CPP/"world_bridge.c"),
                        str(ROOT/"src/bigmap.c"),"-o",str(generator)],check=True)
        data=subprocess.check_output([str(generator)])
        fixture=work/"resident-grid.txt";fixture.write_bytes(data)
        print("Native resident windows SHA-256:",hashlib.sha256(data).hexdigest(),flush=True)
        source=work/"ResidentGridActivityTest.java"
        radius="2" if revision and ".streetActors(seed,x,y,2," in activity else "3"
        template=(TEST/"ResidentGridActivityTest.java.in").read_text().replace("STREET_RADIUS",radius)
        source.write_text(template.replace("    // ACTIVITY_METHODS",activity_methods(activity)))
        compiler=(["javac","--release","17"] if shutil.which("javac") else
                  ["java","-m","jdk.compiler/com.sun.tools.javac.Main","-source","17","-target","17"])
        subprocess.run(compiler+["-Xlint:all","-sourcepath",str(JAVA),"-d",folder,str(source)],check=True)
        return subprocess.run(["java","-cp",folder,"com.bore2.game.ResidentGridActivityTest",str(fixture)]).returncode


if __name__=="__main__":
    raise SystemExit(main())
