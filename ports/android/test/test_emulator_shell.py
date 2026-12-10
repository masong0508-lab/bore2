"""Host checks for title and tray inputs. Device tests use the real APK and UI dumps."""
import importlib.util
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch
import xml.etree.ElementTree as ET

from emulator_evidence import PACKAGE


def button(label, index=0, **attrs):
    items = dict(package=PACKAGE, text=label, clickable="true", enabled="true",
                 bounds=f"[{index*100},10][{index*100+80},50]", selected="false")
    items.update(attrs)
    return ET.Element("node", items)


def tray(current, action):
    return [button(label, i, selected=str(label == current).lower())
            for i, label in enumerate(("Live", "Places", "My day", "People", "Game"))] + [action]


class Shell(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.out = Path(folder.name)
        self.inputs = []
        self.screens = []
        visual = SimpleNamespace(adb=self.adb, OUT=self.out, PACKAGE=PACKAGE, wait_view=None)
        spec = importlib.util.spec_from_file_location("emulator_life", Path(__file__).with_name("emulator_life.py"))
        with patch.dict(sys.modules, emulator_visual=visual):
            self.game = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(self.game)
        self.game.time = SimpleNamespace(monotonic=iter(range(0, 1000, 5)).__next__, sleep=lambda _: None)

    def adb(self, *args):
        if args[:3] == ("shell", "uiautomator", "dump"):
            return b""
        if args[:2] == ("exec-out", "cat"):
            root = ET.Element("node")
            root.extend(self.screens[0])
            if len(self.screens) > 1:
                self.screens.pop(0)
            return ET.tostring(root)
        self.inputs.append(args)
        return b"\x89PNG\r\n\x1a\n" if args[1] == "screencap" else b""

    def test_creation_screenshots_before_press_and_does_not_double_tap(self):
        title = [button("Create a Bore", 1), button("Live")]
        self.game.finish_first_life = lambda: None
        self.screens = [title, title, tray("Live", button("Find places"))]
        self.assertEqual(self.game.enter_game(shot="title", expected="Create a Bore"), "Create a Bore")
        self.assertEqual(self.inputs, [("exec-out", "screencap", "-p"), ("shell", "input", "tap", "140", "30")])
        self.assertIn("Create a Bore", (self.out / "title.xml").read_text())
        self.assertTrue((self.out / "title.png").is_file())

    def test_continue_restores_interiors_and_takes_priority(self):
        self.screens = [[button("Create a Bore"), button("Continue", 2)], [button("Exit home")]]
        self.assertEqual(self.game.enter_game(expected="Continue"), "Continue")
        self.assertEqual(self.inputs, [("shell", "input", "tap", "240", "30")])
        self.screens = [[button("Continue", 2)], [button("Downstairs")]]
        self.assertEqual(self.game.enter_game(expected="Continue"), "Continue")
        self.screens = [[button("Exit building")]]
        self.assertIsNone(self.game.enter_game(resume=True))
        self.assertEqual(len(self.inputs), 2)

    def test_no_start_without_the_correct_public_control(self):
        self.screens = [[button("Continue", package="other"), button("Create a Bore", enabled="false"),
                         button("Continue", bounds="[0,0][0,0]"), button("Live")]]
        with self.assertRaisesRegex(AssertionError, "Could not enter"):
            self.game.enter_game()
        self.screens = [[button("Create a Bore")]]
        with self.assertRaisesRegex(AssertionError, "Unexpected start action"):
            self.game.enter_game(expected="Continue")
        with self.assertRaisesRegex(AssertionError, "warm resume"):
            self.game.enter_game(resume=True)
        self.assertFalse(any(args[1] == "input" for args in self.inputs))

    def test_backup_recognizes_only_live_resident_clock_and_funds_together(self):
        visual = SimpleNamespace(adb=self.adb, OUT=self.out, PACKAGE=PACKAGE, set_rotation=None)
        with patch.dict(sys.modules, emulator_visual=visual, emulator_life=self.game):
            spec = importlib.util.spec_from_file_location("emulator_backup", Path(__file__).with_name("emulator_backup.py"))
            backup = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(backup)
        labels = ["Live", "Harbor Sage", "Fri  17:35", "$317"]
        self.screens = [[button(text, i) for i, text in enumerate(labels)]]
        backup.require_live_details(backup.WORLD)
        for missing in labels:
            with self.subTest(missing=missing):
                backup.time = SimpleNamespace(monotonic=iter((0, 1, 31)).__next__, sleep=lambda _: None)
                self.screens = [[button(text, i) for i, text in enumerate(labels) if text != missing]]
                with self.assertRaisesRegex(AssertionError, "resident, day, time and funds"):
                    backup.require_live_details(backup.WORLD)

    def test_switch_to_each_public_group_then_use_the_action(self):
        for i, (tab, action) in enumerate((("Live", "Find places"), ("Places", "3D"),
                                          ("My day", "Wait"), ("People", "Pet Center"), ("Game", "Music"))):
            with self.subTest(tab=tab):
                self.inputs.clear()
                other = tray("Live" if i else "Game", button(action, 6))
                self.screens = [other, other, tray(tab, button(action, 7))]
                self.assertEqual(self.game.scroll_tap(action), action)
                self.assertEqual(self.inputs, [("shell", "input", "tap", str(i*100+40), "30"),
                                               ("shell", "input", "tap", "740", "30")])

    def test_fail_closed_on_disabled_controls_and_unselected_tabs(self):
        self.screens = [tray("Places", button("3D", 6, enabled="false"))]
        with self.assertRaisesRegex(AssertionError, "enabled action"):
            self.game.scroll_tap("3D")
        self.assertEqual(self.inputs, [])
        self.screens = [tray("Live", button("Music", 6))]
        with self.assertRaisesRegex(AssertionError, "Navigation"):
            self.game.scroll_tap("Music")
        self.assertEqual(self.inputs, [("shell", "input", "tap", "440", "30")])


if __name__ == "__main__":
    unittest.main()
