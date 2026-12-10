#!/bin/bash
# mkp.sh : build ports/dsi/source/main.c + bigmap.c -> $OUT/bore.nds (default /tmp/dsb/t/bore.nds)
#   R=checkout (default: this script's repo), OUT=build dir (default /tmp/dsb/t), XTRA="-DDSTEST" for a test build
set -e
R=${R:-$(cd "$(dirname "$0")/../.." && pwd)}; OUT=${OUT:-/tmp/dsb/t}; C=/tmp/crtls_old
mkdir -p "$OUT"; for f in ds.ld glue.o; do [ -f "$OUT/$f" ] || cp /tmp/dsb/t/$f "$OUT/"; done
cp "$R/tools/dsbuild/a7.bin" "$OUT/a7.bin"   # D77: always the repo's ARM7 (the song player), never a stale copy from the toolchain tarball: d73-d76 shipped with the old one and played no music
cd "$OUT"
# The SDK places .bss immediately after .data (only 4-byte aligned), but
# the renderer and music buffers require 32. Keep the SDK template intact,
# including the load addresses of the ITCM/DTCM overlays copied at boot.
sed 's/__bss_vma = \. ;/__bss_vma = ALIGN(32);/' ds.ld > bore.ld
echo 'ASSERT(ADDR(.bss) % ALIGNOF(.bss) == 0, "ARM9 .bss alignment")' >> bore.ld
EXTRA="-I$R/ports/host/shim -I$R/src" /tmp/dsb/cc9.sh $R/ports/dsi/source/main.c bore_main.o
EXTRA="-I$R/ports/host/shim -I$R/src" /tmp/dsb/cc9.sh $R/src/bigmap.c bore_map.o
EXTRA="-I$R/ports/host/shim -I$R/src -I$R/ports/dsi/source" /tmp/dsb/cc9.sh $R/ports/dsi/source/ds_agames.c bore_ag.o
ld.lld -z muldefs -T $C/dsi_arm9.mem -T bore.ld --gc-sections --no-check-sections --defsym=fake_heap_start=__end__ --defsym=fake_heap_end=__eheap_end -o bore.elf /tmp/dsb/ds_arm9_crt0.o bore_main.o bore_map.o bore_ag.o glue.o /tmp/dsb/libnds9.a /tmp/dsb/pl/lib/libc.a /tmp/dsb/libgcc.a
llvm-objcopy -O binary bore.elf bore.full; tail -c +2049 bore.full > bore.bin
/tmp/dsb/bin/ndstool -c bore.nds -g BR2D 01 BORE2 -h 0x4000 -9 bore.bin -7 a7.bin -r9 0x02000000 -e9 0x02000800 -r7 0x02380000 -e7 0x02380000 >/dev/null
# Shared per-checkout cache: the seven emulator builds reuse the same generated bank.
python3 "$R/tools/neighborhood_music.py" handheld "$R/assets" "$R/.bore2-generated/handheld"
BANK="$R/.bore2-generated/handheld"
if [ -n "${BORE_TOUKEBOX_DS:-}" ]; then
    python3 "$R/tools/preserve_soundtrack.py" handheld "$BANK" "$BORE_TOUKEBOX_DS"
    BANK="$BORE_TOUKEBOX_DS"
fi
python3 "$R/tools/dsbuild/addmusic.py" bore.nds "$BANK/dsmusic.bin"
ls -la bore.nds
