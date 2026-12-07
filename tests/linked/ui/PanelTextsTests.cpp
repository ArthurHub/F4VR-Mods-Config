#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <map>
#include <ranges>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>

// The keys of the panel's English (data/strings/ModsConfigFO4_en.txt) against the keys the code shows. A key is written
// whole in the code, as a string literal: `common::text("footer.save")`, a table's field, or a `$` token in a made row's
// JSON or in the menu's own config spec. `pluralText("<key>"` uses `<key>.one` and `<key>.other`, and a `<key>.flat` is used where its key is.
// The translations the mod ships, in data/strings, against the English and the framework's.

namespace
{
    std::string readFile(const std::filesystem::path& path)
    {
        std::ostringstream text;
        text << std::ifstream(path, std::ios::binary).rdbuf();
        return text.str();
    }

    /**
     * The texts of a texts file by their keys: each line a `$` token, a tab and the text, without a line's `\r`.
     */
    std::map<std::string, std::string> textsOf(const std::filesystem::path& path)
    {
        std::map<std::string, std::string> texts;
        std::istringstream lines(readFile(path));
        std::string line;
        while (std::getline(lines, line)) {
            if (line.ends_with('\r')) {
                line.pop_back();
            }
            if (const auto tab = line.find('\t'); line.starts_with('$') && tab != std::string::npos) {
                texts.emplace(line.substr(1, tab - 1), line.substr(tab + 1));
            }
        }
        return texts;
    }

    /**
     * The keys of the English file.
     */
    std::set<std::string> englishKeys()
    {
        std::set<std::string> keys;
        for (const auto& key : textsOf(MODS_CONFIG_STRINGS_EN) | std::views::keys) {
            keys.insert(key);
        }
        return keys;
    }

    /**
     * The parts of a text a translation keeps: each value the code puts in, by its place and with its format, `{}` the
     * next value and `{1}` the second, so a translation may write the places to put them in another order; a client
     * state's `{clientState:modVersion}`; and the tags of a text shown as HTML, as `<b>`.
     */
    std::multiset<std::string> keptParts(const std::string& text)
    {
        static const std::regex part(R"re(\{([0-9]*|[A-Za-z]+)(:[^{}]*)?\}|<[^<>]+>)re");
        std::multiset<std::string> parts;
        std::size_t next = 0;
        for (std::sregex_iterator it(text.begin(), text.end(), part), end; it != end; ++it) {
            if (it->str().starts_with('<')) {
                parts.insert(it->str());
                continue;
            }
            std::string place = (*it)[1];
            if (place.empty()) {
                place = std::to_string(next++);
            }
            parts.insert("{" + place + std::string((*it)[2]) + "}");
        }
        return parts;
    }

    /**
     * The first part of a key, before its first dot: the part of the panel it is of.
     */
    std::string areaOf(const std::string& key)
    {
        return key.substr(0, key.find('.'));
    }

    struct CodeKeys
    {
        std::set<std::string> keys;
        std::set<std::string> plurals;
    };

    /**
     * The keys the code under src/ and the menu's own config spec write: the string literals that look like a key of an
     * area the English file has, and the keys of `pluralText`.
     */
    CodeKeys codeKeys(const std::set<std::string>& areas)
    {
        // a key, or a `$` token of one, as a made row of a config spec writes its texts
        static const std::regex literal(R"re("\$?([a-z][A-Za-z0-9]*(\.[A-Za-z][A-Za-z0-9]*)+)")re");
        static const std::regex plural(R"re(pluralText\(\s*"([A-Za-z0-9.]+)")re");
        CodeKeys found;
        std::vector<std::filesystem::path> files;
        for (const auto& entry : std::filesystem::recursive_directory_iterator(MODS_CONFIG_SOURCE_DIR)) {
            if (const auto extension = entry.path().extension(); extension == ".cpp" || extension == ".h") {
                files.push_back(entry.path());
            }
        }
        for (const auto& entry : std::filesystem::recursive_directory_iterator(MODS_CONFIG_SPECS_DIR)) {
            if (entry.path().filename() == "spec.json") {
                files.push_back(entry.path());
            }
        }
        for (const auto& file : files) {
            const auto text = readFile(file);
            for (std::sregex_iterator it(text.begin(), text.end(), plural), end; it != end; ++it) {
                found.plurals.insert((*it)[1]);
            }
            for (std::sregex_iterator it(text.begin(), text.end(), literal), end; it != end; ++it) {
                if (const std::string key = (*it)[1]; areas.contains(areaOf(key)) && !found.plurals.contains(key)) {
                    found.keys.insert(key);
                }
            }
        }
        for (const auto& key : found.plurals) {
            found.keys.erase(key);
        }
        return found;
    }
}

TEST_CASE("PanelTexts: every key the code shows is in the English file")
{
    const auto english = englishKeys();
    std::set<std::string> areas;
    for (const auto& key : english) {
        areas.insert(areaOf(key));
    }
    const auto code = codeKeys(areas);
    REQUIRE_FALSE(code.keys.empty());

    for (const auto& key : code.keys) {
        INFO(key);
        CHECK(english.contains(key));
    }
    for (const auto& key : code.plurals) {
        INFO(key);
        CHECK(english.contains(key + ".one"));
        CHECK(english.contains(key + ".other"));
    }
}

TEST_CASE("PanelTexts: every key of the English file is shown by the code")
{
    const auto english = englishKeys();
    std::set<std::string> areas;
    for (const auto& key : english) {
        areas.insert(areaOf(key));
    }
    const auto code = codeKeys(areas);

    const auto used = [&](const std::string& key) {
        if (code.keys.contains(key)) {
            return true;
        }
        const auto base = key.substr(0, key.rfind('.'));
        if (key.ends_with(".flat")) {
            return code.keys.contains(base) || code.plurals.contains(base.substr(0, base.rfind('.')));
        }
        return (key.ends_with(".one") || key.ends_with(".other")) && code.plurals.contains(base);
    };
    for (const auto& key : english) {
        INFO(key);
        CHECK(used(key));
    }
}

TEST_CASE("PanelTexts: each translation the mod ships has every key of the English and the framework's, keeping their values and tags")
{
    auto english = textsOf(MODS_CONFIG_STRINGS_EN);
    english.merge(textsOf(MODS_CONFIG_FRAMEWORK_STRINGS_EN));
    std::vector<std::filesystem::path> translations;
    for (const auto& entry : std::filesystem::directory_iterator(MODS_CONFIG_STRINGS_DIR)) {
        if (const auto name = entry.path().filename().string(); name.starts_with("ModsConfigFO4_") && name.ends_with(".txt") && name != "ModsConfigFO4_en.txt") {
            translations.push_back(entry.path());
        }
    }
    REQUIRE_FALSE(translations.empty());

    for (const auto& path : translations) {
        INFO(path.filename().string());
        const auto translated = textsOf(path);
        CHECK(translated.at("language.name") != english.at("language.name"));
        for (const auto& [key, text] : english) {
            INFO(key);
            const auto found = translated.find(key);
            if (found == translated.end()) {
                CHECK(translated.contains(key));
                continue;
            }
            CHECK_FALSE(found->second.empty());
            CHECK(keptParts(found->second) == keptParts(text));
        }
        for (const auto& key : translated | std::views::keys) {
            INFO(key);
            CHECK(english.contains(key));
        }
    }
}
