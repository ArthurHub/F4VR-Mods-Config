#pragma once

#include <string>

#include "HelpLine.h"

namespace mods_config::ui
{
    /**
     * What the badge of the minimized menu tells on flat: the keys that restore it, none where the pause menu's entry
     * alone does, and the shown mod's editing session as the footer has it.
     */
    struct MinimizedBadge
    {
        std::string restoreKey;
        std::string status;
        StatusLook look = StatusLook::Plain;
    };

    void drawMinimizedBadge(const MinimizedBadge& badge);
}
