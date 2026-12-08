#!/usr/bin/env python3
"""Replay the API 30 epoch logcat format captured by Android run 48115059628."""
from pathlib import Path
import tempfile
import unittest

from emulator_ai_continuity import events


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


if __name__ == "__main__":
    unittest.main()
