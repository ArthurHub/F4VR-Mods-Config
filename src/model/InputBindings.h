#pragma once

#include <expected>
#include <string>
#include <string_view>

#include "ConfigDefinition.h"
#include "vr/input/VRControllersManager.h"

// The value of a binding setting, which is the TOML text of a CommonFramework binding's inline table, as the
// framework reads and writes it, or in an INI file its line, as `primary longpress thumbstick 1.5 +offhand:thumbstick`.

namespace mods_config::model
{
    std::expected<input::InputBinding, std::string> parseBinding(std::string_view text, TableForm form);
    std::string bindingText(const input::InputBinding& binding, TableForm form);
    std::string canonicalBinding(const std::string& text, TableForm form);
    input::InputBinding bindingOrDefault(const Setting& setting, std::string_view text);

    bool takesHand(const ValueOptions& options, input::Hand hand);
    bool takesType(const ValueOptions& options, input::ActivationType type);
    bool takesButton(const ValueOptions& options, vr::EVRButtonId button);
    vr::EVRButtonId boundButton(const input::InputBinding& binding);
    std::string untakenPart(const input::InputBinding& binding, const ValueOptions& options);
}
