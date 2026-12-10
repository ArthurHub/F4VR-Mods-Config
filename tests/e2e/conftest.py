"""The session the end-to-end tests run in. devbench's pytest plugin enters the game (a new one in CTest, or the one
loaded), checks the mod's build (and in VR FRIK and Immersive Flashlight), backs up the files a Save writes and writes
the report; this conftest chooses the build tested (VR's, or flat's with --flat), and adds the mods the menu must list,
the menu itself, and a picture of the panel at the end of each test."""

import re
from pathlib import Path

import pytest

from devbench import DevbenchError, ModTool, close_dialogs
from devbench.games.fallout4 import ANY_CELL
import target
from devbench.testing import Area, Config
from menu import Menu

pytest_plugins = ["devbench.testing"]

ROOT = Path(__file__).resolve().parents[2]

# the MCM test set: the MCM mods of the author's Mad God Overhaul list, by their modName
TEST_SET = [
    "AutoEat",
    "Chemfluence AI Combat Dynamics",
    "FallUI",
    "FallUIWorkbench",
    "NPCs Use Items",
    "SS2",
    "UnlimitedSurvivalMode",
    "WorkshopFramework",
    "XDI",
]
# the mods of the test set a run needs, as the sweep of any run covers what the rest repeats: SS2's globals and
# properties, FallUI's ModSettings, text inputs and translations, XDI's floats; the rest are swept and measured when
# installed
REQUIRED_MCM = ["SS2", "FallUI", "XDI"]
MCM_SHOWCASE = "ModsConfigFO4_McmShowcase"
CONFIG_SPEC_SHOWCASE = "ModsConfigFO4_Showcase"
# the markers of the tests of what only VR has, which a flat run leaves out, and of what only flat has, which a VR
# run leaves out
VR_ONLY = "vr"
FLAT_ONLY = "flat"


def checkout_version():
    """The mod's version in this checkout's CMakeLists.txt, which the deployed build must report."""
    return re.search(r"^set\(VERSION ([^)]+)\)", (ROOT / "CMakeLists.txt").read_text(encoding="utf-8"), re.MULTILINE).group(1)


def devbench_config(build):
    """
    The plugin's config for a build of the mod, VR's or flat's.
    """
    return Config(
        game="fallout4",
        vr=build.vr,
        tool=build.tool,
        version=checkout_version,
        # every file the tests can make a Save write: MCM's ModSettings and hotkeys, the config specs' files in Data,
        # and the mods' files in My Games (the game's own folder)
        backup=[
            ("data", "MCM/Settings/*"),
            ("data", "ModsConfigFO4/Config/*/*"),
            ("mygames", "Mods_Config/**"),
            *build.backup,
        ],
        log=build.log,
        # a game started from the main menu is in CTest, an empty test cell; a game already loaded runs where it is, as
        # the tests need no cell of their own
        cell="CTest",
        cells=ANY_CELL,
        # the areas, by the file of their tests, in the order they run and the page shows them. Each file's tests carry
        # its marker (-m <marker>); perf runs only when asked for, a flat run leaves out the tests marked vr, and a VR run
        # those marked flat (pytest_collection_modifyitems)
        areas={
            "test_showcase.py": Area("Showcase walkthrough", "showcase"),
            "test_navigation.py": Area("Navigation", "navigation"),
            "test_rows.py": Area("Rows", "rows"),
            "test_search.py": Area("Search", "search"),
            "test_session.py": Area("The editing session", "session"),
            "test_dialog.py": Area("The dialog", "dialog"),
            "test_mcm_keep_revert.py": Area("MCM Keep and Revert", "mcm"),
            "test_live_preview.py": Area("Live preview", "live"),
            "test_controllers.py": Area("Controllers", "controllers"),
            "test_keyboard.py": Area("Keyboard", "keyboard"),
            "test_mouse.py": Area("Mouse and keys", "mouse"),
            "test_sweep.py": Area("Sweep", "sweep"),
            "test_perf.py": Area("Perf", "perf"),
        },
        requires=list(build.requires),
        title=build.title,
        picture=build.picture,
    )


# VR's; this conftest's pytest_configure sets flat's for --flat, before the plugin's reads it
DEVBENCH = devbench_config(target.current())


FULL = "full"


def asked_for(config, marker, file):
    """
    Whether a run asks for an area that runs whole only when asked: a `-m` that names its marker or full, or the
    run naming its test file.
    """
    expression = config.getoption("markexpr") or ""
    return marker in expression or FULL in expression or any(file in arg for arg in config.args)


def pytest_addoption(parser):
    parser.addoption("--flat", action="store_true", help="test flat Fallout 4's build, ModsConfigFO4, rather than VR's")


@pytest.hookimpl(tryfirst=True)
def pytest_configure(config):
    """
    Choose the build tested, before devbench's plugin reads DEVBENCH and any test module is imported, and add the
    markers this conftest gives.
    """
    global DEVBENCH
    DEVBENCH = devbench_config(target.choose(config.getoption("flat")))
    config.addinivalue_line("markers", f"{FULL}: every test, perf and the whole sweep of every mod included")
    config.addinivalue_line("markers", f"{VR_ONLY}: a test of what only VR has, which a flat run leaves out")
    config.addinivalue_line("markers", f"{FLAT_ONLY}: a test of what only flat has, which a VR run leaves out")


def pytest_itemcollected(item):
    """
    Mark every test full, so `-m full` selects them all.
    """
    item.add_marker(FULL)


def _deselect(config, items, marker):
    """
    Leave out the tests that carry a marker.
    """
    left_out = [item for item in items if item.get_closest_marker(marker)]
    if left_out:
        config.hook.pytest_deselected(items=left_out)
        items[:] = [item for item in items if not item.get_closest_marker(marker)]


def pytest_collection_modifyitems(config, items):
    """
    Leave out the perf tests unless a run asks for them, by a `-m` that names perf or full, or by naming test_perf.py:
    they hold each state for seconds, and measure best right after the game starts. A flat run leaves out the tests
    marked vr, and a VR run those marked flat, whatever it asks for.
    """
    _deselect(config, items, FLAT_ONLY if target.current().vr else VR_ONLY)
    if not asked_for(config, "perf", "test_perf"):
        _deselect(config, items, "perf")


def listed_mods(bench):
    """The mods the menu lists, by their name."""
    return {mod["name"]: mod for mod in ModTool(bench, target.current().tool).call("mods")["mods"]}


def _check_installed(bench):
    """Stop the run when a mod the tests need is not listed, or is listed but not available: the required mods of the
    test set, the showcases and the config specs."""
    listed = listed_mods(bench)
    config_specs = list(target.current().config_specs)
    missing = [name for name in [*REQUIRED_MCM, MCM_SHOWCASE, CONFIG_SPEC_SHOWCASE, *config_specs] if name not in listed]
    if missing:
        pytest.exit(f"the menu does not list {', '.join(missing)}: install them", returncode=2)
    unavailable = [f"{name} ({listed[name]['notAvailable']})" for name in REQUIRED_MCM + config_specs if listed[name]["notAvailable"]]
    if unavailable:
        pytest.exit(f"not available: {', '.join(unavailable)}", returncode=2)


@pytest.fixture(scope="session")
def game(game):
    """The plugin's game (in CTest or the cell loaded, the mod's build checked, the files backed up), with every mod the
    tests need listed; the menu is closed, its changes discarded, before the plugin puts the files back."""
    _check_installed(game)
    yield game
    Menu(game).close_all()


@pytest.fixture(scope="session")
def test_set(game, report):
    """The mods of the MCM test set this run has: the required ones, and each other one the menu lists and can show.
    The report notes the ones left out."""
    listed = listed_mods(game)
    absent = [name for name in TEST_SET if name not in listed or listed[name]["notAvailable"]]
    if absent:
        report.note(f"Not installed or not available, so neither swept nor measured: {', '.join(absent)}.")
    return [name for name in TEST_SET if name not in absent]


def _picture(menu, report, nodeid):
    """Save a picture of the panel for the report, while it is shown."""
    state = menu.state()
    if not state["menu"]["open"] or state["menu"]["minimized"]:
        return
    path = report.picture(nodeid, label="the panel")
    try:
        menu.call("snapshot", path=str(path))
    except DevbenchError as error:
        print(f"no picture of the panel: {error}")


@pytest.fixture
def menu(game, report, request):
    """The menu, open with nothing selected, and closed after the test with its changes discarded; the report gets a
    picture of the panel as the test left it. A mod's dialog that popped up since is closed first."""
    report.dialogs.extend(close_dialogs(game))
    menu = Menu(game)
    menu.close_all()
    menu.open()
    yield menu
    _picture(menu, report, request.node.nodeid)
    menu.close_all()
