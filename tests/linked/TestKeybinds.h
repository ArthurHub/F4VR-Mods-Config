#pragma once

#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "mcm/McmStore.h"

// MCM's keybinds in a test, which has no MCM: TestKeybinds.cpp is the tests' own `mcm::keyHolder` and MCM's keybind calls,
// in place of the mod's.
namespace test_keybinds
{
    /**
     * MCM's keybinds while it lives, which a test sets: the keys MCM holds, each with its holder, the hotkeys with no key,
     * whose RemapKeybind fails, and those MCM refuses to bind, whose SetKeybind fails too. It records MCM's calls in their
     * order, as `RemapKeybind(MyMod, OpenMenu, 72, 2)` and `OnMCMClose`, and runs `onCommit` at OnMCMClose, as MCM writes
     * its file then. It starts with none of them. They are kept once for all the tests, so a test has one of these at a
     * time.
     */
    struct TestKeybinds
    {
        TestKeybinds();

        std::map<mods_config::model::HotkeyKey, mods_config::mcm::KeyHolder>& held;

        // the game's gameplay controls by key code, which `gameControlOf` reads apart from what MCM holds: MCM answers a
        // key a hotkey has with the hotkey, also where it is a game control too
        std::map<std::uint32_t, std::string>& gameControls;
        std::set<std::string>& noKey;
        std::set<std::string>& refused;
        std::vector<std::string>& calls;
        std::function<void()>& onCommit;
    };
}
