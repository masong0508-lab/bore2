#!/usr/bin/env python3
"""Check strict player trace parsing and exactly-once save expectations."""
import copy
import unittest

from emulator_player_continuity import (completed_route, desk_start, expected_hobby, paused_route,
                                        player_events, tap_desk_then_music)


MARKER = "player-continuity-test"
TRACE = """  100.000  100  100 D Bore2AI: player-continuity-test
  100.010  100  100 D Bore2AI: player start action=2 cell=170 segment=0 steps=6 elapsed=0
  100.192  100  100 D Bore2AI: player paused action=2 cell=171 segment=1 steps=6 elapsed=37
  103.192  100  100 D Bore2AI: player resumed action=2 cell=171 segment=1 steps=6 elapsed=37
  103.890  100  100 D Bore2AI: player arrived action=2 cell=176 segment=6 steps=6 elapsed=0
  104.000  100  100 D Bore2AI: player-continuity-test-complete
"""


class PlayerTraceTest(unittest.TestCase):
    def test_desk_fixture_uses_real_clear_tile_far_from_both_targets(self):
        f = dict(stations=[[], [], [-1, 195, 176, -1]], walkable=[170, 176, 195, 277, 296, 297],
                 entry=277, stairs=296)
        self.assertEqual(desk_start(f), (297, 12))
        f["walkable"].remove(297)
        with self.assertRaisesRegex(AssertionError, "insufficient travel time"):
            desk_start(f)

    def test_both_real_taps_use_one_ordered_shell_command(self):
        commands = []
        tap_desk_then_music(lambda *args: commands.append(args), (261, 461), (281, 46))
        self.assertEqual(commands, [("shell", "input tap 261 461 && input tap 281 46")])

    def test_complete_pause_with_frame_quantization(self):
        events = player_events(TRACE, MARKER)
        self.assertEqual([row["event"] for row in events], ["start", "paused", "resumed", "arrived"])
        self.assertEqual(paused_route(events[:2], 170), (182, 688))
        self.assertEqual(completed_route(events, 170, [176]), {
            "active_before_pause_ms": 182, "remaining_active_ms": 688,
            "observed_start_to_pause_ms": 182, "observed_resume_to_arrival_ms": 698})

    def test_unpadded_epoch_and_no_foreign_records(self):
        current = player_events(TRACE, MARKER)
        self.assertEqual(player_events("\n".join(line.lstrip() for line in TRACE.splitlines()), MARKER), current)
        arrival = next(line for line in TRACE.splitlines() if "player arrived" in line)
        noise = "invalid: " + arrival + "\n" + arrival.replace("player arrived", "other arrived") + "\n"
        noisy = arrival + "\n" + TRACE.replace(arrival, noise + arrival) + arrival
        self.assertEqual(player_events(noisy, MARKER), current)

    def test_missing_marker_or_pause_and_duplicate_arrival_fail(self):
        with self.assertRaisesRegex(AssertionError, "missing player trace marker"):
            player_events(TRACE, "different-marker")
        rows = player_events(TRACE, MARKER)
        for invalid in (rows[1:], [rows[0], *rows[2:]], [*rows, rows[-1]], rows[:-1]):
            with self.subTest(invalid=invalid), self.assertRaises(AssertionError):
                completed_route(invalid, 170, [176])

    def test_wrong_resume_cell_elapsed_action_or_length_fail(self):
        rows = player_events(TRACE, MARKER)
        for key in ("action", "cell", "segment", "steps", "elapsed"):
            changed = copy.deepcopy(rows);changed[2][key] += 1
            with self.subTest(field=key), self.assertRaises(AssertionError):
                completed_route(changed, 170, [176])

    def test_pause_can_follow_a_delayed_active_frame(self):
        rows = player_events(TRACE, MARKER)
        rows[1].update(device_epoch=100.362, elapsed=207)
        rows[2].update(device_epoch=103.362, elapsed=207)
        timing = completed_route(rows, 170, [176])
        self.assertEqual(timing["active_before_pause_ms"], 352)
        self.assertEqual(timing["remaining_active_ms"], 518)

    def test_early_action_wrong_station_or_not_suspended_fail(self):
        rows = player_events(TRACE, MARKER)
        changed = copy.deepcopy(rows);changed[3]["device_epoch"] = changed[2]["device_epoch"] + .4
        with self.assertRaises(AssertionError):
            completed_route(changed, 170, [176])
        with self.assertRaises(AssertionError):
            completed_route(rows, 170, [175])
        with self.assertRaises(AssertionError):
            paused_route(rows[:1], 170)
        changed = copy.deepcopy(rows);changed[1].update(segment=5, elapsed=145)
        with self.assertRaisesRegex(AssertionError, "interrupt a live route"):
            paused_route(changed[:2], 170)


class HobbySaveTest(unittest.TestCase):
    def test_complete_save_preserves_unrelated_fields(self):
        before = {"minute": 600, "roommate": -1, "energy": 100, "food": 35, "fun": 70,
                  "social": 70, "skill3": 17, "roomCell": 170, "funds": 317, "homeDirt": 6,
                  "homeCare": "stable home condition", "contacts": "", "other": "preserved"}
        expected = dict(before, minute=660, energy=92, food=32, fun=95, skill3=37, roomCell=176)
        self.assertEqual(expected_hobby(before, 176), expected)
        self.assertEqual(before["minute"], 600)
        with self.assertRaises(AssertionError):
            expected_hobby(dict(before, minute=480), 176)
        with self.assertRaises(AssertionError):
            expected_hobby(dict(before, roommate=123), 176)


if __name__ == "__main__":
    unittest.main()
