#include "McmKeybindCalls.h"

#ifndef ENABLE_FALLOUT_VR
#include "McmHost.h"
#endif

namespace
{
#ifndef ENABLE_FALLOUT_VR
    using GFxValue = RE::Scaleform::GFx::Value;

    /**
     * A key as MCM's calls take it: its code and its modifiers, as whole numbers, which MCM checks the type of.
     */
    std::array<GFxValue, 2> keyArgs(const mods_config::model::HotkeyKey key)
    {
        return { GFxValue(static_cast<std::int32_t>(key.keyCode)), GFxValue(static_cast<std::int32_t>(key.modifiers)) };
    }

    /**
     * A hotkey and a key as MCM's calls take them: the mod's name, the hotkey's id, the key's code and its modifiers.
     */
    std::array<GFxValue, 4> hotkeyArgs(const std::string& modName, const std::string& id, const mods_config::model::HotkeyKey key)
    {
        return { GFxValue(modName.c_str()), GFxValue(id.c_str()), GFxValue(static_cast<std::int32_t>(key.keyCode)), GFxValue(static_cast<std::int32_t>(key.modifiers)) };
    }
#endif
}

// MCM's keybind calls, through its calls in the hidden movie on flat. In VR no key is picked, so none is called.
namespace mods_config::mcm
{
    /**
     * Asks MCM what holds a key.
     */
    std::optional<KeyHolder> keyHolder(const model::HotkeyKey key)
    {
#ifdef ENABLE_FALLOUT_VR
        (void)key;
        return std::nullopt;
#else
        return McmHost::get().getKeybind(key);
#endif
    }

    /**
     * Takes a key from whatever holds it in MCM, by the key: false for a key nothing held.
     */
    bool clearKeybind(const model::HotkeyKey key)
    {
#ifdef ENABLE_FALLOUT_VR
        (void)key;
        return false;
#else
        const auto args = keyArgs(key);
        return McmHost::get().call("ClearKeybind", args.data(), static_cast<std::uint32_t>(args.size()));
#endif
    }

    /**
     * Leaves a mod's hotkey with no key, by its mod and id: false for one that had none.
     */
    bool clearKeybind(const std::string& modName, const std::string& id)
    {
#ifdef ENABLE_FALLOUT_VR
        (void)modName;
        (void)id;
        return false;
#else
        const std::array args{ RE::Scaleform::GFx::Value(modName.c_str()), RE::Scaleform::GFx::Value(id.c_str()) };
        return McmHost::get().call("ClearKeybind", args.data(), static_cast<std::uint32_t>(args.size()));
#endif
    }

    /**
     * Moves a mod's hotkey to another key: false for one with no key, or already on it.
     */
    bool remapKeybind(const std::string& modName, const std::string& id, const model::HotkeyKey key)
    {
#ifdef ENABLE_FALLOUT_VR
        (void)modName;
        (void)id;
        (void)key;
        return false;
#else
        const auto args = hotkeyArgs(modName, id, key);
        return McmHost::get().call("RemapKeybind", args.data(), static_cast<std::uint32_t>(args.size()));
#endif
    }

    /**
     * Binds a key to a mod's hotkey, which MCM looks up in the mod's keybinds.json: false for one MCM does not find.
     */
    bool setKeybind(const std::string& modName, const std::string& id, const model::HotkeyKey key)
    {
#ifdef ENABLE_FALLOUT_VR
        (void)modName;
        (void)id;
        (void)key;
        return false;
#else
        const auto args = hotkeyArgs(modName, id, key);
        return McmHost::get().call("SetKeybind", args.data(), static_cast<std::uint32_t>(args.size()));
#endif
    }

    /**
     * Has MCM write its player's file of keybinds, as its menu does as it closes: OnMCMClose, which writes the file at
     * once where a key changed.
     */
    void commitKeybinds()
    {
#ifndef ENABLE_FALLOUT_VR
        McmHost::get().call("OnMCMClose", nullptr, 0);
#endif
    }
}
