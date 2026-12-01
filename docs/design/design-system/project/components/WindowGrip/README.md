# WindowGrip

Flat only: the grips of the window's bottom corners, which resize it with the mouse. The window is the Full panel on the flat screen; in VR the panel has none.

**Provides:** whether the cursor is on a grip that a press would take, and whether its drag lasts.

- One in each bottom corner. It fills the corner inside the panel's border, as Dear ImGui draws a window's grip: from the border's inner edge, 32 px along each side from the corner (the framework's `WINDOW_GRIP_PIXELS`), and along the curve of the border's inner edge (`radius-panel` less `border-panel`). It always reaches past the curve, so it never shrinks to the sliver between the curve and its chord.
- `rule` at rest, so it is seen without drawing the eye; `green` while the cursor is on it and a press would take it, and while its drag lasts.
- A press takes it in a 32 px square of its corner (`WINDOW_GRIP_HIT_PIXELS`). An item over the square takes the press first, as the footer's Save does at the right.
- Dragged, the right grip moves the window's right and bottom edges, and the left grip its left and bottom edges, keeping the right edge in place. The window lays out again each frame of the drag: a larger window has more room for its rows, with its text at the same size. It stops at its least size, VR's least panel (16 by 10 units), and stays on the screen.
- A press on the window that no item takes moves it: the gaps between rows, the panes' backgrounds, the padding, the title bar's empty part. No drag starts while a dialog or a dropdown's list is open, or while a hotkey's row waits for a key.

The framework draws it: `imgui::setWindow` in `flat/imgui/CanvasWindow.h`. The behavior is in [Flat Fallout 4](../../../../flat-fallout4.md).
