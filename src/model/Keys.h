#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "ConfigDefinition.h"

// The keys of the keyboard and the buttons of the mouse, by Windows' virtual-key code as Fallout 4, F4SE and MCM have
// them, a button of the mouse from 256: their names as MCM's menu prints them, the keys a key takes, and a key setting's
// value in the codes it keeps (`KeyCodes`).

namespace mods_config::model
{
    std::string keyName(std::uint32_t virtualKey);
    bool isBindableKey(std::uint32_t virtualKey);
    std::optional<std::uint32_t> virtualKeyOf(KeyCodes codes, int code);
    std::optional<int> keyCodeOf(KeyCodes codes, std::uint32_t virtualKey);
    std::string keyCodeName(KeyCodes codes, int code);
    std::string keyProblem(KeyCodes codes, const Value& value);
}
