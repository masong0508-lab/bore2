import copy
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import Mock, patch
from pathlib import Path

import emulator_ai_care as care


class CareEvidenceTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        with tempfile.TemporaryDirectory() as directory:
            cls.fixture = care.fixture(Path(directory))
        # Model the clean checkout and packaged APK of an installed run. These
        # synthetic evidence controls never call adb or publish a native result.
        cls.fixture["tested_sources_modified"] = False

    def setUp(self):
        self.f = copy.deepcopy(self.fixture)
        self.r = care.host_result(self.f)
        self.r.update(native_runtime_executed=True, passed=True, verified_packaged_commit=self.f["source_commit"],
                      packaged_apk_sha256="a"*64, installed_apk_sha256="a"*64, android_sdk="30", qemu=True,
                      reloads={"long": [321, 322], "split": [325, 326]})
        self.r["captures"] = {}
        for label, state in care.CAPTURES.items():
            ui = list(care.PANELS.get(label, ["BORE 2"]))
            self.r["captures"][label] = dict(save=care.expected_save(self.f, state),
                                             screenshot=f"care-{label}.png", text=f"care-{label}.txt", ui=ui)

    def verify(self):
        care.assert_result(self.f, self.r, fixture_only=False)

    def test_complete_native_summary(self):
        self.verify()

    def test_corrupt_generated_identity_and_schedule(self):
        for key, value in (("household", "1,1234,27787755,0"), ("member", 3), ("entry", 99)):
            with self.subTest(key=key), self.assertRaises(AssertionError):
                care.validate_fixture(dict(self.f, **{key: value}))
        for column in (0, 1, 2, 3):
            changed = copy.deepcopy(self.f)
            changed["schedule"][4][column] += 1
            with self.subTest(column=column), self.assertRaises(AssertionError):
                care.validate_fixture(changed)

    def test_corrupt_saves(self):
        capture = self.r["captures"]["split-arrived"]
        original = capture["save"]
        for key, value in (("homeCare", original["homeCare"].replace(",50,", ",90,")), ("minute", 755),
                           ("funds", 316), ("supplyStock", 4), ("contacts", ""), ("energy", 98),
                           ("skill2", True), ("insideHome", 0)):
            capture["save"] = dict(original, **{key: value})
            with self.subTest(key=key), self.assertRaises(AssertionError):
                self.verify()
        capture["save"] = original.copy()
        del capture["save"]["avatarName"]
        with self.assertRaises(AssertionError):
            self.verify()

    def test_corrupt_provenance(self):
        for key, value in (("verified_packaged_commit", "f"*40), ("source_commit", "f"*40),
                           ("source_manifest_sha256", "f"*64), ("installed_apk_sha256", "e"*64),
                           ("android_sdk", "35"), ("qemu", False)):
            with self.subTest(key=key), self.assertRaises(AssertionError):
                care.assert_result(self.f, dict(self.r, **{key: value}), fixture_only=False)
        self.f["tested_sources_modified"] = True
        with self.assertRaises(AssertionError):
            self.verify()

    def test_corrupt_capture_and_lunch_evidence(self):
        panel = self.r["captures"]["split-care"]
        panel["ui"].remove("Last task: Had a meal")
        with self.assertRaises(AssertionError):
            self.verify()
        panel["ui"].append("Last task: Had a meal")
        panel["screenshot"] = "care-wrong.png"
        with self.assertRaises(AssertionError):
            self.verify()
        panel["screenshot"] = "care-split-care.png"
        del self.r["captures"]["split-reloaded"]
        with self.assertRaises(AssertionError):
            self.verify()

    def test_fixture_only_cannot_claim_native_success(self):
        host = care.host_result(self.f)
        care.assert_result(self.f, host, fixture_only=True)
        for key, value in (("passed", True), ("native_runtime_executed", True),
                           ("verified_packaged_commit", self.f["source_commit"]), ("captures", {})):
            with self.subTest(key=key), self.assertRaises(AssertionError):
                care.assert_result(self.f, dict(host, **{key: value}), fixture_only=True)
        with self.assertRaises(AssertionError):
            care.assert_result(self.f, host, fixture_only=False)

    def test_wrong_sdk_and_physical_device_before_writes(self):
        for sdk, qemu, error in ((b"35", b"1", AssertionError), (b"30", b"0", RuntimeError)):
            with self.subTest(sdk=sdk, qemu=qemu), patch.object(care, "source_manifest", return_value=self.f["source_sha256"]):
                reads = {("shell", "getprop", "ro.build.version.sdk"): sdk,
                         ("shell", "getprop", "ro.kernel.qemu"): qemu}
                adb = Mock(side_effect=lambda *args: reads[args])
                result = {}
                with self.assertRaises(error):
                    care.verify_device(self.f, result, Path("unused.apk"), adb, "com.bore2.game")
                self.assertNotIn("qemu", result)

    def test_relaunch_requires_new_process(self):
        self.r["reloads"]["split"] = [421, 421]
        with self.assertRaises(AssertionError):
            self.verify()

    def test_optimized_python_rejected(self):
        process = subprocess.run([sys.executable, "-O", str(Path(care.__file__)), "--help"], capture_output=True)
        self.assertNotEqual(process.returncode, 0)
        self.assertIn(b"without -O", process.stderr)


if __name__ == "__main__":
    unittest.main()
