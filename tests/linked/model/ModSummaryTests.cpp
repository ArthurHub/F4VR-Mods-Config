#include <catch2/catch_test_macros.hpp>

#include "model/ModSummary.h"

using namespace mods_config;

TEST_CASE("A count says its thing in the plural but for one")
{
    CHECK(model::countOf(0, "page") == "0 pages");
    CHECK(model::countOf(1, "page") == "1 page");
    CHECK(model::countOf(2, "error") == "2 errors");
}

TEST_CASE("A mod's summary counts its front page with rows, the pages under it, and the settings in sections")
{
    model::Mod mod;
    mod.frontPage.items.push_back(model::Setting{});
    model::Group section;
    section.items.push_back(model::Setting{});
    section.items.push_back(model::Text{});
    mod.frontPage.items.push_back(section);

    model::Page page;
    page.items.push_back(model::Setting{});
    model::Page subPage;
    subPage.items.push_back(model::Setting{});
    page.pages.push_back(subPage);
    mod.pages.push_back(page);

    CHECK(model::summaryOf(mod) == "3 pages, 4 settings");

    mod.frontPage.items.clear();
    CHECK(model::summaryOf(mod) == "2 pages, 2 settings");
}

TEST_CASE("A mod's summary has its hotkeys and its files only where it has any")
{
    model::Mod mod;
    CHECK(model::summaryOf(mod) == "0 pages, 0 settings");

    mod.frontPage.items.push_back(model::Hotkey{ .id = "toggle", .text = "Toggle" });
    mod.files["main"] = model::File{};
    CHECK(model::summaryOf(mod) == "1 page, 0 settings, 1 hotkey, 1 file");
}
