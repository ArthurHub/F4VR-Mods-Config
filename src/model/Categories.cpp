#include "Categories.h"
#include "Store.h"

#include <algorithm>
#include <array>
#include <format>
#include <fstream>
#include <numeric>
#include <ranges>
#include <sstream>

#include <nlohmann/json.hpp>

#include "core/common/CommonUtils.h"
#include "core/common/TomlEditor.h"

using namespace std::string_literals;

namespace
{
    using Json = nlohmann::json;

    // the key of the text of each shipped name, which a translation gives in its language. The names stay English in
    // every config, so a translation changes only what is shown
    constexpr std::array<std::pair<std::string_view, std::string_view>, 8> SHIPPED_NAME_KEYS{ {
        { "Gameplay", "categories.name.gameplay" },
        { "Combat", "categories.name.combat" },
        { "Weapons and Armor", "categories.name.weaponsAndArmor" },
        { "Settlements", "categories.name.settlements" },
        { "Interface", "categories.name.interface" },
        { "Visuals and Audio", "categories.name.visualsAndAudio" },
        { "VR", "categories.name.vr" },
        { "Utilities", "categories.name.utilities" },
    } };

    /**
     * Whether two names are the same category.
     */
    bool sameName(const std::string_view one, const std::string_view other)
    {
        return mods_config::model::categoryKey(one) == mods_config::model::categoryKey(other);
    }

    /**
     * Whether a category is before another as the menu lists them: by the texts they show, without regard to case.
     */
    bool shownBefore(const std::string_view one, const std::string_view other)
    {
        return mods_config::model::categoryKey(mods_config::model::categoryText(one)) < mods_config::model::categoryKey(mods_config::model::categoryText(other));
    }
}

namespace mods_config::model
{
    /**
     * A name as the table spells it, for a shipped name written in another case: any other name as it is.
     */
    std::string CategoryTable::spelled(const std::string_view name) const
    {
        if (isFavorites(name)) {
            return FAVORITES;
        }
        const auto shipped = std::ranges::find_if(names, [name](const std::string& known) {
            return sameName(known, name);
        });
        return shipped != names.end() ? *shipped : std::string(name);
    }

    /**
     * The name of a category as a config writes it, without the spaces around it. It is a plain name, so a `$`
     * token is no name: empty for one, and for no text.
     */
    std::string categoryName(const std::string_view text)
    {
        auto name = common::trim(std::string(text));
        return name.starts_with('$') ? std::string() : name;
    }

    /**
     * What a category is known by: its name in lower case, as its name is without regard to case.
     */
    std::string categoryKey(const std::string_view name)
    {
        return common::str_tolower(std::string(name));
    }

    /**
     * The text a category shows in the panel's language: a shipped name's or Favorites' translation, in any case,
     * `No category` for no name, and any other name as it is.
     */
    std::string categoryText(const std::string_view name)
    {
        if (name.empty()) {
            return common::text(NO_CATEGORY);
        }
        if (isFavorites(name)) {
            return common::text("categories.name.favorites");
        }
        const auto shipped = std::ranges::find_if(SHIPPED_NAME_KEYS, [name](const auto& entry) {
            return sameName(entry.first, name);
        });
        return shipped != SHIPPED_NAME_KEYS.end() ? common::text(shipped->second) : std::string(name);
    }

    /**
     * Whether a name is Favorites, the player's own category, in any case.
     */
    bool isFavorites(const std::string_view name)
    {
        return sameName(name, FAVORITES);
    }

    /**
     * Reads the shipped table: `categories`, the shipped names, and `mods`, the category of a mod by its `modName`.
     * A name that is no text, a second spelling of a shipped name, Favorites, which only the player gives, and a mod
     * that is listed again in another case are left out, with a warning in the log. Comments are skipped, as in a config spec.
     * The error says why the table cannot be read.
     */
    std::expected<CategoryTable, std::string> readCategoryTable(const std::string_view text)
    {
        Json json;
        try {
            json = Json::parse(text, nullptr, true, true);
        } catch (const Json::parse_error& e) {
            return std::unexpected(std::format("Not valid JSON: {}", e.what()));
        }
        if (!json.is_object()) {
            return std::unexpected("Not a JSON object"s);
        }

        CategoryTable table;
        if (const auto names = json.find("categories"); names != json.end() && names->is_array()) {
            for (const auto& entry : *names) {
                const auto name = entry.is_string() ? categoryName(entry.get<std::string>()) : std::string();
                if (name.empty() || isFavorites(name) || table.spelled(name) != name) {
                    logger::warn("Category table: the name {} is left out", entry.dump());
                    continue;
                }
                table.names.push_back(name);
            }
        }
        if (const auto mods = json.find("mods"); mods != json.end() && mods->is_object()) {
            for (const auto& [modName, entry] : mods->items()) {
                const auto name = entry.is_string() ? categoryName(entry.get<std::string>()) : std::string();
                if (name.empty() || isFavorites(name) || !table.mods.try_emplace(common::str_tolower(modName), table.spelled(name)).second) {
                    logger::warn("Category table: the mod '{}' is left out", modName);
                }
            }
        }
        return table;
    }

    /**
     * Reads the shipped table from its file. A file that is not there, or cannot be read, is an empty table, with
     * the reason in the log: every mod then has its own category alone.
     */
    CategoryTable loadCategoryTable(const std::filesystem::path& file)
    {
        std::ifstream stream(file, std::ios::binary);
        if (!stream) {
            logger::warn("Category table '{}' is not found: no mod has a category from it", file.string());
            return {};
        }
        std::ostringstream text;
        text << stream.rdbuf();
        auto table = readCategoryTable(text.str());
        if (!table) {
            logger::error("Category table '{}' cannot be read: {}", file.string(), table.error());
            return {};
        }
        logger::info("Loaded category table from '{}': {} names, {} mods", file.string(), table->names.size(), table->mods.size());
        return std::move(*table);
    }

    /**
     * The category a mod has without the player's choice: the one of its own config, and else the table's for its
     * `modName`, without regard to case. A shipped name is spelled as the table spells it. Its own config's Favorites,
     * which only the player gives, is no category.
     */
    ModCategory ownCategory(const Mod& mod, const CategoryTable& table)
    {
        if (!mod.category.empty() && !isFavorites(mod.category)) {
            return { .name = table.spelled(mod.category), .source = CategorySource::Mod };
        }
        if (const auto listed = table.mods.find(common::str_tolower(mod.name)); listed != table.mods.end()) {
            return { .name = listed->second, .source = CategorySource::Table };
        }
        return {};
    }

    /**
     * Reads the player's choices: a TOML text with a key for each mod the player gave a category, named by the mod's
     * `modName`, whose value is the category's name, and an empty text for no category. A value that is no text is
     * left out. The error says why the text cannot be read.
     */
    std::expected<CategoryChoices, std::string> readCategoryChoices(const std::string_view text)
    {
        const auto table = common::parseToml(text);
        if (!table) {
            return std::unexpected(table.error());
        }
        CategoryChoices choices;
        for (const auto& [modName, value] : *table) {
            if (const auto* name = value.as_string()) {
                choices.try_emplace(common::str_tolower(std::string(modName.str())), categoryName(name->get()));
            }
        }
        return choices;
    }

    /**
     * Reads the player's choices from their file. A file that is not there, as before the player's first choice, or
     * that cannot be read, has none, with the reason of one that cannot in the log.
     */
    CategoryChoices loadCategoryChoices(const std::filesystem::path& file)
    {
        std::ifstream stream(file, std::ios::binary);
        if (!stream) {
            return {};
        }
        std::ostringstream text;
        text << stream.rdbuf();
        auto choices = readCategoryChoices(text.str());
        if (!choices) {
            logger::error("The categories of '{}' cannot be read: {}", file.string(), choices.error());
            return {};
        }
        return std::move(*choices);
    }

    /**
     * The category of a mod: the player's choice for its `modName`, without regard to case, which can be no category,
     * and else the one it has without it (`ownCategory`). A shipped name is spelled as the table spells it.
     */
    ModCategory categoryOf(const Mod& mod, const CategoryTable& table, const CategoryChoices& choices)
    {
        if (const auto chosen = choices.find(common::str_tolower(mod.name)); chosen != choices.end()) {
            return { .name = table.spelled(chosen->second), .source = CategorySource::Player };
        }
        return ownCategory(mod, table);
    }

    /**
     * Whether a list of so many mods is grouped by category: one of at least `minMods` mods, and any list with 0.
     */
    bool isGrouped(const std::size_t modCount, const int minMods)
    {
        return minMods <= 0 || modCount >= static_cast<std::size_t>(minMods);
    }

    /**
     * The mods of a list by their categories: Favorites first, there even with no mod, then the categories in the
     * order of the texts they show (`categoryText`), without regard to case, and the mods with none last, each with
     * its mods in the list's order. A category is known by its name without regard to case, and is spelled as the
     * first of its mods writes it, a shipped name as the table spells it. Any other category with no mod is not there.
     */
    std::vector<CategoryGroup> groupByCategory(const std::vector<Mod>& mods, const CategoryTable& table, const CategoryChoices& choices)
    {
        std::map<std::string, CategoryGroup> byName;
        for (std::size_t place = 0; place < mods.size(); ++place) {
            auto name = categoryOf(mods[place], table, choices).name;
            auto& group = byName[categoryKey(name)];
            if (group.mods.empty()) {
                group.name = std::move(name);
            }
            group.mods.push_back(place);
        }

        const auto favoritesKey = categoryKey(FAVORITES);
        std::vector<CategoryGroup> groups;
        groups.reserve(byName.size() + 1);
        for (auto& [key, group] : byName) {
            if (!key.empty() && key != favoritesKey) {
                groups.push_back(std::move(group));
            }
        }
        std::ranges::stable_sort(groups, shownBefore, &CategoryGroup::name);
        const auto favorites = byName.find(favoritesKey);
        groups.insert(groups.begin(), favorites != byName.end() ? std::move(favorites->second) : CategoryGroup{ .name = FAVORITES, .mods = {} });
        if (const auto none = byName.find(std::string()); none != byName.end()) {
            groups.push_back(std::move(none->second));
        }
        return groups;
    }

    /**
     * The places of the mods of a list that is not grouped, in the order its tree shows them: the mods the player
     * gave Favorites first, then the others, each in the list's order.
     */
    std::vector<std::size_t> favoritesFirst(const std::vector<Mod>& mods, const CategoryTable& table, const CategoryChoices& choices)
    {
        std::vector<std::size_t> order(mods.size());
        std::iota(order.begin(), order.end(), std::size_t{ 0 });
        std::ranges::stable_partition(order, [&](const std::size_t place) {
            return isFavorites(categoryOf(mods[place], table, choices).name);
        });
        return order;
    }

    /**
     * The names a mod can be given: Favorites first, then in the order of the texts they show without regard to case,
     * the shipped ones and the others in use, the category each mod has and the one it has without the player's
     * choice, which Reset gives it. A name is there once, a shipped one as the table spells it and any other as the
     * first mod that has it writes it.
     */
    std::vector<std::string> categoryNames(const std::vector<Mod>& mods, const CategoryTable& table, const CategoryChoices& choices)
    {
        std::map<std::string, std::string> byKey;
        const auto add = [&byKey](const std::string& name) {
            if (!name.empty() && !isFavorites(name)) {
                byKey.try_emplace(categoryKey(name), name);
            }
        };
        std::ranges::for_each(table.names, add);
        for (const auto& mod : mods) {
            add(ownCategory(mod, table).name);
            add(categoryOf(mod, table, choices).name);
        }
        std::vector<std::string> names;
        names.reserve(byKey.size());
        for (auto& name : byKey | std::views::values) {
            names.push_back(std::move(name));
        }
        std::ranges::stable_sort(names, shownBefore);
        names.insert(names.begin(), FAVORITES);
        return names;
    }

    /**
     * The options of a mod's row of the Categories page: each name a mod can be given, showing its text in the panel's
     * language, Favorites with a help, and no category last, whose value is an empty text.
     */
    std::vector<Option> categoryOptions(const std::vector<Mod>& mods, const CategoryTable& table, const CategoryChoices& choices)
    {
        std::vector<Option> options;
        for (auto& name : categoryNames(mods, table, choices)) {
            auto text = categoryText(name);
            auto help = isFavorites(name) ? common::text("categories.favorites.option") : std::string();
            options.push_back({ .value = std::move(name), .text = std::move(text), .help = std::move(help) });
        }
        options.push_back({ .value = std::string(), .text = common::text(NO_CATEGORY), .help = common::text("categories.none.help") });
        return options;
    }

    /**
     * The content of the Categories page of the mod's own config spec, which its client gives as the page is shown:
     * a line of what the page does, the slider of from how many mods the list is grouped, then a section of a row for
     * each mod, in the order of their display names. A row
     * is a dropdown of the names, kept in the page's file under the mod's `modName`, which takes a typed name. Its
     * default is the category the mod has without the player's choice, which its help names, so Reset gives it, and a
     * Save keeps no value that is it. Its options are the client's, by its id, as the names in use change. A search
     * finds a row by the mod's name only while the page is shown, as the rows are not searchable: elsewhere the name
     * finds the mod.
     */
    std::string categoryPageContent(const std::vector<Mod>& mods, const CategoryTable& table)
    {
        std::vector<const Mod*> listed;
        for (const auto& mod : mods) {
            listed.push_back(&mod);
        }
        std::ranges::stable_sort(listed, common::CaseInsensitiveComparator(), &Mod::displayName);

        auto rows = Json::array();
        for (const auto* mod : listed) {
            const auto [name, source] = ownCategory(*mod, table);
            const auto text = categoryText(name);
            const auto help = source == CategorySource::Mod     ? common::formatText("categories.reset.mod", text)
                              : source == CategorySource::Table ? common::formatText("categories.reset.table", text)
                                                                : common::formatText("categories.reset.none", text);
            rows.push_back({ { "type", "dropdown" },
                { "valueType", "string" },
                { "id", CATEGORY_SETTING_ID + mod->name },
                { "text", mod->displayName },
                { "help", help },
                { "default", name },
                { "valueOptions", { { "listFromClientCallback", true }, { "allowTyped", true }, { "maxLength", CATEGORY_NAME_MAX_LENGTH } } },
                { "storage", { { "path", Json::array({ mod->name }) } } },
                { "omitDefault", true },
                { "searchable", false } });
        }
        // the page keeps the mods' categories in its own file, applied on Save; this row is in the mod's config file and
        // applies at once, as the Panel page's rows do
        const Json minMods = { { "type", "slider" },
            { "valueType", "int" },
            { "id", CATEGORIES_MIN_MODS_ID },
            { "text", common::text("categories.minMods") },
            { "help", common::text("categories.minMods.help") },
            { "default", CATEGORIES_MIN_MODS_DEFAULT },
            { "valueOptions", { { "min", 0 }, { "max", 100 }, { "step", 1 } } },
            { "storage", { { "file", "config" }, { "path", Json::array({ "Panel", "iCategoriesMinMods" }) } } },
            { "applies", "live" } };
        const auto content = Json::array({
            { { "type", "text" }, { "text", common::text("categories.page.text") } },
            minMods,
            { { "type", "section" }, { "id", CATEGORY_ROWS_ID }, { "text", common::text("categories.page.mods") }, { "content", std::move(rows) } },
        });
        return content.dump();
    }

    /**
     * The player's choices with those of the rows of the Categories page of the mod's own config spec that wait for a
     * Save in its store, which the rows offer the names of at once: a name typed in one row is in the lists of the
     * others. A store that has another mod's session has none of them pending.
     */
    CategoryChoices withPendingChoices(CategoryChoices choices, const Mod& own, StoreReader& store)
    {
        const auto page = std::ranges::find(own.pages, CATEGORIES_PAGE_ID, &Page::id);
        if (page == own.pages.end()) {
            return choices;
        }
        for (const auto& item : page->items) {
            const auto* group = std::get_if<Group>(&item);
            if (!group || group->id != CATEGORY_ROWS_ID) {
                continue;
            }
            for (const auto& row : group->items) {
                const auto* setting = std::get_if<Setting>(&row);
                const auto* storage = setting ? std::get_if<FileStorage>(&setting->storage) : nullptr;
                if (!storage || storage->path.empty() || !store.isDirty(*setting)) {
                    continue;
                }
                const auto value = store.value(*setting);
                if (const auto* name = std::get_if<std::string>(&value.value)) {
                    choices.insert_or_assign(categoryKey(storage->path.front()), categoryName(*name));
                }
            }
        }
        return choices;
    }
}
