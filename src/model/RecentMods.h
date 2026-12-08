#pragma once

#include <cstddef>
#include <string>
#include <vector>

// The mods the player opened last, which the menu's front page lists under Recent, and the config keeps from one run of
// the game to the next.

namespace mods_config::model
{
    // how many the config keeps: more than the front page lists, so an older one shows in the place of one that is not
    // installed or not available
    constexpr std::size_t RECENT_MODS_KEPT = 10;

    // how many the front page lists
    constexpr std::size_t RECENT_MODS_SHOWN = 4;

    /**
     * A mod the player opened, by its `modName`, and the page it was left on, by the names of the pages on the way to it:
     * none for its front page.
     */
    struct RecentMod
    {
        std::string modName;
        std::vector<std::string> pages;

        bool operator==(const RecentMod&) const = default;
    };

    bool rememberRecent(std::vector<RecentMod>& recent, RecentMod opened);
}
