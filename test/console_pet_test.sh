#!/usr/bin/env bash
set -euo pipefail
ulimit -c 0
cd "$(dirname "$0")/.."
temp_dir=$(mktemp -d)
trap 'rm -rf "$temp_dir"' EXIT
for port in ps1 dreamcast; do
    defines=()
    [[ "$port" != dreamcast ]] || defines+=(-DBORE_DC)
    "${CC:-cc}" -std=gnu11 -O1 -D_GNU_SOURCE -DUI_LINT -Werror=implicit-function-declaration \
        -fsanitize=bounds -fno-sanitize-recover=bounds -Wno-attributes \
        -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast \
        -ffunction-sections -fdata-sections -Wl,--gc-sections \
        -Iports/dreamcast/psx -Isrc -Iassets "${defines[@]}" \
        test/console_pet_test.c test/console_pet_family.c src/dog.c src/fmt.c src/ui.c src/font.c \
        -lm -o "$temp_dir/$port"
    "$temp_dir/$port"
done
