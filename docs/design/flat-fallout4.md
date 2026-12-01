# Flat Fallout 4

Mods Config built for flat Fallout 4 as well: the same source makes a second DLL, `ModsConfigFO4.dll`, which runs in `Fallout4.exe`. The work is on the `flat-fo4` branch of this repository, of the framework submodule and of CommonLibF4VR.

## The shape

- **Two DLLs from one source.** A CMake option picks the game: VR, as today, or flat. CommonLibF4VR puts VR's struct layouts in at compile time (`PlayerCharacter` is 0x12B0 bytes in VR, 0xE10 flat), so one build can't read both games.
- **The flat DLL runs on every flat runtime.** CommonLibF4VR resolves 1.10.163, 1.10.984 and 1.11.240, the current Steam build, in one build ([milestone 5](#5-111x)).
- **VR code stays out of the flat build.** A file that is all VR is built for VR only; a shared file guards its VR lines with `#ifdef ENABLE_FALLOUT_VR`. VR-only types (`VRPlayerNodes`, `VRHookSites`) don't exist in the flat build, so VR code that reaches one fails to compile there.
- **The menu is shared.** `ui/`, `model/`, `spec/`, `menu/` and `mcm/` don't know the game. The game side is behind `MenuPort`: `GameMenu` in VR, `FlatGameMenu` on flat.
- **Each build its own config.** Flat ships `ModsConfigFO4.toml` and its own config spec of the menu, with only the flat settings; the sections both have (`[Developer]`, `[Debug]`) are in both.
- **One config spec of a mod for both.** A config spec's `myGames` root is the running game's `My Games` folder.

### The menu on the flat screen

- The panel's canvas is a window on the screen, centered at two thirds of the screen's height in VR's panel's proportions until the player moves or resizes it with the mouse; its size and place are keys of the mod's config, as shares of the screen. Its text is drawn at a scale of the screen's height times the text size, and rasterized at that scale, so it stays sharp at any resolution, and a larger window has more room for its rows.
- Mouse and keyboard: the game's cursor is ImGui's mouse, the wheel scrolls, Esc is Back, and keys and typed text come from the game's window, as in VR. A gamepad is decided after the first release. There are no wrist buttons, haptics, FRIK quick launch or Adjust in world.
- F10 opens and closes it during play (a key in the mod's config), and the game keeps running, as in VR, so a live change is seen.
- Minimize hides the panel and keeps its unsaved changes, as in VR. A small badge at the top right of the screen, where the HUD has nothing, stands in for the wrist buttons: it takes no input, and F10 restores the panel.
- A `MODS CONFIG FO4` entry in the pause menu's Settings, after its categories, opens it over the pause menu, which stays open and keeps the game paused; closing the panel returns to it. The title screen has no row.
- While the panel takes input, a menu of the framework's own shows the cursor and keeps the controls from the player.
- The framework draws in the game's UI pass, as DearModdingUI does: a hidden menu that is always open draws the canvases when the pass asks whether it renders, and a hook of the same function of the cursor menu draws them before the cursor while it is shown. No swapchain hook.
- MCM mods show through the same bridge, with MCM's `mcm.dll`. Their hotkeys, keyboard keys on flat, are bound in the menu in a loaded game, through MCM's own calls in a hidden `MainMenu.swf` of the mod's.

### Names

| What | VR | Flat |
| --- | --- | --- |
| Player-facing title, Nexus page | **Mods Config FO4 VR** | **Mods Config FO4**, a page of its own |
| CMake `NAME`, DLL, F4SE plugin name | `ModsConfigFO4VR` | `ModsConfigFO4` |
| Config file | `My Games\Fallout4VR\Mods_Config\ModsConfigFO4VR\ModsConfigFO4VR.toml` | `My Games\Fallout4\Mods_Config\ModsConfigFO4\ModsConfigFO4.toml` |
| Build folder | `build/` | `build-flat/` |

The data root `Data/ModsConfigFO4`, the Papyrus script `ModsConfigFO4`, the namespace and the client header are the same in both. The client header finds the menu by its DLL name and messages it by its plugin name, so it picks them by the running game.

## How the work is done

- As in the [work plan](mod-plan.md): one commit at a time, reviewed and tried in the game before it is committed.
- Numbers: mod `M300` on, framework `F300` on, devbench `D300` on, CommonLibF4VR `C1` on, apart from the numbers `dev` takes.
- The VR build stays as it is: every commit builds and plays in VR, and the unit tests build and pass in both builds.
- Runtimes in order: 1.10.984, then 1.10.163, then 1.11.240.
- A flat address has no `VRAddressCheck`: it is tried in the flat game. On flat, an ID the Address Library lacks stops the plugin with the ID named, as on VR (C8).
- CommonLibF4VR's commits stay in the fork while the flat build is made, and are offered upstream after the release.
- devbench tries the flat commits in the game. It is one DLL for flat and VR, not run on flat before; what breaks in it is fixed in its repository, on a `flat-fo4` branch made then.

### Test setup

Steam keeps 1.11.240. 1.10.984 and 1.10.163 are copies of the game outside Steam's folder, each with its own MO2 instance. 1.10.984's:

1. Copy `steamapps\common\Fallout 4` to its own folder: `C:\Games\steamapps\steamapps\common\Fallout 4 - NG`.
2. Open Steam's console (`steam://open/console`) and download the depots of the 1.10.984 build, one at a time. The manifests are the community guide's ([Steam guide](https://steamcommunity.com/sharedfiles/filedetails/?id=3604110005)):
   ```
   download_depot 377160 377162 5698952341602575696
   download_depot 377160 377161 7332110922360867314
   download_depot 377160 377163 8681102885670959037
   download_depot 377160 393885 5000262035721758737
   download_depot 377160 435871 7785009542965564688
   download_depot 377160 435880 366079256218893805
   ```
   Each lands in `steamapps\content\app_377160\depot_<depot>`.
3. Copy every depot folder's content over the copy. Its `Fallout4.exe` is then file version 1.10.984.0.
4. Into the copy: F4SE 0.7.2 for 1.10.984 (Nexus mod 42147, old files, "Game Version 1.10.984 required"), its `f4se_loader.exe` and `f4se_1_10_984.dll`.
5. A Mod Organizer 2 instance for the copy, `C:\Stuff\Fallout4\MO2 - NG`, with Address Library for F4SE Plugins (Nexus mod 47327, `version-1-10-984-0.bin`) and devbench as mods, and MCM (Nexus mod 21497) 1.40 BETA 2 for milestone 3.
6. Start it from MO2 through `f4se_loader.exe`, with Steam running.
7. The flat preset in `CMakeUserPresets.json` copies the DLL to MO2's `mods\ModsConfigFO4 - DEV`, as the VR preset copies to its own MO2.
8. The `devbench-fo4` MCP server is added to this repository (`--game fo4`, port 8930), as the devbench MCP setup has it.

1.10.163's is made the same way, in `Fallout 4 - OG`: the same six depots at their 1.10.163 manifests, with `app_377160` emptied first, as the 1.10.984 depots are there; F4SE 0.6.23 (`f4se_1_10_163.dll`) as a Root Builder mod; Address Library's `version-1-10-163-0.bin`; MCM 1.39, the last before the 1.10.984 beta; and the instance `MO2 - OG`. The flat preset copies the DLL to both instances, a `;` between their paths.

Steam's install and the copies share `Documents\My Games\Fallout4` (the INIs, the saves, the F4SE logs), unless the MO2 profile keeps its own INIs and saves.

## Milestones

| # | Milestone | Done when |
| --- | --- | --- |
| 1 | Two builds | `ModsConfigFO4.dll` loads in 1.10.984 and logs, devbench answers there, and the VR build plays as before |
| 2 | The menu on flat | The config spec showcase is opened by F10 and from the pause menu, edited and saved in 1.10.984 |
| 3 | MCM and the client header | The MCM showcase is edited and saved in 1.10.984, a hotkey of it bound, and the menu's own client connects (its log line, the Categories page) |
| 4 | 1.10.163 | Milestones 1–3's "done when" pass in 1.10.163 |
| 5 | 1.11.x | They pass in 1.11.240, the current Steam build |
| 6 | Release | The flat package is published |

Milestones 1 to 5 are done; the release is what is left.

### 1. Two builds

| # | Repo | Commit |
| --- | --- | --- |
| C1 | CommonLibF4VR | Upstream's fixes merged: 1.10.984 IDs, the virtual functions' slots per runtime |
| C2 | CommonLibF4VR | CI builds the flat runtimes as well as VR |
| C8 | CommonLibF4VR | On flat, an ID the Address Library lacks fails, as on VR |
| F300 | framework | `F4CF_RUNTIME`: `VR`, the default, or `FLAT`, which builds CommonLibF4VR for 1.10.163 and 1.10.984 and leaves the VR-only files out |
| F301 | framework | The shared files build for flat, their VR lines guarded |
| F302 | framework | Flat F4SE loads the plugin: its version data, the flat runtimes accepted |
| C7 | CommonLibF4VR | The flat frame tick's call site and its callee, beside `VRHookSites` |
| F303 | framework | The frame tick on flat |
| M300 | mod | The `flat` presets build `ModsConfigFO4.dll` in `build-flat/`, with the mod's VR-only files left out |
| F309 | framework | The configs' folder of `My Games` by the build's game |
| M301 | mod | The `My Games` folder and MCM's DLL by the running game |

- **C1**: the fork is 13 commits behind upstream, and two of them move virtual functions' slots, so `VRAddressCheck` runs and VR is played after the merge.
- **C8**: CommonLibF4VR's flat lookup takes the next ID when an ID is missing, so a missing ID is a wrong address with no word. It checks for an exact match, as VR's does, and stops the plugin with the ID named the first time it is resolved.
- **F300**: the framework's sources are in `core/`, both runtimes', `vr/` and `flat/`, and a build leaves out the other runtime's folder. A file of `core/` guards its few VR lines with `ENABLE_FALLOUT_VR`. The framework's docs say which runtime a subsystem has.
- **F301**: a shared file keeps its VR lines under `#ifdef ENABLE_FALLOUT_VR`: `ModBase`'s VR frame work and main-loop hook, the VR nodes, the haptic player, the compositor timing, the pointer and keyboard in the ImGui layer, devbench's `input` and `keyboard`. The draw-callback API is `render/DrawHost.h`: VR's host is the Submit hook, and flat has none until F304, so nothing draws there.
- **F302**: F4SE for 1.10.984 loads only a plugin that exports `F4SEPlugin_Version`, and calls no `F4SEPlugin_Query`. F4SE reads it from the DLL mapped as data, before any of its code runs, so it is constant-initialized: the framework's `pluginVersionData` builds it from the mod's name and version, and its `F4CF_PLUGIN_EXPORTS()` exports it beside `F4SEPlugin_Query` and `F4SEPlugin_Load`. `onF4SEPluginLoad` sets up the logging the query would have. The query, which 1.10.163's F4SE still calls, accepts 1.10.163 and 1.10.984 on flat.
- **C7, F303**: VR's tick is a call in `Main::OnIdle` at a VR offset (`VRHookSites::MainUpdateFrameTick`), whose callee is VR-only code. Flat redirects the call to `DemoteQueuedActors` in the same block, VR's place in the frame: it runs once a frame on the main thread, in menus and while paused, before the frame is drawn. The site is a fixed offset per runtime (`OnIdle` + 0x210 on 1.10.163, + 0x492 on 1.10.984 and 1.11.240), its callee checked before writing, as `VRHookSites` checks VR's. The `write_call` and its thunk are VR's. F303 puts the main-loop hook and the per-frame work behind one side per runtime, VR's updating the controllers, the VR UI and debug draw, so `ModBase` keeps none of F301's guards.
- **M300**: left out of the flat build: `GameMenu`, `AdjustInWorld`, FRIK and the haptic preview. `NAME` and `FRIENDLY_NAME` come from the runtime, flat gets its own `data/config` TOML and config spec of the menu, and `CMakeUserPresets.json.template` gets a flat copy preset.
- **F309, M301**: the framework's `config::myGamesPath()` is `My Games\Fallout4` on flat and `My Games\Fallout4VR` on VR, and its `Mods_Config` folder is `config::modsConfigPath()`; the mod reads it for a config spec's `myGames` root and names it in a live copy's path. MCM's DLL is `mcm.dll` on flat.

### 2. The menu on flat

| # | Repo | Commit |
| --- | --- | --- |
| C6 | CommonLibF4VR | The 1.10.984 IDs of the menus, the renderer, the menu cursor and the input devices |
| C9 | CommonLibF4VR | The 1.10.984 IDs of the relocations in its sources, `LoadMovieEx`'s among them |
| C10 | CommonLibF4VR | The 1.10.984 IDs of every other relocation the reference pairs |
| F304 | framework | render: the flat host of `DrawHost.h`, which draws in the game's UI pass |
| F305 | framework | imgui: a canvas on the screen |
| F306 | framework | imgui: the mouse, wheel, keys and typed text on flat, and the framework's menu while a canvas takes input |
| C11 | CommonLibF4VR | `IMenu::depthPriority` is one byte, as the game keeps it |
| C12 | CommonLibF4VR | `BSShaderManager::GetTexture`'s 1.10.984 ID, and an ID of 0 on flat fails as a missing one |
| M302a | mod | `GameMenuBase`: the game side both builds share |
| F310 | framework | imgui: a canvas dressed by a theme |
| F311 | framework | imgui: a flat canvas drawn at a scale |
| F312 | framework | imgui: a supersample under 1 |
| M302 | mod | `FlatGameMenu`, opened and closed by F10, its size a share of the screen's height |
| C5 | CommonLibF4VR | Scaleform: `GFx::Value`'s `GetElement` and `SetElement` |
| F313 | framework | Scaleform: a native event listener, and a list's entry found by its `index` and spliced in |
| M303 | mod | A `MODS CONFIG FO4` row in the pause menu opens it |
| F314 | framework | A mod's entry in the pause menu's Settings |
| M303b | mod | The pause menu's entry in Settings, by the framework |

- **C6**: the 8 headers of the menus, the renderer, the menu cursor and the input devices (`UI`, `IMenu`, `BSGraphics`, `MenuControls`, `MenuCursor`, `BSInputDeviceManager`, `BSScaleformManager`, `TaskQueueInterface`) had 89 relocations with only a 1.10.163 ID; 84 get the 1.10.984 ID F4SEMenuFramework's CommonLibF4 (MIT) pairs with it. Each is checked in 1.10.984's `Fallout4.exe`: a function's ID lands on a function start in `.pdata` (or on a leaf function, which has none, as in 1.10.163), a singleton's in `.data`. The other 5 (`BSScaleformExternalTexture::SetTexture` and `ReleaseTexture`, `BSGraphics::CreateTexture` and `LoadTextureData`, `QueueActorStartCombat`) are paired by no source and called by nothing on flat: they keep their 1.10.163 ID, missing on 1.10.984, so a call there fails (C8), and one is matched by its code when a flat caller needs it.
- **C9**: C6 covers the headers; CommonLibF4VR's own sources had 22 relocations with only a 1.10.163 ID. The 12 the same `IDs.h` pairs, and `UncacheAll` in a header C6 left out, get their 1.10.984 ID, checked in the exe as in C6: `LoadMovieEx`, which F304's menu loads its movie with, calls two of them. No source pairs the 8 Pip-Boy cursor constraint settings of `MenuCursor.cpp` or `LookupReferenceByHandle`'s 542603 (`Misc.cpp`), and nothing on flat calls them.
- **C10**: the 321 other relocations with only a 1.10.163 ID that F4SEMenuFramework's `IDs.h` pairs, across 68 files. 316 pass the exe check, 37 of them as leaf functions in both exes. Five stay 1.10.163-only: `Mod::GetLooseMod`, whose pair lands in `.data`, and `PushHUDMode`, `PopHUDMode`, `SaveDataEndian` and `SetCurrentAmmoCount`, a function start in 1.10.163 but not in 1.10.984. Libxse declares about 340 more functions that CommonLibF4VR has no declaration of; one is added when a flat caller needs it.
- 1.10.984's Address Library keeps some 1.10.163 IDs, a vtable's among them (`CursorMenu`'s 245579), so a relocation with only its 1.10.163 ID can resolve on flat. Five outside C6 do, each checked in both exes to point at the same thing: the script and console command tables (`Script.h`), the default objects (`BGSDefaultObjectManager.h`), the form type names (`TESForms.h`) and `NiNode`'s children array vtable. F304 checks `CursorMenu`'s vtable by its RTTI the same way.
- **F304** draws in two places of the UI pass, as DearModdingUI does: the render condition of a hidden menu of the framework's own, always open, which loads the game's `CursorMenu.swf` and hides it, and `CursorMenu`'s, swapped, so the canvases are under the cursor while it shows. Each draws into the render target the pass has bound, with the device from the renderer's data. The hidden menu sits at the HUD's depth and takes no input event: above the main menu, it took the main menu's input. The callback table moves out of VR's Submit hook into one both hosts draw. Another mod's panel in the same pass stacks by load order.
- **F305**: the ImGui frame is built on the frame tick and drawn into the canvas's texture, as in VR; the UI pass draws the latest. Only the world quad becomes a rectangle of the screen: the placement gives its top-left corner in screen pixels and the canvas is drawn 1:1 at its pixel size, rasterized at 1x. `render::screenSize()` is the game window's client area, the UI pass's target, for a placement that centers a canvas or sizes it by the screen.
- **F306**:
  - the framework's input menu, `F4CF_<mod name>_Input`, is open while an interactive canvas is shown and no loading screen is up: at the main menu's depth, above it and the pause menu, with the cursor, modal, unpaused. The cursor's place is `MenuCursor`'s, on the canvas under it
  - the game's input queue is read in the processing of `MenuControls`, `PlayerControls` and `PlayerCamera`, as DearModdingUI does, each event once. While a canvas takes the input its buttons, typed characters and thumbsticks are stopped, and a key pressed then stays stopped until it is released. Mouse moves pass, as they move the cursor
  - the mouse buttons and the wheel come from the queue; the wheel is a mouse button event of id `0x800` up and `0x900` down. `game::GameInput::get().wasPressed` gives a mod the keys of the queue by F4SE's code, read before they are stopped: F10, and Esc, which is only Back. ImGui never gets Escape on flat
  - keys and typed text come from the game's window, found by `Main::hwnd`, given to ImGui only while a canvas takes input, on VR too
  - a menu above the input menu that shows the cursor, is modal or pauses switches the canvases' input off, but the bar of button hints (`ButtonBarMenu`)
  - the ImGui layer and `Controls` read `imgui/InputSource.h`, one file per runtime. Devbench's `input` and `keyboard` keep their VR guards until devbench loads on flat (D300)
- **C11**: the game keeps a menu's depth in one byte at `0x64`, and the three bytes after it are padding the game leaves as it was: read as a 4-byte enum, `PauseMenu` was 267 and `CursorMenu` 276. It is a byte again, as in Ryan's CommonLibF4, and `CanAdvanceMovie` reads it with `get()`.
- F304–F306 are tried with the panel shown as the game loads, a local change that isn't committed.
- **C12**: a texture of the game, as a config spec's image, loads through `BSShaderManager::GetTexture`, which had only its 1.10.163 ID (1375091), so on 1.10.984 its address was 0 and the game crashed. No source pairs it: 1.10.984's is the one function that, as 1.10.163's, compares the path with the `ERR` and `NOR` textures, the same code throughout, at ID 2316549. An ID of 0 for the running flat game stops the plugin with the 1.10.163 ID named, as C8 does for a missing one, where it called address 0.
- **M302a**: `GameMenuBase`, a `MenuPort` of what doesn't depend on where the panel is: the textures of images, opening a file or its folder, the writes of the mod's config and the clock. `GameMenu` and `FlatGameMenu` add their panel and its input. The port's `setWristButtonsShown` is `setMinimizedShown`: what stands in for the minimized panel, the wrist buttons in VR and the badge on flat. VR plays as before.
- **F310**: `imgui::dressCanvas(canvas, theme)` gives a canvas the theme's background, border and corner radius, as `panelStyle` gives VR's vrui panel, in `core/imgui` for any mod's canvas on the screen.
- **F311**: a flat placement's `screenScale` draws a canvas at its pixel size times the scale, and `setSupersample`, 1 on flat, rasterizes it at the same scale; the framework follows a change of it. A fixed layout drawn at a scale is what keeps the panel's layout whole: its many sizes in pixels don't scale with a theme.
- **F312**: the supersample goes down to 0.5, so a panel drawn smaller than its layout, as at 1080p at two thirds of the height (0.94), is rasterized at the screen's pixels and not shrunk from 1.
- **M302**:
  - the panel is a dedicated, interactive canvas laid out at VR's size (`fPanelWidth` by `fPanelHeight` at 48 pixels a unit, 1440 by 768). `menu::flatPanelPlacement` centers it at the scale that makes it `fScreenHeight` of the screen's height (`[Panel]`, 0.667), at most 95% of the screen's width, and the supersample follows that scale. It is worked out each frame from the screen's size
  - `iOpenMenuKey` (`[ModsConfigFO4]`, 121, F10) does what VR's gesture does: opens the menu while no game menu takes input, asks to close an open one, and restores a minimized one. Esc is Back, which ends a text edit first
  - the badge is a second canvas sized to its content, at the top right at the panel's scale (`menu::flatBadgePlacement`), shown while the menu is minimized and no game menu takes input. Its content is the menu's: `PanelHandlers::drawMinimized` draws `ui::drawMinimizedBadge`, the title, the shown mod's unsaved or invalid changes as the footer says them, and the open key to restore it
  - the flat TOML and the flat config spec of the menu, on its Panel page, get `fScreenHeight` (a slider, 0.4 to 0.95), `iOpenMenuKey` (a dropdown of named keys, F1 to F12, Insert, Home, End, Page Up, Page Down, Pause) and `[Panel] iBackgroundOpacity`, VR's key
  - the Help page's controls are the flat ones (`ui::flatMenuControls`): the open key, the mouse, the wheel, Esc and typing; the title bar's Minimize says its open key shows it again
  - tests: the placements, and the flat Help page and key names
- **C5**: the pause menu's row reads and sets the list's elements, which CommonLibF4VR has no function for. DearModdingUI's CommonLibF4 pairs both IDs (`GetElement` 827659 and 2285881, `SetElement` 433707 and 2286575), each checked in 1.10.984's exe against 1.10.163's function. `HasMember`'s 1.10.984 ID came with C10.
- **F313**: `ScaleformUtils` gets `addScaleformEventListener`, a native `FunctionHandler` as an AS3 event listener, and `findScaleformListEntry` and `spliceScaleformListEntry`, a BSScrollingList's entry by its `index` and one put in at a position.
- **M303**: `PauseMenuRow` adds a `MODS CONFIG FO4` row below Settings (index 8) to the pause menu's list, `root.Menu_mc.MainPanel_mc.List_mc`, as DearModdingUI does: as the pause menu opens, a listener on each frame of its movie puts the row in while it is missing (the game fills the list after it opens, and again while open), and a listener on the list's presses tells ours by its index, `0x4D43`. The row is never moved, so MCM's and DearModdingUI's rows keep their places. A press opens the panel from the frame update, over the pause menu, which stays open and paused; closing the panel returns to it. The title screen, which loads the same movie, gets no row.
- **F314, M303b**: the entry moves into the pause menu's Settings, after the game's categories, as DearModdingUI's is by default, and into the framework as `game::PauseMenuEntry`, flat only, for any mod: `add(text, onPress)`. The categories open by their position, so an entry can only follow them; the list builds clips for the game's rows only, so it grows a `SettingsCategoryListEntry` clip and a row of its border for each entry past them. A press bubbles to the menu clip as the main list's does, and calls the mod on the game thread at the next frame. The entry's index is from the mod's name, clear of the game's, MCM's and DearModdingUI's, so two framework mods have different entries.

### 3. MCM and the client header

| # | Repo | Commit |
| --- | --- | --- |
| M304 | mod | The client header picks the DLL and plugin name by the running game |
| F307 | framework | The client header's copy, kept identical |
| M308 | mod | The config spec showcase available on flat |
| F315 | framework | `GameInput`: the keys pressed, with their modifiers |
| F316 | framework | `HiddenMenu` with a game movie the plugins' Scaleform callbacks see |
| M305a | mod | An MCM hotkey's row picks a key on flat |
| F317 | framework | Warning dialogs: a title with its tone's mark, a highlighted line |
| M305c | mod | A key the game or another hotkey holds is asked about before it is picked |
| M305b | mod | Save binds the picked keys through MCM |
| F318 | framework | A window on flat: moved and resized with the mouse |
| F319 | framework | A splitter between a panel's panes |
| M309a | mod | The panel a window on flat, kept in the config |
| M309b | mod | The tree's width dragged on flat |
| M309c | mod | The Panel page's rows of the window, and their reset |

- Showing MCM mods needs no commit of its own: M301 finds `mcm.dll`, and MCM's files and Papyrus functions are the same on flat.
- **M304**: the client header's `modsConfigDll()` and `modsConfigF4SEName()`, in place of its two constants, give the host's DLL and F4SE plugin name of the running game, told by its exe (`Fallout4VR.exe`), so a client DLL built for both games finds the menu in each. The API's version stays 2: nothing that crosses changes. The host drops its own previews by the same function.
- **M308**: the config spec showcase drops its `f4sePluginRequirements`, `ModsConfigFO4VR`, an example the menu met itself: on flat no plugin has that name, so the showcase was not available. No test client: the menu is a client of its own, connected by `ModBase` through the header, so its log line and its Categories page show the header finds the menu.
- **F315**: `GameInput::pressedKeys()` gives the frame's presses, each with the Shift, Ctrl and Alt held as it went down (`GetAsyncKeyState`, as MCM reads them), in MCM's bits 1, 2 and 4.
- **F316**: `HiddenMenu(name, gameMovie)` loads a menu's movie of the game with the game's own `LoadMovie`, which F4SE hooks, so the plugins' Scaleform callbacks run on it. CommonLib's `LoadMovieEx` loads past F4SE: a hidden `MainMenu.swf` loaded so had no `root.mcm`.
- **M305a**: MCM adds its keybind calls, `root.mcm`, to any `MainMenu.swf` F4SE sees load, and keeps its keybinds once, in mcm.dll. `McmHost`, a hidden menu of the mod's with `MainMenu.swf` (F316), opened as each game session starts, has them with the pause menu closed. In a loaded game (`whyNotBindable`: not at the title screen, not without `root.mcm`, and not in a new game while MCM holds none of the keys its file has, where a Save would write the file with the new key alone), a press on a hotkey's box waits for the next key of the keyboard or mouse button 3 to 8, with its modifiers unless the hotkey's `allowModifierKeys` is there and not 1, as MCM's menu reads it. A modifier alone keeps the wait, Esc (Back) cancels it, and the open key is refused with a reason and does not close the menu meanwhile. While it waits the panel takes the input, so the key goes to neither MCM nor the game. The picked key is a pending change of `McmStore` (the unsaved count, the tree's marks, the Exit dialog, Discard and the row's own Discard); the slot is Clear for a hotkey with a key. A key MCM holds, asked with `GetKeybind` as MCM's menu asks, has the warning mark: "Held by <its desc>" for a hotkey of any mod, and "Used by the game: <control>" for a control of the game, found by the key alone; a key picked for another row of the mod moves to the last. Elsewhere the rows are read-only, with why, and VR's stay read-only.
- **F317**: `controls::dialogTitle(title, tone)` puts the tone's mark before a dialog's title, and `dialogHighlight(text, tone)` sets what it warns of on a line of its own in the tone's color, beside `dialogText`.
- **M305c**: a key MCM holds is asked about in a red warning dialog (F317, the design system's warning dialog) before it is picked, as MCM's menu asks: a control of the game, found by the key alone, with **Bind anyway**, and another hotkey with **Replace**. Cancel and Back leave the hotkey's key as it was. The store's `hotkeyHolder` says what a key would take from, with the same rules as the row's warning.
- **M305b**: on Save the store makes MCM's own calls on `root.mcm` in `McmHost`'s movie, as MCM's menu makes them, with the hotkey's id and its mod's name as the mod's `keybinds.json` has them: `ClearKeybind(key, modifiers)` takes the key from whatever holds it, then `ClearKeybind(mod, id)` for no key, else `RemapKeybind`, falling back to `SetKeybind` for a hotkey with none. It ends with `OnMCMClose()`, which writes `Keybinds.json` at once, and reads it again. A key MCM refuses stays picked, with the reason, the rest are bound, and the Save fails with "MCM did not bind 1 hotkey". The calls are `mcm::` functions of `McmKeybindCalls.cpp`, which the tests replace (`TestKeybinds`). The FAQ and the authors' MCM page say hotkeys are bound on flat; the changelog's flat entry is M307's.
- **F318**: `imgui::setWindow(canvas, { minSize, onChanged, dragsAllowed })`, in the flat-only `flat/imgui/CanvasWindow.h`, makes an interactive canvas a window. A left press that no item takes moves it, with no popup or dialog open: the gaps between rows, the panes' backgrounds, the padding, the title bar's empty part. A press on the grip of a bottom corner resizes it: a corner 32 pixels along each side that fills the border's curve, as Dear ImGui draws a window's, in the `rule` color and in the accent while pointed or dragged. Its pixel size follows at the placement's scale, laid out again each frame of the drag. It is drawn wholly on the screen and at least its least size, whatever its placement gives, and `onChanged` hands the mod the rectangle at the start of the frame after the release.
- **F319**: `controls::paneSplitter` is the 16-pixel gap between a navigation pane and the content's pane, where a caller had `SameLine(0, space4)`. Draggable, a press on it drags the navigation pane's width between its limits, with an accent line in its middle while pointed or dragged, and says when the drag is let go.
- **M309a**: `[Panel]` of the flat config keeps the window as shares of the screen, `fScreenWidth` (0.7), `fScreenHeight` (0.667) and its center `fScreenX` and `fScreenY` (0.5), and `fTextSize` (1, from 0.6 to 1.6). `fScreenHeight` was the panel's size in VR's proportions, and is now the window's height. The text's scale follows the screen's height alone, the size VR's 16 units take at 0.667 of it, times the text size, so a larger window has more room for its rows (`menu::flatPanelWindow`). The window's least layout is VR's least panel, 16 by 10 units. A drag writes the four shares at once (`Config::saveFlatPanel`), as the front page writes its filter. No drag starts while a hotkey's row waits for a key, which a mouse button picks (`PanelHandlers::waitingForKey`).
- **M309b**: the gap between the tree and the page is F319's splitter, draggable once the panel is told what to do with the width a drag leaves (`FullPanel::setTreeResized`), which the controller does on flat. The release writes `fTreeWidth`, which flat's config gets, in the frame update (`MenuPort::saveTreeWidth`), as the Developer view is written. The panel keeps the width and shows the tree narrower where the page beside it would have less than 9 units, down to 4, in VR too; the config no longer holds it under `fPanelWidth` less 9 as it loads, as the panel's width on flat is the window's.
- **M309c**: the flat Panel page gets `Text size` in place of `Screen height`, and a **Size and place** section: `Width`, `Height`, `Horizontal place`, `Vertical place` and `Tree width`, live sliders that wait for Save, previewed through the menu's own config overrides, and **Reset size and place**, the menu's own client's `resetWindow`, which applies the defaults and hands them over as pending edits (`setPendingValue`), as a value handed over is previewed with no reload. A drag goes through the controller (`PanelHandlers::windowChanged`, `MenuController::ownValuesWritten`): it writes the file, and while the menu shows its own config spec the values are read again and each written value is handed to its row, which leaves it clean at the file's value, so a pending edit of it is dropped with its preview.

### 4. 1.10.163

- The copy of the game at 1.10.163 ([Test setup](#test-setup)).
- No commit planned: the IDs are CommonLibF4VR's, and the VM's older `std::function` on 1.10.163 is handled there, as for VR. What fails is fixed here.

### 5. 1.11.x

| # | Repo | Commit |
| --- | --- | --- |
| C3 | CommonLibF4VR | 1.11.240, a third flat runtime: the runtime, its IDs, its Address Library file, its F4SE version data |
| C4 | CommonLibF4VR | 1.11.240 IDs of every address the framework and the mod use on flat |
| F308 | framework | The flat build includes 1.11.240 and accepts it |

- 1.11.x keeps 1.10.984's Address Library IDs for most code, in the same file format, so a 1.11.x ID is 1.10.984's unless 1.11.x gave the address a new one: mostly singletons, 30 in the library. The fallback is safe because 1.11.240's file drops the old ID of an address it moved rather than pointing it elsewhere, so a moved address's old ID fails as a missing one (C8): of the 381,796 IDs both files have, each points at the same kind of thing in both exes (a function start, code inside one, `.rdata`, `.data`), but one that nothing here uses. F4SEMenuFramework's CommonLibF4 falls back the same way, a missing last ID taking the one before it.
- **C3**: `Runtime::AE`, which a build has only with 1.10.984 (`ENABLE_FALLOUT_AE` needs `ENABLE_FALLOUT_NG`). An ID's 1.11.x value is its 1.10.984 one unless a fourth argument overrides it: `RelocationID(f4, ng, vr, ae)`, `VariantID(f4, ng, vrOffset, ae)`. `IsNG()` is true on 1.10.984 and 1.11.x, and `IsAE()` marks the few 1.11.x-only places. `RUNTIME_LATEST` stays 1.10.984 beside a new `RUNTIME_LATEST_AE`. The two bad published Address Library files of 1.11.x are refused, as the unsorted 1.10.980 one is.
- **C4**: CommonLibF4VR's `AEAddressMatch` gives a fourth value to each relocation whose 1.10.984 ID 1.11.240's file lacks, with no game running: an RTTI type descriptor or vtable by its mangled name in both exes (10,742 and 167), and a singleton, function or NiRTTI by the 1.11.x ID F4SEMenuFramework's and DearModdingUI's CommonLibF4 (MIT) pair with the same 1.10.984 ID (90), checked in 1.11.240's file and exe: the same kind of thing, and data at the same distance from a known neighbor. Its RTTI IDs agree with F4SEMenuFramework's but for two of its 1.11.221 IDs that 1.11.240 renumbered. What stays unpaired is gone in 1.11.x (Creation Club) or pinned by no name (a lambda's vtable), and stops the plugin with its ID named if used. `FlatHookSites`' call site is the same on 1.11.240.
- 1.11.240 only: F4SE also loads the DLL on the other 1.11.x builds, with their IDs unchecked.

### 6. Release

| # | Repo | Commit |
| --- | --- | --- |
| M306 | mod | The flat package, and CI building both |
| M307 | mod | docs: players, mod authors, the flat Nexus page, the changelog and the design docs for flat |

- One version and one changelog for both builds: every release ships both packages, each to its own Nexus page.
- **M306**: the `flat-package` preset makes `Mods Config FO4 - v<version> - <date>.7z` in `build-flat/package/`, and the showcase archive by the flat title. The mod's `Data` tree is in three folders, a file in one: `data/mod/` what both games ship, `data/mod-vr/` and `data/mod-flat/` each game's own (its config spec of the menu, its assets). CI builds and tests both builds, side by side.
- **M307**: one set of player and author docs for both games, with a Flat Fallout 4 section in the guide and flat's answers where they differ; the flat Nexus page is a page of its own, `docs/nexus-flat.md`, whose screenshots (`docs/assets/flat-*.jpg`) are taken before it is published. The version is 1.2.0.
