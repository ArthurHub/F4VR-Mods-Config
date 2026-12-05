#include "Sections.h"
#include "Plural.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <string>
#include <variant>
#include <vector>

#include <imgui.h>

#include "Drawing.h"
#include "Theme.h"
#include "model/TextStates.h"
#include "model/UnsavedPages.h"

namespace
{
    using namespace mods_config;

    /**
     * The help of the heading of a section that folds: its own, and then what it hides while it is folded,
     * as `Folded: 1 invalid value, 2 unsaved changes.`
     */
    std::string foldedHelp(const std::string& help, const model::FoldedMarks& hidden)
    {
        std::string what;
        if (hidden.invalid > 0) {
            what = pluralText("fullPanel.status.invalid", hidden.invalid, hidden.invalid);
        }
        if (hidden.unsaved > 0) {
            const auto unsaved = pluralText("fullPanel.status.unsaved", hidden.unsaved, hidden.unsaved);
            what = what.empty() ? unsaved : common::formatText("sections.folded.both", what, unsaved);
        }
        if (what.empty()) {
            return help;
        }
        const auto folded = common::formatText("sections.folded", what);
        return help.empty() ? folded : std::format("{} {}", help, folded);
    }
}

namespace mods_config::ui
{
    /**
     * Whether a section that folds is folded: as the player left it on the page that is shown, or else as its
     * `collapsed` says.
     */
    bool Sections::isFolded(const model::Group& group) const
    {
        const auto found = _folded.find(&group);
        return found != _folded.end() ? found->second : group.collapsed;
    }

    /**
     * Folds a section or opens it, as a press on its heading does: an open one has its rows drawn.
     */
    void Sections::setFolded(const model::Group& group, const bool folded)
    {
        _folded[&group] = folded;
    }

    /**
     * Draws the heading of a section that folds in its row, which the page added at a place and in a width: an
     * arrow that points right while it is folded and down while it is open, its text, and a rule from it to the
     * right edge of the rows, as a heading has. Its text and its arrow are muted, under the ray too. A press on the
     * row folds or opens it.
     * Folded, it says at the right what it hides: how many of its settings are invalid, and how many wait for
     * a Save, and the help it tells while the ray is on it has that after the section's own.
     * With a query, where it matches the heading is underlined.
     * Returns whether the section is folded, after a press in this frame.
     */
    bool Sections::drawHeading(const model::Group& group, model::Store* store, const ImVec2& pos, const float width, const SectionRow& row, std::string& help,
        const model::SearchQuery* query)
    {
        bool folded = isFolded(group);
        if (row.pressed) {
            folded = !folded;
            _folded[&group] = folded;
        }

        const auto hidden = folded && store && row.shown ? model::foldedMarks(group.items, *store) : model::FoldedMarks{};
        if (row.pointed) {
            help = foldedHelp(model::resolveClientText(group.help, store), hidden);
        }
        if (!row.shown) {
            return folded;
        }

        std::vector<controls::MarkedCount> counts;
        if (hidden.invalid > 0) {
            counts.push_back({ .mark = controls::CountMark::Error, .text = common::formatText("sections.count.invalid", hidden.invalid), .color = colors().error });
        }
        if (hidden.unsaved > 0) {
            counts.push_back({ .mark = controls::CountMark::Dot, .text = common::formatText("sections.count.unsaved", hidden.unsaved), .color = colors().warning });
        }
        const auto text = model::resolveClientText(group.text, store);
        controls::drawFoldingHeading(text, pos, width, folded, counts, controls::Mark::None, query ? model::matchRanges(*query, text) : std::vector<model::TextRange>());
        return folded;
    }

    /**
     * Forgets how the sections of the page were folded, as another page is shown: each starts as its
     * `collapsed` says each time its page is shown.
     */
    void Sections::reset()
    {
        _folded.clear();
    }
}
