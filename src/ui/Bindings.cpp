#include "Bindings.h"

#include <optional>
#include <string_view>

#include <imgui.h>

#include "MenuControls.h"
#include "Theme.h"
#include "model/InputBindings.h"

#ifdef ENABLE_FALLOUT_VR
#include "vr/vrui/BindingPrompt.h"
#endif

namespace
{
    using namespace mods_config;

    // the folder of the mod's copy of the framework's binding icons, under the game's `Data\Textures`
    constexpr std::string_view ICONS_FOLDER = "ModsConfigFO4VR\\";

    // every icon is 80 px tall with its button in the middle, and is drawn at this part of its size, 40 px, inside the
    // 48 px line with room above and below, so a thumbstick does not touch the frame: every button at one scale
    constexpr float ICON_SCALE = 0.5f;
    constexpr float ICON_HEIGHT = 80.0f;

    // the width of an icon the game does not tell the size of, as the framework draws one
    constexpr float ICON_WIDTH = 60.0f;

    /**
     * The controller a hand of a binding is: the primary hand is the right one, unless the player is left-handed. Any
     * hand is drawn as the primary hand, as the framework draws it.
     */
    input::Hand controllerOf(const input::Hand hand, const bool leftHanded)
    {
        switch (hand) {
        case input::Hand::Primary:
        case input::Hand::Any:
            return leftHanded ? input::Hand::Left : input::Hand::Right;
        case input::Hand::Offhand:
            return leftHanded ? input::Hand::Right : input::Hand::Left;
        default:
            return hand;
        }
    }

    /**
     * A binding with its hands as the controllers they are, by the player's handedness: the framework then draws its
     * icons with no call to the game, which tells the handedness only while it runs. A modifier on the binding's own
     * hand names that controller.
     */
    input::InputBinding onControllers(const input::InputBinding& binding, const bool leftHanded)
    {
        auto resolved = binding;
        resolved.hand = controllerOf(binding.hand, leftHanded);
        if (resolved.modifier) {
            resolved.modifier->hand = controllerOf(binding.modifier->hand.value_or(binding.hand), leftHanded);
        }
        return resolved;
    }

    /**
     * The binding a value of a binding setting is, in the setting's form. None for a value that is no binding.
     */
    std::optional<input::InputBinding> bindingOf(const model::Setting& setting, const model::Value& value)
    {
        const auto* text = std::get_if<std::string>(&value);
        if (!text) {
            return std::nullopt;
        }
        auto binding = model::parseBinding(*text, setting.tableForm);
        return binding ? std::optional(std::move(*binding)) : std::nullopt;
    }

    /**
     * The width an icon is drawn at: its own, at a part of its size.
     */
    float iconWidth(const std::string& icon, const float scale, const ui::ImageDrawer& drawer)
    {
        const auto size = drawer.textureSize ? drawer.textureSize(icon) : std::nullopt;
        return (size && size->y > 0.0f ? size->x * ICON_HEIGHT / size->y : ICON_WIDTH) * scale;
    }
}

namespace mods_config::ui
{
    /**
     * Whether a hand of a binding is the right controller: the primary hand is, unless the player is left-handed.
     */
    bool onRightController(const input::Hand hand, const bool leftHanded)
    {
        return controllerOf(hand, leftHanded) == input::Hand::Right;
    }

    /**
     * The icons of a binding, by their paths under the game's `Data\Textures`, as the framework draws its prompt: its
     * button, with how it is worked, on the controller of its hand, and a chord's modifier after it. None for what has
     * no icon: the system button, a binding that is off, and every binding on flat, which has no controllers' icons.
     */
    std::vector<std::string> bindingIcons(const input::InputBinding& binding, const bool leftHanded)
    {
#ifndef ENABLE_FALLOUT_VR
        (void)binding;
        (void)leftHanded;
        return {};
#else
        auto icons = vrui::bindingIconPaths(onControllers(binding, leftHanded));
        for (auto& icon : icons) {
            icon.insert(0, ICONS_FOLDER);
        }
        return icons;
#endif
    }

    /**
     * A value of a binding as the help line names it: its sentence. Empty for a value that is no binding.
     */
    std::string bindingValueName(const model::Setting& setting, const model::Value& value, const bool leftHanded)
    {
        const auto binding = bindingOf(setting, value);
        return binding ? bindingSentence(*binding, leftHanded) : std::string();
    }

    /**
     * The icons of a binding from a left edge, around a middle, at a part of their size, tinted with a color: a chord's
     * two with a plus between them. Nothing for a binding with no icon. Returns their right edge, which is the left
     * edge where nothing is drawn.
     */
    float drawBindingIcons(const input::InputBinding& binding, const float left, const float middle, const float scale, const ImU32 color, const bool leftHanded,
        const ImageDrawer& drawer)
    {
        const auto icons = bindingIcons(binding, leftHanded);
        if (icons.empty() || !drawer.drawIcon) {
            return left;
        }
        float right = left;
        const float iconHeight = ICON_HEIGHT * scale;
        const float iconTop = middle - iconHeight * 0.5f;
        for (std::size_t i = 0; i < icons.size(); ++i) {
            if (i > 0) {
                controls::drawText(right + look().space1, right + look().space8, middle - look().controlHeight * 0.5f, look().controlHeight, color, "+");
                right += look().space1 * 2.0f + controls::textWidth("+");
            }
            const float width = iconWidth(icons[i], scale, drawer);
            drawer.drawIcon(icons[i], ImVec2(right, iconTop), ImVec2(right + width, iconTop + iconHeight), ImGui::GetColorU32(color));
            right += width;
        }
        return right;
    }

    /**
     * A binding that ends at the right, in a frame as wide as a dropdown's: its icons and its sentence in the color of
     * its value's look, the icons tinted as the text is, and the down arrow, as a press opens its editor, with the outline
     * in the full color while it is open. A value that is no binding is its text, as the file has it, in the frame of an
     * invalid value. One that is off is `None`, and one with no value has an empty frame. Returns its left edge.
     */
    float drawBinding(const model::Setting& setting, const float right, const float top, const std::string* value, const ValueLook look, const bool open, const bool leftHanded,
        const ImageDrawer& drawer)
    {
        const auto box = controls::controlBox(right - dropdownWidth(), top, dropdownWidth());
        const float arrowLeft = box.Max.x - ui::look().space4 - controls::ARROW_SIZE;
        const auto color = valueColor(look);
        controls::drawFrame(box, toneOf(look));
        if (open) {
            controls::drawOutline(box.Min, box.Max, colors().accent);
        }

        float textLeft = box.Min.x + ui::look().space4;
        std::string text;
        if (value) {
            const auto binding = bindingOf(setting, *value);
            text = binding ? bindingSentence(*binding, leftHanded) : *value;
            if (binding) {
                const float iconsRight = drawBindingIcons(*binding, box.Min.x + ui::look().space3, box.GetCenter().y, ICON_SCALE, color, leftHanded, drawer);
                if (iconsRight > box.Min.x + ui::look().space3) {
                    textLeft = iconsRight + ui::look().space2;
                }
            }
        }
        controls::drawText(textLeft, arrowLeft - ui::look().space2, top, ui::look().controlHeight, color, text);
        controls::drawControlArrow(ImVec2(arrowLeft + controls::ARROW_SIZE * 0.5f, box.GetCenter().y), controls::Arrow::Down);
        return box.Min.x;
    }
}
