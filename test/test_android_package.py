#!/usr/bin/env python3
"""Independent ELF fixtures for the Android 16 KiB delivery gate."""
import io
import struct
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import verify_android_package as check


def elf(abi, alignment=16384, relro_end=32768, load_end=36864):
    kind, machine = check.ABIS[abi]
    raw = bytearray(4096)
    raw[:7] = b"\x7fELF" + bytes((kind, 1, 1))
    struct.pack_into("<HHI", raw, 16, 3, machine, 1)
    if kind == 2:
        struct.pack_into("<Q", raw, 32, 64)
        struct.pack_into("<HHH", raw, 52, 64, 56, 2)
        struct.pack_into("<IIQQQQQQ", raw, 64, 1, 6, 0, 16384, 16384,
                         len(raw), load_end - 16384, alignment)
        struct.pack_into("<IIQQQQQQ", raw, 120, 0x6474E552, 4, 0, 16384, 16384,
                         0, relro_end - 16384, 1)
    else:
        struct.pack_into("<I", raw, 28, 52)
        struct.pack_into("<HHH", raw, 40, 52, 32, 2)
        struct.pack_into("<IIIIIIII", raw, 52, 1, 0, 16384, 16384,
                         len(raw), load_end - 16384, 6, alignment)
        struct.pack_into("<IIIIIIII", raw, 84, 0x6474E552, 0, 16384, 16384,
                         0, relro_end - 16384, 4, 1)
    return bytes(raw)


class NativePackage(unittest.TestCase):
    def test_all_abi_headers_and_16k_alignment(self):
        for abi in check.ABIS:
            with self.subTest(abi=abi):
                self.assertEqual(check.verify_elf(elf(abi), abi)["relro_ends"], [32768])
                with self.assertRaisesRegex(ValueError, "below 16 KiB"):
                    check.verify_elf(elf(abi, alignment=4096), abi)

    def test_relro_cannot_cover_later_writable_data(self):
        for abi in check.ABIS:
            with self.subTest(abi=abi):
                with self.assertRaisesRegex(ValueError, "adjacent writable"):
                    check.verify_elf(elf(abi, relro_end=20480), abi)
                check.verify_elf(elf(abi, relro_end=20480, load_end=20480), abi)

    def test_wrong_architecture_and_truncation(self):
        with self.assertRaisesRegex(ValueError, "ABI"):
            check.verify_elf(elf("x86_64"), "arm64-v8a")
        for size in (0, 51, 63, 119):
            with self.assertRaises(ValueError):
                check.verify_elf(elf("arm64-v8a")[:size], "arm64-v8a")

    def test_relro_cannot_cover_an_earlier_writable_prefix(self):
        for abi, (kind, _) in check.ABIS.items():
            with self.subTest(abi=abi):
                raw = bytearray(elf(abi))
                if kind == 2:
                    struct.pack_into("<QQQQQ", raw, 128, 2048, 18432, 18432, 0, 14336)
                else:
                    struct.pack_into("<IIIII", raw, 88, 2048, 18432, 18432, 0, 14336)
                with self.assertRaisesRegex(ValueError, "earlier writable"):
                    check.verify_elf(raw, abi)

    def apk(self, path, abis, aligned=True):
        stream = io.BytesIO()
        with zipfile.ZipFile(stream, "w") as archive:
            for abi in abis:
                item = zipfile.ZipInfo("lib/" + abi + "/libbore2_world.so")
                if aligned:
                    padding = (-stream.tell() - 30 - len(item.filename)) % 16384
                    if padding < 4:
                        padding += 16384
                    item.extra = struct.pack("<HH", 0xA11E, padding - 4) + bytes(padding - 4)
                archive.writestr(item, elf(abi))
        path.write_bytes(stream.getvalue())

    def test_apk_checks_local_zip_offsets_and_missing_abis(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "test.apk"
            self.apk(path, check.ABIS)
            self.assertEqual(len(check.verify_apk(path)["libraries"]), 3)
            self.apk(path, ["arm64-v8a"])
            with self.assertRaisesRegex(ValueError, "all|must contain"):
                check.verify_apk(path)
            self.apk(path, check.ABIS, aligned=False)
            with self.assertRaisesRegex(ValueError, "ZIP offset"):
                check.verify_apk(path)


if __name__ == "__main__":
    unittest.main()
