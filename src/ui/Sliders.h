#pragma once

#include <optional>
#include <string>
#include <string_view>

#include <imgui.h>
#include <imgui_internal.h>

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

    /**
     * What a press on the box of an editor's own slider's value gave in this frame, as a setting's slider types a value:
     * a value typed to write, the pulse of the press that started it, the ray on the box, and the box shows the field.
     */
    struct BoxTyped
    {
        std::optional<float> value;
        bool pulse = false;
        bool pointed = false;
        bool typed = false;
    };

    BoxTyped editValueBox(const ImRect& box, const std::string& text, int decimals, float least, float most, bool enabled);
    void drawValueBox(const ImRect& box, std::string_view text, const BoxTyped& typed);

    // the help line's sentence while the ray is on the box of a slider's value
    constexpr std::string_view TYPE_VALUE_HELP = "Press the value to type one.";
}
