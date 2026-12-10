#!/usr/bin/env python3
"""Regression fixtures for retained logs and exact AndroidRuntime ownership."""
import contextlib
import importlib.util
import io
import json
import pathlib
import sys
import tempfile
import time
import unittest
from types import SimpleNamespace
from unittest.mock import patch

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


class MusicLifecycleEvidenceTest(unittest.TestCase):
    def run_music(self, reports, background_pid=b"2135", count=127, mode_fault=None):
        # Exercise the device script and its real log matcher on a host without
        # Pillow, ADB, or timed sleeps. Only the device-facing inputs are faked.
        visual = SimpleNamespace(adb=None, OUT=None, PACKAGE=PACKAGE, set_rotation=None)
        life = SimpleNamespace(nodes=None, text_tap=None, scroll_tap=None, enter_game=lambda **kwargs: None,
                               press=lambda node: tap(node["text"]), rect=lambda n: (0,0,400,600))
        spec = importlib.util.spec_from_file_location(
            "emulator_music", pathlib.Path(__file__).with_name("emulator_music.py"))
        music = importlib.util.module_from_spec(spec)
        with patch.dict(sys.modules, emulator_visual=visual, emulator_life=life):
            spec.loader.exec_module(music)

        raw = []
        settings = {"enabled": "true", "volume": "33"}
        world = {"seed": "2222"}
        elapsed = 0
        home_presses = 0
        pending = iter(())
        picker = False
        scrolled = False
        choices = ("Studio stereo", "Headphones", "Device spatial", "Classic")
        outputs = ("stereo", "headphones", "fallback", "classic")
        labels = ("Studio stereo", "Headphone surround · stereo", "Android spatial · stereo fallback", "Classic stereo")

        def route(mode, position):
            output = "spatial51" if mode_fault == "wrong route" and mode == 2 else outputs[mode]
            event(f"mix mode={mode} output={output} channels=2 rate=48000 rendered={position}")

        def event(message):
            raw.append(row(2135, "BoreMusic", message))

        def report(track, rendered=89088, played=87000, peak=4000):
            event("progress track=%s rendered=%s played=%s peak=%s loops=0" %
                  (track, rendered, played, peak))

        def start_log():
            raw.clear()
            event(f"catalog count={count} archive=74")
            track = settings.get("track", "1")
            event("loaded track=" + track + " name=TEST")
            route(0 if mode_fault == "not restored" else int(settings.get("mixMode",0)), 0)
            report(track)

        def adb(*args):
            nonlocal home_presses, scrolled
            if args[:3] == ("shell", "input", "swipe"):
                scrolled = True
            if args == ("exec-out", "screencap", "-p"):
                return b"picker" if picker else b"player"
            if args == ("shell", "input", "keyevent", "3"):
                home_presses += 1
            if args == ("shell", "pidof", PACKAGE):
                return background_pid if home_presses == 2 else b"2135"
            return b""

        def sleep(seconds):
            nonlocal elapsed
            elapsed += seconds
            values = next(pending, None)
            if values is not None:
                report(count - 1, *values)

        def publish(action):
            nonlocal pending
            for values in reports.get(action, ()):
                report(count - 1, *values)
            pending = iter(reports.get("after " + action, ()))

        def tap(label):
            nonlocal picker, scrolled
            if label == "Sound mode":
                picker, scrolled = True, False
            elif label in choices:
                self.assertTrue(picker)
                picker = False
                mode = choices.index(label)
                settings["mixMode"] = str(mode)
                position = {2:100000,3:200000,1:300000}[mode]
                if mode_fault == "restart":
                    event("loaded track=1 name=TEST")
                report(1, position, position-1000)
                route(mode, 0 if mode_fault == "rewind" else position)
                if mode_fault != "stalled":
                    report(1, position+80000, position+75000)
            elif label == "Music archive":
                settings["track"] = "52"
                report(52)
            elif label == "Toukebox":
                settings["track"] = "1"
            elif label == "Previous":
                new_track = settings["track"] = {"52": "125", "1": "0", "0": str(count - 1), "127": "126"}[settings["track"]]
                if int(new_track)==count-1:
                    settings["winnerV9"]="true"
                else:
                    settings.pop("winnerV9",None)
                event("loaded track=" + new_track + " name=TEST")
                report(new_track)
            elif label == "Next":
                settings["track"] = "127"
                settings["winnerV9"]="true"
                report(127)
            elif label in ("Pause", "Play"):
                settings["enabled"] = "true" if label == "Play" else "false"
            publish(label)

        def rotate(value):
            if value == 1:
                publish("Rotate")
            else:
                publish("Portrait")

        slider = {"text": "RESORT", "content-desc": "Music volume", "bounds": "[0,0][400,100]"}
        def snapshot():
            mode = int(settings.get("mixMode",0))
            if picker:
                return [{"class":"android.widget.ScrollView", "scrollable":"true"}] + [
                    {"text":name,"checked":str(mode==idx).lower()} for idx,name in enumerate(choices)
                    if idx < 3 or scrolled]
            return [slider, {"text":"YOU'RE A WINNER V9"}, {"text":"DUCK & COVER"},
                    {"text":"Sound mode"}, {"text":labels[mode]}, {"text":"Music archive"}, {"text":"Choose track"}]
        capture = SimpleNamespace(text=lambda: process_log("".join(raw), PACKAGE, 2135))
        clock = SimpleNamespace(monotonic=lambda: elapsed, sleep=sleep)
        with tempfile.TemporaryDirectory() as temp:
            out = pathlib.Path(temp)
            with contextlib.redirect_stdout(io.StringIO()), patch.multiple(
                    music, adb=adb, OUT=out, start_music_log=start_log, _music_capture=capture,
                    bind_music_process=lambda pid: None, open_music=lambda: None,
                    prefs={"soundtrack": settings, "world_preview": world}.__getitem__,
                    set_rotation=rotate, text_tap=tap, nodes=snapshot, time=clock):
                music.main()
            self.assertEqual((out/"music-modes.png").read_bytes(), b"picker")
            return json.loads((out/"music-results.json").read_text())

    def test_audio_mode_sequence_and_restore(self):
        reports = {"after Play": [(178176, 10000, 4000)], "after Rotate": [(267264, 98000, 4000)]}
        result = self.run_music(reports)
        self.assertEqual(list(result["modes"]), ["stereo","fallback","classic","headphones"])
        self.assertEqual(result["restored_mode"], "headphones")
        for fault, message in (("wrong route","Missing audio route"), ("rewind","Song rewound"),
                               ("stalled","No non-silent sequencer"), ("restart","restarted the song"),
                               ("not restored","headphones not applied")):
            with self.subTest(fault=fault), self.assertRaisesRegex(AssertionError, message):
                self.run_music(reports, mode_fault=fault)

    def test_play_rejects_progress_retained_from_before_pause(self):
        with self.assertRaisesRegex(AssertionError, "No non-silent sequencer output"):
            self.run_music({"Pause": [(178176, 175000, 3500)],
                            "Rotate": [(267264, 10000, 4000)]})

    def test_rotation_rejects_progress_retained_from_before_confirmation(self):
        with self.assertRaisesRegex(AssertionError, "No non-silent sequencer output"):
            self.run_music({"Play": [(178176, 10000, 4000)],
                            "Rotate": [(267264, 98000, 4000)]})

    def test_watermarks_include_quiet_rows_and_allow_fresh_progress_after_flush(self):
        result = self.run_music({
            "Pause": [(178176, 175000, 3500), (267264, 0, 3500)],
            "Play": [(267264, 10000, 3500)],
            "after Play": [(356352, 20000, 4000)],
            "Rotate": [(445440, 98000, 0)],
            "after Rotate": [(445440, 100000, 4000), (534528, 187000, 4000)],
        })
        self.assertEqual(result["resumed"], [356352, 20000, 4000, 0])
        self.assertEqual(result["rotated"], [534528, 187000, 4000, 0])

    def test_candidate_public_last_and_duck_access(self):
        result = self.run_music({"after Play": [(178176, 10000, 4000)],
                                 "after Rotate": [(267264, 98000, 4000)]}, count=128)
        self.assertEqual(result["public_last_id"], 127)

    def test_background_quiet_requires_the_original_process(self):
        reports = {"after Play": [(178176, 10000, 4000)],
                   "after Rotate": [(267264, 98000, 4000)]}
        with self.assertRaisesRegex(AssertionError, "process.*backgrounded"):
            self.run_music(reports, background_pid=b"3152")


if __name__ == "__main__":
    unittest.main()
