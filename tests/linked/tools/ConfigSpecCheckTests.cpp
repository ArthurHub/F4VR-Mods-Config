#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <string>
#include <vector>

#include "../../tools/config-spec-check/ConfigSpecCheck.h"
#include "TestFiles.h"

using mods_config::spec_check::checkConfigSpec;
using mods_config::spec_check::Request;

namespace
{
    // a config spec of one file in My Games: a slider, a switcher, and a choice of the files of a folder of Data
    constexpr auto SPEC = R"({
        "minSchemaVersion": 1,
        "modName": "CheckedMod",
        "displayName": "Checked Mod",
        "files": { "config": { "format": "toml", "root": "myGames", "path": "Mods_Config/CheckedMod/CheckedMod.toml" } },
        "defaultFile": "config",
        "pages": [ { "pageDisplayName": "Main", "content": [
            { "type": "slider", "valueType": "float", "text": "Speed", "default": 1.5, "valueOptions": { "min": 0, "max": 10 },
              "storage": { "path": ["Main", "fSpeed"] } },
            { "type": "switcher", "valueType": "bool", "text": "On", "default": true, "storage": { "path": ["Main", "bOn"] } },
            { "type": "dropdown", "valueType": "string", "text": "Icon", "default": "data\\Textures\\CheckedMod\\a.dds",
              "valueOptions": { "listFromFolder": { "path": "Textures/CheckedMod", "mask": "*.dds" } },
              "storage": { "path": ["Main", "sIcon"] } }
        ] } ]
    })";

    // the shipped TOML with every default
    constexpr auto DEFAULTS = R"([Main]
fSpeed = 1.5
bOn = true
sIcon = 'data\Textures\CheckedMod\a.dds'
)";

    /**
     * A mod's tree as its repository has it: its config spec, its shipped TOML, and its Data tree with the file a
     * choice lists.
     */
    struct CheckedMod
    {
        test_files::TempFolder folder;

        explicit CheckedMod(const std::string& toml)
        {
            folder.write("data/mod/ModsConfigFO4/Config/CheckedMod/spec.json", SPEC);
            folder.write("data/mod/Textures/CheckedMod/a.dds", "");
            folder.write("data/config/CheckedMod.toml", toml);
        }

        Request request() const
        {
            return { .specFolder = folder.path / "data/mod/ModsConfigFO4/Config/CheckedMod",
                .files = { { "config", folder.path / "data/config/CheckedMod.toml" } },
                .dataFolder = folder.path / "data/mod" };
        }
    };

    /**
     * The defaults with one line replaced, or left out with an empty replacement.
     */
    std::string defaultsWith(const std::string_view line, const std::string_view replacement)
    {
        std::string text = DEFAULTS;
        const auto at = text.find(line);
        REQUIRE(at != std::string::npos);
        text.replace(at, line.size() + 1, replacement.empty() ? std::string() : std::string(replacement) + "\n");
        return text;
    }

    bool anyContains(const std::vector<std::string>& findings, const std::string_view part)
    {
        return std::ranges::any_of(findings, [part](const std::string& finding) {
            return finding.find(part) != std::string::npos;
        });
    }
}

TEST_CASE("ConfigSpecCheck: a config spec whose files hold every default has nothing to say")
{
    const CheckedMod mod(DEFAULTS);
    const auto findings = checkConfigSpec(mod.request());
    INFO((findings.empty() ? std::string() : findings.front()));
    CHECK(findings.empty());
}

TEST_CASE("ConfigSpecCheck: a value that is not its setting's default is said, with both")
{
    const CheckedMod mod(defaultsWith("fSpeed = 1.5", "fSpeed = 2.5"));
    const auto findings = checkConfigSpec(mod.request());
    REQUIRE(findings.size() == 1);
    CHECK(anyContains(findings, "'fSpeed"));
    CHECK(anyContains(findings, "the default 1.5"));
    CHECK(anyContains(findings, "has 2.5"));
}

TEST_CASE("ConfigSpecCheck: a value outside its setting's limits is not valid")
{
    const CheckedMod mod(defaultsWith("fSpeed = 1.5", "fSpeed = 50.0"));
    const auto findings = checkConfigSpec(mod.request());
    REQUIRE(findings.size() == 1);
    CHECK(anyContains(findings, "is not valid"));
}

TEST_CASE("ConfigSpecCheck: a key the file does not have is the menu's warning")
{
    const CheckedMod mod(defaultsWith("bOn = true", ""));
    const auto findings = checkConfigSpec(mod.request());
    REQUIRE(findings.size() == 1);
    CHECK(anyContains(findings, "warning: On"));
    CHECK(anyContains(findings, "Main.bOn"));
}

TEST_CASE("ConfigSpecCheck: a choice of files reads them from the mod's Data tree, which has none without it")
{
    const CheckedMod mod(DEFAULTS);
    auto request = mod.request();
    CHECK(checkConfigSpec(request).empty());

    request.dataFolder.clear();
    CHECK(anyContains(checkConfigSpec(request), "Textures"));
}

TEST_CASE("ConfigSpecCheck: a file given by a name the config spec has no file of is an error")
{
    const CheckedMod mod(DEFAULTS);
    auto request = mod.request();
    request.files.emplace("settings", request.files.at("config"));
    CHECK(anyContains(checkConfigSpec(request), "no file 'settings'"));
}

TEST_CASE("ConfigSpecCheck: told the game, it reads the config spec as that game does, and with none as VR")
{
    // one config spec for both games, whose key differs by game, and whose shipped file is flat's
    const test_files::TempFolder folder;
    folder.write("spec/spec.json", R"({
        "minSchemaVersion": 1, "modName": "BothGames", "applies": "save",
        "files": { "config": { "format": "toml", "root": "myGames", "path": "Mods_Config/BothGames/BothGames.toml" } },
        "defaultFile": "config",
        "content": [
            { "type": "switcher", "valueType": "bool", "text": "On", "default": true, "storage": { "path": ["Main", { "vr": "bVR", "flat": "bFlat" }] } },
            { "type": "switcher", "valueType": "bool", "text": "VR only", "default": true, "storage": { "path": ["Main", "bVROnly"] },
              "visibleWhen": { "game": "vr" } }
        ]
    })");
    folder.write("BothGames.toml", "[Main]\nbFlat = true\nbVROnly = true\n");
    Request request{ .specFolder = folder.path / "spec", .files = { { "config", folder.path / "BothGames.toml" } }, .dataFolder = {} };

    request.isVR = false;
    const auto flat = checkConfigSpec(request);
    INFO((flat.empty() ? std::string() : flat.front()));
    CHECK(flat.empty());

    request.isVR.reset();
    CHECK(anyContains(checkConfigSpec(request), "Main.bVR"));
}

TEST_CASE("ConfigSpecCheck: a folder with no spec.json is an error")
{
    const test_files::TempFolder empty;
    const auto findings = checkConfigSpec({ .specFolder = empty.path });
    REQUIRE(findings.size() == 1);
    CHECK(anyContains(findings, "spec.json"));
}
