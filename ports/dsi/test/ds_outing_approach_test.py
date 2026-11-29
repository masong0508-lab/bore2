#!/usr/bin/env python3
"""Run the DS standing-cell and route planner on both venue entrance edges."""
import os
from pathlib import Path
import re
import shlex
import subprocess
import tempfile

root = Path(__file__).resolve().parents[3]
source = (root / "ports/dsi/source/main.c").read_text()


def function(name):
    return re.search(rf"^static int {name}\([^\n]*\{{.*?^\}}", source, re.M | re.S)[0]


stand = function("act_stand")
# Also run on the pre-fix source, where all approaches were unrestricted.
can_require_plot = "inside_plot" in stand.splitlines()[0]
call = "act_stand(sims, 0, &x, &y, inside_plot)" if can_require_plot else "act_stand(sims, 0, &x, &y)"
code = """
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ds_action_spots.h"
#include "outings.h"

enum { GN = 13, SLC = 18 };
typedef struct { int x, y; } Sim;
typedef struct { int x, y; } Obj;
typedef struct { int kind; } Item;
static Sim sims[1];
static Obj objs[1];
static Item flag;
static int LV, nobj=1, nsim=1, slv[1], zone, door_cx=6;
static int occ_ok=1, ui_ver, lot_bx, lot_by;
static u32 occ_sum, occ_epoch, lot_seed;
static u8 hwl[GN+1][GN], vwl[GN][GN+1];
int bm_gen=9, bm_edit_stamp;
#define HWv(l) hwl
#define VWv(l) vwl
#define OBJ_LV(o) 0
#define IT_OF(o) (&flag)

static int fdiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
static int obj_at(int x, int y) { return x == objs[0].x && y == objs[0].y ? 0 : -1; }
static int obj_solid(int x, int y) { return obj_at(x,y) >= 0; }
static void obj_fp(const Obj *o, int *w, int *h) { (void)o; *w = *h = 1; }
static void occ_build(void) {}
""" + "\n".join(function(name) for name in ("edge_open", "next_cell", "act_stand")) + """
static int check(int side){
    int outside_y = side ? -1 : 13;
    int x, y, inside_plot = 0;
    objs[0] = (Obj){1, side ? 0 : 12};
    sims[0] = (Sim){16, outside_y * 16};
    ++occ_epoch;
    if (!CALL || x != sims[0].x || y != sims[0].y) {
        fprintf(stderr, "generic approach dropped the clear sidewalk cell\\n");
        return 0;
    }
    inside_plot = 1;
    if (!CALL || outing_group(LOT_CAFE, x < 0 || x >= GN*16 || y < 0 || y >= GN*16) < 0 ||
        !ds_action_reached(objs[0].x, objs[0].y, 1, 1, x/16, y/16)) {
        fprintf(stderr, "%s flag: outing approach must reach the flag from inside the plot\\n",
                side ? "north" : "south");
        return 0;
    }
    return 1;
}
int main(void) {
    int south = check(0), north = check(1);
    if (!south || !north) return 1;
    puts("DS outings: north/south approaches enter the venue, generic sidewalk access retained");
    return 0;
}
""".replace("CALL", call)
if not can_require_plot:
    code = code.replace("    inside_plot = 1;", "    (void)inside_plot;")

with tempfile.TemporaryDirectory(prefix="bore2-ds-outing-") as temporary:
    unit = Path(temporary) / "test.c"
    binary = unit.with_suffix("")
    unit.write_text(code)
    includes = ("ports/dsi/source", "ports/host/shim", "src")
    cc = shlex.split(os.environ.get("CC", "cc"))
    subprocess.run(cc + ["-std=c99", "-Wall", "-Wextra", "-Werror", "-Wno-unused-function"]
                   + [f"-I{root / include}" for include in includes]
                   + [str(unit), "-o", str(binary)], check=True)
    raise SystemExit(subprocess.call([binary]))
