#include "FrontPage.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <random>
#include <string_view>
#include <utility>

#include <imgui.h>

#include "Drawing.h"
#include "PageRows.h"
#include "Targets.h"
#include "Theme.h"
#include "core/perf/Perf.h"

namespace
{
    using namespace mods_config;

    // the width of a quick launch button, in the panel's pixels
    constexpr float BUTTON_WIDTH = 160.0f;

    // the box of Menu settings' gear, and of the dot before the overview's status
    constexpr float GEAR_SIZE = 20.0f;
    constexpr float STATUS_DOT_SIZE = 8.0f;

    // the headings of the sections, and their help
    constexpr auto QUICK_LAUNCH = "frontPage.quickLaunch";
    constexpr auto QUICK_LAUNCH_HELP = "frontPage.quickLaunch.help";
    constexpr auto RECENT = "frontPage.recent";
    constexpr auto RECENT_HELP = "frontPage.recent.help";
    constexpr auto NOTICES = "frontPage.notices";
    constexpr auto NOTICES_HELP = "frontPage.notices.help";

    /**
     * A heading that folds at the cursor, as wide as the page: a press folds or opens it. Tells its text and
     * help while the ray is on it, and whether a press did something.
     */
    void foldingHeading(const char* text, const char* help, bool& folded, ui::FrontPageDrawn& drawn)
    {
        const auto pos = ImGui::GetCursorScreenPos();
        const float width = controls::rowWidth();
        const auto row = controls::addFoldingRow(text, folded);
        drawn.pressActed = drawn.pressActed || row.pressed;
        controls::drawFoldingHeading(text, pos, width, folded, {});
        if (row.pointed) {
            drawn.pointed = ui::PointedRow{ .text = text, .help = help };
        }
    }

    /**
     * Texts as one list, each after the one before it as the panel's language joins two: `a, b, c`.
     */
    std::string listed(const std::vector<std::string>& texts)
    {
        std::string list;
        for (const auto& text : texts) {
            list = list.empty() ? text : common::formatText("frontPage.overview.list", list, text);
        }
        return list;
    }

    /**
     * The overview of the mods on one line, in the room from left to right: how many of each kind in muted green, a
     * rule bar, then after a dot of its color All loaded in green, or how many need attention in amber, the mods that
     * are not available and those whose saved changes wait for a restart, which ends in an ellipsis where it does not fit.
     */
    void drawOverview(const float left, const float right, const float top, const std::vector<ui::FrontPageMod>& mods)
    {
        std::size_t mcm = 0;
        std::size_t configSpecs = 0;
        std::size_t notAvailable = 0;
        std::size_t restarts = 0;
        for (const auto& mod : mods) {
            ++(mod.source == model::Source::Mcm ? mcm : configSpecs);
            notAvailable += mod.notAvailable.empty() ? 0 : 1;
            restarts += mod.savedRestartCount > 0 ? 1 : 0;
        }
        auto counts = common::pluralText("frontPage.overview.mods", mods.size(), mods.size());
        std::vector<std::string> kinds;
        if (mcm > 0) {
            kinds.push_back(common::formatText("frontPage.overview.mcm", mcm));
        }
        if (configSpecs > 0) {
            kinds.push_back(common::formatText("frontPage.overview.configSpec", configSpecs));
        }
        if (!kinds.empty()) {
            counts = common::formatText("frontPage.overview.kinds", counts, listed(kinds));
        }
        std::vector<std::string> attention;
        if (notAvailable > 0) {
            attention.push_back(common::pluralText("frontPage.overview.notAvailable", notAvailable, notAvailable));
        }
        if (restarts > 0) {
            attention.push_back(common::pluralText("frontPage.overview.restart", restarts, restarts));
        }
        const auto status = attention.empty() ? common::text("frontPage.overview.allLoaded") : listed(attention);
        const auto statusColor = attention.empty() ? colors().accent : colors().warning;

        const float height = look().controlHeight;
        float x = left;
        controls::drawText(x, right, top, height, colors().muted, counts);
        x += controls::textWidth(counts) + look().space2;
        constexpr std::string_view BAR = "|";
        controls::drawText(x, right, top, height, colors().rule, BAR);
        x += controls::textWidth(BAR) + look().space2;
        if (x + STATUS_DOT_SIZE >= right) {
            return;
        }
        ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(x + STATUS_DOT_SIZE * 0.5f, top + height * 0.5f), STATUS_DOT_SIZE * 0.5f, statusColor);
        x += STATUS_DOT_SIZE + look().space1 + look().space1 * 0.5f;
        controls::drawText(x, right, top, height, statusColor, status);
    }

    /**
     * Menu settings at the right of the first line: a secondary button as wide as its gear and its text. Tells whether
     * the ray is on it; returns whether it was pressed.
     */
    bool menuSettingsButton(const float right, const float top, bool& pointed)
    {
        const auto label = common::text("frontPage.menuSettings");
        const float width = std::ceil(GEAR_SIZE + look().space2 + controls::textWidth(label) + look().space3 * 2.0f);
        const ImRect box(right - width, top, right, top + look().controlHeight);
        ImGui::SetCursorScreenPos(box.Min);
        const bool pressed = ImGui::InvisibleButton("menuSettings", box.GetSize());
        controls::targets().add(controls::target::BUTTON, label, box);
        pointed = ImGui::IsItemHovered();
        const auto color = controls::drawButtonFrame(box, pointed, ImGui::IsItemActive(), controls::Tone::Normal);
        const float left = box.Min.x + look().space3;
        controls::drawIcon(controls::Icon::Gear, ImVec2(left + GEAR_SIZE * 0.5f, box.GetCenter().y), color, GEAR_SIZE);
        controls::drawText(left + GEAR_SIZE + look().space2, box.Max.x - look().space3, box.Min.y, box.GetHeight(), color, label);
        return pressed;
    }

    /**
     * A notice of the menu's front page at the cursor that the game has to be restarted: the Restart mark, and
     * after it the text in green, wrapped in the rest of the page's width. It is in from the edges of the page,
     * as its texts are.
     */
    void restartNotice(const std::string_view text)
    {
        const auto pos = ImGui::GetCursorScreenPos();
        ui::drawRestartMark(pos.x + controls::headingTextInset(), pos.y + ImGui::GetFontSize() * 0.5f);
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + controls::headingTextInset() + ui::restartMarkWidth() + look().space2);
        ImGui::PushStyleColor(ImGuiCol_Text, colors().accent);
        controls::paragraph(text, ImGui::GetContentRegionAvail().x - look().space2);
        ImGui::PopStyleColor();
    }

    /**
     * A row of the quick launch section, laid out as a setting's row: set in a level under its heading, the mod's
     * name, and its button in the control column, which says its own text or Open. The whole row is pressed, so the
     * button is only drawn. A disabled row is drawn so, and a press on it does nothing.
     * Tells whether the ray is on the row.
     */
    bool quickLaunchRow(const ui::QuickLaunchEntry& entry, bool& pointed)
    {
        ImGui::Indent(look().space3);
        const auto pos = ImGui::GetCursorScreenPos();
        const float width = controls::rowWidth();
        const bool enabled = entry.notAvailable.empty();
        ImGui::BeginDisabled(!enabled);
        const bool pressed = ImGui::InvisibleButton(entry.name.c_str(), ImVec2(width, look().controlHeight));
        pointed = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled);
        controls::drawRowState();

        // the button ends where a setting's control does, before the room of its Reset
        const float buttonRight = pos.x + width - look().controlHeight - look().space2;
        const float buttonLeft = buttonRight - BUTTON_WIDTH;
        controls::drawOutline(ImVec2(buttonLeft, pos.y), ImVec2(buttonRight, pos.y + look().controlHeight), colors().frameBorder);
        const auto label = entry.buttonText.empty() ? common::text("frontPage.open") : entry.buttonText;
        controls::drawTextIn(ImRect(buttonLeft, pos.y, buttonRight, pos.y + look().controlHeight), label, colors().accent, 0.5f, look().space3);

        controls::drawText(pos.x + look().space3, buttonLeft - look().space3, pos.y, look().controlHeight, colors().accent, entry.name);
        ImGui::EndDisabled();
        ImGui::Unindent(look().space3);
        return pressed && enabled;
    }

    /**
     * A row of the recent section, set in a level under its heading: the mod's name, then after a dot in muted green
     * the page it opens at, and the arrow of a row that opens in the room of a setting's Reset. The whole row is
     * pressed. Tells whether the ray is on the row; returns whether it was pressed.
     */
    bool recentRow(const ui::RecentRow& recent, const std::size_t place, bool& pointed)
    {
        ImGui::Indent(look().space3);
        ImGui::PushID(static_cast<int>(place));
        const auto pos = ImGui::GetCursorScreenPos();
        const float width = controls::rowWidth();
        const bool pressed = ImGui::InvisibleButton("recent", ImVec2(width, look().controlHeight));
        pointed = ImGui::IsItemHovered();
        controls::drawRowState();

        const float slotLeft = pos.x + width - look().controlHeight;
        controls::drawFoldArrow(
            ImVec2(std::floor(slotLeft + (look().controlHeight - controls::FOLD_ARROW_SIZE) * 0.5f), pos.y + (look().controlHeight - controls::FOLD_ARROW_SIZE) * 0.5f),
            false,
            colors().accent);
        const auto page = recent.page.empty() ? std::string() : common::formatText("frontPage.recent.page", recent.page);
        const std::array pieces{ controls::TextPiece{ .text = recent.displayName, .color = colors().accent },
            controls::TextPiece{ .text = page.empty() ? std::string_view() : std::string_view(" "), .color = colors().muted },
            controls::TextPiece{ .text = page, .color = colors().muted } };
        controls::drawTextLine(pos.x + look().space3, slotLeft - look().space2, pos.y, look().controlHeight, pieces);
        ImGui::PopID();
        ImGui::Unindent(look().space3);
        return pressed;
    }
}

namespace mods_config::ui
{
    /**
     * The quick launch entries the front page lists, each with what opens it.
     */
    void FrontPage::setQuickLaunch(std::vector<QuickLaunchEntry> entries)
    {
        _quickLaunch = std::move(entries);
    }

    /**
     * The tips the page can end with, each of a control the config has: the one it shows is picked as the menu opens.
     */
    void FrontPage::setTips(std::vector<std::string> tips)
    {
        _tips = std::move(tips);
    }

    /**
     * Draws the menu's first line, the overview with Menu settings, then its quick launch entries, the mods opened last,
     * and the restart notices and unavailable mods. Empty sections are omitted. The heading of each section folds: a
     * press on it folds or opens it, a press on a quick launch entry opens it, and one on a recent mod or Menu settings
     * asks to show it. The Tips section is drawn on its own, after the Developer section.
     * Returns the row the ray is on, whether a press did something here, and what a press asks the panel to show.
     */
    FrontPageDrawn FrontPage::draw(const std::vector<FrontPageMod>& mods, const std::vector<RecentRow>& recent)
    {
        F4CF_PERF_FUNCTION();
        FrontPageDrawn drawn;
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + look().space1);
        const auto linePos = ImGui::GetCursorScreenPos();
        const float lineRight = linePos.x + controls::rowWidth() - look().space2;
        bool onMenuSettings = false;
        drawn.menuSettings = menuSettingsButton(lineRight, linePos.y, onMenuSettings);
        const float buttonLeft = ImGui::GetItemRectMin().x;
        drawOverview(linePos.x + controls::headingTextInset(), buttonLeft - look().space3, linePos.y, mods);
        if (onMenuSettings) {
            drawn.pointed = PointedRow{ .text = common::text("frontPage.menuSettings"), .help = common::text("frontPage.menuSettings.help") };
        }

        if (!_quickLaunch.empty()) {
            foldingHeading(common::text(QUICK_LAUNCH).c_str(), common::text(QUICK_LAUNCH_HELP).c_str(), _quickLaunchFolded, drawn);
        }
        if (!_quickLaunchFolded) {
            for (const auto& entry : _quickLaunch) {
                bool onRow = false;
                if (quickLaunchRow(entry, onRow)) {
                    _result = entry.open();
                    _resultOf = entry.name;
                    drawn.pressActed = true;
                }
                if (!onRow) {
                    continue;
                }
                drawn.pointed = PointedRow{ .text = entry.name, .help = entry.notAvailable.empty() ? entry.help : entry.notAvailable };
                if (_resultOf == entry.name && !_result.message.empty()) {
                    if (_result.failed) {
                        drawn.pointed->help = _result.message;
                        drawn.pointed->invalid = true;
                    } else {
                        drawn.pointed->result = _result.message;
                    }
                }
            }
        }

        if (!recent.empty()) {
            foldingHeading(common::text(RECENT).c_str(), common::text(RECENT_HELP).c_str(), _recentFolded, drawn);
        }
        if (!_recentFolded) {
            for (std::size_t place = 0; place < recent.size(); ++place) {
                const auto& row = recent[place];
                bool onRow = false;
                if (recentRow(row, place, onRow)) {
                    drawn.opened = row.opens;
                }
                if (onRow) {
                    const auto help = !row.page.empty() ? common::formatText("frontPage.recent.page.help", row.page)
                                      : row.pageGone    ? common::text("frontPage.recent.pageGone.help")
                                                        : common::text("frontPage.recent.frontPage.help");
                    drawn.pointed = PointedRow{ .text = std::string(row.displayName), .help = help };
                }
            }
        }

        const bool hasNotices = std::ranges::any_of(mods, [](const FrontPageMod& mod) {
            return mod.savedRestartCount > 0 || !mod.notAvailable.empty();
        });
        if (!hasNotices) {
            return drawn;
        }
        foldingHeading(common::text(NOTICES).c_str(), common::text(NOTICES_HELP).c_str(), _noticesFolded, drawn);
        if (_noticesFolded) {
            return drawn;
        }
        for (const auto& mod : mods) {
            const auto restarts = mod.savedRestartCount;
            if (restarts > 0) {
                restartNotice(common::pluralText("frontPage.restart", restarts, mod.displayName, restarts));
            }
        }
        for (const auto& mod : mods) {
            if (!mod.notAvailable.empty()) {
                drawPageText(common::formatText("frontPage.notAvailable", mod.displayName, mod.notAvailable));
            }
        }
        return drawn;
    }

    /**
     * The tips the page shows, picked as the menu opened: two that differ, one with a single tip, and none with no tips.
     */
    std::vector<std::string_view> FrontPage::shownTips() const
    {
        if (_tips.empty()) {
            return {};
        }
        const std::size_t first = _tipPick % _tips.size();
        if (_tips.size() == 1) {
            return { _tips[first] };
        }
        const std::size_t second = (first + 1 + _secondTipPick % (_tips.size() - 1)) % _tips.size();
        return { _tips[first], _tips[second] };
    }

    /**
     * The page's last section at the cursor: the Tips heading, which does not fold, as high as a heading that folds, then
     * a line for each tip shown, the info mark and the tip in muted green, wrapped in the page's width. Nothing with no tips.
     */
    void FrontPage::drawTip() const
    {
        const auto shown = shownTips();
        if (shown.empty()) {
            return;
        }
        controls::sectionHeading(common::text("frontPage.tips"), ImGui::GetCursorScreenPos().x + controls::rowWidth(), {}, look().controlHeight);
        for (const auto tip : shown) {
            const auto pos = ImGui::GetCursorScreenPos();
            const float left = pos.x + controls::headingTextInset();
            controls::drawInfoMark(ImVec2(left + controls::MARK_WIDTH * 0.5f, pos.y + ImGui::GetFontSize() * 0.5f));
            const float textLeft = left + controls::MARK_WIDTH + look().space2;
            const std::array pieces{ controls::TextPiece{ .text = tip, .color = colors().muted } };
            const float width = pos.x + controls::rowWidth() - look().space2 - textLeft;
            const float height = controls::drawWrappedText(pieces, controls::TextAlign::Left, ImVec2(textLeft, pos.y), width);
            ImGui::Dummy(ImVec2(0.0f, height));
        }
    }

    /**
     * Opens the sections again, forgets the result of the last press on an entry, and picks the tips the page ends with,
     * as the menu is closed or opened.
     */
    void FrontPage::reset()
    {
        _quickLaunchFolded = false;
        _recentFolded = false;
        _noticesFolded = false;
        _resultOf.clear();
        _result = {};
        static std::mt19937 random{ std::random_device{}() };
        _tipPick = random();
        _secondTipPick = random();
    }
}
