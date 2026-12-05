#include "BindingEditor.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <span>
#include <string_view>
#include <vector>

#include "Bindings.h"
#include "Choices.h"
#include "Drawing.h"
#include "MenuControls.h"
#include "Sliders.h"
#include "Theme.h"
#include "core/common/CommonUtils.h"
#include "core/common/Texts.h"
#include "model/InputBindings.h"
#include "model/TextStates.h"

namespace
{
    using namespace mods_config;
    using Part = ui::BindingEditor::Part;

    // The sizes of the editor that are not tokens of the design system, in the panel's pixels: the editor, with the line
    // of Direction and without it, the label and the control of a part, the strip of the binding with its icons, the
    // track of the slider of its time, and the buttons of its footer
    constexpr float EDITOR_WIDTH = 717.0f;
    constexpr float EDITOR_HEIGHT = 458.0f;
    constexpr float LABEL_WIDTH = 96.0f;
    constexpr float PART_WIDTH = 226.0f;
    constexpr float STRIP_HEIGHT = 64.0f;
    constexpr float STRIP_ICON_SCALE = 0.7f;
    constexpr float SLIDER_TRACK_WIDTH = 114.0f;
    constexpr float CANCEL_WIDTH = 120.0f;
    constexpr float DONE_WIDTH = 160.0f;

    /**
     * The editor without the line of Direction: a row's pitch less.
     */
    float editorHeightNoDirection()
    {
        return EDITOR_HEIGHT - (ui::look().controlHeight + ui::look().space2);
    }

    /**
     * The line of a part: its label and its control.
     */
    float partLineWidth()
    {
        return LABEL_WIDTH + ui::look().space2 + PART_WIDTH;
    }

    // the fill and the grab of the slider, as a setting's slider has them
    constexpr float FILL_HEIGHT = 8.0f;
    constexpr float GRAB_HEIGHT = 40.0f;

    // a time runs to 3 s in steps of 0.05 s, and a threshold from 0.10 to 1.00 in steps of 0.05
    constexpr float MOST_DURATION = 3.0f;
    constexpr float LEAST_THRESHOLD = 0.1f;
    constexpr float MOST_THRESHOLD = 1.0f;
    constexpr float SLIDER_STEP = 0.05f;

    /**
     * A choice of a part of a binding: what it sets, and the keys of its text and of what the help line says of it.
     */
    template <typename T>
    struct Choice
    {
        T value;
        std::string_view text;
        std::string_view help;
    };

    constexpr std::array HANDS{
        Choice<input::Hand>{ input::Hand::Primary, "bindingEditor.hand.primary", "bindingEditor.hand.primary.help" },
        Choice<input::Hand>{ input::Hand::Offhand, "bindingEditor.hand.offhand", "bindingEditor.hand.offhand.help" },
        Choice<input::Hand>{ input::Hand::Right, "bindingEditor.hand.right", "bindingEditor.hand.right.help" },
        Choice<input::Hand>{ input::Hand::Left, "bindingEditor.hand.left", "bindingEditor.hand.left.help" },
        Choice<input::Hand>{ input::Hand::Any, "bindingEditor.hand.any", "bindingEditor.hand.any.help" },
    };

    constexpr std::array TYPES{
        Choice<input::ActivationType>{ input::ActivationType::Tap, "bindingEditor.how.tap", "bindingEditor.how.tap.help" },
        Choice<input::ActivationType>{ input::ActivationType::Press, "bindingEditor.how.press", "bindingEditor.how.press.help" },
        Choice<input::ActivationType>{ input::ActivationType::Release, "bindingEditor.how.release", "bindingEditor.how.release.help" },
        Choice<input::ActivationType>{ input::ActivationType::LongPress, "bindingEditor.how.longPress", "bindingEditor.how.longPress.help" },
        Choice<input::ActivationType>{ input::ActivationType::DoublePress, "bindingEditor.how.doublePress", "bindingEditor.how.doublePress.help" },
        Choice<input::ActivationType>{ input::ActivationType::HoldDown, "bindingEditor.how.hold", "bindingEditor.how.hold.help" },
        Choice<input::ActivationType>{ input::ActivationType::Touch, "bindingEditor.how.touch", "bindingEditor.how.touch.help" },
        Choice<input::ActivationType>{ input::ActivationType::AxisDirection, "bindingEditor.how.push", "bindingEditor.how.push.help" },
    };

    /**
     * A button of a binding, with the keys of what the right controller and the left one print on it, of the button in
     * a sentence on each, and of its help.
     */
    struct ButtonChoice
    {
        vr::EVRButtonId button;
        std::string_view right;
        std::string_view left;
        std::string_view rightWords;
        std::string_view leftWords;
        std::string_view help;
    };

    constexpr std::array BUTTONS{
        ButtonChoice{ vr::k_EButton_SteamVR_Trigger,
            "bindingEditor.button.trigger",
            "bindingEditor.button.trigger",
            "bindingEditor.button.trigger.words",
            "bindingEditor.button.trigger.words",
            "bindingEditor.button.trigger.help" },
        ButtonChoice{ vr::k_EButton_Grip,
            "bindingEditor.button.grip",
            "bindingEditor.button.grip",
            "bindingEditor.button.grip.words",
            "bindingEditor.button.grip.words",
            "bindingEditor.button.grip.help" },
        ButtonChoice{ vr::k_EButton_A,
            "bindingEditor.button.a",
            "bindingEditor.button.x",
            "bindingEditor.button.a.words",
            "bindingEditor.button.x.words",
            "bindingEditor.button.a.help" },
        ButtonChoice{ vr::k_EButton_ApplicationMenu,
            "bindingEditor.button.b",
            "bindingEditor.button.y",
            "bindingEditor.button.b.words",
            "bindingEditor.button.y.words",
            "bindingEditor.button.b.help" },
        ButtonChoice{ vr::k_EButton_SteamVR_Touchpad,
            "bindingEditor.button.thumbstick",
            "bindingEditor.button.thumbstick",
            "bindingEditor.button.thumbstick.words",
            "bindingEditor.button.thumbstick.words",
            "bindingEditor.button.thumbstick.help" },
        ButtonChoice{ vr::k_EButton_System,
            "bindingEditor.button.system",
            "bindingEditor.button.system",
            "bindingEditor.button.system.words",
            "bindingEditor.button.system.words",
            "bindingEditor.button.system.help" },
    };

    // the buttons that can be held while a binding is pressed: all but the system button, which SteamVR takes
    constexpr std::size_t HOLDING_BUTTONS = 5;

    /**
     * The axis a push of a button moves: the thumbstick's, the trigger's and the grip's. None for a button with no axis.
     */
    std::optional<input::Axis> axisOf(const vr::EVRButtonId button)
    {
        switch (button) {
        case vr::k_EButton_SteamVR_Touchpad:
            return input::Axis::Thumbstick;
        case vr::k_EButton_SteamVR_Trigger:
            return input::Axis::Trigger;
        case vr::k_EButton_Grip:
            return input::Axis::Grip;
        default:
            return std::nullopt;
        }
    }

    /**
     * The button of an axis, as the Button of a push shows it.
     */
    vr::EVRButtonId buttonOf(const input::Axis axis)
    {
        switch (axis) {
        case input::Axis::Trigger:
            return vr::k_EButton_SteamVR_Trigger;
        case input::Axis::Grip:
            return vr::k_EButton_Grip;
        default:
            return vr::k_EButton_SteamVR_Touchpad;
        }
    }

    /**
     * Whether a button can be worked a way: a push is of a button with an axis, and a touch of any but the system
     * button.
     */
    bool hasType(const vr::EVRButtonId button, const input::ActivationType type)
    {
        if (type == input::ActivationType::AxisDirection) {
            return axisOf(button).has_value();
        }
        return type != input::ActivationType::Touch || button != vr::k_EButton_System;
    }

    constexpr std::array DIRECTIONS{
        Choice<input::Direction>{ input::Direction::Up, "bindingEditor.direction.up", "" },
        Choice<input::Direction>{ input::Direction::Down, "bindingEditor.direction.down", "" },
        Choice<input::Direction>{ input::Direction::Left, "bindingEditor.direction.left", "" },
        Choice<input::Direction>{ input::Direction::Right, "bindingEditor.direction.right", "" },
    };

    // the stick moved rather than pushed to a side, which a mod that reads the stick itself binds: shown, not stepped to
    constexpr std::array MOVED_DIRECTIONS{
        Choice<input::Direction>{ input::Direction::Any, "bindingEditor.direction.any", "" },
        Choice<input::Direction>{ input::Direction::UpDown, "bindingEditor.direction.upDown", "" },
        Choice<input::Direction>{ input::Direction::RightLeft, "bindingEditor.direction.leftRight", "" },
    };

    /**
     * The place of a value among choices, and none for a value none of them has.
     */
    template <typename T, std::size_t N>
    std::optional<std::size_t> placeOf(const std::array<Choice<T>, N>& choices, const T value)
    {
        const auto found = std::ranges::find(choices, value, &Choice<T>::value);
        return found != choices.end() ? std::optional(static_cast<std::size_t>(found - choices.begin())) : std::nullopt;
    }

    /**
     * The texts and the helps of choices, as a list of a part has them.
     */
    template <typename T, std::size_t N>
    std::pair<std::vector<std::string>, std::vector<std::string>> listOf(const std::array<Choice<T>, N>& choices)
    {
        std::pair<std::vector<std::string>, std::vector<std::string>> list;
        for (const auto& choice : choices) {
            list.first.push_back(common::text(choice.text));
            list.second.push_back(common::text(choice.help));
        }
        return list;
    }

    /**
     * Whether a type of a binding has a time: how long a long press and a hold are held, the most time between the
     * presses of a double press, and the longest hold a release counts.
     */
    bool hasDuration(const input::ActivationType type)
    {
        return type == input::ActivationType::LongPress || type == input::ActivationType::DoublePress || type == input::ActivationType::HoldDown ||
               type == input::ActivationType::Release;
    }

    /**
     * The time of a type that a binding with no `duration` has, as the framework uses it: 0 for a hold, which fires at
     * once, and for a release, which counts a hold of any time.
     */
    float typeDuration(const input::ActivationType type)
    {
        switch (type) {
        case input::ActivationType::LongPress:
            return 0.6f;
        case input::ActivationType::DoublePress:
            return 0.4f;
        default:
            return 0.0f;
        }
    }

    /**
     * What the help line says of the time of a type.
     */
    std::string durationHelp(const input::ActivationType type)
    {
        switch (type) {
        case input::ActivationType::LongPress:
            return common::text("bindingEditor.duration.longPress.help");
        case input::ActivationType::DoublePress:
            return common::text("bindingEditor.duration.doublePress.help");
        case input::ActivationType::HoldDown:
            return common::text("bindingEditor.duration.hold.help");
        case input::ActivationType::Release:
            return common::text("bindingEditor.duration.release.help");
        default:
            return common::text("bindingEditor.duration.none.help");
        }
    }

    /**
     * The slider of Duration, or of Threshold for a push: its range, the value of the binding's type, which a binding
     * that sets none has, and the binding's value.
     */
    struct TimeSlider
    {
        float typeValue = 0.0f;
        float least = 0.0f;
        float most = 0.0f;
        float current = 0.0f;
    };

    /**
     * The slider of the time of a binding, or of its threshold for a push. A type whose own time is 0 slides from 0, as
     * a release counts a hold of any time.
     */
    TimeSlider timeSliderOf(const input::InputBinding& binding, const bool push)
    {
        const float typeValue = push ? input::InputBinding{}.threshold : typeDuration(binding.type);
        return TimeSlider{ .typeValue = typeValue,
            .least = push               ? LEAST_THRESHOLD
                     : typeValue > 0.0f ? SLIDER_STEP * 2.0f
                                        : 0.0f,
            .most = push ? MOST_THRESHOLD : MOST_DURATION,
            .current = push                      ? binding.threshold
                       : binding.duration > 0.0f ? binding.duration
                                                 : typeValue };
    }

    /**
     * The text of the slider's value: a threshold, or a time in seconds, which is `Any` for a release that counts a hold
     * of any time.
     */
    std::string timeText(const input::ActivationType type, const bool push, const float value)
    {
        if (push) {
            return std::format("{:.2f}", value);
        }
        return type == input::ActivationType::Release && value <= 0.0f ? common::text("bindingEditor.duration.any") : common::formatText("bindingEditor.duration.seconds", value);
    }

    /**
     * What the help line says of the line of the time or the threshold, which tells a value that is the type's own.
     */
    std::string timeHelp(const input::ActivationType type, const bool off, const bool push, const bool isDefault)
    {
        const auto help = off ? common::text("bindingEditor.duration.off.help") : push ? common::text("bindingEditor.threshold.help") : durationHelp(type);
        return isDefault ? common::formatText("bindingEditor.duration.default", help) : help;
    }

    /**
     * Draws the fill and the grab of the slider's track at a fraction of the way between the grab's least and most
     * centres. A grab that is dragged glows.
     */
    void drawTimeGrab(const ImRect& track, const float grabLeast, const float grabMost, const float fraction, const bool dragged)
    {
        const float grab = std::lerp(grabLeast, grabMost, fraction);
        const float middle = track.GetCenter().y;
        auto* drawList = ImGui::GetWindowDrawList();
        const auto color = ImGui::GetColorU32(colors().accent);
        if (grab > grabLeast) {
            drawList->AddRectFilled(ImVec2(grabLeast, middle - FILL_HEIGHT * 0.5f), ImVec2(grab, middle + FILL_HEIGHT * 0.5f), color, look().grabRounding);
        }
        drawList->AddRectFilled(ImVec2(grab - look().grabWidth * 0.5f, middle - GRAB_HEIGHT * 0.5f),
            ImVec2(grab + look().grabWidth * 0.5f, middle + GRAB_HEIGHT * 0.5f),
            dragged ? ImGui::GetColorU32(colors().glow) : color,
            look().grabRounding);
    }

    /**
     * A hand as the config names it, in a sentence: `off hand`, as in `the off hand`.
     */
    std::string handWords(const input::Hand hand)
    {
        switch (hand) {
        case input::Hand::Offhand:
            return common::text("bindingEditor.handWords.offhand");
        case input::Hand::Right:
            return common::text("bindingEditor.handWords.right");
        case input::Hand::Left:
            return common::text("bindingEditor.handWords.left");
        case input::Hand::Any:
            return common::text("bindingEditor.handWords.any");
        default:
            return common::text("bindingEditor.handWords.primary");
        }
    }

    /**
     * The other hand of a binding, in the binding's own terms: the off hand of the primary hand, and the left hand of
     * the right one. Any hand has no other, and its list offers a button held on either hand.
     */
    input::Hand otherHand(const input::Hand hand)
    {
        switch (hand) {
        case input::Hand::Any:
            return input::Hand::Any;
        case input::Hand::Primary:
            return input::Hand::Offhand;
        case input::Hand::Offhand:
            return input::Hand::Primary;
        case input::Hand::Right:
            return input::Hand::Left;
        default:
            return input::Hand::Right;
        }
    }

    /**
     * A button as the controller of a hand prints it, as a choice of a list has it: `X` for the A button of a left
     * controller.
     */
    std::string buttonText(const vr::EVRButtonId button, const input::Hand hand, const bool leftHanded)
    {
        const auto found = std::ranges::find(BUTTONS, button, &ButtonChoice::button);
        if (found == BUTTONS.end()) {
            return common::text("bindingEditor.button");
        }
        return common::text(ui::onRightController(hand, leftHanded) ? found->right : found->left);
    }

    /**
     * A button as the controller of a hand prints it, in a sentence: `the X button`, `the thumbstick`.
     */
    std::string buttonWords(const vr::EVRButtonId button, const input::Hand hand, const bool leftHanded)
    {
        const auto found = std::ranges::find(BUTTONS, button, &ButtonChoice::button);
        if (found == BUTTONS.end()) {
            return common::text("bindingEditor.button.words");
        }
        return common::text(ui::onRightController(hand, leftHanded) ? found->rightWords : found->leftWords);
    }

    /**
     * A choice of the button that is held while the binding is pressed: none, or a button of the same hand or of the
     * other.
     */
    struct Holding
    {
        std::optional<input::InputModifier> modifier;
        std::string text;
        std::string help;
    };

    /**
     * The buttons that can be held while a binding is pressed, as its list has them: nothing, then each button of the
     * same hand and of the other, which is named in the binding's own terms.
     */
    std::vector<Holding> holdingsOf(const input::InputBinding& binding, const bool leftHanded)
    {
        std::vector<Holding> holdings{
            { .modifier = std::nullopt, .text = common::text("bindingEditor.holding.nothing"), .help = common::text("bindingEditor.holding.nothing.help") }
        };
        const auto other = otherHand(binding.hand);
        for (const bool same : { true, false }) {
            const auto hand = same ? binding.hand : other;
            for (std::size_t place = 0; place < HOLDING_BUTTONS; ++place) {
                const auto button = BUTTONS[place].button;
                const auto text = buttonText(button, hand, leftHanded);
                const auto handText = same ? common::text("bindingEditor.handWords.same") : handWords(other);
                holdings.push_back({ .modifier = input::InputModifier{ .button = button, .hand = same ? std::nullopt : std::optional(other) },
                    .text = common::formatText("bindingEditor.holding.choice", text, handText),
                    .help = common::formatText("bindingEditor.holding.choice.help", text, handText) });
            }
        }
        return holdings;
    }

    /**
     * The place of a binding's modifier among the holdings of its list: one on the binding's own hand is of the same
     * hand. None for one of another hand than the other.
     */
    std::optional<std::size_t> holdingOf(const input::InputBinding& binding, const std::vector<Holding>& holdings)
    {
        if (!binding.modifier) {
            return 0;
        }
        const auto hand = binding.modifier->hand.value_or(binding.hand);
        for (std::size_t place = 1; place < holdings.size(); ++place) {
            const auto& modifier = *holdings[place].modifier;
            if (modifier.button == binding.modifier->button && modifier.hand.value_or(binding.hand) == hand) {
                return place;
            }
        }
        return std::nullopt;
    }

    // the most lines of a label: Suppress from the game takes three
    constexpr int LABEL_MAX_LINES = 3;

    /**
     * The label of a part, in the detail size and the muted color, in its room before the part's control, on more lines
     * where it needs them.
     */
    void drawLabel(const std::string_view text, const ImVec2& at)
    {
        ImGui::PushFont(nullptr, look().detailFontSize);
        const controls::TextPiece piece{ .text = text, .color = ImGui::GetColorU32(colors().muted) };
        const int lines = (std::min)(controls::countTextLines(std::span(&piece, 1), LABEL_WIDTH), LABEL_MAX_LINES);
        const float height = static_cast<float>(lines) * ImGui::GetFontSize();
        controls::drawTextPieces(std::span(&piece, 1), ImVec2(at.x, at.y + std::floor((look().controlHeight - height) * 0.5f)), LABEL_WIDTH, LABEL_MAX_LINES);
        ImGui::PopFont();
    }

    /**
     * The box of a part's control, of a width, after the label of the part at a place.
     */
    ImRect partControl(const ImVec2& at, const float width)
    {
        return controls::controlBox(at.x + LABEL_WIDTH + look().space2, at.y, width);
    }

    /**
     * The control of a part that is a dropdown, in its box: the text of its choice and the down arrow, with the outline in
     * the full color while the ray is on it or its list is open. Returns whether it was pressed.
     */
    bool dropdownPart(const ImRect& box, const std::string_view text, const bool open)
    {
        ImGui::SetCursorScreenPos(box.Min);
        const bool pressed = ImGui::InvisibleButton("box", box.GetSize());
        const bool pointed = ImGui::IsItemHovered();
        controls::drawFrame(box);
        if (pointed || open) {
            controls::drawOutline(box.Min, box.Max, colors().accent);
        }
        const float arrowLeft = box.Max.x - look().space4 - controls::ARROW_SIZE;
        controls::drawText(box.Min.x + look().space4, arrowLeft - look().space2, box.Min.y, look().controlHeight, colors().accent, text);
        controls::drawControlArrow(ImVec2(arrowLeft + controls::ARROW_SIZE * 0.5f, box.GetCenter().y), controls::Arrow::Down);
        return pressed;
    }

    /**
     * A button of the stepper of a part, with its arrow. One that goes nowhere is disabled. Returns whether it was
     * pressed.
     */
    bool stepButton(const char* id, const ImRect& box, const controls::Arrow arrow, const bool enabled)
    {
        ImGui::BeginDisabled(!enabled);
        ImGui::SetCursorScreenPos(box.Min);
        const bool pressed = ImGui::InvisibleButton(id, box.GetSize());
        controls::drawButtonFrame(box, enabled && ImGui::IsItemHovered(), enabled && ImGui::IsItemActive());
        controls::drawControlArrow(box.GetCenter(), arrow);
        ImGui::EndDisabled();
        return pressed;
    }

    /**
     * A binding with its button, worked as its type: the axis of a push is its button's, and a pull of the trigger or the
     * grip is its axis pushed right, as the framework reads the pull of an axis on its x. A type changes its time to the
     * type's own. The button can be worked as the type.
     */
    input::InputBinding withButton(input::InputBinding binding, const vr::EVRButtonId button, const input::ActivationType type)
    {
        if (binding.type != type) {
            binding.duration = 0.0f;
        }
        binding.type = type;
        binding.button = button;
        if (const auto axis = axisOf(button); axis && type == input::ActivationType::AxisDirection) {
            binding.axis = *axis;
            if (*axis != input::Axis::Thumbstick) {
                binding.direction = input::Direction::Right;
            }
        }
        return binding;
    }

    /**
     * Whether a binding can be worked a way with a button: the button has it, and the setting takes it.
     */
    bool fits(const vr::EVRButtonId button, const input::ActivationType type, const model::ValueOptions& options)
    {
        return hasType(button, type) && model::takesType(options, type);
    }

    /**
     * The way a button is worked when a binding comes to it with a way that does not fit it: a tap where the setting
     * takes one, as every button has it, or the first way of the list that fits. A tap for a button none fits.
     */
    input::ActivationType fittingType(const vr::EVRButtonId button, const model::ValueOptions& options)
    {
        if (fits(button, input::ActivationType::Tap, options)) {
            return input::ActivationType::Tap;
        }
        const auto first = std::ranges::find_if(TYPES, [&](const auto& type) {
            return fits(button, type.value, options);
        });
        return first != TYPES.end() ? first->value : input::ActivationType::Tap;
    }
}

namespace mods_config::ui
{
    /**
     * The editor of a binding as one frame draws it: its setting and store, where its parts are, where the ray is, and
     * what the frame tells. Whether the binding is off, a push, and a push of the thumbstick is as the frame starts.
     */
    struct BindingEditor::Frame
    {
        const model::Setting& setting;
        model::Store& store;
        const bool leftHanded;
        const ImageDrawer& drawer;
        BindingEdited& edited;

        // the binding is off, is a push, and is a push of the thumbstick, which has the line of Direction
        const bool off;
        const bool push;
        const bool sided;

        // the content's left and right, the top of the header, the strip of the binding under it, and the parts under that
        const float contentLeft;
        const float contentRight;
        const float headerTop;
        const ImRect strip;
        const float partsTop;

        // the ray is on the editor, and not on a list over it, and where it is
        const bool hovered;
        const ImVec2 mouse;

        // a part changed the binding, which is set in the store once every part is drawn
        bool changed = false;

        /**
         * Tells the help line of the part or the option the ray is on: its name and its help.
         */
        void point(const std::string_view name, std::string help)
        {
            edited.pointed = PointedRow{ .text = std::string(name), .help = std::move(help) };
        }

        /**
         * Where a part is: in the left or the right column, on a line of it.
         */
        ImVec2 partAt(const bool second, const int line) const
        {
            return ImVec2(second ? contentRight - partLineWidth() : contentLeft, partsTop + static_cast<float>(line) * (look().controlHeight + look().space2));
        }

        /**
         * Whether the ray is on the line of a part, its label or its control.
         */
        bool pointedAt(const ImVec2& at) const
        {
            return hovered && ImRect(at, ImVec2(at.x + partLineWidth(), at.y + look().controlHeight)).Contains(mouse);
        }
    };

    /**
     * Opens the editor of a binding with a press on its row, and draws it while it is open, with the parts of the
     * binding the row had: one that is no binding starts from its default. The editor is a popup in the page, under the
     * row, or over it where the page has no room under it, or as near as it fits: never over the title bar and the
     * footer.
     * The button is picked before how it is worked, which offers the ways the button has, and None, of the hand, turns the
     * binding off. A part that the binding's type does not have is disabled and keeps its place, and its help says why,
     * but for Direction, which is there for a push of the thumbstick alone: the editor has its line then, and is shorter
     * without it. A dropdown opens its list over the editor, and
     * an option of it the ray is on tells its help. Each change sets the binding in the store as it is made, a time or a
     * threshold as its slider is let go, and each step of the thumbstick on it.
     * Returns the part or the option the ray is on, for the help line, and whether a press did something.
     */
    BindingEdited BindingEditor::edit(const model::Setting& setting, model::Store& store, const ImRect& row, const bool pressed, const bool leftHanded, const ImageDrawer& drawer)
    {
        BindingEdited edited;
        const auto id = ImGui::GetID("binding");
        if (pressed) {
            open(setting, store);
            ImGui::OpenPopupEx(id);
            edited.pulse = true;
        }
        if (_open != &setting) {
            return edited;
        }
        if (!ImGui::IsPopupOpen(id, ImGuiPopupFlags_None)) {
            // a press beside it closed it, which keeps the binding
            _open = nullptr;
            return edited;
        }
        _openSeen = true;

        // the line of Direction is there for a push of the thumbstick alone, and the editor is as high as its lines: a
        // change of the binding in this frame shows it in the next
        const bool sided = _binding.type == input::ActivationType::AxisDirection && _binding.axis == input::Axis::Thumbstick;
        const float height = sided ? EDITOR_HEIGHT : editorHeightNoDirection();
        if (!controls::beginRowPopup(id, row, EDITOR_WIDTH, height)) {
            return edited;
        }
        if (backClosed(setting, store)) {
            return edited;
        }

        Frame frame = frameOf(setting, store, leftHanded, drawer, edited, sided);
        editParts(frame);
        if (frame.changed) {
            apply(setting, store);
            edited.pulse = true;
        }
        drawHeader(frame);
        drawFooter(frame);
        ImGui::EndPopup();
        return edited;
    }

    /**
     * Opens the editor of a binding with the parts its row has in the store, or its default for one that is no binding,
     * and keeps the value to give back. The editor starts with no list open and no slider dragged.
     */
    void BindingEditor::open(const model::Setting& setting, model::Store& store)
    {
        const auto stored = store.value(setting);
        const auto* text = std::get_if<std::string>(&stored.value);
        _before = text ? *text : std::string();
        _binding = model::bindingOrDefault(setting, _before);
        _typeOn = _binding.isEnabled() ? _binding.type : input::ActivationType::Tap;
        _open = &setting;
        _list = Part::None;
        _cancel = false;
        _dragged.reset();
    }

    /**
     * Does what Back asked in the frame before, inside the editor's popup: gives back the binding the row had as the
     * editor opened and closes the editor. A list over it is the framework's, which Back closes first. Returns true when
     * it closed the editor, and its popup is ended then.
     */
    bool BindingEditor::backClosed(const model::Setting& setting, model::Store& store)
    {
        if (_cancel) {
            store.set(setting, _before);
            ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
            _open = nullptr;
            _cancel = false;
            return true;
        }
        return false;
    }

    /**
     * The frame of the editor whose popup is begun: where its header, strip and parts are in the popup, where the ray
     * is, and the binding as the frame starts.
     */
    BindingEditor::Frame BindingEditor::frameOf(const model::Setting& setting, model::Store& store, const bool leftHanded, const ImageDrawer& drawer, BindingEdited& edited,
        const bool sided) const
    {
        const auto origin = ImGui::GetWindowPos();
        const float headerTop = origin.y + look().space4;
        const float stripTop = headerTop + look().controlHeight + look().space3;
        const ImRect strip(origin.x + look().space4, stripTop, origin.x + EDITOR_WIDTH - look().space4, stripTop + STRIP_HEIGHT);
        return Frame{ .setting = setting,
            .store = store,
            .leftHanded = leftHanded,
            .drawer = drawer,
            .edited = edited,
            .off = !_binding.isEnabled(),
            .push = _binding.type == input::ActivationType::AxisDirection,
            .sided = sided,
            .contentLeft = strip.Min.x,
            .contentRight = strip.Max.x,
            .headerTop = headerTop,
            .strip = strip,
            .partsTop = strip.Max.y + look().space3,
            .hovered = ImGui::IsWindowHovered(),
            .mouse = ImGui::GetIO().MousePos,
            .changed = false };
    }

    /**
     * Draws the parts of the binding, in the order a change of one sets the next: the hand, then the button, which a
     * push moves the axis of, then how it is worked, and the parts a binding of that way has. Direction is there for a
     * push of the thumbstick alone, and Suppress for a setting that offers it.
     */
    void BindingEditor::editParts(Frame& frame)
    {
        editHand(frame);
        // the button as the hand left it, which a push moves the axis of
        const auto bound = frame.push ? buttonOf(_binding.axis) : _binding.button;
        editButton(frame, bound);
        editHow(frame, bound);
        if (frame.sided) {
            editDirection(frame);
        }
        editTime(frame);
        editHolding(frame);
        if (frame.setting.valueOptions.suppress) {
            editSuppress(frame);
        }
    }

    /**
     * A part that is a dropdown: its label and its control at a place, and its list over the editor while it is open, of
     * options with their texts and helps. The help line has the option the ray is on, or else the part with its help.
     * Returns the option that was picked.
     */
    std::optional<std::size_t> BindingEditor::dropdown(Frame& frame, const Part part, const std::string_view name, const ImVec2& at, const std::string_view text,
        const bool enabled, const std::vector<std::string>& texts, const std::vector<std::string>& helps, const std::optional<std::size_t> chosen, std::string help)
    {
        ImGui::PushID(static_cast<int>(part));
        const auto box = partControl(at, PART_WIDTH);
        const auto listId = ImGui::GetID("list");
        ImGui::BeginDisabled(!enabled);
        drawLabel(name, at);
        if (dropdownPart(box, text, _list == part)) {
            ImGui::OpenPopupEx(listId);
            _list = part;
            frame.edited.pulse = true;
        }
        ImGui::EndDisabled();
        std::vector<std::string_view> views(texts.begin(), texts.end());
        const auto drawn = controls::drawList(listId, box, views, chosen);
        if (_list == part && !ImGui::IsPopupOpen(listId, ImGuiPopupFlags_None)) {
            _list = Part::None;
        }
        ImGui::PopID();
        if (drawn.pointed) {
            frame.point(texts[*drawn.pointed], helps[*drawn.pointed]);
        } else if (frame.pointedAt(at)) {
            frame.point(name, std::move(help));
        }
        return drawn.picked;
    }

    /**
     * The hand, or None for a binding that is off, which comes first: a hand picked after None turns the binding on again,
     * worked as it was before where its button fits that, or else in a way that fits.
     * The lists offer the parts of the binding its setting takes alone, and a part the file has that the setting does not
     * take is shown as it is, which makes the value invalid.
     */
    void BindingEditor::editHand(Frame& frame)
    {
        const auto& taken = frame.setting.valueOptions;
        std::vector<input::Hand> hands;
        std::vector<std::string> texts{ common::text("bindingEditor.hand.none") };
        std::vector<std::string> helps{ common::text("bindingEditor.hand.none.help") };
        std::optional<std::size_t> chosen = frame.off ? std::optional<std::size_t>(0) : std::nullopt;
        for (const auto& hand : HANDS) {
            if (!model::takesHand(taken, hand.value)) {
                continue;
            }
            if (!frame.off && hand.value == _binding.hand) {
                chosen = texts.size();
            }
            hands.push_back(hand.value);
            texts.push_back(common::text(hand.text));
            helps.push_back(common::text(hand.help));
        }
        const auto own = placeOf(HANDS, _binding.hand);
        const auto text = chosen ? texts[*chosen] : own ? common::text(HANDS[*own].text) : std::string();
        const auto help = common::text("bindingEditor.hand.help");
        if (const auto picked = dropdown(frame, Part::Hand, common::text("bindingEditor.hand"), frame.partAt(false, 0), text, true, texts, helps, chosen, help)) {
            const auto bound = model::boundButton(_binding);
            if (*picked == 0) {
                if (!frame.off) {
                    _typeOn = _binding.type;
                }
                _binding = withButton(_binding, bound, input::ActivationType::Disabled);
            } else {
                _binding.hand = hands[*picked - 1];
                if (frame.off) {
                    _binding = withButton(_binding, bound, fits(bound, _typeOn, taken) ? _typeOn : fittingType(bound, taken));
                }
            }
            frame.changed = true;
        }
    }

    /**
     * The button the binding has, which a push moves the axis of: one with no way the setting takes is not offered, and
     * one the binding's way does not fit is worked in a way that does.
     */
    void BindingEditor::editButton(Frame& frame, const vr::EVRButtonId bound)
    {
        const auto& taken = frame.setting.valueOptions;
        std::vector<vr::EVRButtonId> buttons;
        std::vector<std::string> texts;
        std::vector<std::string> helps;
        std::optional<std::size_t> chosen;
        for (const auto& choice : BUTTONS) {
            const bool worked = std::ranges::any_of(TYPES, [&](const auto& type) {
                return fits(choice.button, type.value, taken);
            });
            if (!model::takesButton(taken, choice.button) || !worked) {
                continue;
            }
            if (choice.button == bound) {
                chosen = buttons.size();
            }
            buttons.push_back(choice.button);
            texts.emplace_back(buttonText(choice.button, _binding.hand, frame.leftHanded));
            helps.push_back(common::text(choice.help));
        }
        const auto help = frame.off ? common::text("bindingEditor.button.off.help") : common::text("bindingEditor.button.help");
        const auto text = chosen ? texts[*chosen] : buttonText(bound, _binding.hand, frame.leftHanded);
        if (const auto picked = dropdown(frame, Part::Button, common::text("bindingEditor.button"), frame.partAt(false, 1), text, !frame.off, texts, helps, chosen, help)) {
            const auto next = buttons[*picked];
            _binding = withButton(_binding, next, fits(next, _binding.type, taken) || frame.off ? _binding.type : fittingType(next, taken));
            frame.changed = true;
        }
    }

    /**
     * How the button is worked: the ways it has that the setting takes, of which a push of the trigger or the grip is a
     * pull.
     */
    void BindingEditor::editHow(Frame& frame, const vr::EVRButtonId bound)
    {
        const auto& taken = frame.setting.valueOptions;
        const bool pulled = axisOf(bound).value_or(input::Axis::Thumbstick) != input::Axis::Thumbstick;
        std::vector<input::ActivationType> types;
        std::vector<std::string> texts;
        std::vector<std::string> helps;
        std::optional<std::size_t> chosen;
        for (const auto& type : TYPES) {
            if (!fits(bound, type.value, taken)) {
                continue;
            }
            if (type.value == _binding.type) {
                chosen = types.size();
            }
            types.push_back(type.value);
            const bool pull = pulled && type.value == input::ActivationType::AxisDirection;
            texts.push_back(common::text(pull ? "bindingEditor.how.pull" : type.text));
            helps.push_back(common::text(pull ? "bindingEditor.how.pull.help" : type.help));
        }
        const auto own = placeOf(TYPES, _binding.type);
        const auto text = chosen ? texts[*chosen] : own && !frame.off ? common::text(TYPES[*own].text) : std::string();
        const auto help = frame.off ? common::text("bindingEditor.how.off.help") : common::text("bindingEditor.how.help");
        if (const auto picked = dropdown(frame, Part::How, common::text("bindingEditor.how"), frame.partAt(false, 2), text, !frame.off, texts, helps, chosen, help)) {
            _binding = withButton(_binding, bound, types[*picked]);
            frame.changed = true;
        }
    }

    /**
     * The side of a push of the thumbstick, a stepper of the four sides. A stick moved, rather than pushed to a side, is
     * shown as it is, with no side to step to.
     */
    void BindingEditor::editDirection(Frame& frame)
    {
        const auto at = frame.partAt(false, 3);
        const auto box = partControl(at, PART_WIDTH);
        const auto previous = controls::controlBox(box.Min.x, at.y, look().controlHeight);
        const auto next = controls::controlBox(box.Max.x - look().controlHeight, at.y, look().controlHeight);
        const ImRect side(previous.Max.x + look().space2, at.y, next.Min.x - look().space2, at.y + look().controlHeight);
        const auto place = placeOf(DIRECTIONS, _binding.direction);
        const auto moved = placeOf(MOVED_DIRECTIONS, _binding.direction);
        ImGui::PushID("direction");
        drawLabel(common::text("bindingEditor.direction"), at);
        if (stepButton("previous", previous, controls::Arrow::Left, place && *place > 0)) {
            _binding.direction = DIRECTIONS[*place - 1].value;
            frame.changed = true;
        }
        controls::drawFrame(side);
        controls::drawTextIn(side, common::text(moved ? MOVED_DIRECTIONS[*moved].text : DIRECTIONS[place.value_or(0)].text), colors().accent, 0.5f);
        if (stepButton("next", next, controls::Arrow::Right, place && *place + 1 < DIRECTIONS.size())) {
            _binding.direction = DIRECTIONS[*place + 1].value;
            frame.changed = true;
        }
        ImGui::PopID();
        if (frame.pointedAt(at)) {
            frame.point(common::text("bindingEditor.direction"), common::text(moved ? "bindingEditor.direction.moved.help" : "bindingEditor.direction.help"));
        }
    }

    /**
     * The time of a type that has one, or the threshold of a push: a slider whose value is set as the trigger lets it go,
     * and at each step of the thumbstick while the ray is on its line. The type's own time writes no key.
     */
    void BindingEditor::editTime(Frame& frame)
    {
        const auto at = frame.partAt(true, 0);
        const bool push = frame.push;
        const bool enabled = hasDuration(_binding.type) || push;
        const auto [typeValue, least, most, current] = timeSliderOf(_binding, push);
        const auto track = partControl(at, SLIDER_TRACK_WIDTH);
        const auto valueBox = controls::controlBox(track.Max.x + look().space2, at.y, PART_WIDTH - SLIDER_TRACK_WIDTH - look().space2);
        const float grabLeast = track.Min.x + look().frameBorderSize + look().grabWidth * 0.5f;
        const float grabMost = track.Max.x - look().frameBorderSize - look().grabWidth * 0.5f;
        const auto name = common::text(push ? "bindingEditor.threshold" : "bindingEditor.duration");

        ImGui::PushID("slider");
        ImGui::BeginDisabled(!enabled);
        drawLabel(name, at);
        ImGui::SetCursorScreenPos(track.Min);
        ImGui::InvisibleButton("track", track.GetSize());
        if (enabled && ImGui::IsItemActive()) {
            const float fraction = std::clamp((frame.mouse.x - grabLeast) / (grabMost - grabLeast), 0.0f, 1.0f);
            _dragged = std::clamp(least + std::round((most - least) * fraction / SLIDER_STEP) * SLIDER_STEP, least, most);
        }
        const auto setValue = [&](const float value) {
            if (push) {
                _binding.threshold = value;
            } else {
                _binding.duration = common::fEqual(value, typeValue) ? 0.0f : value;
            }
            frame.changed = true;
            frame.edited.pulse = true;
        };
        if (ImGui::IsItemDeactivated() && _dragged) {
            setValue(*_dragged);
            _dragged.reset();
        }
        // the thumbstick steps it, and not while its value is typed
        const bool typing = controls::get().isTextEdited(ImGui::GetID("typed"));
        const auto stepped = stepTime(least, most, current, ImVec2(track.Max.x, at.y), enabled && !_dragged && !typing && frame.pointedAt(at));
        if (stepped) {
            setValue(*stepped);
        }
        const auto typed = editValueBox(valueBox, std::format("{:.2f}", current), 2, least, most, enabled);
        if (typed.value && common::fNotEqual(*typed.value, current)) {
            setValue(*typed.value);
        }
        frame.edited.pulse = frame.edited.pulse || typed.pulse;
        const float shownValue = _dragged.value_or(typed.value.value_or(stepped.value_or(current)));
        controls::drawFrame(track);
        if (enabled) {
            drawTimeGrab(track, grabLeast, grabMost, std::clamp((shownValue - least) / (most - least), 0.0f, 1.0f), _dragged.has_value());
            drawValueBox(valueBox, timeText(_binding.type, push, shownValue), typed);
        } else {
            controls::drawFrame(valueBox);
        }
        ImGui::EndDisabled();
        ImGui::PopID();
        if (frame.pointedAt(at)) {
            const auto help = timeHelp(_binding.type, frame.off, push, enabled && common::fEqual(shownValue, typeValue));
            frame.point(name, typed.pointed ? std::format("{} {}", help, common::text(TYPE_VALUE_HELP)) : help);
        }
    }

    /**
     * The step of the thumbstick on the time's slider while the ray is on its line, as it steps a setting's slider of
     * the same range, whose end is at a place. Returns the value it stepped to, and none while it steps nothing.
     */
    std::optional<float> BindingEditor::stepTime(const float least, const float most, const float current, const ImVec2& end, const bool pointed)
    {
        _stepped.valueOptions = model::ValueOptions{ .min = least, .max = most, .step = SLIDER_STEP };
        const auto stepped = controls::sliderEdit(sliderId(_stepped), end.x, end.y, controls::SliderRow{ .pointed = pointed }, current, sliderRange(_stepped));
        return stepped.write ? std::optional(stepped.value) : std::nullopt;
    }

    /**
     * The button held while the binding is pressed: nothing, or a button of the same hand or of the other. A modifier of
     * a hand that is neither is shown as it is.
     */
    void BindingEditor::editHolding(Frame& frame)
    {
        const auto holdings = holdingsOf(_binding, frame.leftHanded);
        std::vector<std::string> texts;
        std::vector<std::string> helps;
        for (const auto& holding : holdings) {
            texts.push_back(holding.text);
            helps.push_back(holding.help);
        }
        const auto chosen = holdingOf(_binding, holdings);
        std::string text;
        if (chosen) {
            text = texts[*chosen];
        } else {
            text = common::formatText("bindingEditor.holding.choice",
                buttonText(_binding.modifier->button, *_binding.modifier->hand, frame.leftHanded),
                handWords(*_binding.modifier->hand));
        }
        std::string help = common::text("bindingEditor.holding.off.help");
        if (!frame.off && _binding.modifier) {
            const auto hand = _binding.modifier->hand.value_or(_binding.hand);
            help = common::formatText("bindingEditor.holding.button.help",
                buttonWords(_binding.modifier->button, hand, frame.leftHanded),
                _binding.modifier->hand ? handWords(hand) : common::text("bindingEditor.handWords.same"));
        } else if (!frame.off) {
            help = common::text("bindingEditor.holding.none.help");
        }
        if (const auto picked =
                dropdown(frame, Part::Holding, common::text("bindingEditor.holding"), frame.partAt(true, 1), text, !frame.off, texts, helps, chosen, std::move(help))) {
            _binding.modifier = holdings[*picked].modifier;
            frame.changed = true;
        }
    }

    /**
     * Whether the button is hidden from the game, a switch, for a binding whose setting offers it.
     */
    void BindingEditor::editSuppress(Frame& frame)
    {
        const auto at = frame.partAt(true, 2);
        ImGui::PushID("suppress");
        ImGui::BeginDisabled(frame.off);
        drawLabel(common::text("bindingEditor.suppress"), at);
        const float toggleLeft = at.x + LABEL_WIDTH + look().space2;
        const float toggleRight = toggleLeft + controls::SWITCHER_CELL_WIDTH * 2.0f;
        controls::drawSwitcher(toggleRight, at.y, _binding.suppress, controls::Tone::Normal);
        ImGui::SetCursorScreenPos(ImVec2(toggleLeft, at.y));
        if (ImGui::InvisibleButton("toggle", ImVec2(toggleRight - toggleLeft, look().controlHeight))) {
            const bool on = frame.mouse.x >= (toggleLeft + toggleRight) * 0.5f;
            if (on != _binding.suppress) {
                _binding.suppress = on;
                frame.changed = true;
            }
            frame.edited.pulse = true;
        }
        ImGui::EndDisabled();
        ImGui::PopID();
        if (frame.pointedAt(at)) {
            frame.point(common::text("bindingEditor.suppress"), common::text(frame.off ? "bindingEditor.suppress.off.help" : "bindingEditor.suppress.help"));
        }
    }

    /**
     * The header: the setting's name, and under it the strip of the binding as the parts left it in this frame, its icons
     * and its sentence, in the color of its value's state.
     */
    void BindingEditor::drawHeader(const Frame& frame) const
    {
        const auto stored = frame.store.value(frame.setting);
        const auto color = valueColor(stored.invalid ? ValueLook::Invalid : frame.store.isDirty(frame.setting) ? ValueLook::Pending : ValueLook::Saved);
        controls::drawText(frame.contentLeft,
            frame.contentRight,
            frame.headerTop,
            look().controlHeight,
            colors().accent,
            model::resolveClientText(frame.setting.text, &frame.store));
        const auto& strip = frame.strip;
        ImGui::GetWindowDrawList()->AddRectFilled(strip.Min, strip.Max, ImGui::GetColorU32(colors().plate), look().frameRounding);
        const float iconsLeft = strip.Min.x + look().space3;
        const float iconsRight = drawBindingIcons(_binding, iconsLeft, strip.GetCenter().y, STRIP_ICON_SCALE, ImGui::GetColorU32(color), frame.leftHanded, frame.drawer);
        const float sentenceLeft = iconsRight > iconsLeft ? iconsRight + look().space3 : strip.Min.x + look().space4;
        const auto sentence = bindingSentence(_binding, frame.leftHanded);
        const controls::TextPiece piece{ .text = sentence, .color = ImGui::GetColorU32(color) };
        const float sentenceWidth = strip.Max.x - look().space4 - sentenceLeft;
        const int lines = (std::min)(controls::countTextLines(std::span(&piece, 1), sentenceWidth), 2);
        const float sentenceTop = strip.GetCenter().y - static_cast<float>(lines) * ImGui::GetFontSize() * 0.5f;
        controls::drawTextPieces(std::span(&piece, 1), ImVec2(sentenceLeft, std::floor(sentenceTop)), sentenceWidth, 2);
    }

    /**
     * The footer under a rule, after the parts' lines: Cancel, which gives back the binding the editor opened with, and
     * Done, which keeps it. Both close the editor.
     */
    void BindingEditor::drawFooter(Frame& frame)
    {
        const float partLines = frame.sided ? 4.0f : 3.0f;
        const float ruleY = frame.partsTop + partLines * look().controlHeight + (partLines - 1.0f) * look().space2 + look().space3;
        ImGui::GetWindowDrawList()->AddLine(ImVec2(frame.contentLeft, ruleY), ImVec2(frame.contentRight, ruleY), ImGui::GetColorU32(colors().rule), look().frameBorderSize);
        const float footerTop = ruleY + look().frameBorderSize + look().space3;
        const auto done = controls::controlBox(frame.contentRight - DONE_WIDTH, footerTop, DONE_WIDTH);
        const auto cancelBox = controls::controlBox(done.Min.x - look().space3 - CANCEL_WIDTH, footerTop, CANCEL_WIDTH);
        if (controls::button(common::text("editor.cancel").c_str(), cancelBox, controls::ButtonLook::Quiet)) {
            frame.store.set(frame.setting, _before);
            ImGui::CloseCurrentPopup();
            _open = nullptr;
            frame.edited.pulse = true;
        }
        if (frame.hovered && cancelBox.Contains(frame.mouse)) {
            frame.point(common::text("editor.cancel"), common::text("bindingEditor.cancel.help"));
        }
        if (controls::button(common::text("editor.done").c_str(), done, controls::ButtonLook::Primary)) {
            ImGui::CloseCurrentPopup();
            _open = nullptr;
            frame.edited.pulse = true;
        }
        if (frame.hovered && done.Contains(frame.mouse)) {
            frame.point(common::text("editor.done"), common::text("bindingEditor.done.help"));
        }
    }

    /**
     * Sets the binding as its parts are now in the store, in its setting's form: the TOML text of its table, which the
     * framework writes, or an INI line. A binding that is off is `{ type = "none" }` or `none`, and a `suppress` a setting
     * does not offer stays as it was.
     */
    void BindingEditor::apply(const model::Setting& setting, model::Store& store) const
    {
        store.set(setting, model::bindingText(_binding, setting.tableForm));
    }

    bool BindingEditor::isOpen(const model::Setting& setting) const
    {
        return _open == &setting;
    }

    /**
     * Ends a frame of the page, after its rows: a binding whose editor was not drawn in it, as one whose row is not
     * shown any more, has none open.
     */
    void BindingEditor::endFrame()
    {
        if (!_openSeen) {
            _open = nullptr;
        }
        _openSeen = false;
    }

    /**
     * Back in the editor: it gives back the binding the row had as the editor opened, and closes the editor, as the next
     * frame draws it. A list over it is the framework's, which Back closes first (`controls::Controls::back`). Returns
     * false while no editor is open.
     */
    bool BindingEditor::cancel()
    {
        if (!_open || _cancel) {
            return false;
        }
        _cancel = true;
        return true;
    }

    /**
     * Forgets the editor that is open, as another page is shown: it is of a row of the page before.
     */
    void BindingEditor::reset()
    {
        _open = nullptr;
        _openSeen = false;
        _list = Part::None;
        _cancel = false;
        _dragged.reset();
    }
}
