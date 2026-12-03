#include "TestKeybinds.h"

#include <format>

namespace
{
    /**
     * MCM's keybinds, of all the tests.
     */
    struct Keybinds
    {
        std::map<mods_config::model::HotkeyKey, mods_config::mcm::KeyHolder> held;
        std::map<std::uint32_t, std::string> gameControls;
        std::set<std::string> noKey;
        std::set<std::string> refused;
        std::vector<std::string> calls;
        std::function<void()> onCommit;
    };

    Keybinds& keybinds()
    {
        static Keybinds instance;
        return instance;
    }
}

namespace test_keybinds
{
    TestKeybinds::TestKeybinds()
        : held(keybinds().held),
          gameControls(keybinds().gameControls),
          noKey(keybinds().noKey),
          refused(keybinds().refused),
          calls(keybinds().calls),
          onCommit(keybinds().onCommit)
    {
        keybinds() = {};
    }
}

// the tests' own, which are linked in place of the mod's
namespace mods_config::mcm
{
    /**
     * What the test has a key held by, in place of asking MCM.
     */
    std::optional<KeyHolder> keyHolder(const model::HotkeyKey key)
    {
        const auto found = keybinds().held.find(key);
        return found != keybinds().held.end() ? std::optional(found->second) : std::nullopt;
    }

    /**
     * What the test has a key mapped to in the game's gameplay controls, by the key alone.
     */
    std::optional<std::string> gameControlOf(const model::HotkeyKey key)
    {
        const auto found = keybinds().gameControls.find(key.keyCode);
        return found != keybinds().gameControls.end() ? std::optional(found->second) : std::nullopt;
    }

    /**
     * Records the call, and gives what MCM would: true for a key the test has held.
     */
    bool clearKeybind(const model::HotkeyKey key)
    {
        keybinds().calls.push_back(std::format("ClearKeybind({}, {})", key.keyCode, key.modifiers));
        return keybinds().held.contains(key);
    }

    bool clearKeybind(const std::string& modName, const std::string& id)
    {
        keybinds().calls.push_back(std::format("ClearKeybind({}, {})", modName, id));
        return !keybinds().noKey.contains(id);
    }

    /**
     * Records the call, and gives what MCM would: false for a hotkey with no key, or one it refuses.
     */
    bool remapKeybind(const std::string& modName, const std::string& id, const model::HotkeyKey key)
    {
        keybinds().calls.push_back(std::format("RemapKeybind({}, {}, {}, {})", modName, id, key.keyCode, key.modifiers));
        return !keybinds().noKey.contains(id) && !keybinds().refused.contains(id);
    }

    bool setKeybind(const std::string& modName, const std::string& id, const model::HotkeyKey key)
    {
        keybinds().calls.push_back(std::format("SetKeybind({}, {}, {}, {})", modName, id, key.keyCode, key.modifiers));
        return !keybinds().refused.contains(id);
    }

    void commitKeybinds()
    {
        keybinds().calls.emplace_back("OnMCMClose");
        if (keybinds().onCommit) {
            keybinds().onCommit();
        }
    }
}
