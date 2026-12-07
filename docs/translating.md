# Translating the Menu

## Make the File

1. Copy `ModsConfigFO4VR_en.txt`, which the mod installs in `Data\Interface\Translations`, to `ModsConfigFO4VR_<language>.txt`, with your game's code for the language, as in its own `Fallout4_<language>.txt` there (`de`, `fr`, `ru`). In flat Fallout 4 the files are `ModsConfigFO4_en.txt` and `ModsConfigFO4_<language>.txt`; the texts are the same, so one translation serves both under the two names.
2. Change the text after each tab, and keep the key before it. `language.name` is your language's name, as the **Language** row lists it. The `f4cf.` keys at the end are words the menu shares with other mods built on F4VR Common Framework, as the VR keyboard's Space and Done: translate them too.
3. Keep `{}`, `{0}` and `{1}`: the menu puts values there, and `{1} {0}` puts them in another order. Keep any tag, as `<font color='...'>`, and `\n`, a line break. A `.one` key is the text for one, `.other` for any other number: where your language words 2 and 5 differently, put the number where any form reads right, as `Niezapisane zmiany: {}` in Polish. A `.flat` key is the text in flat Fallout 4 where it differs.
4. Save it as UTF-8.

## Install and Test It

- Put it in `Data\Interface\Translations`, beside the English file. With a mod manager, make a mod of its own that has only `Interface\Translations\ModsConfigFO4VR_<language>.txt` (`ModsConfigFO4_<language>.txt` in flat Fallout 4).
- In the game, open the menu, pick **Mods Config FO4 VR** (**Mods Config FO4** in flat Fallout 4), select your language under **Language** on its front page, and Save. A text your file lacks shows in English.
- To see an edit, pick another language, Save, then pick yours again and Save: the file is read again, with no restart.
- The log says how many texts your file lacks: `Documents\My Games\Fallout4VR\F4SE\ModsConfigFO4VR.log`, or `Fallout4\F4SE\ModsConfigFO4.log` in flat Fallout 4. Set **Log level** to **Debug**, on the menu's **Developer** page, to have it list them.

## Share It

You may publish your translation as a mod of its own, with only the file. Contributions are welcome too: send it on [GitHub](https://github.com/ArthurHub/F4VR-Mods-Config/issues) or Nexus, and it ships with the mod, so every player has it. The languages the mod ships are translated by machine, so a better wording of one is welcome as well: start from its file, `ModsConfigFO4VR_de.txt` for German (`ModsConfigFO4_de.txt` in flat Fallout 4, and in the mod's source, `data/strings/`).
