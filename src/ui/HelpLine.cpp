#include "HelpLine.h"

#include <array>

#include "Drawing.h"
#include "Theme.h"
#include "core/common/CommonUtils.h"
#include "core/imgui/controls/Footers.h"

namespace
{
    /**
     * The tag of when a change takes effect as the help line shows it, in the language loaded: `appliesTag` is its
     * name in every language, as devbench reads it.
     */
    std::string appliesTagText(const mods_config::model::Applies applies)
    {
        using mods_config::model::Applies;
        switch (applies) {
        case Applies::Live:
            return common::text("appliesTag.live");
        case Applies::Save:
            return common::text("appliesTag.save");
        case Applies::Restart:
            return common::text("appliesTag.restart");
        default:
            return {};
        }
    }
}

namespace mods_config::ui
{
    /**
     * The tag of when a setting's change takes effect, as the Help page tells it. None for one that is not known,
     * which most settings are, as every MCM setting.
     */
    std::string_view appliesTag(const model::Applies applies)
    {
        using model::Applies;
        switch (applies) {
        case Applies::Live:
            return "Live";
        case Applies::Save:
            return "Save";
        case Applies::Restart:
            return "Restart";
        case Applies::Unknown:
            break;
        }
        return {};
    }

    /**
     * Shows a row's text, who overrides its setting, its warning, the result of its action and its help, whether the
     * help is why its value is invalid, and when the change of its setting takes effect. A row with none of them is its text alone, which a row that
     * ends in an ellipsis has in full here. A mod sets a row in by spaces before its text: they are the page's.
     */
    void HelpLine::show(const PointedRow& row)
    {
        auto name = common::trim(std::string(row.text));
        if (!name.empty() && (!row.help.empty() || !row.warning.empty() || !row.result.empty() || !row.overridden.empty())) {
            name += ": ";
        }
        _name = std::move(name);
        // the override says why a change does nothing, which comes before what a warning says of a value
        _warning = row.overridden;
        if (!_warning.empty() && !row.warning.empty()) {
            _warning += ' ';
        }
        _warning += row.warning;
        if (!_warning.empty() && !row.help.empty()) {
            _warning += ' ';
        }
        _result = row.result;
        if (!_result.empty() && !row.help.empty()) {
            _result += ' ';
        }
        _help = row.help;
        _invalid = row.invalid && !_help.empty();
        _applies = row.applies;
    }

    void HelpLine::clear()
    {
        _name.clear();
        _warning.clear();
        _result.clear();
        _help.clear();
        _invalid = false;
        _applies.reset();
    }

    /**
     * What the line says while the ray is on no row: the status of the mod's editing session, and nothing
     * where there is none, as on the menu's front page. A status of changes that wait for a Save is pending,
     * one of changes that are invalid, or of a Save that failed, is invalid, and one of a Save that wrote a
     * change that takes effect after a restart is the Restart one.
     */
    void HelpLine::setStatus(const std::string_view status, const StatusLook look)
    {
        _status = status;
        _look = look;
    }

    /**
     * Draws the line from a place at the top of the footer, in the middle of the footer's height.
     * A setting whose change waits for a Save has the tag of when it takes effect first, its mark and its word in
     * amber, where it is known, and the text beside it.
     * The framework's `drawHelpText` fits it: two lines of body text at most. A help that needs a third is drawn
     * in the detail size, where three lines fit, and a longer one ends in an ellipsis. A warning is in amber after
     * the warning mark,
     * a result in green after the info mark, and why a row is invalid in red after the invalid mark.
     * With no row it is the status, in the muted color, in amber after the pending mark while changes wait
     * for a Save, in green after the Restart mark for a Save that wrote a change that takes effect after a
     * restart, or in red after the invalid mark while a change is invalid and for a Save that failed,
     * wrapped as a help is.
     */
    void HelpLine::draw(const ImVec2& at, const float lineWidth) const
    {
        const bool hasRow = !_name.empty() || !_warning.empty() || !_result.empty() || !_help.empty();
        const float middle = at.y + theme::FOOTER_HEIGHT * 0.5f;
        auto pos = at;
        float width = lineWidth;
        if (const auto tag = this->tag(); !tag.empty()) {
            const auto shown = appliesTagText(*_applies);
            drawAppliesTag(pos.x, middle, *_applies, shown);
            const float tagRoom = appliesTagWidth(shown) + look().space3;
            pos.x += tagRoom;
            width -= tagRoom;
        }
        if (!hasRow && _look == StatusLook::Pending) {
            constexpr float MARK_WIDTH = 10.0f;
            controls::drawDot(ImVec2(pos.x + MARK_WIDTH * 0.5f, middle), colors().warning);
            const float left = pos.x + MARK_WIDTH + look().space2;
            controls::drawText(left, pos.x + width, middle - look().controlHeight * 0.5f, look().controlHeight, colors().warning, _status);
            return;
        }
        if (!hasRow && _look == StatusLook::Restart) {
            drawRestartMark(pos.x, middle);
            const float left = pos.x + restartMarkWidth() + look().space2;
            controls::drawText(left, pos.x + width, middle - look().controlHeight * 0.5f, look().controlHeight, colors().accent, _status);
            return;
        }
        const bool invalid = hasRow ? _invalid : _look == StatusLook::Invalid;
        const auto mark = invalid ? controls::Mark::Error : !_warning.empty() ? controls::Mark::Warning : hasRow && !_result.empty() ? controls::Mark::Info : controls::Mark::None;
        const std::array pieces{ controls::TextPiece{ .text = _name, .color = colors().accent },
            controls::TextPiece{ .text = {}, .color = colors().warning, .mark = mark },
            controls::TextPiece{ .text = _warning, .color = colors().warning },
            controls::TextPiece{ .text = hasRow && !invalid ? std::string_view(_result) : std::string_view(), .color = colors().accent },
            controls::TextPiece{ .text = hasRow ? _help : _status, .color = invalid ? colors().error : colors().muted } };
        controls::drawHelpText(pieces, ImRect(pos.x, pos.y, pos.x + width, pos.y + theme::FOOTER_HEIGHT));
    }

    /**
     * The tag of when the change of the line's row takes effect: empty with no row, for a row that is no setting
     * that is set, and for one where it is not known.
     */
    std::string_view HelpLine::tag() const
    {
        const bool hasRow = !_name.empty() || !_warning.empty() || !_result.empty() || !_help.empty();
        return hasRow && _applies ? appliesTag(*_applies) : std::string_view();
    }

    /**
     * The text of the line's row, as it is shown before it is wrapped and cut, without the warning mark.
     * Empty with no row.
     */
    std::string HelpLine::text() const
    {
        return _name + _warning + (_invalid ? std::string() : _result) + _help;
    }
}
