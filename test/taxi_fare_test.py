#!/usr/bin/env python3
"""Run the real console map's purchase action against shipped fare traits."""
import os
from pathlib import Path
import re
import shlex
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
source = (root / "src/main.c").read_text()


def function(name):
    match = re.search(rf"^(?:static )?(?:int|void) {name}\([^\n]*\{{.*?^\}}", source, re.M | re.S)
    return match[0] if match else ""


code = """
#include "traits.h"
#include <stdio.h>
#include <string.h>

enum { ZONE_ISLAND = 1, ST_MAP = 2, ST_LIFE = 3, VOICE_NAH = 4 };
enum { PAD_CROSS = 1, PAD_CIRCLE = 2, PAD_START = 4, PAD_TRIANGLE = 8, PAD_UP = 16, PAD_DOWN = 32 };
typedef struct { int x,y; char name[18]; } Settle;
static const Settle town = {12, 15, "TEST"};
static int i_held = PAD_CROSS, i_press = PAD_CROSS;
#define NAVP(button) (i_held & (button))
#define PRESSED(button) (i_press & (button))
#define BACK_TO() ST_LIFE

static int map_bus, map_t, map_sel, state, world_zone, clock_min, player, trips, sub_back;
static char map_nm[18], notice[48];
static long cash;
static struct { TrState *tr; } sims[1];
static int bm_nset(void) { return 1; }
static const Settle *bm_set(int i) { (void)i; return &town; }
static void map_open(void) {}
static void map_renamed(void) {}
static void name_open(char *n, int count, const char *title, void (*done)(void)) {
    (void)n; (void)count; (void)title; (void)done;
}
static void bus_trip(const Settle *st, int *fare, int *minutes) {
    (void)st; *fare = 3; *minutes = 15;
}
static void sim_note(const char *message) { snprintf(notice, sizeof notice, "%s", message); }
static void audio_voice(int voice) { (void)voice; }
static void taxi_to_block(int bx, int by, int tx, int ty, const char *name) {
    (void)bx; (void)by; (void)tx; (void)ty; (void)name; trips++;
}
""" + "\n".join(function(name) for name in ("taxi_fare", "taxi_pay", "map_update")) + """
static int check(int trait, long wallet, int fare, int allowed){
    TrState t = {0};
    if (trait) {
        const u8 *effect = tr_eff[trait];
        s8 tiers[3] = {effect[3], effect[4], effect[5]};
        tr_apply_id(&t, trait, effect, tiers);
    }
    sims[player].tr = &t;
    state = ST_MAP;
    trips = 0;
    cash = wallet;
    notice[0] = 0;
    map_update();
    char price[16];
    snprintf(price, sizeof price, "$%d", fare);
    if (trips != allowed || state != (allowed ? ST_LIFE : ST_MAP) ||
        cash != wallet - (allowed ? fare : 0) || (!allowed && !strstr(notice, price))) {
        fprintf(stderr, "trait %d at $%ld: expected %s for $%d, trips=%d, balance=$%ld, message='%s'\\n",
                trait, wallet, allowed ? "ride" : "denial", fare, trips, cash, notice);
        return 0;
    }
    return 1;
}
int main(void) {
    tr_cheat_opt = 1;
    int ok = check(0, 20, 20, 1);
    ok &= check(0, 19, 20, 0);
    ok &= check(426, 18, 18, 1); // Quiet Bus Hero
    ok &= check(430, 20, 23, 0); // Warm Bus Hero
    ok &= check(430, 23, 23, 1);
    ok &= check(919, 0, 0, 1);   // God Ticket
    if (!ok) return 1;
    puts("Taxi: base, discounted, surcharged and free fares gate and debit the actual price");
    return 0;
}
"""

with tempfile.TemporaryDirectory(prefix="bore2-taxi-") as temporary:
    unit = Path(temporary) / "test.c"
    binary = unit.with_suffix("")
    unit.write_text(code)
    cc = shlex.split(os.environ.get("CC", "cc"))
    subprocess.run(cc + ["-std=c99", "-O2", "-Wall", "-Wextra", "-Werror", "-DTR_HOST", "-DTR_BIG",
                         "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections",
                         "-I", str(root / "src"), str(unit), str(root / "src/traits.c"), "-o", str(binary)],
                   check=True)
    raise SystemExit(subprocess.call([binary]))
