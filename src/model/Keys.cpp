#include "Keys.h"

#include <algorithm>
#include <array>
#include <climits>
#include <format>
#include <ranges>
#include <string_view>
#include <utility>

namespace
{
    using ScanCode = std::pair<std::uint32_t, int>;

    // the DirectInput scan code of each key a key takes that has one, by its virtual-key code. The keys of the extended
    // set (the arrows, the six above them, the right Ctrl and Alt, the number pad's Enter and /) have theirs from 0x80
    constexpr std::array SCAN_CODES{
        ScanCode{ 0x08, 0x0E }, // Backspace
        ScanCode{ 0x09, 0x0F }, // Tab
        ScanCode{ 0x0D, 0x1C }, // Enter
        ScanCode{ 0x13, 0xC5 }, // Pause
        ScanCode{ 0x14, 0x3A }, // Caps Lock
        ScanCode{ 0x20, 0x39 }, // Space
        ScanCode{ 0x21, 0xC9 }, // Page Up
        ScanCode{ 0x22, 0xD1 }, // Page Down
        ScanCode{ 0x23, 0xCF }, // End
        ScanCode{ 0x24, 0xC7 }, // Home
        ScanCode{ 0x25, 0xCB }, // Left
        ScanCode{ 0x26, 0xC8 }, // Up
        ScanCode{ 0x27, 0xCD }, // Right
        ScanCode{ 0x28, 0xD0 }, // Down
        ScanCode{ 0x2D, 0xD2 }, // Insert
        ScanCode{ 0x2E, 0xD3 }, // Delete
        ScanCode{ 0x30, 0x0B }, // 0
        ScanCode{ 0x31, 0x02 }, // 1
        ScanCode{ 0x32, 0x03 },
        ScanCode{ 0x33, 0x04 },
        ScanCode{ 0x34, 0x05 },
        ScanCode{ 0x35, 0x06 },
        ScanCode{ 0x36, 0x07 },
        ScanCode{ 0x37, 0x08 },
        ScanCode{ 0x38, 0x09 },
        ScanCode{ 0x39, 0x0A }, // 9
        ScanCode{ 0x41, 0x1E }, // A
        ScanCode{ 0x42, 0x30 }, // B
        ScanCode{ 0x43, 0x2E }, // C
        ScanCode{ 0x44, 0x20 }, // D
        ScanCode{ 0x45, 0x12 }, // E
        ScanCode{ 0x46, 0x21 }, // F
        ScanCode{ 0x47, 0x22 }, // G
        ScanCode{ 0x48, 0x23 }, // H
        ScanCode{ 0x49, 0x17 }, // I
        ScanCode{ 0x4A, 0x24 }, // J
        ScanCode{ 0x4B, 0x25 }, // K
        ScanCode{ 0x4C, 0x26 }, // L
        ScanCode{ 0x4D, 0x32 }, // M
        ScanCode{ 0x4E, 0x31 }, // N
        ScanCode{ 0x4F, 0x18 }, // O
        ScanCode{ 0x50, 0x19 }, // P
        ScanCode{ 0x51, 0x10 }, // Q
        ScanCode{ 0x52, 0x13 }, // R
        ScanCode{ 0x53, 0x1F }, // S
        ScanCode{ 0x54, 0x14 }, // T
        ScanCode{ 0x55, 0x16 }, // U
        ScanCode{ 0x56, 0x2F }, // V
        ScanCode{ 0x57, 0x11 }, // W
        ScanCode{ 0x58, 0x2D }, // X
        ScanCode{ 0x59, 0x15 }, // Y
        ScanCode{ 0x5A, 0x2C }, // Z
        ScanCode{ 0x60, 0x52 }, // NumPad0
        ScanCode{ 0x61, 0x4F }, // NumPad1
        ScanCode{ 0x62, 0x50 },
        ScanCode{ 0x63, 0x51 },
        ScanCode{ 0x64, 0x4B },
        ScanCode{ 0x65, 0x4C },
        ScanCode{ 0x66, 0x4D },
        ScanCode{ 0x67, 0x47 },
        ScanCode{ 0x68, 0x48 },
        ScanCode{ 0x69, 0x49 }, // NumPad9
        ScanCode{ 0x6A, 0x37 }, // NumPad*
        ScanCode{ 0x6B, 0x4E }, // NumPad+
        ScanCode{ 0x6D, 0x4A }, // NumPad-
        ScanCode{ 0x6E, 0x53 }, // NumPad.
        ScanCode{ 0x6F, 0xB5 }, // NumPad/
        ScanCode{ 0x70, 0x3B }, // F1
        ScanCode{ 0x71, 0x3C },
        ScanCode{ 0x72, 0x3D },
        ScanCode{ 0x73, 0x3E },
        ScanCode{ 0x74, 0x3F },
        ScanCode{ 0x75, 0x40 },
        ScanCode{ 0x76, 0x41 },
        ScanCode{ 0x77, 0x42 },
        ScanCode{ 0x78, 0x43 },
        ScanCode{ 0x79, 0x44 }, // F10
        ScanCode{ 0x7A, 0x57 }, // F11
        ScanCode{ 0x7B, 0x58 }, // F12
        ScanCode{ 0x90, 0x45 }, // Num Lock
        ScanCode{ 0x91, 0x46 }, // Scroll Lock
        ScanCode{ 0xBA, 0x27 }, // ;
        ScanCode{ 0xBB, 0x0D }, // =
        ScanCode{ 0xBC, 0x33 }, // ,
        ScanCode{ 0xBD, 0x0C }, // -
        ScanCode{ 0xBE, 0x34 }, // .
        ScanCode{ 0xBF, 0x35 }, // /
        ScanCode{ 0xC0, 0x29 }, // `
        ScanCode{ 0xDB, 0x1A }, // [
        ScanCode{ 0xDC, 0x2B }, // backslash
        ScanCode{ 0xDD, 0x1B }, // ]
        ScanCode{ 0xDE, 0x28 }, // '
    };

    // the codes of the keys a hotkey takes beside the keyboard's: mouse buttons 3 to 8, as MCM's menu takes them, and a
    // gamepad's 16 buttons, which MCM runs a hotkey on. MCM runs none on the left and right buttons, and the wheel scrolls
    // the panel
    constexpr std::uint32_t LEFT_MOUSE_BUTTON = 256;
    constexpr std::uint32_t RIGHT_MOUSE_BUTTON = 257;
    constexpr std::uint32_t FIRST_MOUSE_BUTTON = 258;
    constexpr std::uint32_t LAST_MOUSE_BUTTON = 263;
    constexpr std::uint32_t FIRST_GAMEPAD_BUTTON = 266;
    constexpr std::uint32_t LAST_GAMEPAD_BUTTON = 281;
    constexpr std::uint32_t KEYBOARD_KEYS = 256;

    // Esc, which is Back and cancels the wait for a key
    constexpr std::uint32_t ESCAPE = 0x1B;

    /**
     * Whether a key is Shift, Ctrl or Alt, of either side, which are held with a hotkey's key and are none alone.
     */
    bool isModifier(const std::uint32_t keyCode)
    {
        return (keyCode >= 0x10 && keyCode <= 0x12) || (keyCode >= 0xA0 && keyCode <= 0xA5);
    }

    /**
     * The F4SE code of a code a key binding's text has, in the codes it keeps: as `virtualKeyOf`, and none for a code too
     * large to be one.
     */
    std::optional<std::uint32_t> virtualKeyOfText(const mods_config::model::KeyCodes codes, const std::uint32_t code)
    {
        return code <= static_cast<std::uint32_t>(INT_MAX) ? mods_config::model::virtualKeyOf(codes, static_cast<int>(code)) : std::nullopt;
    }
}

namespace mods_config::model
{
    /**
     * Whether a hotkey takes a key, by its F4SE code, as MCM runs hotkeys: a key of the keyboard but Esc and a modifier,
     * mouse button 3 to 8, or a gamepad's button.
     */
    bool isBindableKey(const std::uint32_t virtualKey)
    {
        if (virtualKey < KEYBOARD_KEYS) {
            return virtualKey != 0 && virtualKey != ESCAPE && !isModifier(virtualKey);
        }
        return (virtualKey >= FIRST_MOUSE_BUTTON && virtualKey <= LAST_MOUSE_BUTTON) || (virtualKey >= FIRST_GAMEPAD_BUTTON && virtualKey <= LAST_GAMEPAD_BUTTON);
    }

    /**
     * Whether a key binding takes a key, by its F4SE code: what a hotkey takes, and the left and right mouse buttons, as
     * the mod reads its own input.
     */
    bool isKeyBindingKey(const std::uint32_t virtualKey)
    {
        return isBindableKey(virtualKey) || virtualKey == LEFT_MOUSE_BUTTON || virtualKey == RIGHT_MOUSE_BUTTON;
    }

    /**
     * The F4SE code of a key binding's code, in the codes it keeps. None for 0, which is no key, and for a code of no key
     * it takes. A mouse button is the same code in both kinds.
     */
    std::optional<std::uint32_t> virtualKeyOf(const KeyCodes codes, const int code)
    {
        if (code <= 0) {
            return std::nullopt;
        }
        auto virtualKey = static_cast<std::uint32_t>(code);
        if (codes == KeyCodes::ScanCode && virtualKey < KEYBOARD_KEYS) {
            const auto found = std::ranges::find(SCAN_CODES, code, &ScanCode::second);
            if (found == SCAN_CODES.end()) {
                return std::nullopt;
            }
            virtualKey = found->first;
        }
        return isKeyBindingKey(virtualKey) ? std::optional(virtualKey) : std::nullopt;
    }

    /**
     * A key's code in the kind a key binding keeps, by its F4SE code. None for a key it does not take, and in scan codes
     * for a key with no scan code.
     */
    std::optional<int> keyCodeOf(const KeyCodes codes, const std::uint32_t virtualKey)
    {
        if (!isKeyBindingKey(virtualKey)) {
            return std::nullopt;
        }
        if (codes == KeyCodes::VirtualKey || virtualKey >= KEYBOARD_KEYS) {
            return static_cast<int>(virtualKey);
        }
        const auto found = std::ranges::find(SCAN_CODES, virtualKey, &ScanCode::first);
        return found != SCAN_CODES.end() ? std::optional(found->second) : std::nullopt;
    }

    /**
     * A key binding's value as its key: a whole number is a key alone, and a text its modifiers, the codes held and the
     * key, as `Ctrl+Shift+121`, each code in the kind it keeps. 0 and an empty text are no key. Else why it is no key
     * binding, as the end of a sentence of the value.
     */
    std::expected<KeyCombo, std::string> keyComboOf(const KeyCodes codes, const Value& value)
    {
        const auto untaken = [codes](const std::uint32_t code) {
            return std::unexpected(codes == KeyCodes::ScanCode ? std::format("has {}, which is the scan code of no key it takes", code)
                                                               : std::format("has {}, which is the code of no key it takes", code));
        };
        if (const auto* code = std::get_if<int>(&value)) {
            if (*code == 0) {
                return KeyCombo{};
            }
            const auto key = virtualKeyOf(codes, *code);
            if (!key) {
                return std::unexpected(codes == KeyCodes::ScanCode ? "is not the scan code of a key it takes" : "is not the code of a key it takes");
            }
            return KeyCombo{ .modifiers = 0, .held = {}, .key = *key };
        }
        const auto* text = std::get_if<std::string>(&value);
        if (!text) {
            return std::unexpected("is not a key binding");
        }
        const auto read = f4cf::input::parseKeyCombo(*text);
        if (!read) {
            return std::unexpected(std::format("is not a key binding, as {}", read.error()));
        }
        KeyCombo combo{ .modifiers = read->modifiers, .held = {}, .key = 0 };
        for (const auto held : read->held) {
            const auto key = virtualKeyOfText(codes, held);
            if (!key) {
                return untaken(held);
            }
            combo.held.push_back(*key);
        }
        if (read->key != 0) {
            const auto key = virtualKeyOfText(codes, read->key);
            if (!key) {
                return untaken(read->key);
            }
            combo.key = *key;
        }
        return combo;
    }

    /**
     * A key as a key binding keeps it: its code alone for a whole number, which keeps no modifiers, and the text of its
     * modifiers, the codes held and its code for a text, in the order `Ctrl+Alt+Shift+...+code`. No key is 0 and an empty
     * text. A code it has none for is 0.
     */
    Value keyValue(const KeyCodes codes, const StoredType valueType, const KeyCombo& combo)
    {
        const auto codeOfKey = [codes](const std::uint32_t key) {
            return key == 0 ? 0 : keyCodeOf(codes, key).value_or(0);
        };
        if (valueType != StoredType::String) {
            return codeOfKey(combo.key);
        }
        KeyCombo kept{ .modifiers = combo.modifiers, .held = {}, .key = static_cast<std::uint32_t>(codeOfKey(combo.key)) };
        for (const auto held : combo.held) {
            kept.held.push_back(static_cast<std::uint32_t>(codeOfKey(held)));
        }
        return f4cf::input::keyComboText(kept);
    }

    /**
     * Whether an F4SE code is a gamepad's button, 266 to 281.
     */
    bool isGamepadButton(const std::uint32_t code)
    {
        return code >= FIRST_GAMEPAD_BUTTON && code <= LAST_GAMEPAD_BUTTON;
    }

    /**
     * A key as its row shows it, as MCM's menu names a hotkey's: the keys held with it, then its name, as `Ctrl-Shift-F10`,
     * and `None` for no key, the one word of it in the language loaded. Key names stay as MCM prints them.
     */
    std::string keyComboName(const KeyCombo& combo)
    {
        return combo.key == 0 ? common::text("keys.none") : f4cf::input::keyComboName(combo);
    }

    /**
     * A key binding's value as its row shows it: its key's name, and for no key binding, the value as it is, a code as
     * `Key 27`.
     */
    std::string keyValueName(const KeyCodes codes, const Value& value)
    {
        if (const auto combo = keyComboOf(codes, value)) {
            return model::keyComboName(*combo);
        }
        if (const auto* code = std::get_if<int>(&value)) {
            return common::formatText("keys.code", *code);
        }
        const auto* text = std::get_if<std::string>(&value);
        return text ? *text : std::string();
    }

    /**
     * What is wrong with a key binding's value, as the end of a sentence of the value: a text that is no key binding, and
     * a code of no key it takes. Empty for no key and a key it takes.
     */
    std::string keyProblem(const KeyCodes codes, const Value& value)
    {
        const auto combo = keyComboOf(codes, value);
        return combo ? std::string() : combo.error();
    }

    /**
     * A key binding's text as its menu writes it, so two texts of one key are the same text: the modifiers first, in
     * their order and case, and no spaces. None for a text that is no key binding, which stays as it is.
     */
    std::optional<std::string> canonicalKeyText(const std::string_view text)
    {
        const auto read = f4cf::input::parseKeyCombo(text);
        return read ? std::optional(f4cf::input::keyComboText(*read)) : std::nullopt;
    }
}
