"""Create a family, buy a house, save and cold-boot Continue on a 2 MiB PS1."""
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile

from PIL import Image

# Use the retail controller path. Start in the creator jumps to Summary.
MOVE_IN = """1810 start
1950 b
2320 b
2460 start
2600 start
2740 b
3620 b
4480 r3
4570 right
4620 shot
4650 y
4730 shot
4790 a
5000 shot
5080 start
5160 up
5210 up
5260 up
5310 up
5420 b
5700 shot
5800 b
6100 shot
6600 shot
"""
CONTINUE = """1810 start
2000 down
2120 b
2800 shot
3050 r3
3110 right
3160 shot
3210 y
3270 shot
3320 a
3500 shot
"""
CAMERA = ("cam_yaw", "cam_pitch", "cam_dist", "cam_fx", "cam_fz")
HOME = ("state", "home_city", "home_bx", "home_by", "home_paid", "cash", "nsims", "player",
        "life_slot", "life_save_order", "world_zone")


def check(build, out):
    runner = os.environ.get("PS1_REGTEST", "/home/claude/tools/ds/b/bin/duckstation-regtest")
    text = subprocess.check_output(["mipsel-none-elf-nm", "--defined-only", "--print-size",
                                    build / "bore2.elf"], text=True)
    addresses = {}
    for row in text.splitlines():
        p = row.split()
        if len(p) == 4 and p[3] in HOME + CAMERA and p[2] in "bBdD":
            if int(p[1], 16) != 4 or p[3] in addresses:
                raise ValueError("Unexpected RAM symbol " + row)
            addresses[p[3]] = int(p[0], 16) & 0x1fffffff
    out.mkdir(parents=True, exist_ok=True)
    # Never use a player's card. A new directory also excludes stale RAM dumps.
    with tempfile.TemporaryDirectory(dir=out) as temp:
        base = Path(temp)
        env = dict(os.environ, DSCARD=str(base / "life.mcd"), DSRAW="1", DSCROP="None")
        env.pop("DS8MB", None)

        def boot(name, commands, frames):
            script = out / (name + ".route")
            script.write_text(commands)
            shots = base / name
            shots.mkdir()
            ram = base / (name + ".bin")
            with (out / (name + ".log")).open("w") as log:
                subprocess.run([runner, "-log", "info", "-frames", str(frames), "-dumpdir", shots,
                                "-dumpinterval", "100000", build / "bore2_lite.cue"], cwd=build,
                               env=dict(env, DSSCRIPT=str(script), DSRAM=str(ram)), stdout=log,
                               stderr=subprocess.STDOUT, check=True, timeout=240)
            shutil.copytree(shots, out / name, dirs_exist_ok=True)
            captures = sorted(shots.rglob("frame_*.png"))
            sequence = [int(line.split()[0]) for line in commands.splitlines() if line.endswith(" shot")]
            if len(captures) != len(sequence):
                raise ValueError(("Missing controller replay screenshots", name, captures))
            images = dict(zip(sequence, captures))
            data = ram.read_bytes()
            if len(data) != 2 * 1024 * 1024:
                raise ValueError("Expected stock 2 MiB memory")
            return {key: struct.unpack_from("<i", data, addresses[key])[0] for key in HOME + CAMERA}, images

        def waiting(image):
            # Switch Sim marks the second household member's Wait order in amber.
            with Image.open(image) as shot:
                badge = shot.convert("RGB").crop((242, 59, 293, 72))
            return sum(n for n, (r, g, b) in badge.getcolors(1024) if r > 200 and 120 < g < 210 and b < 100) > 140

        saved, initial = boot("move-in", MOVE_IN, 6700)
        if (saved["state"], saved["home_city"], saved["life_save_order"], saved["nsims"]) != (3, 1, 1, 3):
            raise ValueError(("Missing household or first save", saved))
        if saved["cam_yaw"] not in (300, 2348) or (saved["cam_pitch"], saved["cam_dist"]) != (550, 1700):
            raise ValueError(("Expected the street-facing move-in view", saved))
        loaded, resumed = boot("continue", CONTINUE, 3700)
        changes = {k: (saved[k], loaded[k]) for k in saved if saved[k] != loaded[k]}
        if changes:
            raise ValueError(("Continue changed the household or camera", changes))
        orders = [waiting(initial[4620]), waiting(initial[4730]), waiting(resumed[3160]), waiting(resumed[3270])]
        if orders != [False, True, True, False]:
            raise ValueError(("Expected Free Will -> Wait -> Continue waiting -> Free Will", orders))
        print("PS1 HOME CONTINUE PASS", loaded, "Wait restored and released")


if __name__ == "__main__":
    check(Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve())
