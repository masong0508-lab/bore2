"""Retained, process-scoped Android log evidence; standard library only."""
import re
import subprocess
from pathlib import Path

ROW = re.compile(r"^\d{2}-\d{2}\s+\d{2}:\d{2}:\d{2}\.\d+\s+(\d+)\s+\d+\s+[VDIWEFAS]\s+([^:]+?)\s*:\s?(.*)$")
OWNER = re.compile(r"^Process: ([^,\s]+), PID: (\d+)\s*$")


def process_log(raw, package, pid):
    """Keep main-process player rows and fatal blocks owned by this package.

    AndroidRuntime can interleave crashes from different PIDs. A Process row
    owns only its header PID's current fatal block, never an adjacent crash
    or a package name mentioned in another app's stack. A fresh FATAL starts
    a new block so later PID reuse cannot change an earlier block's owner.
    """
    kept, blocks, active = [], [], {}
    for index, line in enumerate(raw.splitlines(keepends=True)):
        if not line.endswith("\n"):
            continue  # A live writer may still be finishing this row.
        match = ROW.match(line.rstrip("\r\n"))
        if not match:
            continue
        header_pid, tag, message = match.groups()
        header_pid, tag = int(header_pid), tag.strip()
        if tag in ("BoreMusic", "BoreRenderer"):
            if header_pid == pid:
                kept.append((index, line))
        elif tag == "AndroidRuntime":
            if message.startswith("FATAL EXCEPTION:") or header_pid not in active:
                block = {"pid": header_pid, "owned": None, "rows": []}
                active[header_pid] = block
                blocks.append(block)
            block = active[header_pid]
            block["rows"].append((index, line))
            owner = OWNER.match(message)
            if owner:
                name, claimed_pid = owner.groups()
                block["owned"] = (int(claimed_pid) == header_pid and
                                  (name == package or name.startswith(package+":")))
    for block in blocks:
        if block["owned"] is True or (block["owned"] is None and block["pid"] == pid):
            kept.extend(block["rows"])
    return "".join(line for _, line in sorted(kept))


def require_healthy_app(log):
    """Check log rows scoped to the tested app by process_log."""
    failures = ("FATAL EXCEPTION:", "Soundtrack stopped safely", "3D renderer unavailable")
    assert not any(marker in log for marker in failures), log


class LiveLog:
    def __init__(self, path, package, command=None):
        self.path = Path(path)
        self.stderr_path = self.path.with_suffix(".stderr.txt")
        self.package = package
        self.pid = None
        self.command = command or ["adb", "logcat", "-v", "threadtime", "-s",
                                   "BoreMusic:I", "BoreRenderer:E", "AndroidRuntime:E"]
        self.process = None
        self._stdout = self._stderr = None
        self._closed = False

    def start(self):
        if self.process is not None:
            raise RuntimeError("logcat collector already started")
        self.path.parent.mkdir(parents=True, exist_ok=True)
        try:
            self._stdout = self.path.open("wb")
            self._stderr = self.stderr_path.open("wb")
            # Capture before launch, directly to a file. No later ring-buffer
            # snapshot or overlapping-read merge can lose/double-count rows.
            self.process = subprocess.Popen(self.command, stdout=self._stdout,
                                            stderr=self._stderr)
        except Exception:
            self.close()
            raise
        return self

    def bind(self, pid):
        self.pid = int(pid)

    def text(self):
        if self.process is None:
            raise RuntimeError("logcat collector has not started")
        if not self._closed and self.process.poll() is not None:
            raise RuntimeError("logcat collector exited unexpectedly (%s): %s" %
                               (self.process.returncode, self.stderr_path.read_text(errors="replace")))
        return process_log(self.path.read_text(errors="replace"), self.package, self.pid)

    def close(self):
        self._closed = True
        try:
            if self.process is not None and self.process.poll() is None:
                self.process.terminate()
                try:
                    self.process.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    self.process.kill()
                    self.process.wait(timeout=5)
        finally:
            for stream in (self._stdout, self._stderr):
                if stream is not None:
                    stream.close()
