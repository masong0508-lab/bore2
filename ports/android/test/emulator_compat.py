#!/usr/bin/env python3
"""Short real-APK render/audio/lifecycle check; records measured SDK and pages.

BORE_EXPECT_API and BORE_EXPECT_PAGE_SIZE reject an incorrectly configured
runner. This tests the installed debug APK, not all gameplay or device parity.
"""
import json
import os
import re
import subprocess
import time

os.environ.setdefault("BORE_VISUAL_DIR", "android-compat-evidence")
PACKAGE = "com.bore2.game"
ROWS = re.compile(r"progress track=(\d+) rendered=(\d+) played=(\d+) peak=(\d+) loops=(\d+)")


def platform_info(api, page_size, abi, expected_api=None, expected_page_size=None):
    api, page_size = int(api.strip()), int(page_size.strip())
    assert api >= 24, ("SDK below supported minimum", api)
    assert page_size >= 4096 and page_size & (page_size - 1) == 0, ("invalid getconf PAGE_SIZE", page_size)
    if expected_api is not None:
        assert api == int(expected_api), ("unexpected measured SDK", api, expected_api)
    if expected_page_size is not None:
        assert page_size == int(expected_page_size), ("unexpected measured PAGE_SIZE", page_size, expected_page_size)
    return {"api_level": api, "abi": abi.strip(), "page_size_bytes": page_size,
            "runtime_16kb_pages": page_size == 16384,
            "audio_focus_api": "legacy" if api < 26 else "AudioFocusRequest"}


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
        ("-audio.txt", ("shell", "dumpsys", "audio")),
        ("-audioflinger.txt", ("shell", "dumpsys", "media.audio_flinger")),
    ):
        try:
            (OUT / (prefix + suffix)).write_bytes(adb(*command))
        except (subprocess.CalledProcessError, OSError) as error:
            print("Optional diagnostic unavailable:", suffix, error, flush=True)


def main():
    # Host rejection-gate tests need only the standard library. Emulator jobs
    # install Pillow before entering the real screenshot/device path.
    from PIL import ImageChops
    from emulator_visual import adb, OUT, capture, set_rotation, wait_view
    from emulator_music import music_log, progress
    result = {"result": "FAIL", "phase": "device", "scope": "native scene, sequenced AudioTrack, background/foreground"}
    try:
        # Write raw device facts first so a missing getconf or wrong image is
        # visible in failure evidence. Never substitute an expected page size.
        measured = result["device"] = {
            "expected_api": os.environ.get("BORE_EXPECT_API"),
            "expected_page_size": os.environ.get("BORE_EXPECT_PAGE_SIZE"),
        }
        for key, command in (
            ("api_raw", ("shell", "getprop", "ro.build.version.sdk")),
            ("abi", ("shell", "getprop", "ro.product.cpu.abi")),
            ("fingerprint", ("shell", "getprop", "ro.build.fingerprint")),
            ("page_size_raw", ("shell", "getconf", "PAGE_SIZE")),
        ):
            measured[key] = adb(*command).decode().strip()
            (OUT / "compat-device.json").write_text(json.dumps(measured, indent=2) + "\n")
        measured.update(platform_info(measured["api_raw"], measured["page_size_raw"], measured["abi"],
                                      measured["expected_api"], measured["expected_page_size"]))
        result["phase"] = "launch"
        adb("shell", "am", "force-stop", PACKAGE)
        assert b"Success" in adb("shell", "pm", "clear", PACKAGE), "could not reset compatibility fixture"
        set_rotation(0)
        adb("logcat", "-c")
        adb("shell", "am", "start", "-W", "-n", PACKAGE + "/.MainActivity")
        box, xml = wait_view(False)
        time.sleep(1)
        result["pid"] = process_id()
        result["phase"] = "render"
        first_image = capture("compat-world", box, xml)
        x, y, X, Y = box
        adb("shell", "input", "swipe", str(x + (X-x)*3//4), str(y + (Y-y)//2),
            str(x + (X-x)//4), str(y + (Y-y)*3//5), "500")
        time.sleep(1)
        box, xml = wait_view(False)
        orbit_image = capture("compat-orbit", box, xml)
        assert first_image.size == orbit_image.size, "viewport changed during orbit"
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
        assert count in (126, 127) and archive == 74, (count, archive)
        result.update(bank_count=count, archive_count=archive)
        result["phase"] = "background"
        adb("shell", "input", "keyevent", "3")
        # Allow one in-flight render/write report to finish, then observe a
        # quiet interval longer than the player's two-second report cadence.
        time.sleep(.7)
        paused = music_log()
        time.sleep(3.5)
        require_paused(paused, music_log())
        assert process_id() == result["pid"], "process lost while backgrounded"
        result["background_paused"] = True
        diagnostics("compat-background")
        last = tuple(map(int, ROWS.findall(music_log())[-1]))
        assert last[0] == 1, "unexpected track switch"
        result["phase"] = "resume"
        adb("shell", "am", "start", "-W", "-n", PACKAGE + "/.MainActivity")
        box, xml = wait_view(False)
        capture("compat-resumed-world", box, xml)
        resumed = progress(1, last[1])
        later = progress(1, resumed[0])
        # flush() resets the playback head, so compare two post-resume rows.
        require_advance(resumed, later)
        assert process_id() == result["pid"], "foreground resume restarted process"
        assert music_log().count("loaded track=1 name=") == 1, "foreground resume reloaded the score"
        result["resumed_progress"] = [resumed, later]
        log = adb("logcat", "-d", "-s", "BoreMusic:I", "BoreRenderer:E", "AndroidRuntime:E").decode(errors="replace")
        assert not any(marker in log for marker in ("Soundtrack stopped safely", "3D renderer unavailable", "FATAL EXCEPTION")), log
        (OUT / "compat-music-logcat.txt").write_text(music_log())
        result.update(result="PASS", phase="complete")
        print("Android compatibility PASS", json.dumps(result), flush=True)
    except Exception as error:
        result["error"] = str(error)
        raise
    finally:
        diagnostics("compat-final" if result["result"] == "PASS" else "compat-failure")
        (OUT / "compat-results.json").write_text(json.dumps(result, indent=2) + "\n")


if __name__ == "__main__":
    main()
