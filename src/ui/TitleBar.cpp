#include "TitleBar.h"

#include <array>
#include <string_view>
#include <variant>

#include "Drawing.h"
#include "Theme.h"
#include "core/imgui/controls/TitleBars.h"
#include "core/perf/Perf.h"

namespace
{
    using namespace mods_config;

    // the title bar's Help, and what it says after its mark until the player first opens it
    constexpr auto HELP_MARK = "?";
    constexpr auto HELP_LABEL = "titleBar.help";

    // the key of what the last crumb has after its name while the page has only its rows that match
    constexpr auto FILTERED = "titleBar.filtered";

    /**
     * A title bar's button of the panel: what it is, the framework's button the bar draws for it, whose name is its ID
     * in every language, and the keys of its name and of what the help line says of it.
     */
    struct PanelButton
    {
        ui::TitleButton button;
        controls::TitleButton drawn;
        const char* name;
        const char* help;
    };

    // from the right of the bar, as the framework's buttons are
    constexpr std::array PANEL_BUTTONS{ PanelButton{ ui::TitleButton::Close, { .name = "Close", .icon = controls::Icon::Cross }, "titleBar.close", "titleBar.close.help" },
        PanelButton{ ui::TitleButton::Minimize, { .name = "Minimize", .icon = controls::Icon::Minimize }, "titleBar.minimize", "titleBar.minimize.help" },
        PanelButton{ ui::TitleButton::Help, { .name = "Help", .text = HELP_MARK }, "titleBar.help", "titleBar.help.help" } };
}

namespace mods_config::ui
{
    /**
     * Draws the breadcrumbs and the Help, Minimize and Close buttons, as the framework's title bar. The crumbs after the
     * menu's shorten to fit; the Developer crumb before a report keeps its width. Help stands out while it is
     * highlighted, and is wider, so the crumbs end sooner. The last crumb of a filtered page says so after its name.
     * Returns the place of the pressed crumb in the list, the pressed button and the hovered help.
     */
    TitleBarDrawn drawTitleBar(const std::vector<Crumb>& crumbs, const bool highlightHelp)
    {
        F4CF_PERF_FUNCTION();
        std::vector<controls::Crumb> barCrumbs;
        barCrumbs.reserve(crumbs.size());
        for (const auto& crumb : crumbs) {
            // a crumb that goes to a section of the front page, as Developer before a report, keeps its width
            const bool shortens = !crumb.target || std::holds_alternative<Selection>(*crumb.target);
            barCrumbs.push_back({ .text = crumb.text, .look = crumb.look, .shortens = shortens });
        }
        const auto helpLabel = common::text(HELP_LABEL);
        const auto filteredText = common::text(FILTERED);
        std::array<controls::TitleButton, PANEL_BUTTONS.size()> buttons;
        for (std::size_t place = 0; place < buttons.size(); ++place) {
            buttons[place] = PANEL_BUTTONS[place].drawn;
            if (highlightHelp && PANEL_BUTTONS[place].button == TitleButton::Help) {
                buttons[place].highlightText = helpLabel;
            }
        }
        // the menu's crumb alone never says it is filtered
        const bool filtered = crumbs.size() > 1 && crumbs.back().filtered;

        const auto bar = controls::titleBar(
            { .crumbs = barCrumbs, .buttons = buttons, .suffix = filtered ? std::string_view(filteredText) : std::string_view(), .height = theme::TITLEBAR_HEIGHT });
        TitleBarDrawn drawn{ .pressed = bar.pressedCrumb };
        if (bar.pressedButton) {
            drawn.pressedButton = PANEL_BUTTONS[*bar.pressedButton].button;
        }
        if (bar.pointedButton) {
            const auto& button = PANEL_BUTTONS[*bar.pointedButton];
            drawn.pointed = PointedRow{ .text = common::text(button.name), .help = common::text(button.help) };
        }
        return drawn;
    }
}
