#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "TextsChecks.h"

// The panel's English (data/strings/ModsConfigFO4_en.txt) against the keys the code and the menu's own config spec show,
// and the translations the mod ships beside it against the English and the framework's: the framework's checks
// (F4CF::test_texts), with `pluralText`'s keys as plurals.

namespace
{
    /**
     * The name a texts file gives its language, `language.name`, read as the game reads the file.
     */
    std::string languageName(const std::filesystem::path& path)
    {
        std::ostringstream bytes;
        bytes << std::ifstream(path, std::ios::binary).rdbuf();
        common::Strings strings;
        strings.addFile(bytes.str());
        return strings.get("language.name");
    }
}

TEST_CASE("PanelTexts: every key the code shows is in the English file, and every key of it is shown")
{
    auto files = f4cf::test::filesUnder(MODS_CONFIG_SOURCE_DIR, { ".cpp", ".h" });
    for (auto& spec : f4cf::test::filesUnder(MODS_CONFIG_SPECS_DIR, { "spec.json" })) {
        files.push_back(std::move(spec));
    }
    for (const auto& problem : f4cf::test::codeKeyProblems(MODS_CONFIG_STRINGS_EN, files, { .pluralFunctions = { "pluralText" } })) {
        FAIL_CHECK(problem);
    }
}

TEST_CASE("PanelTexts: each translation the mod ships has every key of the English and the framework's, keeping their values and tags")
{
    REQUIRE_FALSE(f4cf::test::translationFiles(MODS_CONFIG_STRINGS_EN).empty());
    for (const auto& problem : f4cf::test::translationProblems(MODS_CONFIG_STRINGS_EN)) {
        FAIL_CHECK(problem);
    }
}

TEST_CASE("PanelTexts: each translation names its language in its own words, as the Language row lists it")
{
    const auto english = languageName(MODS_CONFIG_STRINGS_EN);
    for (const auto& path : f4cf::test::translationFiles(MODS_CONFIG_STRINGS_EN)) {
        INFO(path.filename().string());
        CHECK(languageName(path) != english);
    }
}
