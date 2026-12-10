#include <catch2/catch_test_macros.hpp>

#include <string>
#include <vector>

#include "TestFiles.h"
#include "TestKeybinds.h"
#include "mcm/McmHotkeys.h"
#include "mcm/McmLoader.h"
#include "mcm/McmStore.h"
#include "model/Conditions.h"
#include "model/ConfigDefinition.h"

using namespace mods_config;
using namespace std::string_literals;

namespace
{
    /**
     * MCM's folder of a test: Lamp, an MCM mod whose menu shows one of its two hotkeys; Radio, with a keybinds.json alone,
     * one of whose hotkeys has no `desc`; and Armor, which a config spec covers. Lamp and Radio each have a `Toggle`.
     */
    void writeMcmFolder(const test_files::TempFolder& mcm)
    {
        mcm.write("Config/Lamp/keybinds.json", R"({ "modName": "Lamp", "keybinds": [
            { "id": "Toggle", "desc": "Toggle the lamp", "action": { "type": "RunConsoleCommand", "command": "tgm" } },
            { "id": "Brighter", "desc": "Brighter", "action": { "type": "RunConsoleCommand", "command": "tgm" } }
        ] })");
        mcm.write("Config/Radio/keybinds.json", R"({ "modName": "Radio", "keybinds": [
            { "id": "Toggle", "desc": "Toggle the radio", "action": { "type": "RunConsoleCommand", "command": "tgm" } },
            { "id": "Next", "action": { "type": "RunConsoleCommand", "command": "tgm" } }
        ] })");
        mcm.write("Config/Armor/keybinds.json", R"({ "modName": "Armor", "keybinds": [
            { "id": "Equip", "desc": "Equip the armor", "action": { "type": "RunConsoleCommand", "command": "tgm" } }
        ] })");
        mcm.write("Config/NoHotkeys/config.json", R"({ "modName": "NoHotkeys" })");
        mcm.write("Settings/Keybinds.json", R"({ "version": 1, "keybinds": [
            { "keycode": 71, "modifiers": 0, "modName": "Lamp", "id": "Toggle" },
            { "keycode": 72, "modifiers": 0, "modName": "Radio", "id": "Toggle" }
        ] })");
    }

    /**
     * The mods the tree lists of that folder: Lamp's MCM menu, with its row of Toggle, and Armor's config spec.
     */
    std::vector<model::Mod> listedMods()
    {
        model::Mod lamp{ .name = "Lamp", .displayName = "The Lamp", .frontPage = {}, .pages = {} };
        lamp.pages.push_back({ .name = "Keys", .help = {}, .items = { model::Group{ .text = "Keys", .items = {} } } });
        std::get<model::Group>(lamp.pages[0].items[0])
            .items.push_back(model::Hotkey{ .id = "toggle", .text = "Toggle", .help = "Turns the lamp on and off.", .allowModifierKeys = false });
        model::Mod armor{ .name = "armor", .displayName = "Armor Tweaks", .frontPage = {}, .pages = {} };
        armor.source = model::Source::ConfigSpec;
        return { std::move(lamp), std::move(armor) };
    }

    // the entry's switch and its text are its first rows, before its sections
    constexpr std::size_t FIRST_SECTION = 2;

    /**
     * The sections of the entry, each its heading and its rows' texts.
     */
    std::vector<std::pair<std::string, std::vector<std::string>>> sectionsOf(const model::Mod& entry)
    {
        std::vector<std::pair<std::string, std::vector<std::string>>> sections;
        for (const auto& item : entry.frontPage.items) {
            const auto* found = std::get_if<model::Group>(&item);
            if (!found) {
                continue;
            }
            const auto& group = *found;
            auto& section = sections.emplace_back(group.text, std::vector<std::string>());
            for (const auto& row : group.items) {
                section.second.push_back(std::get<model::Hotkey>(row).text);
            }
        }
        return sections;
    }

    const model::Hotkey& rowOf(const model::Mod& entry, const std::size_t section, const std::size_t row)
    {
        return std::get<model::Hotkey>(std::get<model::Group>(entry.frontPage.items[FIRST_SECTION + section]).items[row]);
    }
}

TEST_CASE("McmHotkeys: a section for each mod with hotkeys, named and sorted as the tree lists the mods, with a row for each")
{
    const test_files::TempFolder mcm;
    writeMcmFolder(mcm);
    const auto entry = mcm::hotkeysEntry(mcm.path, listedMods());
    REQUIRE(entry);

    CHECK(entry->name == mcm::HOTKEYS_ENTRY_NAME);
    CHECK(entry->displayName == "MCM Hotkeys");
    CHECK(entry->help == "Every MCM hotkey, by mod. Bind a key here or on its mod's page.");
    CHECK(entry->source == model::Source::Mcm);
    CHECK(entry->category == "Interface");
    CHECK(entry->pages.empty());

    // a config spec's name, a mod with a keybinds.json alone by its keybinds.json's name; rows in its file's order, a row
    // of the mod's menu where one shows the hotkey, else its desc, else its id
    CHECK(sectionsOf(*entry) == std::vector<std::pair<std::string, std::vector<std::string>>>{ { "Armor Tweaks", { "Equip the armor" } },
                                    { "Radio", { "Toggle the radio", "Next" } },
                                    { "The Lamp", { "Toggle", "Brighter" } } });
    const auto& lampToggle = rowOf(*entry, 2, 0);
    CHECK(lampToggle.help == "Turns the lamp on and off.");
    CHECK_FALSE(lampToggle.allowModifierKeys);
    CHECK(rowOf(*entry, 2, 1).allowModifierKeys);

    // each row names its mod by its folder, and has its id as the mod's keybinds.json has it
    CHECK(lampToggle.modName == "Lamp");
    CHECK(lampToggle.id == "Toggle");
    CHECK(rowOf(*entry, 0, 0).modName == "Armor");
    CHECK(rowOf(*entry, 1, 0).modName == "Radio");
}

TEST_CASE("McmHotkeys: a mod the tree lists as not available is left out, and with no hotkeys there is no entry")
{
    const test_files::TempFolder mcm;
    writeMcmFolder(mcm);
    auto mods = listedMods();
    mods[0].notAvailable = "its plugin Lamp.esp is not loaded";
    const auto entry = mcm::hotkeysEntry(mcm.path, mods);
    REQUIRE(entry);
    CHECK(sectionsOf(*entry).size() == 2);
    CHECK(sectionsOf(*entry)[1].first == "Radio");

    const test_files::TempFolder none;
    none.write("Config/NoHotkeys/config.json", R"({ "modName": "NoHotkeys" })");
    CHECK_FALSE(mcm::hotkeysEntry(none.path, {}));
    CHECK_FALSE(mcm::hotkeysEntry(none.path / "Missing", {}));
}

TEST_CASE("McmHotkeys: the store reads the keys of every mod of the entry, binds each to its own mod, and waits for a Save")
{
    const test_keybinds::TestKeybinds mcmKeys;
    const test_files::TempFolder mcm;
    writeMcmFolder(mcm);
    const auto entry = mcm::hotkeysEntry(mcm.path, listedMods());
    REQUIRE(entry);
    mcm::McmStore store(mcm.path);
    store.open(*entry);

    CHECK_FALSE(store.writesChangesAtOnce());
    CHECK(store.hotkey(rowOf(*entry, 2, 0)).value == model::Value("G"s));
    CHECK(store.hotkey(rowOf(*entry, 1, 0)).value == model::Value("H"s));
    CHECK(store.hotkey(rowOf(*entry, 0, 0)).value == model::Value("None"s));

    REQUIRE(store.setHotkey(rowOf(*entry, 0, 0), { .keyCode = 74, .modifiers = 0 }));
    CHECK(store.save());
    CHECK(mcmKeys.calls == std::vector<std::string>{ "ClearKeybind(74, 0)", "RemapKeybind(Armor, Equip, 74, 0)", "OnMCMClose" });

    // an MCM mod's own changes are written at once
    store.open(listedMods()[0]);
    CHECK(store.writesChangesAtOnce());
}

TEST_CASE("McmHotkeys: the MCM showcase's hotkeys, with the one no page of it shows named by its desc")
{
    const auto mods = mcm::loadConfigs(MODS_CONFIG_MCM_SHOWCASE_DIR);
    REQUIRE(mods.size() == 1);
    const auto entry = mcm::hotkeysEntry(std::filesystem::path(MODS_CONFIG_MCM_SHOWCASE_DIR).parent_path(), mods);
    REQUIRE(entry);
    const auto sections = sectionsOf(*entry);
    REQUIRE(sections.size() == 1);
    CHECK(sections[0].first == mods[0].displayName);
    REQUIRE(sections[0].second.size() == 5);
    CHECK(sections[0].second[3] == "MCM Showcase: a hotkey no page shows, bound in MCM Hotkeys");
    CHECK(sections[0].second[4] == "MCM Showcase: a hotkey that gives a bottle cap, a console command");
}

TEST_CASE("McmHotkeys: the switch shows only the hotkeys MCM has a key for, kept in the config and never a change to Save")
{
    const test_keybinds::TestKeybinds mcmKeys;
    const test_files::TempFolder mcm;
    writeMcmFolder(mcm);
    const auto entry = mcm::hotkeysEntry(mcm.path, listedMods());
    REQUIRE(entry);
    const auto& toggle = std::get<model::Setting>(entry->frontPage.items[0]);
    CHECK(toggle.id == mcm::HOTKEYS_BOUND_ONLY_ID);
    CHECK(toggle.type == model::SettingType::Switcher);
    CHECK(toggle.text == "Only hotkeys with a key");
    const auto& noneBound = std::get<model::Text>(entry->frontPage.items[1]);

    bool configured = false;
    std::vector<bool> written;
    mcm::McmStore store(mcm.path);
    store.setBoundOnlySwitch(
        [&configured] {
            return configured;
        },
        [&written](const bool on) {
            written.push_back(on);
        });
    const auto shown = [&store](const auto& item) {
        return !item.visibleWhen || model::holds(*item.visibleWhen, &store);
    };
    const auto& armor = std::get<model::Group>(entry->frontPage.items[FIRST_SECTION]);
    const auto& radio = std::get<model::Group>(entry->frontPage.items[FIRST_SECTION + 1]);

    // off as the config has it: every row and section is shown
    store.open(*entry);
    CHECK(store.value(toggle).value == model::Value(false));
    CHECK(shown(armor));
    CHECK(shown(rowOf(*entry, 0, 0)));
    CHECK(shown(rowOf(*entry, 1, 1)));
    CHECK_FALSE(shown(noneBound));

    // on: a hotkey with no key and a section with none are hidden, and the config is told at once, with nothing to Save
    REQUIRE(store.set(toggle, true));
    CHECK(written == std::vector<bool>{ true });
    CHECK_FALSE(store.isDirty(toggle));
    CHECK(store.dirtyCount() == 0);
    CHECK_FALSE(shown(armor));
    CHECK_FALSE(shown(rowOf(*entry, 0, 0)));
    CHECK(shown(radio));
    CHECK(shown(rowOf(*entry, 1, 0)));
    CHECK_FALSE(shown(rowOf(*entry, 1, 1)));
    CHECK(shown(rowOf(*entry, 2, 0)));
    CHECK_FALSE(shown(noneBound));

    // a key cleared and not saved keeps its row
    REQUIRE(store.setHotkey(rowOf(*entry, 1, 0), {}));
    CHECK(shown(rowOf(*entry, 1, 0)));

    // read from the config as the entry is selected again
    configured = true;
    store.open(*entry);
    CHECK(store.value(toggle).value == model::Value(true));

    // with no hotkey that has a key, the page says so
    mcm.write("Settings/Keybinds.json", R"({ "version": 1, "keybinds": [] })");
    store.open(*entry);
    CHECK_FALSE(shown(radio));
    CHECK(shown(noneBound));
}
