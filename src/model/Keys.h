#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "ConfigDefinition.h"

// The keys of the keyboard, the buttons of the mouse and of a gamepad, by F4SE's codes as Fallout 4, F4SE and MCM have
// them: a key's Windows virtual-key code, a mouse button from 256, a gamepad button from 266. Their names as MCM's menu
// prints them, the keys a hotkey and a key binding take, and a key binding's value in the codes it keeps (`KeyCodes`):
// a whole number of one key, or a text of a key with its modifiers, as `Ctrl+Shift+121`.

namespace mods_config::model
{
    // the Shift, Ctrl and Alt held with a key, as MCM's bits of a hotkey's modifiers
    inline constexpr std::uint32_t MODIFIER_SHIFT = 1;
    inline constexpr std::uint32_t MODIFIER_CONTROL = 2;
    inline constexpr std::uint32_t MODIFIER_ALT = 4;

    /**
     * A key binding's key: the Shift (1), Ctrl (2) and Alt (4) held with it, as MCM's bits, the codes held before it, of
     * a gamepad's chord, and the key, each by its F4SE code. A key of 0 is no key.
     */
    struct KeyCombo
    {
        std::uint32_t modifiers = 0;
        std::vector<std::uint32_t> held;
        std::uint32_t key = 0;

        bool operator==(const KeyCombo&) const = default;
    };

    std::string keyName(std::uint32_t virtualKey);
    bool isBindableKey(std::uint32_t virtualKey);
    bool isKeyBindingKey(std::uint32_t virtualKey);
    bool isGamepadButton(std::uint32_t code);
    std::optional<std::uint32_t> virtualKeyOf(KeyCodes codes, int code);
    std::optional<int> keyCodeOf(KeyCodes codes, std::uint32_t virtualKey);
    std::expected<KeyCombo, std::string> keyComboOf(KeyCodes codes, const Value& value);
    Value keyValue(KeyCodes codes, StoredType valueType, const KeyCombo& combo);
    std::string keyComboName(const KeyCombo& combo);
    std::string keysHeldName(std::uint32_t modifiers, std::span<const std::uint32_t> held);
    std::string keyValueName(KeyCodes codes, const Value& value);
    std::string keyProblem(KeyCodes codes, const Value& value);
    std::optional<std::string> canonicalKeyText(std::string_view text);
}
