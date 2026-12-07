#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

// The languages the panel's own texts can be shown in, which the menu's own config spec picks from.

namespace mods_config::model
{
    // the name of the panel's translation files in the game, the build's: `ModsConfigFO4VR_<language>.txt` in VR and
    // `ModsConfigFO4_<language>.txt` on flat, written from data/strings/ModsConfigFO4_<language>.txt
    constexpr std::string_view PANEL_TEXTS_NAME = Version::PROJECT;

    // the setting of the menu's own config spec that picks the language, whose options its client gives
    constexpr auto PANEL_LANGUAGE_SETTING_ID = "panelLanguage";

    /**
     * A language the panel has texts in: its code, as its file is named (`de`), and its name in itself (`Deutsch`).
     */
    struct PanelLanguage
    {
        std::string code;
        std::string name;
    };

    std::vector<PanelLanguage> panelLanguages(const std::filesystem::path& folder, std::string_view name = PANEL_TEXTS_NAME);
    std::string panelLanguage(std::string_view chosen, std::string_view gameLanguage);
}
