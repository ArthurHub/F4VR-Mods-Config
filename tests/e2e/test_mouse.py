"""The menu worked with the mouse and the keyboard on flat Fallout 4, through devbench's keys, mouse buttons and menu
cursor as the game reads the real ones: the open and minimize keys, clicks on the title bar, the tree, a row and the
footer, the help line under the cursor, typing in the search field, a drag of the title bar moving the window and of a
corner resizing it, and a key binding's row picking the key pressed and clearing it."""

import pytest

import target
from conftest import CONFIG_SPEC_SHOWCASE
from cursor import Cursor, combo_keys, middle
from menu import Menu, plain

pytestmark = pytest.mark.flat

DETAILED = "Detailed Examples"
BINDINGS = (DETAILED, "Bindings")
# the menu's crumb in the title bar, its first
MENU_CRUMB = "MODS CONFIG FO4"

# the window's size and place in [Panel], and their ids on the menu's own Panel page
SCREEN_KEYS = ("fScreenWidth", "fScreenHeight", "fScreenX", "fScreenY")

# how far a share of the screen written may be from the one a drag makes: the config keeps three decimals
SCREEN_TOLERANCE = 0.005

# a drag, in the panel's pixels
MOVE = (100, 50)
RESIZE = (-80, -60)

# the key the minimize key is set to for its test, by its virtual-key code, as devbench's Shift makes no chord with
# it: End, or Home where End opens the menu
MINIMIZE_KEYS = ("35", "36")


@pytest.fixture
def cursor(game, menu):
    """The mouse and the keyboard on the open menu, their keys and buttons let go of after the test."""
    with Cursor(game, menu) as cursor:
        yield cursor


def open_key(menu):
    """The open key of the config, which the test skips without one devbench can press."""
    combo = menu.call("config", section="Main", key="sOpenMenuKey")["value"]
    if not combo_keys(combo):
        pytest.skip(f"devbench has no key for sOpenMenuKey {combo!r}")
    return combo


def show(menu, page):
    menu.select(CONFIG_SPEC_SHOWCASE, [DETAILED, page])


def test_the_open_key_opens_and_closes_the_menu(game):
    menu = Menu(game)
    menu.close_all()
    with Cursor(game, menu) as cursor:
        key = open_key(menu)
        cursor.press(key)
        cursor.wait_for(lambda: menu.state()["menu"]["open"], "the menu open")
        cursor.press(key)
        cursor.wait_for(lambda: not menu.state()["menu"]["open"], "the menu closed")


def test_the_minimize_key_minimizes_and_restores_the_menu(cursor, menu):
    # devbench's Shift is no modifier the menu reads, so the key is one with none, for this session alone
    key = next(key for key in MINIMIZE_KEYS if key != open_key(menu))
    menu.call("set", section="Main", key="sMinimizeMenuKey", value=key)
    try:
        cursor.press(key)
        cursor.wait_for(lambda: menu.state()["menu"]["minimized"], "the menu minimized")
        cursor.press(key)
        cursor.wait_for(lambda: not menu.state()["menu"]["minimized"], "the menu restored")
        assert menu.state()["menu"]["open"]
    finally:
        menu.call("clear", section="Main", key="sMinimizeMenuKey")


def test_minimize_then_the_open_key_restores_the_menu(cursor, menu):
    cursor.click("titleButton", "Minimize")
    cursor.wait_for(lambda: menu.state()["menu"]["minimized"], "the menu minimized")
    cursor.press(open_key(menu))
    cursor.wait_for(lambda: not menu.state()["menu"]["minimized"], "the menu restored")
    assert menu.state()["menu"]["open"], "the open key restores a minimized menu, and does not close it"


def test_help_and_the_menus_crumb_are_clicked(cursor, menu):
    cursor.click("titleButton", "Help")
    assert menu.state()["selection"]["helpShown"]
    cursor.click("crumb", MENU_CRUMB)
    selection = menu.state()["selection"]
    assert not selection["helpShown"] and selection["mod"] is None, "the menu's crumb goes to its front page"


def test_close_closes_the_menu(cursor, menu):
    cursor.click("titleButton", "Close")
    cursor.wait_for(lambda: not menu.state()["menu"]["open"], "the menu closed")


def test_a_click_selects_a_page_and_sets_a_switcher_and_discard_takes_it_back(cursor, menu):
    show(menu, "Switchers")
    cursor.click("tree", CONFIG_SPEC_SHOWCASE, [DETAILED, "Sliders"])
    cursor.wait_for(lambda: menu.page()["page"] == "Sliders", "the Sliders page shown")
    show(menu, "Switchers")
    row = menu.setting("No help")
    cursor.click("setting", row["id"])
    changed = menu.setting(id=row["id"])
    assert changed["value"] is (not row["value"]) and changed["dirty"]
    cursor.click("button", "Discard")
    back = menu.setting(id=row["id"])
    assert back["value"] is row["value"] and not back["dirty"]


def test_the_help_line_has_the_help_of_the_row_under_the_cursor(cursor, menu):
    show(menu, "Switchers")
    row = next(row for row in menu.rows() if row["kind"] == "setting" and row["help"])
    cursor.move_to("setting", row["id"])
    help_line = menu.state()["helpLine"]
    assert help_line["onRow"] and help_line["text"].startswith(plain(row["text"])), help_line


def test_typing_in_the_search_field_searches(cursor, menu):
    cursor.click("search", "Field")
    assert menu.state()["search"]["edited"], "a click on the field edits it"
    cursor.type("Show")
    search = cursor.wait_for(lambda: (s := menu.state()["search"])["text"] == "Show" and s, "the query typed")
    assert search["matches"] > 0
    cursor.tap("backspace")
    cursor.wait_for(lambda: menu.state()["search"]["text"] == "Sho", "Backspace deleting the last letter")


def window(cursor):
    return cursor.panel_config()


def written(cursor, was, what):
    """
    The window's size and place once a drag has written them: changed from what they were, and the same a frame later,
    as each key is read in its own call and a write can fall between them.
    """

    def settled():
        first = window(cursor)
        cursor.menu.state()
        return first != was and first == window(cursor) and first

    return cursor.wait_for(settled, what)


def put_back(menu, was):
    """Set the window's size and place back on the menu's own Panel page, and save them."""
    menu.select(target.current().mod, ["Panel"])
    for key in SCREEN_KEYS:
        menu.set(f"{key}:Panel", was[key])
    menu.save()


def check_on_the_panel_page(menu, written):
    """The Panel page shows the window's size and place as a drag wrote them, with nothing to save."""
    menu.select(target.current().mod, ["Panel"])
    for key in SCREEN_KEYS:
        row = menu.setting(id=f"{key}:Panel")
        assert row["value"] == pytest.approx(written[key], abs=0.001) and not row["dirty"], row


def test_a_drag_of_the_title_bar_moves_the_window_and_writes_its_place(cursor, menu):
    was = window(cursor)
    width, height = cursor.screen()
    # the title bar between the crumbs and the buttons, where nothing takes a press
    crumb, help_button = cursor.target("crumb", MENU_CRUMB), cursor.target("titleButton", "Help")
    start = ((crumb["x"] + crumb["width"] + help_button["x"]) / 2, middle(help_button)[1])
    scale = was["fScreenWidth"] * width / cursor.canvas_width()
    try:
        cursor.drag(start, (start[0] + MOVE[0], start[1] + MOVE[1]))
        moved = written(cursor, was, "the window's place written")
        assert moved["fScreenX"] == pytest.approx(was["fScreenX"] + MOVE[0] * scale / width, abs=SCREEN_TOLERANCE)
        assert moved["fScreenY"] == pytest.approx(was["fScreenY"] + MOVE[1] * scale / height, abs=SCREEN_TOLERANCE)
        assert (moved["fScreenWidth"], moved["fScreenHeight"]) == (was["fScreenWidth"], was["fScreenHeight"]), "a move keeps the size"
        check_on_the_panel_page(menu, moved)
    finally:
        put_back(menu, was)


@pytest.mark.parametrize("corner", ["bottomRight", "bottomLeft"])
def test_a_drag_of_a_corner_resizes_the_window_and_writes_its_size(cursor, menu, corner):
    was = window(cursor)
    width, height = cursor.screen()
    left = corner == "bottomLeft"
    grip = cursor.target("grip", corner)
    # the grip's square takes a press only where no control is: its outer corner
    start = (grip["x"] + grip["width"] * (0.2 if left else 0.8), grip["y"] + grip["height"] * 0.8)
    # smaller: the bottom right corner up and left, the bottom left one up and right
    dx = -RESIZE[0] if left else RESIZE[0]
    scale = was["fScreenWidth"] * width / cursor.canvas_width()
    try:
        cursor.drag(start, (start[0] + dx, start[1] + RESIZE[1]))
        resized = written(cursor, was, "the window's size written")
        assert resized["fScreenWidth"] == pytest.approx(was["fScreenWidth"] + RESIZE[0] * scale / width, abs=SCREEN_TOLERANCE)
        assert resized["fScreenHeight"] == pytest.approx(was["fScreenHeight"] + RESIZE[1] * scale / height, abs=SCREEN_TOLERANCE)
        # the corner across from the one dragged stays: the top right for the bottom left, the top left for the other
        was_left = (was["fScreenX"] - was["fScreenWidth"] / 2) * width
        was_right = (was["fScreenX"] + was["fScreenWidth"] / 2) * width
        now_left = (resized["fScreenX"] - resized["fScreenWidth"] / 2) * width
        now_right = (resized["fScreenX"] + resized["fScreenWidth"] / 2) * width
        kept = (now_right, was_right) if left else (now_left, was_left)
        assert kept[0] == pytest.approx(kept[1], abs=SCREEN_TOLERANCE * width), f"the {'right' if left else 'left'} edge stays"
        top = (resized["fScreenY"] - resized["fScreenHeight"] / 2, was["fScreenY"] - was["fScreenHeight"] / 2)
        assert top[0] == pytest.approx(top[1], abs=SCREEN_TOLERANCE), "the top edge stays"
        check_on_the_panel_page(menu, resized)
    finally:
        put_back(menu, was)


# a key binding row of the showcase's Bindings page, the search that shows it alone on the page (its rows past the
# window's height), and a key pressed or a mouse button clicked while it waits, with the value it is taken as
PICKS = [
    pytest.param("Keyboard and gamepad", "both", "end", 35, id="virtual-key"),
    pytest.param("Scan code", "iScanCode:Bindings", "end", 207, id="scan-code"),
    pytest.param("Mouse button", "iMouse:Bindings", "middle", 258, id="mouse-button"),
]


def show_binding(menu, query):
    """The showcase's Bindings page filtered to a key binding row, which the Key bindings section has below the fold."""
    menu.select(CONFIG_SPEC_SHOWCASE, list(BINDINGS))
    menu.call("search", query=query)


@pytest.mark.parametrize(("query", "id", "pressed", "value"), PICKS)
def test_a_key_binding_row_picks_the_key_pressed(cursor, menu, query, id, pressed, value):
    show_binding(menu, query)
    cursor.click("setting", id)
    if pressed in ("left", "right", "middle"):
        cursor.mouse.click(pressed)
        menu.state()
    else:
        cursor.tap(pressed)
    picked = cursor.wait_for(lambda: (row := menu.setting(id=id))["dirty"] and row, f"{id} picking {pressed}")
    assert picked["value"] == value


@pytest.mark.parametrize("clear", ["right click", "Delete"])
def test_a_right_click_or_delete_on_a_key_binding_row_clears_it(cursor, menu, clear):
    show_binding(menu, "Scan code")
    id = "iScanCode:Bindings"
    assert menu.setting(id=id)["value"] != 0
    cursor.move_to("setting", id)
    if clear == "Delete":
        cursor.tap("delete")
    else:
        cursor.mouse.click("right")
        menu.state()
    cleared = cursor.wait_for(lambda: (row := menu.setting(id=id))["dirty"] and row, f"{id} cleared")
    assert cleared["value"] == 0
