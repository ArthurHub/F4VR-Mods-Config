#pragma once

#include <filesystem>
#include <optional>
#include <string_view>
#include <vector>

#include "model/ConfigDefinition.h"

namespace mods_config::mcm
{
    // the modName of the MCM Hotkeys entry, which no MCM mod has: MCM's own folders are named as their mods
    inline constexpr std::string_view HOTKEYS_ENTRY_NAME = "ModsConfigFO4_McmHotkeys";

    std::optional<model::Mod> hotkeysEntry(const std::filesystem::path& mcmFolder, const std::vector<model::Mod>& mods);
}
