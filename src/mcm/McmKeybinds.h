#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>

#include "model/Store.h"

namespace mods_config::mcm
{
    std::string keyName(std::uint32_t keycode, std::uint32_t modifiers);

    /**
     * The hotkeys of one mod, as MCM's two files have them: the hotkeys the mod has, in
     * `Config\<mod>\keybinds.json`, and the key the player bound each to, in `Settings\Keybinds.json`, which
     * has the keys of every mod and which MCM writes as its menu closes.
     * A hotkey is known by its id, in any letter case, as MCM knows it.
     */
    class McmKeybinds
    {
    public:
        void load(const std::filesystem::path& mcmFolder, std::string_view modName);
        const std::string* find(std::string_view id) const;
        std::optional<model::HotkeyKey> key(std::string_view id) const;

        static bool playerFileHasKeys(const std::filesystem::path& mcmFolder);

        std::size_t size() const
        {
            return _keys.size();
        }

    private:
        // the key of each hotkey the mod has, by its id in small letters, and its name. No key for one with none
        struct Bound
        {
            model::HotkeyKey key;
            std::string name;
        };

        std::map<std::string, Bound, std::less<>> _keys;
    };
}
