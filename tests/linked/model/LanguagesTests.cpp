#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <string>

#include "model/Languages.h"

using namespace mods_config;

namespace
{
    /**
     * An empty folder of its own for a test, removed as the test ends.
     */
    struct TempFolder
    {
        std::filesystem::path path;

        explicit TempFolder(const std::string& name)
            : path(std::filesystem::temp_directory_path() / name)
        {
            std::filesystem::remove_all(path);
            std::filesystem::create_directories(path);
        }

        ~TempFolder()
        {
            std::error_code error;
            std::filesystem::remove_all(path, error);
        }

        void write(const std::string& file, const std::string& text) const
        {
            std::ofstream(path / file, std::ios::binary) << text;
        }
    };
}

TEST_CASE("Languages: the translation files of the folder, named as they name themselves, and English")
{
    const TempFolder folder("ModsConfigLanguagesTests");
    folder.write("ModsConfigFO4_de.txt", "$language.name\tDeutsch\r\n$footer.save\tSpeichern\r\n");
    folder.write("ModsConfigFO4_FR.txt", "$footer.save\tEnregistrer\r\n");
    folder.write("ModsConfigFO4_.txt", "$language.name\tNone\r\n");
    folder.write("OtherMod_es.txt", "$language.name\tEspanol\r\n");
    folder.write("ModsConfigFO4_it.json", "{}");
    // another mod's file whose name starts with the panel's
    folder.write("ModsConfigFO4_Showcase_en.txt", "$language.name\tShowcase\r\n");

    const auto languages = model::panelLanguages(folder.path, "ModsConfigFO4");

    REQUIRE(languages.size() == 3);
    CHECK(languages[0].code == "de");
    CHECK(languages[0].name == "Deutsch");
    CHECK(languages[1].code == "en");
    CHECK(languages[1].name == "English");
    // a file with no name of its language is named by its code
    CHECK(languages[2].code == "fr");
    CHECK(languages[2].name == "fr");
}

TEST_CASE("Languages: an English file names English as it says")
{
    const TempFolder folder("ModsConfigLanguagesTestsEnglish");
    folder.write("ModsConfigFO4_en.txt", "$language.name\tEnglish (US)\r\n");

    const auto languages = model::panelLanguages(folder.path, "ModsConfigFO4");

    REQUIRE(languages.size() == 1);
    CHECK(languages[0].name == "English (US)");
}

TEST_CASE("Languages: a folder that is not there has English")
{
    const auto languages = model::panelLanguages(std::filesystem::temp_directory_path() / "ModsConfigLanguagesTestsMissing", "ModsConfigFO4");

    REQUIRE(languages.size() == 1);
    CHECK(languages[0].code == "en");
}

TEST_CASE("Languages: the config's language over the game's")
{
    CHECK(model::panelLanguage("", "FR") == "fr");
    CHECK(model::panelLanguage("de", "fr") == "de");
    CHECK(model::panelLanguage("", "") == "en");
}
