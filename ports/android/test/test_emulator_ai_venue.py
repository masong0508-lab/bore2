#!/usr/bin/env python3
"""Test the evidence checks for the installed debug APK venue cases."""
import hashlib
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
from xml.etree import ElementTree as ET

from emulator_ai_venue import (assert_activity_save, assert_overflow_conversation, assert_overflow_menu,
                               is_ready_tasting, room_control, roster_events, validate_cafe_rosters, verify_package)


CAPTURE = Path(__file__).parent / "fixtures/api30-continuity-pause-logcat.txt"
MARKER = "continuity-pause-998345252165"
PID = 19755
FIRST = [[27394544, 267], [27460081, 249]]
NEXT = FIRST + [[27394542, 214], [27394543, 248]]
# Real seed-1234 occupants from re-creating the cafe roster at 09:06.
BASELINE = [[27394542, 250], [27394543, 232], [27394544, 266], [27460081, 265]]
CAFE = {"player": 209, "landing": -1,
        "ground": {"entry": 263, "walkable": list(range(324)), "walls": [0] * 324,
                   "stations": [[209, 190, 173]]},
        "schedule": {"486": [[27394544, 27394545, 1], [27460081, 27394545, 1]],
                     "546": [[person, 27394545, 1] for person in
                             (27394542, 27394543, 27394544, 27460081, 27525617)]}}


def trace(before="27394544:267,27460081:249", after="27394544:267,27460081:249,27394542:214,27394543:248"):
    # Reuse the recorded API 30 marker, PID, epoch and tag padding. Roster
    # payloads are crafted because this v38 capture predates the roster protocol.
    return CAPTURE.read_text().replace(
        "transit start id=27329001 from=172 to=175 hops=3 path=172,173,174,175",
        "resident roster people=" + before,
    ).replace(
        "transit resumed id=27329001 elapsed=150 cell=172",
        f"{MARKER}-before-seat",
    ).replace(
        "19755 19755 D Bore2AI : " + MARKER + "-before-seat",
        "19863 19863 I Bore2AI : " + MARKER + "-before-seat",
    ).replace("transit arrived id=27329001 to=175", "resident roster people=" + after)


class RosterLogTest(unittest.TestCase):
    def test_api30_padded_and_marker_scoped_rows(self):
        stale = " 1796750965.267 19755 19755 D Bore2AI : resident roster people=1:1"
        nested = "\n".join((stale.replace("Bore2AI", "OtherTag"), stale.replace("19755", "10000"),
                            stale.replace("D Bore2AI : resident roster people=1:1",
                                          f"I Bore2AI : seen {MARKER}-complete"),
                            stale.replace("D Bore2AI : resident roster people=1:1",
                                          f"I Bore2AI : {MARKER}-complete-extra")))
        noisy = trace().replace("resident goal id=27329001 cell=176 service=2", "resident goal dummy\n" + nested)
        rows = roster_events(stale + "\n" + noisy + stale + "\n", MARKER, PID)
        self.assertEqual(rows["before"]["people"], FIRST)
        self.assertEqual(rows["after"]["people"], NEXT)
        self.assertEqual(rows["before"]["device_epoch"], "1796750970.477")
        self.assertEqual(rows["after"]["device_epoch"], "1796750975.068")

    def test_complete_marker_cannot_double_as_start(self):
        without_start = "\n".join(line for line in trace().splitlines() if not line.endswith(": " + MARKER))
        with self.assertRaisesRegex(AssertionError, "markers"):
            roster_events(without_start, MARKER, PID)

    def test_rejects_incomplete_snapshots_and_invented_duplicates(self):
        for row in ("27394544:267,", "27394544:267,27394544:249", "27394544:267,27460081:267",
                    "27394544:267,27460081:249 junk"):
            with self.subTest(row=row), self.assertRaisesRegex(AssertionError, "roster"):
                roster_events(trace(before=row), MARKER, PID)
        with self.assertRaisesRegex(AssertionError, "snapshot"):
            roster_events(trace().replace("resident roster people=27394544:267,27460081:249,27394542:214,27394543:248",
                                          "resident goal skipped"), MARKER, PID)


class CafeEvidenceTest(unittest.TestCase):
    def test_expected_deltas_keep_incumbents(self):
        validate_cafe_rosters(CAFE, FIRST, NEXT)

    def test_captured_recreation_moves_both_incumbents(self):
        with self.assertRaisesRegex(AssertionError, "incumbent"):
            validate_cafe_rosters(CAFE, FIRST, BASELINE)

    def test_rejects_wrong_new_admission_and_blocked_cell(self):
        with self.assertRaisesRegex(AssertionError, "candidates"):
            validate_cafe_rosters(CAFE, FIRST, FIRST + [[999, 214], [27394543, 248]])
        with self.assertRaisesRegex(AssertionError, "unsafe"):
            validate_cafe_rosters(CAFE, FIRST, FIRST + [[27394542, 263], [27394543, 248]])


class OverflowEvidenceTest(unittest.TestCase):
    before = [[28377593, 285], [28443128, 284]]
    after = before + [[28246521, 250], [28312056, 232]]
    capped = [[28377593, 285], [28246521, 267], [28312056, 232], [28312058, 266]]
    cafe = dict(CAFE, x=505, player=227, schedule={"546": [[resident, 28443129, 1] for resident in
                (28246521, 28312056, 28312058, 28377592, 28377593, 28377594, 28377595,
                 28443127, 28443128, 28508663, 28574201)]})

    def test_rejects_actual_capped_reconciliation(self):
        validate_cafe_rosters(self.cafe, self.before, self.after)
        with self.assertRaisesRegex(AssertionError, "incumbent"):
            validate_cafe_rosters(self.cafe, self.before, self.capped)

    def test_overflow_dialog_requires_named_worker_and_walkable_adjacency(self):
        texts = ["Milo West · Active", "Say hello", "Goodbye"]
        state = {"roomFloor": 0, "roomCell": 283, "minute": 546}
        assert_overflow_conversation(self.cafe, texts, state)
        for missing in texts:
            with self.subTest(missing=missing), self.assertRaisesRegex(AssertionError, "dialog"):
                assert_overflow_conversation(self.cafe, [item for item in texts if item != missing], state)
        for changes in ({"roomCell": 227}, {"roomFloor": 1}, {"minute": 576}):
            with self.subTest(changes=changes), self.assertRaises(AssertionError):
                assert_overflow_conversation(self.cafe, texts, dict(state, **changes))
        walls = [0] * 324
        walls[283] = 1
        blocked = dict(self.cafe, ground=dict(self.cafe["ground"], walls=walls))
        with self.assertRaisesRegex(AssertionError, "adjacent"):
            assert_overflow_conversation(blocked, texts, state)

    def test_overflow_menu_has_exact_eight_rows(self):
        names = ["Finn Vale · Messy", "Nova Frost · Neat", "Finn Sage · Cheerful", "Milo Marsh · Goofball",
                 "Milo Stone · Lazy", "Arlo Dale · Music lover", "Arlo Rowan · Cheerful", "Pearl Woods · Romantic"]
        rows = [name + " · relationship 0" for name in names]
        assert_overflow_menu(rows)
        for wrong in (rows[:-1], rows + ["Milo West · Active · relationship 0"], list(reversed(rows))):
            with self.assertRaisesRegex(AssertionError, "menu"):
                assert_overflow_menu(wrong)


class ActivityEvidenceTest(unittest.TestCase):
    def test_tasting_requires_free_guest_explanation(self):
        ready = "Tasting table ($14, 45 min)\n11:00–20:00 · Ready"
        self.assertTrue(is_ready_tasting(ready + "\nGuests free for the whole session may join."))
        self.assertFalse(is_ready_tasting(ready + "\nFree guests in this venue may join."))
        self.assertFalse(is_ready_tasting(ready))

    def setUp(self):
        self.start = dict(minute=732, roomFloor=1, roomCell=125, funds=100, energy=80, fun=35,
                          social=20, food=50, skill4=0, sessions=0, contacts="28377585,40,1,2,730,5",
                          avatarName="Resident", crowdMotion=False)
        self.paid = dict(self.start, minute=777, funds=86, energy=71, fun=53, social=34, food=75,
                         skill4=85, sessions=1, contacts="28377585,43,2,1,777,5")
        self.refusal = dict(self.paid, minute=780, contacts=self.start["contacts"])

    def test_exact_paid_and_refusal_saves(self):
        assert_activity_save(self.start, self.paid, paid=True)
        assert_activity_save(dict(self.start, minute=735), self.refusal, paid=False)

    def test_rejects_baseline_and_partial_attendance(self):
        # Before the venue fix the empty upper floor denied Wes. A finish-only
        # venue check can instead award Bea, who has the lower home key.
        for contacts in (self.start["contacts"], "28312047,3,2,1,777,-1;" + self.start["contacts"],
                         self.paid["contacts"] + ";28312047,3,2,1,777,-1"):
            with self.subTest(contacts=contacts), self.assertRaisesRegex(AssertionError, "contacts"):
                assert_activity_save(self.start, dict(self.paid, contacts=contacts), paid=True)

    def test_rejects_same_block_commuter_and_changed_topic(self):
        with self.assertRaisesRegex(AssertionError, "contacts"):
            assert_activity_save(dict(self.start, minute=735),
                                 dict(self.refusal, contacts="28377585,43,2,1,780,5"), paid=False)
        with self.assertRaisesRegex(AssertionError, "contacts"):
            assert_activity_save(self.start, dict(self.paid, contacts="28377585,43,2,1,777,4"), paid=True)

    def test_requires_full_typed_save(self):
        with self.assertRaisesRegex(AssertionError, "crowdMotion"):
            assert_activity_save(self.start, dict(self.paid, crowdMotion=0), paid=True)
        incomplete = dict(self.paid)
        del incomplete["avatarName"]
        with self.assertRaisesRegex(AssertionError, "avatarName"):
            assert_activity_save(self.start, incomplete, paid=True)


class NativeGateTest(unittest.TestCase):
    def test_duplicate_outdoor_button_is_ignored(self):
        room, outdoor = "[0,460][100,504]", "[0,800][100,844]"
        ns = list(ET.fromstring(f"""<root>
          <node content-desc="Venue cutaway. Tap a floor tile or service station." bounds="[0,50][320,460]"/>
          <node class="android.widget.ScrollView" bounds="[0,460][320,630]">
            <node class="android.widget.Button" text="Meet locals" enabled="true" bounds="{room}"/>
            <node class="android.widget.Button" text="Exit building" enabled="true" bounds="[0,510][100,554]"/>
          </node>
          <node class="android.widget.ScrollView" bounds="[0,630][320,940]">
            <node class="android.widget.Button" text="Meet locals" enabled="true" bounds="{outdoor}"/>
          </node>
        </root>""").iter("node"))

        def bounds(node):
            return tuple(map(int, node.get("bounds").strip("[]").replace("][", ",").split(",")))

        self.assertEqual(room_control(ns, "Meet locals", bounds), (0, 460, 100, 504))
        exit_button = next(n for n in ns if n.get("text") == "Exit building")
        exit_button.set("text", "Downstairs")
        self.assertEqual(room_control(ns, "Meet locals", bounds), (0, 460, 100, 504))
        exit_button.set("text", "Live")
        self.assertIsNone(room_control(ns, "Meet locals", bounds))
        exit_button.set("text", "Exit building")
        next(n for n in ns if n.get("bounds") == room).set("enabled", "false")
        self.assertIsNone(room_control(ns, "Meet locals", bounds))

    def test_provenance_requires_real_match_and_clean_sources(self):
        package, commit = "com.bore2.game", "1" * 40
        base = "/data/app/com.bore2.game/base.apk"
        payload = b"test package"
        digest = hashlib.sha256(payload).hexdigest()
        answers = {("shell", "getprop", "ro.kernel.qemu"): b"1\n",
                   ("shell", "run-as", package, "id"): b"uid=1234",
                   ("shell", "pm", "path", package): f"package:{base}\n".encode(),
                   ("shell", "sha256sum", base): f"{digest}  {base}\n".encode(),
                   ("shell", "getprop", "ro.build.version.sdk"): b"30\n"}
        fixture = {"source_commit": commit, "tested_sources_modified": False, "source_sha256": {}}

        def adb(*command):
            return answers[command]

        with tempfile.TemporaryDirectory() as directory, patch("emulator_ai_venue.git", return_value=commit), \
             patch("emulator_ai_venue.sources_modified", return_value=False) as modified:
            apk = Path(directory) / "BORE2-Android.apk"
            sidecar = apk.with_name("source-commit.txt")
            apk.write_bytes(payload)
            sidecar.write_text(commit)
            result = {}
            verify_package(fixture, result, apk, adb, package)
            self.assertEqual(result["verified_packaged_commit"], commit)
            self.assertEqual(result["installed_apk_sha256"], result["packaged_apk_sha256"])
            modified.return_value = True
            with self.assertRaisesRegex(AssertionError, "tree differs"):
                verify_package(fixture, {}, apk, adb, package)
            sidecar.write_text("2" * 40)
            with self.assertRaisesRegex(AssertionError, "commit mismatch"):
                verify_package(fixture, {}, apk, adb, package)
            apk.write_bytes(b"different package")
            with self.assertRaisesRegex(AssertionError, "APK mismatch"):
                verify_package(fixture, {}, apk, adb, package)
            with self.assertRaisesRegex(RuntimeError, "require an emulator"):
                verify_package(fixture, {}, apk, lambda *_: b"0", package)


if __name__ == "__main__":
    unittest.main()
