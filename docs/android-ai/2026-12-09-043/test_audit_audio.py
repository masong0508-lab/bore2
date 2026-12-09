#!/usr/bin/env python3
"""Narrow regression for the real API 35 delayed-focus trace and invalid variants."""
from copy import deepcopy
import importlib.util
from pathlib import Path
import sys
import unittest

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("release43_audit", HERE / "audit-release.py")
audit = importlib.util.module_from_spec(spec)
spec.loader.exec_module(audit)
sys.path.insert(0, str(audit.REPO / "ports/android/test"))
TRACE = HERE.with_name("2026-12-09-042") / "audio-trace/full-api35"
MUSIC = (TRACE / "compat-music-logcat.txt").read_text()
BACKGROUND = (TRACE / "background-music-scoped.txt").read_text()
RESULT = audit.load(TRACE / "compat-results.json")


class DelayedFocusTrace(unittest.TestCase):
    def check_trace(self, music=MUSIC, result=RESULT, background=BACKGROUND):
        return audit.audit_audio_trace(music, result, background)

    def test_retained_real_trace(self):
        from emulator_log import process_log
        self.assertEqual(MUSIC, process_log((TRACE / "music-raw-1.log").read_text(),
                                           "com.bore2.game", RESULT["pid"]))
        result = self.check_trace()
        self.assertEqual(["foreground-delay", "resume"], result["focus_grant_sources"])
        self.assertEqual([3, 0], result["foreground_retry_attempts"])
        self.assertEqual(5, result["denied_focus_requests"])
        self.assertEqual(5.5, result["audio_quiet_seconds"])

    def test_missing_startup_grant_rejected(self):
        music = MUSIC.replace("source=foreground-delay result=1", "source=foreground-delay result=0")
        with self.assertRaisesRegex(ValueError, "one actual focus grant"):
            self.check_trace(music)

    def test_missing_resume_grant_rejected(self):
        music = MUSIC.replace("source=resume result=1", "source=resume result=0")
        with self.assertRaisesRegex(ValueError, "one actual focus grant"):
            self.check_trace(music)

    def test_ungranted_audio_progress_rejected(self):
        early = "12-09 20:03:43.800  1883  1997 I BoreMusic: progress track=1 rendered=1 played=1 peak=1 loops=0\n"
        with self.assertRaisesRegex(ValueError, "audio progressed before startup focus"):
            self.check_trace(early + MUSIC)

    def test_unknown_grant_source_rejected(self):
        music = MUSIC.replace("source=foreground-delay result=1", "source=unknown result=1")
        with self.assertRaisesRegex(ValueError, "unexpected foreground grant source"):
            self.check_trace(music)

    def test_fourth_retry_rejected(self):
        extra = "12-09 20:03:43.896  1883  1883 I BoreMusic: focus request source=foreground-delay result=0\n"
        music = MUSIC.replace("12-09 20:03:43.897", extra + "12-09 20:03:43.897")
        with self.assertRaisesRegex(ValueError, "retry budget exceeded"):
            self.check_trace(music)

    def test_duplicate_score_load_rejected(self):
        loaded = next(line for line in MUSIC.splitlines() if "loaded track=1 name=" in line)
        with self.assertRaisesRegex(ValueError, "score load count"):
            self.check_trace(MUSIC + loaded + "\n")

    def test_altered_recorded_progress_rejected(self):
        result = deepcopy(RESULT)
        result["resumed_progress"][0][0] += 1
        with self.assertRaisesRegex(ValueError, "resumed AudioTrack evidence"):
            self.check_trace(result=result)

    def test_short_background_window_rejected(self):
        music = MUSIC.replace("20:04:03.467", "20:03:59.000")
        with self.assertRaisesRegex(ValueError, "background trace too short"):
            self.check_trace(music)


if __name__ == "__main__":
    unittest.main(verbosity=2)
