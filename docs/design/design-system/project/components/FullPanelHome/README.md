# FullPanelHome

The menu's front page: what the menu opens on, with no mod selected.

**Provides:** how many mods of each kind the menu has, the quick launch entries (each a mod's own config UI, registered through the native API, with its help, its `buttonText`, and why it does not run), the last three mods the player opened, each with the page it was left on, the mods whose saved changes wait for a restart, and the mods that are not available, each with its reason.

- Breadcrumbs: `MODS CONFIG FO4` alone, selected: solid `green` with `on-green` text, as a selected tree row. It is the page's only entry: pressing it, or Back from a mod's front page, lands here. No tree row is selected and no mod is expanded. Back on this page closes the menu.
- The title bar's Help is `? Help` here, as on any page until the player first opens the Help page, which is most often on this one ([FullPanel](../FullPanel/README.md)).
- **The first line**, `control-height` tall, in the place of an intro: the overview, and **Menu settings** at its right. There is no version: it is on the menu's own settings page.
  - The overview, `t-body`, on one line: how many mods of each kind in `green-muted`, `11 mods: 7 MCM, 4 config spec`, a kind with none left out; a `rule` bar; then the status after a dot of its color: `All loaded` in `green`, or what needs attention in `amber`, `1 not available`, `2 restart`, joined by commas. The status ends in an ellipsis before Menu settings does. It is not pressed: Notices, open below it, has each one.
  - Menu settings: a secondary button as wide as its text, the gear icon ([ButtonRow](../ButtonRow/README.md)'s `gear`) before `Menu settings`. A press opens the menu's own mod, Mods Config FO4, at its front page. Its help: "The menu's own settings: its buttons, the panel and the pointer."
- Then the sections, in this order: Quick launch, Recent, Notices, and Developer while the Developer tools are on ([FullPanelDeveloper](../FullPanelDeveloper/README.md)). Then the tip, last.
- **Quick launch**, **Recent** and **Notices** are headings that fold, as a [SectionHeader](../SectionHeader/README.md) that folds is, with the hover look of a row while the ray is on them. Each is open each time the menu opens. Their help is in the help line:
  - Quick launch: "Mods with a configuration of their own, which opens from here."
  - Recent: "The mods you opened last, at the page you were on."
  - Notices: "What needs your attention: a restart of the game, or a mod that is not available."
- **Quick launch**: one row per entry, the entries of the mods' native clients, sorted as the mods are. The name on the left, and in the control column a button (160 px) that says the entry's `buttonText`, or `Open`. The whole row is the target, as a [button row](../ButtonRow/README.md)'s is. The help line has the entry's help.
  - An entry whose function does not run, as one of a client that is cut off, is disabled, and its help is the reason.
  - What a press did is in the help line while the ray is on the row: its message in `green` after the info mark, before the entry's help, or in `red` after the invalid mark when it failed, as a button row's result.
- **Recent**: the last three mods the player opened, newest first, each a row of its name and, after a `·` in `green-muted`, the page it was left on, then the arrow of a row that opens. A mod left on its front page has no page after it. The whole row is pressed, and opens the mod at that page, or at its front page when the page is no longer there; the help line says where: "Opens its Beam page, where you were last."
  - The config keeps them, so they last from one run of the game to the next. A mod that is not installed or not available is left out, and an older one shows in its place.
  - On a fresh install it is empty, so it is left out.
- **Notices**: first a [RestartNotice](../RestartNotice/README.md) line per mod whose saved changes wait for a restart, then one `green-muted` text line per mod that is not available, with the reason: the same reason the help line shows on the mod's disabled row in the tree.
- A section with nothing in it is left out, its heading too.
- **The tip**: the page's last line, `t-body` in `green-muted`, after the info mark: `Tip:` in `green`, then one tip, picked at random each time the menu opens, from the panel's texts. A tip of a control the config turns off is not picked, and a binding is said as the Help page says it. Tips such as: "Long press the grip while pointing to move the menu.", "Search finds a setting by its name in every mod.", "A value in amber is not saved yet: Save in the footer writes it.", "Point at a greyed setting: the help line says why.", "Minimize hides the menu as it is; Restore on your wrist shows it again."
- There is no editing session here, so Discard and Save are disabled; the help line shows the help of the row under the ray.
