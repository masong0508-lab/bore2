#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
temp_dir=$(mktemp -d)
trap 'rm -rf "$temp_dir"' EXIT
failed=0
for port in ps1 dreamcast; do
    defines=()
    [[ "$port" != dreamcast ]] || defines+=(-DBORE_DC)
    "${CC:-cc}" -std=gnu11 -O0 -fsanitize=bounds -fno-sanitize-recover=bounds -Werror=implicit-function-declaration \
        -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast -Wno-attributes \
        -ffunction-sections -fdata-sections -Wl,--gc-sections \
        -Iports/dreamcast/psx -Isrc -Iassets "${defines[@]}" \
        test/console_action_test.c src/world.c src/items.c src/island.c \
        src/bigmap.c src/fmt.c src/traits.c src/save.c \
        -lm -o "$temp_dir/$port"
    "$temp_dir/$port" || failed=1
    "${CC:-cc}" -std=gnu11 -O1 -fsanitize=bounds -fno-sanitize-recover=bounds \
        -ffunction-sections -fdata-sections -Wl,--gc-sections \
        -Iports/dreamcast/psx -Isrc -Iassets "${defines[@]}" \
        test/home_listing_test.c src/home.c -o "$temp_dir/listings-$port"
    "$temp_dir/listings-$port" || failed=1
    "${CC:-cc}" -std=gnu11 -O1 -fsanitize=bounds -fno-sanitize-recover=bounds \
        -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast -Wno-attributes \
        -ffunction-sections -fdata-sections -Wl,--gc-sections \
        -Iports/dreamcast/psx -Isrc -Iassets "${defines[@]}" \
        test/outing_contact_test.c src/fmt.c -lm -o "$temp_dir/contact-$port"
    "$temp_dir/contact-$port" || failed=1
    "${CC:-cc}" -std=gnu11 -O1 -fsanitize=bounds -fno-sanitize-recover=bounds \
        -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast -Wno-attributes \
        -ffunction-sections -fdata-sections -Wl,--gc-sections \
        -Iports/dreamcast/psx -Isrc -Iassets "${defines[@]}" \
        test/live_relationship_save_test.c src/pop.c src/save.c src/fmt.c -lm -o "$temp_dir/save-$port"
    "$temp_dir/save-$port" || failed=1
    "${CC:-cc}" -std=gnu11 -O1 -fsanitize=bounds -fno-sanitize-recover=bounds \
        -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast -Wno-attributes \
        -ffunction-sections -fdata-sections -Wl,--gc-sections \
        -Iports/dreamcast/psx -Isrc -Iassets "${defines[@]}" \
        test/contact_memory_test.c src/bigmap.c src/save.c src/fmt.c -lm -o "$temp_dir/memory-$port"
    "$temp_dir/memory-$port" || failed=1
done
exit "$failed"
