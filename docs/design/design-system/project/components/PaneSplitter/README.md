# PaneSplitter

Flat only: the gap between the tree and the page, which the mouse drags to make the tree wider or narrower. In VR it is the same gap, and is not dragged.

**Provides:** the tree's width; whether the cursor is on the gap, and whether its drag lasts.

- The `space-4` gap between the tree and the content pane, as on VR: the splitter adds no room, and is the whole gap.
- At rest it is only the gap. While the cursor is on it, and while its drag lasts, a `border-frame` line in `green` runs down its middle, as high as the panes.
- Dragged, the tree's width follows the cursor, from 4 units up to what leaves the page 9 units. The tree keeps its width: a window too narrow for it shows it narrower, and it widens again with the window.
- The width the drag leaves is kept at once, as a drag of the window is ([WindowGrip](../WindowGrip/README.md)).

The framework draws it: `controls::paneSplitter` in `core/imgui/controls/Panes.h`. The behavior is in [Flat Fallout 4](../../../../flat-fallout4.md).
