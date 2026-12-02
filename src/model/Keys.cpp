#include "Keys.h"

#include <algorithm>
#include <array>
#include <format>
#include <string_view>
#include <utility>

namespace
{
    using KeyName = std::pair<std::uint32_t, std::string_view>;

    // the keys MCM's menu has a name for, beside the letters, the digits, the function keys and the digits of the number
    // pad, and the locks and Pause, which it prints as their codes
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
        KeyName{ 258, "Mouse3" },
        KeyName{ 259, "Mouse4" },
        KeyName{ 260, "Mouse5" },
        KeyName{ 261, "Mouse6" },
        KeyName{ 262, "Mouse7" },
        KeyName{ 263, "Mouse8" },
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

    // the codes of the keys a key takes beside the keyboard's: mouse buttons 3 to 8, as MCM's menu takes them. The left
    // and right buttons press the panel, and the wheel scrolls it
    constexpr std::uint32_t FIRST_MOUSE_BUTTON = 258;
    constexpr std::uint32_t LAST_MOUSE_BUTTON = 263;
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
}

namespace mods_config::model
{
    /**
     * The name of one key by its virtual-key code, as MCM's menu names it. A key the menu has no name for, which it binds
     * no hotkey to, is its code.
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
     * Whether a hotkey and a key setting take a key, by its virtual-key code: a key of the keyboard but Esc and a
     * modifier, or mouse button 3 to 8.
     */
    bool isBindableKey(const std::uint32_t virtualKey)
    {
        if (virtualKey < KEYBOARD_KEYS) {
            return virtualKey != 0 && virtualKey != ESCAPE && !isModifier(virtualKey);
        }
        return virtualKey >= FIRST_MOUSE_BUTTON && virtualKey <= LAST_MOUSE_BUTTON;
    }

    /**
     * The virtual-key code of a key setting's code. None for 0, which is no key, and for a code of no key the setting
     * takes. A mouse button is the same code in both kinds.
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
        return isBindableKey(virtualKey) ? std::optional(virtualKey) : std::nullopt;
    }

    /**
     * A key's code in the kind a key setting keeps, by its virtual-key code. None for a key the setting does not take,
     * and in scan codes for a key with no scan code.
     */
    std::optional<int> keyCodeOf(const KeyCodes codes, const std::uint32_t virtualKey)
    {
        if (!isBindableKey(virtualKey)) {
            return std::nullopt;
        }
        if (codes == KeyCodes::VirtualKey || virtualKey >= KEYBOARD_KEYS) {
            return static_cast<int>(virtualKey);
        }
        const auto found = std::ranges::find(SCAN_CODES, virtualKey, &ScanCode::first);
        return found != SCAN_CODES.end() ? std::optional(found->second) : std::nullopt;
    }

    /**
     * A key setting's value as its row shows it: `None` for 0, the key's name, and `Key` and its code for a code of no
     * key it takes.
     */
    std::string keyCodeName(const KeyCodes codes, const int code)
    {
        if (code == 0) {
            return "None";
        }
        const auto virtualKey = virtualKeyOf(codes, code);
        return virtualKey ? keyName(*virtualKey) : std::format("Key {}", code);
    }

    /**
     * What is wrong with a key setting's value, as the end of a sentence of the value: a code of no key it takes. Empty
     * for 0, a key's code, and a value that is no whole number, which a check of its type finds.
     */
    std::string keyProblem(const KeyCodes codes, const Value& value)
    {
        const auto* code = std::get_if<int>(&value);
        if (!code || *code == 0 || virtualKeyOf(codes, *code)) {
            return {};
        }
        return codes == KeyCodes::ScanCode ? "is not the scan code of a key it takes" : "is not the code of a key it takes";
    }
}
