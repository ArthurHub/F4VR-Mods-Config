#include "MenuControls.h"

#include <format>
#include <string_view>

#include "core/common/CommonUtils.h"
#include "core/common/Texts.h"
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
    std::string handWords(const input::Hand hand)
    {
        switch (hand) {
        case input::Hand::Offhand:
            return common::text("bindingSentence.hand.offhand");
        case input::Hand::Right:
            return common::text("bindingSentence.hand.right");
        case input::Hand::Left:
            return common::text("bindingSentence.hand.left");
        case input::Hand::Any:
            return common::text("bindingSentence.hand.any");
        case input::Hand::Primary:
        default:
            return common::text("bindingSentence.hand.primary");
        }
    }

    /**
     * A button as the controller prints it: the A and B buttons of the right controller are X and Y on the left.
     */
    std::string buttonWords(const vr::EVRButtonId button, const bool rightController)
    {
        switch (button) {
        case vr::k_EButton_A:
            return common::text(rightController ? "bindingSentence.button.a" : "bindingSentence.button.x");
        case vr::k_EButton_ApplicationMenu:
            return common::text(rightController ? "bindingSentence.button.b" : "bindingSentence.button.y");
        case vr::k_EButton_System:
            return common::text("bindingSentence.button.system");
        case vr::k_EButton_SteamVR_Trigger:
            return common::text("bindingSentence.button.trigger");
        case vr::k_EButton_Grip:
            return common::text("bindingSentence.button.grip");
        case vr::k_EButton_SteamVR_Touchpad:
            return common::text("bindingSentence.button.thumbstick");
        default:
            return common::formatText("bindingSentence.button.other", input::buttonName(button));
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
    std::string verbOf(const input::ActivationType type)
    {
        switch (type) {
        case input::ActivationType::Touch:
            return common::text("bindingSentence.verb.touch");
        case input::ActivationType::HoldDown:
            return common::text("bindingSentence.verb.hold");
        case input::ActivationType::Release:
            return common::text("bindingSentence.verb.release");
        case input::ActivationType::Tap:
            return common::text("bindingSentence.verb.tap");
        case input::ActivationType::LongPress:
            return common::text("bindingSentence.verb.longPress");
        case input::ActivationType::DoublePress:
            return common::text("bindingSentence.verb.doublePress");
        case input::ActivationType::Press:
        default:
            return common::text("bindingSentence.verb.press");
        }
    }

    /**
     * A sentence with a binding's duration after the button, for the types that have one: as it is for a duration of
     * 0, which is the type's own.
     */
    std::string withDuration(std::string sentence, const input::InputBinding& binding)
    {
        if (binding.duration <= 0.0f) {
            return sentence;
        }
        switch (binding.type) {
        case input::ActivationType::LongPress:
            return common::formatText("bindingSentence.duration.longPress", sentence, binding.duration);
        case input::ActivationType::HoldDown:
            return common::formatText("bindingSentence.duration.hold", sentence, binding.duration);
        case input::ActivationType::DoublePress:
            return common::formatText("bindingSentence.duration.doublePress", sentence, binding.duration);
        case input::ActivationType::Release:
            return common::formatText("bindingSentence.duration.release", sentence, binding.duration);
        default:
            return sentence;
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
            return common::text("bindingSentence.thumbstick.move");
        case input::Direction::UpDown:
            return common::text("bindingSentence.thumbstick.moveUpDown");
        case input::Direction::RightLeft:
            return common::text("bindingSentence.thumbstick.moveLeftRight");
        case input::Direction::Up:
            return common::text("bindingSentence.thumbstick.pushUp");
        case input::Direction::Down:
            return common::text("bindingSentence.thumbstick.pushDown");
        case input::Direction::Left:
            return common::text("bindingSentence.thumbstick.pushLeft");
        default:
            return common::text("bindingSentence.thumbstick.pushRight");
        }
    }

    /**
     * A button of both controllers, as their prints name it together: "both thumbsticks", "the A and X buttons".
     */
    std::string bothHandsButtonWords(const vr::EVRButtonId button)
    {
        switch (button) {
        case vr::k_EButton_A:
            return common::text("bindingSentence.both.a");
        case vr::k_EButton_ApplicationMenu:
            return common::text("bindingSentence.both.b");
        case vr::k_EButton_System:
            return common::text("bindingSentence.both.system");
        case vr::k_EButton_SteamVR_Trigger:
            return common::text("bindingSentence.both.trigger");
        case vr::k_EButton_Grip:
            return common::text("bindingSentence.both.grip");
        case vr::k_EButton_SteamVR_Touchpad:
            return common::text("bindingSentence.both.thumbstick");
        default:
            return common::formatText("bindingSentence.both.other", input::buttonName(button));
        }
    }

    /**
     * The axis a pull moves, in a sentence: the trigger's or the grip's.
     */
    std::string axisWords(const input::Axis axis)
    {
        return common::text(axis == input::Axis::Grip ? "bindingSentence.axis.grip" : "bindingSentence.axis.trigger");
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
            return common::text("bindingSentence.none");
        }
        if (!withTimes && binding.type != input::ActivationType::AxisDirection && isBothHandsChord(binding, leftHanded)) {
            return common::formatText("bindingSentence.bothHands", verbOf(binding.type), bothHandsButtonWords(binding.button));
        }
        std::string sentence;
        if (binding.type == input::ActivationType::AxisDirection) {
            // the trigger and the grip are pulled, which has no side
            sentence = binding.axis == input::Axis::Thumbstick ? common::formatText("bindingSentence.thumbstick", thumbstickWords(binding.direction), handWords(binding.hand))
                                                               : common::formatText("bindingSentence.pull", axisWords(binding.axis), handWords(binding.hand));
            if (withTimes && !common::fEqual(binding.threshold, DEFAULT_THRESHOLD)) {
                sentence = common::formatText("bindingSentence.threshold", sentence, binding.threshold);
            }
        } else {
            sentence = common::formatText("bindingSentence.button", verbOf(binding.type), buttonOnHand(binding.button, binding.hand, leftHanded), handWords(binding.hand));
            if (withTimes) {
                sentence = withDuration(std::move(sentence), binding);
            }
        }
        if (binding.modifier) {
            const auto hand = binding.modifier->hand.value_or(binding.hand);
            const auto held = buttonOnHand(binding.modifier->button, hand, leftHanded);
            sentence = binding.modifier->hand ? common::formatText("bindingSentence.holdingOnHand", sentence, held, handWords(*binding.modifier->hand))
                                              : common::formatText("bindingSentence.holding", sentence, held);
        }
        return sentence;
    }
}

namespace mods_config::ui
{
    /**
     * The Navigation section of the Help page, as the design system's FullPanelHelp has it: how the menu is opened,
     * pointed at, stepped back, moved, resized, recentered, navigated by its breadcrumbs and minimized, with the buttons and the
     * bindings of the config in their short sentence. A control the config turns off is left out.
     */
    std::vector<ControlHelp> menuControls(const MenuButtons& buttons)
    {
        std::vector<ControlHelp> controls;

        if (buttons.openMenu.isEnabled()) {
            controls.push_back({ .name = common::text("helpControls.openClose"),
                .text = common::formatText("helpControls.openClose.text", shortBindingSentence(buttons.openMenu, buttons.leftHanded)) });
        }

        controls.push_back({ .name = common::text("helpControls.point"), .text = common::text("helpControls.point.text") });

        if (buttons.back.isEnabled()) {
            controls.push_back(
                { .name = common::text("helpControls.back"), .text = common::formatText("helpControls.back.text", shortBindingSentence(buttons.back, buttons.leftHanded)) });
        }

        if (buttons.move.isEnabled()) {
            controls.push_back(
                { .name = common::text("helpControls.move"), .text = common::formatText("helpControls.move.text", shortBindingSentence(buttons.move, buttons.leftHanded)) });
        }

        // the trigger on the panel's corner, which no binding changes
        controls.push_back({ .name = common::text("helpControls.resize"), .text = common::text("helpControls.resize.text") });

        if (buttons.recenter.isEnabled()) {
            controls.push_back({ .name = common::text("helpControls.recenter"),
                .text = common::formatText("helpControls.recenter.text", shortBindingSentence(buttons.recenter, buttons.leftHanded)) });
        }

        controls.push_back({ .name = common::text("helpControls.navigate"), .text = common::text("helpControls.navigate.text") });
        controls.push_back({ .name = common::text("helpControls.minimize"), .text = common::text("helpControls.minimize.text") });
        return controls;
    }

    /**
     * The Navigation section of the Help page on flat Fallout 4: the open key, the mouse and the wheel, Esc for Back,
     * typing, the breadcrumbs and Minimize, which the open key restores. With no open key, the pause menu's entry does.
     */
    std::vector<ControlHelp> flatMenuControls(const std::string_view openKey, const std::string_view minimizeKey)
    {
        const auto press = openKey.empty() ? common::text("flatHelpControls.pauseMenu") : common::formatText("flatHelpControls.pressKey", openKey);
        return {
            { .name = common::text("helpControls.openClose"),
                .text = openKey.empty() ? common::formatText("flatHelpControls.open.text", press) : common::formatText("flatHelpControls.openClose.text", press) },
            { .name = common::text("helpControls.point"), .text = common::text("flatHelpControls.point.text") },
            { .name = common::text("helpControls.back"), .text = common::text("flatHelpControls.back.text") },
            { .name = common::text("flatHelpControls.type"), .text = common::text("flatHelpControls.type.text") },
            { .name = common::text("helpControls.navigate"), .text = common::text("helpControls.navigate.text") },
            { .name = common::text("helpControls.minimize"),
                .text = minimizeKey.empty() ? common::formatText("flatHelpControls.minimize.text", press) : common::formatText("flatHelpControls.minimizeKey.text", minimizeKey) },
        };
    }

    /**
     * The tips the menu's front page ends with in VR, two picked each time the menu opens: what the Help page tells,
     * with the bindings of the config in their short sentence. A tip of a control the config turns off is left out.
     */
    std::vector<std::string> menuTips(const MenuButtons& buttons)
    {
        std::vector<std::string> tips{ common::text("tips.help") };
        if (buttons.back.isEnabled()) {
            tips.push_back(common::formatText("tips.back", shortBindingSentence(buttons.back, buttons.leftHanded)));
        }
        if (buttons.move.isEnabled()) {
            tips.push_back(common::formatText("tips.move", shortBindingSentence(buttons.move, buttons.leftHanded)));
        }
        tips.push_back(common::text("tips.resize"));
        if (buttons.recenter.isEnabled()) {
            tips.push_back(common::formatText("tips.recenter", shortBindingSentence(buttons.recenter, buttons.leftHanded)));
        }
        tips.push_back(common::text("tips.minimize"));
        tips.push_back(common::text("tips.search"));
        for (const auto* key : { "tips.amber", "tips.undo", "tips.greyed", "tips.mcm", "tips.favorites" }) {
            tips.push_back(common::text(key));
        }
        return tips;
    }

    /**
     * The tips the menu's front page ends with on flat Fallout 4, two picked each time the menu opens: Help, Esc, the mouse
     * on the window, the search's keys and the minimize key, where the config has one, and the tips of the pages.
     */
    std::vector<std::string> flatMenuTips(const std::string_view minimizeKey)
    {
        std::vector<std::string> tips{ common::text("tips.help"), common::text("tips.flat.back"), common::text("tips.flat.window"), common::text("tips.flat.search") };
        if (!minimizeKey.empty()) {
            tips.push_back(common::formatText("tips.flat.minimize", minimizeKey));
        }
        for (const auto* key : { "tips.amber", "tips.undo", "tips.greyed", "tips.mcm", "tips.favorites" }) {
            tips.push_back(common::text(key));
        }
        return tips;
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
                name = name.empty() ? model::keyComboName(key) : common::formatText("helpControls.keyOrKey", name, model::keyComboName(key));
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
            return common::text("bindingSentence.either.a");
        case vr::k_EButton_ApplicationMenu:
            return common::text("bindingSentence.either.b");
        default:
            return buttonWords(button, true);
        }
    }
}
