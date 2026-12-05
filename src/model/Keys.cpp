#include "Keys.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <format>
#include <ranges>
#include <string_view>
#include <utility>

namespace
{
    using KeyName = std::pair<std::uint32_t, std::string_view>;

    // the keys MCM's menu has a name for, beside the letters, the digits, the function keys and the digits of the number
    // pad, and the locks, Pause, the left and right mouse buttons and a gamepad's buttons, which it prints as their codes.
    // A gamepad's are an Xbox pad's, as Fallout 4 shows them on a PC
    constexpr std::array KEY_NAMES{
        KeyName{ 8, "Backspace" },
        KeyName{ 9, "Tab" },
        KeyName{ 13, "Enter" },
        KeyName{ 16, "Shift" },
        KeyName{ 17, "Ctrl" },
        KeyName{ 18, "Alt" },
        KeyName{ 19, "Pause" },
        KeyName{ 20, "Caps Lock" },
        KeyName{ 27, "Escape" },
        KeyName{ 32, "Space" },
        KeyName{ 33, "PgUp" },
        KeyName{ 34, "PgDn" },
        KeyName{ 35, "End" },
        KeyName{ 36, "Home" },
        KeyName{ 37, "Left" },
        KeyName{ 38, "Up" },
        KeyName{ 39, "Right" },
        KeyName{ 40, "Down" },
        KeyName{ 45, "Insert" },
        KeyName{ 46, "Delete" },
        KeyName{ 106, "NumPad*" },
        KeyName{ 107, "NumPad+" },
        KeyName{ 109, "NumPad-" },
        KeyName{ 110, "NumPad." },
        KeyName{ 111, "NumPad/" },
        KeyName{ 144, "Num Lock" },
        KeyName{ 145, "Scroll Lock" },
        KeyName{ 160, "L Shift" },
        KeyName{ 161, "R Shift" },
        KeyName{ 162, "L Ctrl" },
        KeyName{ 163, "R Ctrl" },
        KeyName{ 164, "L Alt" },
        KeyName{ 165, "R Alt" },
        KeyName{ 186, ";" },
        KeyName{ 187, "=" },
        KeyName{ 188, "," },
        KeyName{ 189, "-" },
        KeyName{ 190, "." },
        KeyName{ 191, "/" },
        KeyName{ 192, "`" },
        KeyName{ 219, "[" },
        KeyName{ 220, "\\" },
        KeyName{ 221, "]" },
        KeyName{ 222, "'" },
        KeyName{ 256, "Left click" },
        KeyName{ 257, "Right click" },
        KeyName{ 258, "Mouse3" },
        KeyName{ 259, "Mouse4" },
        KeyName{ 260, "Mouse5" },
        KeyName{ 261, "Mouse6" },
        KeyName{ 262, "Mouse7" },
        KeyName{ 263, "Mouse8" },
        KeyName{ 266, "Pad DPad Up" },
        KeyName{ 267, "Pad DPad Down" },
        KeyName{ 268, "Pad DPad Left" },
        KeyName{ 269, "Pad DPad Right" },
        KeyName{ 270, "Pad Start" },
        KeyName{ 271, "Pad Back" },
        KeyName{ 272, "Pad LS" },
        KeyName{ 273, "Pad RS" },
        KeyName{ 274, "Pad LB" },
        KeyName{ 275, "Pad RB" },
        KeyName{ 276, "Pad A" },
        KeyName{ 277, "Pad B" },
        KeyName{ 278, "Pad X" },
        KeyName{ 279, "Pad Y" },
        KeyName{ 280, "Pad LT" },
        KeyName{ 281, "Pad RT" },
    };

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

    // the word before a gamepad button's name, so its A is not taken for the A key
    constexpr std::string_view PAD_PREFIX = "Pad ";

    // Esc, which is Back and cancels the wait for a key
    constexpr std::uint32_t ESCAPE = 0x1B;

    // the Shift, Ctrl and Alt of a key, as bits of its modifiers, and their words in a key binding's text, in the order
    // the text has them
    using ModifierWord = std::pair<std::uint32_t, std::string_view>;
    constexpr std::array MODIFIER_WORDS{ ModifierWord{ mods_config::model::MODIFIER_CONTROL, "Ctrl" },
        ModifierWord{ mods_config::model::MODIFIER_ALT, "Alt" },
        ModifierWord{ mods_config::model::MODIFIER_SHIFT, "Shift" } };

    /**
     * Whether a key is Shift, Ctrl or Alt, of either side, which are held with a hotkey's key and are none alone.
     */
    bool isModifier(const std::uint32_t keyCode)
    {
        return (keyCode >= 0x10 && keyCode <= 0x12) || (keyCode >= 0xA0 && keyCode <= 0xA5);
    }

    /**
     * A text without the spaces around it.
     */
    std::string_view trimmed(std::string_view text)
    {
        while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front()))) {
            text.remove_prefix(1);
        }
        while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) {
            text.remove_suffix(1);
        }
        return text;
    }

    /**
     * The bit of a modifier's word, in any letter case. None for a text that is no modifier's word.
     */
    std::optional<std::uint32_t> modifierOf(const std::string_view word)
    {
        for (const auto& [bit, name] : MODIFIER_WORDS) {
            if (word.size() == name.size() && std::ranges::equal(word, name, [](const char a, const char b) {
                    return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b));
                })) {
                return bit;
            }
        }
        return std::nullopt;
    }

    /**
     * A part of a key binding's text that is a code: a whole number of digits alone. None for any other.
     */
    std::optional<int> codeOf(const std::string_view part)
    {
        int code = 0;
        const auto* end = part.data() + part.size();
        const auto [read, error] = std::from_chars(part.data(), end, code);
        return !part.empty() && error == std::errc() && read == end && code >= 0 ? std::optional(code) : std::nullopt;
    }

    /**
     * A key binding's text as it is written, read with no check of its codes: its modifiers, the codes held, and the
     * code of the key, as `Ctrl+Shift+121` writes them. An empty text is no key. Else why it is no key binding.
     */
    struct KeyText
    {
        std::uint32_t modifiers = 0;
        std::vector<int> held;
        int key = 0;
    };

    std::expected<KeyText, std::string> readKeyText(const std::string_view text)
    {
        KeyText read;
        const auto whole = trimmed(text);
        if (whole.empty()) {
            return read;
        }
        std::vector<std::string_view> parts;
        for (const auto part : std::views::split(whole, '+')) {
            parts.push_back(trimmed(std::string_view(part.begin(), part.end())));
        }
        for (std::size_t i = 0; i < parts.size(); ++i) {
            const bool last = i + 1 == parts.size();
            if (const auto bit = modifierOf(parts[i]); bit && !last) {
                read.modifiers |= *bit;
                continue;
            }
            const auto code = codeOf(parts[i]);
            if (!code) {
                return std::unexpected(
                    last ? std::format("it ends with \"{}\", which is no key's code", parts[i]) : std::format("\"{}\" is not Ctrl, Alt, Shift or a code", parts[i]));
            }
            if (last) {
                read.key = *code;
            } else {
                read.held.push_back(*code);
            }
        }
        return read;
    }
}

namespace mods_config::model
{
    /**
     * The name of one key by its F4SE code, as MCM's menu names it, and the left and right mouse buttons, which it does
     * not name. A key the menu has no name for is its code.
     */
    std::string keyName(const std::uint32_t virtualKey)
    {
        if ((virtualKey >= 'A' && virtualKey <= 'Z') || (virtualKey >= '0' && virtualKey <= '9')) {
            return std::string(1, static_cast<char>(virtualKey));
        }
        if (virtualKey >= 112 && virtualKey <= 123) {
            return std::format("F{}", virtualKey - 111);
        }
        if (virtualKey >= 96 && virtualKey <= 105) {
            return std::format("NumPad{}", virtualKey - 96);
        }
        const auto named = std::ranges::find(KEY_NAMES, virtualKey, &KeyName::first);
        return named != KEY_NAMES.end() ? std::string(named->second) : std::format("Key {}", virtualKey);
    }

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
        const auto untaken = [codes](const int code) {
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
        const auto read = readKeyText(*text);
        if (!read) {
            return std::unexpected(std::format("is not a key binding, as {}", read.error()));
        }
        KeyCombo combo{ .modifiers = read->modifiers, .held = {}, .key = 0 };
        for (const int held : read->held) {
            const auto key = virtualKeyOf(codes, held);
            if (!key) {
                return untaken(held);
            }
            combo.held.push_back(*key);
        }
        if (read->key != 0) {
            const auto key = virtualKeyOf(codes, read->key);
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
        if (combo.key == 0) {
            return std::string();
        }
        std::string text;
        for (const auto& [bit, word] : MODIFIER_WORDS) {
            if (combo.modifiers & bit) {
                text += std::format("{}+", word);
            }
        }
        for (const auto held : combo.held) {
            text += std::format("{}+", codeOfKey(held));
        }
        return text + std::format("{}", codeOfKey(combo.key));
    }

    /**
     * Whether an F4SE code is a gamepad's button, 266 to 281.
     */
    bool isGamepadButton(const std::uint32_t code)
    {
        return code >= FIRST_GAMEPAD_BUTTON && code <= LAST_GAMEPAD_BUTTON;
    }

    /**
     * The words of the modifiers, then the names of the keys, joined by `-`: a gamepad's button after another says `Pad`
     * once, as `Pad LB-A`.
     */
    std::string joinedKeyNames(const std::uint32_t modifiers, const std::span<const std::uint32_t> codes)
    {
        std::vector<std::string> parts;
        for (const auto& [bit, word] : MODIFIER_WORDS) {
            if (modifiers & bit) {
                parts.emplace_back(word);
            }
        }
        bool afterPad = false;
        for (const auto code : codes) {
            const bool pad = isGamepadButton(code);
            auto part = keyName(code);
            if (pad && afterPad && part.starts_with(PAD_PREFIX)) {
                part.erase(0, PAD_PREFIX.size());
            }
            afterPad = pad;
            parts.push_back(std::move(part));
        }
        std::string name;
        for (const auto& part : parts) {
            name += name.empty() ? part : std::format("-{}", part);
        }
        return name;
    }

    /**
     * A key as its row shows it, as MCM's menu names a hotkey's: the keys held with it, then its name, as `Ctrl-Shift-F10`,
     * and `None` for no key, the one word of it in the language loaded. Key names stay as MCM prints them.
     */
    std::string keyComboName(const KeyCombo& combo)
    {
        if (combo.key == 0) {
            return common::text("keys.none");
        }
        std::vector<std::uint32_t> codes = combo.held;
        codes.push_back(combo.key);
        return joinedKeyNames(combo.modifiers, codes);
    }

    /**
     * What a box that waits for a key says of the keys held so far, before the key: `Ctrl-Shift-...`, `Pad LB-...`. Empty
     * while none is held.
     */
    std::string keysHeldName(const std::uint32_t modifiers, const std::span<const std::uint32_t> held)
    {
        if (modifiers == 0 && held.empty()) {
            return {};
        }
        return joinedKeyNames(modifiers, held) + "-...";
    }

    /**
     * A key binding's value as its row shows it: its key's name, and for no key binding, the value as it is, a code as
     * `Key 27`.
     */
    std::string keyValueName(const KeyCodes codes, const Value& value)
    {
        if (const auto combo = keyComboOf(codes, value)) {
            return keyComboName(*combo);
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
        const auto read = readKeyText(text);
        if (!read) {
            return std::nullopt;
        }
        if (read->key == 0) {
            return std::string();
        }
        std::string canonical;
        for (const auto& [bit, word] : MODIFIER_WORDS) {
            if (read->modifiers & bit) {
                canonical += std::format("{}+", word);
            }
        }
        for (const int held : read->held) {
            canonical += std::format("{}+", held);
        }
        return canonical + std::format("{}", read->key);
    }
}
