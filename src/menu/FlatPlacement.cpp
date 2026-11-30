#include "FlatPlacement.h"

#include <algorithm>

namespace mods_config::menu
{
    /**
     * The panel on the flat screen: laid out at its own pixel size, as VR's, and drawn centered at the scale that makes
     * it the given share of the screen's height, or less where that would be wider than FLAT_PANEL_MAX_WIDTH_SHARE of the
     * screen. A screen of no size, before the game's window exists, draws it 1:1 at the corner.
     */
    FlatPlacement flatPanelPlacement(const int screenWidth, const int screenHeight, const float panelWidth, const float panelHeight, const float heightShare)
    {
        if (screenWidth <= 0 || screenHeight <= 0 || panelWidth <= 0.0f || panelHeight <= 0.0f) {
            return {};
        }
        const auto width = static_cast<float>(screenWidth);
        const auto height = static_cast<float>(screenHeight);
        const float scale = (std::min)(height * heightShare / panelHeight, width * FLAT_PANEL_MAX_WIDTH_SHARE / panelWidth);
        return { .left = (width - panelWidth * scale) * 0.5f, .top = (height - panelHeight * scale) * 0.5f, .scale = scale };
    }

    /**
     * The badge of the minimized panel on the flat screen: at its top right, where the HUD has nothing, at the panel's
     * scale, FLAT_BADGE_MARGIN_SHARE of the screen's height from its top and right edges.
     */
    FlatPlacement flatBadgePlacement(const int screenWidth, const int screenHeight, const float badgeWidth, const float scale)
    {
        const float margin = static_cast<float>(screenHeight) * FLAT_BADGE_MARGIN_SHARE;
        return { .left = static_cast<float>(screenWidth) - margin - badgeWidth * scale, .top = margin, .scale = scale };
    }
}
