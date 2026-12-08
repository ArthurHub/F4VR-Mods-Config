#include "McmHotkeys.h"

#include <algorithm>
#include <format>
#include <string>
#include <system_error>

#include "McmKeybinds.h"
#include "core/common/CommonUtils.h"
#include "model/TextMarkup.h"

namespace
{
    using namespace mods_config;
    using Kind = model::Condition::Kind;

    // what a hotkey's id for the entry's conditions starts with, before its mod and its id
    constexpr std::string_view BOUND_PREFIX = "bound:";

    model::Condition isOn(std::string id)
    {
        return { .kind = Kind::On, .setting = std::move(id) };
    }

    model::Condition joined(const Kind kind, std::vector<model::Condition> conditions)
    {
        return { .kind = kind, .setting = {}, .conditions = std::move(conditions) };
    }

    /**
     * Shown while the switch of the hotkeys that have a key alone is off, or while one of the conditions holds.
     */
    model::Condition shownWhenAny(std::vector<model::Condition> bound)
    {
        auto any = joined(Kind::Any, std::move(bound));
        return joined(Kind::Any, { joined(Kind::Not, { isOn(std::string(mcm::HOTKEYS_BOUND_ONLY_ID)) }), std::move(any) });
    }

    /**
     * The hotkey row of an id, in any letter case, among the items, with those of the groups among them. None for an id
     * no row has.
     */
    const model::Hotkey* findHotkey(const std::vector<model::Item>& items, const std::string& lowerId)
    {
        for (const auto& item : items) {
            if (const auto* hotkey = std::get_if<model::Hotkey>(&item); hotkey && common::str_tolower(hotkey->id) == lowerId) {
                return hotkey;
            }
            if (const auto* group = std::get_if<model::Group>(&item)) {
                if (const auto* found = findHotkey(group->items, lowerId)) {
                    return found;
                }
            }
        }
        return nullptr;
    }

    /**
     * The first hotkey row of an id, in any letter case, on a page or the pages under it.
     */
    const model::Hotkey* findHotkey(const model::Page& page, const std::string& lowerId)
    {
        if (const auto* found = findHotkey(page.items, lowerId)) {
            return found;
        }
        for (const auto& subpage : page.pages) {
            if (const auto* found = findHotkey(subpage, lowerId)) {
                return found;
            }
        }
        return nullptr;
    }

    /**
     * The mod the tree lists by a name, in any letter case: a config spec that covers an MCM mod has its name. None for a
     * mod with a keybinds.json alone.
     */
    const model::Mod* listedMod(const std::vector<model::Mod>& mods, const std::string& name)
    {
        const auto lower = common::str_tolower(name);
        const auto found = std::ranges::find_if(mods, [&lower](const model::Mod& mod) {
            return common::str_tolower(mod.name) == lower;
        });
        return found != mods.end() ? &*found : nullptr;
    }

    /**
     * A hotkey row of the MCM Hotkeys entry: the row of its mod's own MCM menu where one shows it, else its keybinds.json
     * `desc`, else its id. It names its mod by its folder in MCM's `Config`, which the store reads its keybinds from, and
     * has no condition, as one reads its own mod's settings.
     */
    model::Hotkey entryRow(const model::Mod* listed, const mcm::McmKeybinds& keybinds, const std::string& id, const std::string& folder)
    {
        const model::Hotkey* row = nullptr;
        if (listed && listed->source == model::Source::Mcm) {
            const auto lowerId = common::str_tolower(id);
            row = findHotkey(listed->frontPage, lowerId);
            for (auto page = listed->pages.begin(); !row && page != listed->pages.end(); ++page) {
                row = findHotkey(*page, lowerId);
            }
        }
        auto hotkey = row ? *row : model::Hotkey{};
        hotkey.id = id;
        hotkey.modName = folder;
        hotkey.visibleWhen.reset();
        if (!row) {
            const auto* description = keybinds.description(id);
            hotkey.text = description && !description->empty() ? *description : id;
        }
        return hotkey;
    }
}

namespace mods_config::mcm
{
    /**
     * The MCM Hotkeys entry of the tree: a section for each mod in MCM's `Config` folder whose keybinds.json has a hotkey,
     * named as the tree lists the mod and sorted so, with a row for each hotkey in its file's order. A mod the tree lists
     * as not available is left out. None where no mod has a hotkey. Its name and help are the panel's texts.
     * A switch at the top shows only the hotkeys that have a key, as MCM's Hotkey Manager: each row, and each section's
     * heading, is shown while it is off or a hotkey of it has a key, which the MCM store reads by `hotkeyBoundId`, and
     * a text says so while no hotkey has one.
     */
    std::optional<model::Mod> hotkeysEntry(const std::filesystem::path& mcmFolder, const std::vector<model::Mod>& mods)
    {
        std::vector<model::Group> sections;
        std::vector<model::Condition> anyBound;
        std::error_code error;
        for (std::filesystem::directory_iterator entry(mcmFolder / "Config", error), end; !error && entry != end; entry.increment(error)) {
            std::error_code notFolder;
            if (!entry->is_directory(notFolder)) {
                continue;
            }
            const auto name = entry->path().filename().u8string();
            const std::string folder(name.begin(), name.end());
            McmKeybinds keybinds;
            keybinds.load(mcmFolder, folder);
            const auto* listed = listedMod(mods, folder);
            if (keybinds.size() == 0 || (listed && !listed->notAvailable.empty())) {
                continue;
            }
            model::Group section{ .text = listed ? listed->displayName : keybinds.modName(), .items = {} };
            std::vector<model::Condition> sectionBound;
            for (const auto& id : keybinds.ids()) {
                auto row = entryRow(listed, keybinds, id, folder);
                auto bound = isOn(hotkeyBoundId(folder, id));
                row.visibleWhen = shownWhenAny({ bound });
                anyBound.push_back(bound);
                sectionBound.push_back(std::move(bound));
                section.items.emplace_back(std::move(row));
            }
            section.visibleWhen = shownWhenAny(std::move(sectionBound));
            sections.push_back(std::move(section));
        }
        if (sections.empty()) {
            return std::nullopt;
        }
        std::ranges::stable_sort(sections, common::CaseInsensitiveComparator(), &model::Group::text);

        model::Mod entry{ .name = std::string(HOTKEYS_ENTRY_NAME),
            .displayName = common::text("mcmHotkeys.name"),
            .frontPage = {},
            .pages = {},
            .notAvailable = {},
            .help = common::text("mcmHotkeys.help"),
            .source = model::Source::Mcm,
            .category = "Interface" };
        // the switch, and what the page says while it shows no hotkey
        entry.frontPage.items.emplace_back(model::Setting{ .id = std::string(HOTKEYS_BOUND_ONLY_ID),
            .sourceId = {},
            .type = model::SettingType::Switcher,
            .text = common::text("mcmHotkeys.boundOnly"),
            .textRuns = {},
            .help = common::text("mcmHotkeys.boundOnly.help"),
            .textFromGame = {},
            .helpFromGame = {},
            .valueOptions = {},
            .storage = model::NoStorage{} });
        entry.frontPage.items.emplace_back(model::Text{ .lines = model::plainLines(common::text("mcmHotkeys.noneBound")),
            .textFromGame = {},
            .visibleWhen = joined(Kind::All, { isOn(std::string(HOTKEYS_BOUND_ONLY_ID)), joined(Kind::Not, { joined(Kind::Any, std::move(anyBound)) }) }) });
        for (auto& section : sections) {
            entry.frontPage.items.emplace_back(std::move(section));
        }
        return entry;
    }

    /**
     * The id a condition of the entry reads whether a hotkey has a key by: `bound:<mod>/<id>`, its mod by its folder in
     * MCM's `Config` and its id as its keybinds.json has it.
     */
    std::string hotkeyBoundId(const std::string_view mod, const std::string_view id)
    {
        return std::format("{}{}/{}", BOUND_PREFIX, mod, id);
    }

    /**
     * The mod and the id of a hotkey's `hotkeyBoundId`, and none for an id that is no such one.
     */
    std::optional<std::pair<std::string, std::string>> hotkeyOfBoundId(const std::string_view boundId)
    {
        if (!boundId.starts_with(BOUND_PREFIX)) {
            return std::nullopt;
        }
        const auto rest = boundId.substr(BOUND_PREFIX.size());
        const auto slash = rest.find('/');
        if (slash == std::string_view::npos) {
            return std::nullopt;
        }
        return std::pair{ std::string(rest.substr(0, slash)), std::string(rest.substr(slash + 1)) };
    }
}
