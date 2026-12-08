# Flat Fallout 4

Mods Config is built for flat Fallout 4 as well: the same source makes a second DLL, `ModsConfigFO4.dll`, which runs in `Fallout4.exe` on 1.10.163, 1.10.984 and 1.11.240. The rest of the design docs holds on flat; this page has what differs.

## The shape

- **Two DLLs from one source.** The framework's `F4CF_RUNTIME` picks the game: `VR`, the default, or `FLAT`, which the `flat` presets build in `build-flat/`. CommonLibF4VR puts VR's struct layouts in at compile time (`PlayerCharacter` is 0x12B0 bytes in VR, 0xE10 flat), so one build can't read both games.
- **One flat DLL for every flat runtime.** CommonLibF4VR resolves 1.10.163, 1.10.984 and 1.11.240 in one build ([Runtimes and addresses](#runtimes-and-addresses)).
- **VR code stays out of the flat build.** The framework's `src/vr/` and the mod's VR-only files (`GameMenu`, `AdjustInWorld`, FRIK's API) are left out of the flat build, and the flat-only files (`FlatGameMenu`, `McmHost`) out of VR's. A shared file guards its VR lines with `#ifdef ENABLE_FALLOUT_VR`. The headers of `src/vr/` stay on the include path, so a shared file includes the framework's `core/` headers: VR code it reaches fails to link on flat, not to compile.
- **The menu is shared.** `ui/`, `model/`, `spec/`, `menu/` and `mcm/` don't know the game. The game side is behind `MenuPort`: `GameMenuBase` has what doesn't depend on where the panel is, and `GameMenu` in VR and `FlatGameMenu` on flat add the panel and its input.
- **One config for both.** Both builds embed `data/config/ModsConfigFO4.toml`, with the keys of both games, each marked "VR only" or "Flat only" where the other game ignores it; its main section is `[Main]`. Each game writes its own copy, under its own `My Games` folder. The menu's own config spec is one too, in `data/mod/`: its pages, sections and rows of one game have a `game` condition (each game its own Panel page), and its names, files and banner are texts by game. The `Data` tree is in three folders: `data/mod/` what both games ship, `data/mod-vr/` and `data/mod-flat/` each game's own.
- **One config spec of a mod for both.** A config spec's `myGames` root is the running game's `My Games` folder (`config::myGamesPath()`), and MCM's DLL is `mcm.dll` on flat.
- **A setting of the other game is shown, not edited.** The loader marks a controller binding, a haptic and every row of an activation sphere `onlyIn` VR, as they do nothing without VR's controllers, and a `keyBinding` flat, as VR reads no keys. In the other game the row is read-only, its help starts with "(VR only)" or "(flat only)", and a Save keeps its value as the file has it. On flat a haptic's Play is disabled, and a transform's editor has no Adjust in world.
- **One client header for both.** `modsConfigDll()` and `modsConfigF4SEName()` give the host's DLL and F4SE plugin name of the running game, told by its exe, so a client DLL built for both games finds the menu in each. The API's version is the same in both.
- **One version and one changelog.** Each release ships both packages, each to its own Nexus page, and CI builds and tests both builds.

## Names

| What | VR | Flat |
| --- | --- | --- |
| Player-facing title, Nexus page | **Mods Config FO4 VR** | **Mods Config FO4**, a page of its own |
| CMake `NAME`, DLL, F4SE plugin name | `ModsConfigFO4VR` | `ModsConfigFO4` |
| Config file | `My Games\Fallout4VR\Mods_Config\ModsConfigFO4VR\ModsConfigFO4VR.toml` | `My Games\Fallout4\Mods_Config\ModsConfigFO4\ModsConfigFO4.toml` |
| Build folder | `build/` | `build-flat/` |

The data root `Data/ModsConfigFO4`, the Papyrus script `ModsConfigFO4`, the namespace and the client header are the same in both.

## The menu on the flat screen

### The window

- The panel is a dedicated, interactive canvas, a window on the screen. `[Panel]` keeps it as shares of the screen: `fScreenWidth` (0.7), `fScreenHeight` (0.75), and its center, `fScreenX` and `fScreenY` (0.5).
- Its layout is drawn at a scale of the screen's height alone, the size VR's 16 units take at 0.667 of it, times `fTextSize` (1, from 0.6 to 1.6), so a larger window has more room for its rows (the framework's `imgui::flatPanelWindow`, which its `PanelSurface` places the window with). The panel's many sizes in pixels don't scale with a theme, so a fixed layout drawn at a scale is what keeps it whole. The canvas is rasterized at that scale, a supersample from 0.5 up, so its text is sharp at any resolution. The least layout is VR's least panel, 16 by 10 units.
- **Move and resize** ([WindowGrip](design-system/project/components/WindowGrip/README.md)): the framework's `imgui::setWindow`. A left press that no item takes moves the window, with no popup or dialog open: the gaps between rows, the panes' backgrounds, the padding, the title bar's empty part. The grip of a bottom corner, 32 pixels along each side, resizes it. It is kept wholly on the screen and at least its least size. The release writes the four shares at once (`Config::saveFlatPanel`): a drag has no Save. No drag starts while a hotkey's row waits for a key, which a mouse button picks.
- **The tree's width** ([PaneSplitter](design-system/project/components/PaneSplitter/README.md)): the 16-pixel gap between the tree and the page drags the tree's width between its limits, and the release writes `fTreeWidth` in the frame update. The panel shows the tree narrower where the page beside it would have less than 9 units, down to 4, in VR too.
- **The Panel page** of the flat config spec has `Text size`, the background's opacity, the open key with its gamepad box, and a **Size and place** section: `Width`, `Height`, `Horizontal place`, `Vertical place` and `Tree width`, live sliders that wait for Save. **Reset size and place**, the menu's own client's `resetWindow`, applies the defaults and hands them over as pending edits. A drag while the menu shows its own config spec reads its values again and hands each written value to its row, so a pending edit of it is dropped with its preview.

### Input

- The game's cursor is ImGui's mouse, the wheel scrolls, Esc is Back, and keys and typed text come from the game's window, as in VR. Ctrl+F starts the search field's edit (the framework's `controls::SearchField::shortcut`, which `FullPanel::setSearchShortcut` turns on), while no text field, popup, drag or row edit takes the keys. ImGui never gets Escape on flat. With a gamepad, the framework moves the cursor by the right stick (`MenuCursor::SetCursorPos`), scrolls and steps a slider or a choice by the left (`InputSource::thumbstickSide`, as VR's thumbstick), and makes A and RT the left button and X the right one, at the speeds of `[Gamepad]` (`imgui::setGamepadCursor`); X clears a hotkey row's key as a right click does (`HotkeyRows`, from the game's queue), and Y starts the search field's edit as Ctrl+F does; B is Back (`FlatGameMenu::backPressed`), except while a row waits for a key, where B is the key. There are no wrist buttons, haptics, FRIK quick launch or Adjust in world.
- While a canvas takes the input, the framework's input menu, `F4CF_<mod name>_Input`, is open: at the main menu's depth, above it and the pause menu, with the cursor, modal, unpaused. The game's input queue is read in the processing of `MenuControls`, `PlayerControls` and `PlayerCamera`, as DearModdingUI does: the canvas's buttons, typed characters and thumbsticks are stopped, and a key pressed then stays stopped until it is released. Mouse moves pass, as they move the cursor. `game::GameInput` gives the mod the keys of the queue, read before they are stopped.
- A menu above the input menu that shows the cursor, is modal or pauses switches the canvases' input off, but the bar of button hints (`ButtonBarMenu`). Any menu that takes input while the panel is shown, at any depth, minimizes it: a message box, the console, DearModdingUI's `DearModdingUI_Menu`, Fusion's `FUSIONUI_CursorMenu` (whose overlay draws over every menu), but not the pause menu and the main menu, which the panel opens over; its closing restores the panel (the framework's `PanelSurface`, through the panel's minimize and restore handlers). A restore while that menu is open keeps the panel minimized. Another framework mod's panel, as Cheats Tools', has an input menu at the same depth: the panel opened or restored last takes the input, and the other minimizes, once both mods are built on this framework. The log names the menu.
- **The open key**, `sOpenMenuKey` (`[Main]`, Home, as F10 is often a shader injector's), does what VR's gesture does: opens the menu while no game menu takes input, asks to close an open one, and restores a minimized one. It is a key binding's text, so it keeps the Shift, Ctrl and Alt held, and opens only with those held. `sOpenMenuPad` is the gamepad's, a button or a chord, LS-A by default, which no control of the game is (its buttons reach the game too): its last button pressed while the others are held (`GameInput::isHeld`). The keyboard's is passed over while a text field takes the typing. A row that waits for a key refuses either, by the whole key with what is held. The game keeps running, as in VR, so a live change is seen.
- **Minimize** hides the panel and keeps its unsaved changes. `sMinimizeMenuKey` (`[Main]`, Shift-Home) minimizes an open menu and restores a minimized one, and does nothing while it is closed; it is passed over while a text field takes the typing or a row waits for a key. A badge at the top right of the screen, at the panel's scale, stands in for the wrist buttons: the title, the shown mod's unsaved or invalid changes as the footer says them, and the open keys that restore it, the gamepad's while one is connected, or the pause menu with none. It takes no input, and is hidden while a game menu takes input.
- **The pause menu's entry**: `MODS CONFIG FO4` in the pause menu's Settings, after the game's categories (the framework's `game::PauseMenuEntry`), opens the menu over the pause menu, which stays open and paused; closing the menu returns to it. A press calls the mod on the game thread at the next frame. The title screen has no entry. `bPauseMenuEntry` (`[Main]`, on) turns it off; it is read as the game starts, as the framework's entry, once added, stays for the session.

### Drawing and the frame

- The framework draws in the game's UI pass, as DearModdingUI does, with no swapchain hook: a hidden menu of its own, always open at the HUD's depth and taking no input, draws the canvases when the pass asks whether it renders, and `CursorMenu`'s same function draws them under the cursor while it shows.
- The ImGui frame is built on the frame tick and drawn into the canvas's texture, as in VR; the UI pass draws the latest. The frame tick is a call in `Main::OnIdle` redirected from `DemoteQueuedActors`, VR's place in the frame: once a frame on the main thread, in menus and while paused, before the frame is drawn. Its site is a fixed offset per runtime (`OnIdle` + 0x210 on 1.10.163, + 0x492 on 1.10.984 and 1.11.240), its callee checked before writing, in CommonLibF4VR's `FlatHookSites` beside `VRHookSites`.

### MCM hotkeys

- MCM mods show through the same bridge as in VR. Their hotkeys, keys, mouse buttons and gamepad buttons on flat, are bound in the menu; VR's stay read-only. The framework's `GameInput` reads a gamepad's buttons as F4SE's codes 266 to 281, by CommonLibF4's `F4SE::InputMap::GamepadMaskToKeycode`.
- MCM adds its keybind calls, `root.mcm`, to any `MainMenu.swf` F4SE sees load. `McmHost` is a hidden menu of the mod's with `MainMenu.swf`, loaded by the game's own `LoadMovie`, which F4SE hooks (CommonLib's `LoadMovieEx` loads past F4SE, and gets no `root.mcm`). It is opened as each game session starts, as a load closes every menu, so the calls work with the pause menu closed.
- A key can be picked in a loaded game: not at the title screen, not without `root.mcm`, and not in a new game while MCM holds none of the keys its file has, where a Save would write the file with the new key alone. A press on a hotkey's box waits for the next key or mouse button 3 to 8, with its modifiers unless the hotkey's `allowModifierKeys` says no, as MCM's menu reads it. A modifier alone keeps the wait, and Esc cancels it. While a row waits, `HotkeyRows::lockClicks` takes the frame's mouse buttons from ImGui (`SetKeyOwner` with `LockThisFrame`), so a click is the picker's key and presses nothing else.
- A key MCM holds, asked with `GetKeybind`, is asked about in a warning dialog before it is picked: a control of the game, found by the key alone, with **Bind anyway**, and another hotkey with **Replace**.
- Save makes MCM's own calls as its menu does: `ClearKeybind(key, modifiers)`, then `ClearKeybind(mod, id)` for no key, else `RemapKeybind`, falling back to `SetKeybind`. `OnMCMClose()` writes `Keybinds.json` at once, and the menu reads it again. A key MCM refuses stays picked, with the reason, and the Save fails with "MCM did not bind 1 hotkey".
- **MCM Hotkeys** is a tree entry of every MCM mod's hotkeys, which `MenuController::setMods` adds where `MenuSetup::mcmHotkeys` is on, flat alone (`mcm::hotkeysEntry`). It is an MCM mod named `ModsConfigFO4_McmHotkeys`, in `Interface`, hidden while no mod has a hotkey: a section per folder of `Data\MCM\Config` whose `keybinds.json` has one, named as the tree lists its mod and sorted so, but a mod the tree has as not available. Its rows are in the file's order, each named by the mod's own MCM row of it, else its `desc`, else its id; a mod a config spec covers has no MCM rows by then, so its are named by `desc`. Each row names its mod (`Hotkey::modName`, its folder), and the store reads the keybinds of every mod its rows name and keeps a picked key by mod and id. Its changes wait for Save / Discard (`writesChangesAtOnce` is false for it alone). It is built as the mods are set, so its texts stay in the panel's language of then until the game restarts.
- A config spec's `keyBinding` is picked the same way, in `HotkeyRows`, also outside a loaded game, where MCM is not asked. The store asks `GetKeybind` (`Store::keyHolder`), and the same dialog asks; its Save writes the code to the mod's file, then `ClearKeybind(key, 0)` takes it from another mod's hotkey, and `OnMCMClose()`.

## Runtimes and addresses

- F4SE for 1.10.984 and later loads only a plugin that exports `F4SEPlugin_Version`, which it reads from the DLL mapped as data, before any of its code runs: the framework's `F4CF_PLUGIN_EXPORTS()` exports it constant-initialized, beside `F4SEPlugin_Query` and `F4SEPlugin_Load`. 1.10.163's F4SE still calls the query.
- An ID the Address Library lacks, or an ID of 0 for the running flat game, stops the plugin with the ID named, on flat as on VR. A flat address has no `VRAddressCheck`: it is tried in the flat game.
- CommonLibF4VR's 1.10.984 and 1.11.240 IDs are paired from F4SEMenuFramework's and DearModdingUI's CommonLibF4 (MIT), and each is checked in the game's exe: a function's ID lands on a function start in `.pdata` (or a leaf function), a singleton's in `.data`. A few relocations no source pairs keep only their 1.10.163 ID, and nothing on flat calls them: one is paired when a flat caller needs it.
- 1.11.x keeps 1.10.984's IDs for most code, so an ID's 1.11.x value is its 1.10.984 one unless a fourth argument overrides it: `RelocationID(f4, ng, vr, ae)`. 1.11.240's file drops the old ID of an address it moved rather than pointing it elsewhere, so a moved address fails as a missing one. Only 1.11.240's IDs are checked: F4SE also loads the DLL on the other 1.11.x builds.
- CommonLibF4VR's flat commits are on its fork's `flat-fo4` branch, offered upstream after the release.

## Test setup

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
5. A Mod Organizer 2 instance for the copy, `C:\Stuff\Fallout4\MO2 - NG`, with Address Library for F4SE Plugins (Nexus mod 47327, `version-1-10-984-0.bin`), devbench and MCM (Nexus mod 21497) 1.40 BETA 2 as mods.
6. Start it from MO2 through `f4se_loader.exe`, with Steam running.
7. The flat preset in `CMakeUserPresets.json` copies the DLL to MO2's `mods\ModsConfigFO4 - DEV`, as the VR preset copies to its own MO2.
8. The `devbench-fo4` MCP server is added to this repository (`--game fo4`, port 8930), as the devbench MCP setup has it.

1.10.163's is made the same way, in `Fallout 4 - OG`: the same six depots at their 1.10.163 manifests, with `app_377160` emptied first, as the 1.10.984 depots are there; F4SE 0.6.23 (`f4se_1_10_163.dll`) as a Root Builder mod; Address Library's `version-1-10-163-0.bin`; MCM 1.39, the last before the 1.10.984 beta; and the instance `MO2 - OG`. The flat preset copies the DLL to both instances, a `;` between their paths.

Steam's install and the copies share `Documents\My Games\Fallout4` (the INIs, the saves, the F4SE logs), unless the MO2 profile keeps its own INIs and saves.

## Left for the release

- The flat Nexus page's screenshots, `docs/assets/flat-*.jpg`, which `docs/nexus-flat.md` shows.
- Both packages published, each to its own Nexus page.
