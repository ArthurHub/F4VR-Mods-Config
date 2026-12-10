# End-to-end tests

pytest tests that drive the running game through devbench's REST port and check the result in the menu, the files, the game and the mods. Run by hand; CI has no game. They run on devbench's Python client and its pytest plugin ([devbench-client](https://github.com/ArthurHub/devbench/tree/main/clients/python)), configured by `DEVBENCH` in `conftest.py`: the plugin enters the game, checks the builds, backs up the files and writes the report; the conftest adds the mods the menu must list and the menu fixture.

A run tests Fallout 4 VR's build, or flat Fallout 4's with `--flat`. What differs between the two (the mod's name, its devbench tool and log, the config specs and other mods a run needs, the report's picture) is in `target.py`. A flat run leaves out the tests marked `vr`: the controllers, the keyboard, FRIK's and Immersive Flashlight's live preview and the session test on FRIK, the showcase's condition on a VR INI setting, and perf's FRIK cases. A VR run leaves out the tests marked `flat`: the mouse and keys.

## Requirements

- The game running with [devbench](https://github.com/ArthurHub/devbench), at the main menu or with a game loaded (or closed, with a launch command: see Running). From the main menu the run starts a new game with `coc CTest`, an empty test cell, so nothing reaches a save; a game already loaded is used in whatever cell it is, and a run there can change that save's world, as the time of day. The session test leaves with a `coc CTest`. The tests start once the game's world runs: the load's fade gone and game time moving. Flat's first new game does not start with its window in the background, so the run brings it to the front for a moment then.
- The mod deployed from this checkout: its version must be the one in `CMakeLists.txt`. In VR, FRIK and Immersive Flashlight need their devbench `config` action.
- On flat, devbench with its keyboard, mouse and typed text (its `main` at `95498aa` or later), and `alwaysActive: true` in its config: the mouse and keys reach the game with its window in the background.
- Installed: SS2, FallUI and XDI from the MCM test set (see [mcm.md](../../docs/design/mcm.md#the-mcm-test-set)), both showcases, and in VR FRIK and Immersive Flashlight. A run fails at start listing what's missing. The rest of the test set is swept and measured when installed, and skipped otherwise.
- `pip install -r tests/e2e/requirements.txt`, which pins devbench-client by commit. Working on devbench too: `pip install -e <devbench>/clients/python`.

## Running

```powershell
pytest tests/e2e                      # all but perf, the sweep one setting of each kind
pytest tests/e2e -m full              # everything: perf, and the whole sweep of every mod
pytest tests/e2e -m showcase          # one area: sweep, showcase, dialog, mcm, live, controllers, keyboard, mouse, navigation, rows, session, search
pytest tests/e2e -m perf              # perf, which runs only when asked for (or test_perf.py is named)
pytest tests/e2e -m sweep -k FallUI   # one mod's whole sweep
pytest tests/e2e -m sweep -rA         # with the skipped settings
pytest tests/e2e --flat               # flat Fallout 4's build, with the tests marked flat and without those marked vr; combines with the rest
pytest tests/e2e --e2e-restore        # only restore a crashed run's backup
pytest tests/e2e --tb=auto            # with each failure's traceback in the terminal too
```

The terminal lists each failed test with its one-line reason; the traceback, the output it printed and what the game showed are in the report.

The devbench port comes from its `runtime.json`, or `--devbench-port`. Unattended, from a closed game to a report: set the launch command (your MO2 setup, never in the conftest) and quit at the end:

```powershell
$env:DEVBENCH_LAUNCH = '"C:\Games\MO2\ModOrganizer.exe" -p Default run -e "Fallout 4 VR (F4SEVR)"'
pytest tests/e2e --devbench-quit
```

## Backup

Before changing anything, a run backs up every file a Save can write (`Data\MCM\Settings`, `Data\ModsConfigFO4\Config`, `My Games\Fallout4VR\Mods_Config` (`Fallout4` on flat), in VR `FRIK_Config`; `DEVBENCH.backup`), read through devbench so MO2's virtual files are included, into `tests/e2e/.backup/manifest.json`. After the run, changed files are restored and created ones deleted. A crashed run leaves the manifest, and the next run (or `--e2e-restore`) restores it first; the game must be running.

MCM reads its files only as the game starts, and writes a ModSetting only when the value differs from the one in its memory, so the restore leaves MCM's memory as the run left it. A test that saves an MCM change sets it back through the menu and saves again, or the next run in that game finds MCM skipping its first write of that value. A crashed run can leave it so: restart the game.

## Report

`build/e2e/<date>-<time>/index.html`: totals, the builds checked, failures, per-test results and times by area, each mod's sweep (skipped, failed, known), the perf tables (`perf.json` alongside), dialogs the run closed, and a picture of the panel at the end of each test. A failed test also gets its traceback with the output pytest captured (folded), the open menus, the lines the mod's log (`ModsConfigFO4VR.log`, `ModsConfigFO4.log` on flat) gained during it, and in VR a picture of the game's lit frame.

A setting whose failure is an open issue goes in `KNOWN` in `test_sweep.py` with the issue link; remove it when the issue closes.

## Tests

| File | Covers |
| --- | --- |
| `test_sweep.py` | Every changeable setting of the test set, showcases and config specs: change, save, check the file, set back. `-m sweep`, `-m full` or naming the file sweeps every setting of every mod; any other run sweeps one setting of each kind (type, options, where it is kept, whether its file leaves its default out) of each mod of `SUBSET`, the showcases, config specs, SS2, FallUI and XDI. One row of the Categories page is swept, as its rows are one setting made per mod. |
| `test_showcase.py` | Each section of the [showcase walkthrough](../../docs/for-mod-authors/showcase.md). |
| `test_dialog.py` | The unsaved-changes dialog on leaving a mod and closing the menu. |
| `test_mcm_keep_revert.py` | MCM's immediate writes, Keep and Revert. |
| `test_live_preview.py` | FRIK's and Immersive Flashlight's live preview; the menu's own client handing an edit back. |
| `test_controllers.py` | The menu worked with the controllers, which devbench's input tool holds: the opening gesture, the trigger on tree and page rows, the help line under the ray, the color editor with Back on the grip, Back only with the ray on the panel, the thumbstick scrolling the page and the tree and stepping a slider and a stepper, the stick turning the player only off the panel, a left-handed player's primary hand (skipped with ROCK loaded, which holds `bLeftHandedMode:VR` off), a drag of the panel's corner resizing it and writing its size, and a mod given Favorites first in the tree. The headset and controllers are held while a test runs, so the physical ones do nothing then. |
| `test_keyboard.py` | The framework's keyboard: shown by a press on a text input or the search field, typed with the ray and through its devbench action, Done and Back on the grip keeping the text and stepping no page, the caret keys and a pull on the line moving the caret, the symbols and accents pages, Enter dimmed on a one-line field, the numeric keyboard of a number field and of a slider's value box with its minus and point dimmed where the field takes none, and the search filtering per key. |
| `test_mouse.py` | Flat's mouse and keys, which devbench queues into the game's input with its menu cursor: the open key opening and closing the menu, a key picked for it on the Panel page and saved opening it, the minimize key (set for the session to a key without Shift, which devbench's Shift does not make a chord with) and the open key restoring a minimized menu, clicks on Help, the menu's crumb, Close, the tree, a switcher and Discard, the help line under the cursor, typing and Backspace in the search field, text typed into a text input's row, Esc stepping back without opening the pause menu and cancelling a key binding's wait, a drag of the title bar moving the window and of each bottom corner resizing it and writing its place and size, a key binding's row picking a key, a scan code and a mouse button (taken with Bind anyway where MCM says one of the game's controls holds it; one another mod's hotkey holds is cancelled for the next free key, never taken from it), and clearing on a right click or Delete, and an MCM hotkey picked on the MCM showcase's row and in the MCM Hotkeys entry, which a Save binds in MCM's `Keybinds.json` and a cleared key and a Save unbind (in a loaded save: a game a run enters with a `coc` from the main menu has no MCM calls to bind with, and they skip; so do they where every hotkey of the MCM showcase has a key), a hotkey of the MCM showcase bound in the entry giving a bottle cap on its key, its console command, and the entry's switch of the hotkeys that have a key. The keys pressed reach every mod and the game too, so the tests press none another mod opens its menu with (DearModdingUI's End). |
| `test_navigation.py` | Back, breadcrumbs, Help, Minimize/Restore. |
| `test_rows.py` | Reset, Run without saving / Save and run, confirmations, MCM buttons, client state in text, MCM game texts, images and plugin requirements, FallUI translations, the config spec report. |
| `test_session.py` | A loading screen closing the menu and discarding pending changes and previews. |
| `test_search.py` | The search field: what a query finds in the mods and on the page, Back showing a filtered page whole and the next Back ending the search, a row a condition hides, an MCM row found by its text from the game, the query emptied as the menu opens. |
| `test_perf.py` | Per-frame cost of held states (10 s each, fails over budget at p95) and the worst frame of one-off actions (no check). Only run when asked for: `-m perf`, right after game start to catch the session's first open. |

Helpers: `target.py` (the build tested, VR's or flat's), `menu.py` (the menu through the mod's devbench tool), `stored.py` (a value in its file), `cursor.py` (flat's mouse and keyboard: a target of the panel in the cursor's pixels, by the window's size and place in `[Panel]` and the game's render resolution, the clicks, drags, keys and typed text there), `controllers.py` (the primary hand's ray aimed at a target of the panel, as the framework's devbench `targets` action tells them, by the kinds of [`src/ui/Targets.h`](../../src/ui/Targets.h) and the framework's `button`, `option`, `search`, `crumb` and `titleButton`, or at a key of the keyboard, as its `keyboard` action tells them, and its presses). devbench-client gives the rest: the client, events, console, files, waits and the plugin's fixtures (`game`, `mod`, `events`, `report`).
