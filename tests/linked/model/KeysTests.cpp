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

TEST_CASE("Keys: a key setting's value is named None for 0, by its key, and by its code for no key it takes, which is its problem")
{
    CHECK(model::keyCodeName(KeyCodes::VirtualKey, 0) == "None");
    CHECK(model::keyCodeName(KeyCodes::VirtualKey, 0x79) == "F10");
    CHECK(model::keyCodeName(KeyCodes::ScanCode, 0x44) == "F10");
    CHECK(model::keyCodeName(KeyCodes::VirtualKey, 27) == "Key 27");
    CHECK(model::keyProblem(KeyCodes::VirtualKey, 0).empty());
    CHECK(model::keyProblem(KeyCodes::VirtualKey, 0x79).empty());
    CHECK(model::keyProblem(KeyCodes::VirtualKey, 27) == "is not the code of a key it takes");
    CHECK(model::keyProblem(KeyCodes::ScanCode, 0xFA) == "is not the scan code of a key it takes");
}
