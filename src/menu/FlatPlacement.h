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

    /**
     * The panel's window as the flat config keeps it, each a share of the screen: its width and height, and its
     * center from the screen's left and top edges. And its text size, 1 for the size VR's panel lays out at.
     */
    struct FlatPanelShares
    {
        float width = 0.70f;
        float height = 0.667f;
        float centerX = 0.5f;
        float centerY = 0.5f;
        float textSize = 1.0f;
    };

    /**
     * The panel's window on the flat screen, in its pixels, and the scale its layout is drawn at.
     */
    struct FlatPanelWindow
    {
        float left = 0.0f;
        float top = 0.0f;
        float width = 0.0f;
        float height = 0.0f;
        float scale = 1.0f;
    };

    // The text size 1 is the panel's text at VR's panel's height, 16 units of 48 pixels, drawn at this share of the
    // screen's height: the share the panel took as it kept VR's proportions.
    inline constexpr float FLAT_TEXT_REFERENCE_HEIGHT = 16.0f * 48.0f;
    inline constexpr float FLAT_TEXT_REFERENCE_SHARE = 0.667f;

    // the least window's layout, as VR's least panel, 16 by 10 units of 48 pixels: room for the tree of the mods beside a
    // page, and for the title bar and the footer
    inline constexpr float FLAT_PANEL_MIN_WIDTH = 16.0f * 48.0f;
    inline constexpr float FLAT_PANEL_MIN_HEIGHT = 10.0f * 48.0f;

    // the badge's room from the screen's top and right edges, as a share of the screen's height
    inline constexpr float FLAT_BADGE_MARGIN_SHARE = 0.03f;

    float flatPanelScale(int screenHeight, float textSize);
    FlatPanelWindow flatPanelWindow(int screenWidth, int screenHeight, const FlatPanelShares& shares);
    FlatPanelShares flatPanelShares(int screenWidth, int screenHeight, float left, float top, float width, float height);
    FlatPlacement flatBadgePlacement(int screenWidth, int screenHeight, float badgeWidth, float scale);
}
