#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
temp_dir=$(mktemp -d)
trap 'rm -rf "$temp_dir"' EXIT
common=(-std=gnu11 -O1 -Werror=implicit-function-declaration
        -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast
        -ffunction-sections -fdata-sections -Iports/dreamcast/psx -Isrc -Iassets)
"${CC:-cc}" "${common[@]}" -finstrument-functions -c src/pop.c -o "$temp_dir/pop.o"
"${CC:-cc}" "${common[@]}" -Wl,--gc-sections test/pop_counts_where_test.c \
    "$temp_dir/pop.o" src/bigmap.c src/fmt.c -o "$temp_dir/pop-counts"
"$temp_dir/pop-counts"
