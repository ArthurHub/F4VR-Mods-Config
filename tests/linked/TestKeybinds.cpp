#include "TestKeybinds.h"

namespace
{
    /**
     * The keys MCM holds, of all the tests.
     */
    std::map<mods_config::model::HotkeyKey, mods_config::mcm::KeyHolder>& heldKeys()
    {
        static std::map<mods_config::model::HotkeyKey, mods_config::mcm::KeyHolder> held;
        return held;
    }
}

namespace test_keybinds
{
    TestKeybinds::TestKeybinds()
        : held(heldKeys())
    {
        held.clear();
    }
}

namespace mods_config::mcm
{
    /**
     * What the test has a key held by, in place of asking MCM: the tests' own, which is linked in place of the mod's.
     */
    std::optional<KeyHolder> keyHolder(const model::HotkeyKey key)
    {
        const auto found = heldKeys().find(key);
        return found != heldKeys().end() ? std::optional(found->second) : std::nullopt;
    }
}
