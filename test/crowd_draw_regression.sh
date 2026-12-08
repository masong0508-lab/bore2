#!/usr/bin/env bash
# Actual Live/Build scene entry and citizen scheduler; backend call boundaries
# are recorded without submitting a GPU list or building unrelated game modes.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
cd "$ROOT"
for fixture in crowd_scene crowd_refresh; do
  cc -std=gnu99 -O2 -DBORE_DC -Wno-attributes -Wno-attribute-alias \
    -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast -Iports/dreamcast/psx \
    -ffunction-sections -fdata-sections "test/${fixture}_test.c" \
    -Wl,--gc-sections -o "$TMP/$fixture"
done
"$TMP/crowd_scene"
"$TMP/crowd_refresh"
"$TMP/crowd_refresh" success
