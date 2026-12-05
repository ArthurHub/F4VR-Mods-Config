#include "HelpPage.h"

#include <array>
#include <string>
#include <string_view>

#include <imgui.h>

#include "Drawing.h"
#include "Theme.h"
#include "core/perf/Perf.h"

namespace
{
    using namespace mods_config;

    // the column of a line's mark, as wide as the largest mark, and the space after it
    constexpr float MARK_COLUMN = 20.0f;

    // the part of their size the Reset and the Discard icon are drawn at in the column, from their box of 24
    constexpr float ICON_SCALE = MARK_COLUMN / 24.0f;

    /**
     * The mark a line of the page starts with, as its row draws it.
     */
    enum class LineMark : std::uint8_t
    {
        None,
        Live,
        Save,
        Restart,
        NoMark,
        Discard,
        Reset,
        Invalid,
        Warning,
        Info,
    };

    /**
     * The color of a line's name, which is read from the theme as the line is drawn: the accent, the warning's and the
     * error's as a value has them, and the accent as a disabled row has it.
     */
    enum class NameColor : std::uint8_t
    {
        Accent,
        Warning,
        Error,
        Disabled,
    };

    /**
     * A line of the page: its name in its color, its text, and the mark it starts with.
     */
    struct PageLine
    {
        std::string_view name;
        std::string_view text;
        LineMark mark = LineMark::None;
        NameColor nameColor = NameColor::Accent;
    };

    /**
     * The color of a line's name in the theme that is set. A disabled row's is the accent at the theme's disabled
     * opacity, as `BeginDisabled` draws it.
     */
    ImU32 nameColorOf(const NameColor color)
    {
        switch (color) {
        case NameColor::Warning:
            return colors().warning;
        case NameColor::Error:
            return colors().error;
        case NameColor::Disabled: {
            const auto& accent = look().accent;
            return ImGui::ColorConvertFloat4ToU32(ImVec4(accent.r, accent.g, accent.b, accent.a * look().disabledOpacity));
        }
        case NameColor::Accent:
            break;
        }
        return colors().accent;
    }

    /**
     * Draws a line's mark in the middle of its column.
     */
    void drawLineMark(const LineMark mark, const ImVec2& center)
    {
        switch (mark) {
        case LineMark::Live:
            ui::drawAppliesMark(model::Applies::Live, center);
            break;
        case LineMark::Save:
            ui::drawAppliesMark(model::Applies::Save, center);
            break;
        case LineMark::Restart:
            ui::drawAppliesMark(model::Applies::Restart, center);
            break;
        case LineMark::NoMark:
            ui::drawAppliesMark(model::Applies::Unknown, center);
            break;
        case LineMark::Discard:
            controls::drawUndoIcon(center, ICON_SCALE);
            break;
        case LineMark::Reset:
            controls::drawResetIcon(center, ICON_SCALE);
            break;
        case LineMark::Invalid:
            controls::drawErrorMark(center);
            break;
        case LineMark::Warning:
            controls::drawWarningMark(center);
            break;
        case LineMark::Info:
            controls::drawInfoMark(center);
            break;
        default:
            break;
        }
    }

    /**
     * A line of the page as the help line has a row's help, `Name: text`, wrapped to the page's width with as many lines
     * as it needs. A line with a mark has it first, in a column of its own, `space-2` before the name.
     */
    void drawLine(const PageLine& line)
    {
        const auto pos = ImGui::GetCursorScreenPos();
        const float markRoom = line.mark != LineMark::None ? MARK_COLUMN + look().space2 : 0.0f;
        const float left = pos.x + controls::headingTextInset();
        const float width = ImGui::GetContentRegionAvail().x - controls::headingTextInset() - look().space2 - markRoom;
        const auto label = std::string(line.name) + ": ";
        const std::array pieces{ controls::TextPiece{ .text = label, .color = nameColorOf(line.nameColor) }, controls::TextPiece{ .text = line.text, .color = colors().muted } };
        const int lines = controls::countTextLines(pieces, width);
        if (line.mark != LineMark::None) {
            drawLineMark(line.mark, ImVec2(left + MARK_COLUMN * 0.5f, pos.y + ImGui::GetFontSize() * 0.5f));
        }
        controls::drawTextPieces(pieces, ImVec2(left + markRoom, pos.y), width, lines);
        ImGui::Dummy(ImVec2(width, static_cast<float>(lines) * ImGui::GetFontSize()));
    }

    /**
     * The heading of a section of the page, which does not fold: `space-2` under the line before it, and a row of a
     * control's height with its text in the middle, right above its first line, as the design system's heading is. The page's lines are as tall as
     * their text, so it does not take that room from the rows around it as a heading on a mod's page does.
     */
    void drawHeading(const std::string_view heading)
    {
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + look().space2);
        controls::sectionHeading(heading, ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x, {}, look().controlHeight);
        // the first line starts under the heading's row, with no spacing of its own
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() - ImGui::GetStyle().ItemSpacing.y);
    }

    /**
     * A section of the page: its heading and its lines, whose names and texts are keys of the panel's texts.
     */
    void drawSection(const std::string_view heading, const auto& lines)
    {
        drawHeading(heading);
        for (const auto& line : lines) {
            const auto name = common::text(line.name);
            const auto text = common::text(line.text);
            drawLine({ .name = name, .text = text, .mark = line.mark, .nameColor = line.nameColor });
        }
    }

    const std::array CHANGES{
        PageLine{ .name = "helpPage.changes.save", .text = "helpPage.changes.save.text" },
        PageLine{ .name = "helpPage.changes.undo", .text = "helpPage.changes.undo.text", .mark = LineMark::Discard },
        PageLine{ .name = "helpPage.changes.reset", .text = "helpPage.changes.reset.text", .mark = LineMark::Reset },
        PageLine{ .name = "helpPage.changes.buttons", .text = "helpPage.changes.buttons.text" },
        PageLine{ .name = "helpPage.changes.applies", .text = "helpPage.changes.applies.text" },
        PageLine{ .name = "helpPage.changes.live", .text = "helpPage.changes.live.text", .mark = LineMark::Live },
        PageLine{ .name = "helpPage.changes.onSave", .text = "helpPage.changes.onSave.text", .mark = LineMark::Save },
        PageLine{ .name = "helpPage.changes.restart", .text = "helpPage.changes.restart.text", .mark = LineMark::Restart },
        PageLine{ .name = "helpPage.changes.noMark", .text = "helpPage.changes.noMark.text", .mark = LineMark::NoMark },
    };

    const std::array SEARCH{
        PageLine{ .name = "helpPage.search.search", .text = "helpPage.search.search.text" },
        PageLine{ .name = "helpPage.search.filtered", .text = "helpPage.search.filtered.text" },
        PageLine{ .name = "helpPage.search.clear", .text = "helpPage.search.clear.text" },
    };

    const std::array MARKS{
        PageLine{ .name = "helpPage.marks.amber", .text = "helpPage.marks.amber.text", .nameColor = NameColor::Warning },
        PageLine{ .name = "helpPage.marks.red", .text = "helpPage.marks.red.text", .mark = LineMark::Invalid, .nameColor = NameColor::Error },
        PageLine{ .name = "helpPage.marks.warning", .text = "helpPage.marks.warning.text", .mark = LineMark::Warning },
        PageLine{ .name = "helpPage.marks.result", .text = "helpPage.marks.result.text", .mark = LineMark::Info },
        PageLine{ .name = "helpPage.marks.greyed", .text = "helpPage.marks.greyed.text", .nameColor = NameColor::Disabled },
    };

    const std::array MCM{
        PageLine{ .name = "helpPage.mcm.tag", .text = "helpPage.mcm.tag.text" },
        PageLine{ .name = "helpPage.mcm.keepRevert", .text = "helpPage.mcm.keepRevert.text" },
    };
}

namespace mods_config::ui
{
    /**
     * Draws the Help page as the design system's FullPanelHelp has it: its introduction, then five sections that do not
     * fold, Navigation with the controls of the player's config the menu gives, Search, Changes, Marks, and what differs
     * from MCM's menu. Each line is `Name: text`, its name green or in the color it tells, after its mark where it has one.
     */
    void drawHelpPage(const std::vector<ControlHelp>& controls)
    {
        F4CF_PERF_FUNCTION();
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + look().space1);
        drawPageText(common::text("helpPage.intro"));
        drawHeading(common::text("helpPage.navigation"));
        for (const auto& control : controls) {
            drawLine({ .name = control.name, .text = control.text });
        }
        drawSection(common::text("helpPage.search"), SEARCH);
        drawSection(common::text("helpPage.changes"), CHANGES);
        drawSection(common::text("helpPage.marks"), MARKS);
        drawSection(common::text("helpPage.mcm"), MCM);
    }
}
