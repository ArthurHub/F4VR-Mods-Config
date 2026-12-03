#include "MenuControls.h"

#include <format>
#include <string_view>

#include "core/common/CommonUtils.h"
#include "core/input/InputBindingParser.h"

namespace
{
    // the threshold of a push that a binding has when its table names none, as the framework reads it
    constexpr float DEFAULT_THRESHOLD = 0.85f;

    /**
     * Whether a hand is the right controller: the primary hand is, unless the player is left-handed.
     */
    bool isRightController(const input::Hand hand, const bool leftHanded)
    {
        switch (hand) {
        case input::Hand::Left:
            return false;
        case input::Hand::Right:
            return true;
        case input::Hand::Offhand:
            return leftHanded;
        case input::Hand::Primary:
        default:
            return !leftHanded;
        }
    }

    /**
     * A hand as the config names it.
     */
    std::string_view handWords(const input::Hand hand)
    {
        switch (hand) {
        case input::Hand::Offhand:
            return "the off hand";
        case input::Hand::Right:
            return "the right hand";
        case input::Hand::Left:
            return "the left hand";
        case input::Hand::Any:
            return "either hand";
        case input::Hand::Primary:
        default:
            return "the primary hand";
        }
    }

    /**
     * A button as the controller prints it: the A and B buttons of the right controller are X and Y on the left.
     */
    std::string buttonWords(const vr::EVRButtonId button, const bool rightController)
    {
        switch (button) {
        case vr::k_EButton_A:
            return rightController ? "the A button" : "the X button";
        case vr::k_EButton_ApplicationMenu:
            return rightController ? "the B button" : "the Y button";
        case vr::k_EButton_System:
            return "the system button";
        default:
            return "the " + input::buttonName(button);
        }
    }

    /**
     * A button as the controller of a hand prints it, and for either hand as both print it: "the A or X button".
     */
    std::string buttonOnHand(const vr::EVRButtonId button, const input::Hand hand, const bool leftHanded)
    {
        return hand == input::Hand::Any ? mods_config::ui::eitherHandButtonName(button) : buttonWords(button, isRightController(hand, leftHanded));
    }

    /**
     * The verb of a sentence: how the button is worked.
     */
    std::string_view verbOf(const input::ActivationType type)
    {
        switch (type) {
        case input::ActivationType::Touch:
            return "Touch";
        case input::ActivationType::HoldDown:
            return "Hold";
        case input::ActivationType::Release:
            return "Release";
        case input::ActivationType::Tap:
            return "Tap";
        case input::ActivationType::LongPress:
            return "Long press";
        case input::ActivationType::DoublePress:
            return "Double press";
        case input::ActivationType::Press:
        default:
            return "Press";
        }
    }

    /**
     * What a binding's duration says after the button, for the types that have one: none for a duration of 0,
     * which is the type's own.
     */
    std::string durationWords(const input::InputBinding& binding)
    {
        if (binding.duration <= 0.0f) {
            return {};
        }
        switch (binding.type) {
        case input::ActivationType::LongPress:
            return std::format(" for {:g} s", binding.duration);
        case input::ActivationType::HoldDown:
            return std::format(", from {:g} s", binding.duration);
        case input::ActivationType::DoublePress:
            return std::format(", presses within {:g} s", binding.duration);
        case input::ActivationType::Release:
            return std::format(", held no longer than {:g} s", binding.duration);
        default:
            return {};
        }
    }

    /**
     * Whether a binding is a press of one button on both controllers, the button with the same button of the other
     * hand held: "Long press both thumbsticks". Either hand is on neither.
     */
    bool isBothHandsChord(const input::InputBinding& binding, const bool leftHanded)
    {
        const auto& modifier = binding.modifier;
        return modifier && modifier->hand && modifier->button == binding.button && binding.hand != input::Hand::Any && *modifier->hand != input::Hand::Any &&
               isRightController(binding.hand, leftHanded) != isRightController(*modifier->hand, leftHanded);
    }

    /**
     * What a binding of the thumbstick asks for: a push to its side, or the stick moved any way or along one axis.
     */
    std::string thumbstickWords(const input::Direction direction)
    {
        switch (direction) {
        case input::Direction::Any:
            return "Move the thumbstick";
        case input::Direction::UpDown:
            return "Move the thumbstick up or down";
        case input::Direction::RightLeft:
            return "Move the thumbstick left or right";
        default:
            return std::format("Push the thumbstick {}", input::directionName(direction));
        }
    }

    /**
     * A button of both controllers, as their prints name it together: "both thumbsticks", "the A and X buttons".
     */
    std::string bothHandsButtonWords(const vr::EVRButtonId button)
    {
        switch (button) {
        case vr::k_EButton_A:
            return "the A and X buttons";
        case vr::k_EButton_ApplicationMenu:
            return "the B and Y buttons";
        case vr::k_EButton_System:
            return "both system buttons";
        default:
            return "both " + input::buttonName(button) + "s";
        }
    }

    /**
     * A binding as one sentence: the verb of its type, the button as the controller prints it, the hand as the config
     * names it, then its duration or its threshold when `withTimes`, and the button it is held with. Without the times, a
     * press of one button on both controllers is said as one press of both. A push of the trigger or the grip is a
     * pull, with no side. "None" for a binding that is off.
     */
    std::string sentenceOf(const input::InputBinding& binding, const bool leftHanded, const bool withTimes)
    {
        if (!binding.isEnabled()) {
            return "None";
        }
        if (!withTimes && binding.type != input::ActivationType::AxisDirection && isBothHandsChord(binding, leftHanded)) {
            return std::format("{} {}", verbOf(binding.type), bothHandsButtonWords(binding.button));
        }
        std::string sentence;
        if (binding.type == input::ActivationType::AxisDirection) {
            // the trigger and the grip are pulled, which has no side
            sentence = binding.axis == input::Axis::Thumbstick ? std::format("{} on {}", thumbstickWords(binding.direction), handWords(binding.hand))
                                                               : std::format("Pull the {} on {}", input::axisName(binding.axis), handWords(binding.hand));
            if (withTimes && !common::fEqual(binding.threshold, DEFAULT_THRESHOLD)) {
                sentence += std::format(", past {:.2f}", binding.threshold);
            }
        } else {
            sentence = std::format("{} {} on {}{}",
                verbOf(binding.type),
                buttonOnHand(binding.button, binding.hand, leftHanded),
                handWords(binding.hand),
                withTimes ? durationWords(binding) : std::string());
        }
        if (binding.modifier) {
            const auto hand = binding.modifier->hand.value_or(binding.hand);
            sentence += ", holding " + buttonOnHand(binding.modifier->button, hand, leftHanded);
            if (binding.modifier->hand) {
                sentence += std::format(" on {}", handWords(*binding.modifier->hand));
            }
        }
        return sentence;
    }
}

namespace mods_config::ui
{
    /**
     * The Navigation section of the Help page, as the design system's FullPanelHelp has it: how the menu is opened,
     * pointed at, stepped back, moved, recentered, navigated by its breadcrumbs and minimized, with the buttons and the
     * bindings of the config in their short sentence. A control the config turns off is left out.
     */
    std::vector<ControlHelp> menuControls(const MenuButtons& buttons)
    {
        std::vector<ControlHelp> controls;

        if (buttons.openMenu.isEnabled()) {
            controls.push_back({ .name = "Open / Close",
                .text = shortBindingSentence(buttons.openMenu, buttons.leftHanded) + " to open or close the menu. This also restores a minimized menu." });
        }

        controls.push_back({ .name = "Point and select",
            .text = "Only one hand controls the menu at a time, indicated by the mark at the end of its ray. "
                    "Use that hand's trigger to select and thumbstick to scroll. These inputs are blocked from the game "
                    "while pointing at the menu. Point away to use the trigger in-game without accidentally selecting anything." });

        if (buttons.back.isEnabled()) {
            controls.push_back({ .name = "Back",
                .text = shortBindingSentence(buttons.back, buttons.leftHanded) + " while pointing at the menu to close a popup, cancel an edit, or go back one page. "
                                                                                 "From Help, it returns to your previous page. From the front page, it closes the menu." });
        }

        if (buttons.move.isEnabled()) {
            controls.push_back({ .name = "Move the menu",
                .text = shortBindingSentence(buttons.move, buttons.leftHanded) + " while pointing at the menu to grab it. Move your hand to reposition it, then release." });
        }

        if (buttons.recenter.isEnabled()) {
            controls.push_back({ .name = "Recenter",
                .text =
                    shortBindingSentence(buttons.recenter, buttons.leftHanded) + " to bring the menu in front of you. It also returns automatically if you move too far away." });
        }

        controls.push_back({ .name = "Navigate pages",
            .text = "The breadcrumbs in the title bar show your current location. "
                    "Select any earlier page to jump back, or MODS CONFIG FO4 to return to the front page." });

        controls.push_back({ .name = "Minimize",
            .text = "Select \xE2\x80\x93 in the title bar to hide the menu while inspecting changes in-game. "
                    "Your current page and unsaved edits are preserved. "
                    "Use Restore on your offhand wrist to bring it back and refresh its values, "
                    "or Exit to close the menu (with a warning if you have unsaved changes)." });

        return controls;
    }

    /**
     * The Navigation section of the Help page on flat Fallout 4: the open key, the mouse and the wheel, Esc for Back,
     * typing, the breadcrumbs and Minimize, which the open key restores. With no open key, the pause menu's entry does.
     */
    std::vector<ControlHelp> flatMenuControls(const std::string_view openKey)
    {
        const auto press = openKey.empty() ? std::string("Select MODS CONFIG FO4 in the pause menu's Settings") : std::format("Press {}", openKey);
        return {
            { .name = "Open / Close",
                .text = openKey.empty() ? std::format("{} to open the menu. This also restores a minimized menu. Set a key to open or close it on the Panel page.", press)
                                        : std::format("{} to open or close the menu. This also restores a minimized menu.", press) },
            { .name = "Point and select",
                .text = "Use the mouse to select and the wheel to scroll. While the menu is open, the game does not get the mouse buttons or the keys, "
                        "and it keeps running." },
            { .name = "Back",
                .text = "Press Esc to close a popup, cancel an edit, or go back one page. "
                        "From Help, it returns to your previous page. From the front page, it closes the menu." },
            { .name = "Type", .text = "Select a text field and type with the keyboard." },
            { .name = "Navigate pages",
                .text = "The breadcrumbs in the title bar show your current location. "
                        "Select any earlier page to jump back, or MODS CONFIG FO4 to return to the front page." },
            { .name = "Minimize",
                .text = std::format("Select \xE2\x80\x93 in the title bar to hide the menu while inspecting changes in-game. "
                                    "Your current page and unsaved edits are preserved. {} to bring it back and refresh its values.",
                    press) },
        };
    }

    /**
     * The menu's open keys as the Help page and the badge say them, each as its row shows it, joined by "or": `Home`,
     * `Ctrl-F10 or Pad LS-A`. A key of none is left out, and empty for none.
     */
    std::string openKeysName(const std::vector<model::KeyCombo>& keys)
    {
        std::string name;
        for (const auto& key : keys) {
            if (key.key != 0) {
                name += name.empty() ? model::keyComboName(key) : std::format(" or {}", model::keyComboName(key));
            }
        }
        return name;
    }

    /**
     * A binding as one sentence, as the design system's InputBinding says it, with its duration or its threshold:
     * "Long press the thumbstick on the primary hand for 1.5 s, holding the thumbstick on the off hand". A threshold
     * is said when it is not the framework's own.
     */
    std::string bindingSentence(const input::InputBinding& binding, const bool leftHanded)
    {
        return sentenceOf(binding, leftHanded, true);
    }

    /**
     * A binding as the Help page says it, shorter than its sentence: with no time or threshold, and a press of one
     * button on both controllers as one press of both, "Long press both thumbsticks".
     */
    std::string shortBindingSentence(const input::InputBinding& binding, const bool leftHanded)
    {
        return sentenceOf(binding, leftHanded, false);
    }

    /**
     * A button of either hand, as a binding of any hand has it: the A and B buttons are named with what the left
     * controller prints, as "the A or X button".
     */
    std::string eitherHandButtonName(const vr::EVRButtonId button)
    {
        switch (button) {
        case vr::k_EButton_A:
            return "the A or X button";
        case vr::k_EButton_ApplicationMenu:
            return "the B or Y button";
        default:
            return buttonWords(button, true);
        }
    }
}
