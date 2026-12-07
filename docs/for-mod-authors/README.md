# For Mod Authors

How to give your mod a page in Mods Config FO4 VR: why a config spec, your first one, how it ships with your mod, and how you test it in the game.

Flat Fallout 4 has the same menu, Mods Config FO4, and reads the same config spec from the same place, so one `spec.json` gives your mod its page in both games. Where a path differs, flat's is `My Games\Fallout4` for `My Games\Fallout4VR`, and `ModsConfigFO4` for `ModsConfigFO4VR`. A controller binding, a haptic and an activation sphere are VR only: flat shows them read-only, marked "(VR only)", and a transform's editor has no Adjust in world there. A `keyBinding`, a key, mouse button or gamepad button your mod reads, is flat only: the player presses the new key, and VR shows it read-only, marked "(flat only)" ([Key Bindings](#key-bindings)).

- [Why a Config Spec](#why-a-config-spec)
- [Your First Config Spec](#your-first-config-spec)
- [A Layout That Works](#a-layout-that-works)
- [Key Bindings](#key-bindings)
- [Your Players' Language](#your-players-language)
- [Testing It in the Game](#testing-it-in-the-game)
- [Shipping It](#shipping-it)
- More
  - [Showcase walkthrough](showcase.md)
  - [MCM compatibility](mcm.md)
  - [Config Spec vs MCM](config-spec-vs-mcm.md)
  - [Native API](native-api.md)
  - [AI agent prompt](ai-agent.md)
  - [FAQ](../faq.md#for-mod-authors)

## Why a Config Spec

Your MCM menu already works in Mods Config FO4 VR, as it is. A config spec gives your players, and you, more:

- **Your own files:** INI and TOML files, in `Data` or `My Games`, and your scripts' globals and properties, edited in place.
- **A richer page, with no code:** pages and sections that nest, conditions, warnings, presets, and images as textures.
- **Save and Discard,** with Reset to a default, and when each change takes effect.
- **Live preview** before Save, for globals, properties and any DLL.
- **The Common Framework's controls:** bindings, haptics, colors, and positions tuned in the world.
- **Tools for you:** errors and warnings with where each is, and a live copy that reloads as you save it. See [Testing It in the Game](#testing-it-in-the-game).

The full list, and moving from MCM: [Config spec vs MCM](config-spec-vs-mcm.md).

### From No Code to a DLL

- **No code:** a config spec, one `spec.json`, is all a mod with its settings in files, globals or properties needs.
- **The [native API](native-api.md),** for a mod with a DLL: live preview of each change before Save, buttons that run your functions, states, options and whole pages of rows only your code knows, your own UI opened from the menu, and what the player is on, to show in the world what it sets.
- **Easier on the [F4VR Common Framework](https://github.com/ArthurHub/F4VR-CommonFramework):** the framework connects your DLL by itself and handles the config's lifecycle. It applies each live change by reloading your config, with no code, and you add only what is your own, through the same API.

### Keep Your MCM Menu Too

You don't lose the players who don't have Mods Config FO4 VR. Ship your config spec beside your MCM config, with the same `modName`: this menu shows the config spec, and MCM keeps showing your MCM menu to everyone else.

Moving is quick, since a config spec uses MCM's names and most of an MCM config carries over: [Moving From MCM](config-spec-vs-mcm.md#moving-from-mcm). A global or a property is the same value in both menus; a ModSetting isn't: [Keeping Both](mcm.md#keeping-both).

## Your First Config Spec

Start from the Showcase: an optional download on the Nexus page, whose config spec uses every feature. Its front page and its **General** page are a complete small config spec, and its **Detailed Examples** page has everything else.

An AI agent can write it for you, from your mod's files: [the prompt](ai-agent.md).

![The Showcase's General page](../assets/showcase/general.png)

1. Copy the Showcase's `Data\ModsConfigFO4\Config\ModsConfigFO4_Showcase\spec.json` to `Data\ModsConfigFO4\Config\<your mod>\spec.json`. The folder's name is yours to choose.
2. Delete the **Detailed Examples** page: the second entry of `pages`.
3. Set who it is:
   - `modName`: your mod's identity. For a CommonFramework mod it is the mod's own name, which the framework connects to the menu under, as `FRIK` or `ImmersiveFlashlightVR`.
   - `displayName`, the name in the menu's list, and `help`, what your mod is, shown while the player points at its name.
   - `pluginRequirements`, your game plugins, and `f4sePluginRequirements`, your F4SE plugin. While one isn't loaded, your mod is greyed out, with the reason.
4. Replace `files` with your file, and set `defaultFile` to its name. For a CommonFramework mod:

   ```json
   "files": {
     "config": { "format": "toml", "root": "myGames", "path": "Mods_Config/MyMod/MyMod.toml", "pathFromClientState": "configFile" }
   },
   "defaultFile": "config",
   ```

   `root` is `myGames`, the running game's `Documents\My Games\Fallout4VR` or `Documents\My Games\Fallout4`, or `data`, its `Data` folder. `pathFromClientState` makes the menu edit the file your mod loaded, wherever that is. A file that keeps only the values a player changed, as a developer file, takes `"omitDefault": true`: a missing key is its default, and Reset takes the key out ([Omitting defaults](../design/schema.md#omitting-defaults)).
5. Set `applies`, when a change takes effect in your mod: `live` for a CommonFramework mod, which previews it, `save` for a mod that reads its file again as it changes, `restart` for one that reads it only as the game starts.
6. Make the front page yours: the banner's `texture`, a path under `Data\Textures`, the **About** text, and the URL of the **Help** button.
7. Make the General page yours: each row's `text`, `help` and `default`, and its `storage`, the section and key of your file:

   ```json
   {
     "type": "switcher",
     "valueType": "bool",
     "text": "Enabled",
     "help": "Turns the mod on and off.",
     "default": true,
     "storage": { "path": ["Main", "bEnabled"] }
   }
   ```

   Delete the rows you don't need, and copy more from the Detailed Examples, where each control is shown in all its forms: the [Showcase walkthrough](showcase.md) goes through them.

Every field is in the [config spec schema](../design/schema.md).

## A Layout That Works

A suggestion, not a rule: FRIK's and Immersive Flashlight VR's pages are laid out this way, and players find their way around them. Their config specs are worked examples: [FRIK](https://github.com/rollingrock/Fallout-4-VR-Body/blob/main/data/mod/ModsConfigFO4/Config/FRIK/spec.json), [Immersive Flashlight VR](https://github.com/ArthurHub/F4VR-ImmersiveFlashlight/blob/main/data/mod/ModsConfigFO4/Config/ImmersiveFlashlightVR/spec.json).

- **The front page:** the banner, then an **About** section with what the mod is in a few lines, then a **Help** section: an `OpenURL` button to your wiki, and a text row per how-to, its topic in green, as `<font color='#10FA78'>Belt flashlight:</font> Reach for the flashlight on your belt…` with `"html": true`. Last, a **Developer** section folded shut (`isCollapsible`, `collapsed`), with the log level as a stepper and your debug switches.
- **One page per area** of the mod, each with a `help`, and sections inside.
- **Choices in the object form,** with a `help` for each option, so the help line says what the option does as the player points at it.
- **Short `id`s** for the settings a condition asks, as `shadows`.
- **Units:** `display.unit` for a short symbol, as `°` or `ms`; others in the `help`.
- **A choice of up to a number of things,** as three perks: a switcher each, in a section with `"maxOn": 3`. At the limit, the menu holds off the rest and says why ([A limit on switchers](../design/schema.md#a-limit-on-switchers)).

Both mods also use what only a DLL connected to the menu gives: a version line with `{clientState:modVersion}`, and `CallNativeFunction` buttons ([Native API](native-api.md)). Leave those out without one. A DLL can also give a whole page's rows, for settings that depend on the game right now, as a switcher for each item the player carries: [A Page's Rows](native-api.md#a-pages-rows).

## Key Bindings

A `keyBinding` is a key your DLL reads in flat Fallout 4, by F4SE's codes: a key's virtual-key code (`36` is Home), a mouse button from 256, and a gamepad's button from 266 to 281 (`274` LB, `276` A). The player presses the new key on its row, or the buttons of the pad.

- **A whole number** keeps one key alone, with no Ctrl, Alt or Shift: `"default": 36`. `0` is none. `"valueOptions": { "keyCodes": "scanCode" }` keeps a key's DirectInput scan code instead.
- **A text,** `"valueType": "string"`, keeps the Ctrl, Alt and Shift held, and the gamepad's chords: `"Ctrl+Shift+36"`, or `"274+276"`, A pressed while LB is held. `""` is none.
- **Read the text** by splitting it at `+`: `Ctrl`, `Alt` and `Shift` are modifiers, in any case, and the last number is the key; the numbers before it are the buttons held. Act on the key's press while the modifiers and the held buttons are down.
- **A gamepad box:** keep the key and the pad's button in two rows, and name the second by its `id` in the first's `gamepad`. The second row is hidden, and the first shows it as a second box while a gamepad is connected, with one Discard and one Reset for both.
- **Shared keys:** a key the game, an MCM hotkey or another mod's key binding uses is asked about before it is picked, and a key shared with another mod's binding or hotkey puts a warning on the row. The menu's own open key is refused.

```json
{ "type": "keyBinding", "id": "openKey", "text": "Open key", "valueType": "string", "default": "Ctrl+36", "storage": { "path": ["Main", "sOpenKey"] }, "gamepad": "openPad" }
{ "type": "keyBinding", "id": "openPad", "text": "Open key (gamepad)", "valueType": "string", "default": "274+276", "storage": { "path": ["Main", "sOpenPad"] } }
```

Every rule is in [Key bindings](../design/schema.md#key-bindings) of the schema.

## Your Players' Language

Your page can be in the player's language: write its texts as `$` tokens and ship a translation file per language. The menu shows it in its own language, the game's or the one the player picks on its front page, with no code and with or without a game plugin.

```json
{ "text": { "token": "$mymod.height", "fallback": "Height" }, "help": "$mymod.height.help" }
```

- **The files** are the game's translation files, `Data\Interface\Translations\<modName>_<language>.txt`, with `<modName>_en.txt` for English: a line is a `$` token, a tab and the text. `<language>` is the game's code, as its own `Fallout4_<language>.txt` (`de`, `fr`, `ru`). A file is UTF-8, or UTF-16 LE with its byte order mark, which a mod with a game plugin of that name ships, as F4SE reads no other form.
- **The lookup:** the menu's language, then English, then the game's translations, as an MCM menu's are. A token with a `fallback` shows the fallback where no file has it, so English needs no file; one without shows as written, and the menu and [the checker](#checking-it-before-a-commit) report it.
- **Flat wording:** a token's text worded otherwise in flat Fallout 4 is `<token>.flat` in the same file.
- **Name tokens after your mod** where it has a game plugin: F4SE loads that plugin's translation files into the game's one table for every mod, MCM and the game itself.
- **A mod on [F4VR Common Framework](https://github.com/ArthurHub/F4VR-CommonFramework)** translates its own texts from the same files, and they follow the menu's language with no code: [making a mod translatable](https://github.com/ArthurHub/F4VR-CommonFramework/blob/dev/docs/translations.md). Immersive Flashlight VR's [`data/strings/`](https://github.com/ArthurHub/F4VR-ImmersiveFlashlight/tree/main/data/strings) is a worked example. A DLL of its own reads the menu's language through the native API: [The Menu's Language](native-api.md#the-menus-language).

The showcase's [Translations](showcase.md#translations) shows a token of its file, a fallback and a token of the game's.

## Testing It in the Game

Turn on **Developer tools**: in the menu, pick **Mods Config FO4 VR**, then the **Developer** page.

- The menu's front page then has a **Developer** section, with each config spec's errors and warnings. Press your mod's row for its report: each problem, and where it is in `spec.json`. A press on a problem goes to its row.
- **Read the live copy**, in the report, copies your `spec.json` to `Documents\My Games\Fallout4VR\Mods_Config\ModsConfigFO4VR\Dev\<your mod>\spec.json` and reads that copy instead. It reads it again each time you save it, so you edit it on the desktop while the game runs, and see the change in the headset. **Edit on desktop** opens it in your editor. When it's right, copy it back into your mod.
- The log, `Documents\My Games\Fallout4VR\F4SE\ModsConfigFO4VR.log`, has how many errors and warnings each config spec has. Set **Log level** to **Debug**, on the menu's **Developer** page, to have it list each problem too.

In flat Fallout 4 it is the same, under **Mods Config FO4**: the live copy is in `Documents\My Games\Fallout4\Mods_Config\ModsConfigFO4\Dev\<your mod>\`, and the log is `Documents\My Games\Fallout4\F4SE\ModsConfigFO4.log`.

| | |
| --- | --- |
| [![The front page's Developer section](../assets/developer-front-page.jpg)](../assets/developer-front-page.jpg) | [![The Showcase's report, with Read the live copy and its errors](../assets/developer-report.jpg)](../assets/developer-report.jpg) |

The Showcase's **Mistakes** page has what a config spec can get wrong, each with the error the menu reports.

## Checking It Before a Commit

`ModsConfigSpecCheck.exe` reads your config spec as the menu does, with no game: it prints each error and warning the
menu would report, a key your shipped config file doesn't have, and a setting whose default isn't the value your file
ships. A mod built on the [F4VR Common Framework](https://github.com/ArthurHub/F4VR-CommonFramework) has it in the
framework's `tools/config-spec-check/`, and its template's pre-commit runs it; any mod can run it, with the
`ModsConfigFO4_en.txt` beside it, the English its errors are written in:

```text
ModsConfigSpecCheck.exe data/mod/ModsConfigFO4/Config/MyMod --data data/mod --file config=data/config/MyMod.toml
```

- The folder is the one of your `spec.json`.
- `--data` is your mod's tree of the game's `Data` folder: a file of the config spec in `Data`, and a dropdown of files, are read from it.
- `--file` gives the file you ship for a file of the config spec in `My Games`, by its name in `files`. One not given isn't checked.
- `--game vr` or `--game flat` reads it as that game does, for a config spec with [conditions on the game or texts by game](../design/schema.md#texts-by-game): run it once for each. With none, every condition on the game holds and a text by game is the VR one.
- It exits with 1 when it prints anything, so a pre-commit hook or a CI step fails on it.

## Shipping It

The config spec ships in your mod's archive, beside the rest of your files:

```text
Data\
  F4SE\Plugins\MyMod.dll
  ModsConfigFO4\Config\MyMod\spec.json
  Interface\Translations\MyMod_en.txt
  Textures\MyMod\banner.dds
```

- Mods Config FO4 VR is not a requirement of your mod: without it, `spec.json` is a file nobody reads. The same `spec.json` serves Mods Config FO4 in flat Fallout 4.
- `minSchemaVersion` is `1`. From version 1.0 of Mods Config FO4 VR the schema only grows, so a config spec keeps working on every later version.
- Your settings file doesn't have to exist: the menu creates it on the first Save that changes one of its settings.
- Your mod can write the file too, as a setup wizard or a rewrite at startup does: a Save writes only the settings the player changed, and keeps what changed in the file since the mod was picked in the menu. The player's change wins only for the same setting.
- Give your mod a `category`, as `"category": "Gameplay"`, so a long list shows it under that name. Use one of the twelve shipped names where one fits: [Category](../design/schema.md#category). An MCM config can have the same root field.
