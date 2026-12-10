#!/usr/bin/env bash
# Real headless melonDS save-deletion safety check. Run against a built ROM:
# DSRUN=/tmp/dsrun bash ports/dsi/test/ds_delete_smoke.sh out/
# Verifies that a first tap does not erase any EEPROM save journal, while two
# distinct taps inside three seconds do erase both save headers.
set -euo pipefail
D=${1:-out}
R=$(cd "$(dirname "$0")/../../.." && pwd)
RUN=${DSRUN:-/tmp/dsrun}
test -x "$RUN" && test -s "$D/bore.nds"
S="$D/title_delete.sav"
rm -f "$S"
LIVE="100-103:1:-1,-1;120-123:1:-1,-1;140-143:8:-1,-1;160-163:1:-1,-1;200-203:1:-1,-1"
MENU="128,180"
MAKE="$LIVE;400-403:0:$MENU;440-443:0:128,74;500-503:0:115,88;540-542:1:-1,-1;600-603:8:-1,-1;640-643:0:$MENU;660-663:0:218,26;680-683:0:128,50"
BORE_SAV="$S" "$RUN" "$D/bore.nds" 760 "$D/title_save.ppm" "$MAKE" >/dev/null 2>&1
check() {
    python3 - "$S" "$1" <<'PY'
import sys
from pathlib import Path
data = Path(sys.argv[1]).read_bytes()
assert len(data) >= 8192, "EEPROM save truncated"
has_save = any(data[i:i+4] == b"BR2S" for i in (0, 4096))
assert has_save == (sys.argv[2] == "present"), "unexpected save journal: present=" + str(has_save)
PY
}
check present
cp "$S" "$D/title_before_delete.sav"
# One accidental press must not change the persisted EEPROM.
BORE_SAV="$S" "$RUN" "$D/bore.nds" 260 "$D/title_one_tap.ppm" "140-142:0:64,174" >/dev/null 2>&1
check present
cmp "$S" "$D/title_before_delete.sav"
python3 - "$R/ports/dsi/test" "$D/title_one_tap.ppm" <<'PY'
import sys
from pathlib import Path
sys.path.insert(0, sys.argv[1])
from ds_play_flow_check import text_rows
from ds_modal_input_check import png_from_ppm
p = Path(sys.argv[2])
assert text_rows(p, 28, 25, 4), "Title rows vanished during the first Delete confirmation toast"
png_from_ppm(p)
PY
# A real second touch, separated by a release, confirms the operation.
BORE_SAV="$S" "$RUN" "$D/bore.nds" 260 "$D/title_two_taps.ppm" "140-142:0:64,174;164-166:0:64,174" >/dev/null 2>&1
check absent
echo "DS DELETE SAFETY PASS: single tap preserved every save byte and all title rows; second tap erased it"
