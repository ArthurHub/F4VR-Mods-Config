#include "Developer.h"

#include <array>
#include <cmath>
#include <format>
#include <string_view>

#include <imgui.h>

#include "Drawing.h"
#include "PageRows.h"
#include "Plural.h"
#include "Theme.h"
#include "core/common/CommonUtils.h"
#include "core/imgui/controls/Choices.h"
#include "core/perf/Perf.h"

namespace
{
    using namespace mods_config;

    // the options of the filter, as Mods Config FO4 VR's settings have them, by the keys of their texts: the third is
    // the name of its Config spec
    constexpr std::array FILTER_OPTIONS{ "ownSpec.developer.showConfigSpecs.needingAttention", "ownSpec.developer.showConfigSpecs.all" };

    /**
     * What a config spec's row tells: how many errors and warnings it has, and whether it is not loaded, as one that
     * cannot be read is, or not available, as one whose required plugins are not loaded is.
     */
    struct ConfigSpecState
    {
        std::size_t errors = 0;
        std::size_t warnings = 0;
        bool notLoaded = false;
        bool notAvailable = false;
    };

    ConfigSpecState stateOf(const model::Mod& mod)
    {
        ConfigSpecState state;
        for (const auto& problem : mod.problems) {
            (problem.severity == model::Severity::Error ? state.errors : state.warnings) += 1;
        }
        state.notLoaded = !mod.notAvailable.empty() && state.errors > 0;
        state.notAvailable = !mod.notAvailable.empty() && !state.notLoaded;
        return state;
    }

    /**
     * A count of errors, `1 error`, `2 errors`, or of warnings.
     */
    std::string errorsText(const std::size_t count)
    {
        return pluralText("developer.errors", count, count);
    }

    std::string warningsText(const std::size_t count)
    {
        return pluralText("developer.warnings", count, count);
    }

    /**
     * The places of the config specs the filter lists, among the mods, in their order, and how many config specs there
     * are. A config spec needs attention while it has an error or a warning, is not loaded, or is read from its live
     * copy.
     */
    std::vector<std::size_t> listedConfigSpecs(const std::vector<model::Mod>& mods, const ui::DeveloperView& view, std::size_t& configSpecs)
    {
        std::vector<std::size_t> listed;
        configSpecs = 0;
        const auto configSpec = common::str_tolower(view.configSpec);
        for (std::size_t place = 0; place < mods.size(); ++place) {
            const auto& mod = mods[place];
            if (mod.source != model::Source::ConfigSpec) {
                continue;
            }
            ++configSpecs;
            const auto state = stateOf(mod);
            const bool shown = view.show == ui::ShowConfigSpecs::All ||
                               (view.show == ui::ShowConfigSpecs::NeedingAttention && (state.errors > 0 || state.warnings > 0 || state.notLoaded || !mod.liveCopy.empty())) ||
                               (view.show == ui::ShowConfigSpecs::OnlyOne && common::str_tolower(mod.name) == configSpec);
            if (shown) {
                listed.push_back(place);
            }
        }
        return listed;
    }

    /**
     * The mod the settings name as their Config spec. None for a name of no config spec.
     */
    const model::Mod* namedConfigSpec(const std::vector<model::Mod>& mods, const std::string& name)
    {
        const auto lower = common::str_tolower(name);
        for (const auto& mod : mods) {
            if (mod.source == model::Source::ConfigSpec && !name.empty() && common::str_tolower(mod.name) == lower) {
                return &mod;
            }
        }
        return nullptr;
    }

    /**
     * The counts of errors and warnings, each with its mark, of those there are.
     */
    std::vector<controls::MarkedCount> problemCounts(const std::size_t errors, const std::size_t warnings)
    {
        std::vector<controls::MarkedCount> counts;
        if (errors > 0) {
            counts.push_back({ .mark = controls::CountMark::Error, .text = errorsText(errors), .color = colors().error });
        }
        if (warnings > 0) {
            counts.push_back({ .mark = controls::CountMark::Warning, .text = warningsText(warnings), .color = colors().warning });
        }
        return counts;
    }

    /**
     * What the help line says of a config spec's row: that it is read from its live copy, then why it is not loaded,
     * as an error is told, why it is not available, or its errors and its warnings.
     */
    ui::PointedRow configSpecHelp(const model::Mod& mod, const ConfigSpecState& state)
    {
        // its sentences, each after the one before with a space
        std::string help = mod.liveCopy.empty() ? std::string() : common::text("developer.row.live");
        const auto add = [&help](const std::string& sentence) {
            help += (help.empty() ? "" : " ") + sentence;
        };
        bool invalid = false;
        if (state.notLoaded) {
            add(std::ranges::find(mod.problems, model::Severity::Error, &model::Problem::severity)->message);
            invalid = true;
        } else if (state.notAvailable) {
            add(common::formatText("developer.row.notAvailable", mod.notAvailable));
        } else if (state.errors == 0 && state.warnings == 0) {
            add(common::text("developer.row.noProblems"));
        } else {
            if (state.errors > 0) {
                add(common::formatText("developer.row.errors", errorsText(state.errors)));
            }
            if (state.warnings > 0) {
                add(common::formatText("developer.row.warnings", warningsText(state.warnings)));
            }
        }
        add(common::text("developer.row.opens"));
        return { .text = mod.displayName, .help = std::move(help), .warning = {}, .invalid = invalid };
    }
}

namespace mods_config::ui
{
    /**
     * Draws the section at the cursor, as the design system's Developer has it.
     * Its heading folds, and folded it says the errors and the warnings of the config specs it lists. A press on it
     * folds or opens it, which changes the view.
     * Its first row is the filter: `Show`, with how many of the config specs it lists, and a stepper of Needing
     * attention, All and the name of the settings' Config spec, for Only one, which a press or the thumbstick
     * steps, as any stepper. A Config spec that names no config spec has no option.
     * Then a row for each config spec the filter lists, in the order of the mods: its name, the `Live copy` tag while
     * it is read from its live copy, and its errors and its warnings, `No problems`, `Not loaded` in red after the invalid mark for one that cannot be read, or `Not
     * available`, and an arrow in the room of a Reset: a press on it tells its config spec, whose report it opens.
     * Scrolled to, the page is scrolled to put the section's heading at its top.
     */
    DeveloperDrawn DeveloperSection::draw(const std::vector<model::Mod>& mods, DeveloperView& view, const bool scrollTo)
    {
        F4CF_PERF_FUNCTION();
        DeveloperDrawn drawn;

        const auto headingPos = ImGui::GetCursorScreenPos();
        const float width = controls::rowWidth();
        const auto headingRow = controls::addFoldingRow("developer", view.folded);
        drawn.changed = headingRow.pressed;
        drawn.pressActed = headingRow.pressed;
        const bool onHeading = headingRow.pointed;
        if (scrollTo) {
            ImGui::SetScrollHereY(0.0f);
        }
        std::size_t configSpecs = 0;
        auto listed = listedConfigSpecs(mods, view, configSpecs);
        std::size_t errors = 0;
        std::size_t warnings = 0;
        for (const auto place : listed) {
            const auto state = stateOf(mods[place]);
            errors += state.errors;
            warnings += state.warnings;
        }
        const auto hidden = view.folded ? problemCounts(errors, warnings) : std::vector<controls::MarkedCount>{};
        const auto heading = common::text("developer.heading");
        controls::drawFoldingHeading(heading, headingPos, width, view.folded, hidden);
        if (onHeading) {
            auto help = common::text("developer.heading.help");
            if (hidden.size() == 1) {
                help += " " + common::formatText("developer.heading.folded", hidden.front().text);
            } else if (hidden.size() > 1) {
                help += " " + common::formatText("developer.heading.foldedBoth", hidden.front().text, hidden.back().text);
            }
            drawn.pointed = PointedRow{ .text = heading, .help = std::move(help), .warning = {}, .invalid = false };
        }
        if (view.folded) {
            return drawn;
        }

        // the rows are set in a level under the heading, and their names are a level inside their frames
        ImGui::Indent(look().space3);
        const float rowWidth = width - look().space3;
        const float textLeft = std::floor(headingPos.x + look().space3 + look().space3);

        // the filter
        const float right = headingPos.x + width - look().controlHeight - look().space2;
        std::vector<model::Option> options;
        for (const auto* key : FILTER_OPTIONS) {
            options.push_back({ .value = static_cast<int>(options.size()), .text = common::text(key) });
        }
        if (const auto* configSpec = namedConfigSpec(mods, view.configSpec)) {
            options.push_back({ .value = static_cast<int>(options.size()), .text = configSpec->displayName });
        }
        const auto shown = static_cast<std::size_t>(view.show);
        auto chosen = shown < options.size() ? std::optional(shown) : std::nullopt;

        const auto filterPos = ImGui::GetCursorScreenPos();
        const bool pressed = ImGui::InvisibleButton("filter", ImVec2(rowWidth, look().controlHeight));
        const controls::ChoiceRow row{ .pointed = ImGui::IsItemHovered(), .held = ImGui::IsItemActive(), .pressed = pressed };
        controls::drawRowState();
        if (const auto picked = controls::stepperEdit(right, filterPos.y, row, chosen, options.size()); picked && picked != chosen) {
            chosen = picked;
            view.show = static_cast<ShowConfigSpecs>(*picked);
            listed = listedConfigSpecs(mods, view, configSpecs);
            drawn.changed = true;
            drawn.pressActed = true;
        }
        const auto filterText = chosen ? std::string_view(options[*chosen].text) : std::string_view();
        const float stepperLeft = controls::drawStepper(right, filterPos.y, row, filterText, controls::Tone::Normal, chosen, options.size());
        const auto filter = common::text("developer.filter");
        controls::drawText(textLeft, stepperLeft - look().space3, filterPos.y, look().controlHeight, colors().accent, filter);
        controls::drawTag(textLeft + controls::textWidth(filter) + look().space2,
            filterPos.y + look().controlHeight * 0.5f,
            common::formatText("developer.filter.count", listed.size(), configSpecs));
        if (row.pointed) {
            drawn.pointed = PointedRow{ .text = filter, .help = common::text("developer.filter.help"), .warning = {}, .invalid = false };
        }

        // a row for each config spec
        for (const auto place : listed) {
            const auto& mod = mods[place];
            const auto state = stateOf(mod);
            ImGui::PushID(static_cast<int>(place));
            const auto pos = ImGui::GetCursorScreenPos();
            if (ImGui::InvisibleButton("configSpec", ImVec2(rowWidth, look().controlHeight))) {
                drawn.opened = place;
                drawn.pressActed = true;
            }
            const bool onRow = ImGui::IsItemHovered();
            controls::drawRowState();

            const float slotLeft = right + look().space2;
            controls::drawFoldArrow(
                ImVec2(std::floor(slotLeft + (look().controlHeight - controls::FOLD_ARROW_SIZE) * 0.5f), pos.y + (look().controlHeight - controls::FOLD_ARROW_SIZE) * 0.5f),
                false,
                colors().accent);
            float left = right;
            if (state.notLoaded) {
                const std::array counts{ controls::MarkedCount{ .mark = controls::CountMark::Error, .text = common::text("developer.notLoaded"), .color = colors().error } };
                left = controls::drawMarkedCounts(right, pos.y, counts);
            } else if (state.errors > 0 || state.warnings > 0) {
                left = controls::drawMarkedCounts(right, pos.y, problemCounts(state.errors, state.warnings));
            } else {
                const auto text = common::text(state.notAvailable ? "developer.notAvailable" : "developer.noProblems");
                left = std::floor(right - controls::textWidth(text));
                controls::drawText(left, right, pos.y, look().controlHeight, colors().muted, text);
            }
            if (!mod.liveCopy.empty()) {
                const auto tag = common::text("developer.liveCopy");
                left -= controls::tagWidth(tag) + look().space3;
                controls::drawTag(left, pos.y + look().controlHeight * 0.5f, tag);
            }
            controls::drawText(textLeft, left - look().space3, pos.y, look().controlHeight, colors().accent, mod.displayName);
            if (onRow) {
                drawn.pointed = configSpecHelp(mod, state);
            }
            ImGui::PopID();
        }
        ImGui::Unindent(look().space3);
        return drawn;
    }
}
