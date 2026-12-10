# FAQ and Troubleshooting

Common questions and fixes. How the menu works: [documentation](README.md). Install and requirements: [main README](../README.md). Click a question to expand it.

## Contents

- [Getting Started](#getting-started)
- [Changes](#changes)
- [MCM Mods](#mcm-mods)
- [The Menu Itself](#the-menu-itself)
- [For Mod Authors](#for-mod-authors)

## Getting Started

<details>
  <summary>The menu doesn't open</summary>
&#10240;

Press in **both** thumbsticks and hold them for a second, or open it from the pause menu: **Settings**, then **MODS CONFIG FO4**. If nothing happens, check that the mod is loaded: its log, `%USERPROFILE%\Documents\My Games\Fallout4VR\F4SE\ModsConfigFO4VR.log`, is written each time the game starts. No log means F4SE VR didn't load the plugin: check [F4SE VR](https://f4se.silverlock.org/) and the [VR Address Library](https://www.nexusmods.com/fallout4/mods/64879).

The gesture is `kOpenMenuBinding` in the menu's config file, in case it was changed there.

In flat Fallout 4, press **Home**, or **A** with the left stick pressed in on a gamepad, or open it from the pause menu: **Settings**, then **MODS CONFIG FO4**. Its log is `%USERPROFILE%\Documents\My Games\Fallout4\F4SE\ModsConfigFO4.log`. No log means F4SE didn't load the plugin: check that F4SE and [Address Library for F4SE Plugins](https://www.nexusmods.com/fallout4/mods/47327) are the versions for your game's version. The key, and a gamepad's button or chord that opens it, are on the **Panel** page of the menu's own settings.

</details>

<details>
  <summary>Which games does it run in?</summary>
&#10240;

Fallout 4 VR, with **Mods Config FO4 VR**, and flat Fallout 4 1.10.163, 1.10.984 and 1.11.240, the current Steam version, with [**Mods Config FO4**](https://www.nexusmods.com/fallout4/mods/110946). They are two downloads of the same menu: install the one for your game.

</details>

<details>
  <summary>FRIK's config doesn't open with the thumbsticks anymore</summary>
&#10240;

This menu takes over that gesture. Open FRIK's config from the menu's front page: **Quick launch**, **FRIK Configuration**, **Open**. The menu comes back when FRIK's config closes. FRIK's settings are also in the menu itself, under FRIK, with FRIK v0.80+.

</details>

<details>
  <summary>Do I need FRIK?</summary>
&#10240;

No. With FRIK, you press the wrist buttons with your fingertip and your hand points while it works the menu. Without it, the controller presses them.

</details>

<details>
  <summary>Do I need MCM?</summary>
&#10240;

Only for MCM mods. Without MCM VR the menu works, and shows only the mods that have a config spec. Keep MCM installed if you have MCM mods: this menu shows their MCM menus, and MCM still stores their settings and runs their hotkeys. In flat Fallout 4 it is MCM, the version for your game's version.

</details>

<details>
  <summary>A mod is greyed out in the list</summary>
&#10240;

The menu found it and can't show it. Point at it, and the help line says why, for example that a plugin it needs isn't loaded. The menu's front page lists every such mod under **Notices**, with the same reason.

</details>

<details>
  <summary>A mod I have isn't in the list at all</summary>
&#10240;

The menu lists the mods that have an MCM menu or a config spec. A mod with an MCM menu needs MCM VR installed. A mod with neither has no settings for the menu to show.

</details>

## Changes

<details>
  <summary>My changes are gone</summary>
&#10240;

A change of a mod with a config spec waits for **Save**. Discard, or leaving without saving, drops it, and the menu asks before you leave with changes. A mod with the `MCM` tag makes each change at once, as MCM does.

</details>

<details>
  <summary>I saved, but the mod doesn't act on it</summary>
&#10240;

Each setting says when it takes effect. One that needs a restart is listed on the menu's front page, under **Notices**, until you restart the game. A setting that says nothing about it is up to the mod: an MCM mod's settings never say, so check the mod's own page.

</details>

<details>
  <summary>A change has no effect, and the row has a warning mark</summary>
&#10240;

Another mod overrides the setting: it sets its own value in place of yours for as long as it runs, as ROCK sets FRIK's Pip-Boy button. Point at the row: the help line names the mod and the value in effect. Your change is still saved, and applies once that mod stops setting it, so change it in that mod's settings instead. It isn't previewed live meanwhile.

</details>

<details>
  <summary>What is "live"?</summary>
&#10240;

The mod applies the change as you make it, so you see it in the game before you Save. Discard, or leaving without saving, puts the old value back in the game too. Minimize the menu to look at it, and Restore it from your wrist.

</details>

<details>
  <summary>Why is Save greyed out?</summary>
&#10240;

Either nothing changed, or a value isn't valid. An invalid value is red, and the help line says why while you point at it. Fix it, or take it back with its undo arrow, and Save is available again.

</details>

<details>
  <summary>Does the game pause while the menu is open?</summary>
&#10240;

No. That's on purpose: live changes show in the world immediately, with the menu still open, so you can try another without closing it. Settings marked **Save** or **Restart** still wait for that step. Minimize is optional: use it when the panel blocks your view.

</details>

## MCM Mods

<details>
  <summary>Why do MCM mods have Keep and Revert instead of Save and Discard?</summary>
&#10240;

An MCM mod's change is made in the game as you make it, as MCM's own menu makes it, so scripts react as they always have. There is nothing left to save: **Keep** accepts your changes, and **Revert** sets them back, each as a change is made.

</details>

<details>
  <summary>How do I change an MCM mod's hotkey?</summary>
&#10240;

In VR, in MCM's own menu: the menu shows a mod's hotkeys, as MCM keeps them, and MCM binds and runs them. In flat Fallout 4 (Mods Config FO4), in this menu too, in a loaded game: press the hotkey's key, press the new key, and Save. MCM binds it, as its own menu does, and warns first about a key the game or another hotkey uses. **MCM Hotkeys** in the list has every MCM mod's hotkeys on one page.

</details>

<details>
  <summary>MCM shows my gamepad hotkey as "(", and its menu won't take a gamepad button</summary>
&#10240;

In flat Fallout 4, bind a gamepad button to an MCM hotkey in this menu: press the hotkey's key, then the button, and Save. MCM keeps it and runs the hotkey on it. MCM's own menu only takes keys of the keyboard and the mouse, and has no name for a gamepad button, so it shows one as "(". This menu shows it as `Pad A`, `Pad LB` and so on.

</details>

<details>
  <summary>An MCM button asked nothing and ran at once</summary>
&#10240;

That's right for an MCM mod: its changes are made already, so its script reads the values you see. A button of a mod with a config spec that runs a script asks you to save first, as the script reads the saved values.

</details>

<details>
  <summary>A setting's help says its default twice</summary>
&#10240;

The menu adds the default to every setting's help, and some MCM mods write it in their own text too.

</details>

## The Menu Itself

<details>
  <summary>Why doesn't the other hand's trigger select anything? How do I switch hands?</summary>
&#10240;

One hand works the menu at a time. The mark at the end of its ray shows which hand is active. A trigger on a hand pointing away from the panel selects nothing in the menu: it cannot click where the other hand points. This helps prevent accidental presses while the game keeps running.

To switch, point the other hand at the panel and move the first hand away. If both rays are on the panel, pressing the other hand's trigger makes it active, unless the first hand is holding its trigger down for a drag. Release that trigger first. The inactive ray is fainter and has no mark.

</details>

<details>
  <summary>The menu is in English, or some letters show as boxes</summary>
&#10240;

The menu is English where no translation for your language is installed, and a text a translation lacks is English too. **Language**, on the menu's own front page, lists the installed ones. Another mod's page, or its own texts, stay English where that mod ships no translation for the language. Chinese, Japanese and Korean letters come from Windows' own fonts (Yu Gothic, Microsoft YaHei, Microsoft JhengHei and Malgun Gothic), so a Windows without them shows them as `?`. Arabic, Hebrew and Thai letters don't show yet. In flat Fallout 4, Chinese, Japanese and Korean are typed with a Windows IME (untested so far), in borderless or windowed mode, and Ctrl+V pastes any text; a keyboard layout outside your Windows' code page, as Hebrew or Cyrillic on a Western Windows, types `?`. See [Translating the Menu](translating.md).

</details>

<details>
  <summary>The menu is too small, too big, or too far away</summary>
&#10240;

Pick **Mods Config FO4 VR** in the list, then the **Panel** page: its scale, its size, its distance and height, its tilt and curve, and how much the background hides the world. Changes show as you make them.

To give the menu more room, point at its bottom right corner, hold the trigger and move your hand: a larger menu shows more of a page, with its text the same size. Its top left corner stays where it is, and the size is kept at once. **Reset size and place** on the **Panel** page puts the menu's scale, distance, raise, background, scroll speed, size and list width back to their first values, in front of you.

In flat Fallout 4, drag the window's bottom corners to resize it, and its empty space to move it. **Text size** on the **Panel** page of **Mods Config FO4** makes the text bigger or smaller, and **Reset size and place** puts the window back in the middle.

</details>

<details>
  <summary>The menu is inside a wall, or behind me</summary>
&#10240;

Press in the offhand thumbstick and hold it to bring the menu in front of you. Walking away from it minimizes it, and **Restore** on your offhand wrist brings it back in front of you; **Minimize distance** on the Panel page sets how far.

</details>

<details>
  <summary>The keyboard doesn't show when I edit a text</summary>
&#10240;

The menu has its own keyboard, at the bottom of the panel, and a numeric one for a number, on every runtime, OpenComposite too. If it doesn't show, the field isn't being edited: press it with the trigger. A real keyboard types too.

</details>

<details>
  <summary>Back closes the menu when I didn't mean to</summary>
&#10240;

Back is a tap of the grip while pointing at the menu. It closes the current popup or cancels an edit first, then goes up one level through the pages on each further tap. From Help, it returns to your page. On the menu's front page it closes the menu. A longer hold of the grip moves the menu instead. Both are bindings on the **Panel** page of the menu's own settings, as is the opening gesture.

</details>

<details>
  <summary>How do I move a mod to another category?</summary>
&#10240;

Pick **Mods Config FO4 VR** in the list, then the **Categories** page, and pick the mod's category in its dropdown; a search for the mod's name there shows its row. **Favorites** puts it first in the list, **Type your own** makes one of your own, and **No category** puts the mod last. Save keeps it, and Reset gives the mod its own category back. The list is grouped from 15 mods: **Min mods to group by category**, at the top of the **Categories** page, changes that.

</details>

## For Mod Authors

<details>
  <summary>How do I give my mod a menu?</summary>
&#10240;

With a config spec: a `spec.json` installed with your mod under `Data\ModsConfigFO4\Config\<your mod>\`. It needs no code, and works in both games. Start from the Showcase download's config spec, or have an AI agent write it from your mod's files with [the prompt](for-mod-authors/ai-agent.md). See [For Mod Authors](for-mod-authors/README.md).

</details>

<details>
  <summary>My mod has an MCM menu. Do I have to change anything?</summary>
&#10240;

No: it's shown as it is. To give the players of this menu more, as Save and Discard, live preview and a richer page, ship a config spec beside it with the same `modName`. This menu shows the config spec, and MCM's own menu keeps your MCM config, so no player loses it. See [Config spec vs MCM](for-mod-authors/config-spec-vs-mcm.md).

</details>

<details>
  <summary>How do I translate my mod's page?</summary>
&#10240;

Write its texts as `$` tokens, `"text": "$mymod.height"`, and ship `<modName>_<language>.txt` files in `Data\Interface\Translations`, with `<modName>_en.txt` for English: a token, a tab and the text on each line. The menu shows your page in its own language, the game's or the one the player picks, also without a game plugin. A mod built on FO4 Common Framework translates its own texts from the same files, and they follow the menu's language with no code. See [Localization](design/schema.md#localization).

</details>

<details>
  <summary>My config spec doesn't show, or shows wrong</summary>
&#10240;

Turn on **Developer tools** on the Developer page of the menu's own settings. The menu's front page then lists each config spec's errors and warnings, and a press shows where each is. **Read the live copy** reads a copy of your `spec.json` that reloads as you save it, so you fix it while the game runs. The log lists every problem too while **Log level**, on the same page, is **Debug**.

</details>
