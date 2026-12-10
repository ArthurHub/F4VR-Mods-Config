"""The search field of the tree: what a query finds in the mods and on the page, Back showing a filtered page whole and
the next Back ending the search, a row hidden by a condition, an MCM row found by its text from the game, and the query
the menu opens with."""

from conftest import CONFIG_SPEC_SHOWCASE, MCM_SHOWCASE
from devbench import wait_until
from menu import plain

CONDITIONS = ("Detailed Examples", "Conditions")
GAME_TEXTS = ("Text from the game",)


def search(menu, query):
    """Type a query in the search field, and return the state once the panel searched it."""
    menu.call("search", query=query)
    return wait_until(lambda: (s := menu.state()) and s["search"]["text"] == query and s, 5, interval=0.02, what=f"the search for {query!r}")


def found_in(menu, name):
    """How many rows of a mod the search shows, and None for a mod it found nothing in."""
    return next(mod for mod in menu.mods() if mod["name"] == name)["found"]


def test_a_query_finds_mods_and_rows_and_filters_the_page(menu):
    state = search(menu, "level")
    mods = menu.mods()
    assert state["search"]["matches"] == sum(mod["found"] or 0 for mod in mods), "the matches are the rows found in every mod"
    assert found_in(menu, CONFIG_SPEC_SHOWCASE), "the showcase's Conditions page has rows named Level"
    assert state["search"]["filtered"], "the menu's front page says how many settings match"

    menu.select(CONFIG_SPEC_SHOWCASE, CONDITIONS)
    page = menu.page()
    assert page["filtered"]
    # a setting whose name matches is found while its condition holds, as the selected mod's store has it, or dimmed
    # while a setting the player can show hides it; one that does not match is found as a setting that decides another's
    settings = [row for row in page["rows"] if row["kind"] == "setting"]
    assert any(row["found"] for row in settings)
    for row in settings:
        if "level" in plain(row["text"]).lower():
            assert row["found"] == (row["shown"] or row["hiddenBy"] is not None), f"{row['text']} found: {row['found']}"
        assert row["hiddenBy"] is None or (row["found"] and not row["shown"]), f"{row['text']} hidden by {row['hiddenBy']}"

    state = search(menu, "")
    assert state["search"]["matches"] == 0 and not state["search"]["filtered"]
    assert all(row["found"] is None for row in menu.rows()), "with no query no row is found or not"


def test_back_shows_the_page_whole_and_keeps_the_query(menu):
    menu.select(CONFIG_SPEC_SHOWCASE, CONDITIONS)
    assert search(menu, "level")["search"]["filtered"]

    menu.call("back")
    state = menu.state()
    assert not state["search"]["filtered"], "Back shows the page whole"
    assert state["search"]["text"] == "level", "with the query kept"
    assert menu.page()["page"] == "Conditions"

    # the next Back ends the search, as Clear does, on the same page
    menu.call("back")
    state = menu.state()
    assert state["search"]["text"] == "" and not state["search"]["filtered"], "the second Back ends the search"
    assert menu.page()["page"] == "Conditions"
    assert all(mod["found"] is None for mod in menu.mods()), "the tree is whole again"

    # and the one after goes back as with no query
    menu.call("back")
    assert menu.page()["page"] == "Detailed Examples"


def test_back_on_the_menus_front_page_ends_the_search(menu):
    assert search(menu, "level")["search"]["matches"] > 0
    menu.call("back")
    state = menu.state()
    assert state["menu"]["open"], "Back ends the search before it closes the menu"
    assert state["search"]["text"] == "", "the menu's front page is never filtered, so the first Back ends the search"


def test_a_row_that_is_not_searchable_is_found_by_its_name_only_on_its_page(menu):
    menu.select(CONFIG_SPEC_SHOWCASE, ("Detailed Examples", "Switchers"))
    search(menu, "not searchable")
    assert menu.setting("Not searchable")["found"], "its page is shown"

    # another page shown, its name finds nothing in the mod
    menu.select(CONFIG_SPEC_SHOWCASE)
    wait_until(lambda: found_in(menu, CONFIG_SPEC_SHOWCASE) is None, 5, interval=0.02, what="the row no longer found")
    menu.select(CONFIG_SPEC_SHOWCASE, ("Detailed Examples", "Switchers"))

    # its page found by its name shows it with the page's other rows
    search(menu, "switchers")
    assert menu.setting("Not searchable")["found"]


def test_a_row_a_condition_hides_is_found_dimmed_with_the_setting_that_shows_it(menu):
    menu.select(CONFIG_SPEC_SHOWCASE, CONDITIONS)
    search(menu, "in the section")
    assert menu.setting("In the section")["found"]
    assert menu.setting("Show rows")["found"], "the setting that decides its condition is shown with it"

    # its section is shown by Show rows, whose pending value the search asks of the store
    menu.set("showRows", False)
    menu.state()
    page = menu.page()
    row = next(row for row in page["rows"] if plain(row.get("text")) == "In the section")
    assert not row["shown"] and row["found"], "it is found, dimmed"
    assert row["hiddenBy"] == ["showRows"]
    assert menu.setting("Show rows")["found"]
    assert not page["hiddenByConditions"], "the page has the row, so it says nothing of what is hidden"

    menu.set("showRows", True)
    menu.state()
    row = menu.setting("In the section")
    assert row["found"] and row["hiddenBy"] is None
    assert menu.setting("Show rows")["found"], "the switch stays, so it can be turned off again"


def test_an_mcm_row_is_found_by_its_text_from_the_game(menu):
    menu.select(MCM_SHOWCASE, GAME_TEXTS)
    section = next(row for row in menu.rows() if row["kind"] == "section")
    name = plain(section["text"])
    assert "|" not in name, "the section's text is a form's name from the game"

    menu.call("select")
    search(menu, name)
    assert found_in(menu, MCM_SHOWCASE), f"the MCM showcase is found by {name!r}"
    menu.select(MCM_SHOWCASE, GAME_TEXTS)
    assert next(row for row in menu.rows() if row["kind"] == "section")["found"]


def test_the_menu_opens_with_no_query(menu):
    assert search(menu, "level")["search"]["matches"] > 0
    menu.call("close")
    menu.open()
    state = menu.state()
    assert state["search"]["text"] == "" and state["search"]["matches"] == 0
    assert all(mod["found"] is None for mod in menu.mods())
