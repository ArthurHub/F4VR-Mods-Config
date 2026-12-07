# The Native API

For a mod with a DLL: what your DLL adds to its config spec through Mods Config FO4 VR's native API, and how. The config spec comes first: the API adds to it what only your code knows.

Where to start: [For Mod Authors](README.md). The API in full: [Native API](../design/architecture.md#native-api) in the design, and the client header [src/api/ModsConfigFO4Api.h](../../src/api/ModsConfigFO4Api.h).

## Contents

- [What It Adds](#what-it-adds)
- [CommonFramework Mods](#commonframework-mods)
- [Connecting Another DLL](#connecting-another-dll)
- [Functions for Buttons](#functions-for-buttons)
- [States](#states)
- [Options of a Choice](#options-of-a-choice)
- [A Page's Rows](#a-pages-rows)
- [Quick Launch](#quick-launch)
- [Live Preview and Saves](#live-preview-and-saves)
  - [Previewing in Your Mod](#previewing-in-your-mod)
  - [Live or Save](#live-or-save)
- [Overrides](#overrides)
- [The Menu's Events](#the-menus-events)
- [What the Ray Is On](#what-the-ray-is-on)
- [Your Own UI](#your-own-ui)
- [Rules](#rules)
- [Versions](#versions)

## What It Adds

| Your DLL gives | So that |
| --- | --- |
| Functions | A `CallNativeFunction` button runs your code, and the help line shows its message |
| States | A condition, a text or a setting reads a value only your code has, as whether a calibration runs |
| Options | A choice lists what only your code knows, as your presets |
| A page's rows | A page lists rows only your code knows, as a switcher for each item the player carries |
| Quick launch entries | The menu's front page opens your own UI |
| Handlers of changes and Saves | A `live` setting shows in the game as the player changes it, and your mod applies what a Save wrote |
| Overrides | A setting something else sets in place of its value says so, so the player knows why a change does nothing |
| Handlers of the menu's events | Your mod shows in the world what a page sets while the player is on it |
| What the ray is on | Your mod shows in the world what a section or a row sets while the player points at it |
| Calls of the menu | Your own UI moves the menu aside and back, hands its edits to the menu, and opens it at a page |

The menu matches your DLL to the config spec whose `modName` is the name it connects under. Without Mods Config FO4 VR installed nothing is called, and your mod works as it does.

The API is the same in flat Fallout 4's Mods Config FO4. The client header finds the menu of the running game, `modsConfigDll()` and `modsConfigF4SEName()`, so a DLL built for both games connects in each.

## CommonFramework Mods

A mod built on the [F4VR Common Framework](https://github.com/ArthurHub/F4VR-CommonFramework) is connected by the framework, under its `Settings::name`, with nothing to write. It has, with no code of its own:

- **Live preview** of every `live` setting of its own config file: the framework applies the menu's changes as overrides of the file and reloads the config, as it does for a change of the file.
- **Overrides shown:** a setting of its config file that another mod overrides through the mod's API is marked in the menu, with who sets it and to what ([Overrides](#overrides)).
- **`configFile`,** a state with the path of the config file the mod loaded, for the file's `pathFromClientState`.
- **`modVersion`,** a state with the mod's version, for a text as `Version {clientState:modVersion}`.
- **Its texts in the menu's language:** the framework loads the mod's `common::Texts` in the menu's language, and again as the player picks another, from the same `<name>_<language>.txt` files the menu reads the mod's config spec tokens from. The build writes them from one set in `data/strings/` under each build's name ([making a mod translatable](https://github.com/ArthurHub/F4VR-CommonFramework/blob/dev/docs/translations.md)).
- **Lit activation spheres:** a sphere the framework read from a section lights while the ray is on its rows, at its zone's true size. A zone's row lights it only while that zone is in use, in power armor or not. Give the sphere no `id` of its own, so it's named by its section.

What it adds beyond that, it adds to the same client, `ModsConfigFO4Client::get()`, at any time. The framework's [Mods Config client](https://github.com/ArthurHub/F4VR-CommonFramework/blob/main/src/modsconfig/README.md) has the details, and `Settings::modsConfigClient = false` turns the connection off.

## Connecting Another DLL

Copy `ModsConfigFO4Api.h` into your mod as it is, and connect its client once, from F4SE's `kPostLoad` on, under the `modName` of your config spec:

```cpp
#include "ModsConfigFO4Api.h"

using namespace mods_config::api;

// in your F4SE message handler, at kPostLoad
auto& modsConfig = ModsConfigFO4Client::get();
if (modsConfig.connect("MyMod") != 0) {
    // Mods Config FO4 VR is not installed: the mod works without it
}
```

What you add before `connect` is given to the menu as it connects, and what you add after it at once.

## Functions for Buttons

A config spec's button runs a function of your DLL by its name, with its named `params` in their JSON types:

```json
{ "type": "button", "text": "Calibrate", "buttonText": "Start", "action": { "type": "CallNativeFunction", "function": "calibrate", "params": { "samples": 30 } } }
```

```cpp
modsConfig.addFunction("calibrate", [](const Params& params) {
    const float height = measureHeight(params.getInt("samples", 10));
    return FunctionResult{ .done = true, .message = std::format("Done: {:.2f} m.", height) };
});
```

A function returns at once, and the help line shows its message, in red when `done` is false. Work that takes longer goes on after it returns, and a state tells the rows that it runs. A button whose function your DLL doesn't have is disabled, with the reason.

## States

A state is a value your code answers by its name, asked once a frame while your mod is shown. A config spec uses it in three places:

- **A condition:** `"enabledWhen": { "clientState": "calibrating", "equals": false }`.
- **A text:** `"Status: {clientState:status}"`, in a text row, or in the text or the help of a setting, a button or a section.
- **A setting kept in it:** `"storage": { "clientState": "pipboyType" }`, a value in your DLL's memory, which the setter applies as the menu changes it.

A setting of the game's INI needs no state: the config spec asks it itself, as `{ "gameIniSetting": "iShadowMapResolution:Display", "lessThan": 2048 }` and `{gameIniSetting:iShadowMapResolution:Display}`. See [Conditions](../design/schema.md#conditions).

```cpp
modsConfig.addState("calibrating", [] { return std::optional<Value>(isCalibrating()); });

modsConfig.addState("pipboyType", [] { return std::optional<Value>(pipboyType()); },
    [](const Value& value) { setPipboyType(std::get<int>(value)); });
```

The front page's version line, `Version {clientState:modVersion}`, is a state too: `addState("modVersion", ...)` with your version as text.

A state answers at once and changes nothing, and an empty answer is "not available". A setter applies a value, and doesn't keep it: a mod that keeps the value after a restart writes it from its handler of the Saves. A state with no setter is a `readOnly` setting's.

## Options of a Choice

A choice with `"listFromClientCallback": true` takes its options from your DLL, asked by the setting's id as the mod is picked:

```cpp
modsConfig.addOptions("preset", [] {
    return std::vector<Option>{ { .value = std::string("default"), .text = "Default" }, { .value = std::string("sniper"), .text = "Sniper" } };
});
```

## A Page's Rows

A page's rows can come from your DLL, for rows that depend on the game right now: the items the player carries, or what other mods registered with yours. The page is in the config spec as usual, with an `id`, and `contentFromClientCallback` in place of its `content`:

```json
{ "id": "wheelItems", "pageDisplayName": "Wheel items", "help": "Choose up to eight items.", "contentFromClientCallback": true }
```

Your DLL gives the rows by the page's `id`, as the JSON text of a `content` array, here with nlohmann::json:

```cpp
modsConfig.addPageContent("wheelItems", [&modsConfig] {
    auto rows = nlohmann::json::array();
    for (const auto& item : carriedAid()) {
        const auto state = "item.aid." + item.key;
        modsConfig.addState(state, [key = item.key] { return std::optional<Value>(isOnWheel(key)); },
            [key = item.key](const Value& value) { setOnWheel(key, std::get<bool>(value)); });
        rows.push_back({ { "id", state }, { "type", "switcher" }, { "valueType", "bool" }, { "text", item.name },
            { "default", false }, { "storage", { { "clientState", state } } } });
    }
    const nlohmann::json section = { { "type", "section" }, { "text", "Aid" }, { "maxOn", 8 }, { "content", rows } };
    return std::optional<std::string>(nlohmann::json::array({ section }).dump());
});
```

- **The rows are read as the config spec's own:** settings, sections, buttons, texts, spacers and images, with any storage, a file being one of the config spec's `files`. Sub-pages are the config spec's. They inherit the page's defaults, as `defaultFile` and `applies`, and their errors are in the report, as a config spec's are.
- **Ids are the mod's:** a row's `id` can't be one another row has, on this page or any other. A condition of a row you give can name any setting; a config spec's own row can't name yours, as it is read before yours exist.
- **A row kept in a state needs the state:** add it as you give the row. `addState` keeps the first of a name, so a state already added stays as it is.
- **The menu asks** as the page is shown, and again after a Save or Discard and on `reloadValues`, so a mod whose rows changed while the page is shown (the player picked something up) calls `reloadValues`. It never asks while the player has a change pending on the page, or a row of it in use: new rows would drop it.
- **Not available:** no rows (`std::nullopt`), or text that isn't a JSON array, and the page says so in place of its rows. A page of a mod whose DLL isn't connected, or is built with API version 1, is disabled in the tree with the reason.
- **Search** finds the page by its name, and its rows once it has been shown: it never asks your DLL.

A choice of up to a number of things, as eight items for a wheel, is a section with `maxOn`, as above: at the limit, the menu holds off the switchers that are off. See [A limit on switchers](../design/schema.md#a-limit-on-switchers). `addPageContent` needs a menu of API version 2: on an older one the page is disabled. The design: [Dynamic pages](../design/schema.md#dynamic-pages) and [Page content](../design/architecture.md#page-content).

## Quick Launch

An entry of the quick launch section, on the menu's front page, runs a function of your DLL, which opens your own UI or does a quick action. It needs no config spec:

```cpp
modsConfig.addQuickLaunch("recalibrate", { .text = "Recalibrate", .help = "Measures your height again.", .buttonText = "Run" },
    [](const Params&) { return FunctionResult{ .done = true, .message = "Calibrated." }; });
```

A button of the config spec can run the same function by its name.

## Live Preview and Saves

A `live` setting's change reaches your DLL as the player makes it: each valid pending value, and a Discard back to where the session started. A value that is dragged is told at most every 50 ms, and always the value it ends on; a Discard and a Save are told at once. After a Save, your DLL is told once what it wrote, every setting of any `applies`.

```cpp
modsConfig.subscribeToChanges([](const Change& change) {
    // change.id, where it is kept (change.filePath and change.path, a form, or a state), change.value, change.discard
    applyPreview(change.id, change.value);
});

modsConfig.subscribeToSaves([](const Saved& saved) {
    // saved.settings, each with its value before the Save and the value written, and saved.files
    reloadMyConfig();
});
```

The file or the game has a saved value by the time you're told, so a preview ends with the Save. A CommonFramework mod's own config file is previewed by the framework: these handlers are for a setting of another file or of the game.

A plugin named in the config spec's `f4sePluginRequirements` also gets an F4SE message after each Save that wrote something, `MODS_CONFIG_FO4_SAVED_MESSAGE`, from the sender `modsConfigF4SEName()`, `ModsConfigFO4VR` in VR and `ModsConfigFO4` on flat, with the `modName` as its data. It doesn't say what changed: `subscribeToSaves` does. A plugin with no listener for it needs none.

### Previewing in Your Mod

A preview is a value over the file's, for the session: the file stays as it is until the Save.

- **The handler records:** keep each change by its setting, or drop it on a Discard, and raise a flag. Don't apply it in the handler.
- **The mod applies them together,** on its own frame or update, as a reload of its settings with the recorded values over the file's. A dragged slider sends a change every 50 ms, so each is a reload: reconfigure a subsystem that holds state, as held buttons, only when one of its own settings changed.
- **A Discard** removes the value, and the file's shows through again. Every way the menu closes with changes pending, a loading screen too, tells each one's Discard.
- **A Save** clears the recorded values and reloads the file at once, without waiting for a file watcher.

```cpp
std::map<std::string, Value> g_previews;
bool g_previewsChanged = false;

modsConfig.subscribeToChanges([](const Change& change) {
    if (change.handedOver) {
        return; // your own UI applied it already
    }
    if (change.discard) {
        g_previews.erase(std::string(change.id));
    } else {
        g_previews[std::string(change.id)] = change.value;
    }
    g_previewsChanged = true;
});

modsConfig.subscribeToSaves([](const Saved&) {
    g_previews.clear();
    reloadMyConfig();
});

// each frame
if (std::exchange(g_previewsChanged, false)) {
    reloadMyConfig(g_previews);
}
```

A `live` transform has **Adjust in world** too, which tunes it with the hand, once your DLL is connected: nothing to write. A position the mod keeps as an `[x, y, z]` array has no control, so moving it to a transform gives it both.

### Live or Save

`live` is for a setting the player sees change as they drag it. Keep `save` for:

- a value read in the middle of a press, as a button layout or a binding;
- a setting that installs a hook or does something that can't be undone;
- a setting that needs a button released before it changes.

A `live` setting that shows only on the next action, as the next grab or equip, says so in its `help`: "Regrab to apply."

## Overrides

When something sets a value in place of a setting's own for the session, as another mod through your mod's API, the player's change of it is saved but does nothing. Tell the menu, and the row gets the warning mark, with who sets it and the value in effect in the help line, and is not previewed. The menu asks as it reads the mod's values:

```cpp
modsConfig.addOverrides([](const Setting& setting) {
    // setting.id, setting.valueType, and where it is kept, as a Change has it
    if (setting.id == "fScale:Main" && g_photoMode.locksScale()) {
        return std::vector<Override>{ { .owner = "Photo mode", .value = 1.0f } };
    }
    return std::vector<Override>{};
});
```

- Give the value in the setting's valueType: a color, a transform and a binding as their TOML table text. One of another type is shown as its text.
- Give every override, the one in effect first: the menu leaves out its own previews, those whose owner is `modsConfigF4SEName()`.
- A CommonFramework mod's own config file is answered by the framework, from its session overrides. It needs a menu of API version 2; an older one doesn't ask.

## The Menu's Events

Your DLL is told when the menu opens and closes, when your mod is shown and left, and when a page of your config spec that has an `id` is shown and left:

```cpp
modsConfig.subscribeToMenuEvents([](const MenuEventType event, std::string_view pageId) {
    if (event == MenuEventType::PageShown && pageId == "spheres") {
        showActivationSpheres();
    }
});
const bool spheresShown = modsConfig.shownPage() == "spheres";
```

Immersive Flashlight VR draws its activation spheres in the world while the page of its spheres is shown.

## The Menu's Language

The menu's texts are in the game's language, or the one the player picks on its front page. `modsConfig.language()` gives it, lower case (`"de"`), and a `LanguageChanged` menu event tells each change, also the first, as the menu loads its texts. A mod on the CommonFramework does nothing for it: the framework loads the mod's `common::Texts` in the menu's language. The menu asks your options, your page content and your functions' messages as it shows them, so they come in the new language. A quick launch entry's texts are given once: give them as `$` tokens, which the menu looks up as it shows them in your `Data\Interface\Translations\<name>_<language>.txt`, in its language and then in English, by the name your client registers under, and else in the game's translations. Name your keys after your mod (`$MyMod_Open`, or `mymod.open` in a CommonFramework mod's texts): a game plugin of the same name as the file has F4SE load it into the game's translations, one table for every mod, where a key of another's name would take its place. It needs a menu of API version 3: on an older one, `language()` is empty and no event comes. A config spec's own texts follow the menu's language with no code: [Your Players' Language](README.md#your-players-language).

## What the Ray Is On

Your DLL is told what the ray is on in your config spec, so you can show in the world what that row sets: light a zone while the player points at its settings. Give the section, activation sphere or button an `id`, and ask for it:

```cpp
// each frame, where you draw the zone
const bool highlight = modsConfig.isPointedAt("holsterZones");

// or as it changes
modsConfig.subscribeToPointing([](const std::vector<std::string>& ids) {
    // the row's id first, then each section around it that has an id, innermost first; empty for none
});
```

- A setting is named by its id, so `isPointedAt("fScale:Main")` asks for one row. A section's id covers its heading and every row in it, its sections too.
- An activation sphere with no `id` is named by its section, as `ImFl_BodyActivationSphere`. A CommonFramework mod's sphere lights by itself: see [CommonFramework Mods](#commonframework-mods).
- It stays while the ray crosses the gaps between rows, while the row's editor is open, and during Adjust in world. It's empty once the ray leaves the rows, and when the menu leaves your mod, closes, or minimizes for another UI.
- A section, sphere or button `id` can't be one a setting has, or one another of them has: that's an error in the report, and the item isn't told.

## Your Own UI

A function that opens your own UI moves the menu aside as it opens, and back as it closes:

```cpp
modsConfig.addQuickLaunch("openPipboyConfig", { .text = "FRIK: Pip-Boy", .help = "Moves the Pip-Boy on your wrist.", .buttonText = "Place" },
    [&modsConfig](const Params&) {
        if (!isSkeletonReady()) {
            return FunctionResult{ .done = false, .message = "The body is not ready yet." };
        }
        openPipboyConfig([&modsConfig] { modsConfig.restoreMenu(); });
        modsConfig.minimizeMenu();
        return FunctionResult{ .done = true };
    });
```

- **`minimizeMenu`** hides the menu, and keeps its changes pending. **`restoreMenu`** shows it again, only while it is minimized, and reads your mod's values again.
- **`setPendingValue`** hands an edit of your UI to the menu as the setting's pending value, by its id, so the menu's Save writes it with the rest, and its Discard drops it. Don't save the settings your UI edits yourself:

  ```cpp
  modsConfig.setPendingValue("fScale:Main", 1.5f);
  ```

  A setting with no `id` of its own is named by its key and its section. A value that is no value of its setting, as one outside its range, is refused, and the call returns false.

  Apply the value in your mod before you hand it over. A `live` setting's change comes back to your change handlers during the call, marked `handedOver`, so a handler that previews changes skips it.
- **`reloadValues`** reads your mod's values again, for a change your mod saved itself while its page is shown.
- **`openMenu`** opens the menu at your mod, or at a page of it by its `id`: a wrist button or a holotape opens your settings this way.
- **`closeMenu`** closes the menu, shown or minimized, as the player's Exit does: with unsaved changes it asks first. `closeMenu(true)` drops them and closes, and a `live` setting's change handlers are told the Discard. It needs a menu of API version 2, and does nothing on an older one.

## Rules

- **The game's main thread:** every call, both ways, is on it.
- **Return at once:** a function, a state and a handler answer and return. Longer work goes on after.
- **Copy what you keep:** the texts the menu passes are valid during the call.
- **The first name stays:** a second function, state, option list or page's rows of the same name is refused, and so is a second client of a mod's name.
- **A client that fails is cut off:** a call that throws or faults cuts your DLL off until the game restarts. Your mod is then a mod with no DLL in the menu, and every other mod keeps working.

## Versions

- The API only grows: a newer menu takes a client of an older header. A client of a newer header checks `modsConfig.apiVersion()` before it uses what was added, or passes the version it needs to `connect`, which an older menu then refuses.
