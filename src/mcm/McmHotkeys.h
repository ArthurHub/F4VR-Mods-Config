#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "model/ConfigDefinition.h"

namespace mods_config::mcm
{
    // the modName of the MCM Hotkeys entry, which no MCM mod has: MCM's own folders are named as their mods
    inline constexpr std::string_view HOTKEYS_ENTRY_NAME = "ModsConfigFO4_McmHotkeys";

    // the id of the entry's switch that shows only the hotkeys that have a key, which the MCM store keeps for it
    inline constexpr std::string_view HOTKEYS_BOUND_ONLY_ID = "boundOnly";

    std::optional<model::Mod> hotkeysEntry(const std::filesystem::path& mcmFolder, const std::vector<model::Mod>& mods);
    std::string hotkeyBoundId(std::string_view mod, std::string_view id);
    std::optional<std::pair<std::string, std::string>> hotkeyOfBoundId(std::string_view boundId);
}
