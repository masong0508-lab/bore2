"""Exercise the real ELF memory gate against the reproduced startup collision."""
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


class ResidentMemoryGateTest(unittest.TestCase):
    def run_gate(self, symbols, *args):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "symbols.txt"
            path.write_text(symbols)
            return subprocess.run(
                [sys.executable, str(Path(__file__).with_name("ps1_stack_headroom.py")),
                 str(path), *args], text=True, capture_output=True)

    def test_rejects_reproduced_title_heap_stack_collision(self):
        # This real taxi ELF passed the former 8 KiB check, then its title
        # renderer overwrote the SDK's 6 KiB cached CD directory/path table.
        result = self.run_gate("ffffffff801fdd7c B _end\n")
        self.assertNotEqual(result.returncode, 0, result.stdout)

    def test_default_boundary_keeps_room_for_heap_and_stack(self):
        self.assertEqual(self.run_gate("801fc000 B _end\n").returncode, 0)
        self.assertNotEqual(self.run_gate("801fc004 B _end\n").returncode, 0)

    def test_stricter_explicit_budget_is_enforced(self):
        self.assertNotEqual(self.run_gate("801fc000 B _end\n", "--minimum", "32768").returncode, 0)
        self.assertEqual(self.run_gate("801f8000 B _end\n", "--minimum", "32768").returncode, 0)

    def test_missing_duplicate_or_invalid_end_never_passes(self):
        for symbols in ("801fc000 B unrelated\n",
                        "801fc000 B _end\n801fc000 B _end\n",
                        "00000000 B _end\n"):
            with self.subTest(symbols=symbols):
                self.assertNotEqual(self.run_gate(symbols).returncode, 0)


if __name__ == "__main__":
    unittest.main()
