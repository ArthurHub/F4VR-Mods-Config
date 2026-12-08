#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "HelpLine.h"
#include "Selection.h"
#include "model/ConfigDefinition.h"

namespace mods_config::ui
{
    // What a press on a quick launch entry did: whether it failed, and the message of its result, which can be none.
    struct QuickLaunchResult
    {
        bool failed = false;
        std::string message;
    };

    // A quick launch entry that opens a mod's own config UI.
    struct QuickLaunchEntry
    {
        std::string name;

        // what the help line says while the ray is on the entry
        std::string help;
        std::function<QuickLaunchResult()> open;

        // the text on its button: empty for Open
        std::string buttonText;

        // why it does not open: its row is disabled, with the reason as its help. Empty for one that opens
        std::string notAvailable;
    };

    // A mod's overview and notice data, read from the model and its store by the panel.
    struct FrontPageMod
    {
        std::string_view displayName;
        std::size_t savedRestartCount = 0;
        std::string_view notAvailable;
        model::Source source = model::Source::Mcm;
    };

    // A row of Recent: a mod the player opened last, the page it opens at, and what a press on it shows.
    struct RecentRow
    {
        std::string_view displayName;

        // the name of the page it opens at, as the title bar shows it: empty for the mod's front page
        std::string page;

        // the page it was left on is no longer there, so it opens at its front page
        bool pageGone = false;
        Selection opens;
    };

    // What a frame of the front page did: the row the ray is on, whether a press did something on the page, and what a
    // press asks the panel to show, which the panel does.
    struct FrontPageDrawn
    {
        std::optional<PointedRow> pointed;
        bool pressActed = false;

        // a press on a row of Recent: the mod at its page
        std::optional<Selection> opened;

        // a press on Menu settings: the menu's own mod
        bool menuSettings = false;
    };

    /**
     * The menu's front page: its first line, the overview of the mods with Menu settings, then the quick launch entries,
     * the mods opened last and the notices of the mods, each under a heading that folds, and last two tips under the Tips
     * heading, which does not fold. A press on an
     * entry opens it. A section stays as the player left it until the menu is closed.
     */
    class FrontPage
    {
    public:
        void setQuickLaunch(std::vector<QuickLaunchEntry> entries);
        void setTips(std::vector<std::string> tips);

        const std::vector<QuickLaunchEntry>& quickLaunch() const
        {
            return _quickLaunch;
        }

        std::vector<std::string_view> shownTips() const;

        FrontPageDrawn draw(const std::vector<FrontPageMod>& mods, const std::vector<RecentRow>& recent);
        void drawTip() const;
        void reset();

    private:
        std::vector<QuickLaunchEntry> _quickLaunch;

        // the tips the page can end with, of the controls the config has, and which two it shows, of any size: the first
        // by its place, the second by its distance after the first
        std::vector<std::string> _tips;
        std::size_t _tipPick = 0;
        std::size_t _secondTipPick = 0;

        // the entry that was pressed last, by its name, and what its press did, which its help line tells
        std::string _resultOf;
        QuickLaunchResult _result;

        // whether the headings of the quick launch entries, of the recent mods and of the notices are folded
        bool _quickLaunchFolded = false;
        bool _recentFolded = false;
        bool _noticesFolded = false;
    };
}
