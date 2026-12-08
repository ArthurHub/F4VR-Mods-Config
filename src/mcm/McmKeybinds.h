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

        // reads the mod it last loaded again, as MCM's player file changed
        void loadAgain(const std::filesystem::path& mcmFolder)
        {
            load(mcmFolder, std::string(_folderName));
        }

        const std::string* find(std::string_view id) const;
        std::optional<model::HotkeyKey> key(std::string_view id) const;
        std::vector<std::string> ids() const;
        const std::string* mcmId(std::string_view id) const;
        const std::string* description(std::string_view id) const;

        // the mod's name as its keybinds.json has it, which MCM's calls take. Empty with no hotkeys
        const std::string& modName() const
        {
            return _modName;
        }

        static bool playerFileHasKeys(const std::filesystem::path& mcmFolder);

        std::size_t size() const
        {
            return _keys.size();
        }

    private:
        // the key of each hotkey the mod has, by its id in small letters, its name, and its id and `desc` as the mod's
        // keybinds.json has them. No key for one with none
        struct Bound
        {
            model::HotkeyKey key;
            std::string name;
            std::string id;
            std::string description;
        };

        std::map<std::string, Bound, std::less<>> _keys;

        // the ids of the hotkeys in small letters, in the order of the mod's keybinds.json
        std::vector<std::string> _order;
        std::string _modName;

        // the name of the mod's folder in MCM's `Config` it was loaded by
        std::string _folderName;
    };
}
