# Short description

Your MCM menus with a modern UX, in one window that doesn't pause the game, plus search across every mod, every MCM hotkey on one page, Favorites and categories, and Revert for any change. Mouse, keyboard or gamepad.

# Full description

[center][img width=732]https://raw.githubusercontent.com/ArthurHub/FO4-Mods-Config/main/docs/assets/flat-front-page.jpg[/img][/center]

[size=3]Mods Config FO4 shows every MCM menu you already have, as it is, with a modern UX in a window over the game, and a few extras on top. Nothing to set up and nothing for mod authors to change: install it, press [b][color=#ffd966]Home[/color][/b], and your mods are there. Keep MCM installed: Mods Config works alongside it, not instead of it.

It started in VR as [url=https://www.nexusmods.com/fallout4/mods/110945]Mods Config FO4 VR[/url], and this is the same menu, built from the same source, made for mouse, keyboard and gamepad.[/size]

[size=4][b]What It Adds[/b][/size]
[list]
[*][size=3][b][color=#ffd966]Find any setting:[/color][/b] Type a word and see every setting that has it, across all your mods, with a count for each mod and page. No more opening mod after mod to find the one with the option you need.[/size][/*]
[*][size=3][b][color=#ffd966]Try things safely:[/color][/b] Changed settings are highlighted, and Revert takes back what you changed in a mod. The menu asks before you leave a mod with changes you haven't kept.[/size][/*]
[*][size=3][b][color=#ffd966]The game keeps running:[/color][/b] The menu is a window over the game, not a pause screen. An MCM change applies as you make it, so you see it without closing anything. Minimize the window with Shift+Home for a closer look, and bring it back where you left it.[/size][/*]
[*][size=3][b][color=#ffd966]Every hotkey on one page:[/color][/b] [b]MCM Hotkeys[/b] lists every MCM mod's hotkeys by mod, including ones no page of their mod shows. Press the new key, a mouse button or a gamepad button, and Save. The menu asks first when the game or another hotkey already uses that key.[/size][/*]
[*][size=3][b][color=#ffd966]Your mods, organized:[/color][/b] A long list is grouped into categories such as Gameplay, Interface and Settlements. Pin the mods you use most to Favorites, and [b]Recent[/b] on the front page takes you back to the last four mods you opened, at the page you left.[/size][/*]
[*][size=3][b][color=#ffd966]Mouse, keyboard or gamepad:[/color][/b] Play with a controller? The right stick moves the cursor, A presses, B goes back and Y searches. Open the menu with A while the left stick is pressed in, or from the pause menu's Settings.[/size][/*]
[*][size=3][b][color=#ffd966]Your language:[/color][/b] English, German, French, Spanish, Italian, Polish, Brazilian Portuguese, Russian, Japanese, Chinese (Traditional and Simplified) and Korean. It follows your game's language, or the one you pick. [url=https://github.com/ArthurHub/FO4-Mods-Config/blob/main/docs/translating.md]Translate it[/url].[/size][/*]
[*][size=3][b][color=#ffd966]More for mods that support it:[/color][/b] A mod can ship a config spec, and its page then edits its own INI and TOML files directly, with Save and Discard, validation, and live preview where the mod supports it. Mod authors get this from a JSON file with no code, or go further with a native API (see [b]For Mod Authors[/b] below).[/size][/*]
[/list]

[center][url=https://raw.githubusercontent.com/ArthurHub/FO4-Mods-Config/main/docs/assets/flat-search.jpg][img width=355]https://raw.githubusercontent.com/ArthurHub/FO4-Mods-Config/main/docs/assets/flat-search.jpg[/img][/url] [url=https://raw.githubusercontent.com/ArthurHub/FO4-Mods-Config/main/docs/assets/flat-mcm-mod.jpg][img width=355]https://raw.githubusercontent.com/ArthurHub/FO4-Mods-Config/main/docs/assets/flat-mcm-mod.jpg[/img][/url][/center]

[size=4][b]Getting Started[/b][/size]
[list=1]
[*][size=3]Install the mod and its requirements.[/size][/*]
[*][size=3]In game, press [b][color=#ffd966]Home[/color][/b] to open the menu, or [b][color=#ffd966]A[/color][/b] with the [b][color=#ffd966]left stick[/color][/b] pressed in on a gamepad, or pick [b][color=#ffd966]MODS CONFIG FO4[/color][/b] in the pause menu's Settings.[/size][/*]
[*][size=3]Use the [b][color=#ffd966]mouse[/color][/b] to select and the [b][color=#ffd966]wheel[/color][/b] to scroll, and [b][color=#ffd966]Esc[/color][/b] to go back.[/size][/*]
[*][size=3]Press [b][color=#ffd966]Ctrl+F[/color][/b], or [b][color=#ffd966]Y[/color][/b] on a gamepad, to search the mods.[/size][/*]
[*][size=3]Select a mod from the list and start configuring it.[/size][/*]
[/list]

[size=3][b]Useful controls:[/b][/size]
[list]
[*][size=3][b]Move and resize:[/b] Drag the window to move it, and its bottom corners to resize it. Drag the gap beside the mod list to widen the list. The [b]Panel[/b] page sets its text size and background opacity.[/size][/*]
[*][size=3][b]Minimize:[/b] Use the – button in the title bar, or press Shift+Home. Press Home or Shift+Home to bring it back without losing your place or changes. Another mod's menu opened over it minimizes it until that menu closes.[/size][/*]
[*][size=3][b]Your keys:[/b] The [b]Panel[/b] page sets other keys to open and minimize the menu, with Ctrl, Alt or Shift, and a gamepad's button or chord.[/size][/*]
[*][size=3][b]Help:[/b] Select [color=#ffd966][b]? Help[/b][/color] in the title bar to see the controls and tips.[/size][/*]
[/list]

[center][url=https://raw.githubusercontent.com/ArthurHub/FO4-Mods-Config/main/docs/assets/flat-pause-menu-entry.jpg][img width=355]https://raw.githubusercontent.com/ArthurHub/FO4-Mods-Config/main/docs/assets/flat-pause-menu-entry.jpg[/img][/url][/center]

[size=4][b]Your MCM Menus, As They Are[/b][/size]
[list]
[*][size=3][b]Everything on the page:[/b] Pages, settings, images, help text and translations. Buttons and presets run their mod's own scripts.[/size][/*]
[*][size=3][b]Keep and Revert:[/b] A change applies at once, as in MCM. Keep accepts your changes, and Revert restores the previous settings.[/size][/*]
[*][size=3][b]Color pickers:[/b] A color set with red, green and blue sliders, as FallUI's custom color, is edited with a color picker.[/size][/*]
[/list]
[size=3][b]MCM is still required for MCM-based mods.[/b] Mods Config shows MCM's menus; MCM still runs them. A few controls made in Flash, such as FallUI HUD's layout editor, show a note to use MCM's own menu for them.[/size]

[size=4][b]Mods With a Config Spec[/b][/size]
[size=3]A mod can ship a config spec, and the menu then edits its INI and TOML files and Papyrus settings directly, keeping the files' comments and layout. No manual file editing is needed.[/size]
[list]
[*][size=3][b]Save or Discard:[/b] Changes aren't written until you save. Discard restores the previous values, including changes already previewed in the game.[/size][/*]
[*][size=3][b]Undo and Reset:[/b] Undo a single change, or restore a setting's default value.[/size][/*]
[*][size=3][b]Know when changes apply:[/b] Each setting says whether it takes effect live, on Save, or after restarting the game.[/size][/*]
[*][size=3][b]Validation:[/b] An invalid value is marked with the reason, so it can't be saved by accident.[/size][/*]
[*][size=3][b]Live preview:[/b] A mod that supports it shows each change in the game as you make it, before you save.[/size][/*]
[/list]
[size=3][b]Helpful notices:[/b] The front page says why a mod can't be configured, such as a missing dependency, and which saved settings need a game restart.[/size]

[size=3][b]Requirements[/b][/size]
[size=3]Fallout 4 1.10.163, 1.10.984 or 1.11.240 (the current Steam version). Each requirement in the version for your game's version:[/size]
[list]
[*][size=3][url=https://f4se.silverlock.org/]F4SE[/url][/size][/*]
[*][size=3][url=https://www.nexusmods.com/fallout4/mods/47327]Address Library for F4SE Plugins[/url][/size][/*]
[*][size=3][b]Optional:[/b] [url=https://www.nexusmods.com/fallout4/mods/21497]MCM[/url] — required to display your existing MCM menus.[/size][/*]
[/list]
[size=3][b]Installation steps[/b][/size]
[list=1]
[*][size=3]Install with your mod manager or extract the files into the game's Data folder.[/size][/*]
[*][size=3]No ESP file is included, so load order does not matter.[/size][/*]
[*][size=3]Launch Fallout 4 through F4SE and press Home to open the menu.[/size][/*]
[/list]
[size=3]If the menu does not open, see the [url=https://github.com/ArthurHub/FO4-Mods-Config/blob/main/docs/faq.md]FAQ and Troubleshooting[/url] guide.[/size]

[size=4][b]Fallout 4 VR[/b][/size]
[size=3]Playing in VR? [url=https://www.nexusmods.com/fallout4/mods/110945]Mods Config FO4 VR[/url] is the same menu, standing in the world and worked with your controllers.[/size]

[size=4][b]For Mod Authors[/b][/size]

[size=3]Want your mod to support Mods Config?

[b]Existing MCM menus work without modification.[/b] To go further, pick how far: a JSON file with no code, and a native API for when your DLL knows more. The same config spec and the same DLL work in Fallout 4 and Fallout 4 VR.

[b][color=#ffd966]A config spec: declarative JSON, no code[/color][/b]
One [b]spec.json[/b] describes your settings, and the menu edits them where they live.[/size]
[list]
[*][size=3][b]Direct configuration:[/b] INI and TOML files, in Data or My Games, and Papyrus globals and properties, edited in place. File comments and formatting are preserved.[/size][/*]
[*][size=3][b]Rich menus:[/b] Nested pages, collapsible sections, conditions on other settings, the game or its version, warnings, presets, choices that set other settings, a limit on how many switches are on, images, and more.[/size][/*]
[*][size=3][b]Rich controls:[/b] Sliders, switches, dropdowns, text, colors with a picker, positions, and key bindings with modifiers or a gamepad chord, which the player presses to set.[/size][/*]
[*][size=3][b]Safe editing:[/b] Save, Discard, Undo, Reset, validation, and per-setting control over when changes take effect.[/size][/*]
[*][size=3][b]Your players' language:[/b] Write texts as [b]$[/b] tokens and ship a translation file per language; the menu shows your page in its language, the game's or the one players pick.[/size][/*]
[*][size=3][b]Developer tools:[/b] Errors and warnings shown in the game, a live copy of your config spec that reloads while the game runs, and a checker that runs without the game, for a pre-commit hook or CI.[/size][/*]
[/list]
[size=3][b][color=#ffd966]The native API: when your DLL knows more[/color][/b]
A header-only C++ client connects your DLL to the menu at runtime. Without Mods Config installed nothing is called, and your mod works as it does.[/size]
[list]
[*][size=3][b]Live preview:[/b] Each change reaches your code as the player makes it, and your mod is told of Save and Discard.[/size][/*]
[*][size=3][b]Content only your code knows:[/b] Options, states and whole pages of rows, asked as they're shown, such as a row for each item the player carries.[/size][/*]
[*][size=3][b]Your code on a button:[/b] A button runs your function, and its message shows in the help line.[/size][/*]
[*][size=3][b]Your own UI:[/b] Open it from the menu's front page, and hand its edits to the menu's Save and Discard.[/size][/*]
[*][size=3][b]Overrides:[/b] A setting something else sets in place of its value says so, so the player knows why a change does nothing.[/size][/*]
[*][size=3][b]Built to last:[/b] The API and the config spec schema only grow, so a DLL or a config spec made for 1.0 keeps working on every later version. A mod on the [url=https://github.com/ArthurHub/FO4-CommonFramework]FO4 Common Framework[/url] connects with no code, and previews a change by reloading its config.[/size][/*]
[/list]
[size=3]
[b]You can keep your existing MCM menu.[/b] Ship a config spec alongside it so players using Mods Config get the richer interface, while everyone else can continue using MCM.

[b]Getting started:[/b] Download the optional [b]Showcase[/b] package for working examples of the available features, or use the [url=https://github.com/ArthurHub/FO4-Mods-Config/blob/main/docs/for-mod-authors/ai-agent.md]AI agent prompt[/url] to generate a config spec from your existing mod. The [url=https://github.com/ArthurHub/FO4-Mods-Config/blob/main/docs/for-mod-authors/native-api.md]native API guide[/url] walks through connecting a DLL.[/size]

[size=4][b]Documentation[/b][/size]
[list]
[*][size=3][url=https://github.com/ArthurHub/FO4-Mods-Config/blob/main/docs/README.md#flat-fallout-4]Documentation and User Guide[/url][/size][/*]
[*][size=3][url=https://github.com/ArthurHub/FO4-Mods-Config/blob/main/docs/faq.md]FAQ and Troubleshooting[/url][/size][/*]
[*][size=3][url=https://github.com/ArthurHub/FO4-Mods-Config/blob/main/docs/changelog.md]Changelog[/url][/size][/*]
[*][size=3][url=https://github.com/ArthurHub/FO4-Mods-Config/blob/main/docs/for-mod-authors/README.md]Mod Author Documentation[/url][/size][/*]
[/list]

[size=4][b]Source Code[/b][/size]
[url=https://github.com/ArthurHub/FO4-Mods-Config]GitHub — ArthurHub/FO4-Mods-Config[/url] (GPL-3.0-or-later)

[size=4][b]Support[/b][/size]
If you like my work, consider supporting my mod development on [url=https://patreon.com/theartofdev]Patreon[/url].
[url=https://patreon.com/theartofdev][img]https://camo.githubusercontent.com/932ed7c82e6cf6c653059af7f533f1aba02ce4f3da0238f3a95da5815985ee2f/68747470733a2f2f7468656172746f666465762e776f726470726573732e636f6d2f77702d636f6e74656e742f75706c6f6164732f323032352f30362f6265636f6d655f615f706174726f6e5f627574746f6e2e706e67[/img][/url]

[size=4][b]Credits / Thanks[/b][/size]
This mod builds on the work of the Fallout modding community and public code.
[list]
[*][size=3]Ryan, rsm, McKenzie, alandtse, devartificial, and other [url=https://github.com/alandtse/CommonLibVR/tree/vr]CommonLib[/url] contributors.[/size][/*]
[*][size=3]Neanka, reg2k, and the [url=https://www.nexusmods.com/fallout4/mods/21497]Mod Configuration Menu[/url] team, whose menus this mod displays and whose design it follows.[/size][/*]
[*][size=3]The [url=https://github.com/Dear-Modding-FO4/DearModdingUI]DearModdingUI[/url] team, whose open source showed how to draw a menu in the game's own UI, read the game's input, and add an entry to the pause menu.[/size][/*]
[*][size=3]DCCStudios for [url=https://github.com/DCCStudios/F4SEMenuFramework]F4SE Menu Framework[/url], whose CommonLibF4 paired the game addresses of 1.10.984 and 1.11.x with the older ones.[/size][/*]
[*][size=3]The [url=https://github.com/libxse/commonlibf4]libxse CommonLibF4[/url] contributors, for the runtimes' functions and the list of broken Address Library files.[/size][/*]
[*][size=3]meh321 for [url=https://www.nexusmods.com/fallout4/mods/47327]Address Library for F4SE Plugins[/url], which finds the game's addresses on every version.[/size][/*]
[*][size=3]Omar Cornut and the contributors of [url=https://github.com/ocornut/imgui]Dear ImGui[/url], which draws the menu.[/size][/*]
[/list]
