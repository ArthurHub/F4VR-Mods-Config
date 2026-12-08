#include <catch2/catch_test_macros.hpp>

#include <string>
#include <vector>

#include "ui/MenuControls.h"

using namespace mods_config;
using input::ActivationType;
using input::Hand;
using input::InputBinding;

namespace
{
    using Names = std::vector<std::string>;

    // the bindings of the shipped config
    const InputBinding OPEN_MENU{
        .hand = Hand::Primary,
        .type = ActivationType::LongPress,
        .button = vr::k_EButton_SteamVR_Touchpad,
        .modifier = input::InputModifier{ .button = vr::k_EButton_SteamVR_Touchpad, .hand = Hand::Offhand },
        .duration = 1.5f,
    };
    const InputBinding RECENTER{ .hand = Hand::Offhand, .type = ActivationType::LongPress, .button = vr::k_EButton_SteamVR_Touchpad };
    const InputBinding BACK{ .hand = Hand::Any, .type = ActivationType::Tap, .button = vr::k_EButton_Grip };
    const InputBinding MOVE{ .hand = Hand::Any, .type = ActivationType::LongPress, .button = vr::k_EButton_Grip, .duration = 0.3f };

    Names namesOf(const std::vector<ui::ControlHelp>& controls)
    {
        Names names;
        for (const auto& control : controls) {
            names.push_back(control.name);
        }
        return names;
    }
}

TEST_CASE("MenuControls: a binding is one sentence, as the design system says it")
{
    CHECK(ui::bindingSentence(OPEN_MENU, false) == "Long press the thumbstick on the primary hand for 1.5 s, holding the thumbstick on the off hand");
    CHECK(ui::bindingSentence({ .hand = Hand::Offhand, .type = ActivationType::Tap, .button = vr::k_EButton_SteamVR_Trigger }, false) == "Tap the trigger on the off hand");
    CHECK(ui::bindingSentence({ .hand = Hand::Primary, .type = ActivationType::Press, .button = vr::k_EButton_SteamVR_Trigger, .modifier = input::InputModifier{} }, false) ==
          "Press the trigger on the primary hand, holding the grip");
    CHECK(ui::bindingSentence(
              { .hand = Hand::Offhand, .type = ActivationType::AxisDirection, .axis = input::Axis::Thumbstick, .direction = input::Direction::Left, .threshold = 0.5f },
              false) == "Push the thumbstick left on the off hand, past 0.50");
    // the stick moved, not pushed to a side
    CHECK(ui::bindingSentence({ .hand = Hand::Primary, .type = ActivationType::AxisDirection, .direction = input::Direction::Any }, false) ==
          "Move the thumbstick on the primary hand");
    CHECK(ui::bindingSentence({ .hand = Hand::Primary, .type = ActivationType::AxisDirection, .direction = input::Direction::UpDown }, false) ==
          "Move the thumbstick up or down on the primary hand");
    CHECK(ui::bindingSentence({ .hand = Hand::Offhand, .type = ActivationType::AxisDirection, .direction = input::Direction::RightLeft }, false) ==
          "Move the thumbstick left or right on the off hand");
    CHECK(ui::bindingSentence({ .type = ActivationType::Disabled }, false) == "None");
    CHECK(ui::bindingSentence({ .hand = Hand::Right, .type = ActivationType::AxisDirection, .axis = input::Axis::Trigger, .direction = input::Direction::Right, .threshold = 0.7f },
              false) == "Pull the trigger on the right hand, past 0.70");
}

TEST_CASE("MenuControls: a button is named as the controller of its hand prints it")
{
    const InputBinding offhandA{ .hand = Hand::Offhand, .type = ActivationType::LongPress, .button = vr::k_EButton_A };
    CHECK(ui::bindingSentence(offhandA, false) == "Long press the X button on the off hand");
    // a left-handed player's off hand is the right controller
    CHECK(ui::bindingSentence(offhandA, true) == "Long press the A button on the off hand");
    CHECK(ui::bindingSentence({ .hand = Hand::Left, .type = ActivationType::Press, .button = vr::k_EButton_ApplicationMenu }, true) == "Press the Y button on the left hand");

    // a binding of any hand is on either hand, whose letters are named for both controllers
    CHECK(ui::bindingSentence({ .hand = Hand::Any, .type = ActivationType::Tap, .button = vr::k_EButton_A }, true) == "Tap the A or X button on either hand");
    CHECK(ui::bindingSentence({ .hand = Hand::Primary,
                                  .type = ActivationType::Press,
                                  .button = vr::k_EButton_SteamVR_Trigger,
                                  .modifier = input::InputModifier{ .button = vr::k_EButton_ApplicationMenu, .hand = Hand::Any } },
              false) == "Press the trigger on the primary hand, holding the B or Y button on either hand");
    CHECK(ui::eitherHandButtonName(vr::k_EButton_Grip) == "the grip");
    CHECK(ui::eitherHandButtonName(vr::k_EButton_A) == "the A or X button");
    CHECK(ui::eitherHandButtonName(vr::k_EButton_ApplicationMenu) == "the B or Y button");
}

TEST_CASE("MenuControls: the Help page says a binding short, with no time, and a press of both hands as one")
{
    CHECK(ui::shortBindingSentence(OPEN_MENU, false) == "Long press both thumbsticks");
    CHECK(ui::shortBindingSentence(OPEN_MENU, true) == "Long press both thumbsticks");
    CHECK(ui::shortBindingSentence(MOVE, false) == "Long press the grip on either hand");
    CHECK(ui::shortBindingSentence(
              { .hand = Hand::Right, .type = ActivationType::Press, .button = vr::k_EButton_A, .modifier = input::InputModifier{ .button = vr::k_EButton_A, .hand = Hand::Left } },
              false) == "Press the A and X buttons");
    CHECK(ui::shortBindingSentence(
              { .hand = Hand::Offhand, .type = ActivationType::AxisDirection, .axis = input::Axis::Thumbstick, .direction = input::Direction::Left, .threshold = 0.5f },
              false) == "Push the thumbstick left on the off hand");

    // a button held on the same hand, or another button, is no press of both
    CHECK(ui::shortBindingSentence({ .hand = Hand::Primary,
                                       .type = ActivationType::LongPress,
                                       .button = vr::k_EButton_SteamVR_Touchpad,
                                       .modifier = input::InputModifier{ .button = vr::k_EButton_SteamVR_Touchpad } },
              false) == "Long press the thumbstick on the primary hand, holding the thumbstick");
    CHECK(ui::shortBindingSentence({ .hand = Hand::Primary,
                                       .type = ActivationType::Press,
                                       .button = vr::k_EButton_SteamVR_Trigger,
                                       .modifier = input::InputModifier{ .button = vr::k_EButton_Grip, .hand = Hand::Offhand } },
              false) == "Press the trigger on the primary hand, holding the grip on the off hand");
}

TEST_CASE("MenuControls: the Help page's Navigation has the controls of the config, and leaves out the ones it turns off")
{
    const auto controls = ui::menuControls({ .openMenu = OPEN_MENU, .back = BACK, .move = MOVE, .recenter = RECENTER, .leftHanded = false });
    CHECK(namesOf(controls) == Names{ "Open / Close", "Point and select", "Back", "Move the menu", "Resize the menu", "Recenter", "Navigate pages", "Minimize" });
    CHECK(controls[0].text == "Long press both thumbsticks to open or close the menu. This also restores a minimized menu.");
    CHECK(controls[1].text ==
          "Only one hand controls the menu at a time, indicated by the mark at the end of its ray. "
          "Use that hand's trigger to select and thumbstick to scroll. These inputs are blocked from the game "
          "while pointing at the menu. Point away to use the trigger in-game without accidentally selecting anything.");
    CHECK(controls[2].text ==
          "Tap the grip on either hand while pointing at the menu to close a popup, cancel an edit, or go back one page. "
          "From Help, it returns to your previous page. From the front page, it closes the menu.");
    CHECK(controls[3].text == "Long press the grip on either hand while pointing at the menu to grab it. Move your hand to reposition it, then release.");
    CHECK(controls[4].text ==
          "Point at the menu's bottom right corner, hold the trigger and move your hand to resize it. "
          "A larger menu shows more of a page, with its text the same size.");
    CHECK(controls[5].text == "Long press the thumbstick on the off hand to bring the menu in front of you.");
    CHECK(controls[6].text ==
          "The breadcrumbs in the title bar show your current location. "
          "Select any earlier page to jump back, or MODS CONFIG FO4 to return to the front page.");
    CHECK(controls[7].text ==
          "Select \xE2\x80\x93 in the title bar to hide the menu while inspecting changes in-game. "
          "It also minimizes by itself when you walk too far away. "
          "Your current page and unsaved edits are preserved. "
          "Use Restore on your offhand wrist to bring it back and refresh its values, "
          "or Exit to close the menu (with a warning if you have unsaved changes).");

    const InputBinding none{ .type = ActivationType::Disabled };
    const auto fewer = ui::menuControls({ .openMenu = none, .back = none, .move = none, .recenter = none, .leftHanded = false });
    CHECK(namesOf(fewer) == Names{ "Point and select", "Resize the menu", "Navigate pages", "Minimize" });
}

TEST_CASE("MenuControls: the Help page's Navigation on flat has the open key, the mouse, Esc and typing")
{
    const auto controls = ui::flatMenuControls("F10", "");
    CHECK(namesOf(controls) == Names{ "Open / Close", "Point and select", "Back", "Type", "Navigate pages", "Minimize" });
    CHECK(controls[0].text == "Press F10 to open or close the menu. This also restores a minimized menu.");
    CHECK(controls[2].text ==
          "Press Esc to close a popup, cancel an edit, or go back one page. "
          "From Help, it returns to your previous page. From the front page, it closes the menu.");
    CHECK(controls[5].text ==
          "Select \xE2\x80\x93 in the title bar to hide the menu while inspecting changes in-game. "
          "Your current page and unsaved edits are preserved. Press F10 to bring it back and refresh its values.");
}

TEST_CASE("MenuControls: on flat with no open key, the Help page opens the menu from the pause menu")
{
    const auto controls = ui::flatMenuControls("", "");
    CHECK(controls[0].text ==
          "Select MODS CONFIG FO4 in the pause menu's Settings to open the menu. This also restores a minimized menu. "
          "Set a key to open or close it on the Panel page.");
    CHECK(controls[5].text ==
          "Select \xE2\x80\x93 in the title bar to hide the menu while inspecting changes in-game. "
          "Your current page and unsaved edits are preserved. Select MODS CONFIG FO4 in the pause menu's Settings to bring it back and refresh its "
          "values.");
}

TEST_CASE("MenuControls: on flat with a minimize key, the Help page's Minimize has the key")
{
    const auto controls = ui::flatMenuControls("Home", "Shift-Home");
    CHECK(controls[5].text ==
          "Select \xE2\x80\x93 in the title bar or press Shift-Home to hide the menu while inspecting changes in-game. "
          "Your current page and unsaved edits are preserved. Press it again to bring it back and refresh its values.");
}

TEST_CASE("MenuControls: the open keys are named as their rows show them, joined by or, and none is left out")
{
    const model::KeyCombo ctrlF10{ .modifiers = input::MODIFIER_CONTROL, .held = {}, .key = 0x79 };
    const model::KeyCombo padChord{ .modifiers = 0, .held = { 274, 275 }, .key = 271 };
    CHECK(ui::openKeysName({ ctrlF10, padChord }) == "Ctrl-F10 or Pad LB-RB-Back");
    CHECK(ui::openKeysName({ ctrlF10, {} }) == "Ctrl-F10");
    CHECK(ui::openKeysName({ {}, padChord }) == "Pad LB-RB-Back");
    CHECK(ui::openKeysName({ {}, {} }).empty());
}
