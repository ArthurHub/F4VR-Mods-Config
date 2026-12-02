# Hotkey

An MCM hotkey: the key MCM has bound to it, in a box. On flat, in a loaded game, a press on the box picks another.

**Provides:** the row's text and help, the name of its key as MCM's menu names it (`Ctrl-Shift-F5`) or `None`, the key picked for it while one waits for a Save, and the reason for a hotkey that is not available, or for a picked key MCM holds for another hotkey or a control of the game.

- Laid out as a setting's row: the text, and the key in a box that ends where a control ends, before the slot.
- The box is `control-height` tall and has the key's name in `t-body` in its middle: `green` for the key MCM has, `amber` for a picked key, as a pending value. It is as wide as the name with `space-3` on each side, and at least 96 px (`KEY_MIN_WIDTH` in `HotkeyRows.cpp`, not a token), so a single key such as `F` is not a small square.
- A hotkey with no key says `None`.
- **Bindable** (flat, in a loaded game, opened by F10 or from the pause menu, where MCM's calls are there and hold the player's keys): the box is a button, with the hover and pressed looks. A press waits for a key: the box says `Press a key...` in the text color, and the next key of the keyboard or mouse button 3 to 8 is picked, with the Shift, Ctrl and Alt held, unless the hotkey's `allowModifierKeys` is off. A modifier alone does not end the wait, Esc (Back) cancels it, and the menu's open key is refused, with why in the help line, in red. While it waits, the open key does not close the menu.
- A key MCM holds is asked about before it is picked, as MCM's menu asks, in a [warning dialog](../ConfirmDialog/README.md#warning-dialog):
  - a control of the game, found by the key alone: "Key used by the game", "F5 is the game's key for: **Quicksave**. Binding will result in both actions being performed.", **Bind anyway** / **Cancel**;
  - another hotkey, of any mod: "Key held by another hotkey", "Ctrl-[ is used by the mod: **archSaveHotkey** for: **Creates a full save on key press**. Replacing will unbind the other hotkey.", **Replace** / **Cancel**.
  Cancel, and Back, leave the hotkey's key as it was; the confirming button picks it.
- A picked key is a pending change: the row has the pending mark, it counts in the unsaved changes and the tree's marks, and Discard takes it back. With the warning mark while MCM holds it, as MCM's menu asks before it binds a key: for another hotkey, of any mod, "Held by Another: the lamp. Save takes the key from it.", and for a control of the game, found by the key alone, "Used by the game: Quicksave. Save binds it anyway."
- The slot: Discard (the undo icon) while a key is picked, "Discard the change, back to G.", and Clear (the cross) for a hotkey with a key, "Clear the key: the hotkey has none.", which picks no key. A hotkey has no default, so no Reset.
- A **right click** or **Del** while the pointer is on a row that does not wait picks no key, as Clear does, also for a config spec's key binding; Del not while a text is typed. The help of a row with a key ends with "Right click or Del clears the key."
- **Not bindable** (VR, and flat elsewhere): the whole row is disabled (`BeginDisabled`, `opacity-disabled`), with the box's `track` and `frame-border` outline. A press does nothing, and the row has no pressed look. While the ray is on it, it has the hover look at full strength, so its help is seen to be its, as a [read-only](../ReadOnly/README.md) setting's row does. Its help has `(Read-only)` first, and on flat why not now: "(Read-only) Bind its key in a loaded game. Opens it.", "(Read-only) Load a save first: MCM reads the player's hotkeys as a save loads." in a new game, where MCM holds none of the keys its file has, and "(Read-only) MCM's calls are not there: bind its key in MCM's menu."
- Not available, with no `id` or with one the mod's `keybinds.json` does not have, so that MCM binds no key to it: it is disabled, with `None`, and its help is the reason alone: "Not available: the hotkey strobe is not in the keybinds.json of the mod."
- The key is read from MCM's files as the mod is selected, and again after a Save, which binds each picked key with MCM's own calls. A key MCM refuses stays picked, with the warning mark and "MCM did not bind it at the Save: MCM's log says why.", and the footer says the Save failed: "MCM did not bind 1 hotkey".

## A config spec's key binding

A config spec's `keyBinding` setting is the same box, in a setting's row: its slot is the setting's Discard and Reset. A key has no Shift, Ctrl or Alt. On flat it can be pressed also outside a loaded game, where MCM is not asked about the key; its own key is taken as it is, also the menu's open key. The dialog is the same: **Bind anyway** for a control of the game, and **Replace** for another mod's hotkey, which the Save takes the key from. In VR the row is read-only, as a setting of the other game: "(flat only) Opens it." The behavior is in [Key bindings](../../../../schema.md#key-bindings).

Don't offer to bind a button of a VR controller: MCM runs a hotkey for a key of the keyboard, the mouse or a gamepad. The behavior is in [MCM support](../../../../mcm.md#rows).
