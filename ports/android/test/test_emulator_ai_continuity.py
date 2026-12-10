#!/usr/bin/env python3
"""Replay the API 30 epoch logcat format captured by Android run 48115059628."""
from pathlib import Path
import tempfile
import unittest

from emulator_ai_continuity import events, queue_tap_plan


CAPTURE = Path(__file__).parent / "fixtures/api30-continuity-pause-logcat.txt"
MARKER = "continuity-pause-998345252165"
MEMBER = 27329001
EXPECTED = [
    {"device_epoch": 1796750970.477, "event": "start", "data": "from=172 to=175 hops=3 path=172,173,174,175"},
    {"device_epoch": 1796750970.627, "event": "paused", "data": "elapsed=150 cell=172"},
    {"device_epoch": 1796750974.255, "event": "resumed", "data": "elapsed=150 cell=172"},
    {"device_epoch": 1796750975.068, "event": "arrived", "data": "to=175"},
]


class ContinuityLogTest(unittest.TestCase):
    def parse(self, trace):
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory)
            (output / "continuity-pause-logcat.txt").write_text(trace)
            return events(output, "pause", MEMBER, MARKER)

    def test_captured_api30_epoch_output(self):
        self.assertEqual(self.parse(CAPTURE.read_text()), EXPECTED)

    def test_epoch_output_without_padding(self):
        trace = "\n".join(line.lstrip(" \t") for line in CAPTURE.read_text().splitlines())
        self.assertEqual(self.parse(trace), EXPECTED)

    def test_stale_foreign_and_malformed_lines(self):
        trace = CAPTURE.read_text()
        arrival = next(line for line in trace.splitlines() if "transit arrived" in line)
        extra = "\n".join([arrival.replace("id=27329001", "id=273290010"), "invalid: " + arrival])
        trace = arrival + "\n" + trace.replace(arrival, extra + "\n" + arrival) + arrival + "\n"
        self.assertEqual(self.parse(trace), EXPECTED)


class QueueTapPlanTest(unittest.TestCase):
    def test_actual_touch_and_dialog_have_different_latency(self):
        # Run 48120371692. Using the 458 ms dialog focus time gave an early
        # injection at 182 ms. The queued floor touch actually arrived at 297 ms.
        path = [172, 173, 174, 175]
        previous_send = 640 - 458
        self.assertEqual(previous_send, 182)
        plan = queue_tap_plan(path, previous_send, 297, observed_ms=315)
        self.assertEqual(plan["input_offset_ms"], 115)
        self.assertEqual(plan["tapped_cell"], 174)
        self.assertEqual(plan["expected_painted_window_ms"], [560, 800])
        self.assertEqual(plan["planned_send_ms"], 565)
        self.assertEqual(plan["planned_send_ms"] + plan["input_offset_ms"], 680)

    def test_earlier_calibration_and_different_start(self):
        plan = queue_tap_plan([191, 173, 174, 175], 4, 119, observed_ms=140)
        self.assertEqual((plan["tapped_cell"], plan["planned_send_ms"]), (174, 565))
        shorter = queue_tap_plan([10, 11, 12], 5, 115, observed_ms=130)
        self.assertEqual((shorter["tapped_cell"], shorter["planned_send_ms"]), (11, 250))

    def test_action_cannot_fit_or_calibration_is_inconsistent(self):
        with self.assertRaisesRegex(AssertionError, "no time"):
            queue_tap_plan([172, 173, 174, 175], 4, 119, observed_ms=685)
        with self.assertRaisesRegex(AssertionError, "calibration"):
            queue_tap_plan([172, 173, 174, 175], 250, 119, observed_ms=260)

    def test_late_observation_can_still_hit_the_visible_waypoint(self):
        # Full-bank run 48639829959 observed calibration 21 ms after the
        # midpoint send time, with 99 ms left before the waypoint changed.
        plan = queue_tap_plan([172, 173, 174, 175], 4, 147, observed_ms=558)
        self.assertEqual(plan["tapped_cell"], 174)
        self.assertEqual(plan["planned_send_ms"], 558)


if __name__ == "__main__":
    unittest.main()
