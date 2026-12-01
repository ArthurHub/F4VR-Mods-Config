#include <catch2/catch_test_macros.hpp>

#include <cmath>

#include "core/common/CommonUtils.h"
#include "menu/FlatPlacement.h"

using namespace mods_config;
using common::fEqual;

TEST_CASE("FlatPlacement: the scale draws VR's panel's height at two thirds of the screen's, times the text size")
{
    CHECK(fEqual(menu::flatPanelScale(1080, 1.0f), 1080.0f * 0.667f / 768.0f));
    CHECK(fEqual(menu::flatPanelScale(2160, 1.5f), 2160.0f * 0.667f / 768.0f * 1.5f));
    CHECK(fEqual(menu::flatPanelScale(0, 1.5f), 1.0f));
}

TEST_CASE("FlatPlacement: the window is its shares of the screen, around its center")
{
    const auto window = menu::flatPanelWindow(1920, 1080, { .width = 0.5f, .height = 0.6f, .centerX = 0.25f, .centerY = 0.5f, .textSize = 1.0f });
    CHECK(fEqual(window.width, 960.0f));
    CHECK(fEqual(window.height, 648.0f));
    CHECK(fEqual(window.left, 480.0f - 480.0f));
    CHECK(fEqual(window.top, 540.0f - 324.0f));
    CHECK(fEqual(window.scale, menu::flatPanelScale(1080, 1.0f)));
}

TEST_CASE("FlatPlacement: the default window is centered, in VR's panel's proportions on 16:9")
{
    const auto window = menu::flatPanelWindow(1920, 1080, {});
    CHECK(fEqual(window.left + window.width * 0.5f, 960.0f));
    CHECK(fEqual(window.top + window.height * 0.5f, 540.0f));
    // VR's panel is 30 by 16 units: within a pixel of its proportions at the default shares
    CHECK(std::abs(window.width / window.scale - 30.0f * 48.0f) < 48.0f);
    CHECK(std::abs(window.height / window.scale - 16.0f * 48.0f) < 1.0f);
}

TEST_CASE("FlatPlacement: the shares of a dragged window give it back, to three places")
{
    const auto shares = menu::flatPanelShares(1920, 1080, 100.0f, 50.0f, 1000.0f, 700.0f);
    CHECK(fEqual(shares.width, 0.521f));
    CHECK(fEqual(shares.height, 0.648f));
    CHECK(fEqual(shares.centerX, 0.313f));
    CHECK(fEqual(shares.centerY, 0.370f));
    const auto window = menu::flatPanelWindow(1920, 1080, shares);
    CHECK(std::abs(window.left - 100.0f) < 2.0f);
    CHECK(std::abs(window.top - 50.0f) < 2.0f);
    CHECK(std::abs(window.width - 1000.0f) < 2.0f);

    const auto none = menu::flatPanelShares(0, 0, 100.0f, 50.0f, 1000.0f, 700.0f);
    CHECK(fEqual(none.width, menu::FlatPanelShares{}.width));
}

TEST_CASE("FlatPlacement: the badge is at the top right, its margin a share of the screen's height")
{
    const auto placement = menu::flatBadgePlacement(1920, 1080, 300.0f, 1.5f);
    CHECK(fEqual(placement.top, 1080.0f * 0.03f));
    CHECK(fEqual(placement.left, 1920.0f - 1080.0f * 0.03f - 450.0f));
    CHECK(fEqual(placement.scale, 1.5f));
}
