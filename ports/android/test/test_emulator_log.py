#!/usr/bin/env python3
"""Regression fixtures for retained logs and exact AndroidRuntime ownership."""
import pathlib
import sys
import tempfile
import time
import unittest

from emulator_log import LiveLog, process_log

PACKAGE = "com.bore2.game"


def row(pid, tag, message, tick=0):
    return "11-29 04:38:%02d.000 %5d %5d I %-14s: %s\n" % (tick, pid, pid+1, tag, message)


def crash(pid, package, label, tick=1):
    return (row(pid, "AndroidRuntime", "FATAL EXCEPTION: "+label, tick) +
            row(pid, "AndroidRuntime", "Process: %s, PID: %d" % (package, pid), tick) +
            row(pid, "AndroidRuntime", "java.lang.IllegalStateException: "+label, tick))


class ProcessLogTest(unittest.TestCase):
    def test_foreign_runtime_crash_does_not_fail_game(self):
        own = row(2135, "BoreMusic", "loaded track=1 name=EARTH")
        foreign = crash(3355, "com.google.android.apps.messaging", "messaging")
        foreign += row(3355, "AndroidRuntime", "at com.bore2.game.mentioned.in.other.stack()")
        text = process_log(own+foreign, PACKAGE, 2135)
        self.assertIn("loaded track=1 name=EARTH", text)
        self.assertNotIn("FATAL EXCEPTION", text)
        self.assertNotIn("messaging", text)

    def test_real_game_crash_and_secondary_process_are_retained(self):
        for owner in (PACKAGE, PACKAGE+":worker"):
            with self.subTest(owner=owner):
                text = process_log(crash(2135, owner, "game"), PACKAGE, None)
                self.assertIn("FATAL EXCEPTION: game", text)
                self.assertIn("java.lang.IllegalStateException: game", text)

    def test_lookalike_package_is_not_the_game(self):
        text = process_log(crash(3355, PACKAGE+".other", "foreign"), PACKAGE, 2135)
        self.assertNotIn("FATAL EXCEPTION", text)

    def test_interleaved_crashes_keep_their_header_pid(self):
        raw = (row(2135, "AndroidRuntime", "FATAL EXCEPTION: game") +
               row(3355, "AndroidRuntime", "FATAL EXCEPTION: foreign") +
               row(3355, "AndroidRuntime", "Process: com.other, PID: 3355") +
               row(2135, "AndroidRuntime", "Process: com.bore2.game, PID: 2135") +
               row(3355, "AndroidRuntime", "foreign stack") +
               row(2135, "AndroidRuntime", "game stack"))
        text = process_log(raw, PACKAGE, 2135)
        self.assertIn("FATAL EXCEPTION: game", text)
        self.assertIn("game stack", text)
        self.assertNotIn("foreign", text)

    def test_pid_reuse_does_not_relabel_an_earlier_crash(self):
        raw = crash(2135, PACKAGE, "game", 1)+crash(2135, "com.other", "foreign", 2)
        text = process_log(raw, PACKAGE, 2135)
        self.assertEqual(text.count("FATAL EXCEPTION"), 1)
        self.assertIn("game", text)
        self.assertNotIn("foreign", text)

    def test_only_bound_process_supplies_music_and_renderer_rows(self):
        raw = (row(2135, "BoreMusic", "loaded track=1 name=EARTH") +
               row(1111, "BoreMusic", "loaded track=1 name=OLD PROCESS") +
               row(2135, "BoreRenderer", "3D renderer unavailable"))
        text = process_log(raw, PACKAGE, 2135)
        self.assertEqual(text.count("loaded track=1 name="), 1)
        self.assertNotIn("OLD PROCESS", text)
        self.assertIn("3D renderer unavailable", text)

    def test_incomplete_last_line_is_not_counted_as_an_event(self):
        text = process_log(row(2135, "BoreMusic", "loaded track=1 name=EARTH").rstrip("\n"), PACKAGE, 2135)
        self.assertEqual(text, "")


class LiveLogTest(unittest.TestCase):
    def wait_for(self, condition):
        deadline = time.monotonic()+3
        while not condition():
            self.assertLess(time.monotonic(), deadline, "fixture stream did not produce its data")
            time.sleep(.01)

    def capture(self, folder, name, first, second=""):
        signal = folder/(name+"-continue")
        script = ("import pathlib,sys,time\n"+
                  "sys.stdout.write(%r);sys.stdout.flush()\n" % first +
                  "signal=pathlib.Path(%r)\n" % str(signal) +
                  "while not signal.exists():time.sleep(.01)\n"+
                  "sys.stdout.write(%r);sys.stdout.flush()\n" % second +
                  "time.sleep(20)\n")
        capture = LiveLog(folder/(name+".log"), PACKAGE, [sys.executable, "-u", "-c", script]).start()
        self.addCleanup(capture.close)
        return capture, signal

    def test_retention_starts_before_bind_and_survives_ring_rollover(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = pathlib.Path(tmp)
            first = row(2135, "BoreMusic", "catalog count=127 archive=74")+row(2135, "BoreMusic", "loaded track=1 name=EARTH")
            later = "".join(row(2135, "BoreMusic", "progress track=1 rendered=%d played=%d peak=5 loops=0" % (i, i), i % 60) for i in range(1, 101))
            capture, signal = self.capture(folder, "retained", first, later)
            # No consumer read/bind occurs until after later traffic that can
            # evict the startup rows from Android's bounded device log ring.
            signal.touch()
            self.wait_for(lambda: "rendered=100 " in capture.path.read_text())
            capture.bind(2135)
            text = capture.text()
            self.assertIn("catalog count=127 archive=74", text)
            self.assertEqual(text.count("loaded track=1 name="), 1)
            self.assertEqual(text.count("progress track="), 100)
            capture.close()
            self.assertEqual(capture.text(), text)
            self.assertEqual(capture.path.read_text(), first+later)

    def test_overlapping_reads_do_not_double_count_and_keep_new_progress(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = pathlib.Path(tmp)
            first = row(2135, "BoreMusic", "loaded track=1 name=EARTH")
            later = row(2135, "BoreMusic", "progress track=1 rendered=89088 played=87000 peak=8 loops=0", 2)
            capture, signal = self.capture(folder, "overlap", first, later)
            self.wait_for(lambda: first in capture.path.read_text())
            capture.bind(2135)
            initial = capture.text()
            self.assertEqual(capture.text(), initial)
            signal.touch()
            self.wait_for(lambda: later in capture.path.read_text())
            updated = capture.text()
            self.assertEqual(updated.count("loaded track=1 name="), 1)
            self.assertEqual(updated.count("progress track="), 1)
            self.assertNotEqual(initial, updated)
            self.assertEqual(capture.text(), updated)
            capture.close()

    def test_two_real_identical_events_are_not_deduplicated(self):
        raw = row(2135, "BoreMusic", "loaded track=1 name=EARTH")
        self.assertEqual(process_log(raw+raw, PACKAGE, 2135).count("loaded track=1 name="), 2)

    def test_cold_start_uses_a_new_stream_without_erasing_prior_raw_evidence(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = pathlib.Path(tmp)
            old_row = row(2135, "BoreMusic", "loaded track=126 name=OLD")
            old, _ = self.capture(folder, "old", old_row)
            self.wait_for(lambda: old_row in old.path.read_text());old.bind(2135);old.close()
            new_row = row(3152, "BoreMusic", "loaded track=1 name=NEW")
            new, _ = self.capture(folder, "new", new_row)
            self.wait_for(lambda: new_row in new.path.read_text());new.bind(3152)
            self.assertNotIn("name=OLD", new.text())
            self.assertEqual(new.text().count("loaded track=1 name=NEW"), 1)
            self.assertEqual(old.path.read_text(), old_row)
            new.close()

    def test_unexpected_producer_exit_cannot_look_like_paused_audio(self):
        with tempfile.TemporaryDirectory() as tmp:
            capture = LiveLog(pathlib.Path(tmp)/"exited.log", PACKAGE,
                              [sys.executable, "-c", "import sys;sys.exit(7)"]).start()
            self.addCleanup(capture.close)
            capture.bind(2135)
            self.wait_for(lambda: capture.process.poll() is not None)
            with self.assertRaisesRegex(RuntimeError, "logcat.*exited.*7"):
                capture.text()
            capture.close()


if __name__ == "__main__":
    unittest.main()
