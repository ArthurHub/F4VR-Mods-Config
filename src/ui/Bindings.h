#pragma once

#include <string>
#include <vector>

#include "Drawing.h"
#include "PageImages.h"
#include "model/ConfigDefinition.h"
#include "model/Store.h"
#include "vr/input/VRControllersManager.h"

namespace mods_config::ui
{
    bool onRightController(input::Hand hand, bool leftHanded);
    std::vector<std::string> bindingIcons(const input::InputBinding& binding, bool leftHanded);
    std::string bindingValueName(const model::Setting& setting, const model::Value& value, bool leftHanded);
    float drawBindingIcons(const input::InputBinding& binding, float left, float middle, float scale, ImU32 color, bool leftHanded, const ImageDrawer& drawer);
    float drawBinding(const model::Setting& setting, float right, float top, const std::string* value, ValueLook look, bool open, bool leftHanded, const ImageDrawer& drawer);
}
