"""The menu worked by the mouse and the keyboard on flat Fallout 4, as the player works it: devbench queues keys and mouse
buttons into the game's input and places its menu cursor, with the game's window in the background too. The places
are the panel's targets, which the mod's devbench tool tells in the panel's pixels, turned into the cursor's by the
window's place and size in the mod's config."""

import re

from devbench import Keyboard, Mouse, wait_until

# the owner of the keys and buttons held, which are let go as the test ends
OWNER = "e2e-cursor"

# the keys sOpenMenuKey and sMinimizeMenuKey take, by their virtual-key code, as devbench's key catalog names them
VIRTUAL_KEYS = {
    33: "pageUp",
    34: "pageDown",
    35: "end",
    36: "home",
    45: "insert",
    **{112 + n: f"f{n + 1}" for n in range(12)},
}
MODIFIERS = {"Shift": "leftShift", "Ctrl": "leftControl", "Alt": "leftAlt"}
COMBO = re.compile(r"^((?:(?:Shift|Ctrl|Alt)\+)*)(\d+)$")


def middle(target):
    return target["x"] + target["width"] / 2, target["y"] + target["height"] / 2


def combo_keys(combo):
    """
    The keys of a key combo as the config writes it ("Shift+45"), modifiers first, by devbench's names; None for no
    combo or a key devbench has no name for.
    """
    found = COMBO.match(combo or "")
    if not found or int(found.group(2)) not in VIRTUAL_KEYS:
        return None
    modifiers = [MODIFIERS[name] for name in found.group(1).split("+") if name]
    return [*modifiers, VIRTUAL_KEYS[int(found.group(2))]]


class Cursor:
    """
    The mouse and the keyboard on the flat panel: the panel's places in the cursor's pixels, which are the game's render
    resolution, and the keys and clicks there. Every key and button held is let go on exit, also when the test fails.
    """

    def __init__(self, bench, menu):
        self.bench = bench
        self.menu = menu
        self.keyboard = Keyboard(bench, OWNER)
        self.mouse = Mouse(bench, OWNER)

    def __enter__(self):
        return self

    def __exit__(self, *exc_info):
        self.mouse.__exit__(*exc_info)

    def screen(self):
        """The cursor's whole range, the game's render resolution: its width and height."""
        return self.mouse.cursor()["max"]

    def panel_config(self):
        """The window's share of the screen and its center as fractions of it, as [Panel] of the config has them."""
        return {key: float(self.menu.call("config", section="Panel", key=key)["value"]) for key in ("fScreenWidth", "fScreenHeight", "fScreenX", "fScreenY")}

    def targets(self):
        """
        The panel's targets and scrolls as of the last frame drawn after now: the first call starts the recording, and
        the first frame after the menu opens can have none.
        """
        if not self.menu.call("targets")["recording"]:
            self.menu.state()
        self.menu.state()
        return wait_until(lambda: (a := self.menu.call("targets"))["targets"] and a, 3, interval=0.05, what="the panel's targets")

    def target(self, kind, key, path=None):
        """A target of the panel by its kind and key, and for a tree's page row its path."""
        found = self.targets()["targets"]
        for target in found:
            if target["kind"] == kind and target["key"] == key and (path is None or target.get("path") == list(path)):
                return target
        shown = ", ".join(f"{t['kind']}:{t['key']}" for t in found)
        raise AssertionError(f"the panel shows no {kind} {key!r} {path or ''}: it shows {shown}")

    def canvas_width(self):
        """The panel's canvas's width in its pixels, as far as its bottom right grip reaches."""
        grip = self.target("grip", "bottomRight")
        return grip["x"] + grip["width"]

    def to_screen(self, x, y):
        """
        A place of the panel, in its pixels, in the cursor's: the window's size and center are the config's shares of
        the screen, and its canvas is drawn scaled into it.
        """
        width, height = self.screen()
        panel = self.panel_config()
        w, h = panel["fScreenWidth"] * width, panel["fScreenHeight"] * height
        left, top = panel["fScreenX"] * width - w / 2, panel["fScreenY"] * height - h / 2
        scale = w / self.canvas_width()
        return left + x * scale, top + y * scale

    def move_to(self, kind, key, path=None):
        """Put the cursor on the middle of a target, and return it."""
        target = self.target(kind, key, path)
        self.mouse.move(*self.to_screen(*middle(target)))
        self.menu.state()
        return target

    def click(self, kind, key, path=None, button="left"):
        """A click on the middle of a target, and the frames it takes to act."""
        target = self.move_to(kind, key, path)
        self.mouse.click(button)
        self.menu.state()
        return target

    def drag(self, start, end, steps=10):
        """
        A drag with the left button between two places of the panel, in its pixels, read before it moves. Each move, the
        press and the release are a frame of the menu apart, as a frame slower than a fixed wait would take the press
        before the cursor is at the start; the button is let go also when a move fails.
        """
        start_screen, end_screen = self.to_screen(*start), self.to_screen(*end)
        self.mouse.move(*start_screen)
        self.menu.state()
        self.mouse.down()
        try:
            self.menu.state()
            for step in range(1, steps + 1):
                t = step / steps
                self.mouse.move(start_screen[0] + (end_screen[0] - start_screen[0]) * t, start_screen[1] + (end_screen[1] - start_screen[1]) * t)
                self.menu.state()
        finally:
            self.mouse.up()
        self.menu.state()

    def press(self, combo):
        """A press of a key combo as the config writes it ("Shift+45"), modifiers held first, and the frames it takes."""
        keys = combo_keys(combo)
        assert keys, f"devbench has no key for {combo!r}"
        self.keyboard.chord(keys)
        self.menu.state()

    def tap(self, key):
        self.keyboard.tap(key)
        self.menu.state()

    def type(self, text):
        """Type text into the field that has the focus, and the frames it takes."""
        self.keyboard.type(text)
        self.menu.state()

    def wait_for(self, condition, what, timeout=3):
        return wait_until(condition, timeout, interval=0.05, what=what)
