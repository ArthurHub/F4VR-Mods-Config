#pragma once

#include <string_view>

#include <imgui.h>

#include "Drawing.h"
#include "core/imgui/controls/Sliders.h"
#include "model/ConfigDefinition.h"

// A setting's slider on the framework's: its range, its id, and its value's text.
namespace mods_config::ui
{
    controls::SliderRange sliderRange(const model::Setting& setting);
    ImGuiID sliderId(const model::Setting& setting);
    controls::ValueText valueBoxText(const model::Setting& setting, float value);
    controls::SliderTyping sliderTyping(const model::Setting& setting, float value);

    // the help line's sentence while the ray is on the box of a slider's value
    constexpr std::string_view TYPE_VALUE_HELP = "Press the value to type one.";
}
