"""Preserve app logs and identify emulator interruptions during APK tests."""
from contextlib import contextmanager
import re
import subprocess


PACKAGE = "com.bore2.game"
APP_CRASH = re.compile(r"AndroidRuntime: Process: com\.bore2\.game(?::[^,\s]+)?, PID: \d+")
LOG_COMMAND = ("adb", "logcat", "-v", "threadtime", "-s",
               "BoreMusic:I", "BoreRenderer:E", "AndroidRuntime:E")


@contextmanager
def capture_log(path, command=LOG_COMMAND):
    # Read continuously so a burst of device logs cannot erase startup
    # evidence from the finite logcat ring before the lifecycle check.
    with path.open("wb") as stream:
        process = subprocess.Popen(command, stdout=stream, stderr=subprocess.STDOUT)
        try:
            def read_log():
                if process.poll() is not None:
                    raise RuntimeError(f"Log capture stopped unexpectedly. See {path}")
                return path.read_text(encoding="utf-8", errors="replace")

            yield read_log
        finally:
            if process.poll() is None:
                process.terminate()
                try:
                    process.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    process.kill()
                    process.wait()


def require_healthy_app(log):
    assert not APP_CRASH.search(log), log
    assert "Soundtrack stopped safely" not in log, log
    assert "3D renderer unavailable" not in log, log


def launcher_anr_close_button(root):
    # The API 35 image can show a launcher ANR over the loaded game.
    # Restrict recovery to the exact system-owned dialog, never a game ANR.
    system_nodes = [node for node in root.iter("node") if node.get("package") == "android"]
    if not any(node.get("resource-id") == "android:id/alertTitle"
               and node.get("text") == "Pixel Launcher isn't responding" for node in system_nodes):
        return None
    for node in system_nodes:
        if node.get("resource-id") == "android:id/aerr_close" and node.get("text") == "Close app":
            box = re.fullmatch(r"\[(\d+),(\d+)\]\[(\d+),(\d+)\]", node.get("bounds", ""))
            if box:
                x, y, right, bottom = map(int, box.groups())
                if right > x and bottom > y:
                    return (x + right) // 2, (y + bottom) // 2
    return None
