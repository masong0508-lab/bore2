#!/usr/bin/env bash
set -euo pipefail
ulimit -c 0
cd "$(dirname "$0")/.."
temp_dir=$(mktemp -d)
trap 'rm -rf "$temp_dir"' EXIT
# Execute the exact production switch arm while replacing only the unrelated
# destination-screen renderers. No routing or directory logic is duplicated.
python3 - "$temp_dir/people_dispatch.inc" <<'PY'
from pathlib import Path
import re
import sys
source = Path("src/main.c").read_text()
arms = re.findall(r"case ST_DIR:.*?(?=case ST_OPTS:)", source, re.S)
if len(arms) != 1:
    raise SystemExit("Expected one production ST_DIR dispatch arm")
Path(sys.argv[1]).write_text(arms[0])
PY
common=(-std=gnu11 -O1 -Werror=implicit-function-declaration
        -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast
        -ffunction-sections -fdata-sections -Iports/dreamcast/psx -Isrc -Iassets -I"$temp_dir")
"${CC:-cc}" "${common[@]}" -finstrument-functions -c src/pop.c -o "$temp_dir/pop.o"
failed=0
for port in ps1 dreamcast; do
    defines=(); [[ "$port" != dreamcast ]] || defines+=(-DBORE_DC)
    "${CC:-cc}" "${common[@]}" "${defines[@]}" -Wl,--gc-sections \
        test/people_directory_test.c "$temp_dir/pop.o" src/bigmap.c src/look.c \
        src/persona.c src/traits.c src/fmt.c src/ui.c src/font.c -o "$temp_dir/$port"
    "$temp_dir/$port" || failed=1
done
exit "$failed"
