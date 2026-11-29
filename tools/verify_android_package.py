#!/usr/bin/env python3
"""Check the delivered APK's ABI coverage and 16 KiB native-library alignment.

This is a packaging gate, not a substitute for running on a 16 KiB device.
Rules follow https://developer.android.com/guide/practices/page-sizes .
"""
import argparse
import json
import struct
import zipfile
from pathlib import Path

PAGE = 16384
ABIS = {"arm64-v8a": (2, 183), "armeabi-v7a": (1, 40), "x86_64": (2, 62)}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def verify_elf(raw, abi):
    """Inspect actual ELF program headers, including writable RELRO boundaries."""
    require(len(raw) >= 52 and raw[:4] == b"\x7fELF", "missing ELF header")
    kind, machine = ABIS[abi]
    require(raw[4:7] == bytes((kind, 1, 1)), "unexpected ELF class/encoding/version")
    require(struct.unpack_from("<HH", raw, 16) == (3, machine), "wrong ELF type or ABI")
    if kind == 2:
        require(len(raw) >= 64, "truncated ELF64 header")
        phoff = struct.unpack_from("<Q", raw, 32)[0]
        ehsize, phsize, count = struct.unpack_from("<HHH", raw, 52)
        expected_header, expected_program = 64, 56
    else:
        phoff = struct.unpack_from("<I", raw, 28)[0]
        ehsize, phsize, count = struct.unpack_from("<HHH", raw, 40)
        expected_header, expected_program = 52, 32
    require(ehsize == expected_header and phsize == expected_program,
            "unexpected ELF header size")
    require(0 < count <= 128 and phoff >= ehsize and phoff + phsize * count <= len(raw),
            "ELF program table bounds")
    loads, relros = [], []
    for i in range(count):
        at = phoff + i * phsize
        if kind == 2:
            tag, flags, offset, vaddr, _, filesz, memsz, align = struct.unpack_from("<IIQQQQQQ", raw, at)
        else:
            tag, offset, vaddr, _, filesz, memsz, flags, align = struct.unpack_from("<IIIIIIII", raw, at)
        if tag == 1:
            require(filesz <= memsz and offset + filesz <= len(raw), "ELF LOAD file bounds")
            require(vaddr + memsz < 1 << (64 if kind == 2 else 32), "ELF LOAD address overflow")
            require(align >= PAGE and align & (align - 1) == 0,
                    "ELF LOAD alignment is below 16 KiB")
            require(offset % align == vaddr % align, "ELF LOAD offset/address misalignment")
            loads.append({"offset": offset, "address": vaddr, "size": memsz,
                          "alignment": align, "writable": bool(flags & 2)})
        elif tag == 0x6474E552:
            relros.append((vaddr, vaddr + memsz))
    require(loads, "ELF has no LOAD segments")
    for start, end in relros:
        containing = [s for s in loads if s["address"] <= start <= end <= s["address"] + s["size"]]
        require(containing, "ELF RELRO lies outside LOAD segments")
        require(start % PAGE == 0 or any(start == s["address"] for s in containing),
                "ELF RELRO protects an earlier writable prefix on a 16 KiB page")
        require(end % PAGE == 0 or any(end == s["address"] + s["size"] for s in containing),
                "ELF RELRO protects adjacent writable data on a 16 KiB page")
    return {"load_segments": loads, "relro_ends": [end for _, end in relros]}


def verify_apk(path):
    libraries, seen = [], set()
    with path.open("rb") as source, zipfile.ZipFile(source) as apk:
        entries = [item for item in apk.infolist()
                   if item.filename.startswith("lib/") and item.filename.endswith(".so")]
        for item in entries:
            parts = item.filename.split("/")
            require(len(parts) == 3 and parts[1] in ABIS, "unexpected native-library path")
            require(item.filename not in seen, "duplicate APK native library")
            seen.add(item.filename)
            require(not item.flag_bits & 1, "encrypted APK native library")
            require(item.compress_type == zipfile.ZIP_STORED, "native library must be uncompressed")
            source.seek(item.header_offset)
            header = source.read(30)
            require(len(header) == 30 and header[:4] == b"PK\x03\x04", "invalid ZIP local header")
            name_size, extra_size = struct.unpack_from("<HH", header, 26)
            data_offset = item.header_offset + 30 + name_size + extra_size
            require(data_offset % PAGE == 0, "APK native-library ZIP offset is not 16 KiB aligned")
            details = verify_elf(apk.read(item), parts[1])
            libraries.append({"path": item.filename, "bytes": item.file_size,
                              "zip_data_offset": data_offset, **details})
    require({item["path"].split("/")[1] for item in libraries} == set(ABIS),
            "APK must contain arm64-v8a, armeabi-v7a and x86_64 libraries")
    return {"apk": path.name, "page_alignment": PAGE, "libraries": libraries,
            "scope": "Static ELF/RELRO and APK alignment; device runtime is checked separately."}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("apk", type=Path)
    parser.add_argument("--json", type=Path)
    args = parser.parse_args()
    report = verify_apk(args.apk)
    if args.json:
        args.json.write_text(json.dumps(report, indent=2) + "\n")
    print("Android native package verified: all three ABIs, 16 KiB ELF/RELRO and ZIP alignment")


if __name__ == "__main__":
    main()
