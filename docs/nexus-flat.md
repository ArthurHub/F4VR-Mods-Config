# Short description

A modern configuration menu for Fallout 4 mods. Access your existing MCM menus and directly configure mods that support it, with live preview of supported changes, search across every mod, and MCM hotkeys bound in the menu.

# Full description

[center][img width=732]https://raw.githubusercontent.com/ArthurHub/F4VR-Mods-Config/main/docs/assets/flat-front-page.jpg[/img][/center]

[size=4][b]Getting Started[/b][/size]
[list=1]
[*][size=3]Install the mod and its requirements.[/size][/*]
[*][size=3]In game, press [b][color=#ffd966]Home[/color][/b] to open the menu, or [b][color=#ffd966]A[/color][/b] with the [b][color=#ffd966]left stick[/color][/b] pressed in on a gamepad, or pick [b][color=#ffd966]MODS CONFIG FO4[/color][/b] in the pause menu's Settings.[/size][/*]
[*][size=3]Use the [b][color=#ffd966]mouse[/color][/b] to select and the [b][color=#ffd966]wheel[/color][/b] to scroll.[/size][/*]
[*][size=3]Press [b][color=#ffd966]Esc[/color][/b] to go back.[/size][/*]
[*][size=3]Press [b][color=#ffd966]Ctrl+F[/color][/b], or [b][color=#ffd966]Y[/color][/b] on a gamepad, to search the mods.[/size][/*]
[*][size=3]The menu's [b][color=#ffd966]Panel[/color][/b] page sets another open key, with Ctrl, Alt or Shift, and a gamepad's button or chord to open it.[/size][/*]
[*][size=3]With a gamepad: the [b][color=#ffd966]right stick[/color][/b] moves the cursor, [b][color=#ffd966]A[/color][/b] or [b][color=#ffd966]RT[/color][/b] presses, [b][color=#ffd966]B[/color][/b] goes back, [b][color=#ffd966]X[/color][/b] clears a hotkey's key, and the [b][color=#ffd966]left stick[/color][/b] scrolls, and steps a slider pushed to a side.[/size][/*]
[*][size=3]Select a mod from the list and start configuring it.[/size][/*]
[/list]

[size=3][b]Useful controls:[/b][/size]
[list]
[*][size=3][b]Move and resize:[/b] Drag the window to move it, and its bottom corners to resize it. Drag the gap beside the mod list to widen the list.[/size][/*]
[*][size=3][b]Minimize:[/b] Use the – button in the title bar, or press Shift+Home. Press Home or Shift+Home to bring it back without losing your place or changes. Another mod's menu opened over it minimizes it until that menu closes.[/size][/*]
[*][size=3][b]Help:[/b] Select [color=#ffd966][b]? Help[/b][/color] in the title bar to see the controls and tips.[/size][/*]
[/list]

[size=4][b]Features[/b][/size]

[b][color=#ffd966]A menu that keeps you in the game[/color][/b]
[list]
[*][size=3][b]Live preview:[/b] Supported mods apply changes immediately, so you can see the results in the world before saving. The game keeps running while the menu is open.[/size][/*]
[*][size=3][b]Rich controls:[/b] Sliders, switches, dropdowns, text input, color pickers, and positions edited with sliders.[/size][/*]
[*][size=3][b]Your window:[/b] Move it, resize it, and set its text size and background opacity. It remembers where you left it.[/size][/*]
[*][size=3][b]Minimize and restore:[/b] Hide the window to look at your changes, then bring it back without losing your place.[/size][/*]
[/list]

[size=3][b][color=#ffd966]Native mod configuration[/color][/b]
Mods with native support expose their settings directly, including INI and TOML configuration files and Papyrus settings. No manual file editing is needed.[/size]
[list]
[*][size=3][b]Save or Discard:[/b] Changes aren't written to configuration files until you save. Discard restores the previous values, including changes already previewed in the game.[/size][/*]
[*][size=3][b]Undo and Reset:[/b] Changed settings are highlighted. Undo individual changes or restore default values.[/size][/*]
[*][size=3][b]Know when changes apply:[/b] Settings indicate whether they take effect live, on Save, or after restarting the game.[/size][/*]
[*][size=3][b]Validation:[/b] Invalid values are highlighted with an explanation, preventing accidental saves of invalid settings.[/size][/*]
[*][size=3][b]Unsaved changes protection:[/b] The menu asks before leaving a mod or closing with pending changes.[/size][/*]
[/list]

[size=3][b][color=#ffd966]Your existing MCM mods[/color][/b]
Mods Config also displays your existing MCM menus in the same interface, without requiring mod authors to change anything.[/size]
[list]
[*][size=3][b]MCM compatibility:[/b] Browse existing pages, settings, images, help text, and translations. Supported buttons and presets execute their original scripts.[/size][/*]
[*][size=3][b]Keep and Revert:[/b] MCM changes take effect immediately, just as they do in MCM. Keep accepts the changes, while Revert restores the previous settings.[/size][/*]
[*][size=3][b]Hotkeys:[/b] Bind an MCM mod's hotkey in the menu: press its key, press the new key, and Save. The menu warns before taking a key the game or another hotkey uses. [b]MCM Hotkeys[/b] has every mod's hotkeys on one page.[/size][/*]
[*][size=3][b]Color pickers:[/b] A color set with red, green and blue sliders, as FallUI's custom color, is edited with the color picker.[/size][/*]
[/list]
[size=3]
[b]MCM is still required for MCM-based mods.[/b] Mods Config provides the interface, but does not replace MCM's underlying functionality. Some MCM-specific Flash controls are not available in Mods Config; see the documentation for compatibility details.[/size]

[center][url=https://raw.githubusercontent.com/ArthurHub/F4VR-Mods-Config/main/docs/assets/flat-mcm-mod.jpg][img width=355]https://raw.githubusercontent.com/ArthurHub/F4VR-Mods-Config/main/docs/assets/flat-mcm-mod.jpg[/img][/url] [url=https://raw.githubusercontent.com/ArthurHub/F4VR-Mods-Config/main/docs/assets/flat-pause-menu-entry.jpg][img width=355]https://raw.githubusercontent.com/ArthurHub/F4VR-Mods-Config/main/docs/assets/flat-pause-menu-entry.jpg[/img][/url][/center]

[size=3][b][color=#ffd966]Find and organize your settings[/color][/b][/size]
[list]
[*][size=3][b]Search across mods:[/b] Search for a setting by name, even if you don't remember which mod it belongs to. Matching mods and pages show their result counts, and pages filter to matching settings.[/size][/*]
[*][size=3][b]Categories:[/b] Large mod lists are grouped into categories such as Gameplay, Interface, and Settlements. Reassign mods, pin the ones you use most to Favorites at the top, or create your own categories.[/size][/*]
[*][size=3][b]Helpful notices:[/b] See why a mod cannot be configured, such as a missing dependency, or which saved settings require a game restart.[/size][/*]
[*][size=3][b]Your language:[/b] The menu comes in English, German, French, Spanish, Italian, Polish, Brazilian Portuguese, Russian, Japanese, Chinese (Traditional and Simplified) and Korean, and follows your game's language, or the one you pick. [url=https://github.com/ArthurHub/F4VR-Mods-Config/blob/main/docs/translating.md]Translate it[/url].[/size][/*]
[/list]

[center][url=https://raw.githubusercontent.com/ArthurHub/F4VR-Mods-Config/main/docs/assets/flat-search.jpg][img width=355]https://raw.githubusercontent.com/ArthurHub/F4VR-Mods-Config/main/docs/assets/flat-search.jpg[/img][/url][/center]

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
[size=3]If the menu does not open, see the [url=https://github.com/ArthurHub/F4VR-Mods-Config/blob/main/docs/faq.md]FAQ and Troubleshooting[/url] guide.[/size]

[size=4][b]Fallout 4 VR[/b][/size]
[size=3]Playing in VR? [url=https://www.nexusmods.com/fallout4/mods/110945]Mods Config FO4 VR[/url] is the same menu, standing in the world and worked with your controllers.[/size]

[size=4][b]First Release — Feedback Welcome[/b][/size]
[size=3]This is the first release for flat Fallout 4, and I'd particularly appreciate feedback on how the menu feels to use. Are the controls intuitive? Is anything confusing or awkward?

If you encounter a bug, please report it on [url=https://github.com/ArthurHub/F4VR-Mods-Config/issues]GitHub[/url] or in the Nexus Bugs tab.[/size]

[size=4][b]For Mod Authors[/b][/size]

[size=3]Want your mod to support Mods Config?

[b]Existing MCM menus work without modification.[/b] For a richer configuration experience, you can add a [b]config spec[/b] — a single JSON file that describes your mod's settings, with no additional code required. The same config spec works in Fallout 4 and Fallout 4 VR.

A config spec can provide:[/size]
[list]
[*][size=3][b][color=#ffd966]Direct configuration:[/color][/b] Edit INI and TOML files, including files in My Games, and Papyrus globals and properties. File comments and formatting are preserved.[/size][/*]
[*][size=3][b][color=#ffd966]Rich menus:[/color][/b] Nested pages, collapsible sections, conditional controls, warnings, presets, images, and more.[/size][/*]
[*][size=3][b][color=#ffd966]Your players' language:[/color][/b] Write texts as [b]$[/b] tokens and ship a translation file per language; the menu shows your page in its language, the game's or the one players pick.[/size][/*]
[*][size=3][b][color=#ffd966]Safe editing:[/color][/b] Save, Discard, Undo, Reset, validation, and per-setting control over when changes take effect.[/size][/*]
[*][size=3][b][color=#ffd966]Live preview:[/color][/b] Preview changes to globals and properties, integrate with F4VR Common Framework automatically, or use the native API for your own DLL.[/size][/*]
[*][size=3][b][color=#ffd966]Developer tools:[/color][/b] Inspect configuration errors and warnings in the game, and edit a live copy of your config spec that reloads while the game runs.[/size][/*]
[/list]
[size=3]
[b]You can keep your existing MCM menu.[/b] Ship a config spec alongside it so players using Mods Config get the richer interface, while everyone else can continue using MCM.

[b]Getting started:[/b] Download the optional [b]Showcase[/b] package for working examples of the available features, or use the [url=https://github.com/ArthurHub/F4VR-Mods-Config/blob/main/docs/for-mod-authors/ai-agent.md]AI agent prompt[/url] to generate a config spec from your existing mod.[/size]

[size=4][b]Documentation[/b][/size]
[list]
[*][size=3][url=https://github.com/ArthurHub/F4VR-Mods-Config/blob/main/docs/README.md#flat-fallout-4]Documentation and User Guide[/url][/size][/*]
[*][size=3][url=https://github.com/ArthurHub/F4VR-Mods-Config/blob/main/docs/faq.md]FAQ and Troubleshooting[/url][/size][/*]
[*][size=3][url=https://github.com/ArthurHub/F4VR-Mods-Config/blob/main/docs/changelog.md]Changelog[/url][/size][/*]
[*][size=3][url=https://github.com/ArthurHub/F4VR-Mods-Config/blob/main/docs/for-mod-authors/README.md]Mod Author Documentation[/url][/size][/*]
[/list]

[size=4][b]Source Code[/b][/size]
[url=https://github.com/ArthurHub/F4VR-Mods-Config]GitHub — ArthurHub/F4VR-Mods-Config[/url] (GPL-3.0-or-later)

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
