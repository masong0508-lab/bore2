#!/usr/bin/env python3
"""Replay three independent worlds on the release ROM with a 64 KiB EEPROM."""
from pathlib import Path
import json
import os
import re
import struct
import subprocess
import sys
import zlib

from ds_play_flow_check import MAGIC, key, tap, unrle


def run(build, runner):
    evidence = build / "play-flow"
    card = evidence / "worlds-64k.sav"
    card.unlink(missing_ok=True)
    fields = ("mode", "seed", "sav_active", "home_bx", "info_pg", "title_setup", "funds", "popup", "jobui")
    symbols = {}
    citizens = None
    for line in (evidence / "symbols.txt").read_text().splitlines():
        parts = line.split()
        if len(parts) == 4 and parts[-1] in fields:
            symbols[parts[-1]] = parts[0]
        if len(parts) == 4 and parts[-1] == "cits":
            citizens = (int(parts[0], 16) - 0x02000000, int(parts[1], 16))
    env = {name: value for name, value in os.environ.items() if name not in ("POKE", "DBGPC", "RTCNOW")}
    env.update(BORE_SAV=str(card), BORE_EEPROM_64K="1", DBGMEMSHOTS="1",
               DBGMEM=",".join(symbols[name] for name in fields))

    def replay(name, route, frames, shots):
        prefix = evidence / name
        replay_env = dict(env)
        if name == "worlds-create":
            replay_env.update(RAMDUMP="500", RAMPFX=str(prefix) + "-ram")
        with prefix.with_suffix(".log").open("w") as log:
            subprocess.run([runner, build / "bore.nds", str(frames), prefix.with_suffix(".ppm"),
                            ";".join(route), ",".join(map(str, shots))],
                           env=replay_env, stdout=log, stderr=subprocess.STDOUT, check=True, timeout=120)
        return {int(match[1]): dict(zip(fields, map(int, match[2].split())))
                for match in re.finditer(r"^f(\d+):((?: -?\d+)+)$",
                                         prefix.with_suffix(".log").read_text(), re.MULTILINE)}

    def save_at(frame):
        return [key(frame, 8), tap(frame + 45, 218, 26), tap(frame + 90, 128, 122)]

    def world_at(frame, row):
        return [tap(frame, 196, 173), tap(frame + 65, 220, 40 + 25 * row)]

    def finish_creator(frame):
        return [key(frame, 1), key(frame + 20, 8), key(frame + 40, 1)]

    created = replay("worlds-create", [key(160, 1), *finish_creator(180), key(260, 1), key(400, 8), tap(440, 98, 26),
                     tap(480, 128, 98), tap(515, 115, 76), key(550, 2), *save_at(580), *world_at(800, 1),
                     tap(930, 124, 65), tap(990, 124, 90), *finish_creator(1010), key(1110, 1), *save_at(1250),
                     *world_at(1490, 2), tap(1630, 124, 65), tap(1690, 124, 90), *finish_creator(1710),
                     key(1810, 1), *save_at(1960)], 2190, [170, 245, 500, 535, 915, 1600, 2160])
    assert created[170]["mode"] == 4 and created[170]["home_bx"] < 0, "Starter bypassed the creator"
    assert created[245]["mode"] == 0 and created[245]["funds"] > created[500]["funds"] > 0, "Move-in must charge for a home"
    assert created[500]["info_pg"] == 4 and created[500]["popup"] == 10 and created[500]["home_bx"] >= 0, "Life Goals did not open after move-in"
    assert created[535]["jobui"] == 1 and created[535]["popup"] == 0, "Paycheck goal did not open Career"
    assert citizens, "Missing city resident array"
    offset, size = citizens
    memory = (evidence / "worlds-create-ram_500.bin").read_bytes()
    assert size % 28 == 0 and 0 <= offset <= len(memory) - size, "Unexpected city resident layout"
    resident_count = sum(memory[index] == 1 for index in range(offset + 16, offset + size, 28))
    assert resident_count > 0, "Purchased home has no active neighbors"
    assert [created[f]["title_setup"] for f in (915, 1600)] == [1, 2], "Empty worlds did not enter setup"
    assert created[2160]["mode"] == 5, "Save and title did not return to the title"
    data = card.read_bytes()
    assert len(data) == 65536, "Expected 64 KiB EEPROM"
    entries = []
    for slot, offset in enumerate((0, 10880, 21760)):
        magic, order, crc, length, raw_length = struct.unpack_from("<5I", data, offset)
        assert magic == MAGIC and order == slot + 1 and 0 < length <= 10860, f"Missing World {slot + 1} journal"
        compressed = data[offset + 20:offset + 20 + length]
        assert zlib.crc32(compressed) == crc, f"World {slot + 1} journal CRC"
        entries.append({"slot": slot, "order": order, "seed": struct.unpack_from("<i", unrle(compressed, raw_length))[0]})
    assert entries[0]["seed"] == 1234 and len({entry["seed"] for entry in entries}) == 3, "World seeds must remain distinct"
    newest = replay("worlds-continue", [key(160, 1)], 390, [300])[300]
    oldest = replay("worlds-select", world_at(160, 0), 390, [360])[360]
    for loaded, expected in ((newest, entries[2]), (oldest, entries[0])):
        assert loaded["mode"] == 1 and loaded["home_bx"] >= 0, "Expected to continue at the saved home"
        assert (loaded["sav_active"], loaded["seed"]) == (expected["slot"], expected["seed"]), "Loaded the wrong world"
    assert card.read_bytes() == data, "Loading a world changed another saved life"
    (evidence / "worlds-results.json").write_text(json.dumps({"worlds": entries, "active_neighbors": resident_count,
                                                            "continue": newest, "world_selection": oldest}, indent=2) + "\n")
    print("DS WORLDS PASS: three independent journals, Life Goals, latest Continue and older world selection")


if __name__ == "__main__":
    run(Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve())
