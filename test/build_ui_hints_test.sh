#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
temp_dir=$(mktemp -d)
trap 'rm -rf "$temp_dir"' EXIT

failed=0
for port in ps1 dreamcast; do
    defines=()
    if [[ "$port" == dreamcast ]]; then
        defines+=(-DBORE_DC)
    fi
    "${CC:-cc}" -std=gnu11 -O1 -Werror=implicit-function-declaration \
        -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast \
        -ffunction-sections -fdata-sections -Wl,--gc-sections \
        -Iports/dreamcast/psx -Isrc -Iassets "${defines[@]}" \
        test/build_ui_hints_test.c src/ui.c src/font.c -o "$temp_dir/$port"
    "$temp_dir/$port" || failed=1
done
exit "$failed"
