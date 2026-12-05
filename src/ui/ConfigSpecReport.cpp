#include "ConfigSpecReport.h"

#include <array>
#include <cmath>
#include <format>
#include <span>
#include <string>
#include <string_view>

#include <imgui.h>

#include "Drawing.h"
#include "PageRows.h"
#include "Plural.h"
#include "Theme.h"
#include "core/perf/Perf.h"

namespace
{
    using namespace mods_config;

    // what stands between where a problem is on its page and in spec.json: U+00B7, as its bytes in UTF-8
    constexpr auto WHERE_PATH_SEPARATOR = " \xC2\xB7 ";

    /**
     * What the help line says of a problem: its message, then where it is, on its page and in spec.json, and
     * that a press shows its row, for one that has a row the menu shows.
     */
    std::string problemHelp(const model::Problem& problem, const bool goes)
    {
        std::string where = problem.where;
        if (!problem.path.empty()) {
            where += (where.empty() ? "" : WHERE_PATH_SEPARATOR) + problem.path;
        }
        auto help = problem.message;
        if (!where.empty()) {
            help += " " + where + ".";
        }
        if (goes) {
            help += " " + common::text("report.goesToRow");
        }
        return help;
    }

    // the button of a row of the live copy, in the panel's pixels: as wide as a button's of a page
    constexpr float BUTTON_WIDTH = 160.0f;

    /**
     * A heading that folds at the cursor, as wide as the rows there, so its rule ends where theirs do: a press folds
     * or opens it. Folded, it ends with the counts of what it hides. A mark is before its text, in its color.
     * Returns whether the ray is on it, and tells whether a press did something.
     */
    bool foldingHeading(const char* id, const std::string& text, bool& folded, bool& pressActed, const std::span<const controls::MarkedCount> hidden = {},
        const controls::Mark mark = controls::Mark::None)
    {
        const auto pos = ImGui::GetCursorScreenPos();
        const float width = controls::rowWidth();
        const auto row = controls::addFoldingRow(id, folded);
        pressActed = pressActed || row.pressed;
        controls::drawFoldingHeading(text, pos, width, folded, folded ? hidden : std::span<const controls::MarkedCount>(), mark);
        return row.pointed;
    }

    /**
     * A row of the live copy: its text, the label of its button, and none for the switch, whether a press acts
     * on it, and the mark after its text.
     */
    struct LiveCopyRow
    {
        std::string text;
        std::string button;
        bool enabled = true;
        controls::Mark mark = controls::Mark::None;
    };

    /**
     * Draws a row of the live copy at the cursor, laid out as a setting's row: its text with its mark, and its
     * button, which is only drawn, or the switch, which shows whether the copy is read, where a control ends.
     * The whole row is pressed. One that is disabled has the look of a row under the ray, for its help.
     * Returns whether a press acts on it, and tells whether the ray is on it.
     */
    bool drawLiveCopyRow(const LiveCopyRow& row, const bool on, bool& pointed)
    {
        ImGui::PushID(row.text.c_str());
        const auto pos = ImGui::GetCursorScreenPos();
        const float width = controls::rowWidth();
        const auto added = controls::addRow(row.enabled);
        if (!row.enabled && added.shown) {
            controls::drawRowState();
        }
        pointed = added.pointed;
        const float right = pos.x + width - look().controlHeight - look().space2;
        ImGui::BeginDisabled(!row.enabled);
        float left = right;
        if (!row.button.empty()) {
            const auto box = controls::controlBox(right - BUTTON_WIDTH, pos.y, BUTTON_WIDTH);
            controls::drawOutline(box.Min, box.Max, colors().frameBorder);
            controls::drawTextIn(box, row.button, colors().accent, 0.5f, look().space3);
            left = box.Min.x;
        } else {
            left = controls::drawSwitcher(right, pos.y, on, controls::Tone::Normal);
        }
        ui::drawLabel(pos, left - look().space3, row.text, {}, { .mark = row.mark });
        ImGui::EndDisabled();
        ImGui::PopID();
        return added.pressed && row.enabled;
    }

    /**
     * The section of a config spec's live copy at the cursor, with its heading: the switch that reads the copy,
     * and the sub-section of the copy, a level further in, whose heading folds, with its line while it is open. Its
     * rows are disabled while the switch is off: Reload, Overwrite, Open and Show. Reload has the result of the last
     * read of the copy: its info mark until the ray leaves the row after being on it, or the invalid mark of a copy
     * that could not be read, and the result in the help line. Overwrite has the warning mark while the installed
     * spec.json is newer than the copy, which the heading says while it is folded. Tells what a press asks.
     */
    void drawLiveCopy(const model::Mod& mod, ui::LiveCopyRead* read, bool& folded, ui::ReportDrawn& drawn)
    {
        const bool live = !mod.liveCopy.empty();
        controls::sectionHeading(common::text("report.liveCopy"), ImGui::GetCursorScreenPos().x + controls::rowWidth());
        ImGui::Indent(look().space3);
        // a row's help, which says to read the copy first while it is not read
        const auto help = [live](const char* key) {
            return common::text(key) + (live ? "" : " " + common::text("report.needsLiveCopy"));
        };

        bool pointed = false;
        const auto readLiveCopy = common::text("report.readLiveCopy");
        if (drawLiveCopyRow({ .text = readLiveCopy }, live, pointed)) {
            drawn.liveCopy = live ? ui::LiveCopyAction::TurnOff : ui::LiveCopyAction::TurnOn;
        }
        if (pointed) {
            drawn.pointed = ui::PointedRow{ .text = readLiveCopy, .help = common::text("report.readLiveCopy.help"), .warning = {}, .invalid = false };
        }

        // the sub-section of the copy, whose heading starts where the rows do, and whose rows are a level further in
        const bool stale = live && read && read->stale;
        const float headingLeft = ImGui::GetCursorScreenPos().x;
        const auto staleText = common::text("report.stale");
        const auto liveSpec = common::text("report.liveSpec");
        const std::array staleCount{ controls::MarkedCount{ .mark = controls::CountMark::Warning, .text = common::text("report.stale.folded"), .color = colors().warning } };
        if (foldingHeading("liveSpec", liveSpec, folded, drawn.pressActed, stale ? std::span<const controls::MarkedCount>(staleCount) : std::span<const controls::MarkedCount>())) {
            drawn.pointed = ui::PointedRow{ .text = liveSpec, .help = common::text("report.liveSpec.help"), .warning = folded && stale ? staleText : "", .invalid = false };
        }
        if (folded) {
            drawn.pressActed = drawn.pressActed || drawn.liveCopy != ui::LiveCopyAction::None;
            ImGui::Unindent(look().space3);
            return;
        }
        const float lineTop = ImGui::GetItemRectMax().y;
        ImGui::Indent(look().space3);

        const bool hasResult = read && !read->result.empty();
        const bool failed = hasResult && read->failed;
        const auto mark = failed ? controls::Mark::Error : hasResult && !read->seen ? controls::Mark::Info : controls::Mark::None;
        const auto reload = common::text("report.reload");
        if (drawLiveCopyRow({ .text = reload, .button = reload, .enabled = live, .mark = mark }, live, pointed)) {
            drawn.liveCopy = ui::LiveCopyAction::Reload;
        }
        if (pointed) {
            drawn.pointed = ui::PointedRow{ .text = reload,
                .help = failed ? read->result : help("report.reload.help"),
                .warning = {},
                .invalid = failed,
                .result = hasResult && !failed ? std::string_view(read->result) : std::string_view() };
        }
        if (hasResult) {
            read->seen = read->seen || (read->seeing && !pointed);
            read->seeing = pointed;
        }

        const auto overwrite = common::text("report.overwrite");
        const auto overwriteButton = common::text("report.overwrite.button");
        if (drawLiveCopyRow({ .text = overwrite, .button = overwriteButton, .enabled = live, .mark = stale ? controls::Mark::Warning : controls::Mark::None }, live, pointed)) {
            drawn.liveCopy = ui::LiveCopyAction::Overwrite;
        }
        if (pointed) {
            drawn.pointed = ui::PointedRow{ .text = overwrite, .help = help("report.overwrite.help"), .warning = stale ? staleText : "", .invalid = false };
        }

        const auto open = common::text("report.open");
        const auto edit = common::text("report.edit");
        if (drawLiveCopyRow({ .text = edit, .button = open, .enabled = live }, live, pointed)) {
            drawn.liveCopy = ui::LiveCopyAction::Open;
        }
        if (pointed) {
            drawn.pointed = ui::PointedRow{ .text = edit, .help = help("report.edit.help"), .warning = {}, .invalid = false };
        }
        const auto folder = common::text("report.folder");
        if (drawLiveCopyRow({ .text = folder, .button = open, .enabled = live }, live, pointed)) {
            drawn.liveCopy = ui::LiveCopyAction::Show;
        }
        if (pointed) {
            drawn.pointed = ui::PointedRow{ .text = folder, .help = help("report.folder.help"), .warning = {}, .invalid = false };
        }
        // the sub-section's line, from under its heading to its last row, short of the rows
        const float rowsEnd = ImGui::GetCursorScreenPos().y;
        controls::drawSectionLine(headingLeft + look().space1, lineTop, rowsEnd - ImGui::GetStyle().ItemSpacing.y, headingLeft + look().space3 - look().space1);
        ImGui::Unindent(look().space3);

        drawn.pressActed = drawn.pressActed || drawn.liveCopy != ui::LiveCopyAction::None;
        ImGui::Unindent(look().space3);
    }

    /**
     * Whether a problem is a spec.json that cannot be read, installed or a live copy: an error of the file as a
     * whole, with no place in it. Its help line is in red, as a value that is invalid is.
     */
    bool isUnreadable(const model::Problem& problem)
    {
        return problem.severity == model::Severity::Error && problem.where.empty() && problem.path.empty() && !problem.place;
    }
}

namespace mods_config::ui
{
    /**
     * Draws the report of a config spec's mod into the content pane, from its top: a text of where its spec.json
     * is read from, its installed file or its live copy, and `No problems` for a config spec with none. Then the
     * section of its live copy, for a config spec of a folder, with the last read of the copy. Then its errors and its
     * warnings, each under its heading, which says how many there are, in red after the invalid mark or in amber after
     * the warning mark, and is left out with none. A problem is a row
     * set in a level under its heading, of the name of its row and its message, and an arrow where the room of a
     * Reset is for one on a row the menu shows: a row of a mod that is available. A press on such a row tells its
     * problem. Only the problem of a spec.json that cannot be read has its help line in red after the invalid mark.
     */
    ReportDrawn ConfigSpecReport::draw(const model::Mod& mod, LiveCopyRead* read)
    {
        F4CF_PERF_FUNCTION();
        ReportDrawn drawn;
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + look().space1);
        std::size_t errors = 0;
        for (const auto& problem : mod.problems) {
            errors += problem.severity == model::Severity::Error ? 1 : 0;
        }
        const auto warnings = mod.problems.size() - errors;
        const auto noProblems = mod.problems.empty() ? "\n" + common::text("report.noProblems") : std::string();
        if (!mod.liveCopy.empty()) {
            drawPageText(common::formatText("report.readFrom.liveCopy", mod.liveCopy) + noProblems);
        } else {
            const auto file = mod.folder.empty() ? common::text("report.readFrom.itsSpec") : std::format(R"(Data\ModsConfigFO4\Config\{}\spec.json)", mod.folder);
            drawPageText(common::formatText("report.readFrom", file) + noProblems);
        }
        if (!mod.folder.empty()) {
            drawLiveCopy(mod, read, _liveSpecFolded, drawn);
        }

        const bool available = mod.notAvailable.empty();
        for (const auto severity : { model::Severity::Error, model::Severity::Warning }) {
            const bool isError = severity == model::Severity::Error;
            const auto count = isError ? errors : warnings;
            if (count == 0) {
                continue;
            }
            auto& folded = isError ? _errorsFolded : _warningsFolded;
            const auto heading = pluralText(isError ? "developer.errors" : "developer.warnings", count, count);
            if (foldingHeading(isError ? "errors" : "warnings", heading, folded, drawn.pressActed, {}, isError ? controls::Mark::Error : controls::Mark::Warning)) {
                drawn.pointed = PointedRow{ .text = common::text(isError ? "report.errors" : "report.warnings"),
                    .help = common::text(isError ? "report.errors.help" : "report.warnings.help"),
                    .warning = {},
                    .invalid = false };
            }
            if (folded) {
                continue;
            }
            ImGui::Indent(look().space3);
            for (std::size_t place = 0; place < mod.problems.size(); ++place) {
                const auto& problem = mod.problems[place];
                if (problem.severity != severity) {
                    continue;
                }
                ImGui::PushID(static_cast<int>(place));
                const auto pos = ImGui::GetCursorScreenPos();
                const float width = controls::rowWidth();
                const bool pressed = ImGui::InvisibleButton("problem", ImVec2(width, look().controlHeight));
                const bool pointed = ImGui::IsItemHovered();
                controls::drawRowState();
                const bool goes = available && problem.place.has_value();
                const float right = pos.x + width - look().controlHeight - look().space2;
                if (goes) {
                    const float slotLeft = right + look().space2;
                    controls::drawFoldArrow(
                        ImVec2(std::floor(slotLeft + (look().controlHeight - controls::FOLD_ARROW_SIZE) * 0.5f), pos.y + (look().controlHeight - controls::FOLD_ARROW_SIZE) * 0.5f),
                        false,
                        colors().accent);
                    if (pressed) {
                        drawn.pressed = place;
                        drawn.pressActed = true;
                    }
                }
                // the message says "it" of its row, so the row's name is before it
                controls::drawText(pos.x + look().space3, right, pos.y, look().controlHeight, colors().accent, problem.row + ": " + problem.message);
                if (pointed) {
                    drawn.pointed = PointedRow{ .text = problem.row, .help = problemHelp(problem, goes), .warning = {}, .invalid = isUnreadable(problem) };
                }
                ImGui::PopID();
            }
            ImGui::Unindent(look().space3);
        }
        return drawn;
    }

    /**
     * Opens the headings of the problems again, and folds the sub-section of the live copy, as the menu is closed.
     */
    void ConfigSpecReport::reset()
    {
        _errorsFolded = false;
        _warningsFolded = false;
        _liveSpecFolded = true;
    }
}
