# ConfirmDialog

The modal that asks what to do with unsaved changes before leaving a mod or closing the menu: Save, Discard or Cancel.

**Provides:** the mod's name, the pending count, and what the player was about to do.

- 576 px wide, centered on the panel, on `popup` with a 2 px `green` border and `radius-popup`; `space-6` padding. The panel behind is dimmed with `scrim` (`ModalWindowDimBg`).
- Title in `t-title`, one sentence in `t-body` that names the mod and the next step.
- Buttons right-aligned: Cancel (quiet), Discard (secondary), Save (primary). Back is Cancel.
- An MCM mod's changes are made in the game already, so nothing is unsaved: the title is "Keep changes?", the sentence "Companion Command has 1 change made. Keep it before you open FRIK?", and the buttons Cancel, Revert and Keep, in the same places and looks.
- `ImGui::BeginPopupModal` with `AlwaysAutoResize`, positioned with `SetNextWindowPos` at the panel center.

## Warning dialog

A dialog that warns before something with a cost: the same modal, its warning in `red` and what it warns of in `amber`.

- The frame is `red` (`beginDialog` with `Tone::Error`), and the title has the red invalid mark before it (`dialogTitle`), so the warning is told by more than its color.
- The text is short lines, and what it warns of (a game control, a mod, a hotkey) is on a line of its own, set in `space-4`, in `amber` (`dialogHighlight` with `Tone::Warning`), so it stands out from the text without reading as the error.
- The confirming button is `red` with its text `on-red` (`ButtonLook::Danger`), as a [dangerous confirmation](../ButtonRow/README.md)'s, and Cancel is quiet beside it. Back is Cancel.
- Used by a [hotkey](../Hotkey/README.md)'s key that a control of the game or another hotkey holds: "Key used by the game" with Bind anyway, and "Key held by another hotkey" with Replace.
