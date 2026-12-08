#include "Sliders.h"

#include <algorithm>
#include <cmath>

#include <imgui_internal.h>

#include "Numbers.h"
#include "core/imgui/controls/TextInputs.h"

namespace mods_config::ui
{
    /**
     * The range of a setting's slider: its least, its most and its step.
     */
    controls::SliderRange sliderRange(const model::Setting& setting)
    {
        const auto& options = setting.valueOptions;
        return { .min = options.min, .max = options.max, .step = options.step };
    }

    /**
     * The id the framework keeps a setting's slider's state by: of the setting itself, which stays while its page is
     * shown, and not of ImGui's id stack, so its edit and its draw have the same one wherever each is called.
     */
    ImGuiID sliderId(const model::Setting& setting)
    {
        const auto* address = &setting;
        return ImHashData(&address, sizeof(address));
    }

    /**
     * The text of a slider's value in the box of its value, as its display writes it: with its unit, smaller, or the
     * number alone, so the help line has its unit. A number is never shortened.
     */
    controls::ValueText valueBoxText(const model::Setting& setting, const float value)
    {
        return controls::fitValueText(numberText(setting, value), numberText(setting, value, false));
    }

    /**
     * How a setting's slider takes a typed value: the number as its box shows it, a percentage as a percentage, read
     * back to the value with the decimals it shows, and off its steps where typed so. The keyboard is told the range
     * typed in, 0 to 100 for a percentage. Its conversion refers to the setting, so it is used in the frame it is made in.
     */
    controls::SliderTyping sliderTyping(const model::Setting& setting, const float value)
    {
        const bool percent = isPercent(setting);
        const auto& options = setting.valueOptions;
        return { .number = { .decimals = shownDecimals(setting) > 0, .min = percent ? 0.0 : options.min, .max = percent ? 100.0 : options.max },
            .text = typedText(setting, value),
            .value = [&setting](const std::string_view text) {
                return typedValue(setting, std::string(text));
            } };
    }

    /**
     * Edits the box of an editor's own slider's value, in ImGui's ID stack: a press on it types a number on the
     * framework's text input, all of it selected, and the number the edit ends with is rounded to the decimals and put
     * from the least to the most. The box is an item at its place, so a press on it is no other part's.
     */
    BoxTyped editValueBox(const ImRect& box, const std::string& text, const int decimals, const float least, const float most, const bool enabled)
    {
        BoxTyped typed;
        ImGui::SetCursorScreenPos(box.Min);
        const bool pressed = ImGui::InvisibleButton("value", box.GetSize()) && enabled;
        typed.pointed = enabled && ImGui::IsItemHovered();
        const ImGuiID id = ImGui::GetID("typed");
        if (!pressed && !controls::get().isTextEdited(id)) {
            return typed;
        }
        const controls::TextOptions options{ .number = imgui::NumberField{ .decimals = decimals > 0, .min = least, .max = most }, .selectAll = true };
        const auto edit = controls::textEdit(id, box, pressed, text, options, { .padding = look().space3 });
        typed.pulse = edit.pulse;
        typed.typed = controls::get().isTextEdited(id) && controls::get().text().active;
        if (const auto number = edit.write ? fieldNumber(*edit.write) : std::nullopt) {
            const double scale = std::pow(10.0, decimals);
            typed.value = std::clamp(static_cast<float>(std::round(*number * scale) / scale), least, most);
        }
        return typed;
    }

    /**
     * Draws the box of an editor's own slider's value: its text at the right, with a button's look under the ray while
     * the ray is on it, and nothing while it is typed, as its edit draws the field.
     */
    void drawValueBox(const ImRect& box, const std::string_view text, const BoxTyped& typed)
    {
        if (typed.typed) {
            return;
        }
        if (typed.pointed) {
            ImGui::GetWindowDrawList()->AddRectFilled(box.Min, box.Max, ImGui::GetColorU32(colors().hover), look().frameRounding);
            controls::drawOutline(box.Min, box.Max, colors().accent);
        } else {
            controls::drawFrame(box);
        }
        controls::drawTextIn(box, text, colors().accent, 1.0f, look().space3);
    }
}
