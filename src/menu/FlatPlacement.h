#pragma once

namespace mods_config::menu
{
    /**
     * Where a canvas is drawn on the flat screen: its top-left corner in the screen's pixels, and the scale it is drawn
     * at, from its layout pixels to the screen's.
     */
    struct FlatPlacement
    {
        float left = 0.0f;
        float top = 0.0f;
        float scale = 1.0f;
    };

    // the most of the screen's width the panel takes, whatever share of its height it is given
    inline constexpr float FLAT_PANEL_MAX_WIDTH_SHARE = 0.95f;

    // the badge's room from the screen's top and right edges, as a share of the screen's height
    inline constexpr float FLAT_BADGE_MARGIN_SHARE = 0.03f;

    FlatPlacement flatPanelPlacement(int screenWidth, int screenHeight, float panelWidth, float panelHeight, float heightShare);
    FlatPlacement flatBadgePlacement(int screenWidth, int screenHeight, float badgeWidth, float scale);
}
