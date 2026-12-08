#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "model/Categories.h"
#include "model/ChoiceOptions.h"

using namespace mods_config;
using model::CategorySource;
using model::ModCategory;

namespace
{
    /**
     * A table that has to read.
     */
    model::CategoryTable table(const std::string_view text)
    {
        auto read = model::readCategoryTable(text);
        if (!read) {
            FAIL(read.error());
        }
        return std::move(*read);
    }

    model::Mod mod(std::string name, std::string category = {})
    {
        model::Mod mod{ .name = std::move(name), .displayName = {}, .frontPage = {}, .pages = {} };
        mod.category = std::move(category);
        return mod;
    }

    /**
     * The panel's texts in a language the mod ships while it lives, and in English again after it.
     */
    struct PanelLanguage
    {
        explicit PanelLanguage(const std::string_view language)
        {
            load(language);
        }

        PanelLanguage(const PanelLanguage&) = delete;
        PanelLanguage& operator=(const PanelLanguage&) = delete;

        ~PanelLanguage()
        {
            load("en");
        }

        static void load(const std::string_view language)
        {
            common::Texts::get().load("ModsConfigFO4", language, MODS_CONFIG_STRINGS_DIR);
        }
    };
}

TEST_CASE("Categories: a category's name is the text without the spaces around it, and a `$` token is none")
{
    CHECK(model::categoryName("Gameplay") == "Gameplay");
    CHECK(model::categoryName("  Weapons and Armor ") == "Weapons and Armor");
    CHECK(model::categoryName("").empty());
    CHECK(model::categoryName("   ").empty());
    CHECK(model::categoryName("$Gameplay").empty());
    CHECK(model::categoryName(" $Gameplay").empty());
}

TEST_CASE("Categories: the table is read with its names in their order and its mods by their modName in any case")
{
    const auto read = table(R"({
        // comments are skipped
        "categories": ["Gameplay", " Interface ", "Settlements"],
        "mods": { "SS2": "Settlements", "FallUI": "interface", "MyMod": "My Own" }
    })");

    CHECK(read.names == std::vector<std::string>{ "Gameplay", "Interface", "Settlements" });
    CHECK(read.mods.size() == 3);
    CHECK(read.mods.at("ss2") == "Settlements");
    // a shipped name is spelled as the table's names spell it, and any other name is taken as it is
    CHECK(read.mods.at("fallui") == "Interface");
    CHECK(read.mods.at("mymod") == "My Own");
}

TEST_CASE("Categories: an entry of the table that is no name, and one that is there already in another case, are left out")
{
    const auto read = table(R"({
        "categories": ["Gameplay", 3, "", "$Token", "GAMEPLAY", "Combat"],
        "mods": { "One": "Gameplay", "Two": 3, "Three": "", "Four": "$Token", "one": "Combat" }
    })");

    CHECK(read.names == std::vector<std::string>{ "Gameplay", "Combat" });
    CHECK(read.mods.size() == 1);
    // the first of two entries that differ only by their case is kept
    CHECK(read.mods.at("one") == "Gameplay");
}

TEST_CASE("Categories: a table with no names or no mods is an empty one, and a text that is no JSON object is an error")
{
    const auto empty = table("{}");
    CHECK(empty.names.empty());
    CHECK(empty.mods.empty());

    const auto wrong = table(R"({ "categories": "Gameplay", "mods": ["SS2"] })");
    CHECK(wrong.names.empty());
    CHECK(wrong.mods.empty());

    CHECK(!model::readCategoryTable("{ not json"));
    CHECK(!model::readCategoryTable("[]"));
}

TEST_CASE("Categories: a table whose file is not there is an empty one")
{
    const auto missing = model::loadCategoryTable("no-such-folder/Categories.json");
    CHECK(missing.names.empty());
    CHECK(missing.mods.empty());
}

TEST_CASE("Categories: a mod's category is its own, then the table's for its modName in any case, and else none")
{
    const auto known = table(R"({ "categories": ["Gameplay", "Settlements"], "mods": { "SS2": "Settlements" } })");

    CHECK(model::ownCategory(mod("SS2"), known) == ModCategory{ .name = "Settlements", .source = CategorySource::Table });
    CHECK(model::ownCategory(mod("ss2"), known) == ModCategory{ .name = "Settlements", .source = CategorySource::Table });
    // its own category is before the table's
    CHECK(model::ownCategory(mod("SS2", "Gameplay"), known) == ModCategory{ .name = "Gameplay", .source = CategorySource::Mod });
    CHECK(model::ownCategory(mod("Other"), known) == ModCategory{});
    CHECK(model::ownCategory(mod("Other"), {}) == ModCategory{});
}

TEST_CASE("Categories: a mod's own category is spelled as the table spells a shipped name, and as the mod writes any other")
{
    const auto known = table(R"({ "categories": ["Weapons and Armor"] })");

    CHECK(model::ownCategory(mod("MyMod", "weapons AND armor"), known).name == "Weapons and Armor");
    CHECK(model::ownCategory(mod("MyMod", "my own"), known).name == "my own");
}

TEST_CASE("Categories: the shipped table has the eight shipped names, and every mod of it is in one of them")
{
    const auto shipped = model::loadCategoryTable(MODS_CONFIG_CATEGORY_TABLE);

    const std::vector<std::string> names{ "Gameplay", "Combat", "Weapons and Armor", "Settlements", "Interface", "Visuals and Audio", "VR", "Utilities" };
    CHECK(shipped.names == names);
    CHECK(!shipped.mods.empty());
    for (const auto& [modName, category] : shipped.mods) {
        INFO(modName << ": " << category);
        CHECK(std::ranges::find(shipped.names, category) != shipped.names.end());
    }
    // each shipped name has a text, which a translation gives
    for (const auto& name : shipped.names) {
        CHECK(model::categoryText(name) == name);
    }
}

TEST_CASE("Categories: a shipped name shows its text in the panel's language, in any case, and any other name as it is")
{
    CHECK(model::categoryText("") == "No category");
    CHECK(model::categoryText("My Own") == "My Own");
    CHECK(model::categoryText("favorites") == "Favorites");

    const PanelLanguage german("de");
    CHECK(model::categoryText("Combat") == "Kampf");
    CHECK(model::categoryText("Favorites") == "Favoriten");
    CHECK(model::categoryText("weapons AND armor") == "Waffen und Rüstung");
    CHECK(model::categoryText("") == "Keine Kategorie");
    CHECK(model::categoryText("My Own") == "My Own");
}

TEST_CASE("Categories: in another language the groups and the options are in the order of their texts, and keep the English names")
{
    const auto known = table(R"({ "categories": ["Combat", "Interface", "Visuals and Audio"] })");
    const std::vector<model::Mod> mods{ mod("Alpha", "Interface"), mod("Beta", "Combat"), mod("Gamma", "Visuals and Audio"), mod("Delta", "My Own") };
    const PanelLanguage german("de");

    // Favoriten first, then Grafik und Sound, Kampf, My Own, Oberfläche
    const auto groups = model::groupByCategory(mods, known);
    REQUIRE(groups.size() == 5);
    CHECK(groups[0] == model::CategoryGroup{ .name = "Favorites", .mods = {} });
    CHECK(groups[1] == model::CategoryGroup{ .name = "Visuals and Audio", .mods = { 2 } });
    CHECK(groups[2] == model::CategoryGroup{ .name = "Combat", .mods = { 1 } });
    CHECK(groups[3] == model::CategoryGroup{ .name = "My Own", .mods = { 3 } });
    CHECK(groups[4] == model::CategoryGroup{ .name = "Interface", .mods = { 0 } });

    const auto options = model::categoryOptions(mods, known, {});
    REQUIRE(options.size() == 6);
    CHECK(options[0].text == "Favoriten");
    CHECK(options[2].value == model::Value(std::string("Combat")));
    CHECK(options[2].text == "Kampf");
    CHECK(options[5].text == "Keine Kategorie");
    // a translated name typed is the shipped one
    CHECK(model::typedOptionValue("kampf", options) == model::Value(std::string("Combat")));

    const auto content = nlohmann::json::parse(model::categoryPageContent({ mods[1] }, known));
    const auto& row = content[2]["content"][0];
    CHECK(row["default"] == "Combat");
    CHECK(row["help"].get<std::string>().find("Kampf") != std::string::npos);
}

TEST_CASE("Categories: a list is grouped from a number of mods, and any list with 0")
{
    CHECK(model::isGrouped(30, 30));
    CHECK(model::isGrouped(31, 30));
    CHECK(!model::isGrouped(29, 30));
    CHECK(model::isGrouped(1, 0));
    CHECK(model::isGrouped(0, 0));
}

TEST_CASE("Categories: the mods are grouped by their categories in the order of the names, with the mods of none last")
{
    const auto known = table(R"({ "categories": ["Interface", "Settlements"], "mods": { "SS2": "Settlements" } })");
    const std::vector<model::Mod> mods{ mod("Alpha", "settlements"), mod("Beta"), mod("Gamma", "interface"), mod("SS2"), mod("Delta", "combat"), mod("Epsilon", "Combat") };

    const auto groups = model::groupByCategory(mods, known);

    REQUIRE(groups.size() == 5);
    // Favorites is first, there with no mod
    CHECK(groups[0] == model::CategoryGroup{ .name = "Favorites", .mods = {} });
    // any other name is as the first of its mods writes it
    CHECK(groups[1] == model::CategoryGroup{ .name = "combat", .mods = { 4, 5 } });
    // a shipped name is as the table spells it
    CHECK(groups[2] == model::CategoryGroup{ .name = "Interface", .mods = { 2 } });
    // the mod's own and the table's are one category
    CHECK(groups[3] == model::CategoryGroup{ .name = "Settlements", .mods = { 0, 3 } });
    CHECK(groups[4] == model::CategoryGroup{ .name = "", .mods = { 1 } });
}

TEST_CASE("Categories: mods that all have a category have no group of none, and no mods have Favorites alone")
{
    const auto groups = model::groupByCategory({ mod("Alpha", "Combat"), mod("Beta", "Combat") }, {});
    REQUIRE(groups.size() == 2);
    CHECK(groups[1] == model::CategoryGroup{ .name = "Combat", .mods = { 0, 1 } });

    CHECK(model::groupByCategory({}, {}) == std::vector<model::CategoryGroup>{ { .name = "Favorites", .mods = {} } });
}

TEST_CASE("Categories: the player's Favorites, in any case, is first, grouped or not")
{
    const auto known = table(R"({ "categories": ["Gameplay"] })");
    const std::vector<model::Mod> mods{ mod("Alpha", "Gameplay"), mod("Beta"), mod("Gamma", "Gameplay"), mod("Delta") };
    const model::CategoryChoices choices{ { "gamma", "favorites" }, { "delta", "Favorites" } };

    CHECK(model::categoryOf(mods[2], known, choices) == ModCategory{ .name = "Favorites", .source = CategorySource::Player });
    const auto groups = model::groupByCategory(mods, known, choices);
    REQUIRE(groups.size() == 3);
    CHECK(groups[0] == model::CategoryGroup{ .name = "Favorites", .mods = { 2, 3 } });
    CHECK(groups[1] == model::CategoryGroup{ .name = "Gameplay", .mods = { 0 } });
    CHECK(groups[2] == model::CategoryGroup{ .name = "", .mods = { 1 } });

    // a flat list has its favorites first, then the others, each in the list's order
    CHECK(model::favoritesFirst(mods, known, choices) == std::vector<std::size_t>{ 2, 3, 0, 1 });
    CHECK(model::favoritesFirst(mods, known, {}) == std::vector<std::size_t>{ 0, 1, 2, 3 });
}

TEST_CASE("Categories: Favorites is the player's alone: a mod's own config and the table cannot give it")
{
    const auto read = table(R"({ "categories": ["Gameplay", "Favorites"], "mods": { "One": "favorites", "Two": "Gameplay" } })");
    CHECK(read.names == std::vector<std::string>{ "Gameplay" });
    CHECK(read.mods == std::map<std::string, std::string>{ { "two", "Gameplay" } });

    CHECK(model::ownCategory(mod("MyMod", "Favorites"), read) == ModCategory{});
    CHECK(model::groupByCategory({ mod("MyMod", "favorites") }, read)[0] == model::CategoryGroup{ .name = "Favorites", .mods = {} });
}

TEST_CASE("Categories: the player's choices are read by their modName in any case, with an empty text for no category")
{
    const auto choices = model::readCategoryChoices("SS2 = \"Gameplay\"\n\"My Mod\" = \"\"\nOther = 3\nSpaced = \" Combat \"\n");

    REQUIRE(choices);
    CHECK(*choices == model::CategoryChoices{ { "ss2", "Gameplay" }, { "my mod", "" }, { "spaced", "Combat" } });

    CHECK(model::readCategoryChoices("")->empty());
    CHECK(!model::readCategoryChoices("SS2 = "));
    CHECK(model::loadCategoryChoices("no-such-folder/Categories.toml").empty());
}

TEST_CASE("Categories: the player's choice is before a mod's own category and the table's, and can be no category")
{
    const auto known = table(R"({ "categories": ["Gameplay", "Settlements"], "mods": { "SS2": "Settlements" } })");
    const model::CategoryChoices choices{ { "ss2", "gameplay" }, { "mymod", "" }, { "other", "My Own" } };

    // a shipped name is spelled as the table spells it
    CHECK(model::categoryOf(mod("SS2"), known, choices) == ModCategory{ .name = "Gameplay", .source = CategorySource::Player });
    CHECK(model::categoryOf(mod("MyMod", "Settlements"), known, choices) == ModCategory{ .name = "", .source = CategorySource::Player });
    CHECK(model::categoryOf(mod("Other"), known, choices) == ModCategory{ .name = "My Own", .source = CategorySource::Player });
    // a mod with no choice has its own
    CHECK(model::categoryOf(mod("Untouched", "Settlements"), known, choices) == ModCategory{ .name = "Settlements", .source = CategorySource::Mod });
    CHECK(model::categoryOf(mod("SS2"), known, {}) == ModCategory{ .name = "Settlements", .source = CategorySource::Table });

    const auto groups = model::groupByCategory({ mod("SS2"), mod("MyMod", "Settlements"), mod("Untouched", "Settlements") }, known, choices);
    REQUIRE(groups.size() == 4);
    CHECK(groups[1] == model::CategoryGroup{ .name = "Gameplay", .mods = { 0 } });
    CHECK(groups[2] == model::CategoryGroup{ .name = "Settlements", .mods = { 2 } });
    CHECK(groups[3] == model::CategoryGroup{ .name = "", .mods = { 1 } });
}

TEST_CASE("Categories: the names a mod can be given are Favorites, then the shipped ones and the others in use, in the order of their names, and no category is the last option")
{
    const auto known = table(R"({ "categories": ["Gameplay", "Settlements"], "mods": { "SS2": "Settlements" } })");
    const std::vector<model::Mod> mods{ mod("SS2"), mod("Alpha", "Zeta"), mod("Beta", "gameplay"), mod("Gamma", "zeta"), mod("Delta") };
    const model::CategoryChoices choices{ { "alpha", "My Own" }, { "delta", "" }, { "gone", "Not Listed" }, { "beta", "favorites" } };

    // Zeta is in use as the category Alpha has without the player's choice, and the choice of a mod that is not
    // listed is not
    CHECK(model::categoryNames(mods, known, choices) == std::vector<std::string>{ "Favorites", "Gameplay", "My Own", "Settlements", "Zeta" });

    const auto options = model::categoryOptions(mods, known, choices);
    REQUIRE(options.size() == 6);
    CHECK(options[0].value == model::Value(std::string("Favorites")));
    CHECK(options[0].help == "First in the mod list, grouped or not.");
    CHECK(options[1].value == model::Value(std::string("Gameplay")));
    CHECK(options[1].text == "Gameplay");
    CHECK(options[1].help.empty());
    CHECK(options[5].value == model::Value(std::string()));
    CHECK(options[5].text == "No category");
}

TEST_CASE("Categories: the Categories page's content is a line and a row for each mod, in the order of their names, kept under its modName")
{
    const auto known = table(R"({ "categories": ["Interface", "Settlements"], "mods": { "SS2": "Settlements" } })");
    auto own = mod("ModsConfigFO4VR", "interface");
    own.displayName = "Mods Config FO4 VR";
    auto ss2 = mod("SS2");
    ss2.displayName = "Sim Settlements 2";
    auto alpha = mod("Alpha");
    alpha.displayName = "alpha";

    const auto content = nlohmann::json::parse(model::categoryPageContent({ ss2, own, alpha }, known));
    REQUIRE(content.size() == 3);
    CHECK(content[0]["type"] == "text");
    // the grouping's slider, in the mod's config file and live, as the Panel page's rows
    const auto& minMods = content[1];
    CHECK(minMods["id"] == model::CATEGORIES_MIN_MODS_ID);
    CHECK(minMods["type"] == "slider");
    CHECK(minMods["valueType"] == "int");
    CHECK(minMods["default"] == model::CATEGORIES_MIN_MODS_DEFAULT);
    CHECK(minMods["storage"] == nlohmann::json{ { "file", "config" }, { "path", { "Panel", "iCategoriesMinMods" } } });
    CHECK(minMods["applies"] == "live");
    const auto& section = content[2];
    CHECK(section["type"] == "section");
    CHECK(section["id"] == model::CATEGORY_ROWS_ID);
    CHECK(section["text"] == "Mods");
    const auto& rows = section["content"];
    REQUIRE(rows.size() == 3);

    const auto& first = rows[0];
    CHECK(first["id"] == "category.Alpha");
    CHECK(first["type"] == "dropdown");
    CHECK(first["valueType"] == "string");
    CHECK(first["text"] == "alpha");
    CHECK(first["storage"] == nlohmann::json{ { "path", { "Alpha" } } });
    CHECK(first["default"] == "");
    CHECK(first["help"] == "Reset gives No category: the mod has no category of its own.");
    CHECK(first["valueOptions"] == nlohmann::json{ { "listFromClientCallback", true }, { "allowTyped", true }, { "maxLength", 24 } });
    CHECK(first["omitDefault"] == true);
    CHECK(first["searchable"] == false);

    CHECK(rows[1]["id"] == "category.ModsConfigFO4VR");
    CHECK(rows[1]["default"] == "Interface");
    CHECK(rows[1]["help"] == "Reset gives Interface, the mod's own category.");

    CHECK(rows[2]["id"] == "category.SS2");
    CHECK(rows[2]["default"] == "Settlements");
    CHECK(rows[2]["help"] == "Reset gives Settlements, from the table of known mods.");
}

TEST_CASE("Categories: a typed name is trimmed, takes the spelling of an option it is in another case, and an empty one is none")
{
    const auto options = model::categoryOptions({}, *model::readCategoryTable(R"({ "categories": ["Gameplay"] })"), {});
    const auto typed = [&options](const std::string_view text) {
        return model::typedOptionValue(text, options);
    };
    CHECK(typed("  Mods I Like ") == model::Value(std::string("Mods I Like")));
    CHECK(typed("gAMEPLAY") == model::Value(std::string("Gameplay")));
    CHECK(typed("favorites") == model::Value(std::string("Favorites")));
    // the text of the option of no category gives no category
    CHECK(typed("no category") == model::Value(std::string()));
    CHECK_FALSE(typed("   "));
    CHECK_FALSE(typed(""));
}
