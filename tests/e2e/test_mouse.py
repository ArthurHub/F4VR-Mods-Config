"""The menu worked with the mouse and the keyboard on flat Fallout 4, through devbench's keys, mouse buttons and menu
cursor as the game reads the real ones: the open and minimize keys, clicks on the title bar, the tree, a row and the
footer, the help line under the cursor, typing in the search field and in a text input's row, Esc as Back, a drag of the
title bar moving the window and of a corner resizing it, a key binding's row picking the key pressed and clearing it,
an MCM hotkey's row and the MCM Hotkeys entry picking a key that a Save binds in MCM, which runs the hotkey, and a key
picked for the open key opening the menu."""

import json

import pytest

import target
from conftest import CONFIG_SPEC_SHOWCASE, MCM_SHOWCASE
from cursor import Cursor, combo_keys, middle
from devbench import console, console_number, open_menus, read_text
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

# the keys the tests press, which reach every mod and the game too, as Page Down and Page Up: no key another mod opens
# its menu with, as DearModdingUI does with End, and none the game binds
# the key the minimize key is set to for its test, by its virtual-key code, as devbench's Shift makes no chord with
# it: Page Down, or Page Up where Page Down opens the menu
MINIMIZE_KEYS = ("34", "33")
# the keys a key binding's row picks, in order, by devbench's name, their virtual-key code and their scan code: the next
# where MCM says another mod's hotkey holds one, which a test does not take from it
FREE_KEYS = (("pageDown", 34, 209), ("pageUp", 33, 201))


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


# the open key's row on the menu's own Panel page
OPEN_KEY = "openKey"


def test_a_key_picked_for_the_open_key_and_saved_opens_the_menu(cursor, menu):
    menu.select(target.current().mod, ["Panel"])
    row = menu.setting(id=OPEN_KEY)
    try:
        menu.call("search", query=plain(row["text"]))
        key = pick_free_key(cursor, menu, lambda: cursor.click("setting", OPEN_KEY))
        cursor.wait_for(lambda: menu.setting(id=OPEN_KEY)["value"] == str(key[1]), f"the open key picking {key[0]}")
        menu.save()
        menu.close_all()
        cursor.tap(key[0])
        cursor.wait_for(lambda: menu.state()["menu"]["open"], f"{key[0]} opening the menu")
    finally:
        if not menu.state()["menu"]["open"]:
            menu.open()
        menu.select(target.current().mod, ["Panel"])
        menu.set(OPEN_KEY, row["value"])
        menu.save()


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
# window's height), and what is pressed while it waits: a key of FREE_KEYS, taken as its virtual-key code or its scan
# code, or a mouse button with the value it is taken as
PICKS = [
    pytest.param("Keyboard and gamepad", "both", "key", 1, id="virtual-key"),
    pytest.param("Scan code", "iScanCode:Bindings", "key", 2, id="scan-code"),
    pytest.param("Mouse button", "iMouse:Bindings", "middle", 258, id="mouse-button"),
]

# the buttons of the warning dialog that asks before a key MCM holds is picked: Bind anyway for one of the game's
# controls, which a test takes, and Replace for another mod's hotkey, which it cancels. MCM is asked while its calls are
# there, so whether a key asks depends on the game and its mods
BIND_ANYWAY = "Bind anyway"
REPLACE = "Replace"
CANCEL = "Cancel"


def pick(cursor, menu, pressed):
    """
    Press a key or click a mouse button while a row waits for one. Where the dialog asks about a key MCM holds, take it
    for a control of the game, and cancel it for another mod's hotkey. Returns whether the key was taken.
    """
    if pressed in ("left", "right", "middle"):
        cursor.mouse.click(pressed)
        menu.state()
    else:
        cursor.tap(pressed)
    asking = {t["key"] for t in cursor.targets()["targets"] if t["kind"] == "button"}
    if REPLACE in asking:
        cursor.click("button", CANCEL)
        return False
    if BIND_ANYWAY in asking:
        cursor.click("button", BIND_ANYWAY)
    return True


def pick_free_key(cursor, menu, wait):
    """
    Make a row wait, with wait, and pick the first key of FREE_KEYS no other mod's hotkey holds; returns it, and skips
    the test where each is held.
    """
    for key in FREE_KEYS:
        wait()
        if pick(cursor, menu, key[0]):
            return key
    pytest.skip(f"other mods' hotkeys hold each of {[key[0] for key in FREE_KEYS]}")


def show_binding(menu, query):
    """The showcase's Bindings page filtered to a key binding row, which the Key bindings section has below the fold."""
    menu.select(CONFIG_SPEC_SHOWCASE, list(BINDINGS))
    menu.call("search", query=query)


@pytest.mark.parametrize(("query", "id", "pressed", "value"), PICKS)
def test_a_key_binding_row_picks_the_key_pressed(cursor, menu, query, id, pressed, value):
    show_binding(menu, query)
    if pressed == "key":
        value = pick_free_key(cursor, menu, lambda: cursor.click("setting", id))[value]
    else:
        cursor.click("setting", id)
        if not pick(cursor, menu, pressed):
            pytest.skip(f"another mod's hotkey holds the {pressed} button")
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


def test_escape_steps_back_and_opens_no_pause_menu(cursor, menu, game):
    show(menu, "Switchers")
    cursor.tap("escape")
    cursor.wait_for(lambda: menu.page()["page"] != "Switchers", "Back from the Switchers page")
    assert menu.state()["menu"]["open"]
    assert "PauseMenu" not in open_menus(game), "the menu keeps Esc from the game"


def test_escape_cancels_the_wait_of_a_key_binding_row(cursor, menu):
    show_binding(menu, "Scan code")
    id = "iScanCode:Bindings"
    was = menu.setting(id=id)
    cursor.click("setting", id)
    cursor.tap("escape")
    # the key after Esc is no longer the row's
    cursor.tap(FREE_KEYS[0][0])
    row = menu.setting(id=id)
    assert row["value"] == was["value"] and not row["dirty"], "Esc cancels the wait"
    assert menu.page()["page"] == BINDINGS[-1], "Esc while a row waits is no Back"


# a text input row of the showcase's Text inputs page that starts empty, and a text typed into it
TEXT_ROW = "Empty text"
TYPED = "Typed on flat"


def test_a_text_input_row_takes_the_text_typed(cursor, menu):
    show(menu, "Text inputs")
    row = menu.setting(TEXT_ROW)
    assert row["value"] == ""
    cursor.click("setting", row["id"])
    # the field takes the text typed once it is active, a frame or two after its editor opens: a character before is lost
    cursor.wait_for(lambda: menu.state()["editor"] == {"kind": "keyboard", "setting": row["id"]}, "the text field open")
    menu.state()
    menu.state()
    cursor.type(TYPED)
    cursor.tap("enter")
    typed = cursor.wait_for(lambda: (r := menu.setting(id=row["id"]))["dirty"] and r, "the text typed set")
    assert typed["value"] == TYPED


# MCM's hotkeys: the MCM showcase's pages with hotkey rows (its front page, and one page under it), the MCM Hotkeys
# entry and its switch of the hotkeys that have a key alone, and what a hotkey with no key shows
MCM_HOTKEY_PAGES = ([], ["Buttons, text input and others"])
HOTKEYS_ENTRY = "ModsConfigFO4_McmHotkeys"
# the mod's hidden menu with MCM's keybind calls, which it opens as a game session starts: a game entered by a coc from
# the main menu starts none, and its hotkeys are read-only
MCM_HOST = "ModsConfigFO4_McmHost"
BOUND_ONLY = "boundOnly"
NO_KEY = "None"
# the MCM showcase's hotkey that the MCM Hotkeys entry alone shows whose console command gives the player a bottle cap,
# the cap's form, and how long MCM takes to run it after its key
CAP_HOTKEY = "TestHotkeyCap"
CAP = "f"
CAP_TIMEOUT = 5


def hotkey(menu, id, mod=None):
    """A hotkey's row of the page shown by its id, and on the MCM Hotkeys entry by the mod it names too."""
    for row in menu.rows():
        if row["kind"] == "hotkey" and row["id"] == id and (mod is None or row["modName"] == mod):
            return row
    raise AssertionError(f"the page has no hotkey {id!r}")


def unbound(menu, mod=None):
    """The rows of the page shown of the hotkeys with no key, on the MCM Hotkeys entry those of a mod alone."""
    return [row for row in menu.rows() if row["kind"] == "hotkey" and row["value"] == NO_KEY and (mod is None or row["modName"] == mod)]


def bound_keycode(game, id):
    """The key MCM's Keybinds.json binds to a hotkey of the MCM showcase, 0 for none."""
    text = read_text(game, "data", "MCM/Settings/Keybinds.json")
    keybinds = json.loads(text).get("keybinds", []) if text else []
    found = [k for k in keybinds if k.get("modName", "").lower() == MCM_SHOWCASE.lower() and k.get("id", "").lower() == id.lower()]
    return found[0].get("keycode", 0) if found else 0


def require_mcm_calls(game):
    """Skip a test that binds a hotkey where the menu has no MCM calls to bind it with."""
    if MCM_HOST not in open_menus(game):
        pytest.skip("MCM's keybind calls are not there, as in a game a coc from the main menu entered: load a save")


def bind(cursor, menu, game, row, path):
    """
    Pick a free key for a hotkey with no key on its row, shown alone by a search of its text as the rows can be below the
    fold, save it and check MCM bound it. Returns the key.
    """
    id, mod = row["id"], row["modName"] or None
    menu.call("search", query=plain(row["text"]))
    key = pick_free_key(cursor, menu, lambda: cursor.click("hotkey", id, path))
    cursor.wait_for(lambda: hotkey(menu, id, mod)["value"] != NO_KEY, f"{id} picking {key[0]}")
    menu.save()
    assert cursor.wait_for(lambda: bound_keycode(game, id) == key[1], f"MCM binding {id}"), "Keybinds.json has the key"
    return key


def unbind(cursor, menu, game, row, path, shown):
    """
    Clear a hotkey's key with Delete on its row and save, so MCM's memory and its file have no key for it, as before:
    shown shows its page first, the search of its text with it.
    """
    id, mod = row["id"], row["modName"] or None
    shown()
    menu.call("search", query=plain(row["text"]))
    if hotkey(menu, id, mod)["value"] == NO_KEY:
        return
    cursor.move_to("hotkey", id, path)
    cursor.tap("delete")
    cursor.wait_for(lambda: hotkey(menu, id, mod)["value"] == NO_KEY, f"{id} cleared")
    menu.save()
    assert cursor.wait_for(lambda: bound_keycode(game, id) == 0, f"MCM unbinding {id}")


def test_an_mcm_hotkey_row_picks_a_key_and_the_save_binds_it(cursor, menu, game):
    require_mcm_calls(game)
    # a hotkey of the showcase with no key, as the test leaves it: one the player bound keeps its key
    for page in MCM_HOTKEY_PAGES:
        menu.select(MCM_SHOWCASE, page)
        if rows := unbound(menu):
            try:
                bind(cursor, menu, game, rows[0], None)
                return
            finally:
                unbind(cursor, menu, game, rows[0], None, lambda: menu.select(MCM_SHOWCASE, page))
    pytest.skip("every hotkey of the MCM showcase has a key, which the test would not put back")


def show_entry(menu):
    menu.select(HOTKEYS_ENTRY)


def test_a_hotkey_bound_in_the_mcm_hotkeys_entry_runs_on_its_key(cursor, menu, game):
    require_mcm_calls(game)
    show_entry(menu)
    row = hotkey(menu, CAP_HOTKEY, MCM_SHOWCASE)
    if row["value"] != NO_KEY:
        pytest.skip(f"{CAP_HOTKEY} has the key {row['value']}, which the test would not put back")
    caps = console_number(game, f"player.GetItemCount {CAP}")
    try:
        key = bind(cursor, menu, game, row, [MCM_SHOWCASE])
        # MCM runs a hotkey in the game, with no menu open
        menu.close_all()
        cursor.tap(key[0])
        cursor.wait_for(lambda: console_number(game, f"player.GetItemCount {CAP}") == caps + 1, "the hotkey giving a cap", CAP_TIMEOUT)
    finally:
        given = console_number(game, f"player.GetItemCount {CAP}") - caps
        if given > 0:
            console(game, f"player.RemoveItem {CAP} {int(given)}")
        if not menu.state()["menu"]["open"]:
            menu.open()
        unbind(cursor, menu, game, row, [MCM_SHOWCASE], lambda: show_entry(menu))


def test_the_mcm_hotkeys_switch_shows_the_hotkeys_with_a_key_alone(cursor, menu):
    menu.select(HOTKEYS_ENTRY)
    was = menu.setting(id=BOUND_ONLY)["value"]
    unbound = [row["id"] for row in menu.rows() if row["kind"] == "hotkey" and row["value"] == NO_KEY]
    assert unbound, "the showcase has hotkeys with no key"
    try:
        if was:
            cursor.click("setting", BOUND_ONLY)
            cursor.wait_for(lambda: not menu.setting(id=BOUND_ONLY)["value"], "the switch off")
        shown = lambda: {row["id"] for row in menu.rows() if row["kind"] == "hotkey" and row["shown"]}
        assert set(unbound) <= shown(), "off, every hotkey is shown"
        cursor.click("setting", BOUND_ONLY)
        cursor.wait_for(lambda: menu.setting(id=BOUND_ONLY)["value"], "the switch on")
        assert not (set(unbound) & shown()), "on, no hotkey without a key is shown"
        assert not menu.setting(id=BOUND_ONLY)["dirty"], "the switch is written at once"
    finally:
        if menu.setting(id=BOUND_ONLY)["value"] != was:
            cursor.click("setting", BOUND_ONLY)
