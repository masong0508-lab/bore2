#!/usr/bin/env bash
# Collect system log output independently while retaining the normal device
# tests and app health checks on these exact release binaries.
set -euo pipefail
log_dir=${BORE_VISUAL_DIR:?}
mkdir -p "$log_dir"
adb logcat -b main -b system -b crash -v threadtime '*:I' > "$log_dir/platform.log" 2>&1 &
logger_pid=$!
finish_trace() {
    kill "$logger_pid" 2>/dev/null || true
    wait "$logger_pid" 2>/dev/null || true
    free -m > "$log_dir/host-memory.txt"
    sudo journalctl -k -b --no-pager | grep -Ei "qemu|oom-killer|out of memory|kvm.*error" > "$log_dir/emulator-kernel.txt" || true
}
trap finish_trace EXIT
# Stand up the device before installing. Both supported Android 15 emulator
# images run first-boot work after sys.boot_completed is delivered.
sleep 35
timeout 15 adb shell getprop sys.boot_completed | grep -q '^1'
timeout 15 adb shell pidof system_server
timeout 15 adb shell input keyevent KEYCODE_WAKEUP
timeout 15 adb shell wm dismiss-keyguard
timeout 60 adb install -r /tmp/bore-apk/BORE2-Android.apk
/usr/bin/python3 -u ports/android/test/emulator_compat.py
