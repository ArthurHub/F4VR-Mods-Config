#include "RecentMods.h"

#include <algorithm>
#include <utility>

#include "core/common/CommonUtils.h"

namespace mods_config::model
{
    /**
     * Puts a mod the player opened first among the recent mods, at the page it is on now, in place of where it was, and
     * keeps the `RECENT_MODS_KEPT` newest. A mod is the same by its `modName` in any case. Returns whether the list
     * changed, which it does not for the first mod at the page it was at.
     */
    bool rememberRecent(std::vector<RecentMod>& recent, RecentMod opened)
    {
        const auto key = common::str_tolower(opened.modName);
        const auto same = std::ranges::find_if(recent, [&key](const RecentMod& mod) {
            return common::str_tolower(mod.modName) == key;
        });
        if (same == recent.begin() && same != recent.end() && same->pages == opened.pages) {
            return false;
        }
        if (same != recent.end()) {
            recent.erase(same);
        }
        recent.insert(recent.begin(), std::move(opened));
        if (recent.size() > RECENT_MODS_KEPT) {
            recent.resize(RECENT_MODS_KEPT);
        }
        return true;
    }
}
