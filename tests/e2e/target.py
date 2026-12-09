"""The build of the mod a run tests: Fallout 4 VR's by default, flat Fallout 4's with --flat, and what differs between
the two. The conftest chooses it in its pytest_configure, before any test module is imported; read it through current()
at call time, as a name imported from here before then would keep the default."""

from dataclasses import dataclass

from devbench.testing import Dependency


@dataclass(frozen=True)
class Target:
    """
    What a run needs of one game's build: the mod's name, the other mods its tests drive, and what the report shows.
    """

    vr: bool
    # the mod's name: its own config spec as the menu lists it, its log, and lowercased its devbench tool
    mod: str
    # the config specs the menu must list and have available, the mod's own first
    config_specs: tuple[str, ...]
    # the other mods' devbench tools the tests call, with their actions
    requires: tuple[Dependency, ...]
    # the files a Save can write that only this game has, as DEVBENCH.backup lists them
    backup: tuple[tuple[str, str], ...]
    # the render target dumped when a test fails (None: no picture)
    picture: int | None
    title: str

    @property
    def tool(self) -> str:
        return self.mod.lower()

    @property
    def log(self) -> str:
        return f"{self.mod}.log"


VR = Target(
    vr=True,
    mod="ModsConfigFO4VR",
    config_specs=("ModsConfigFO4VR", "FRIK", "ImmersiveFlashlightVR"),
    # the live preview tests read their config overrides through each mod's config action
    requires=(Dependency("frik", actions=["config"]), Dependency("immersiveflashlightvr", actions=["config"])),
    backup=(("mygames", "FRIK_Config/*"),),
    # the lit frame: the panel in the world
    picture=6,
    title="Mods Config FO4 VR",
)

FLAT = Target(
    vr=False,
    mod="ModsConfigFO4",
    config_specs=("ModsConfigFO4",),
    requires=(),
    backup=(),
    # flat's lit frame has no known index yet
    picture=None,
    title="Mods Config FO4",
)

# a live setting of the menu's own Panel page that both games' pages have, for the tests of its own client
OWN_LIVE_SETTING = ["Panel", "iBackgroundOpacity"]

_current = VR


def choose(flat):
    """
    Set the build the run tests, flat's or VR's, and return it.
    """
    global _current
    _current = FLAT if flat else VR
    return _current


def current():
    return _current
