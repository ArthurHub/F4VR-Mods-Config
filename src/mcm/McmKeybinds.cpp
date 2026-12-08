#include "McmKeybinds.h"

#include <algorithm>
#include <array>
#include <format>
#include <fstream>
#include <utility>

#include <nlohmann/json.hpp>

#include "model/Keys.h"

using namespace mods_config;

namespace
{
    using Json = nlohmann::json;

    /**
     * A text in small letters: MCM knows a mod and a hotkey by their names in any letter case.
     */
    std::string toLower(const std::string_view text)
    {
        std::string lower(text);
        std::ranges::transform(lower, lower.begin(), [](const unsigned char letter) {
            return static_cast<char>(std::tolower(letter));
        });
        return lower;
    }

    /**
     * A JSON file, with its comments skipped as MCM's reader skips them. A file that is not there, or is no
     * JSON, is a value with no keys.
     */
    Json readJson(const std::filesystem::path& file)
    {
        std::ifstream stream(file, std::ios::binary);
        auto json = stream ? Json::parse(stream, nullptr, false, true) : Json();
        return json.is_discarded() ? Json() : json;
    }

    /**
     * The text of a key. It is empty when the value has no such key, or the key holds something else than a text.
     */
    std::string getText(const Json& value, const char* key)
    {
        const auto found = value.find(key);
        return found != value.end() && found->is_string() ? found->get<std::string>() : std::string();
    }

    /**
     * The whole number of a key, and 0 when the value has no such key, or the key holds something else than
     * a number that is not less than 0.
     */
    std::uint32_t getCode(const Json& value, const char* key)
    {
        const auto found = value.find(key);
        const auto number = found != value.end() && found->is_number() ? found->get<double>() : 0.0;
        return number > 0.0 && number < 65536.0 ? static_cast<std::uint32_t>(number) : 0;
    }

    /**
     * The entries of the `keybinds` list of a keybind file, and none for a file without one.
     */
    std::vector<Json> getKeybinds(const Json& file)
    {
        const auto keybinds = file.find("keybinds");
        return keybinds != file.end() && keybinds->is_array() ? keybinds->get<std::vector<Json>>() : std::vector<Json>();
    }

    // what a hotkey does, by the `type` of its `action`: MCM has no hotkey that does anything else
    constexpr std::array<std::string_view, 4> ACTION_TYPES{ "CallFunction", "CallGlobalFunction", "RunConsoleCommand", "SendEvent" };
}

namespace mods_config::mcm
{
    /**
     * A key as a text, as MCM's menu shows it: the name of the key, after the keys that are held with it,
     * as `Ctrl-Shift-F5`. `None` for no key.
     */
    std::string keyName(const std::uint32_t keycode, const std::uint32_t modifiers)
    {
        if (keycode == 0) {
            return "None";
        }
        return input::keyComboName({ .modifiers = modifiers, .held = {}, .key = keycode });
    }

    /**
     * Reads the hotkeys of a mod from MCM's folder, which is `Data\MCM` in the game, in place of those it
     * has. With no folder there are none, and neither are there with no `keybinds.json` of the mod, or with
     * one that names another mod: MCM binds no key to a hotkey that file does not have.
     * MCM also has none whose action is of a form that is not in the game, which is not looked up here.
     * A hotkey with two keys in the player's file has the lower one, as in MCM's menu.
     */
    void McmKeybinds::load(const std::filesystem::path& mcmFolder, const std::string_view modName)
    {
        _keys.clear();
        _order.clear();
        _modName.clear();
        _folderName = modName;
        if (mcmFolder.empty()) {
            return;
        }
        const auto mod = toLower(modName);
        const auto modFile = readJson(mcmFolder / "Config" / modName / "keybinds.json");
        if (toLower(getText(modFile, "modName")) != mod) {
            return;
        }
        _modName = getText(modFile, "modName");
        for (const auto& keybind : getKeybinds(modFile)) {
            const auto id = getText(keybind, "id");
            const auto action = keybind.find("action");
            if (!id.empty() && action != keybind.end() && std::ranges::contains(ACTION_TYPES, getText(*action, "type"))) {
                auto lower = toLower(id);
                if (!_keys.contains(lower)) {
                    _order.push_back(lower);
                }
                _keys.insert_or_assign(std::move(lower), Bound{ .key = {}, .name = keyName(0, 0), .id = id, .description = getText(keybind, "desc") });
            }
        }

        const auto playerFile = readJson(mcmFolder / "Settings" / "Keybinds.json");
        if (getCode(playerFile, "version") < 1) {
            return;
        }
        std::map<std::string, model::HotkeyKey, std::less<>> bound;
        for (const auto& keybind : getKeybinds(playerFile)) {
            const auto id = toLower(getText(keybind, "id"));
            const model::HotkeyKey key{ .keyCode = getCode(keybind, "keycode"), .modifiers = getCode(keybind, "modifiers") };
            if (key.keyCode == 0 || toLower(getText(keybind, "modName")) != mod || !_keys.contains(id)) {
                continue;
            }
            if (const auto [place, added] = bound.try_emplace(id, key); !added && key < place->second) {
                place->second = key;
            }
        }
        for (const auto& [id, key] : bound) {
            auto& kept = _keys.at(id);
            kept.key = key;
            kept.name = keyName(key.keyCode, key.modifiers);
        }
    }

    /**
     * The name of the key of a hotkey, `None` for one with no key, and none for a hotkey the mod does not have.
     */
    const std::string* McmKeybinds::find(const std::string_view id) const
    {
        const auto found = _keys.find(toLower(id));
        return found != _keys.end() ? &found->second.name : nullptr;
    }

    /**
     * The id of a hotkey as the mod's keybinds.json has it, which MCM's calls take, by its id in any letter case. None
     * for a hotkey the mod does not have.
     */
    const std::string* McmKeybinds::mcmId(const std::string_view id) const
    {
        const auto found = _keys.find(toLower(id));
        return found != _keys.end() ? &found->second.id : nullptr;
    }

    /**
     * Whether MCM's player file, `Settings\Keybinds.json` in MCM's folder, binds a key to any hotkey, of any mod.
     */
    bool McmKeybinds::playerFileHasKeys(const std::filesystem::path& mcmFolder)
    {
        const auto playerFile = readJson(mcmFolder / "Settings" / "Keybinds.json");
        if (getCode(playerFile, "version") < 1) {
            return false;
        }
        return std::ranges::any_of(getKeybinds(playerFile), [](const Json& keybind) {
            return getCode(keybind, "keycode") != 0;
        });
    }

    /**
     * The ids of the mod's hotkeys, as its keybinds.json has them and in its order.
     */
    std::vector<std::string> McmKeybinds::ids() const
    {
        std::vector<std::string> ids;
        for (const auto& lower : _order) {
            ids.push_back(_keys.at(lower).id);
        }
        return ids;
    }

    /**
     * What the mod's keybinds.json says a hotkey does, its `desc`, by its id in any letter case. Empty for none, and none
     * for a hotkey the mod does not have.
     */
    const std::string* McmKeybinds::description(const std::string_view id) const
    {
        const auto found = _keys.find(toLower(id));
        return found != _keys.end() ? &found->second.description : nullptr;
    }

    /**
     * The key of a hotkey, with a code of 0 for one with no key, and none for a hotkey the mod does not have.
     */
    std::optional<model::HotkeyKey> McmKeybinds::key(const std::string_view id) const
    {
        const auto found = _keys.find(toLower(id));
        return found != _keys.end() ? std::optional(found->second.key) : std::nullopt;
    }
}
