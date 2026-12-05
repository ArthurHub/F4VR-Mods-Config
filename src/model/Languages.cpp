#include "Languages.h"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <system_error>

#include "core/common/Strings.h"

namespace
{
    /**
     * A text lower case, as a language's code is in its file's name and in the config.
     */
    std::string lowerCase(const std::string_view text)
    {
        std::string lower;
        for (const auto c : text) {
            lower += static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
        }
        return lower;
    }

    /**
     * A translation file's name for its language, its `language.name`, or none where it has none or cannot be read.
     */
    std::string nameInFile(const std::filesystem::path& path)
    {
        std::ifstream file(path, std::ios::binary);
        if (!file) {
            return {};
        }
        std::ostringstream bytes;
        bytes << file.rdbuf();
        f4cf::common::Strings strings;
        strings.addFile(bytes.str());
        return strings.has("language.name") ? strings.get("language.name") : std::string();
    }
}

namespace mods_config::model
{
    /**
     * The languages of the panel's translation files in the folder, `<name>_<code>.txt` with a code of letters alone,
     * by their codes in order, each named as its file names itself, or by its code where it does not, and English,
     * which the panel embeds, with or without a file.
     */
    std::vector<PanelLanguage> panelLanguages(const std::filesystem::path& folder, const std::string_view name)
    {
        std::vector<PanelLanguage> languages;
        const auto prefix = lowerCase(name) + "_";
        std::error_code error;
        for (std::filesystem::directory_iterator it(folder, error), end; !error && it != end; it.increment(error)) {
            const auto file = lowerCase(it->path().filename().string());
            if (!it->is_regular_file(error) || !file.starts_with(prefix) || !file.ends_with(".txt") || file.size() == prefix.size() + 4) {
                continue;
            }
            auto code = file.substr(prefix.size(), file.size() - prefix.size() - 4);
            // a language's code is letters alone: another mod's file whose name starts with the panel's, as
            // `ModsConfigFO4_Showcase_en.txt`, is not a language of the panel
            if (!std::ranges::all_of(code, [](const char c) {
                    return c >= 'a' && c <= 'z';
                })) {
                continue;
            }
            auto shown = nameInFile(it->path());
            languages.push_back({ .code = code, .name = shown.empty() ? code : std::move(shown) });
        }
        if (std::ranges::none_of(languages, [](const PanelLanguage& language) {
                return language.code == "en";
            })) {
            languages.push_back({ .code = "en", .name = "English" });
        }
        std::ranges::sort(languages, {}, &PanelLanguage::code);
        return languages;
    }

    /**
     * The language the panel's texts are in, lower case: the one the config picks, or the game's where it picks none,
     * and English where neither is known.
     */
    std::string panelLanguage(const std::string_view chosen, const std::string_view gameLanguage)
    {
        const auto language = lowerCase(chosen.empty() ? gameLanguage : chosen);
        return language.empty() ? "en" : language;
    }
}
