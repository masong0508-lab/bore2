#!/usr/bin/env python3
"""Short real-APK render/audio/lifecycle check; records measured SDK and pages.

BORE_EXPECT_API and BORE_EXPECT_PAGE_SIZE reject an incorrectly configured
runner. This tests the installed debug APK, not all gameplay or device parity.
"""
import json
import os
import re
import struct
import subprocess
import time

from emulator_evidence import PACKAGE
from emulator_log import ROW, require_healthy_app

os.environ.setdefault("BORE_VISUAL_DIR", "android-compat-evidence")
ROWS = re.compile(r"progress track=(\d+) rendered=(\d+) played=(\d+) peak=(\d+) loops=(\d+)")


def ui_dump_connection_failure(error, before_log="", after_log=""):
    command = ["adb", "shell", "uiautomator", "dump", "/sdcard/bore-ui.xml"]
    if error.cmd != command or error.returncode != 137:
        return None
    def decoded(value):
        return value.decode(errors="replace") if isinstance(value, bytes) else value or ""
    output, stderr = decoded(error.output), decoded(error.stderr)
    marker = "java.lang.RuntimeException: Error while connecting UiAutomation"
    evidence = ""
    if marker not in output + stderr:
        # AndroidRuntime can write the exception only to logcat while the
        # shell reports "Killed". Accept only new rows from this observation,
        # with the connection error and UIAutomator stack owned by one PID.
        if not after_log.startswith(before_log):
            return None
        rows = {}
        for line in after_log[len(before_log):].splitlines(keepends=True):
            match = ROW.match(line.rstrip("\r\n")) if line.endswith("\n") else None
            if match and match[2].strip() == "AndroidRuntime":
                rows.setdefault(match[1], []).append(line)
        for lines in rows.values():
            block = "".join(lines)
            if (marker in block and
                    "at com.android.commands.uiautomator.DumpCommand.run(" in block and
                    "at com.android.commands.uiautomator.Launcher.main(" in block):
                evidence = block
                break
        if not evidence:
            return None
    return {"command": command, "returncode": error.returncode,
            "stdout": output, "stderr": stderr, "ui_automation_log": evidence}


def stable_view(read_view, now=time.monotonic, pause=time.sleep,
                stable_seconds=3, timeout_seconds=20, read_log=None, on_error=None):
    # SystemUI can publish navigation-bar insets after the first app frame.
    # Measure an unchanged viewport before taking the orbit baseline; a view
    # that keeps resizing must still fail instead of normalizing its images.
    deadline = now() + timeout_seconds
    previous = None
    since = None
    while now() < deadline:
        before_log = read_log() if read_log else ""
        try:
            current = read_view()
        except subprocess.CalledProcessError as error:
            diagnostic = ui_dump_connection_failure(
                error, before_log, read_log() if read_log else "")
            if diagnostic is None:
                raise
            if on_error:
                on_error(diagnostic)
            current = None  # A failed observation cannot count toward stability.
        observed = now()
        if observed >= deadline:
            break
        if current is None:
            previous = since = None
        else:
            box, xml = current
            if box != previous:
                previous, since = box, observed
            if observed - since >= stable_seconds:
                return box, xml
        pause(.25)
    raise AssertionError("3D viewport did not settle within %s seconds" % timeout_seconds)


def platform_info(api, page_size, abi, expected_api=None, expected_page_size=None):
    api, page_size = int(api.strip()), int(page_size.strip())
    assert api >= 24, ("SDK below supported minimum", api)
    assert page_size >= 4096 and page_size & (page_size - 1) == 0, ("invalid measured PAGE_SIZE", page_size)
    if expected_api is not None:
        assert api == int(expected_api), ("unexpected measured SDK", api, expected_api)
    if expected_page_size is not None:
        assert page_size == int(expected_page_size), ("unexpected measured PAGE_SIZE", page_size, expected_page_size)
    return {"api_level": api, "abi": abi.strip(), "page_size_bytes": page_size,
            "runtime_16kb_pages": page_size == 16384,
            "audio_focus_api": "legacy" if api < 26 else "AudioFocusRequest"}


def page_size_from_auxv(data, abi):
    # API24 images can omit getconf. The kernel still supplies AT_PAGESZ=6
    # to every process. Android's supported ABIs here are little endian;
    # reject an unknown layout instead of inferring a page size from the ABI.
    formats = {"x86": "<II", "armeabi": "<II", "armeabi-v7a": "<II",
               "x86_64": "<QQ", "arm64-v8a": "<QQ"}
    assert abi.strip() in formats, ("unsupported auxv ABI", abi)
    fmt = formats[abi.strip()]
    width = struct.calcsize(fmt)
    assert data and len(data) % width == 0, "truncated or empty auxv"
    page = None
    terminated = False
    for index, (tag, value) in enumerate(struct.iter_unpack(fmt, data)):
        if tag == 0:
            assert value == 0 and not any(data[(index + 1) * width:]), "data after AT_NULL"
            terminated = True
            break
        if tag == 6:
            assert page is None, "duplicate AT_PAGESZ"
            page = value
    assert terminated and page is not None, "auxv lacks AT_NULL or AT_PAGESZ"
    assert page >= 4096 and page & (page - 1) == 0, ("invalid AT_PAGESZ", page)
    return page


def measure_page_size(adb_call, abi):
    try:
        page = adb_call("shell", "getconf", "PAGE_SIZE").decode().strip()
        return {"page_size_raw": page, "page_size_source": "getconf PAGE_SIZE"}
    except subprocess.CalledProcessError as error:
        # exec-out preserves binary bytes, unlike a terminal's newline path.
        raw = adb_call("exec-out", "cat", "/proc/self/auxv")
        return {"page_size_raw": str(page_size_from_auxv(raw, abi)),
                "page_size_source": "AT_PAGESZ in /proc/self/auxv",
                "auxv_hex": raw.hex(), "getconf_error": str(error)}


def pid_from_ps(output):
    lines = output.splitlines()
    column = lines[0].split().index("PID") if lines else 1
    for line in lines[1:]:
        fields = line.split()
        if fields and fields[-1] == PACKAGE:
            return int(fields[column])
    raise AssertionError("Application process missing from ps")


def process_id():
    from emulator_visual import adb
    try:
        value = adb("shell", "pidof", PACKAGE).decode().strip()
        if value.isdigit():
            return int(value)
    except subprocess.CalledProcessError:
        pass
    # API24's ps does not require the newer -A option; pidof is optional.
    return pid_from_ps(adb("shell", "ps").decode(errors="replace"))


def require_advance(before, after):
    assert after[0] > before[0] and after[1] > before[1], ("sequencer/AudioTrack did not advance", before, after)
    assert before[1] > 0 and min(before[2], after[2]) > 0, ("silent or unplayed output", before, after)


def require_paused(before, after):
    assert ROWS.findall(before) == ROWS.findall(after), "music progressed while backgrounded"


def diagnostics(prefix):
    from emulator_visual import adb, OUT
    for suffix, command in (
        (".png", ("exec-out", "screencap", "-p")),
        ("-logcat.txt", ("logcat", "-d", "-v", "threadtime")),
        ("-meminfo.txt", ("shell", "cat", "/proc/meminfo")),
        ("-audio.txt", ("shell", "dumpsys", "audio")),
        ("-audioflinger.txt", ("shell", "dumpsys", "media.audio_flinger")),
        ("-audio-focus-appops.txt", ("shell", "cmd", "appops", "get", PACKAGE, "TAKE_AUDIO_FOCUS")),
        ("-appops-state.txt", ("shell", "dumpsys", "appops", "--package", PACKAGE)),
        ("-activity-processes.txt", ("shell", "dumpsys", "activity", "processes")),
        ("-activity-activities.txt", ("shell", "dumpsys", "activity", "activities", PACKAGE)),
    ):
        try:
            (OUT / (prefix + suffix)).write_bytes(adb(*command))
        except subprocess.TimeoutExpired as error:
            # Keep the original launch/test error if the emulator drops ADB.
            print("Device stopped responding during diagnostics:", error, flush=True)
            break
        except (subprocess.CalledProcessError, OSError) as error:
            print("Optional diagnostic unavailable:", suffix, error, flush=True)


def main():
    # Host rejection-gate tests need only the standard library. Emulator jobs
    # install Pillow before entering the real screenshot/device path.
    from PIL import ImageChops
    from emulator_life import enter_game
    from emulator_visual import adb, OUT, bounds, capture, set_rotation, wait_view
    from emulator_music import music_log, raw_music_log, progress, start_music_log, bind_music_process, stop_music_log
    result = {"result": "FAIL", "phase": "device", "scope": "native scene, sequenced AudioTrack, background/foreground"}
    try:
        # Write raw device facts first so a failed measurement or wrong image
        # is visible in evidence. Never substitute an expected page size.
        measured = result["device"] = {
            "expected_api": os.environ.get("BORE_EXPECT_API"),
            "expected_page_size": os.environ.get("BORE_EXPECT_PAGE_SIZE"),
        }
        for key, command in (
            ("api_raw", ("shell", "getprop", "ro.build.version.sdk")),
            ("abi", ("shell", "getprop", "ro.product.cpu.abi")),
            ("fingerprint", ("shell", "getprop", "ro.build.fingerprint")),
        ):
            measured[key] = adb(*command).decode().strip()
            (OUT / "compat-device.json").write_text(json.dumps(measured, indent=2) + "\n")
        measured.update(measure_page_size(adb, measured["abi"]))
        (OUT / "compat-device.json").write_text(json.dumps(measured, indent=2) + "\n")
        measured.update(platform_info(measured["api_raw"], measured["page_size_raw"], measured["abi"],
                                      measured["expected_api"], measured["expected_page_size"]))
        (OUT / "compat-device.json").write_text(json.dumps(measured, indent=2) + "\n")
        if measured["page_size_bytes"] == 16384:
            # The experimental image signals boot completion while the
            # launcher and Google services are still handling first boot.
            # Verify the system UI responds before timing the app launch.
            result["phase"] = "first boot"
            adb("shell", "am", "wait-for-broadcast-idle", timeout=120)
            adb("shell", "uiautomator", "dump", "/sdcard/bore-compat-ready.xml")
            (OUT / "compat-before-launch.xml").write_bytes(
                adb("exec-out", "cat", "/sdcard/bore-compat-ready.xml"))
        (OUT / "compat-memory-before-launch.txt").write_bytes(adb("shell", "cat", "/proc/meminfo"))
        result["phase"] = "launch"
        adb("shell", "am", "force-stop", PACKAGE)
        assert b"Success" in adb("shell", "pm", "clear", PACKAGE), "could not reset compatibility fixture"
        set_rotation(0)
        start_music_log()
        adb("shell", "am", "start", "-W", "-n", PACKAGE + "/.MainActivity")
        result["pid"] = process_id()
        bind_music_process(result["pid"])
        result["title_action"] = enter_game(shot="compat-title", expected="Create a Bore")
        wait_view(False)
        result["phase"] = "settle viewport"
        box, xml = stable_view(bounds, read_log=raw_music_log,
                               on_error=result.setdefault("viewport_read_errors", []).append)
        result["phase"] = "render"
        result["baseline_viewport"] = box
        first_image = capture("compat-world", box, xml)
        x, y, X, Y = box
        adb("shell", "input", "swipe", str(x + (X-x)*3//4), str(y + (Y-y)//2),
            str(x + (X-x)//4), str(y + (Y-y)*3//5), "500")
        time.sleep(1)
        box, xml = wait_view(False)
        result["orbit_viewport"] = box
        orbit_image = capture("compat-orbit", box, xml)
        assert box == result["baseline_viewport"] and first_image.size == orbit_image.size, "viewport changed during orbit"
        diff = ImageChops.difference(first_image, orbit_image).resize((160, 120))
        changed = sum(max(pixel) > 12 for pixel in diff.getdata()) / (160 * 120)
        assert changed > .04, ("native world did not visibly orbit", changed)
        result["orbit_changed_fraction"] = round(changed, 4)
        result["phase"] = "audio"
        first = progress(1)
        second = progress(1, first[0])
        require_advance(first, second)
        result["initial_progress"] = [first, second]
        catalog = re.search(r"catalog count=(\d+) archive=(\d+)", music_log())
        assert catalog, "catalog load not observed"
        count, archive = map(int, catalog.groups())
        assert count in (127, 128) and archive == 74, (count, archive)
        result.update(bank_count=count, archive_count=archive)
        result["phase"] = "background"
        adb("shell", "input", "keyevent", "3")
        # Allow one in-flight render/write report to finish, then observe a
        # quiet interval longer than the player's two-second report cadence.
        time.sleep(.7)
        paused = music_log()
        # The title and the move-in activity can each start the same score.
        # A warm resume must preserve the score playing before backgrounding.
        score_loads = paused.count("loaded track=1 name=")
        assert score_loads > 0, "no score loaded before backgrounding"
        time.sleep(3.5)
        require_paused(paused, music_log())
        assert process_id() == result["pid"], "process lost while backgrounded"
        result["background_paused"] = True
        diagnostics("compat-background")
        last = tuple(map(int, ROWS.findall(music_log())[-1]))
        assert last[0] == 1, "unexpected track switch"
        result["phase"] = "resume"
        adb("shell", "am", "start", "-W", "-n", PACKAGE + "/.MainActivity")
        enter_game(resume=True)
        box, xml = wait_view(False)
        capture("compat-resumed-world", box, xml)
        resumed = progress(1, last[1])
        later = progress(1, resumed[0])
        # flush() resets the playback head, so compare two post-resume rows.
        require_advance(resumed, later)
        assert process_id() == result["pid"], "foreground resume restarted process"
        assert music_log().count("loaded track=1 name=") == score_loads, "foreground resume reloaded the score"
        result["resumed_progress"] = [resumed, later]
        require_healthy_app(music_log())
        result.update(result="PASS", phase="complete")
        print("Android compatibility PASS", json.dumps(result), flush=True)
    except Exception as error:
        result["error"] = str(error)
        raise
    finally:
        (OUT / "compat-results.json").write_text(json.dumps(result, indent=2) + "\n")
        stop_music_log()
        (OUT / "compat-music-logcat.txt").write_text(music_log())
        diagnostics("compat-final" if result["result"] == "PASS" else "compat-failure")


if __name__ == "__main__":
    main()
