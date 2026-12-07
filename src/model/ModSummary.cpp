#include "ModSummary.h"

#include <format>
#include <variant>
#include <vector>

namespace
{
    using namespace mods_config::model;

    /**
     * How many rows of a mod's menu are settings and hotkeys, and how many pages it has under its front page.
     */
    struct Counts
    {
        std::size_t pages = 0;
        std::size_t settings = 0;
        std::size_t hotkeys = 0;
    };

    /**
     * Counts the settings and hotkeys of items, and of the sections in them.
     */
    void countItems(const std::vector<Item>& items, Counts& counts)
    {
        for (const auto& item : items) {
            if (const auto* group = std::get_if<Group>(&item)) {
                countItems(group->items, counts);
            } else if (std::holds_alternative<Setting>(item)) {
                ++counts.settings;
            } else if (std::holds_alternative<Hotkey>(item)) {
                ++counts.hotkeys;
            }
        }
    }

    /**
     * Counts pages, each with the rows and the pages under it.
     */
    void countPages(const std::vector<Page>& pages, Counts& counts)
    {
        for (const auto& page : pages) {
            ++counts.pages;
            countItems(page.items, counts);
            countPages(page.pages, counts);
        }
    }
}

namespace mods_config::model
{
    /**
     * A count of a thing as the log says it: `1 error`, `2 errors`.
     */
    std::string countOf(const std::size_t count, const std::string_view thing)
    {
        return std::format("{} {}{}", count, thing, count == 1 ? "" : "s");
    }

    /**
     * How much a mod's menu has, as its line in the log says when it is loaded: `9 pages, 143 settings`, with its
     * hotkeys and its config spec's files after them where it has any. The front page counts as a page where it has
     * rows: a mod with none opens on its first page.
     */
    std::string summaryOf(const Mod& mod)
    {
        Counts counts;
        counts.pages = mod.frontPage.items.empty() ? 0 : 1;
        countItems(mod.frontPage.items, counts);
        countPages(mod.pages, counts);
        auto text = std::format("{}, {}", countOf(counts.pages, "page"), countOf(counts.settings, "setting"));
        if (counts.hotkeys > 0) {
            text += ", " + countOf(counts.hotkeys, "hotkey");
        }
        if (!mod.files.empty()) {
            text += ", " + countOf(mod.files.size(), "file");
        }
        return text;
    }
}
