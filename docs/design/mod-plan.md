# Work plan

What is left to build, in order, and the design questions still open. The design docs describe the mod as it is; finished work is in git history and the [changelog](../changelog.md).

## How the work is done

- One commit at a time, reviewed and tried in the game before it is committed. A milestone ends with its "done when", tried in the headset.
- Numbering: mod commits `M`, framework `F`, devbench (its own repository) `D`. A new commit takes the next free number: M195, F111, D2.
- Game-free code is unit tested ([testing](../agents/testing.md)); the commit that draws a control adds its parsing and tests.
- A commit that settles an open question updates the design docs.

## Milestones

| #   | Milestone         | Done when                                                                                              |
| --- | ----------------- | ------------------------------------------------------------------------------------------------------ |
| 14  | Localization      | The menu and a mod with no game plugin are shown in another language from translation files on disk    |
| 15  | Advanced features | A list and a hand pose of Immersive Flashlight VR are edited, and a transform is grabbed with the hand |
| 16  | Papyrus API       | A script-only mod reads its saved settings and is told of a Save                                       |

### 14. Localization

| #    | Repo      | Commit                                                                         |
| ---- | --------- | ------------------------------------------------------------------------------ |
| F99  | framework | `common::Strings`: a mod's texts by key, from its translation files            |
| M180 | mod       | The panel's texts are keys of the embedded `ModsConfigFO4_en.txt`              |
| M184 | mod       | The model's texts: key names, haptics, the activation sphere's rows, `cf.*`    |
| M181 | mod       | The language: the game's or the config's, its file on disk, changed on Save    |
| M182 | mod       | The menu's own config spec's texts are tokens of the mod's translation file    |
| M90  | mod       | A translation file is read for a config spec whose mod has no game plugin      |
| F100 | framework | The framework's own texts are `f4cf.` keys                                     |
| M185 | mod       | The native API tells a client the panel's language, and when it changes        |
| F101 | framework | A mod's texts follow the menu's language, through its client                   |
| M183 | mod       | docs: installing and writing a translation                                     |
| F102 | framework | A regional language with no file of its own reads its language's (`esmx`)      |
| M186 | mod       | The menu ships German, and a test checks each shipped file against the English |
| M187 | mod       | The Developer section and a config spec's report are translated               |
| M188 | mod       | The menu ships French, Spanish, Italian, Polish, Brazilian Portuguese, Russian |
| F103 | framework | The VR wrist buttons' words are `f4cf.` keys                                   |
| M189 | mod       | The shipped translations give the wrist buttons' words                         |
| F104 | framework | Overlay text draws its glyphs as it needs them, in any script the font has     |
| M190 | mod       | The framework's overlay text in any script                                     |
| F98  | framework | The CJK fonts of Windows, mapped on need, ordered by the text's language       |
| F105 | framework | A line break rule for CJK text, with kinsoku                                   |
| F106 | framework | Overlay text draws CJK from the CJK fonts                                      |
| F107 | framework | ImGui canvases draw CJK from the CJK fonts                                     |
| F108 | framework | Wrapped text breaks CJK by the rule; `controls::paragraph`                     |
| M191 | mod       | The menu's wrapped texts on `controls::paragraph`                              |
| F109 | framework | Wrapped text keeps its line breaks                                             |
| M192 | mod       | Page texts keep their line breaks                                              |
| M193 | mod       | The menu ships Japanese, Traditional and Simplified Chinese, Korean            |
| M194 | mod       | docs: CJK                                                                      |
| F110 | framework | Flat: typing CJK through the Windows IME                                       |

How a mod's own texts are translated, the same in every mod on the framework (Cheat Tools moves to it in its own series):

- The code shows a text by its key (`get("footer.save")`, `format("changes.count", n)` with `{}` or `{0}` placeholders). A plural is two keys, `.one` and `.other`, picked by `n == 1`.
- The English is `data/strings/<Mod>_en.txt` in the game's translation file format (`$key`, a tab, the text), kept UTF-8 and embedded in the DLL. A unit test checks that every key the code uses is in it.
- The framework's own texts are `f4cf.` keys in its `f4cf_en.txt`, embedded in the framework and looked up after the mod's English. A mod rewords a framework text by giving its key. The release's `<Mod>_en.txt` is both files in one, so a translator has one file.
- A text whose wording differs on flat is a second key, `<key>.flat`, in the same file.
- A text is looked up file by file: `Data\Interface\Translations\<Mod>_<language>.txt` on disk, then `<Mod>_en.txt` on disk, then the mod's embedded English, then the framework's, else the key shows. On flat each file is asked for `<key>.flat` before `<key>`, so a translation without flat wording still shows its language. A file is UTF-16 LE with its BOM or UTF-8; the keys a disk file misses are logged.
- The language is the game's `sLanguage`, or the mod config's when it sets one, as a language the game has no translation of (`uk`). It covers the mod's own texts, the config specs' own files M90 reads and, from F101, the texts of the mods on the framework; MCM mods and config specs with a game plugin stay in the game's language, as F4SE loads theirs.
- Stay English: the log, the spec checker, and a config spec's problem messages, which the Developer section and a config spec's report show as the log has them. Key names are translated.
- A text too long for its place ends in an ellipsis and shows in full on hover or the help line.
- Contributed translations ship in the release.

- **F99** moves Cheat Tools' string table and file reader into the framework, with the lookup above and the packaging function that writes the release's English. M180 moves FallUI's file reader onto its decoding.
- **M181**: the Language row on the menu's front page lists the game's language and each installed `ModsConfigFO4_<language>.txt`, by the name its `language.name` gives. A Save of another loads the panel's texts again and reads every config spec again, at once, as a config spec's texts are translated when it is read.
- **M182**: the menu's own `spec.json` gives tokens without a fallback, translated by the mod's own texts; the spec checker reads the embedded English.
- **M90** reads a config spec's own `Interface\Translations\<modName>_<language>.txt`, in the panel's language and then English, with `.flat` keys, before the game's translations: F4SE loads translations only for an enabled game plugin, in the game's language.
- **F100**: a switcher's Off and On and the VR keyboard's Space, Clear and Done are `f4cf.` keys; its Shift, Caps, Backspace and Enter are drawn as symbols. The flat pause menu's entry is the mod's text, a brand name.
- **M185**: API version 3 gives the panel's language, and a `LanguageChanged` menu event, which a client of an older header leaves alone.
- **F101**: the framework's client loads the mod's `common::Texts` in the menu's language as it connects and on the event, so a mod on the framework follows the menu with no code of its own. What the mod handed the menu once as a text, as a quick launch entry's, is handed again.
- **F102**: the game's `esmx` reads `ModsConfigFO4_es.txt`, so one Spanish file serves both.
- **M186**, **M188**: the mod ships `ModsConfigFO4_<language>.txt` in `data/mod/Interface/Translations`, UTF-8, translated by machine and open to fixes, for every language of the game whose letters Roboto has. A unit test checks each has every key of the English and the framework's, with its values (`{}`, `{1}`, their formats) and tags. Polish and Russian have more plural forms than `.one` and `.other`, so their `.other` puts the number where any form reads right (`Niezapisane zmiany: 5`). Japanese and Chinese wait for F98.
- **F103**, **M189**: the words under a minimized panel's Restore and Exit wrist buttons are `f4cf.wrist.restore` and `f4cf.wrist.exit`, looked up as the buttons show. A long word draws smaller to fit, so German and Russian take shorter ones (`ANZEIGEN`, `ПОКАЗАТЬ`), which their help texts name.
- **F104**, **M190**: the VR overlay's text (the wrist buttons, Adjust in world) baked only ASCII and Latin-1, so Russian and Polish drew as `?`. Its glyphs are now drawn on a worker as text needs them, into a 2048x2048 atlas on the GPU; a glyph comes from the first font in a list that has it, where F98 adds a CJK font.
- **F98**, **F106**, **F107**: a CJK character the main font lacks comes from Windows' Yu Gothic Medium, Microsoft YaHei, Microsoft JhengHei Bold or Malgun Gothic (and their bolds for the bold face), mapped read-only on Windows' thread pool the first time one is drawn, or as a renderer starts where the text's language is CJK, and drawn as a one-em blank until then. The language's font comes first (`ja` Yu Gothic, `cn` JhengHei, `zhhans` and any other YaHei, `ko` Malgun), scaled to the main font's em; a new language reorders them. Arabic and other scripts that need shaping are not drawn.
- **F105**, **F108**, **M191**: wrapped text breaks between Chinese and Japanese characters, with kinsoku (no line starts with `。` or `」`); Korean breaks at its spaces, and a CJK word too long for a line is cut between its letters. The menu's wrapped texts go through `controls::paragraph`, as ImGui's own wrap knows none of it; **F109**, **M192** keep their line breaks.
- **M193**: the menu ships `ja`, `cn` (Traditional), `zhhans` (Simplified) and `ko`, translated by machine; a `[.render]` test draws each language's pages.
- **F110**: an IME composition's text is read from the IME in UTF-16 as it ends, past the game's code-page message loop, and kept from the game; on flat the IME's windows are put at the field. Built, untested in the game: no CJK IME was installed. A plain keyboard layout outside the code page types `?` (a known limitation). The VR keyboard types no CJK.

### 15. Advanced features

| #    | Repo | Commit                                                        |
| ---- | ---- | ------------------------------------------------------------- |
| M143 | mod  | List                                                          |
| M133 | mod  | HandPose                                                      |
| M144 | mod  | Transform: grabbed with the hand                              |
| M147 | mod  | Menu color                                                    |
| M99  | mod  | The Categories page imports the categories of MCM Categorizer |

- **M143** edits a [List](design-system/project/components/List/README.md); Immersive Flashlight has 5. The design is written, not reviewed yet.
- **M133** edits a [Hand pose](design-system/project/components/HandPose/README.md); Immersive Flashlight has 4. Design written, not reviewed; open: whether the menu's FRIK tag is over a mod's own, and the joint ranges.
- **M144** lets the player grab a transform's object and move it by hand. Design open: [grabbing a transform](#commonframework-controls).
- **M147** lets the player change the menu's color: one house color in the mod's config, from which the tokens' green is made (rules, hover, selection, text), with Pip-Boy presets and a custom color in the mod's own config spec. The drawing reads the theme that is set, so the commit builds a theme from the color and sets it. Amber (pending) and red (invalid) must stay readable, so an amber or red menu would lose them. Open: [menu color](#ui).
- **M99** adds an `Import from MCM Categorizer` button at the top of the [Categories page](architecture.md#mod-categories), shown when [MCM Categorizer](https://www.nexusmods.com/fallout4/mods/66311)'s `Data/MCM/Settings/MCMCategorizer.ini` exists. It gives each mod in one of its categories that name as a pending choice (Save keeps, Discard takes back); the file is only read. It keeps its categories in one value in its own encoding; F4SEMenuFramework reads the same value and is the reference. First check that MCM Categorizer runs with MCM VR: if not, no player has the file and the commit is dropped.

### 16. Papyrus API

Design: [Papyrus API](architecture.md#papyrus-api).

| #   | Repo | Commit                                                                      |
| --- | ---- | --------------------------------------------------------------------------- |
| M92 | mod  | The Papyrus getters, with config specs loaded when the game's data is ready |
| M93 | mod  | The Papyrus event after a Save                                              |
| M94 | mod  | docs: the script author's guide                                             |

## Design system upkeep

- Tokens: the usage text of `space-6` and `red` in `tokens.json` (from which `src/Theme.h` is generated) still names the row's gutter, which is gone.

## Open questions

Not assigned to a milestone.

### CommonFramework controls

- **Grabbing a transform** (M144): the player grabs the object the transform places and moves it with the hand. The menu needs where the object is in the world, and to turn a place of the hand back into the transform's value, through the node it sits on. A proposal: a callback that, without side effects, gives the world positions of the configured position and of three axis offsets from it in one frame, from which an invertible affine mapping converts back to config coordinates, also for an attachment that moves. Open: the API, what the framework can answer by itself, and a mapping that cannot be inverted.
- **Buttons:** cancel and progress for a running action.

### Localization

- Placeholders, plurals and runtime values in a text.
- Whether an asset path can vary by language.
- A tool that finds missing and unused tokens.

### Native API

- Whether a host-owned custom panel is needed.

### Papyrus API

- How a color is returned to a script.
- Whether the getters run without waiting (`NoWait`), which needs them thread-safe. MCM's do not.
- How soon a getter sees a file that was changed outside the menu.
- What happens to a script that calls a missing `ModsConfigFO4` script, so a script mod can treat the menu as optional; checked in the game.
- Whether scripts are told to read their settings again after a save is loaded.
- Whether script mods get live preview: a preview event, and getters that return pending values.
- Whether scripts can change settings.

### Save

- Whether to keep a last-good copy of a file, against a crash during its write.

### UI

- Whether world geometry hides the Full panel, and where it goes when a wall is closer than its distance.
- Accessibility beyond the panel's scale.
- Menu color (M147): which presets it has while amber and red mean a pending and an invalid change, and whether a "Match the Pip-Boy color" choice reads the game's Pip-Boy color and follows it.
- A ray press for vrui buttons, if vrui buttons end up in the panel, out of finger reach.

### Profiles, backups and portability

- Back up and restore all mod configurations, or one mod's.
- Files that cannot be restored safely, and how that is explained.
- Global profiles or per-mod profiles.
- Paths that include the player's My Games folder, across machines.
- Restoring over newer external changes.
- An author's presets as profiles shipped beside the config spec.
