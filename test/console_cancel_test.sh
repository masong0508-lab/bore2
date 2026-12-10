#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
temp_dir=$(mktemp -d)
trap 'rm -rf "$temp_dir"' EXIT

# The handlers, item tables, world accessors and editor operations are real.
# Only audio, reward notification and the action dispatch boundary are doubled.
failed=0
for port in ps1 dreamcast; do
    defines=()
    [[ "$port" != dreamcast ]] || defines+=(-DBORE_DC)
    "${CC:-cc}" -std=gnu11 -O1 -Werror=implicit-function-declaration \
        -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast -Wno-attributes \
        -ffunction-sections -fdata-sections -Wl,--gc-sections \
        -Iports/dreamcast/psx -Isrc -Iassets "${defines[@]}" \
        test/console_cancel_test.c src/world.c src/items.c src/sim.c \
        src/bigmap.c src/pop.c src/fmt.c src/save.c \
        -lm -o "$temp_dir/$port"
    "$temp_dir/$port" || failed=1
done
exit "$failed"
