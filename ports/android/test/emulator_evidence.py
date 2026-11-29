"""Identify emulator interruptions during APK tests."""
import re


PACKAGE = "com.bore2.game"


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
