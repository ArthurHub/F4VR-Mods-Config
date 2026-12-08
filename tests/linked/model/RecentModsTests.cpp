#include <catch2/catch_test_macros.hpp>

#include <string>
#include <vector>

#include "model/RecentMods.h"

using namespace mods_config;
using model::RecentMod;

TEST_CASE("RecentMods: a mod opened goes first, at its page, in the place of where it was")
{
    std::vector<RecentMod> recent;
    CHECK(model::rememberRecent(recent, { .modName = "FRIK", .pages = {} }));
    CHECK(model::rememberRecent(recent, { .modName = "Flashlight", .pages = { "Beam" } }));
    CHECK(recent == std::vector<RecentMod>{ { "Flashlight", { "Beam" } }, { "FRIK", {} } });

    // the same mod, in any case, at another page moves first and keeps that page
    CHECK(model::rememberRecent(recent, { .modName = "frik", .pages = { "Hands", "Left" } }));
    CHECK(recent == std::vector<RecentMod>{ { "frik", { "Hands", "Left" } }, { "Flashlight", { "Beam" } } });

    // the first mod at the page it is at already changes nothing, so it is not written again
    CHECK_FALSE(model::rememberRecent(recent, { .modName = "frik", .pages = { "Hands", "Left" } }));

    // the first mod at another page changes
    CHECK(model::rememberRecent(recent, { .modName = "frik", .pages = {} }));
    CHECK(recent.front() == RecentMod{ "frik", {} });
}

TEST_CASE("RecentMods: only the newest are kept")
{
    std::vector<RecentMod> recent;
    for (std::size_t mod = 0; mod < model::RECENT_MODS_KEPT + 2; ++mod) {
        model::rememberRecent(recent, { .modName = "Mod " + std::to_string(mod), .pages = {} });
    }
    REQUIRE(recent.size() == model::RECENT_MODS_KEPT);
    CHECK(recent.front().modName == "Mod " + std::to_string(model::RECENT_MODS_KEPT + 1));
    CHECK(recent.back().modName == "Mod 2");
}
