#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "ConfigDefinition.h"
#include "core/input/KeyCombo.h"

// The keys of the keyboard, the buttons of the mouse and of a gamepad, by F4SE's codes as Fallout 4, F4SE and MCM have
// them: a key's Windows virtual-key code, a mouse button from 256, a gamepad button from 266. The keys a hotkey and a key
// binding take, and a key binding's value in the codes it keeps (`KeyCodes`): a whole number of one key, or a text of a
// key with its modifiers, as `Ctrl+Shift+121`. The text, the combo and the keys' names are the framework's
// `input::KeyCombo`; this adds the scan codes, the keys taken and the menu's word for no key.

namespace mods_config::model
{
    /**
     * A key binding's key: the framework's, its modifiers as MCM's bits, the codes held before it and the key, each by
     * its F4SE code. A key of 0 is no key.
     */
    using KeyCombo = f4cf::input::KeyCombo;

    bool isBindableKey(std::uint32_t virtualKey);
    bool isKeyBindingKey(std::uint32_t virtualKey);
    bool isGamepadButton(std::uint32_t code);
    std::optional<std::uint32_t> virtualKeyOf(KeyCodes codes, int code);
    std::optional<int> keyCodeOf(KeyCodes codes, std::uint32_t virtualKey);
    std::expected<KeyCombo, std::string> keyComboOf(KeyCodes codes, const Value& value);
    Value keyValue(KeyCodes codes, StoredType valueType, const KeyCombo& combo);
    std::string keyComboName(const KeyCombo& combo);
    std::string keyValueName(KeyCodes codes, const Value& value);
    std::string keyProblem(KeyCodes codes, const Value& value);
    std::optional<std::string> canonicalKeyText(std::string_view text);
}
