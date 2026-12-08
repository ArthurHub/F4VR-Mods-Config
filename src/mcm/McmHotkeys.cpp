#include "McmHotkeys.h"

#include <algorithm>
#include <string>
#include <system_error>

#include "McmKeybinds.h"
#include "core/common/CommonUtils.h"

namespace
{
    using namespace mods_config;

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
     */
    std::optional<model::Mod> hotkeysEntry(const std::filesystem::path& mcmFolder, const std::vector<model::Mod>& mods)
    {
        std::vector<model::Group> sections;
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
            for (const auto& id : keybinds.ids()) {
                section.items.emplace_back(entryRow(listed, keybinds, id, folder));
            }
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
        for (auto& section : sections) {
            entry.frontPage.items.emplace_back(std::move(section));
        }
        return entry;
    }
}
