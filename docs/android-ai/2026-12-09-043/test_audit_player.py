#!/usr/bin/env python3
"""Focused invalid-evidence tests; synthetic inputs are not runtime evidence."""
from copy import deepcopy
import importlib.util
import json
from pathlib import Path
import sys
import tempfile
import unittest

from PIL import Image

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("release43_audit", HERE / "audit-release.py")
release = importlib.util.module_from_spec(spec)
spec.loader.exec_module(release)
check = release.previous
player = release.module("player_audit", HERE / "audit-player.py")
sys.path.insert(0, str(release.REPO / "ports/android/test"))
import emulator_player_continuity as production

COMMIT = "a" * 40
APK_SHA = "b" * 64
TRACE = """  100.000  99  99 D Bore2AI: player-continuity-123
  100.010  100  100 D Bore2AI: player start action=2 cell=170 segment=0 steps=6 elapsed=0
  100.192  100  100 D Bore2AI: player paused action=2 cell=171 segment=1 steps=6 elapsed=37
  103.192  100  100 D Bore2AI: player resumed action=2 cell=171 segment=1 steps=6 elapsed=37
  103.890  100  100 D Bore2AI: player arrived action=2 cell=176 segment=6 steps=6 elapsed=0
  104.000  99  99 D Bore2AI: player-continuity-123-complete
"""
BEFORE_UI = '''<hierarchy><node text="Desk" enabled="true" bounds="[10,20][110,60]" />
<node text="Music" enabled="true" bounds="[10,80][110,120]" /></hierarchy>'''
PAUSED_UI = '''<hierarchy><node text="Close" enabled="true" bounds="[15,170][115,210]" />
<node content-desc="Music volume" /></hierarchy>'''


class PlayerEvidence(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix="audit-player-unit-")
        self.addCleanup(self.temp.cleanup)
        self.directory = Path(self.temp.name)
        self.fixture = {"seed": 1234, "generation": 9, "home": 27263466,
                        "player": 170, "decor": "synthetic test furniture", "stations": [[], [], [176]]}
        old = release.load(HERE.with_name("2026-12-09-042") / "runtime/normal/care-results.json")
        before = deepcopy(next(iter(old["captures"].values()))["save"])
        self.schema = {key: type(value) for key, value in before.items()}
        before.update(player.initial_values(self.fixture), insideLot=4)
        events = production.player_events(TRACE, "player-continuity-123")
        after = production.expected_hobby(before, 176)
        self.result = {
            "passed": True, "fixture_validated": True, "native_runtime_executed": True,
            "source_commit": COMMIT, "verified_packaged_commit": COMMIT,
            "android_sdk": "30", "installed_apk_sha256": APK_SHA, "packaged_apk_sha256": APK_SHA,
            "fixture": "player-continuity-fixture.json", "coordinates_from_single_snapshot": True,
            "action_silent_while_modal": True, "exact_once_completion": True,
            "before": before, "during": deepcopy(before), "during_later": deepcopy(before),
            "after": after, "after_observation": deepcopy(after), "events": events,
            "hobby_tap": [60, 40], "music_tap": [60, 100],
            **production.completed_route(events, 170, [176]),
        }
        self.trace = TRACE
        for name in ("before", "paused", "arrived"):
            Image.new("RGB", (320, 640), (45, 90, 135)).save(self.directory / f"player-continuity-{name}.png")
            (self.directory / f"player-continuity-{name}-ui.xml").write_text(PAUSED_UI if name == "paused" else BEFORE_UI)

    def verify(self):
        (self.directory / "player-continuity-results.json").write_text(json.dumps(self.result))
        (self.directory / "player-continuity-logcat.txt").write_text(self.trace)
        native = check.audit_native_result(self.directory, "player-continuity", COMMIT, APK_SHA)
        return player.audit(self.directory, self.fixture, native, self.schema, production, check)

    def sync_events(self):
        self.result["events"] = production.player_events(self.trace, "player-continuity-123")

    def test_complete_synthetic_evidence(self):
        result = self.verify()
        self.assertEqual(result["typed_full_saves"], 5)
        self.assertEqual(result["typed_keys"], 60)
        self.assertEqual(result["missing_unwritten_view_keys"], [])
        self.assertEqual(result["trace_events_verified"], 4)
        self.assertEqual(result["suspended_wall_ms"], 3000)

    def test_all_five_saves_may_have_unwritten_legacy_weekend(self):
        for name in ("before", "during", "during_later", "after", "after_observation"):
            del self.result[name]["weekend"]
        result = self.verify()
        self.assertEqual(result["typed_keys"], 59)
        self.assertEqual(result["canonical_keys"], 60)
        self.assertEqual(result["missing_unwritten_view_keys"], ["weekend"])

    def test_weekend_presence_cannot_change_during_or_after_modal(self):
        original = deepcopy(self.result)
        names = ("before", "during", "during_later", "after", "after_observation")
        for initially_present in (True, False):
            for target in names[1:]:
                self.result = deepcopy(original)
                if initially_present:
                    del self.result[target]["weekend"]
                else:
                    for name in names:
                        del self.result[name]["weekend"]
                    self.result[target]["weekend"] = True
                with self.subTest(present=initially_present, changed=target), self.assertRaises(ValueError):
                    self.verify()

    def test_arbitrary_extra_save_key_rejected(self):
        self.result["during"]["unrecognizedField"] = 0
        with self.assertRaisesRegex(ValueError, "extra.*unrecognizedField"):
            self.verify()

    def test_fixture_only_or_wrong_apk_source_rejected(self):
        original = deepcopy(self.result)
        for key, value in (("native_runtime_executed", False), ("passed", False),
                           ("installed_apk_sha256", "c" * 64), ("verified_packaged_commit", "d" * 40)):
            self.result = deepcopy(original)
            self.result[key] = value
            with self.subTest(field=key), self.assertRaises(ValueError):
                self.verify()

    def test_boolean_cannot_replace_numeric_save_field(self):
        self.result["during"]["funds"] = True
        with self.assertRaisesRegex(ValueError, "expected int"):
            self.verify()

    def test_any_saved_effect_during_modal_rejected(self):
        self.result["during_later"]["funds"] += 1
        with self.assertRaisesRegex(ValueError, "complete save while Music is open"):
            self.verify()

    def test_missing_or_extra_save_key_rejected(self):
        del self.result["after"]["social"]
        with self.assertRaisesRegex(ValueError, "missing"):
            self.verify()

    def test_duplicate_action_after_first_arrival_rejected(self):
        self.result["after_observation"]["minute"] += 60
        with self.assertRaisesRegex(ValueError, "exactly-once complete save"):
            self.verify()

    def test_duplicate_trace_arrival_rejected(self):
        line = next(line for line in self.trace.splitlines() if "player arrived" in line)
        self.trace = self.trace.replace(line, line + "\n" + line)
        with self.assertRaisesRegex(ValueError, "four player trace records"):
            self.verify()

    def test_missing_trace_completion_rejected(self):
        self.trace = "\n".join(self.trace.splitlines()[:-1])
        with self.assertRaisesRegex(ValueError, "trace completion marker"):
            self.verify()

    def test_other_process_player_event_rejected(self):
        self.trace = self.trace.replace("103.192  100  100", "103.192  101  101")
        with self.assertRaisesRegex(ValueError, "share a process and thread"):
            self.verify()

    def test_raw_trace_and_saved_events_must_match(self):
        self.result["events"][1]["elapsed"] += 1
        with self.assertRaisesRegex(ValueError, "saved events versus raw trace"):
            self.verify()

    def test_changed_suspended_route_rejected(self):
        self.trace = self.trace.replace("player resumed action=2 cell=171", "player resumed action=2 cell=172")
        self.sync_events()
        with self.assertRaisesRegex(AssertionError, "resume changed suspended route"):
            self.verify()

    def test_early_completion_rejected(self):
        self.trace = self.trace.replace("103.890", "103.500")
        self.sync_events()
        with self.assertRaises(AssertionError):
            self.verify()

    def test_false_summary_flag_rejected(self):
        self.result["action_silent_while_modal"] = False
        with self.assertRaisesRegex(ValueError, "action_silent_while_modal"):
            self.verify()

    def test_saved_tap_must_come_from_captured_ui(self):
        self.result["music_tap"][0] += 1
        with self.assertRaisesRegex(ValueError, "touch from the captured idle UI"):
            self.verify()

    def test_missing_music_dialog_or_capture_rejected(self):
        path = self.directory / "player-continuity-paused-ui.xml"
        path.write_text(BEFORE_UI)
        with self.assertRaisesRegex(ValueError, "missing enabled player UI control Close"):
            self.verify()
        path.write_text(PAUSED_UI)
        (self.directory / "player-continuity-paused.png").unlink()
        with self.assertRaisesRegex(ValueError, "missing, empty or symbolic-link artifact"):
            self.verify()


class ReleasePins(unittest.TestCase):
    def test_pending_published_source_is_rejected(self):
        pins = release.load(HERE / "release-pins.json")
        pins["source_commit"] = None
        with self.assertRaisesRegex(ValueError, "pending or invalid: source_commit"):
            release.validate_pins(pins)

    def test_distinct_integer_workflow_ids_required(self):
        pins = {"source_commit": COMMIT, "source_tree": "b" * 40, "version_code": 43,
                "version_name": "0.43-resident-focus", "runs": {"normal": 1, "build": 2, "full": 3},
                "run_attempts": {"normal": 1, "build": 1, "full": 2}}
        self.assertEqual(release.validate_pins(pins), pins)
        for runs in ({"normal": 1, "build": 2, "full": None},
                     {"normal": 1, "build": 2, "full": 2},
                     {"normal": True, "build": 2, "full": 3}):
            with self.subTest(runs=runs), self.assertRaises(ValueError):
                release.validate_pins(dict(pins, runs=runs))

    def test_attempts_require_complete_positive_integer_pins(self):
        pins = release.load(HERE / "release-pins.json")
        self.assertEqual(release.validate_pins(pins), pins)
        for invalid in (None, 0, -1, True, "2", 2.0):
            changed = deepcopy(pins)
            changed["run_attempts"]["full"] = invalid
            with self.subTest(attempt=invalid), self.assertRaisesRegex(ValueError, "attempts are pending or invalid"):
                release.validate_pins(changed)
        changed = deepcopy(pins)
        del changed["run_attempts"]["full"]
        with self.assertRaisesRegex(ValueError, "release attempt roles"):
            release.validate_pins(changed)

    def test_observed_attempt_must_match_the_explicit_pin(self):
        pins = release.validate_pins(release.load(HERE / "release-pins.json"))
        run = {"id": pins["runs"]["full"], "run_attempt": 2}
        release.validate_run_attempt(run, pins)
        for invalid in (1, 3, True, "2", None):
            with self.subTest(observed=invalid), self.assertRaisesRegex(ValueError, "pinned workflow attempt full"):
                release.validate_run_attempt(dict(run, run_attempt=invalid), pins)

    def test_artifact_selection_requires_all_eight_unique_ids(self):
        with tempfile.TemporaryDirectory(prefix="audit-selection-unit-") as folder:
            path = Path(folder) / "selected.tsv"
            labels = [variant+"-"+suffix for variant in ("normal","full")
                      for suffix in ("apk","render","api24","api35")]
            rows = [f"{label}\t{index}" for index,label in enumerate(labels, 1)]
            path.write_text("\n".join(rows)+"\n")
            self.assertEqual(release.artifact_selection(path), dict(zip(labels, range(1,9))))
            for invalid in (rows[:-1], [*rows, rows[0]], [*rows[:-1], labels[-1]+"\t1"]):
                path.write_text("\n".join(invalid)+"\n")
                with self.subTest(rows=invalid), self.assertRaises(ValueError):
                    release.artifact_selection(path)


if __name__ == "__main__":
    unittest.main(verbosity=2)
