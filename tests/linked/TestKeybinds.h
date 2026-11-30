#pragma once

#include <map>

#include "mcm/McmStore.h"

// What MCM holds each key with in a test, which has no MCM: TestKeybinds.cpp is the tests' own `mcm::keyHolder`, in
// place of the mod's.
namespace test_keybinds
{
    /**
     * The keys MCM holds while it lives, each with its holder, which a test sets. It starts with none, so every key is
     * free. They are kept in one map for all the tests, so a test has one of these at a time.
     */
    struct TestKeybinds
    {
        TestKeybinds();

        std::map<mods_config::model::HotkeyKey, mods_config::mcm::KeyHolder>& held;
    };
}
