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
     * The event of the game's gameplay controls a key is mapped to, as the control map has it for the key's device: a key
     * by its code, a mouse button by its number and the wheel by its notch's id, and a gamepad button by its mask.
     */
    std::optional<std::string> gameControlOf(const model::HotkeyKey key)
    {
#ifdef ENABLE_FALLOUT_VR
        (void)key;
        return std::nullopt;
#else
        constexpr std::uint32_t MOUSE_BUTTONS = 256;
        constexpr std::uint32_t WHEEL_UP = 264;
        constexpr std::uint32_t GAMEPAD_BUTTONS = 266;
        const auto* map = RE::ControlMap::GetSingleton();
        const auto* context = map ? map->controlMaps[std::to_underlying(RE::UserEvents::INPUT_CONTEXT_ID::kMainGameplay)] : nullptr;
        if (!context || key.keyCode == 0) {
            return std::nullopt;
        }
        auto device = RE::INPUT_DEVICE::kKeyboard;
        auto id = static_cast<std::int32_t>(key.keyCode);
        if (key.keyCode >= GAMEPAD_BUTTONS) {
            device = RE::INPUT_DEVICE::kGamepad;
            id = static_cast<std::int32_t>(F4SE::InputMap::GamepadKeycodeToMask(key.keyCode));
        } else if (key.keyCode >= WHEEL_UP) {
            device = RE::INPUT_DEVICE::kMouse;
            id = key.keyCode == WHEEL_UP ? 0x800 : 0x900;
        } else if (key.keyCode >= MOUSE_BUTTONS) {
            device = RE::INPUT_DEVICE::kMouse;
            id = static_cast<std::int32_t>(key.keyCode - MOUSE_BUTTONS);
        }
        for (const auto& mapping : context->deviceMappings[std::to_underlying(device)]) {
            if (mapping.inputKey == id && !mapping.eventID.empty()) {
                return std::string(mapping.eventID.c_str());
            }
        }
        return std::nullopt;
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
