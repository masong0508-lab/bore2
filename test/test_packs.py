"""Patch application must be atomic, bounded, and confined to one pack's slots."""
import importlib.util
import pathlib
import struct
import tempfile
import unittest


ROOT = pathlib.Path(__file__).resolve().parents[1]


def load_packs(relative):
    spec = importlib.util.spec_from_file_location(relative.replace("/", "_"), ROOT / relative)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def disc_fixture():
    """Small ISO root with independently specified, padded raw-sector slots."""
    image = bytearray(64 * 2352)

    def directory_record(name, lba, size):
        name = name.encode("ascii")
        record = bytearray(33 + len(name) + (not len(name) % 2))
        record[0] = len(record)
        struct.pack_into("<I", record, 2, lba)
        struct.pack_into(">I", record, 6, lba)
        struct.pack_into("<I", record, 10, size)
        struct.pack_into(">I", record, 14, size)
        record[28:32] = b"\x01\x00\x00\x01"
        record[32] = len(name)
        record[33:33 + len(name)] = name
        return record

    pvd = 16 * 2352 + 24
    image[pvd:pvd + 7] = b"\x01CD001\x01"
    root = directory_record("\0", 20, 2048)
    root[25] = 2
    image[pvd + 156:pvd + 156 + len(root)] = root
    offset = 20 * 2352 + 24
    for name, lba in (("DOG.OVL;1", 40), ("PARTY.OVL;1", 44),
                      ("GOTCHI.OVL;1", 48), ("GOTCHI.ART;1", 50)):
        record = directory_record(name, lba, 4096)
        image[offset:offset + len(record)] = record
        offset += len(record)
    return image


class PatchCases:
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory(prefix="bore2_patch_test_")
        self.addCleanup(self.tmp.cleanup)
        self.path = pathlib.Path(self.tmp.name) / "renamed.ppf"

    def valid(self, changes=((10, b"ABC"),)):
        self.packs.write_ppf(self.path, "TEST", changes)
        return self.path.read_bytes()

    def rejects_unchanged(self, data):
        self.path.write_bytes(data)
        image = bytearray(128)
        with self.assertRaises(ValueError):
            self.packs.apply_ppf(image, self.path)
        self.assertEqual(image, bytearray(128))

    def test_valid_records_preserve_image_size(self):
        self.valid(((10, b"abc"), (127, b"Z")))
        image = bytearray(128)
        self.packs.apply_ppf(image, self.path)
        self.assertEqual(len(image), 128)
        self.assertEqual(image[10:13], b"abc")
        self.assertEqual(image[127], ord("Z"))

    def test_empty_patch_is_noop(self):
        self.valid(())
        image = bytearray(128)
        self.packs.apply_ppf(image, self.path)
        self.assertEqual(image, bytearray(128))

    def test_undo_bytes_are_skipped(self):
        patch = bytearray(self.valid(((3, b"XYZ"),)))
        patch[58] = 1
        patch.extend(b"OLD")
        self.path.write_bytes(patch)
        image = bytearray(128)
        self.packs.apply_ppf(image, self.path)
        self.assertEqual(image[3:6], b"XYZ")

    def test_complete_block_check_is_skipped(self):
        patch = bytearray(self.valid())
        patch[57] = 1
        patch[60:60] = bytes(1024)
        self.path.write_bytes(patch)
        image = bytearray(128)
        self.packs.apply_ppf(image, self.path)
        self.assertEqual(image[10:13], b"ABC")

    def test_truncated_header(self):
        self.rejects_unchanged(b"PPF30")

    def test_invalid_magic_and_method(self):
        patch = self.valid()
        self.rejects_unchanged(b"BROKE" + patch[5:])
        self.rejects_unchanged(patch[:5] + b"\x01" + patch[6:])

    def test_invalid_flags(self):
        for offset in (57, 58):
            with self.subTest(flag=offset):
                patch = bytearray(self.valid())
                patch[offset] = 3
                self.rejects_unchanged(patch)

    def test_truncated_block_check(self):
        patch = bytearray(self.valid())
        patch[57] = 1
        self.rejects_unchanged(patch)

    def test_truncated_record_header(self):
        self.rejects_unchanged(self.valid(()) + bytes(8))

    def test_zero_length_record(self):
        self.rejects_unchanged(self.valid(()) + struct.pack("<QB", 10, 0))

    def test_truncated_later_payload_does_not_apply_first_record(self):
        self.rejects_unchanged(self.valid(((1, b"FIRST"), (10, b"SECOND")))[:-2])

    def test_truncated_undo_does_not_apply_replacement(self):
        patch = bytearray(self.valid())
        patch[58] = 1
        self.rejects_unchanged(patch + b"AB")

    def test_out_of_bounds_write_does_not_resize_image(self):
        self.rejects_unchanged(self.valid(((2, b"OK"), (127, b"AB"))))

    def test_huge_offset_is_rejected(self):
        self.rejects_unchanged(self.valid(((2**64 - 2, b"Z"),)))

    def apply_disc(self, changes, rejected=False, image=None):
        image = disc_fixture() if image is None else image
        base = pathlib.Path(self.tmp.name) / "base.bin"
        output = pathlib.Path(self.tmp.name) / "output.bin"
        base.write_bytes(image)
        output.write_bytes(b"existing output")
        self.valid(changes)
        if rejected:
            with self.assertRaises(ValueError):
                self.packs.cmd_apply(base, output, self.path)
            self.assertEqual(output.read_bytes(), b"existing output")
            self.assertEqual(base.read_bytes(), image)
            return
        self.packs.cmd_apply(base, output, self.path)
        actual = output.read_bytes()
        expected = image[:]
        for offset, data in changes:
            expected[offset:offset + len(data)] = data
        self.assertEqual(actual, expected)

    def test_renamed_pack_and_raw_sector_error_codes_are_supported(self):
        self.apply_disc(((40 * 2352, b"sync"), (42 * 2352 - 2, b"EC")))

    def test_one_pack_can_use_its_overlay_and_art_slots(self):
        self.apply_disc(((48 * 2352, b"overlay"), (51 * 2352, b"art")))

    def test_patch_cannot_write_outside_pack_slots(self):
        self.apply_disc(((40 * 2352, b"OK"), (30 * 2352, b"bad")), rejected=True)

    def test_record_cannot_cross_a_slot_boundary(self):
        self.apply_disc(((42 * 2352 - 1, b"bad"),), rejected=True)

    def test_one_patch_cannot_modify_different_packs(self):
        self.apply_disc(((40 * 2352, b"dog"), (44 * 2352, b"party")), rejected=True)

    def test_cli_rejects_an_unreadable_disc_without_overwriting_output(self):
        self.apply_disc(((10, b"bad"),), rejected=True, image=bytearray(128))

    def test_cli_rejects_a_slot_extending_past_the_image(self):
        image = disc_fixture()
        struct.pack_into("<I", image, 20 * 2352 + 24 + 2, 63)
        self.apply_disc(((63 * 2352, b"bad"),), rejected=True, image=image)

    def test_cli_rejects_overlapping_slot_ownership(self):
        image = disc_fixture()
        root = 20 * 2352 + 24
        second = root + image[root]
        struct.pack_into("<I", image, second + 2, 41)
        self.apply_disc(((41 * 2352, b"bad"),), rejected=True, image=image)

    def test_independent_patches_can_be_applied_in_either_order(self):
        base = pathlib.Path(self.tmp.name) / "base.bin"
        output = pathlib.Path(self.tmp.name) / "output.bin"
        other = pathlib.Path(self.tmp.name) / "other.ppf"
        base.write_bytes(disc_fixture())
        self.valid(((40 * 2352, b"dog"),))
        self.packs.write_ppf(other, "TEST", ((44 * 2352, b"party"),))
        self.packs.cmd_apply(base, output, self.path, other)
        forward = output.read_bytes()
        self.packs.cmd_apply(base, output, other, self.path)
        self.assertEqual(output.read_bytes(), forward)


class ToolsPatchTests(PatchCases, unittest.TestCase):
    packs = load_packs("tools/packs.py")


class ReleasePatchTests(PatchCases, unittest.TestCase):
    packs = load_packs("release/packs.py")


if __name__ == "__main__":
    unittest.main()
