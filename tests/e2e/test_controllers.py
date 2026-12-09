"""The menu worked with the controllers, through devbench's input tool as the game reads the real ones: the opening
gesture, the trigger on rows and on the color editor, the help line under the ray, Back on the grip, the thumbstick
scrolling and stepping, the pointing hand's controls kept from the game, a drag of the panel's corner resizing it, and
a mod given Favorites first in the tree."""

import pytest

from conftest import CONFIG_SPEC_SHOWCASE
from controllers import Pointer
from devbench import console_number
from devbench.vr import handedness, set_handedness
from menu import Menu, plain

pytestmark = pytest.mark.vr

DETAILED = "Detailed Examples"

# the menu's own config spec, the ids of its Panel page's size, and of its Categories page's rows: one for each mod by
# its name, and from how many mods the tree is grouped
OWN_SPEC = "ModsConfigFO4VR"
PANEL_WIDTH = "fPanelWidth:Panel"
PANEL_HEIGHT = "fPanelHeight:Panel"
CATEGORY_ID = "category."
CATEGORIES_MIN_MODS = "categoriesMinMods"

# the devbench tool ROCK registers once a game is loaded, which tells it is loaded
ROCK_TOOL = "rock"


@pytest.fixture
def pointer(game, menu):
    """The primary hand's ray on the open menu, the devices handed back after the test."""
    with Pointer(game, menu) as pointer:
        yield pointer


def show(menu, page):
    menu.select(CONFIG_SPEC_SHOWCASE, [DETAILED, page])


def test_the_gesture_opens_and_closes_the_menu(game, report):
    menu = Menu(game)
    menu.close_all()
    with Pointer(game, menu) as pointer:
        pointer.gesture()
        pointer.wait_for(lambda: menu.state()["menu"]["open"], "the menu open")
        pointer.gesture()
        pointer.wait_for(lambda: not menu.state()["menu"]["open"], "the menu closed")


def test_the_trigger_selects_a_page_and_sets_a_switcher(pointer, menu):
    show(menu, "Switchers")
    pointer.press("tree", CONFIG_SPEC_SHOWCASE, [DETAILED, "Sliders"])
    pointer.wait_for(lambda: menu.page()["page"] == "Sliders", "the Sliders page shown")
    show(menu, "Switchers")
    row = menu.setting("No help")
    pointer.press("setting", row["id"])
    changed = menu.setting(id=row["id"])
    assert changed["value"] is (not row["value"]) and changed["dirty"]


def test_the_help_line_has_the_help_of_the_row_under_the_ray(pointer, menu):
    show(menu, "Switchers")
    row = next(row for row in menu.rows() if row["kind"] == "setting" and row["help"])
    pointer.point_at("setting", row["id"])
    help_line = menu.state()["helpLine"]
    assert help_line["onRow"] and help_line["text"].startswith(plain(row["text"])), help_line
    # the footer left of its buttons is the help line itself, no row: the line has the session's status
    discard = pointer.target("button", "Discard")
    pointer.aim(discard["x"] - 200, discard["y"] + discard["height"] / 2)
    help_line = menu.state()["helpLine"]
    assert not help_line["onRow"] and help_line["text"] == "No unsaved changes", help_line


def test_the_trigger_opens_the_color_editor_and_the_grip_gives_the_color_back(pointer, menu):
    show(menu, "Colors")
    row = menu.setting("Light color")
    pointer.press("setting", row["id"])
    assert menu.state()["editor"] == {"kind": "color", "setting": row["id"]}
    red = pointer.target("colorChannel", "Red")
    pointer.aim(red["x"] + 2, red["y"] + red["height"] / 2)
    pointer.trigger()
    assert menu.setting(id=row["id"])["value"].startswith("{ rgb = [0,"), "the left of the Red track is no red"
    pointer.grip()
    assert menu.state()["editor"] is None
    back = menu.setting(id=row["id"])
    assert back["value"] == row["value"] and not back["dirty"], "Back gives the color back"


def test_the_grip_steps_back_only_with_the_ray_on_the_panel(pointer, menu):
    show(menu, "Switchers")
    pointer.point_at("section", menu.row(kind="section", text=next(r["text"] for r in menu.rows() if r["kind"] == "section"))["text"])
    pointer.grip()
    pointer.wait_for(lambda: menu.page()["page"] != "Switchers", "Back from the Switchers page")
    left_at = menu.page()["page"]
    pointer.away()
    pointer.grip()
    assert menu.page()["page"] == left_at, "a grip with the ray off the panel is the game's"


def test_the_thumbstick_scrolls_the_list_under_the_ray(pointer, menu):
    show(menu, "Choices")
    first = next(row for row in menu.rows() if row["kind"] == "setting")
    pointer.point_at("setting", first["id"])
    assert pointer.scroll("page")[0] == 0
    pointer.stick(0, -1, 400)
    assert pointer.scroll("page")[0] > 0, "down scrolls the page"
    tree = pointer.target("tree", CONFIG_SPEC_SHOWCASE, [DETAILED, "Choices"])
    pointer.aim(tree["x"] + tree["width"] / 2, tree["y"] + tree["height"] / 2)
    tree_before = pointer.scroll("tree")[0]
    pointer.stick(0, -1, 400)
    assert pointer.scroll("tree")[0] > tree_before, "down scrolls the tree"


def test_the_thumbstick_steps_the_slider_and_the_stepper_under_the_ray(pointer, menu):
    show(menu, "Sliders")
    slider = menu.setting("From -100 to 100 by 5")
    pointer.point_at("setting", slider["id"])
    # a slider steps after the ray has been on its row a moment
    pointer.wait_for(lambda: (pointer.stick(1, 0), menu.setting(id=slider["id"])["dirty"])[1], "the slider stepped")
    assert menu.setting(id=slider["id"])["value"] == slider["value"] + 5
    show(menu, "Choices")
    stepper = next(row for row in menu.rows() if row["kind"] == "setting" and row["type"] == "stepper")
    options = [option["value"] for option in stepper["options"]]
    pointer.point_at("setting", stepper["id"])
    pointer.wait_for(lambda: (pointer.stick(1, 0), menu.setting(id=stepper["id"])["dirty"])[1], "the stepper stepped")
    assert options.index(menu.setting(id=stepper["id"])["value"]) == options.index(stepper["value"]) + 1


def test_the_pointing_hand_turns_the_player_only_with_the_ray_off_the_panel(pointer, menu, game):
    show(menu, "Switchers")
    heading = next(row for row in menu.rows() if row["kind"] == "section")
    pointer.point_at("section", heading["text"])
    angle = console_number(game, "player.GetAngle Z")
    pointer.stick(1, 0, 400)
    assert console_number(game, "player.GetAngle Z") == pytest.approx(angle, abs=0.5), "the stick on the panel is the menu's"
    pointer.away()
    pointer.stick(1, 0, 400)
    assert console_number(game, "player.GetAngle Z") != pytest.approx(angle, abs=0.5), "off the panel the stick turns the player"


def panel_size(menu):
    """The panel's size in the mod's config, as the corner drag writes it."""
    return tuple(float(menu.call("config", section="Panel", key=key)["value"]) for key in ("fPanelWidth", "fPanelHeight"))


def test_a_drag_of_the_corner_resizes_the_panel_and_writes_its_size(pointer, menu):
    was = panel_size(menu)
    # the grip's square takes a press only where no control is, and the footer's Save covers its top left
    grip = pointer.target("grip", "bottomRight")
    pointer.aim(grip["x"] + grip["width"] * 0.8, grip["y"] + grip["height"] * 0.8)
    # right and down, away from the panel's top left corner, which stays: a positive yaw turns the controller left
    pointer.drag(pitch=-3.0, yaw=-4.0)
    try:
        size = pointer.wait_for(lambda: (s := panel_size(menu)) != was and s, "the panel's size written")
        assert size[0] > was[0] and size[1] > was[1], f"the drag made the panel larger: {was} -> {size}"
        # the Panel page shows the size the drag wrote, with nothing to save
        menu.select(OWN_SPEC, ["Panel"])
        width, height = menu.setting(id=PANEL_WIDTH), menu.setting(id=PANEL_HEIGHT)
        assert width["value"] == pytest.approx(size[0], abs=0.01) and not width["dirty"]
        assert height["value"] == pytest.approx(size[1], abs=0.01) and not height["dirty"]
    finally:
        menu.select(OWN_SPEC, ["Panel"])
        menu.set(PANEL_WIDTH, was[0])
        menu.set(PANEL_HEIGHT, was[1])
        menu.save()


def test_a_mod_given_favorites_is_first_in_the_tree(pointer, menu):
    menu.select(OWN_SPEC, ["Categories"])
    row = menu.setting(id=CATEGORY_ID + CONFIG_SPEC_SHOWCASE)
    min_mods = menu.setting(id=CATEGORIES_MIN_MODS)
    try:
        # a list of any size is grouped by category with 0
        menu.set(CATEGORIES_MIN_MODS, 0)
        menu.set(row["id"], "Favorites")
        menu.save()
        show(menu, "Switchers")
        categories = [t for t in pointer.targets()["targets"] if t["kind"] == "category"]
        assert categories and categories[0]["key"] == "Favorites", f"Favorites is the first category: {[t['key'] for t in categories]}"
        # the selected mod's category is opened, its row under Favorites and over the next category
        targets = pointer.targets()["targets"]
        # a mod's own row has no path, its pages' rows have theirs
        showcase = next(t for t in targets if t["kind"] == "tree" and t["key"] == CONFIG_SPEC_SHOWCASE and "path" not in t)
        below = categories[1]["y"] if len(categories) > 1 else float("inf")
        assert categories[0]["y"] < showcase["y"] < below, "the showcase is under Favorites"
        # the ray on Favorites says how a mod is put there
        pointer.point_at("category", "Favorites")
        help_line = menu.state()["helpLine"]
        assert help_line["onRow"] and "Categories page" in help_line["text"], help_line
    finally:
        menu.select(OWN_SPEC, ["Categories"])
        menu.set(row["id"], row["value"])
        menu.set(CATEGORIES_MIN_MODS, min_mods["value"])
        menu.save()


def test_the_offhand_points_when_the_player_is_left_handed(game, menu):
    # ROCK sets bLeftHandedMode:VR back to off as it is written, so the player cannot be made left-handed with it
    if ROCK_TOOL in game.tools():
        pytest.skip("ROCK is loaded, and it holds bLeftHandedMode:VR off")
    was = handedness(game)
    other = "left" if was == "right" else "right"
    with Pointer(game, menu) as pointer:
        set_handedness(game, other, owner=pointer.hands.owner)
    try:
        with Pointer(game, menu) as pointer:
            assert pointer.primary == other
            show(menu, "Switchers")
            row = menu.setting("No help")
            pointer.press("setting", row["id"])
            assert menu.setting(id=row["id"])["dirty"], "the primary hand of a left-handed player presses"
    finally:
        with Pointer(game, menu) as pointer:
            set_handedness(game, was, owner=pointer.hands.owner)
