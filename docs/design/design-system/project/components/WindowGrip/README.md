# WindowGrip

The grips of the Full panel's bottom corners, which resize it: on flat both, with the mouse, the panel being a window on the screen; in VR the bottom right one alone, with the trigger of the hand that points.

**Provides:** whether the cursor is on a grip that a press would take, and whether its drag lasts.

- One in each bottom corner. It fills the corner inside the panel's border, as Dear ImGui draws a window's grip: from the border's inner edge, 32 px along each side from the corner (the framework's `WINDOW_GRIP_PIXELS`), and along the curve of the border's inner edge (`radius-panel` less `border-panel`). It always reaches past the curve, so it never shrinks to the sliver between the curve and its chord.
- `rule` at rest, so it is seen without drawing the eye; `green` while the cursor is on it and a press would take it, and while its drag lasts.
- A press takes it in a 32 px square of its corner (`WINDOW_GRIP_HIT_PIXELS`), and in VR, where the grip is larger, 38 px along each side (`PANEL_GRIP_PIXELS`), a pull of the trigger in a 72 px square (`PANEL_GRIP_HIT_PIXELS`), for the wand's shake, with the press's pulse. An item over the square takes the press first, as the footer's Save does at the right.
- Dragged, the right grip moves the window's right and bottom edges, and the left grip its left and bottom edges, keeping the right edge in place. The window lays out again each frame of the drag: a larger window has more room for its rows, with its text at the same size. It stops at its least size, VR's least panel (16 by 10 units), and stays on the screen.
- In VR the corner follows the ray and the panel's top left corner stays, along its curve: the room for its rows grows from 16 by 10 to 55 by 35 units, laid out again each frame. No drag starts while a dialog, a dropdown's list or the keyboard is open, or while a hotkey's row waits for a key. The size is written as the trigger is let go.
- Flat: a press on the window that no item takes moves it: the gaps between rows, the panes' backgrounds, the padding, the title bar's empty part. No drag starts while a dialog or a dropdown's list is open, or while a hotkey's row waits for a key.

The framework draws it (`core/imgui/CanvasGrip.h`): on flat `imgui::setWindow` in `flat/imgui/CanvasWindow.h`, in VR `UIImGuiPanel::setCornerResize`. The behavior is in [Flat Fallout 4](../../../../flat-fallout4.md) and in [VR interaction](../../../../architecture.md#vr-interaction).
