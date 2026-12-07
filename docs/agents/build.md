# Build, packaging and CI

[CLAUDE.md](../../CLAUDE.md) has the everyday commands.

## Prerequisites

- `VCPKG_ROOT` set; Visual Studio 2022 or 2026 (MSVC x64); CMake 4.2+.
- `git submodule update --init --recursive`.
- `pre-commit install` once after cloning (the hook isn't version-controlled).

## Presets

`default` configures for VS 2026 (`vs2022` for VS 2022). Build presets `release`, `debug`, `package`, `tracy` (Release + Tracy client) use it. Output goes to `build/`; in-source builds are blocked.

`flat` configures the flat Fallout 4 build (`F4CF_RUNTIME=FLAT`): `ModsConfigFO4.dll` in `build-flat/`, with build presets `flat-release`, `flat-debug`, `flat-tracy`. It leaves out the VR-only files (`GameMenu`, `AdjustInWorld`, FRIK's API) and has `FlatGameMenu` in their place; a shared file guards its VR lines with `#ifdef ENABLE_FALLOUT_VR`. Both builds run the same unit tests.

## Copying the DLL and data to the game

Copy `CMakeUserPresets.json.template` to `CMakeUserPresets.json` (git-ignored). Its `custom` preset (and `custom-flat` for the flat build) sets `POST_BUILD_COPY_PLUGIN` and `COPY_PLUGIN_BASE_PATH` (`;`-separated) to copy the DLL and PDB to `<path>/F4SE/Plugins/` on each build; `COPY_PLUGIN_CONFIGURATIONS` limits it (`all`, or e.g. `Release;Debug`). A running game locks the DLL.

The same build copies `data/mod/` and the game's `data/mod-vr/` or `data/mod-flat/` into `<path>/`, the framework's `f4cf_copy_to_game`: on every build, even when the DLL is up to date, and only the files that changed, so an edited config spec or translation reaches the game with any build. It overwrites a file edited in the MO2 folder, and leaves there a file deleted or renamed in `data/`. It writes the panel's texts of `data/strings/` there too, with the framework's English after the panel's, under the build's name (`Interface\Translations\ModsConfigFO4VR_<language>.txt` in VR, `ModsConfigFO4_<language>.txt` on flat), so an edited text needs no DLL rebuilt either.

## The config spec checker

`tools/config-spec-check/` builds `ModsConfigSpecCheck.exe`, built with the tests (`MOD_BUILD_TESTS`): the menu's config spec loader and store, game-free, with `NoGame.cpp` in place of the functions that call the game. It checks a mod's config spec against the files it ships ([the author guide](../for-mod-authors/README.md#checking-it-before-a-commit)); its check is `ConfigSpecCheck.cpp`, tested in `tests/linked/tools/`. The framework carries the built exe in its `tools/config-spec-check/`, with the panel's English, `ModsConfigFO4_en.txt`, beside it, which the exe loads from its own folder for the reasons it prints; every framework mod's pre-commit runs it: once a series of changes to what the loader or the store reports is done, `cmake --build build --config Release --target update_framework_spec_check` copies the Release exe and the English there, to commit in the framework: once for the series, not with each commit, as each copy is a few MB in the framework's history. A build's exe differs byte for byte from the last one's, so it is copied only by that target.

## Packaging

`cmake --build --preset package` (target `package_mod`) runs `cmake/package.cmake`: a versioned `.7z` of the DLL, `data/mod/`, `data/mod-vr/` and the panel's texts (`f4cf_write_strings`) in `build/package/` (non-Release builds carry the configuration in the name), plus an optional Showcase `.7z` of `data/showcase/`. `cmake --build --preset flat-package` makes the flat package in `build-flat/package/`, named by its own title, with `data/mod-flat/` in place of `data/mod-vr/`. A release ships both.

## CI

`.github/workflows/build.yml` builds Release and runs the unit tests of both builds, VR's and flat's, on pushes and PRs to `main`. `.github/workflows/maintenance.yml` runs pre-commit and commits fixes back (fork PRs are only checked).
