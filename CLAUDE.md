# CLAUDE.md

Mods Config FO4 VR (`ModsConfigFO4VR`) is a C++23 F4SE plugin for Fallout 4 VR, built on the [F4VR Common Framework](external/F4VR-CommonFramework/README.md): a shared in-game configuration menu. A mod ships a declarative JSON config spec or already has an MCM menu, and the player edits the mod's real settings in VR. Every change waits for an explicit Save; a mod that registers through the native API gets live preview.

- Design: [docs/design/](docs/design/README.md), the mod as it stands. What is left to build and the open questions: [mod-plan.md](docs/design/mod-plan.md).
- Components and their traps: [docs/agents/components.md](docs/agents/components.md). Read a component's row before changing it.
- Player and author docs: [docs/README.md](docs/README.md) with `faq.md`, `changelog.md` and `translating.md` (for translators) beside it, [docs/for-mod-authors/](docs/for-mod-authors/README.md) (the guide, the showcase walkthrough, MCM compatibility, the native API, the AI agent prompts that write a config spec and connect a DLL), and `docs/nexus.md` and `docs/nexus-flat.md`, the VR and flat Nexus pages in BBCode. A change a player or an author sees updates them.

## Build and test

```bash
cmake --preset default                                    # VS 2026; the vs2022 preset for VS 2022
cmake --build --preset release                            # or debug / tracy / package
cmake --preset flat && cmake --build --preset flat-release   # flat Fallout 4's ModsConfigFO4.dll in build-flat/
ctest --test-dir build -C Release --output-on-failure     # the unit tests
build/tests/Release/ModsConfigFO4VR_linked_tests "<test name>"   # one test
```

- Prerequisites, presets, copying the DLL and data to the game, the config spec checker the framework carries (`tools/config-spec-check/`, with the panel's English beside its exe), packaging and CI: [docs/agents/build.md](docs/agents/build.md).
- Catch2 unit tests in `tests/linked/<src area>/` cover the game-free code, built of the framework's test pieces; the pytest tests in [tests/e2e/](tests/e2e/README.md) drive the running game and are run by hand, in VR or with `--flat` on flat Fallout 4 (what differs is in `tests/e2e/target.py`; a test of what only VR has is marked `vr`). Before adding or writing a test, read [docs/agents/testing.md](docs/agents/testing.md).
- After editing code, run `pre-commit run --files <changed files>`: it formats `src/` and `tests/` with clang-format and runs the repo's checks.

## Code style

- camelCase variables and functions, PascalCase types; all project code in `namespace mods_config`.
- Log with the framework's `logger::trace/debug/info/warn/error`.
- Widely used includes go in the precompiled header [src/PCH.h](src/PCH.h).

## Source layout

The entry point [src/ModsConfigFO4.cpp](src/ModsConfigFO4.cpp) is a `ModBase` subclass (global `g_modsConfig`) implementing the framework's lifecycle hooks: `onModLoaded`, `onGameLoaded`, `onGameSessionLoaded`, `onFrameUpdate`.

- `src/ModsConfigFO4.*`, `src/Config.*`: the mod and its own config. The game side of the menu: `src/GameMenuBase.*`, what both builds share (the panel on the framework's `imgui::PanelSurface`, in VR in the world with its wrist buttons and on flat a window the mouse moves and resizes with the badge of the minimized panel; textures, the shell, the config's writes), `src/GameMenu.*` in VR (the pointer, haptics and `src/AdjustInWorld.*`, tuning a transform in the world), and `src/FlatGameMenu.*` on flat (the keys a hotkey's row picks and the gamepad). On flat the menu also opens from its entry in the pause menu's Settings, the framework's `game::PauseMenuEntry`. The CMake build leaves out the other game's files.
- `src/menu/`: the menu controller, the menu's game-free decisions, and `MenuPort`, the game side it asks, which `GameMenu` and `FlatGameMenu` implement and a test records. A drag of the flat window, of the VR panel's corner or of the gap beside the tree is written at once, through the controller, which drops a pending edit of the Panel page's row it wrote.
- `src/ui/`: the Full panel and its parts, drawn with ImGui. Nothing in it knows the game, so a test draws it. Its controls (text, marks and icons, frames, buttons, dialogs, sliders, steppers, dropdowns and their lists, text inputs, the search field, the page's rows and headings, the tree's rows, the panes, the title bar, the footer, and the targets devbench reads) are the framework's [`imgui::controls`](external/F4VR-CommonFramework/src/core/imgui/controls/README.md), `controls::` in the mod (`Drawing.h`); the mod keeps what knows a setting, a store or a config spec. `GameMenu` sets their theme, the framework reads the thumbstick for them, and a Back goes to `controls::get().back()` first. Wrapped text goes through `controls::paragraph` or `drawWrappedText`, never ImGui's `PushTextWrapPos`, which breaks no Chinese or Japanese and knows no kinsoku.
- `src/model/`: the settings model (`ConfigDefinition.h`, see [docs/design/model.md](docs/design/model.md)), the `Store` interface, the setting value rules by setting type (`SettingValues.h`: equality, canonical text, invalid reasons, reading from JSON; a new setting type adds its case there), and game-free helpers: conditions, choice options, choices whose options set other settings (`OptionSets.h`), files of a folder, the CommonFramework values, the search of the mods' names (`Search.h`), keys and key bindings by F4SE's codes, with their chords and names (`Keys.h`), the mods' categories and the rows of the Categories page, a dynamic page the menu's own client gives (`Categories.h`), the unsaved changes of a page the tree marks and what a folded section's heading counts (`UnsavedPages.h`), the line a loaded mod has in the log, its pages and settings (`ModSummary.h`; a config spec's problems are listed one by one at debug level alone).
- `src/spec/`: config specs: the loader, the store, TOML and INI files, live copies. The loader (`ConfigSpecLoader`) reads the root and the pages, and hands each part to its own file: `ContentSpec` (the rows of a `content`, in two passes: items, then conditions and ids), `RequirementSpec` (schema version and required plugins), `StorageSpec` (files and storage), `SettingSpec` (setting rows), `ChoiceOptionsSpec` (a choice's options), `FrameworkTypeSpec` (the `cf.*` value options), `ActionSpec` (buttons and actions), `ConditionSpec` (conditions and warnings), `ActivationSphereSpec` (`cf.activationSphere`). They share the reading state and helpers of `ConfigSpecReading.h`, which only they include. `PageContentReader.h` is the public side: a loaded config spec keeps a reader in `Mod::pageContent`, and `readPageContent` reads the content a mod's client gives a page against it.
- `src/mcm/`: MCM mods: the loader, the store, ModSettings, keybinds, the MCM Hotkeys entry of flat, SWF images, FallUI translations.
- `src/api/`: the native API. `ModsConfigFO4Api.h` is the client header, which mods copy as is and the framework carries a copy of: keep both copies identical, which pre-commit checks. `FRIKApi.h` is FRIK's header: never edit it.
- `src/devbench/`: the mod's devbench tool.

## Config, data and look

- [data/strings/ModsConfigFO4_en.txt](data/strings/ModsConfigFO4_en.txt) is the panel's English by key, which the code shows with `common::text("<key>")`, `common::formatText` and `common::pluralText` (`<key>.one` / `<key>.other`), and the menu's own config spec as `$ownSpec.*` tokens: a new text the player sees adds its key there ([Panel texts](docs/agents/components.md)), and to each translation the mod ships, `data/strings/ModsConfigFO4_<language>.txt` (UTF-8). The build and the packaging write them into the game's `Interface\Translations` under the build's name, `ModsConfigFO4VR_<language>.txt` in VR and `ModsConfigFO4_<language>.txt` on flat, where the DLL reads them (`model::PANEL_TEXTS_NAME`); the DLL embeds none.
- `PanelTextsTests` runs the framework's texts checks (`F4CF::test_texts`): each translation against the English, and the keys of `src/` and the menu's own `spec.json` against the English, both ways. They find a key by its string literal, so a key is written whole in the call, never put together at runtime, and a key-like literal in a comment counts as a use.
- [data/config/ModsConfigFO4.toml](data/config/ModsConfigFO4.toml) is the mod's shipped config, one for both games' builds. Before adding or changing a key, read [docs/agents/config-and-data.md](docs/agents/config-and-data.md).
- `data/mod/` is the mod's game `Data` tree both games ship, with the menu's own config spec, one for both games (a `game` condition and texts by game where they differ), and `data/mod-vr/` and `data/mod-flat/` each game's own, packaged beside the DLL; `data/showcase/` holds the config spec and MCM showcases. Add to the showcases what a new commit reads or draws ([config-and-data.md](docs/agents/config-and-data.md)).
- The panel's look is the design system in [docs/design/design-system/](docs/design/design-system/README.md); [src/Theme.h](src/Theme.h) is generated from its tokens by `tools/gen_theme.py` there: change the tokens and regenerate. The framework's default `imgui::Theme` is these tokens, which the generator checks: a token of a theme field changes in the framework's defaults too. The drawing reads the theme that is set, `look().space2` and `colors().accent` (`Drawing.h`), so devbench's `theme` action tunes the whole panel; only the mod's own layout (`NAV_WIDTH`, `CONTROL_WIDTH`, ...) is read as a `theme::` constant, and `gen_theme.py` fails on a constant of a theme field read in `src/`. The VR interaction: [VR interaction](docs/design/architecture.md#vr-interaction); each control's look and behavior is its design system component.

## Framework and dependencies

- `external/F4VR-CommonFramework` is a git submodule. Its [CLAUDE.md](external/F4VR-CommonFramework/CLAUDE.md) maps each subsystem to its README: read the matching README before using a subsystem.
- vcpkg's baseline is pinned to `5cd4931b18d49c77074703cf293a7837ac7506fa`, the framework's own, which CommonLibF4 builds with: keep it, unless CommonLibF4 is verified to build with the new one.

## Agent skills

### Issue tracker

Track issues and specs in GitHub Issues. Read `docs/agents/issue-tracker.md` before working with tickets.

### Triage labels

Use the five default triage roles. Read `docs/agents/triage-labels.md` before applying triage labels.

### Domain docs

Use a single-context layout. Read `docs/agents/domain.md` before exploring domain concepts or architectural decisions.
