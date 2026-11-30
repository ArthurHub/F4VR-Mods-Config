#include <catch2/catch_test_macros.hpp>

#include "core/common/CommonUtils.h"
#include "menu/FlatPlacement.h"

using namespace mods_config;
using common::fEqual;

namespace
{
    // VR's panel, 30 by 16 units at 48 pixels a unit
    constexpr float PANEL_WIDTH = 1440.0f;
    constexpr float PANEL_HEIGHT = 768.0f;
}

TEST_CASE("FlatPlacement: the panel takes its share of the screen's height, centered")
{
    const auto placement = menu::flatPanelPlacement(2560, 1440, PANEL_WIDTH, PANEL_HEIGHT, 0.5f);
    CHECK(fEqual(placement.scale, 720.0f / 768.0f));
    CHECK(fEqual(placement.top, (1440.0f - 720.0f) * 0.5f));
    CHECK(fEqual(placement.left, (2560.0f - PANEL_WIDTH * placement.scale) * 0.5f));
}

TEST_CASE("FlatPlacement: a panel the share would make wider than the screen takes 95% of its width")
{
    // 4:3 at a share of 0.9: 1440 x 1.0125 is wider than 0.95 of 1024
    const auto placement = menu::flatPanelPlacement(1024, 864, PANEL_WIDTH, PANEL_HEIGHT, 0.9f);
    CHECK(fEqual(placement.scale, 1024.0f * 0.95f / PANEL_WIDTH));
    CHECK(fEqual(placement.left, 1024.0f * 0.025f));
}

TEST_CASE("FlatPlacement: a screen of no size draws the panel 1:1 at the corner")
{
    const auto placement = menu::flatPanelPlacement(0, 0, PANEL_WIDTH, PANEL_HEIGHT, 0.667f);
    CHECK(fEqual(placement.scale, 1.0f));
    CHECK(fEqual(placement.left, 0.0f));
    CHECK(fEqual(placement.top, 0.0f));
}

TEST_CASE("FlatPlacement: the badge is at the top right, its margin a share of the screen's height")
{
    const auto placement = menu::flatBadgePlacement(1920, 1080, 300.0f, 1.5f);
    CHECK(fEqual(placement.top, 1080.0f * 0.03f));
    CHECK(fEqual(placement.left, 1920.0f - 1080.0f * 0.03f - 450.0f));
    CHECK(fEqual(placement.scale, 1.5f));
}
