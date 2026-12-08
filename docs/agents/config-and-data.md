# Config, data and showcases

## The config file

[data/config/ModsConfigFO4.toml](../../data/config/ModsConfigFO4.toml) is the one config both builds embed (`IDR_CONFIG`). Each game writes it on first run to its own folder: `Documents\My Games\Fallout4VR\Mods_Config\ModsConfigFO4VR\ModsConfigFO4VR.toml` in VR, `Documents\My Games\Fallout4\Mods_Config\ModsConfigFO4\ModsConfigFO4.toml` on flat. It has the keys of both games: a key or a section only one game reads says "VR only" or "Flat only" in its comment, and the other game keeps it in its file unread. The framework migrates an older `ModsConfigFO4VR.ini` into VR's.

To add a key:

1. A member in `Config.h` and a read in `Config::loadConfigInternal()` (`config[SECTION]["key"].value_or(default)`).
2. The key in the shipped TOML: floats with a decimal point (`1.0`), strings quoted. A key one game alone reads says so first in its comment, "VR only." or "Flat only.".
3. The setting in the mod's own config spec, `data/mod/ModsConfigFO4/Config/ModsConfigFO4/spec.json`, one for both games: a row one game alone has takes `"visibleWhen": { "game": "vr" }` or `"flat"`. Its texts are `$` tokens of the panel's texts, `"$ownSpec.panel.scale"` with `ownSpec.panel.scale` in [ModsConfigFO4_en.txt](../../data/strings/ModsConfigFO4_en.txt), named by the key's section and name; a text worded otherwise on flat is its `.flat` key. What is not a text and differs by game is `{ "vr": "...", "flat": "..." }` (its `modName`, its files' paths, the banner). A unit test checks, as each game reads it, that every spec setting is a shipped key with the shipped value as its default.
4. Bump `iVersion` in `[Debug]` so users' files migrate; move a renamed or retyped key in `updateConfigToLatestVersionCustom`. Version 2 moved VR's main section `[ModsConfigFO4VR]` to `[Main]`; flat had no release before it.

The file hot-reloads at the start of the next frame, on the game thread; an override loads on its setter's thread. `loadConfigInternal()` only reads values: apply anything that calls the engine from `onFrameUpdate()` or a config subscriber.

## Sections

- `[Main]`: VR's open binding and Back (`kBackBinding`, an `any`-hand binding that fires only on the pointing hand: `input::controllers().check(binding, hand)`); flat's open keys, `sOpenMenuKey` and `sOpenMenuPad`, and its minimize key, `sMinimizeMenuKey`, as a key binding's text, `Ctrl+121`, `274+275+271`, read into `model::KeyCombo`; both games' `bPauseMenuEntry`, read once in `onGameLoaded`, as the framework's entry has no removal; `bHighlightHelp` (cleared by `Config::saveHelpOpened` on the first Help); `sLanguage`, the language of the panel's own texts, empty for the game's; and `aRecentMods`, the mods the front page lists under Recent, written by `Config::saveRecentMods` as each mod is shown: an array of `[modName, page, page under it]`.
- `[Panel]`: both games' `fTreeWidth`, which a drag of the gap beside the tree writes on flat through `Config::saveTreeWidth`, `iCategoriesMinMods`, from how many mods the tree is grouped, and `iBackgroundOpacity`. VR's size (`fPanelWidth`, `fPanelHeight`), which a drag of the panel's bottom right corner writes through `Config::savePanelSize`, scale, placement, move binding (`kMoveBinding`, a long grip press; Back is a tap), follow smoothing and recenter. Flat's window as shares of the screen (`fScreenWidth`, `fScreenHeight`, `fScreenX`, `fScreenY`), which a drag of it writes through `Config::saveFlatPanel`, and `fTextSize`.
- `[Pointer]`: VR's ray, its mark, scroll speed, press pulse; read into an `imgui::PointerStyle` each frame.
- `[Gamepad]`: flat's `fCursorSpeed` and `fScrollSpeed`, the sticks' speeds, given to the framework's `imgui::setGamepadCursor`.
- `[Developer]`: Developer tools on/off, the front page filter (`attention` / `all` / `one`) and its fold, written by `Config::saveDeveloper`.
- `[Debug]`: the framework's keys, some of them VR only.

The player's categories are in `Categories.toml` beside the config, which only the mod's own config spec writes (its file `categories`): one key per mod by `modName`.

## The mod's Data tree

Each package is `data/mod/`, what both games ship, and its own game's folder, `data/mod-vr/` or `data/mod-flat/`, beside the DLL. A file is in one of the three: `data/mod/` has `ModsConfigFO4\Categories.json` and the menu's own config spec; each game's folder has its assets under its DLL's name (`Textures\ModsConfigFO4VR`, `Textures\ModsConfigFO4`), where the framework looks for them. VR's `Meshes\ModsConfigFO4VR\f4cf\` and `Textures\ModsConfigFO4VR\f4cf\` are the framework's assets: ship them as they are, refreshed from `external/F4VR-CommonFramework/mod-template/` when the framework updates. The mod's own assets go beside them. `Categories.json` is the shipped table of category names and of known mods' categories. The template's NIF button atlases are left out on purpose: the UI is ImGui plus primitive-drawn vrui buttons.

## Showcases

Both live in the `data/showcase/` Data tree, ship as one optional developer archive, are loaded by a unit test and rendered page by page by the render tests. Add to them whatever a new commit reads or draws, and install them to try a change in the headset.

**Config spec showcase:** `data/showcase/ModsConfigFO4/Config/ModsConfigFO4_Showcase/`
- Pages: General (one of each setting kind plus the common patterns), Detailed Examples (one kind per page: controls, look, behavior), Mistakes last. Values are in a TOML and an INI beside `spec.json`. A Files-page setting lives in an unshipped `My Games` file; `invalid.toml` holds deliberately invalid values.
- A unit test checks that its TOML has each setting's default (activation-sphere keys excepted).
- Textures in `data/showcase/Textures/ModsConfigFO4_Showcase/` are uncompressed DDS written by `tools/gen_config_spec_showcase_textures.py`: edit the image there and rerun it. Activation sphere assets are copied from the framework's `mod-template`.
- Its renders are the pictures of the [showcase walkthrough](../for-mod-authors/showcase.md) (`tools/gen_docs_renders.py`). A new page gets a row in that script's table and a section in the walkthrough.

**MCM showcase:** `data/showcase/MCM/Config/ModsConfigFO4_McmShowcase/`
- Every MCM row kind in every look, one kind per page, and only what MCM itself supports (the config spec showcase covers what the schema adds).
- `keybinds.json` backs its hotkey rows. `lib.swf` holds the Images page's images, written by `tools/gen_mcm_showcase_lib.py`: edit the image there and rerun it.
