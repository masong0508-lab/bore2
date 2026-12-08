#!/usr/bin/env python3
"""Host regressions for compatibility smoke-test evidence and rejection gates."""
import os
import struct
import subprocess
import tempfile
import unittest

os.environ.setdefault("BORE_VISUAL_DIR", tempfile.mkdtemp(prefix="bore-compat-test-"))
from emulator_compat import platform_info, pid_from_ps, require_advance, require_paused
import emulator_compat


UI_DUMP = ["adb", "shell", "uiautomator", "dump", "/sdcard/bore-ui.xml"]
UI_CONNECTION_ERROR = b"java.lang.RuntimeException: Error while connecting UiAutomation\n"
# API 24 emits this block to the existing raw logcat capture, while adb can
# receive only "Killed". These rows reproduce job 147083865115's failure.
UI_CONNECTION_LOG = "".join(
    "12-08 00:01:55.467  3824  3824 E AndroidRuntime: " + message + "\n"
    for message in (
        UI_CONNECTION_ERROR.decode().strip(),
        "\tat com.android.commands.uiautomator.DumpCommand.run(DumpCommand.java:74)",
        "\tat com.android.commands.uiautomator.Launcher.main(Launcher.java:83)",
    ))


class CompatibilityEvidenceTest(unittest.TestCase):
    def test_ui_connection_failure_restarts_the_whole_stability_interval(self):
        clock = [0.0]
        failed = [False]
        box = (0, 24, 320, 379)
        def read_view():
            if clock[0] >= 2 and not failed[0]:
                failed[0] = True
                clock[0] += 5  # The observed API 24 UiAutomation connection wait.
                raise subprocess.CalledProcessError(137, UI_DUMP, stderr=UI_CONNECTION_ERROR)
            return box, b"current tree"
        def pause(seconds):
            clock[0] += seconds
        self.assertEqual(emulator_compat.stable_view(
            read_view, now=lambda: clock[0], pause=pause), (box, b"current tree"))
        self.assertTrue(failed[0])
        self.assertGreaterEqual(clock[0], 10.25)
        self.assertLess(clock[0], 20)

    def test_fresh_ui_connection_log_records_the_failed_observation(self):
        clock, raw, failures = [0.0], ["older diagnostic\n"], []
        box = (0, 24, 320, 379)
        def read_view():
            if clock[0] >= 2 and not failures:
                clock[0] += 5
                raw[0] += UI_CONNECTION_LOG
                raise subprocess.CalledProcessError(137, UI_DUMP,
                                                    output=b"", stderr=b"Killed\n")
            return box, b"current tree"
        def pause(seconds):
            clock[0] += seconds
        self.assertEqual(emulator_compat.stable_view(
            read_view, now=lambda: clock[0], pause=pause,
            read_log=lambda: raw[0], on_error=failures.append), (box, b"current tree"))
        self.assertEqual(len(failures), 1)
        self.assertEqual(failures[0]["ui_automation_log"], UI_CONNECTION_LOG)
        self.assertEqual(failures[0]["stderr"], "Killed\n")
        self.assertGreaterEqual(clock[0], 10.25)

    def test_only_exact_ui_dump_connection_failure_is_recoverable(self):
        for code, command, output, stderr, before, after in (
            (137, UI_DUMP, b"", b"Killed\n", "", ""),
            (137, UI_DUMP, b"", b"Killed\n", UI_CONNECTION_LOG, UI_CONNECTION_LOG),
            (137, UI_DUMP, b"", b"Killed\n", "lost prefix\n", UI_CONNECTION_LOG),
            (137, UI_DUMP, b"", b"Killed\n", "", UI_CONNECTION_LOG.replace(
                "3824  3824 E AndroidRuntime: \tat", "4567  4567 E AndroidRuntime: \tat")),
            (137, UI_DUMP, b"", b"Killed\n", "", UI_CONNECTION_LOG.replace(
                "com.android.commands.uiautomator.Launcher", "com.bore2.game.MainActivity")),
            (137, ["adb", "shell", "input", "tap", "10", "20"],
             b"", UI_CONNECTION_ERROR, "", UI_CONNECTION_LOG),
            (1, UI_DUMP, b"", UI_CONNECTION_ERROR, "", UI_CONNECTION_LOG),
            (137, UI_DUMP, b"", b"java.lang.OutOfMemoryError\n", "", ""),
        ):
            with self.subTest(command=command, code=code, log=after):
                error = subprocess.CalledProcessError(code, command, output=output, stderr=stderr)
                self.assertIsNone(emulator_compat.ui_dump_connection_failure(error, before, after))
                def read_view():
                    raise error
                with self.assertRaises(subprocess.CalledProcessError) as raised:
                    emulator_compat.stable_view(read_view)
                self.assertIs(raised.exception, error)
        # The same diagnostic can be delivered by either adb stream.
        self.assertIsNotNone(emulator_compat.ui_dump_connection_failure(
            subprocess.CalledProcessError(137, UI_DUMP, output=UI_CONNECTION_ERROR)))

    def test_persistent_ui_connection_failure_still_exhausts_the_deadline(self):
        clock, failures = [0.0], []
        def read_view():
            clock[0] += 5
            raise subprocess.CalledProcessError(137, UI_DUMP, stderr=UI_CONNECTION_ERROR)
        def pause(seconds):
            clock[0] += seconds
        with self.assertRaisesRegex(AssertionError, "viewport did not settle"):
            emulator_compat.stable_view(read_view, now=lambda: clock[0], pause=pause,
                                       on_error=failures.append)
        self.assertEqual(len(failures), 4)
        self.assertEqual(clock[0], 20.75)

    def test_late_successful_ui_read_cannot_satisfy_stability(self):
        clock = [0.0]
        def read_view():
            if clock[0] >= 2:
                clock[0] = 20.0
            return (0, 24, 320, 379), b"late tree"
        def pause(seconds):
            clock[0] += seconds
        with self.assertRaisesRegex(AssertionError, "viewport did not settle"):
            emulator_compat.stable_view(read_view, now=lambda: clock[0], pause=pause)
        self.assertEqual(clock[0], 20.0)

    def test_unrelated_view_error_is_not_retried(self):
        for error in (AssertionError("game renderer unavailable"),
                      subprocess.TimeoutExpired(UI_DUMP, 45), OSError("adb missing")):
            with self.subTest(error=error):
                def read_view():
                    raise error
                with self.assertRaises(type(error)) as raised:
                    emulator_compat.stable_view(read_view)
                self.assertIs(raised.exception, error)

    def test_initial_orbit_baseline_waits_for_navigation_insets(self):
        clock = [0.0]
        initial, settled = (0, 24, 320, 393), (0, 24, 320, 379)
        def read_view():
            return (initial if clock[0] < 2 else settled), str(clock[0])
        def pause(seconds):
            clock[0] += seconds
        box, xml = emulator_compat.stable_view(read_view, now=lambda: clock[0], pause=pause)
        self.assertEqual(box, settled)
        self.assertGreaterEqual(clock[0], 5.0)
        self.assertEqual(xml, str(clock[0]))

    def test_stability_requires_the_whole_viewport_bounds(self):
        clock = [0.0]
        initial, moved = (0, 24, 320, 379), (0, 48, 320, 403)
        def read_view():
            return (initial if clock[0] < 2 else moved), b"current tree"
        def pause(seconds):
            clock[0] += seconds
        box, _ = emulator_compat.stable_view(read_view, now=lambda: clock[0], pause=pause)
        self.assertEqual(box, moved)
        self.assertGreaterEqual(clock[0], 5.0)

    def test_unstable_viewport_fails_with_a_bounded_wait(self):
        clock = [0.0]
        def read_view():
            return (0, 24, 320, 379 + int(clock[0] * 4) % 2), b"changing tree"
        def pause(seconds):
            clock[0] += seconds
        with self.assertRaisesRegex(AssertionError, "viewport did not settle"):
            emulator_compat.stable_view(read_view, now=lambda: clock[0], pause=pause,
                                       timeout_seconds=8)
        self.assertLessEqual(clock[0], 8.25)

    def test_lost_ready_view_resets_the_settling_interval(self):
        clock = [0.0]
        def read_view():
            return None if 1 <= clock[0] < 2 else ((0, 24, 320, 379), b"ready tree")
        def pause(seconds):
            clock[0] += seconds
        emulator_compat.stable_view(read_view, now=lambda: clock[0], pause=pause)
        self.assertGreaterEqual(clock[0], 5.0)

    def test_old_and_new_focus_platforms(self):
        old = platform_info("24\n", "4096\n", "x86_64", "24", "4096")
        new = platform_info("35", "16384", "x86_64", "35", "16384")
        self.assertEqual(old["audio_focus_api"], "legacy")
        self.assertFalse(old["runtime_16kb_pages"])
        self.assertEqual(new["audio_focus_api"], "AudioFocusRequest")
        self.assertTrue(new["runtime_16kb_pages"])
        self.assertEqual(new["page_size_bytes"], 16384)

    def test_measured_platform_must_match_expected(self):
        for api, page, expected_api, expected_page in (
            ("30", "4096", "24", "4096"),
            ("35", "4096", "35", "16384"),
            ("24", "4096", "35", "4096"),
        ):
            with self.subTest(api=api, page=page), self.assertRaises(AssertionError):
                platform_info(api, page, "x86_64", expected_api, expected_page)

    def test_page_size_is_measured_without_an_assumed_value(self):
        for page in ("", "getconf: not found", "0", "12345", "-4096"):
            with self.subTest(page=page), self.assertRaises((ValueError, AssertionError)):
                platform_info("35", page, "x86_64")

    def test_auxv_measures_both_process_word_sizes(self):
        for abi, fmt, page in (("x86", "<II", 4096), ("x86_64", "<QQ", 16384)):
            data = b"".join(struct.pack(fmt, *entry) for entry in ((3, 0x1234), (6, page), (0, 0)))
            with self.subTest(abi=abi):
                self.assertEqual(emulator_compat.page_size_from_auxv(data, abi), page)

    def test_auxv_rejects_incomplete_or_ambiguous_data(self):
        fixtures = (
            b"", b"\0", struct.pack("<QQ", 0, 0),
            struct.pack("<QQ", 6, 4096),
            struct.pack("<6Q", 6, 4096, 6, 4096, 0, 0),
            struct.pack("<4Q", 6, 12345, 0, 0),
            struct.pack("<6Q", 6, 4096, 0, 0, 7, 9),
        )
        for data in fixtures:
            with self.subTest(data=data.hex()), self.assertRaises(AssertionError):
                emulator_compat.page_size_from_auxv(data, "x86_64")
        with self.assertRaises(AssertionError):
            emulator_compat.page_size_from_auxv(struct.pack("<4Q", 6, 4096, 0, 0), "unknown")

    def test_page_measurement_prefers_getconf(self):
        calls = []
        def adb(*args):
            calls.append(args)
            return b"16384\n"
        measured = emulator_compat.measure_page_size(adb, "x86_64")
        self.assertEqual(measured["page_size_raw"], "16384")
        self.assertEqual(measured["page_size_source"], "getconf PAGE_SIZE")
        self.assertEqual(calls, [("shell", "getconf", "PAGE_SIZE")])

    def test_missing_getconf_uses_measured_kernel_auxv(self):
        calls = []
        data = struct.pack("<6Q", 3, 0x1234, 6, 4096, 0, 0)
        def adb(*args):
            calls.append(args)
            if args[0] == "shell":
                raise subprocess.CalledProcessError(127, args, output=b"getconf: not found")
            return data
        measured = emulator_compat.measure_page_size(adb, "x86_64")
        self.assertEqual(measured["page_size_raw"], "4096")
        self.assertEqual(measured["page_size_source"], "AT_PAGESZ in /proc/self/auxv")
        self.assertEqual(bytes.fromhex(measured["auxv_hex"]), data)
        self.assertIn("127", measured["getconf_error"])
        self.assertEqual(calls[-1], ("exec-out", "cat", "/proc/self/auxv"))
        with self.assertRaises(AssertionError):
            platform_info("35", measured["page_size_raw"], "x86_64", "35", "16384")

    def test_missing_getconf_never_substitutes_a_page_size(self):
        def adb(*args):
            if args[0] == "shell":
                raise subprocess.CalledProcessError(127, args)
            return struct.pack("<QQ", 0, 0)
        with self.assertRaises(AssertionError):
            emulator_compat.measure_page_size(adb, "x86_64")

    def test_audio_requires_actual_playback_head_movement(self):
        before = (89088, 87000, 4000, 0)
        require_advance(before, (178176, 175000, 3500, 0))
        for after in ((178176, 87000, 3500, 0), (178176, 0, 3500, 0),
                      (89088, 175000, 3500, 0), (178176, 175000, 0, 0)):
            with self.subTest(after=after), self.assertRaises(AssertionError):
                require_advance(before, after)

    def test_resumed_head_can_reset_before_new_advancing_pair(self):
        # AudioTrack.flush resets its head; comparison must stay within a
        # foreground epoch, while rendered frames continue from the same song.
        require_advance((356352, 80000, 2500, 0), (445440, 168000, 3000, 0))

    def test_background_rejects_an_extra_progress_report(self):
        row = "I BoreMusic: progress track=1 rendered=89088 played=87000 peak=4000 loops=0\n"
        require_paused(row, row + "unrelated diagnostic\n")
        with self.assertRaises(AssertionError):
            require_paused(row, row + row.replace("89088", "178176"))

    def test_only_bore_runtime_fatals_fail_audio_or_renderer_checks(self):
        from emulator_log import process_log, require_healthy_app

        own_pid = 2135
        runtime = "11-29 04:38:00.000 3355 3356 E AndroidRuntime: "
        other = runtime + "FATAL EXCEPTION: ReferenceQueueDaemon\n"
        other += runtime + "Process: com.google.android.apps.messaging, PID: 3355\n"
        require_healthy_app(process_log(other, "com.bore2.game", own_pid))
        for fatal in (
            other.replace("com.google.android.apps.messaging", "com.bore2.game"),
            other.replace("com.google.android.apps.messaging", "com.bore2.game:worker"),
            "11-29 04:38:00.000 2135 2136 E AndroidRuntime: FATAL EXCEPTION: main\n",
            "11-29 04:38:00.000 2135 2136 W BoreMusic: Soundtrack stopped safely\n",
            "11-29 04:38:00.000 2135 2136 E BoreRenderer: 3D renderer unavailable\n",
        ):
            with self.subTest(fatal=fatal), self.assertRaises(AssertionError):
                require_healthy_app(process_log(fatal, "com.bore2.game", own_pid))

    def test_launcher_anr_is_recoverable_without_hiding_game_anr(self):
        import xml.etree.ElementTree as ET
        from emulator_evidence import launcher_anr_close_button

        dialog = """<hierarchy>
          <node package="android" resource-id="android:id/alertTitle"
                text="Pixel Launcher isn't responding" />
          <node package="android" resource-id="android:id/aerr_close"
                bounds="[16,307][304,355]" text="Close app" />
        </hierarchy>"""
        self.assertEqual(launcher_anr_close_button(ET.fromstring(dialog)), (160, 331))
        for different in (dialog.replace("Pixel Launcher", "BORE 2"),
                          dialog.replace('package="android"', 'package="com.bore2.game"'),
                          dialog.replace("304,355", "10,300")):
            with self.subTest(dialog=different):
                self.assertIsNone(launcher_anr_close_button(ET.fromstring(different)))

    def test_complete_log_keeps_initial_track_load_before_resumed_progress(self):
        import sys
        import time
        from pathlib import Path
        from emulator_log import LiveLog

        prefix = "11-29 04:38:00.000 2135 2136 I BoreMusic: "
        initial = prefix + "loaded track=1 name=TEST"
        resumed = prefix + "progress track=1 rendered=623616 played=46433 peak=4000 loops=0"
        command = [sys.executable, "-u", "-c",
                   f"import time; print({initial!r}); print({resumed!r}); time.sleep(30)"]
        with tempfile.TemporaryDirectory() as directory:
            capture = LiveLog(Path(directory) / "score.txt", "com.bore2.game", command).start()
            try:
                capture.bind(2135)
                deadline = time.monotonic() + 5
                while "rendered=623616" not in capture.text() and time.monotonic() < deadline:
                    time.sleep(.01)
                self.assertIn("rendered=623616", capture.text())
                self.assertEqual(capture.text().count("loaded track=1 name="), 1)
            finally:
                capture.close()

    def test_pid_from_api24_and_current_ps(self):
        for ps in (
            "USER PID PPID VSIZE RSS WCHAN PC NAME\nu0_a71 1224 200 100 80 fffff 0 com.bore2.game\n",
            "USER PID PPID VSZ RSS WCHAN ADDR S NAME\nu0_a71 2345 200 100 80 0 0 S com.bore2.game\n",
        ):
            self.assertIn(pid_from_ps(ps), (1224, 2345))
        with self.assertRaises(AssertionError):
            pid_from_ps("USER PID NAME\nu0_a71 1224 com.bore2.game:worker\n")


if __name__ == "__main__":
    unittest.main()
