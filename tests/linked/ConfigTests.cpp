#include <catch2/catch_test_macros.hpp>

#include <fstream>
#include <sstream>

#include "Config.h"
#include "core/common/TomlEditor.h"

using namespace mods_config;

namespace
{
    /**
     * The mod's config with its migration callable, as the framework calls it on a file of an older version.
     */
    struct MigratingConfig : Config
    {
        using Config::updateConfigToLatestVersionCustom;
    };

    /**
     * The config the mod ships, as the default config of the latest version the migration writes into.
     */
    common::TomlEditor shippedConfig()
    {
        const std::ifstream file(MODS_CONFIG_SHIPPED_CONFIG);
        std::stringstream text;
        text << file.rdbuf();
        return common::TomlEditor(text.str(), "ModsConfigFO4.toml");
    }
}

TEST_CASE("Config: a VR file of version 1 has the keys of its [ModsConfigFO4VR] moved to [Main]")
{
    const auto old = toml::parse(R"([ModsConfigFO4VR]
kOpenMenuBinding = { hand = "offhand", type = "double", button = "a" }
kBackBinding = { hand = "any", type = "tap", button = "b" }
bHighlightHelp = false

[Debug]
iVersion = 1
)");
    auto latest = shippedConfig();
    REQUIRE(latest.ok());
    MigratingConfig().updateConfigToLatestVersionCustom(1, 2, old, latest);

    const auto& main = latest.table()["Main"];
    CHECK(main["kOpenMenuBinding"]["type"].value<std::string>() == "double");
    CHECK(main["kOpenMenuBinding"]["button"].value<std::string>() == "a");
    CHECK(main["kBackBinding"]["button"].value<std::string>() == "b");
    CHECK(main["bHighlightHelp"].value<bool>() == false);
    // the flat keys keep the shipped defaults, and the old section is not written
    CHECK(main["sOpenMenuKey"].value<std::string>() == "36");
    CHECK(main["sMinimizeMenuKey"].value<std::string>() == "Shift+36");
    CHECK_FALSE(latest.table().contains("ModsConfigFO4VR"));
}

TEST_CASE("Config: a file of version 2 or one with no [ModsConfigFO4VR] is left as the update made it")
{
    const auto shipped = shippedConfig();
    const auto old = toml::parse("[ModsConfigFO4VR]\nbHighlightHelp = false\n");

    auto latest = shippedConfig();
    MigratingConfig().updateConfigToLatestVersionCustom(2, 2, old, latest);
    CHECK(latest.text() == shipped.text());

    MigratingConfig().updateConfigToLatestVersionCustom(1, 2, toml::parse("[Panel]\nfScale = 7.0\n"), latest);
    CHECK(latest.text() == shipped.text());
}
