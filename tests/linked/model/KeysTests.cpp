#include <catch2/catch_test_macros.hpp>

#include "model/Keys.h"

using namespace mods_config;
using model::KeyCodes;

TEST_CASE("Keys: a key is named as MCM's menu names it, and one it has no name for is its code")
{
    CHECK(model::keyName('G') == "G");
    CHECK(model::keyName('7') == "7");
    CHECK(model::keyName(0x79) == "F10");
    CHECK(model::keyName(0x63) == "NumPad3");
    CHECK(model::keyName(0x21) == "PgUp");
    CHECK(model::keyName(0x13) == "Pause");
    CHECK(model::keyName(260) == "Mouse5");
    CHECK(model::keyName(0xFF) == "Key 255");
}

TEST_CASE("Keys: a key takes a key of the keyboard but Esc and a modifier alone, and mouse buttons 3 to 8")
{
    CHECK(model::isBindableKey('G'));
    CHECK(model::isBindableKey(0x79));
    CHECK(model::isBindableKey(258));
    CHECK(model::isBindableKey(263));
    CHECK_FALSE(model::isBindableKey(0));
    CHECK_FALSE(model::isBindableKey(0x1B));
    CHECK_FALSE(model::isBindableKey(0x10));
    CHECK_FALSE(model::isBindableKey(0xA3));
    CHECK_FALSE(model::isBindableKey(256));
    CHECK_FALSE(model::isBindableKey(257));
    CHECK_FALSE(model::isBindableKey(264));
    CHECK_FALSE(model::isBindableKey(265));

    // a gamepad's buttons, from the D-pad's up to RT, which MCM runs a hotkey on
    CHECK(model::isBindableKey(266));
    CHECK(model::isBindableKey(281));
    CHECK_FALSE(model::isBindableKey(282));
    CHECK(model::keyName(266) == "Pad DPad Up");
    CHECK(model::keyName(276) == "Pad A");
    CHECK(model::keyName(281) == "Pad RT");
}

TEST_CASE("Keys: a key setting's code is the key's virtual-key code, or its DirectInput scan code, and a mouse button's is the same in both")
{
    CHECK(model::virtualKeyOf(KeyCodes::VirtualKey, 0x79) == 0x79u);
    CHECK(model::virtualKeyOf(KeyCodes::ScanCode, 0x44) == 0x79u);
    CHECK(model::virtualKeyOf(KeyCodes::ScanCode, 0x1E) == static_cast<std::uint32_t>('A'));
    CHECK(model::virtualKeyOf(KeyCodes::ScanCode, 0xC8) == 0x26u);
    CHECK(model::virtualKeyOf(KeyCodes::ScanCode, 260) == 260u);
    CHECK(model::keyCodeOf(KeyCodes::ScanCode, 0x79) == 0x44);
    CHECK(model::keyCodeOf(KeyCodes::ScanCode, 0x26) == 0xC8);
    CHECK(model::keyCodeOf(KeyCodes::VirtualKey, 'A') == 'A');
    CHECK(model::keyCodeOf(KeyCodes::ScanCode, 260) == 260);

    // no key, a key no key setting takes, and one with no scan code
    CHECK_FALSE(model::virtualKeyOf(KeyCodes::VirtualKey, 0));
    CHECK_FALSE(model::virtualKeyOf(KeyCodes::VirtualKey, 0x1B));
    CHECK_FALSE(model::virtualKeyOf(KeyCodes::ScanCode, 0x01));
    CHECK_FALSE(model::virtualKeyOf(KeyCodes::ScanCode, 0xFA));
    CHECK_FALSE(model::keyCodeOf(KeyCodes::ScanCode, 0xFF));
    CHECK_FALSE(model::keyCodeOf(KeyCodes::VirtualKey, 0x1B));
}

TEST_CASE("Keys: every key with a scan code is that code's key, both ways")
{
    for (std::uint32_t virtualKey = 1; virtualKey < 256; ++virtualKey) {
        if (const auto code = model::keyCodeOf(KeyCodes::ScanCode, virtualKey)) {
            CHECK(model::virtualKeyOf(KeyCodes::ScanCode, *code) == virtualKey);
        }
    }
}

TEST_CASE("Keys: a key binding takes what a hotkey takes, and the left and right mouse buttons, which MCM runs no hotkey on")
{
    CHECK(model::isKeyBindingKey(256));
    CHECK(model::isKeyBindingKey(257));
    CHECK(model::isKeyBindingKey(0x79));
    CHECK_FALSE(model::isKeyBindingKey(0x1B));
    CHECK_FALSE(model::isKeyBindingKey(264));
    CHECK(model::virtualKeyOf(KeyCodes::ScanCode, 256) == 256u);
    CHECK(model::keyName(256) == "Left click");
}

TEST_CASE("Keys: a whole number is a key alone, named None for 0, by its key, and by its code for no key it takes, which is its problem")
{
    CHECK(model::keyValueName(KeyCodes::VirtualKey, 0) == "None");
    CHECK(model::keyValueName(KeyCodes::VirtualKey, 0x79) == "F10");
    CHECK(model::keyValueName(KeyCodes::ScanCode, 0x44) == "F10");
    CHECK(model::keyValueName(KeyCodes::VirtualKey, 27) == "Key 27");
    CHECK(model::keyProblem(KeyCodes::VirtualKey, 0).empty());
    CHECK(model::keyProblem(KeyCodes::VirtualKey, 0x79).empty());
    CHECK(model::keyProblem(KeyCodes::VirtualKey, 27) == "is not the code of a key it takes");
    CHECK(model::keyProblem(KeyCodes::ScanCode, 0xFA) == "is not the scan code of a key it takes");
}

TEST_CASE("Keys: a text is a key with its modifiers and the codes held, read in any case and spacing, and written in one order")
{
    using model::KeyCombo;
    using namespace std::string_literals;
    CHECK(model::keyComboOf(KeyCodes::VirtualKey, "Ctrl+Shift+121"s) == KeyCombo{ .modifiers = 3, .held = {}, .key = 0x79 });
    CHECK(model::keyComboOf(KeyCodes::VirtualKey, " shift + CTRL +121 "s) == KeyCombo{ .modifiers = 3, .held = {}, .key = 0x79 });
    CHECK(model::keyComboOf(KeyCodes::VirtualKey, "258+259"s) == KeyCombo{ .modifiers = 0, .held = { 258 }, .key = 259 });
    CHECK(model::keyComboOf(KeyCodes::ScanCode, "274+276"s) == KeyCombo{ .modifiers = 0, .held = { 274 }, .key = 276 });
    CHECK(model::keyValueName(KeyCodes::VirtualKey, "274+276"s) == "Pad LB-A");
    CHECK(model::keyValueName(KeyCodes::VirtualKey, "Ctrl+65+276"s) == "Ctrl-A-Pad A");

    // what a box that waits says of the keys held so far
    CHECK(model::keysHeldName(0, {}).empty());
    CHECK(model::keysHeldName(3, {}) == "Ctrl-Shift-...");
    const std::vector<std::uint32_t> chord{ 274, 275 };
    CHECK(model::keysHeldName(0, chord) == "Pad LB-RB-...");
    CHECK(model::keysHeldName(2, chord) == "Ctrl-Pad LB-RB-...");
    CHECK(model::keyComboOf(KeyCodes::ScanCode, "Alt+68"s) == KeyCombo{ .modifiers = 4, .held = {}, .key = 0x79 });
    CHECK(model::keyComboOf(KeyCodes::VirtualKey, ""s) == KeyCombo{});
    CHECK(model::keyComboOf(KeyCodes::VirtualKey, "0"s) == KeyCombo{});

    // written as the menu writes it, in the binding's codes, and named as MCM names a hotkey's key
    const KeyCombo combo{ .modifiers = 7, .held = {}, .key = 0x79 };
    CHECK(model::keyValue(KeyCodes::VirtualKey, model::StoredType::String, combo) == model::Value("Ctrl+Alt+Shift+121"s));
    CHECK(model::keyValue(KeyCodes::ScanCode, model::StoredType::String, combo) == model::Value("Ctrl+Alt+Shift+68"s));
    CHECK(model::keyValue(KeyCodes::VirtualKey, model::StoredType::Int, combo) == model::Value(0x79));
    CHECK(model::keyValue(KeyCodes::VirtualKey, model::StoredType::String, {}) == model::Value(""s));
    CHECK(model::keyComboName(combo) == "Ctrl-Alt-Shift-F10");
    CHECK(model::keyValueName(KeyCodes::VirtualKey, "Shift+257"s) == "Shift-Right click");
    CHECK(model::canonicalKeyText(" shift+ctrl + 121") == "Ctrl+Shift+121");
    CHECK_FALSE(model::canonicalKeyText("Ctl+121"));

    // a text that is no key binding says why
    CHECK(model::keyProblem(KeyCodes::VirtualKey, "Ctl+121"s) == R"(is not a key binding, as "Ctl" is not Ctrl, Alt, Shift or a code)");
    CHECK(model::keyProblem(KeyCodes::VirtualKey, "Ctrl+F10"s) == R"(is not a key binding, as it ends with "F10", which is no key's code)");
    CHECK(model::keyProblem(KeyCodes::VirtualKey, "Ctrl"s) == R"(is not a key binding, as it ends with "Ctrl", which is no key's code)");
    CHECK(model::keyProblem(KeyCodes::VirtualKey, "Ctrl+27"s) == "has 27, which is the code of no key it takes");
    CHECK(model::keyValueName(KeyCodes::VirtualKey, "Ctl+121"s) == "Ctl+121");
}
