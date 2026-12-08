#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/input/InputBinding.h"
#include "model/Keys.h"

namespace mods_config::ui
{
    /**
     * A line of the Help page's Navigation: what a control of the menu does, and how it is worked with the player's
     * config.
     */
    struct ControlHelp
    {
        std::string name;
        std::string text;
    };

    /**
     * The buttons and the bindings of the config that work the menu, and the player's handedness, which says
     * what a button of a hand is printed as. The panel does not know the config or the game, so the menu
     * tells it.
     */
    struct MenuButtons
    {
        input::InputBinding openMenu;
        input::InputBinding back;
        input::InputBinding move;
        input::InputBinding recenter;
        bool leftHanded = false;
    };

    std::vector<ControlHelp> menuControls(const MenuButtons& buttons);
    std::vector<ControlHelp> flatMenuControls(std::string_view openKey, std::string_view minimizeKey);
    std::vector<std::string> menuTips(const MenuButtons& buttons);
    std::vector<std::string> flatMenuTips(std::string_view minimizeKey);
    std::string openKeysName(const std::vector<model::KeyCombo>& keys);
    std::string bindingSentence(const input::InputBinding& binding, bool leftHanded);
    std::string shortBindingSentence(const input::InputBinding& binding, bool leftHanded);
    std::string eitherHandButtonName(vr::EVRButtonId button);
}
