#pragma once

#include <optional>
#include <string>

#include "model/Store.h"

// MCM's keybind calls, which the store of an MCM mod binds its hotkeys with, and the store of a config spec asks what
// holds a key setting's key and takes it from another mod's hotkey with.
namespace mods_config::mcm
{
    /**
     * What MCM has a key bound to, as its own menu asks it before it binds the key: a hotkey of a mod, by its mod, its
     * id and its description, or a control of the game, by its name.
     */
    struct KeyHolder
    {
        bool game = false;
        std::string modName;
        std::string id;
        std::string name;
    };

    // Asks MCM what holds a key, with the Shift, Ctrl and Alt of its modifiers: a game control is found by the key alone,
    // as MCM finds it. None for a free key, and where MCM cannot be asked. The mod's is in McmKeybindCalls.cpp, which asks
    // MCM through its calls in a hidden movie on flat, and the tests' in tests/linked/TestKeybinds.cpp.
    std::optional<KeyHolder> keyHolder(model::HotkeyKey key);

    // The control of the game's gameplay a key is mapped to, by the key alone, read from the game's own control map as
    // MCM names one, so it is found for a key a hotkey has too, which MCM's keyHolder answers with the hotkey. None for a
    // key of no control, and in VR. The mod's is in McmKeybindCalls.cpp, and the tests' in tests/linked/TestKeybinds.cpp.
    std::optional<std::string> gameControlOf(model::HotkeyKey key);

    // MCM's own keybind calls, as its menu makes them, each false where MCM refuses it or cannot be asked: the key taken
    // from whatever holds it, a mod's hotkey left with no key, its key moved, and a key bound to a hotkey with none, which
    // MCM looks up in the mod's keybinds.json. `commitKeybinds` has MCM write its player's file, as its menu does as it
    // closes. The mod's are in McmKeybindCalls.cpp, and the tests' in tests/linked/TestKeybinds.cpp.
    bool clearKeybind(model::HotkeyKey key);
    bool clearKeybind(const std::string& modName, const std::string& id);
    bool remapKeybind(const std::string& modName, const std::string& id, model::HotkeyKey key);
    bool setKeybind(const std::string& modName, const std::string& id, model::HotkeyKey key);
    void commitKeybinds();
}
