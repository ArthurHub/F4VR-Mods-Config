#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <format>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <thread>
#include <tuple>
#include <vector>

#include <imgui.h>
#include <imgui_internal.h>

#include "TestActions.h"
#include "TestClients.h"
#include "TestFiles.h"
#include "TestGlobals.h"
#include "TestIniSettings.h"
#include "TestKeybinds.h"
#include "TestOwnConfigSpec.h"
#include "TestPanel.h"
#include "TestProperties.h"
#include "TestRender.h"
#include "Theme.h"
#include "core/common/CommonUtils.h"
#include "core/imgui/CanvasGrip.h"
#include "core/render/CjkFonts.h"
#include "mcm/McmHotkeys.h"
#include "mcm/McmLoader.h"
#include "mcm/McmStore.h"
#include "model/TextMarkup.h"
#include "spec/ConfigSpecLoader.h"
#include "spec/ConfigSpecStore.h"
#include "ui/FullPanel.h"

// The Full panel drawn without the game and saved as an image, to look at a change of the UI before it is tried
// in the headset. They check nothing, so they are not run with the other tests. Run them by their tag:
//     ModsConfigFO4VR_linked_tests "[render]"
// Each says where its image is, a .bmp file in the build folder.

using namespace mods_config;
using test_panel::POINTER_AWAY;
using ui::FullPanel;
using ui::Selection;

namespace
{
    /**
     * A texture of the config spec showcase, or of the mod's own as a binding's icon, by its path under its Textures
     * folder, as the game loads it: read from its DDS file, whose pixels are not compressed, as blue, green, red and
     * alpha from the top row. None for a file that is not there or not of that form. A file is read once.
     */
    const model::ImagePixels* showcaseTexture(const std::string& texture)
    {
        static std::map<std::string, std::unique_ptr<model::ImagePixels>> textures;
        if (const auto found = textures.find(texture); found != textures.end()) {
            return found->second.get();
        }
        auto& kept = textures[texture];
        auto file = std::filesystem::path(MODS_CONFIG_SPEC_SHOWCASE_DIR).parent_path().parent_path() / "Textures" / texture;
        if (!std::filesystem::exists(file)) {
            // the mod's own banner, which is VR's in the render of its own config spec
            file = std::filesystem::path(MODS_CONFIG_SPECS_DIR).parent_path().parent_path().parent_path() / "mod-vr" / "Textures" / texture;
        }
        std::ifstream stream(file, std::ios::binary);
        const std::vector<std::uint8_t> bytes{ std::istreambuf_iterator(stream), std::istreambuf_iterator<char>() };
        const auto read = [&bytes](const std::size_t at) {
            return static_cast<std::uint32_t>(bytes[at] | bytes[at + 1] << 8 | bytes[at + 2] << 16 | bytes[at + 3] << 24);
        };
        // where the header has the height, the width, and the bits of a pixel, which are 32 in a file that is
        // not compressed
        constexpr std::size_t HEADER_SIZE = 128;
        constexpr std::size_t HEIGHT_AT = 12;
        constexpr std::size_t WIDTH_AT = 16;
        constexpr std::size_t PIXEL_BITS_AT = 88;
        if (bytes.size() < HEADER_SIZE || !std::equal(bytes.begin(), bytes.begin() + 4, "DDS ") || read(PIXEL_BITS_AT) != 32) {
            return nullptr;
        }
        auto pixels = std::make_unique<model::ImagePixels>(model::ImagePixels{ .name = texture, .width = read(WIDTH_AT), .height = read(HEIGHT_AT), .rgba = {} });
        if (bytes.size() < HEADER_SIZE + std::size_t{ pixels->width } * pixels->height * 4) {
            return nullptr;
        }
        pixels->rgba.assign(bytes.begin() + HEADER_SIZE, bytes.begin() + HEADER_SIZE + std::size_t{ pixels->width } * pixels->height * 4);
        for (std::size_t at = 0; at < pixels->rgba.size(); at += 4) {
            std::swap(pixels->rgba[at], pixels->rgba[at + 2]);
        }
        kept = std::move(pixels);
        return kept.get();
    }

    /**
     * Draws the panel with the pointer at a place and saves it as an image, at the size the framework
     * rasterizes the panel. A few frames are drawn first: ImGui needs them to find what the pointer is on, and
     * to scroll to a row. What is given to run before them draws the frames that bring the panel to the
     * state it is drawn in, as a press that opens a list. The place of the pointer is asked after it, so it can
     * be on a popup it opened.
     */
    std::string renderToFile(FullPanel& panel, const std::string& name, const std::function<ImVec2()>& pointerAfter, const bool pressed = false,
        const std::function<void()>& before = {})
    {
        const test_panel::PanelContext context;
        // an image is drawn with its pixels as its texture, which the rasterizer reads. A config spec's texture is
        // the config spec showcase's, and any other is not there
        panel.setImageDrawer({ .textureSize = [](const std::string& texture) -> std::optional<ImVec2> {
                                  const auto* pixels = showcaseTexture(texture);
                                  return pixels ? std::optional(ImVec2(static_cast<float>(pixels->width), static_cast<float>(pixels->height))) : std::nullopt;
                              },
            .draw =
                [](const model::Image& image, const ImVec2& min, const ImVec2& max) {
                    const auto* pixels = image.pixels ? image.pixels.get() : showcaseTexture(image.texture);
                    ImGui::GetWindowDrawList()->AddImage(static_cast<ImTextureID>(reinterpret_cast<std::uintptr_t>(pixels)), min, max);
                },
            .drawIcon =
                [](const std::string& texture, const ImVec2& min, const ImVec2& max, const ImU32 tint) {
                    if (const auto* pixels = showcaseTexture(texture)) {
                        ImGui::GetWindowDrawList()->AddImage(static_cast<ImTextureID>(reinterpret_cast<std::uintptr_t>(pixels)), min, max, ImVec2(0, 0), ImVec2(1, 1), tint);
                    }
                } });
        if (before) {
            before();
        }
        // the ray comes there, and then the trigger is pulled and held
        const auto pointer = pointerAfter();
        for (int i = 0; i < 5; ++i) {
            test_panel::drawFrame(panel, pointer, pressed && i >= 3);
        }
        return test_render::saveRender(name);
    }

    /**
     * Renders the panel as `renderToFile` does, with the ray at a place known before `before` runs.
     */
    std::string renderToFile(FullPanel& panel, const std::string& name, const ImVec2 pointer, const bool pressed = false, const std::function<void()>& before = {})
    {
        return renderToFile(
            panel,
            name,
            [pointer] {
                return pointer;
            },
            pressed,
            before);
    }

    model::Item setting(const model::SettingType type, std::string text, model::ValueOptions valueOptions = {})
    {
        return model::Setting{ .type = type, .text = std::move(text), .valueOptions = std::move(valueOptions) };
    }

    /**
     * The options of a choice, each with its place in the list as its value.
     */
    model::ValueOptions optionsOf(const std::vector<std::string>& texts)
    {
        model::ValueOptions valueOptions;
        for (const auto& text : texts) {
            valueOptions.options.push_back({ .value = static_cast<int>(valueOptions.options.size()), .text = text });
        }
        return valueOptions;
    }

    /**
     * A page with a row of every kind a mod's menu has, some of them in sections.
     */
    model::Page pageOfEveryRow(std::string name)
    {
        using model::SettingType;

        model::Group general{ .text = "General", .items = {} };
        general.items.push_back(setting(SettingType::Switcher, "Enable the feature"));
        general.items.push_back(setting(SettingType::Slider, "Strength", { .min = 0.0f, .max = 2.0f, .step = 0.1f, .options = {} }));
        general.items.push_back(setting(SettingType::Stepper, "Hours per battery", optionsOf({ "2", "4", "8" })));
        general.items.push_back(setting(SettingType::Dropdown, "Mode", optionsOf({ "Spot", "Flood", "Lantern" })));
        general.items.push_back(model::Spacer{ .lines = 2 });
        general.items.push_back(setting(SettingType::Switcher, "A name that is too long for the room a row has before what the row is"));

        model::Group tools{ .text = "Tools", .items = {} };
        tools.items.push_back(setting(SettingType::TextInput, "Name of the settlement"));
        tools.items.push_back(model::Hotkey{ .id = "openMenu", .text = "Open the menu" });
        tools.items.push_back(model::Button{ .text = "Reset everything" });
        tools.items.push_back(model::Placeholder{ .text = "A row with no type", .type = "" });

        model::Page page{ .name = std::move(name), .items = {} };
        page.items.push_back(model::Text{ .lines = model::parseMarkup("<p align='center'><font size='24'>The mod's title</font></p>"
                                                                      "<p>What the mod is, in a text row at the top of its page. It is long enough to be wrapped to the "
                                                                      "width of the rows, <font color='#FFFFFF'>with some words in a color of their own</font>.</p><br>"
                                                                      "<p align='right'><font size='16'>A note in the detail size, at the right</font></p>") });
        page.items.push_back(model::Image{});
        page.items.push_back(model::Text{ .lines = model::plainLines("A text row with no tags.\nIts second line.") });
        page.items.push_back(std::move(general));
        page.items.push_back(std::move(tools));
        return page;
    }

    /**
     * A page with more rows than the pane has room for.
     */
    model::Page longPage(std::string name)
    {
        model::Page page{ .name = std::move(name), .items = {} };
        for (int i = 1; i <= 24; ++i) {
            page.items.push_back(setting(model::SettingType::Switcher, std::format("Option {}", i)));
        }
        return page;
    }

    model::Mod modOf(const std::string& name, const std::vector<std::string>& pages = {})
    {
        model::Mod mod{ .name = name, .displayName = name, .frontPage = pageOfEveryRow({}), .pages = {} };
        for (const auto& page : pages) {
            mod.pages.push_back(longPage(page));
        }
        return mod;
    }

    /**
     * The panel with the mods of the test set, each with the pages its config has, and FRIK in its quick
     * launch section.
     */
    FullPanel testSetPanel()
    {
        std::vector<model::Mod> mods;
        mods.push_back(modOf("XDI"));
        mods.push_back(modOf("Sim Settlements 2", { "Hotkeys", "Gameplay", "HUD", "Notifications", "Performance", "Tools" }));
        mods.push_back(modOf("Auto Eat and Drink in Survival"));
        mods.push_back(modOf("FallUI - Workbench", { "$General_settings", "$Interface_coloring", "$Workbench_list" }));
        mods.push_back(modOf("Chemfluence"));
        mods.push_back(modOf("NPCs Use Items", { "Factions" }));
        mods.push_back(
            modOf("Workshop Framework", { "Hotkeys", "Settlement Gameplay", "Door Management Options", "Framework Controls", "Message Options", "Tools", "Advanced Controls" }));
        // FallUI sets a page in under another by spaces before its name
        mods.push_back(modOf("FallUI - Inventory",
            { "Interface", "    Coloring", "    Text style", "Lists", "    Pipboy", "    Container/Barter/Companion", "    Columns", "Item cards", "Expert options" }));
        mods.push_back(modOf("Unlimited Survival Mode"));

        FullPanel panel;
        panel.setMods(std::move(mods));
        panel.setQuickLaunch({ { .name = "FRIK", .help = "Opens FRIK's own configuration in the world: body height, arm length, and the weapon and Pip-Boy positions.", .open = [] {
                                    return ui::QuickLaunchResult{};
                                } } });
        return panel;
    }

    /**
     * A panel on a page whose rows have a help of each length: one line, two lines, three lines in the smaller
     * size, more than the footer has room for, and none under a name that is too long for its row.
     */
    FullPanel helpPanel()
    {
        const std::string sentence = "Hides the compass, health, action points and the ammo counter while the Pip-Boy is raised, and brings them back when it is lowered. ";
        const auto row = [](std::string text, std::string help) {
            return model::Setting{ .type = model::SettingType::Switcher, .text = std::move(text), .help = std::move(help), .valueOptions = {} };
        };
        model::Mod mod{ .name = "Help", .displayName = "The help line", .frontPage = {}, .pages = {} };
        mod.frontPage.items.push_back(row("Brightness", "How bright the beam is. (Default: 1.00)"));
        mod.frontPage.items.push_back(row("Hide HUD in Pip-Boy", sentence + "(Default: off)"));
        mod.frontPage.items.push_back(row("Hide HUD in Pip-Boy", sentence + sentence + "(Default: off)"));
        mod.frontPage.items.push_back(row("Hide HUD in Pip-Boy", sentence + sentence + sentence + sentence + "(Default: off)"));
        mod.frontPage.items.push_back(row("A switcher with a name that is much too long for the room a row has before its control and ends in an ellipsis", {}));

        FullPanel panel;
        panel.setMods({ std::move(mod) });
        panel.select({ .mod = 0, .page = {} });
        return panel;
    }

    /**
     * The middle of a row of a page that has rows of controls alone, by its place among them.
     */
    ImVec2 pageRow(const int place)
    {
        const float rowsTop = test_panel::CONTENT_START + theme::TITLEBAR_HEIGHT + theme::SPACE_3;
        return { 700.0f, rowsTop + static_cast<float>(place) * theme::ROW_PITCH + theme::CONTROL_HEIGHT * 0.5f };
    }

    /**
     * The places of a page of a mod on the way to it, by the names of the pages on that way:
     * { "Detailed Examples", "Files" } is the page Files under the page Detailed Examples.
     */
    std::vector<std::size_t> pagePlaces(const model::Mod& mod, const std::initializer_list<std::string_view> path)
    {
        std::vector<std::size_t> places;
        const auto* pages = &mod.pages;
        for (const auto name : path) {
            const auto found = std::ranges::find(*pages, name, &model::Page::name);
            REQUIRE(found != pages->end());
            places.push_back(static_cast<std::size_t>(found - pages->begin()));
            pages = &found->pages;
        }
        return places;
    }

    /**
     * A page of a mod by the names of the pages on the way to it, as `pagePlaces` has them.
     */
    const model::Page& findPage(const model::Mod& mod, const std::initializer_list<std::string_view> path)
    {
        const model::Page* page = nullptr;
        const auto* pages = &mod.pages;
        for (const auto place : pagePlaces(mod, path)) {
            page = &(*pages)[place];
            pages = &page->pages;
        }
        REQUIRE(page);
        return *page;
    }

    /**
     * Shows a mod of the panel by its name, and one of its pages by the names of the pages on the way to it.
     */
    void select(FullPanel& panel, const std::string_view mod, const std::initializer_list<std::string_view> path = {})
    {
        const auto& mods = panel.mods();
        const auto found = std::ranges::find(mods, mod, &model::Mod::displayName);
        REQUIRE(found != mods.end());
        panel.select({ .mod = static_cast<std::size_t>(found - mods.begin()), .page = pagePlaces(*found, path) });
    }
}

TEST_CASE("FullPanel render: the menu's front page", "[.render]")
{
    auto panel = testSetPanel();
    WARN("Saved " << renderToFile(panel, "front-page", POINTER_AWAY));
}

TEST_CASE("FullPanel render: the VR panel's resize grip at its bottom right corner, at rest and lit under the ray", "[.render]")
{
    using f4cf::imgui::internal::WindowGesture;
    for (const auto& [name, lit] : { std::pair{ "resize-grip-rest", WindowGesture::None }, std::pair{ "resize-grip-lit", WindowGesture::ResizeRight } }) {
        auto panel = testSetPanel();
        const test_panel::PanelContext context;
        const auto grip = [lit] {
            f4cf::imgui::internal::drawGrips(
                { .origin = ImVec2(0.0f, 0.0f), .size = ImVec2(test_panel::PANEL_WIDTH, test_panel::PANEL_HEIGHT), .border = theme::BORDER_PANEL, .radius = theme::RADIUS_PANEL },
                false,
                f4cf::imgui::PANEL_GRIP_PIXELS,
                f4cf::imgui::PANEL_GRIP_HIT_PIXELS,
                lit);
        };
        // the ray on the grip, inside the corner's square
        const ImVec2 pointer = lit == WindowGesture::None ? POINTER_AWAY : ImVec2(test_panel::PANEL_WIDTH - 24.0f, test_panel::PANEL_HEIGHT - 24.0f);
        for (int i = 0; i < 5; ++i) {
            test_panel::drawFrame(panel, pointer, false, grip);
        }
        WARN("Saved " << test_render::saveRender(name));
    }
}

TEST_CASE("FullPanel render: Help until it is first opened", "[.render]")
{
    auto panel = testSetPanel();
    panel.setHighlightHelp(true, {});
    WARN("Saved " << renderToFile(panel, "front-page-help-highlighted", POINTER_AWAY));
}

TEST_CASE("FullPanel render: the ray on a quick launch row", "[.render]")
{
    auto panel = testSetPanel();
    WARN("Saved " << renderToFile(panel, "front-page-quick-launch-hover", ImVec2(640.0f, 215.0f)));
}

TEST_CASE("FullPanel render: the quick launch section folded with the ray on its heading", "[.render]")
{
    auto panel = testSetPanel();
    const ImVec2 heading(640.0f, 171.0f);
    WARN("Saved " << renderToFile(panel, "front-page-quick-launch-folded", heading, false, [&panel, heading] {
        for (const bool pressed : { false, false, true, false }) {
            test_panel::drawFrame(panel, heading, pressed);
        }
    }));
}

TEST_CASE("FullPanel render: the menu's front page with Recent and a tip, with the ray on a recent mod", "[.render]")
{
    auto panel = testSetPanel();
    panel.setRecentMods({ { "Sim Settlements 2", { "Gameplay" } }, { "FallUI - Inventory", { "    Coloring" } }, { "XDI", {} }, { "Chemfluence", {} } }, {});
    panel.setTips({ "Long press the grip on either hand while pointing to move the menu.", "Select ? in the title bar on any page for Help: the menu's controls and marks." });
    WARN("Saved " << renderToFile(panel, "front-page-recent", ImVec2(640.0f, 335.0f)));
}

TEST_CASE("FullPanel render: a fresh install's front page, the overview and its tips", "[.render]")
{
    auto panel = testSetPanel();
    panel.setQuickLaunch({});
    panel.setTips({ "Search finds a setting by its name in every mod.", "Press Esc to go back a page, or to close the menu from its front page." });
    WARN("Saved " << renderToFile(panel, "front-page-fresh", POINTER_AWAY));
}

TEST_CASE("FullPanel render: no mods and no quick launch", "[.render]")
{
    FullPanel panel;
    WARN("Saved " << renderToFile(panel, "front-page-empty", POINTER_AWAY));
}

TEST_CASE("FullPanel render: mods that are not available, in the tree and in the notices, with the ray on one", "[.render]")
{
    const auto notAvailable = [](const std::string& name, const std::string& reason) {
        return model::Mod{ .name = name, .displayName = name, .frontPage = {}, .pages = {}, .notAvailable = reason };
    };
    std::vector<model::Mod> mods;
    mods.push_back(modOf("XDI"));
    mods.push_back(modOf("Chemfluence"));
    mods.push_back(notAvailable("Sim Settlements 2", "its plugin SS2.esm is not loaded"));
    mods.push_back(notAvailable("BrokenConfig", "its config cannot be read"));
    mods.push_back(modOf("Workshop Framework", { "Hotkeys", "Settlement Gameplay" }));

    FullPanel panel;
    panel.setMods(std::move(mods));
    panel.setQuickLaunch({ { .name = "FRIK", .help = "Opens FRIK's own configuration in the world.", .open = [] {
                                return ui::QuickLaunchResult{};
                            } } });

    // the third row of the tree, which is Sim Settlements 2's in the order of the names
    const float rowsTop = test_panel::CONTENT_START + theme::TITLEBAR_HEIGHT + theme::SPACE_3 + theme::SPACE_2 + 40.0f + theme::SPACE_1;
    const ImVec2 onRow(test_panel::CONTENT_START + theme::SPACE_2 + 100.0f, rowsTop + 2.0f * (theme::CONTROL_HEIGHT + theme::SPACE_1) + theme::CONTROL_HEIGHT * 0.5f);
    WARN("Saved " << renderToFile(panel, "mods-not-available", onRow));
}

TEST_CASE("FullPanel render: the search field idle, under the ray, typed in, with a query and Clear under the ray, and nothing found", "[.render]")
{
    const auto specs = spec::loadConfigSpecs(MODS_CONFIG_SPEC_SHOWCASE_DIR);
    const float fieldTop = test_panel::CONTENT_START + theme::TITLEBAR_HEIGHT + theme::SPACE_3 + theme::SPACE_2;
    const ImVec2 onField(test_panel::CONTENT_START + theme::SPACE_2 + 100.0f, fieldTop + 20.0f);
    constexpr float ROW_WIDTH = theme::NAV_WIDTH - theme::SPACE_2 - (theme::SPACE_1 + theme::SCROLLBAR_SIZE + theme::SPACE_1);
    const ImVec2 onClear(test_panel::CONTENT_START + theme::SPACE_2 + ROW_WIDTH - theme::SPACE_1 - 16.0f, onField.y);

    // the test set and the config spec showcase, searched for a query: typed and left in the field, or as it is typed
    const auto render = [&](const char* query, const bool typing, const std::string& name, const ImVec2 pointer, const std::function<void(FullPanel&)>& after = {}) {
        auto panel = testSetPanel();
        auto mods = panel.mods();
        mods.insert(mods.end(), specs.begin(), specs.end());
        panel.setMods(std::move(mods));
        WARN("Saved " << renderToFile(panel, name, pointer, false, [&] {
            if (!*query) {
                return;
            }
            for (const bool held : { false, false, true, false, false }) {
                test_panel::drawFrame(panel, onField, held);
            }
            ImGui::GetIO().AddInputCharactersUTF8(query);
            test_panel::drawFrame(panel, POINTER_AWAY);
            if (!typing) {
                for (const bool down : { true, false }) {
                    ImGui::GetIO().AddKeyEvent(ImGuiKey_Enter, down);
                    test_panel::drawFrame(panel, POINTER_AWAY);
                }
            }
            if (after) {
                after(panel);
            }
        }));
    };
    render("", false, "search-idle", POINTER_AWAY);
    render("", false, "search-idle-under-ray", onField);
    render("col", true, "search-typing", POINTER_AWAY);
    render("col", false, "search-query-clear-under-ray", onClear, [](FullPanel& panel) {
        select(panel, "Mods Config FO4: Showcase");
    });
    // a page of one mod is selected, and not the page in the same place of another
    render("col", false, "search-page-selected", POINTER_AWAY, [](FullPanel& panel) {
        select(panel, "FallUI - Inventory", { "    Coloring" });
    });
    render("show col", false, "search-query-mod-and-row", POINTER_AWAY);
    render("holz", true, "search-nothing-found", POINTER_AWAY);

    // a page reached while searching has its rows that match, in their sections, which are open
    const auto sections = [](FullPanel& panel) {
        select(panel, "Mods Config FO4: Showcase", { "Detailed Examples", "Sections" });
    };
    render("reach", false, "search-page-filtered", POINTER_AWAY, sections);

    // Back shows it whole, with the focus ring on the last row the ray was on, and the section it is in open
    const ImVec2 onReach(700.0f, 207.0f);
    render("reach", false, "search-page-whole", POINTER_AWAY, [&](FullPanel& panel) {
        sections(panel);
        for (int i = 0; i < 3; ++i) {
            test_panel::drawFrame(panel, onReach);
        }
        panel.back();
    });

    // a page with no row that matches says how many do
    render("reach", false, "search-page-pick", POINTER_AWAY, [](FullPanel& panel) {
        select(panel, "Mods Config FO4: Showcase");
    });
}

TEST_CASE("FullPanel render: rows that match and that a condition hides, dimmed with the switch that shows them, while searching", "[.render]")
{
    model::Mod mod{ .name = "Flashlight", .displayName = "Immersive Flashlight", .frontPage = {}, .pages = {} };
    const auto row = [](std::string text) {
        return model::Setting{ .id = text, .type = model::SettingType::Switcher, .text = std::move(text), .help = {}, .valueOptions = {}, .storage = {} };
    };
    const auto shownBy = [&row](std::string text, std::string by) {
        auto hidden = row(std::move(text));
        hidden.visibleWhen = model::Condition{ .kind = model::Condition::Kind::On, .setting = std::move(by), .conditions = {} };
        return hidden;
    };
    model::Group advanced{ .text = "Advanced",
        .items = { row("Show advanced"), shownBy("Intensity", "Show advanced"), shownBy("Intensity falloff", "Show advanced") },
        .visibleWhen = {} };
    mod.pages.push_back({ .name = "Beam", .items = { row("Beam width"), std::move(advanced) } });

    mcm::McmStore store;
    FullPanel panel;
    panel.setStore(model::Source::Mcm, &store);
    panel.setMods({ std::move(mod) });
    const float fieldY = test_panel::CONTENT_START + theme::TITLEBAR_HEIGHT + theme::SPACE_3 + theme::SPACE_2 + 20.0f;
    const ImVec2 onField(test_panel::CONTENT_START + theme::SPACE_2 + 100.0f, fieldY);
    WARN("Saved " << renderToFile(panel, "search-page-hidden", POINTER_AWAY, false, [&] {
        for (const bool held : { false, false, true, false, false }) {
            test_panel::drawFrame(panel, onField, held);
        }
        ImGui::GetIO().AddInputCharactersUTF8("intens");
        test_panel::drawFrame(panel, POINTER_AWAY);
        for (const bool down : { true, false }) {
            ImGui::GetIO().AddKeyEvent(ImGuiKey_Enter, down);
            test_panel::drawFrame(panel, POINTER_AWAY);
        }
        panel.select({ .mod = 0, .page = { 0 } });
    }));
}

TEST_CASE("FullPanel render: a mod's front page, with the ray on the row of another mod", "[.render]")
{
    auto panel = testSetPanel();
    select(panel, "Sim Settlements 2");
    WARN("Saved " << renderToFile(panel, "mod-front-page", ImVec2(150.0f, 275.0f)));
}

TEST_CASE("FullPanel render: a mod with no pages keeps its arrow when it is selected", "[.render]")
{
    auto panel = testSetPanel();
    select(panel, "Chemfluence");
    WARN("Saved " << renderToFile(panel, "mod-no-pages", POINTER_AWAY));
}

TEST_CASE("FullPanel render: a page of a mod, with the ray on the mod's breadcrumb", "[.render]")
{
    auto panel = testSetPanel();
    select(panel, "Sim Settlements 2", { "Gameplay" });
    WARN("Saved " << renderToFile(panel, "mod-page", ImVec2(360.0f, 50.0f)));
}

TEST_CASE("FullPanel render: the Help page over a page of a mod, with the ray on Help", "[.render]")
{
    auto panel = testSetPanel();
    select(panel, "Sim Settlements 2", { "Gameplay" });
    // the shipped config's buttons and bindings
    panel.setControls(ui::menuControls({
        .openMenu = { .hand = input::Hand::Primary,
            .type = input::ActivationType::LongPress,
            .button = vr::k_EButton_SteamVR_Touchpad,
            .modifier = input::InputModifier{ .button = vr::k_EButton_SteamVR_Touchpad, .hand = input::Hand::Offhand },
            .duration = 1.5f },
        .back = { .hand = input::Hand::Any, .type = input::ActivationType::Tap, .button = vr::k_EButton_Grip },
        .move = { .hand = input::Hand::Any, .type = input::ActivationType::LongPress, .button = vr::k_EButton_Grip, .duration = 0.3f },
        .recenter = { .hand = input::Hand::Offhand, .type = input::ActivationType::LongPress, .button = vr::k_EButton_SteamVR_Touchpad },
        .leftHanded = false,
    }));
    // Help, the third button from the right of the title bar
    const ImVec2 help(test_panel::PANEL_WIDTH - test_panel::CONTENT_START - theme::SPACE_2 * 3.0f - theme::CONTROL_HEIGHT * 2.5f,
        test_panel::CONTENT_START + theme::TITLEBAR_HEIGHT * 0.5f);
    WARN("Saved " << renderToFile(panel, "help-page", help, false, [&panel, help] {
        for (const bool pressed : { false, false, true, false }) {
            test_panel::drawFrame(panel, help, pressed);
        }
    }));

    // scrolled as the thumbstick scrolls it: to Changes, with the marks of when a change takes effect, and to its end,
    // with Marks and MCM
    const ImVec2 content(800.0f, 400.0f);
    for (const auto& [name, frames] : { std::pair{ "help-page-changes", 2 }, std::pair{ "help-page-end", 20 } }) {
        WARN("Saved " << renderToFile(panel, name, content, false, [&panel, content, frames] {
            for (int frame = 0; frame < frames; ++frame) {
                ImGui::GetIO().AddMouseWheelEvent(0.0f, -5.0f);
                test_panel::drawFrame(panel, content);
            }
        }));
    }
}

TEST_CASE("FullPanel render: the mark of when a pending change takes effect on each row, the help line's tag of a live, a save and a restart one, and a pending row's Discard",
    "[.render]")
{
    const test_files::TempFolder myGames;
    myGames.write(R"(Mods_Config\MyMod\MyMod.toml)", "[Main]\r\n");
    spec::ConfigSpecStore store({}, myGames.path);
    auto mod = spec::loadConfigSpec(R"({
        "minSchemaVersion": 1, "modName": "MyMod", "displayName": "Immersive Flashlight VR",
        "files": { "main": { "format": "toml", "root": "myGames", "path": "Mods_Config/MyMod/MyMod.toml" } },
        "defaultFile": "main",
        "content": [
            { "type": "slider", "valueType": "float", "text": "Brightness", "help": "How bright the beam is.", "default": 1.0, "applies": "live",
              "valueOptions": { "min": 0.0, "max": 2.0, "step": 0.05 }, "storage": { "path": ["Main", "fBrightness"] } },
            { "type": "slider", "valueType": "float", "text": "Holster size", "help": "How large the holsters are drawn.", "default": 1.0, "applies": "save",
              "valueOptions": { "min": 0.5, "max": 1.5, "step": 0.05 }, "storage": { "path": ["Main", "fHolster"] } },
            { "type": "switcher", "text": "Shadows", "help": "Draws the beam's shadows.", "default": false, "applies": "restart",
              "warnings": [ { "when": { "setting": "Shadows:Main", "equals": true }, "text": "Costly." } ], "storage": { "path": ["Main", "Shadows"] } },
            { "type": "switcher", "text": "Not known", "help": "Its mod does not say when it takes effect.", "default": false, "storage": { "path": ["Main", "bUnknown"] } },
            { "type": "switcher", "text": "Not changed", "default": false, "applies": "restart", "storage": { "path": ["Main", "bClean"] } }
        ]
    })");
    REQUIRE(mod);
    FullPanel panel;
    panel.setStore(model::Source::ConfigSpec, &store);
    panel.setMods({ std::move(*mod) });
    panel.select({ .mod = 0, .page = {} });
    const auto& items = panel.mods()[0].frontPage.items;
    store.set(std::get<model::Setting>(items[0]), 1.25f);
    store.set(std::get<model::Setting>(items[1]), 0.8f);
    store.set(std::get<model::Setting>(items[2]), true);
    store.set(std::get<model::Setting>(items[3]), true);

    WARN("Saved " << renderToFile(panel, "applies-live", pageRow(0)));
    WARN("Saved " << renderToFile(panel, "applies-save", pageRow(1)));
    WARN("Saved " << renderToFile(panel, "applies-restart", pageRow(2)));
    WARN("Saved " << renderToFile(panel, "applies-unknown", pageRow(3)));

    // with the ray on the Discard of the live one
    const float slot = test_panel::PANEL_WIDTH - test_panel::CONTENT_START - theme::SCROLLBAR_SIZE - theme::SPACE_2 - theme::CONTROL_HEIGHT * 0.5f;
    WARN("Saved " << renderToFile(panel, "discard-hover", ImVec2(slot, pageRow(0).y)));
}

TEST_CASE("FullPanel render: settings another mod overrides, a binding with the ray on it and a pending switcher, beside one that is not", "[.render]")
{
    const test_files::TempFolder myGames;
    myGames.write(R"(Mods_Config\FRIK\FRIK.toml)", "[Fallout4VRBody]\r\n");
    spec::ConfigSpecStore store({}, myGames.path);
    store.clientCalls().addClient("FRIK", { .overrides = [](const model::ClientSetting& setting) {
        if (setting.id == "pipboy") {
            return std::vector<model::ClientOverride>{ { .owner = "ROCK", .value = "{ hand = \"left\", type = \"release\", button = \"menu\", duration = 0.5 }"s } };
        }
        if (setting.id == "openConfig") {
            return std::vector<model::ClientOverride>{ { .owner = "Mods Config FO4 VR", .value = "{ type = \"none\" }"s } };
        }
        return std::vector<model::ClientOverride>{};
    } });
    auto mod = spec::loadConfigSpec(R"({
        "minSchemaVersion": 1, "modName": "FRIK", "displayName": "FRIK", "applies": "live",
        "files": { "main": { "format": "toml", "root": "myGames", "path": "Mods_Config/FRIK/FRIK.toml" } },
        "defaultFile": "main",
        "content": [
            { "id": "pipboy", "type": "cf.inputBinding", "text": "Open Pip-Boy", "help": "Opens the Pip-Boy on your wrist.", "default": { "hand": "offhand", "type": "tap", "button": "trigger" },
              "storage": { "path": ["Fallout4VRBody", "kPipboyOpenButton"] } },
            { "id": "openConfig", "type": "cf.inputBinding", "text": "Open config", "default": { "hand": "primary", "type": "longpress", "button": "thumbstick", "duration": 1.5 },
              "storage": { "path": ["Fallout4VRBody", "kOpenConfigButton"] } },
            { "id": "dampen", "type": "switcher", "text": "Dampen hands", "help": "Smooths the hands' motion.", "default": false,
              "storage": { "path": ["Fallout4VRBody", "bDampenHands"] } }
        ]
    })");
    REQUIRE(mod);
    FullPanel panel;
    panel.setStore(model::Source::ConfigSpec, &store);
    panel.setMods({ std::move(*mod) });
    panel.select({ .mod = 0, .page = {} });
    store.set(std::get<model::Setting>(panel.mods()[0].frontPage.items[1]), "{ type = \"none\" }"s);

    WARN("Saved " << renderToFile(panel, "overridden-binding", pageRow(0)));
    WARN("Saved " << renderToFile(panel, "overridden-pending", pageRow(1)));
}

TEST_CASE("FullPanel render: the pending dot on the tree's pages with unsaved changes: a closed page with the ray on it, a disabled one and the selected one", "[.render]")
{
    const test_files::TempFolder myGames;
    myGames.write(R"(Mods_Config\MyMod\MyMod.toml)", "[Main]\r\n");
    spec::ConfigSpecStore store({}, myGames.path);
    const auto setting = [](const std::string_view text, const std::string_view key) {
        return std::format(R"({{ "type": "switcher", "text": "{}", "default": false, "storage": {{ "path": ["Main", "{}"] }} }})", text, key);
    };
    auto mod = spec::loadConfigSpec(std::format(R"({{
        "minSchemaVersion": 1, "modName": "MyMod", "displayName": "Immersive Flashlight VR",
        "files": {{ "main": {{ "format": "toml", "root": "myGames", "path": "Mods_Config/MyMod/MyMod.toml" }} }},
        "defaultFile": "main",
        "content": [ {}, {} ],
        "pages": [
            {{ "pageDisplayName": "Holsters", "content": [ {} ],
              "pages": [ {{ "pageDisplayName": "Left hip", "content": [ {} ] }}, {{ "pageDisplayName": "Right hip", "content": [ {} ] }} ] }},
            {{ "pageDisplayName": "Experimental options of the beam", "enabledWhen": {{ "setting": "bUnlock:Main", "equals": true }}, "content": [ {} ] }},
            {{ "pageDisplayName": "Beam", "content": [ {} ] }}
        ]
    }})",
        setting("Enable", "bEnable"),
        setting("Unlock", "bUnlock"),
        setting("Holsters", "bHolsters"),
        setting("Left hip", "bLeft"),
        setting("Right hip", "bRight"),
        setting("Experimental", "bExperimental"),
        setting("Shadows", "bShadows")));
    REQUIRE(mod);
    const auto settingOf = [](const model::Page& page) -> const model::Setting& {
        return std::get<model::Setting>(page.items[0]);
    };

    // a change on the front page, on both pages under Holsters, on the disabled page and on Beam, made in the
    // session the panel opens: the store knows a setting by its place in the panel's mods
    const auto render = [&](const std::vector<std::size_t>& page, const std::string& name, const ImVec2 pointer) {
        FullPanel panel;
        panel.setStore(model::Source::ConfigSpec, &store);
        panel.setMods({ *mod });
        panel.select({ .mod = 0, .page = page });
        const auto& shown = panel.mods()[0];
        CHECK(store.set(settingOf(shown.frontPage), true));
        CHECK(store.set(settingOf(shown.pages[0].pages[0]), true));
        CHECK(store.set(settingOf(shown.pages[0].pages[1]), true));
        CHECK(store.set(settingOf(shown.pages[1]), true));
        CHECK(store.set(settingOf(shown.pages[2]), true));
        WARN("Saved " << renderToFile(panel, name, pointer));
    };
    // the rows of the tree: the mod's, then its pages
    const float rowsTop = test_panel::CONTENT_START + theme::TITLEBAR_HEIGHT + theme::SPACE_3 + theme::SPACE_2 + 40.0f + theme::SPACE_1;
    const auto treeRow = [rowsTop](const int row) {
        return ImVec2(test_panel::CONTENT_START + theme::SPACE_2 + 100.0f,
            rowsTop + static_cast<float>(row) * (theme::CONTROL_HEIGHT + theme::SPACE_1) + theme::CONTROL_HEIGHT * 0.5f);
    };
    // Beam selected: Holsters closed on its two pages' changes, with the ray on it
    render({ 2 }, "tree-unsaved-closed", treeRow(1));
    // Left hip selected: Holsters open with no change of its own, and the ray on the disabled page
    render({ 0, 0 }, "tree-unsaved-open", treeRow(4));
}

TEST_CASE("FullPanel render: a page under the tree's last rows is scrolled to", "[.render]")
{
    auto panel = testSetPanel();
    select(panel, "Workshop Framework", { "Advanced Controls" });
    WARN("Saved " << renderToFile(panel, "mod-page-scrolled-to", POINTER_AWAY));
}

TEST_CASE("FullPanel render: pages that are set in under another by spaces", "[.render]")
{
    auto panel = testSetPanel();
    select(panel, "FallUI - Inventory", { "    Container/Barter/Companion" });
    WARN("Saved " << renderToFile(panel, "mod-page-set-in", POINTER_AWAY));
}

TEST_CASE("FullPanel render: the pages of the MCM showcase", "[.render]")
{
    // the showcase is a Data folder, installed in a game's folder, which its dropdownFiles list files from
    const test_files::TempFolder game;
    std::filesystem::copy(std::filesystem::path(MODS_CONFIG_MCM_SHOWCASE_DIR).parent_path().parent_path(), game.path / "Data", std::filesystem::copy_options::recursive);
    const auto mods = mcm::loadConfigs(game.path / "Data" / "MCM" / "Config");
    REQUIRE(mods.size() == 1);

    // the showcase has no game plugin, so none of its globals is in the game. Its ModSettings are its defaults
    test_globals::TestGlobals globals;
    // the forms of Fallout4.esm its page of texts from the game reads, as the game has them
    test_properties::TestProperties properties;
    properties.formTexts[{ "Fallout4.esm", 0x2C2, false }] = "Strength";
    properties.formTexts[{ "Fallout4.esm", 0x2C2, true }] =
        "Strength is a measure of your raw physical power. It affects how much you can carry, and the damage of all melee attacks.";
    properties.formTexts[{ "Fallout4.esm", 0x23736, false }] = "Stimpak";
    mcm::McmStore store(game.path / "Data" / "MCM");

    // a panel for each image: a panel sets its style once, on the ImGui context it is first drawn in
    const auto render = [&mods, &store](std::vector<std::size_t> page, const std::string& name) {
        FullPanel panel;
        panel.setStore(model::Source::Mcm, &store);
        panel.setMods(mods);
        panel.select({ .mod = 0, .page = std::move(page) });
        WARN("Saved " << renderToFile(panel, name, POINTER_AWAY));
    };
    render({}, "mcm-showcase-front-page");
    for (std::size_t page = 0; page < mods[0].pages.size(); ++page) {
        render({ page }, std::format("mcm-showcase-page-{}", page + 1));
    }

    // the colors of sliders at the end of the page of sliders, scrolled as the thumbstick scrolls it
    const auto sliders = std::ranges::find(mods[0].pages, "Sliders", &model::Page::name);
    REQUIRE(sliders != mods[0].pages.end());
    FullPanel panel;
    panel.setStore(model::Source::Mcm, &store);
    panel.setMods(mods);
    panel.select({ .mod = 0, .page = { static_cast<std::size_t>(sliders - mods[0].pages.begin()) } });
    const auto scrollToEnd = [&panel] {
        test_panel::drawFrame(panel, pageRow(3));
        test_panel::drawFrame(panel, pageRow(3));
        ImGui::GetIO().AddMouseWheelEvent(0.0f, -100.0f);
        test_panel::drawFrame(panel, pageRow(3));
    };
    WARN("Saved " << renderToFile(panel, "mcm-showcase-slider-colors", POINTER_AWAY, false, scrollToEnd));

    // the frame of a mod's own controls in Flash, at the end of the page of images
    const auto images = std::ranges::find(mods[0].pages, "Images", &model::Page::name);
    REQUIRE(images != mods[0].pages.end());
    FullPanel imagesPanel;
    imagesPanel.setStore(model::Source::Mcm, &store);
    imagesPanel.setMods(mods);
    imagesPanel.select({ .mod = 0, .page = { static_cast<std::size_t>(images - mods[0].pages.begin()) } });
    const auto scrollImagesToEnd = [&imagesPanel] {
        test_panel::drawFrame(imagesPanel, pageRow(3));
        test_panel::drawFrame(imagesPanel, pageRow(3));
        ImGui::GetIO().AddMouseWheelEvent(0.0f, -100.0f);
        test_panel::drawFrame(imagesPanel, pageRow(3));
    };
    WARN("Saved " << renderToFile(imagesPanel, "mcm-showcase-flash-controls", POINTER_AWAY, false, scrollImagesToEnd));
}

TEST_CASE("FullPanel render: the pages of the mod's own config spec, with the ray on the row of a page with a help", "[.render]")
{
    const auto mods = test_own_config_spec::ownConfigSpecs();
    REQUIRE(mods.size() == 1);
    // its values are the shipped config's, in a My Games folder of its own
    const test_files::TempFolder myGames;
    const auto configFolder = myGames.path / "Mods_Config" / "ModsConfigFO4VR";
    std::filesystem::create_directories(configFolder);
    std::filesystem::copy_file(MODS_CONFIG_SHIPPED_CONFIG, configFolder / "ModsConfigFO4VR.toml");
    spec::ConfigSpecStore store({}, myGames.path);

    // a panel for each image: a panel sets its style once, on the ImGui context it is first drawn in
    const auto render = [&mods, &store](std::vector<std::size_t> page, const std::string& name, const ImVec2& pointer, const float wheel = 0.0f) {
        FullPanel panel;
        panel.setStore(model::Source::ConfigSpec, &store);
        panel.setMods(mods);
        panel.select({ .mod = 0, .page = std::move(page) });
        // the page scrolled down by the wheel's lines, with the pointer on it
        const auto scroll = [&panel, wheel] {
            if (wheel <= 0.0f) {
                return;
            }
            test_panel::drawFrame(panel, pageRow(3));
            test_panel::drawFrame(panel, pageRow(3));
            ImGui::GetIO().AddMouseWheelEvent(0.0f, -wheel);
            test_panel::drawFrame(panel, pageRow(3));
        };
        WARN("Saved " << renderToFile(panel, name, pointer, false, scroll));
    };
    // the second row of the tree, which is the config spec's first page
    const float rowsTop = test_panel::CONTENT_START + theme::TITLEBAR_HEIGHT + theme::SPACE_3 + theme::SPACE_2 + 40.0f + theme::SPACE_1;
    const ImVec2 onPage(test_panel::CONTENT_START + theme::SPACE_2 + 100.0f, rowsTop + theme::CONTROL_HEIGHT + theme::SPACE_1 + theme::CONTROL_HEIGHT * 0.5f);
    render({}, "config-spec-front-page", onPage);
    for (std::size_t page = 0; page < mods[0].pages.size(); ++page) {
        render({ page }, std::format("config-spec-page-{}", page + 1), POINTER_AWAY);
    }
    // the Panel page further down: the room for the rows with its reset, the bindings and the pause menu's entry
    render({ 0 }, "config-spec-page-1-scrolled", POINTER_AWAY, 6.0f);
}

TEST_CASE("FullPanel render: hidden and disabled pages", "[.render]")
{
    const auto mod = spec::loadConfigSpec(R"({
        "minSchemaVersion": 1, "modName": "MyMod", "displayName": "My Mod", "applies": "save",
        "content": [ { "type": "text", "text": "Page conditions affect navigation and are inherited by child pages." } ],
        "pages": [
            { "pageDisplayName": "Conditional", "help": "Available when the mod is ready.",
              "visibleWhen": { "clientState": "visible" }, "enabledWhen": { "clientState": "ready" },
              "content": [ { "type": "text", "text": "The conditional page is enabled." } ],
              "pages": [ { "pageDisplayName": "Child", "content": [ { "type": "text", "text": "Child inherits the page conditions." } ] } ] },
            { "pageDisplayName": "Always available", "content": [ { "type": "text", "text": "Always available." } ] }
        ]
    })");
    REQUIRE(mod);
    spec::ConfigSpecStore store({}, {});
    bool visible = true;
    bool ready = false;
    store.clientCalls().addClient("MyMod",
        test_clients::TestClient{ .states = { { "visible",
                                                  [&] {
                                                      return std::optional<model::Value>(visible);
                                                  } },
                                      { "ready",
                                          [&] {
                                              return std::optional<model::Value>(ready);
                                          } } } }
            .calls());
    const auto render = [&](const std::vector<std::size_t>& page, const std::string& name, const ImVec2 pointer = POINTER_AWAY) {
        FullPanel panel;
        panel.setStore(model::Source::ConfigSpec, &store);
        panel.setMods({ *mod });
        panel.select({ .mod = 0, .page = page });
        WARN("Saved " << renderToFile(panel, name, pointer));
    };
    render({}, "pages-disabled", ImVec2(200.0f, 330.0f));
    visible = false;
    render({}, "pages-hidden");
    visible = true;
    ready = true;
    render({ 0, 0 }, "pages-enabled-child");
}

TEST_CASE("FullPanel render: an MCM page whose own plugin is not loaded, with the ray on its row", "[.render]")
{
    const auto mod = mcm::loadConfig(R"({
        "modName": "MyMod", "displayName": "My Mod",
        "content": [ { "type": "text", "text": "A page whose own plugin is not loaded is disabled, and says why." } ],
        "pages": [
            { "pageDisplayName": "Settlements", "pluginRequirements": ["SS2.esm"], "messageIfMissingReqs": "Install Sim Settlements 2 for these settings.",
              "content": [ { "type": "text", "text": "Settlements." } ] },
            { "pageDisplayName": "General", "content": [ { "type": "text", "text": "General." } ] }
        ]
    })",
        {},
        {},
        {},
        [](const std::string_view plugin) {
            return plugin != "SS2.esm";
        });
    REQUIRE(mod);
    mcm::McmStore store;
    FullPanel panel;
    panel.setStore(model::Source::Mcm, &store);
    panel.setMods({ *mod });
    panel.select({ .mod = 0, .page = {} });
    // the second row of the tree, which is the page
    const float rowsTop = test_panel::CONTENT_START + theme::TITLEBAR_HEIGHT + theme::SPACE_3 + theme::SPACE_2 + 40.0f + theme::SPACE_1;
    const ImVec2 onPage(test_panel::CONTENT_START + theme::SPACE_2 + 100.0f, rowsTop + theme::CONTROL_HEIGHT + theme::SPACE_1 + theme::CONTROL_HEIGHT * 0.5f);
    WARN("Saved " << renderToFile(panel, "mcm-page-not-available", onPage));
}

TEST_CASE("FullPanel render: client states in text", "[.render]")
{
    const auto mod = spec::loadConfigSpec(R"({
        "minSchemaVersion": 1, "modName": "MyMod", "displayName": "My Mod", "applies": "save",
        "content": [
            { "type": "text", "text": "<font size='30'><b>Version {clientState:version}</b></font>", "html": true },
            { "type": "text", "text": "<b>Status:</b> <font color='#FFBF33'>{clientState:status}</font>", "html": true },
            { "type": "text", "text": "Items: {clientState:count}   Scale: {clientState:scale}   Ready: {clientState:ready}" },
            { "type": "text", "text": "Literal state value: {clientState:literal}" },
            { "type": "text", "text": "Unregistered state: {clientState:missing}" }
        ]
    })");
    REQUIRE(mod);
    spec::ConfigSpecStore store({}, {});
    std::string version = "1.2.3";
    std::string status = "Ready to configure";
    store.clientCalls().addClient("MyMod",
        test_clients::TestClient{ .states = { { "version",
                                                  [&] {
                                                      return std::optional<model::Value>(version);
                                                  } },
                                      { "status",
                                          [&] {
                                              return std::optional<model::Value>(status);
                                          } },
                                      { "count",
                                          [] {
                                              return std::optional<model::Value>(12);
                                          } },
                                      { "scale",
                                          [] {
                                              return std::optional<model::Value>(1.25f);
                                          } },
                                      { "ready",
                                          [] {
                                              return std::optional<model::Value>(true);
                                          } },
                                      { "literal",
                                          [] {
                                              return std::optional<model::Value>("<b>not markup</b> & {clientState:version}"s);
                                          } } } }
            .calls());
    const auto render = [&mod](spec::ConfigSpecStore& source, const std::string& name) {
        FullPanel panel;
        panel.setStore(model::Source::ConfigSpec, &source);
        panel.setMods({ *mod });
        panel.select({ .mod = 0 });
        WARN("Saved " << renderToFile(panel, name, POINTER_AWAY));
    };
    render(store, "client-text-values");
    version = "1.2.4";
    status = "Calibration complete.\nYour settings are ready.";
    render(store, "client-text-updated");
    spec::ConfigSpecStore alone({}, {});
    render(alone, "client-text-unavailable");
}

TEST_CASE("FullPanel render: the pages of the config spec showcase", "[.render]")
{
    const auto mods = spec::loadConfigSpecs(MODS_CONFIG_SPEC_SHOWCASE_DIR);
    REQUIRE(mods.size() == 1);
    // its files are in the Data folder it is, and its file of My Games is not there
    const test_files::TempFolder myGames;
    spec::ConfigSpecStore store(std::filesystem::path(MODS_CONFIG_SPEC_SHOWCASE_DIR).parent_path().parent_path(), myGames.path);

    // a panel for each image: a panel sets its style once, on the ImGui context it is first drawn in
    const auto render = [&mods, &store](const std::vector<std::size_t>& page, const std::string& name) {
        FullPanel panel;
        panel.setStore(model::Source::ConfigSpec, &store);
        panel.setMods(mods);
        panel.select({ .mod = 0, .page = page });
        WARN("Saved " << renderToFile(panel, name, POINTER_AWAY));
    };
    render({}, "config-spec-showcase-front-page");
    // each page, and the pages under it, as config-spec-showcase-page-7-1-1
    std::vector<std::size_t> page;
    const auto renderPages = [&render, &page](this const auto& self, const std::vector<model::Page>& pages) -> void {
        for (std::size_t place = 0; place < pages.size(); ++place) {
            page.push_back(place);
            std::string name = "config-spec-showcase-page";
            for (const auto at : page) {
                name += std::format("-{}", at + 1);
            }
            render(page, name);
            self(pages[place].pages);
            page.pop_back();
        }
    };
    renderPages(mods[0].pages);
}

TEST_CASE("FullPanel render: the bindings of the config spec showcase, one pending, with the ray on one", "[.render]")
{
    const auto mods = spec::loadConfigSpecs(MODS_CONFIG_SPEC_SHOWCASE_DIR);
    REQUIRE(mods.size() == 1);
    const test_files::TempFolder myGames;
    spec::ConfigSpecStore store(std::filesystem::path(MODS_CONFIG_SPEC_SHOWCASE_DIR).parent_path().parent_path(), myGames.path);
    FullPanel panel;
    panel.setStore(model::Source::ConfigSpec, &store);
    panel.setMods(mods);
    // the page Bindings of Detailed Examples
    panel.select({ .mod = 0, .page = { 1, 5 } });
    const auto& bindings = std::get<model::Group>(panel.mods()[0].pages[1].pages[5].items[0]);
    CHECK(store.set(std::get<model::Setting>(bindings.items[2]), R"({ hand = "offhand", type = "double", button = "grip" })"s));
    // the eighth row of the page under its heading
    WARN("Saved " << renderToFile(panel, "config-spec-bindings", ImVec2(650.0f, 546.0f)));
}

TEST_CASE("FullPanel render: the haptics of the config spec showcase, one pending, with the ray on Play, and the list of one open", "[.render]")
{
    const auto mods = spec::loadConfigSpecs(MODS_CONFIG_SPEC_SHOWCASE_DIR);
    REQUIRE(mods.size() == 1);
    const test_files::TempFolder myGames;
    spec::ConfigSpecStore store(std::filesystem::path(MODS_CONFIG_SPEC_SHOWCASE_DIR).parent_path().parent_path(), myGames.path);
    const auto panelOf = [&mods, &store] {
        FullPanel panel;
        panel.setStore(model::Source::ConfigSpec, &store);
        panel.setMods(mods);
        // the page Haptics of Detailed Examples
        panel.select({ .mod = 0, .page = { 1, 6 } });
        return panel;
    };
    // where a control ends at the right, and the rows of the page under its heading
    const float right = test_panel::PANEL_WIDTH - test_panel::CONTENT_START - theme::SCROLLBAR_SIZE - theme::SPACE_2 - theme::CONTROL_HEIGHT - theme::SPACE_2;
    const auto row = [](const int place) {
        return pageRow(place).y + theme::SPACE_6;
    };

    auto panel = panelOf();
    const auto& haptics = std::get<model::Group>(panel.mods()[0].pages[1].pages[6].items[0]);
    CHECK(store.set(std::get<model::Setting>(haptics.items[0]), "Success"s));
    WARN("Saved " << renderToFile(panel, "config-spec-haptics", ImVec2(right - theme::CONTROL_HEIGHT * 0.5f, row(1))));

    // the list of the second, with the ray on an option of it
    auto listed = panelOf();
    const auto open = [&listed, &row] {
        for (const bool held : { false, false, true, false, false }) {
            test_panel::drawFrame(listed, ImVec2(700.0f, row(1)), held);
        }
    };
    WARN("Saved " << renderToFile(listed, "config-spec-haptics-list", ImVec2(right - 150.0f, row(1) + theme::ROW_PITCH * 2.0f), false, open));
}

TEST_CASE("FullPanel render: the colors of the config spec showcase, one pending, and the editor of one with the ray on a channel", "[.render]")
{
    const auto mods = spec::loadConfigSpecs(MODS_CONFIG_SPEC_SHOWCASE_DIR);
    REQUIRE(mods.size() == 1);
    const test_files::TempFolder myGames;
    spec::ConfigSpecStore store(std::filesystem::path(MODS_CONFIG_SPEC_SHOWCASE_DIR).parent_path().parent_path(), myGames.path);
    const auto panelOf = [&mods, &store] {
        FullPanel panel;
        panel.setStore(model::Source::ConfigSpec, &store);
        panel.setMods(mods);
        // the page Colors of Detailed Examples
        panel.select({ .mod = 0, .page = { 1, 7 } });
        return panel;
    };
    // the rows of the page under its heading
    const auto row = [](const int place) {
        return pageRow(place).y + theme::SPACE_6;
    };

    auto panel = panelOf();
    const auto& colors = std::get<model::Group>(panel.mods()[0].pages[1].pages[7].items[0]);
    CHECK(store.set(std::get<model::Setting>(colors.items[0]), "{ rgb = [255, 190, 120], alpha = 200 }"s));
    WARN("Saved " << renderToFile(panel, "config-spec-colors", ImVec2(700.0f, row(1))));

    // the editor of the first, with the ray on its green, and on its red's value, and of the light's, which is RGB only
    // and has the ray on its green
    // the editor of a color, as ColorEditor.cpp has it
    constexpr float COLOR_EDITOR_WIDTH = 717.0f;

    struct Shown
    {
        const char* name;
        int place;
        bool onValue;
    };

    for (const auto& shown :
        { Shown{ "config-spec-color-editor", 0, false }, Shown{ "config-spec-color-editor-value", 0, true }, Shown{ "config-spec-color-editor-rgb", 2, false } }) {
        auto opened = panelOf();
        const auto open = [&opened, &row, &shown] {
            for (const bool held : { false, false, true, false, false }) {
                test_panel::drawFrame(opened, ImVec2(700.0f, row(shown.place)), held);
            }
        };
        // the line of a channel in the editor that is open, as ColorEditor.cpp has it: the green's track, or the red's value
        const auto onChannel = [&shown] {
            for (const auto* window : ImGui::GetCurrentContext()->Windows) {
                if (window->Active && (window->Flags & ImGuiWindowFlags_Popup) && common::fEqual(window->Size.x, COLOR_EDITOR_WIDTH)) {
                    const float contentRight = window->Pos.x + COLOR_EDITOR_WIDTH - theme::SPACE_4;
                    const float channel = shown.onValue ? 0.0f : 1.0f;
                    const float middle = window->Pos.y + theme::SPACE_4 + theme::CONTROL_HEIGHT + theme::SPACE_3 + channel * theme::ROW_PITCH + theme::CONTROL_HEIGHT * 0.5f;
                    return ImVec2(shown.onValue ? contentRight - theme::VALUE_WIDTH * 0.5f : contentRight - theme::VALUE_WIDTH - 100.0f, middle);
                }
            }
            return POINTER_AWAY;
        };
        WARN("Saved " << renderToFile(opened, shown.name, onChannel, false, open));
    }
}

TEST_CASE("FullPanel render: the transforms of the config spec showcase, one pending, and the editor of one with the ray on a line", "[.render]")
{
    const auto mods = spec::loadConfigSpecs(MODS_CONFIG_SPEC_SHOWCASE_DIR);
    REQUIRE(mods.size() == 1);
    const test_files::TempFolder myGames;
    spec::ConfigSpecStore store(std::filesystem::path(MODS_CONFIG_SPEC_SHOWCASE_DIR).parent_path().parent_path(), myGames.path);
    // so Adjust in world is enabled, but for the last, which is not `live`
    store.clientCalls().addClient(mods[0].name, {});
    const auto panelOf = [&mods, &store] {
        FullPanel panel;
        panel.setStore(model::Source::ConfigSpec, &store);
        panel.setMods(mods);
        // the page Transforms of Detailed Examples
        panel.select({ .mod = 0, .page = { 1, 8 } });
        return panel;
    };
    // the rows of the page under its heading
    const auto row = [](const int place) {
        return pageRow(place).y + theme::SPACE_6;
    };

    auto panel = panelOf();
    const auto& transforms = std::get<model::Group>(panel.mods()[0].pages[1].pages[8].items[0]);
    CHECK(store.set(std::get<model::Setting>(transforms.items[0]), "{ pos = [9.37, -4.86, -5.13], rot = [20.72, 0.0, 90.0], scale = 1.5 }"s));
    WARN("Saved " << renderToFile(panel, "config-spec-transforms", ImVec2(700.0f, row(1))));

    // the editor with its seven lines, with the first of them changed, and of a transform with rotation off, and of one
    // with a value past its range
    for (const auto& [name, place] :
        { std::pair{ "config-spec-transform-editor", 0 }, std::pair{ "config-spec-transform-editor-zone", 2 }, std::pair{ "config-spec-transform-editor-outside", 4 } }) {
        auto opened = panelOf();
        const auto open = [&opened, &row, place] {
            for (const bool held : { false, false, true, false, false }) {
                test_panel::drawFrame(opened, ImVec2(700.0f, row(place)), held);
            }
            // the first has its Y changed by a press on the line's track, which is amber
            for (const bool held : { false, false, true, false, false }) {
                test_panel::drawFrame(opened, ImVec2(800.0f, 245.0f), held && place == 0);
            }
        };
        const float line = row(place) + theme::CONTROL_HEIGHT * 0.5f + theme::SPACE_4 + theme::CONTROL_HEIGHT + theme::SPACE_3 + theme::CONTROL_HEIGHT + theme::SPACE_1 + 24.0f;
        WARN("Saved " << renderToFile(opened, name, ImVec2(900.0f, line), false, open));
    }
}

TEST_CASE("FullPanel render: the activation spheres of the config spec showcase, folded and with Position and size and Visuals open", "[.render]")
{
    const test_files::TempFolder myGames;
    const auto data = std::filesystem::path(MODS_CONFIG_SPEC_SHOWCASE_DIR).parent_path().parent_path();
    // with its folders, as a power-armor zone has a row by its file
    const auto mods = spec::loadConfigSpecs(MODS_CONFIG_SPEC_SHOWCASE_DIR, {}, {}, { .data = data, .myGames = myGames.path });
    REQUIRE(mods.size() == 1);
    spec::ConfigSpecStore store(data, myGames.path);
    const auto panelOf = [&mods, &store] {
        FullPanel panel;
        panel.setStore(model::Source::ConfigSpec, &store);
        panel.setMods(mods);
        // the page Activation spheres of Detailed Examples
        panel.select({ .mod = 0, .page = { 1, 9 } });
        return panel;
    };
    auto folded = panelOf();
    WARN("Saved " << renderToFile(folded, "config-spec-spheres", ImVec2(700.0f, pageRow(1).y)));

    // the first sphere's Position and size and its Visuals, the rows under its heading
    for (const auto& [name, place] : { std::pair{ "config-spec-spheres-location", 4 }, std::pair{ "config-spec-spheres-visuals", 6 } }) {
        auto opened = panelOf();
        WARN("Saved " << renderToFile(opened, name, POINTER_AWAY, false, [&opened, place] {
            for (const bool held : { false, false, true, false, false }) {
                test_panel::drawFrame(opened, ImVec2(500.0f, pageRow(place).y - theme::SPACE_2), held);
            }
        }));
    }
}

TEST_CASE("FullPanel render: the editor of a binding under its row and over it, with the ray on a part, and a list of it open", "[.render]")
{
    const auto mods = spec::loadConfigSpecs(MODS_CONFIG_SPEC_SHOWCASE_DIR);
    REQUIRE(mods.size() == 1);
    // the window of a popup that is open, by its width: the editor, or a list over it
    const auto openPopup = [](const float width) -> const ImGuiWindow* {
        for (const auto* window : ImGui::GetCurrentContext()->Windows) {
            if (window->Active && (window->Flags & ImGuiWindowFlags_Popup) && common::fEqual(window->Size.x, width)) {
                return window;
            }
        }
        return nullptr;
    };
    // a press at a place, which the frames before the image are drawn after
    const auto press = [](FullPanel& panel, const ImVec2 at) {
        for (const bool held : { false, false, true, false, false }) {
            test_panel::drawFrame(panel, at, held);
        }
    };
    // the rows of the page Bindings of Detailed Examples: Chord is the fourth under its heading, Push the fifth, Moved
    // the sixth, and Suppressed the ninth
    constexpr float ROWS_LEFT = 650.0f;
    constexpr float FIRST_ROW = 162.0f;
    // the panel's context lives while it is drawn, so the editor is opened in the frames before each image, which are
    // drawn twice: first to find where the editor and its list are, and then with the ray on a part or an option of them
    const auto render = [&](const std::string& name, const int row, const bool listOpen) {
        ImVec2 editorAt;
        ImVec2 listAt;
        ImVec2 pointer = POINTER_AWAY;
        for (int pass = 0; pass < 2; ++pass) {
            const test_files::TempFolder myGames;
            spec::ConfigSpecStore store(std::filesystem::path(MODS_CONFIG_SPEC_SHOWCASE_DIR).parent_path().parent_path(), myGames.path);
            FullPanel panel;
            panel.setStore(model::Source::ConfigSpec, &store);
            panel.setMods(mods);
            panel.select({ .mod = 0, .page = { 1, 5 } });
            const auto open = [&] {
                press(panel, ImVec2(ROWS_LEFT, FIRST_ROW + static_cast<float>(row) * theme::ROW_PITCH));
                const auto* editor = openPopup(717.0f);
                REQUIRE(editor);
                editorAt = editor->Pos;
                if (listOpen) {
                    // How, the third part of the left column: the parts start under the header and the strip, and a
                    // control after its label
                    press(panel,
                        ImVec2(editorAt.x + theme::SPACE_4 + 96.0f + theme::SPACE_2 + 60.0f, editorAt.y + 152.0f + 2.0f * theme::ROW_PITCH + theme::CONTROL_HEIGHT * 0.5f));
                    const auto* list = openPopup(226.0f);
                    REQUIRE(list);
                    listAt = list->Pos;
                }
            };
            const auto saved = renderToFile(panel, name, pointer, false, open);
            // While holding, the second part of the right column, or an option of the list
            pointer = listOpen ? ImVec2(listAt.x + 60.0f, listAt.y + theme::SPACE_2 + 3.0f * (theme::CONTROL_HEIGHT + theme::SPACE_1) + theme::CONTROL_HEIGHT * 0.5f)
                               : ImVec2(editorAt.x + 717.0f - theme::SPACE_4 - 160.0f, editorAt.y + 152.0f + theme::ROW_PITCH + theme::CONTROL_HEIGHT * 0.5f);
            if (pass == 1) {
                WARN("Saved " << saved);
            }
        }
    };
    render("binding-editor", 3, false);
    render("binding-editor-list", 3, true);
    render("binding-editor-over", 8, false);
    // a push of the thumbstick has the line of Direction
    render("binding-editor-push", 4, false);
    // the thumbstick moved, whose Direction is shown with its arrows off
    render("binding-editor-moved", 5, false);
}

TEST_CASE("FullPanel render: the General page of the config spec showcase with values that wait for a Save", "[.render]")
{
    const auto mods = spec::loadConfigSpecs(MODS_CONFIG_SPEC_SHOWCASE_DIR);
    REQUIRE(mods.size() == 1);
    const test_files::TempFolder myGames;
    spec::ConfigSpecStore store(std::filesystem::path(MODS_CONFIG_SPEC_SHOWCASE_DIR).parent_path().parent_path(), myGames.path);
    FullPanel panel;
    panel.setStore(model::Source::ConfigSpec, &store);
    panel.setMods(mods);
    panel.select({ .mod = 0, .page = pagePlaces(mods[0], { "General" }) });

    // a switcher, a slider, a stepper, a dropdown and a text input of its General page, each changed, but for a read-only one
    const auto change = [&store](const std::vector<model::Item>& items, const auto& self) -> void {
        for (const auto& item : items) {
            if (const auto* group = std::get_if<model::Group>(&item)) {
                self(group->items, self);
                continue;
            }
            const auto* setting = std::get_if<model::Setting>(&item);
            if (!setting || setting->readOnly) {
                continue;
            }
            const auto value = store.value(*setting).value;
            switch (setting->type) {
            case model::SettingType::Switcher:
                store.set(*setting, !std::get<bool>(value));
                break;
            case model::SettingType::Slider:
                store.set(*setting, setting->valueOptions.min);
                break;
            case model::SettingType::Stepper:
            case model::SettingType::Dropdown:
                // a list of a folder, as the activation sphere's icon has, is not in its options
                if (!setting->valueOptions.options.empty()) {
                    store.set(*setting, setting->valueOptions.options.back().value);
                }
                break;
            case model::SettingType::TextInput:
                // a number inside its limits, where it has them, so the value waits for a Save and is not invalid
                if (setting->valueType == model::StoredType::String) {
                    store.set(*setting, model::Value("Changed"));
                } else {
                    const auto& limits = setting->valueOptions;
                    store.set(*setting, model::Value(limits.max > limits.min ? std::format("{}", limits.max) : std::string("7")));
                }
                break;
            }
        }
    };
    change(findPage(panel.mods()[0], { "General" }).items, change);
    REQUIRE(store.dirtyCount() > 0);
    WARN("Saved " << renderToFile(panel, "config-spec-showcase-pending", POINTER_AWAY));

    // the dialog that asks before the menu is closed, with the ray on Discard
    panel.close();
    REQUIRE(panel.isAsking());
    WARN("Saved " << renderToFile(panel, "config-spec-showcase-close-dialog", ImVec2(test_panel::PANEL_WIDTH * 0.5f + 140.0f, test_panel::PANEL_HEIGHT * 0.5f + 60.0f)));

    // and one with an invalid change, which disables Save, before the menu's front page
    const auto numberInput = [](const std::vector<model::Item>& items, const auto& self) -> const model::Setting* {
        for (const auto& item : items) {
            if (const auto* group = std::get_if<model::Group>(&item)) {
                if (const auto* found = self(group->items, self)) {
                    return found;
                }
            } else if (const auto* setting = std::get_if<model::Setting>(&item);
                setting && setting->type == model::SettingType::TextInput && setting->valueType != model::StoredType::String) {
                return setting;
            }
        }
        return nullptr;
    };
    const auto* input = numberInput(findPage(panel.mods()[0], { "General" }).items, numberInput);
    REQUIRE(input);
    store.set(*input, "not a number"s);
    REQUIRE(store.invalidCount() > 0);
    panel.back();
    panel.select({});
    REQUIRE(panel.isAsking());
    WARN("Saved " << renderToFile(panel, "config-spec-showcase-leave-dialog-invalid", POINTER_AWAY));
}

TEST_CASE("FullPanel render: a Save that failed, with a short reason and with one that wraps", "[.render]")
{
    const test_files::TempFolder myGames;
    const auto file = myGames.path / "Mods_Config" / "MyMod" / "MyMod.toml";
    myGames.write(R"(Mods_Config\MyMod\MyMod.toml)", "[Main]\r\nbEnable = false\r\n");
    spec::ConfigSpecStore store({}, myGames.path);
    auto mod = spec::loadConfigSpec(R"({
        "minSchemaVersion": 1, "modName": "MyMod", "displayName": "My Mod", "applies": "live",
        "files": { "main": { "format": "toml", "root": "myGames", "path": "Mods_Config/MyMod/MyMod.toml" } },
        "defaultFile": "main",
        "content": [ { "type": "switcher", "text": "Enable", "default": false, "storage": { "path": ["Main", "bEnable"] } } ]
    })");
    REQUIRE(mod);
    FullPanel panel;
    panel.setStore(model::Source::ConfigSpec, &store);
    panel.setMods({ std::move(*mod) });
    panel.select({ .mod = 0, .page = {} });
    store.set(std::get<model::Setting>(panel.mods()[0].frontPage.items[0]), true);

    {
        const test_files::ReadOnly readOnly(file);
        REQUIRE_FALSE(store.save());
    }
    WARN("Saved " << renderToFile(panel, "config-spec-save-failed", POINTER_AWAY));

    myGames.write(R"(Mods_Config\MyMod\MyMod.toml)", "[Main\r\nbEnable = false\r\n");
    REQUIRE_FALSE(store.save());
    WARN("Saved " << renderToFile(panel, "config-spec-save-failed-long", POINTER_AWAY));
}

TEST_CASE("FullPanel render: settings that take effect after a restart, their status before and after the Save, and the notice of the menu's front page", "[.render]")
{
    const test_files::TempFolder myGames;
    myGames.write(R"(Mods_Config\MyMod\MyMod.toml)", "[Main]\r\n");
    spec::ConfigSpecStore store({}, myGames.path);
    auto mod = spec::loadConfigSpec(R"({
        "minSchemaVersion": 1, "modName": "MyMod", "displayName": "Immersive Flashlight VR", "applies": "save",
        "files": { "main": { "format": "toml", "root": "myGames", "path": "Mods_Config/MyMod/MyMod.toml" } },
        "defaultFile": "main",
        "content": [
            { "type": "stepper", "valueType": "int", "id": "shadowSize", "text": "Shadow size", "help": "How sharp the beam's shadows are. Larger costs frame time.",
              "default": 2048, "applies": "restart", "valueOptions": { "options": [ { "value": 1024, "text": "1024" }, { "value": 2048, "text": "2048" },
              { "value": 4096, "text": "4096" } ] }, "storage": { "path": ["Main", "iShadowSize"] } },
            { "type": "slider", "valueType": "float", "text": "Brightness", "default": 1.0, "valueOptions": { "min": 0.0, "max": 2.0, "step": 0.05 },
              "storage": { "path": ["Main", "fBrightness"] } },
            { "type": "switcher", "text": "A long name of a setting that needs a restart and warns", "default": false, "applies": "restart",
              "warnings": [ { "when": { "setting": "shadowSize", "equals": 4096 }, "text": "Costly." } ], "storage": { "path": ["Main", "bLong"] } }
        ]
    })");
    REQUIRE(mod);
    std::vector<model::Mod> mods;
    mods.push_back(std::move(*mod));
    mods.push_back(model::Mod{ .name = "SS2", .displayName = "Sim Settlements 2", .frontPage = {}, .pages = {}, .notAvailable = "its plugin SS2.esm is not loaded" });
    FullPanel panel;
    panel.setStore(model::Source::ConfigSpec, &store);
    panel.setMods(std::move(mods));
    panel.select({ .mod = 0, .page = {} });
    const auto& items = panel.mods()[0].frontPage.items;
    store.set(std::get<model::Setting>(items[0]), 4096);
    store.set(std::get<model::Setting>(items[1]), 1.25f);

    WARN("Saved " << renderToFile(panel, "config-spec-restart-row", pageRow(0)));
    WARN("Saved " << renderToFile(panel, "config-spec-restart-pending", POINTER_AWAY));
    REQUIRE(store.save());
    WARN("Saved " << renderToFile(panel, "config-spec-restart-saved", POINTER_AWAY));
    panel.select({});
    WARN("Saved " << renderToFile(panel, "front-page-restart-notice", POINTER_AWAY));

    // the Notices heading is under the page's first line: the panel has no quick launch
    const ImVec2 notices(640.0f, 171.0f);
    WARN("Saved " << renderToFile(panel, "front-page-notices-folded", notices, false, [&panel, notices] {
        for (const bool pressed : { false, false, true, false }) {
            test_panel::drawFrame(panel, notices, pressed);
        }
    }));
}

TEST_CASE("FullPanel render: values the player typed that are not valid, which disable Save, and a text with a most of characters as it is typed", "[.render]")
{
    const test_files::TempFolder myGames;
    myGames.write(R"(Mods_Config\MyMod\MyMod.toml)", "[Main]\r\nsName = \"Standing\"\r\nfHeight = 1.78\r\niCount = 3\r\n");
    spec::ConfigSpecStore store({}, myGames.path);
    auto mod = spec::loadConfigSpec(R"({
        "minSchemaVersion": 1, "modName": "MyMod", "displayName": "My Mod", "applies": "live",
        "files": { "main": { "format": "toml", "root": "myGames", "path": "Mods_Config/MyMod/MyMod.toml" } },
        "defaultFile": "main",
        "content": [
            { "type": "textinput", "text": "Profile name", "help": "Type a name with the keyboard.", "default": "Standing",
              "valueOptions": { "allowEmpty": false, "maxLength": 16 }, "storage": { "path": ["Main", "sName"] } },
            { "type": "textinput", "valueType": "float", "text": "Player height", "help": "A numeric input between 0.5 and 2.5 meters.", "default": 1.78,
              "valueOptions": { "min": 0.5, "max": 2.5 }, "display": { "decimals": 2, "unit": "m" }, "storage": { "path": ["Main", "fHeight"] } },
            { "type": "textinput", "valueType": "int", "text": "Count", "default": 3, "storage": { "path": ["Main", "iCount"] } }
        ]
    })");
    REQUIRE(mod);

    // the ray on a row that is invalid, which has the reason, and away, where the status counts them
    for (const bool onRow : { true, false }) {
        FullPanel panel;
        panel.setStore(model::Source::ConfigSpec, &store);
        panel.setMods({ *mod });
        panel.select({ .mod = 0, .page = {} });
        const auto& items = panel.mods()[0].frontPage.items;
        store.set(std::get<model::Setting>(items[0]), ""s);
        store.set(std::get<model::Setting>(items[1]), "3"s);
        store.set(std::get<model::Setting>(items[2]), "4.5"s);
        REQUIRE(store.invalidCount() == 3);
        WARN("Saved " << renderToFile(panel, onRow ? "config-spec-invalid-typed" : "config-spec-invalid-typed-status", onRow ? pageRow(1) : POINTER_AWAY));
        store.discard();
    }

    // the name is typed past its most, which keeps only what fits
    FullPanel panel;
    panel.setStore(model::Source::ConfigSpec, &store);
    panel.setMods({ *mod });
    panel.select({ .mod = 0, .page = {} });
    const auto edit = [&panel] {
        for (const bool held : { false, false, true, false, false }) {
            test_panel::drawFrame(panel, pageRow(0), held);
        }
        ImGui::GetIO().AddInputCharactersUTF8(" and seated");
    };
    WARN("Saved " << renderToFile(panel, "config-spec-text-input-most", POINTER_AWAY, false, edit));
}

TEST_CASE("FullPanel render: the values of the config spec showcase's file that are not the settings'", "[.render]")
{
    const auto mods = spec::loadConfigSpecs(MODS_CONFIG_SPEC_SHOWCASE_DIR);
    REQUIRE(mods.size() == 1);
    const test_files::TempFolder myGames;
    spec::ConfigSpecStore store(std::filesystem::path(MODS_CONFIG_SPEC_SHOWCASE_DIR).parent_path().parent_path(), myGames.path);
    FullPanel panel;
    panel.setStore(model::Source::ConfigSpec, &store);
    panel.setMods(mods);
    select(panel, "Mods Config FO4: Showcase", { "Detailed Examples", "Files" });

    // they are at the end of the page, and the help line has the reason of the last
    const auto scrollToEnd = [&panel] {
        test_panel::drawFrame(panel, pageRow(3));
        test_panel::drawFrame(panel, pageRow(3));
        ImGui::GetIO().AddMouseWheelEvent(0.0f, -100.0f);
        test_panel::drawFrame(panel, pageRow(3));
        test_panel::drawFrame(panel, pageRow(7));
    };
    WARN("Saved " << renderToFile(panel, "config-spec-showcase-invalid", POINTER_AWAY, false, scrollToEnd));
}

TEST_CASE("FullPanel render: the ends of the config spec showcase's pages of rows that hold no value, and of its textures that are not there", "[.render]")
{
    const auto mods = spec::loadConfigSpecs(MODS_CONFIG_SPEC_SHOWCASE_DIR);
    REQUIRE(mods.size() == 1);
    const test_files::TempFolder myGames;
    spec::ConfigSpecStore store(std::filesystem::path(MODS_CONFIG_SPEC_SHOWCASE_DIR).parent_path().parent_path(), myGames.path);

    // the images are at the end of each page: the thumbstick scrolls the page the ray is on
    for (const auto& [pageName, name] : { std::pair{ "Images", "config-spec-showcase-images" }, std::pair{ "Mistakes", "config-spec-showcase-missing-textures" } }) {
        FullPanel panel;
        panel.setStore(model::Source::ConfigSpec, &store);
        panel.setMods(mods);
        select(panel, "Mods Config FO4: Showcase", { "Detailed Examples", pageName });
        const auto scrollToEnd = [&panel] {
            test_panel::drawFrame(panel, pageRow(3));
            test_panel::drawFrame(panel, pageRow(3));
            ImGui::GetIO().AddMouseWheelEvent(0.0f, -100.0f);
            test_panel::drawFrame(panel, pageRow(3));
        };
        WARN("Saved " << renderToFile(panel, name, POINTER_AWAY, false, scrollToEnd));
    }
}

TEST_CASE("FullPanel render: the ends of the config spec showcase's pages of numbers, of read-only settings and of buttons, with the ray on a row", "[.render]")
{
    const auto mods = spec::loadConfigSpecs(MODS_CONFIG_SPEC_SHOWCASE_DIR);
    REQUIRE(mods.size() == 1);
    const test_files::TempFolder myGames;
    spec::ConfigSpecStore store(std::filesystem::path(MODS_CONFIG_SPEC_SHOWCASE_DIR).parent_path().parent_path(), myGames.path);

    // the percentages and the numbers too wide for their box, with the help line of the last, the read-only
    // settings with no value, with the help line of one, and the button the menu does not run, with its reason
    for (const auto& [pageName, name, row] : { std::tuple{ "Numbers", "config-spec-showcase-numbers-end", 8 },
             std::tuple{ "Read-only", "config-spec-showcase-read-only-end", 6 },
             std::tuple{ "Buttons", "config-spec-showcase-buttons-end", 8 } }) {
        FullPanel panel;
        panel.setStore(model::Source::ConfigSpec, &store);
        panel.setMods(mods);
        select(panel, "Mods Config FO4: Showcase", { "Detailed Examples", pageName });
        const auto scrollToEnd = [&panel] {
            test_panel::drawFrame(panel, pageRow(3));
            test_panel::drawFrame(panel, pageRow(3));
            ImGui::GetIO().AddMouseWheelEvent(0.0f, -100.0f);
            test_panel::drawFrame(panel, pageRow(3));
        };
        WARN("Saved " << renderToFile(panel, name, pageRow(row), false, scrollToEnd));
    }
}

TEST_CASE("FullPanel render: the end of the config spec showcase's choices, of which Quality shows none of its options, with the ray on it", "[.render]")
{
    const auto mods = spec::loadConfigSpecs(MODS_CONFIG_SPEC_SHOWCASE_DIR);
    REQUIRE(mods.size() == 1);
    const test_files::TempFolder myGames;
    spec::ConfigSpecStore store(std::filesystem::path(MODS_CONFIG_SPEC_SHOWCASE_DIR).parent_path().parent_path(), myGames.path);
    FullPanel panel;
    panel.setStore(model::Source::ConfigSpec, &store);
    panel.setMods(mods);
    select(panel, "Mods Config FO4: Showcase", { "Detailed Examples", "Choices" });

    // the Draw distance set by hand is none of Quality's options, whose row is this one of the page's end
    constexpr int QUALITY_ROW = 3;
    const auto& sets = std::get<model::Group>(panel.mods()[0].pages[1].pages[2].items.back());
    CHECK(store.set(std::get<model::Setting>(sets.items[1]), 5000.0f));
    const auto scrollToEnd = [&panel] {
        test_panel::drawFrame(panel, pageRow(3));
        test_panel::drawFrame(panel, pageRow(3));
        ImGui::GetIO().AddMouseWheelEvent(0.0f, -100.0f);
        test_panel::drawFrame(panel, pageRow(3));
    };
    WARN("Saved " << renderToFile(panel, "config-spec-showcase-choices-end", pageRow(QUALITY_ROW), false, scrollToEnd));
}

TEST_CASE("FullPanel render: the end of the config spec showcase's conditions, with the game's movement by controller direction off and on", "[.render]")
{
    const auto mods = spec::loadConfigSpecs(MODS_CONFIG_SPEC_SHOWCASE_DIR);
    REQUIRE(mods.size() == 1);
    const test_files::TempFolder myGames;
    spec::ConfigSpecStore store(std::filesystem::path(MODS_CONFIG_SPEC_SHOWCASE_DIR).parent_path().parent_path(), myGames.path);
    test_ini_settings::TestIniSettings ini;
    for (const bool wand : { false, true }) {
        ini.values = { { "busewanddirectionalmovement:vrinput", wand } };
        FullPanel panel;
        panel.setStore(model::Source::ConfigSpec, &store);
        panel.setMods(mods);
        select(panel, "Mods Config FO4: Showcase", { "Detailed Examples", "Conditions" });
        const auto scrollToEnd = [&panel] {
            test_panel::drawFrame(panel, pageRow(3));
            test_panel::drawFrame(panel, pageRow(3));
            ImGui::GetIO().AddMouseWheelEvent(0.0f, -100.0f);
            test_panel::drawFrame(panel, pageRow(3));
        };
        WARN("Saved " << renderToFile(panel, wand ? "config-spec-showcase-conditions-end-on" : "config-spec-showcase-conditions-end-off", POINTER_AWAY, false, scrollToEnd));
    }
}

TEST_CASE("FullPanel render: the config spec showcase's warnings, as shipped and with Shadows on, with the ray on a row that warns", "[.render]")
{
    const auto mods = spec::loadConfigSpecs(MODS_CONFIG_SPEC_SHOWCASE_DIR);
    REQUIRE(mods.size() == 1);
    const test_files::TempFolder myGames;
    spec::ConfigSpecStore store(std::filesystem::path(MODS_CONFIG_SPEC_SHOWCASE_DIR).parent_path().parent_path(), myGames.path);
    for (const bool shadows : { false, true }) {
        FullPanel panel;
        panel.setStore(model::Source::ConfigSpec, &store);
        panel.setMods(mods);
        select(panel, "Mods Config FO4: Showcase", { "Detailed Examples", "Warnings" });
        // Shadows is set once its session is open, which the page's first frame opens
        const auto turnOn = [&panel, &store] {
            test_panel::drawFrame(panel, POINTER_AWAY);
            const auto& page = findPage(panel.mods()[0], { "Detailed Examples", "Warnings" });
            store.set(std::get<model::Setting>(std::get<model::Group>(page.items[0]).items[1]), true);
        };
        const auto name = shadows ? "config-spec-showcase-warnings-shadows" : "config-spec-showcase-warnings";
        WARN("Saved " << renderToFile(panel, name, pageRow(shadows ? 4 : 1), false, shadows ? std::function<void()>(turnOn) : std::function<void()>()));
    }
}

TEST_CASE("FullPanel render: the config spec showcase's limits, with the ray on Gestures, which its section's maxOn holds off", "[.render]")
{
    const auto mods = spec::loadConfigSpecs(MODS_CONFIG_SPEC_SHOWCASE_DIR);
    REQUIRE(mods.size() == 1);
    const test_files::TempFolder myGames;
    spec::ConfigSpecStore store(std::filesystem::path(MODS_CONFIG_SPEC_SHOWCASE_DIR).parent_path().parent_path(), myGames.path);
    FullPanel panel;
    panel.setStore(model::Source::ConfigSpec, &store);
    panel.setMods(mods);
    select(panel, "Mods Config FO4: Showcase", { "Detailed Examples", "Limits" });
    WARN("Saved " << renderToFile(panel, "config-spec-showcase-limits-held", pageRow(4)));
}

TEST_CASE(
    "FullPanel render: a page whose rows its client gives, as a wheel's items: a full category with its other rows held off and an item not carried, "
    "a page whose client is not loaded, and one whose client gives no rows",
    "[.render]")
{
    constexpr auto WHEEL = R"({
        "minSchemaVersion": 1, "modName": "PalmLike", "displayName": "Wheel menu", "applies": "live",
        "content": [ { "type": "text", "text": "A wheel of the items the player carries." } ],
        "pages": [ { "id": "wheelItems", "pageDisplayName": "Wheel items", "help": "Choose up to eight items for each part of the wheel.",
                     "contentFromClientCallback": true } ]
    })";
    // two categories, as the client gives them: Weapons is full, and Aid has an item the player no longer carries
    constexpr auto ITEMS = R"json([
        { "type": "section", "text": "Weapons", "maxOn": 2, "content": [
            { "type": "switcher", "text": "10mm Pistol (Equipped)", "default": false, "storage": { "clientState": "item.weapons.Fallout4.esm|4822" } },
            { "type": "switcher", "text": "Combat Rifle", "default": false, "storage": { "clientState": "item.weapons.Fallout4.esm|DF42E" } },
            { "type": "switcher", "text": "Laser Musket", "default": false, "storage": { "clientState": "item.weapons.Fallout4.esm|1F669" } } ] },
        { "type": "section", "text": "Aid", "maxOn": 8, "content": [
            { "type": "switcher", "text": "Stimpak (12)", "default": false, "storage": { "clientState": "item.aid.Fallout4.esm|23736" } },
            { "type": "switcher", "text": "RadAway (3)", "default": false, "storage": { "clientState": "item.aid.Fallout4.esm|23742" } },
            { "type": "switcher", "text": "Jet", "help": "Not carried: it stays on the wheel until you turn it off.", "default": false,
              "storage": { "clientState": "item.aid.Fallout4.esm|33A1B" } } ] }
    ])json";
    const auto mod = spec::loadConfigSpec(WHEEL);
    REQUIRE(mod);
    test_clients::TestClient client{ .pages = { { "wheelItems", [] {
                                                     return std::string(ITEMS);
                                                 } } } };
    for (const auto* on : { "item.weapons.Fallout4.esm|4822", "item.weapons.Fallout4.esm|DF42E", "item.aid.Fallout4.esm|23736", "item.aid.Fallout4.esm|33A1B" }) {
        client.states[on] = [] {
            return std::optional<model::Value>(true);
        };
    }
    for (const auto* off : { "item.weapons.Fallout4.esm|1F669", "item.aid.Fallout4.esm|23742" }) {
        client.states[off] = [] {
            return std::optional<model::Value>(false);
        };
    }
    const auto render = [&mod](spec::ConfigSpecStore& store, const Selection& selection, const std::string& name, const ImVec2 pointer) {
        FullPanel panel;
        panel.setStore(model::Source::ConfigSpec, &store);
        panel.setMods({ *mod });
        panel.select(selection);
        WARN("Saved " << renderToFile(panel, name, pointer));
    };

    // the ray on Laser Musket, which the full Weapons holds off
    spec::ConfigSpecStore store({}, {});
    store.clientCalls().addClient("PalmLike", client.calls());
    render(store, { .mod = 0, .page = { 0 } }, "dynamic-page-wheel-items", pageRow(3));

    // the ray on the page's row in the tree, the second row
    spec::ConfigSpecStore alone({}, {});
    const float rowsTop = test_panel::CONTENT_START + theme::TITLEBAR_HEIGHT + theme::SPACE_3 + theme::SPACE_2 + 40.0f + theme::SPACE_1;
    const ImVec2 onPage(test_panel::CONTENT_START + theme::SPACE_2 + 100.0f, rowsTop + theme::CONTROL_HEIGHT + theme::SPACE_1 + theme::CONTROL_HEIGHT * 0.5f);
    render(alone, { .mod = 0, .page = { 0 } }, "dynamic-page-not-available", onPage);

    spec::ConfigSpecStore none({}, {});
    none.clientCalls().addClient("PalmLike", test_clients::TestClient{}.calls());
    render(none, { .mod = 0, .page = { 0 } }, "dynamic-page-no-rows", POINTER_AWAY);
}

TEST_CASE("FullPanel render: a config spec's section in a section, with rows before and after it", "[.render]")
{
    auto mod = spec::loadConfigSpec(R"({
        "minSchemaVersion": 1, "modName": "MyMod", "displayName": "My Mod", "applies": "live",
        "files": { "main": { "format": "toml", "root": "myGames", "path": "MyMod.toml" } },
        "defaultFile": "main",
        "content": [
            { "type": "switcher", "text": "Enable", "storage": { "path": ["Main", "bEnable"] } },
            { "type": "section", "text": "Holsters", "content": [
                { "type": "switcher", "text": "Enable holsters", "storage": { "path": ["Holsters", "bEnabled"] } },
                { "type": "section", "text": "Advanced", "content": [
                    { "type": "slider", "text": "Reach", "storage": { "path": ["Holsters", "fReach"] } },
                    { "type": "section", "text": "Even more", "content": [
                        { "type": "slider", "text": "Angle", "storage": { "path": ["Holsters", "fAngle"] } }
                    ] }
                ] },
                { "type": "slider", "text": "Size", "storage": { "path": ["Holsters", "fSize"] } }
            ] },
            { "type": "section", "text": "Body", "content": [
                { "type": "slider", "text": "Height", "storage": { "path": ["Body", "fHeight"] } }
            ] }
        ]
    })");
    REQUIRE(mod);
    FullPanel panel;
    panel.setMods({ std::move(*mod) });
    panel.select({ .mod = 0, .page = {} });
    WARN("Saved " << renderToFile(panel, "config-spec-nested-sections", POINTER_AWAY));
    // the ray on the row under no heading, whose frame starts where a heading's row does: a panel of its own, as
    // a panel sets ImGui's style as its mod is selected
    FullPanel pointedPanel;
    pointedPanel.setMods(panel.mods());
    pointedPanel.select({ .mod = 0, .page = {} });
    WARN("Saved " << renderToFile(pointedPanel, "config-spec-top-level-row-hover", pageRow(0)));
}

TEST_CASE("FullPanel render: a config spec's sections that fold, folded with what they hide and open, with the ray on one", "[.render]")
{
    const test_files::TempFolder myGames;
    myGames.write("MyMod.toml", "[Holsters]\nfReach = 99.0\n");
    spec::ConfigSpecStore store({}, myGames.path);
    auto mod = spec::loadConfigSpec(R"({
        "minSchemaVersion": 1, "modName": "MyMod", "displayName": "My Mod", "applies": "live",
        "files": { "main": { "format": "toml", "root": "myGames", "path": "MyMod.toml" } },
        "defaultFile": "main",
        "content": [
            { "type": "switcher", "text": "Enable", "default": true, "storage": { "path": ["Main", "bEnable"] } },
            { "type": "section", "text": "Holsters", "content": [
                { "type": "switcher", "text": "Enable holsters", "default": true, "storage": { "path": ["Holsters", "bEnabled"] } },
                { "type": "section", "text": "Advanced", "help": "Fine-tuning of the holsters.", "isCollapsible": true, "collapsed": true, "content": [
                    { "type": "slider", "text": "Reach", "default": 10.0, "valueOptions": { "min": 0, "max": 50, "step": 1 }, "storage": { "path": ["Holsters", "fReach"] } },
                    { "type": "slider", "text": "Angle", "default": 45.0, "valueOptions": { "min": 0, "max": 90, "step": 5 }, "storage": { "path": ["Holsters", "fAngle"] } },
                    { "type": "switcher", "text": "Snap", "default": false, "storage": { "path": ["Holsters", "bSnap"] } }
                ] },
                { "type": "slider", "text": "Size", "default": 1.0, "valueOptions": { "min": 0.5, "max": 2, "step": 0.1 }, "storage": { "path": ["Holsters", "fSize"] } }
            ] },
            { "type": "section", "text": "Weapons", "isCollapsible": true, "content": [
                { "type": "switcher", "text": "Draw with the grip", "default": true, "storage": { "path": ["Weapons", "bGrip"] } },
                { "type": "section", "text": "Even more", "isCollapsible": true, "collapsed": true, "content": [
                    { "type": "switcher", "text": "Hidden", "default": false, "storage": { "path": ["Weapons", "bHidden"] } }
                ] }
            ] },
            { "type": "section", "text": "Body", "isCollapsible": true, "collapsed": true, "content": [
                { "type": "slider", "text": "Height", "default": 1.0, "valueOptions": { "min": 0.5, "max": 2, "step": 0.1 }, "storage": { "path": ["Body", "fHeight"] } }
            ] }
        ]
    })");
    REQUIRE(mod);
    FullPanel panel;
    panel.setStore(model::Source::ConfigSpec, &store);
    panel.setMods({ std::move(*mod) });
    panel.select({ .mod = 0, .page = {} });

    // Advanced hides Reach, which the file has outside its range, and two changes that wait for a Save
    const auto& holsters = std::get<model::Group>(panel.mods()[0].frontPage.items[1]);
    const auto& advanced = std::get<model::Group>(holsters.items[1]);
    REQUIRE(store.set(std::get<model::Setting>(advanced.items[1]), 60.0f));
    REQUIRE(store.set(std::get<model::Setting>(advanced.items[2]), true));

    // the heading of Advanced, after the heading of Holsters, which is not as high as a row, and its first row
    const ImVec2 advancedHeading(pageRow(2).x, pageRow(2).y + 45.0f);
    WARN("Saved " << renderToFile(panel, "config-spec-folding-sections", advancedHeading));
}

TEST_CASE("FullPanel render: a config spec's section in a section, with its line down its rows, their marks, and a folded section in it", "[.render]")
{
    const test_files::TempFolder myGames;
    myGames.write("MyMod.toml", "[Holsters]\nfReach = 99.0\n");
    spec::ConfigSpecStore store({}, myGames.path);
    auto mod = spec::loadConfigSpec(R"({
        "minSchemaVersion": 1, "modName": "MyMod", "displayName": "My Mod", "applies": "live",
        "files": { "main": { "format": "toml", "root": "myGames", "path": "MyMod.toml" } },
        "defaultFile": "main",
        "content": [
            { "type": "section", "text": "Holsters", "content": [
                { "type": "switcher", "text": "Enable holsters", "default": true, "storage": { "path": ["Holsters", "bEnabled"] } },
                { "type": "section", "text": "Left hip", "content": [
                    { "type": "text", "text": "Where the holster sits on the left hip." },
                    { "type": "slider", "text": "Reach", "default": 10.0, "valueOptions": { "min": 0, "max": 50, "step": 1 }, "storage": { "path": ["Holsters", "fReach"] } },
                    { "type": "slider", "text": "Down", "default": 12.0, "valueOptions": { "min": 0, "max": 50, "step": 1 }, "storage": { "path": ["Holsters", "fDown"] } },
                    { "type": "section", "text": "Advanced", "isCollapsible": true, "collapsed": true, "content": [
                        { "type": "switcher", "text": "Snap", "default": false, "storage": { "path": ["Holsters", "bSnap"] } }
                    ] }
                ] },
                { "type": "slider", "text": "Size", "default": 1.0, "valueOptions": { "min": 0.5, "max": 2, "step": 0.1 }, "storage": { "path": ["Holsters", "fSize"] } }
            ] },
            { "type": "section", "text": "Weapons", "content": [
                { "type": "switcher", "text": "Draw with the grip", "default": true, "storage": { "path": ["Weapons", "bGrip"] } },
                { "type": "section", "text": "Advanced", "isCollapsible": true, "content": [
                    { "type": "slider", "text": "Draw angle", "default": 35.0, "valueOptions": { "min": 0, "max": 90, "step": 5 }, "storage": { "path": ["Weapons", "fAngle"] } }
                ] }
            ] }
        ]
    })");
    REQUIRE(mod);
    FullPanel panel;
    panel.setStore(model::Source::ConfigSpec, &store);
    panel.setMods({ std::move(*mod) });
    panel.select({ .mod = 0, .page = {} });

    // Reach is invalid in the file, and Down and Snap wait for a Save
    const auto& holsters = std::get<model::Group>(panel.mods()[0].frontPage.items[0]);
    const auto& leftHip = std::get<model::Group>(holsters.items[1]);
    REQUIRE(store.set(std::get<model::Setting>(leftHip.items[2]), 20.0f));
    REQUIRE(store.set(std::get<model::Setting>(std::get<model::Group>(leftHip.items[3]).items[0]), true));
    WARN("Saved " << renderToFile(panel, "config-spec-section-lines", POINTER_AWAY));
}

TEST_CASE("FullPanel render: the rows of a group of the MCM showcase, while the switcher that controls it is on", "[.render]")
{
    const auto mods = mcm::loadConfigs(MODS_CONFIG_MCM_SHOWCASE_DIR);
    REQUIRE(mods.size() == 1);
    test_globals::TestGlobals globals;
    mcm::McmStore store(std::filesystem::path(MODS_CONFIG_MCM_SHOWCASE_DIR).parent_path());

    // off, as the group is when the mod is selected, and on
    for (const bool on : { false, true }) {
        FullPanel panel;
        panel.setStore(model::Source::Mcm, &store);
        panel.setMods(mods);
        const auto& pages = panel.mods()[0].pages;
        const auto page = std::ranges::find(pages, "Switchers", &model::Page::name);
        REQUIRE(page != pages.end());
        panel.select({ .mod = 0, .page = { static_cast<std::size_t>(page - pages.begin()) } });

        const auto& rows = std::get<model::Group>(page->items.back()).items;
        const auto unfold = std::ranges::find_if(rows, [](const model::Item& row) {
            const auto* setting = std::get_if<model::Setting>(&row);
            return setting && setting->text == "Unfold settings";
        });
        REQUIRE(unfold != rows.end());
        REQUIRE(store.set(std::get<model::Setting>(*unfold), on));

        // the group is at the end of the page: the thumbstick scrolls the page the ray is on
        const auto scrollToEnd = [&panel] {
            test_panel::drawFrame(panel, pageRow(3));
            test_panel::drawFrame(panel, pageRow(3));
            ImGui::GetIO().AddMouseWheelEvent(0.0f, -100.0f);
            test_panel::drawFrame(panel, pageRow(3));
        };
        WARN("Saved " << renderToFile(panel, on ? "mcm-showcase-group-on" : "mcm-showcase-group-off", POINTER_AWAY, false, scrollToEnd));
    }
}

TEST_CASE("FullPanel render: the dropdowns of files of the MCM showcase", "[.render]")
{
    // installed in a game's folder, which they list files from
    const test_files::TempFolder game;
    std::filesystem::copy(std::filesystem::path(MODS_CONFIG_MCM_SHOWCASE_DIR).parent_path().parent_path(), game.path / "Data", std::filesystem::copy_options::recursive);
    const auto mods = mcm::loadConfigs(game.path / "Data" / "MCM" / "Config");
    REQUIRE(mods.size() == 1);
    test_globals::TestGlobals globals;
    mcm::McmStore store(game.path / "Data" / "MCM");

    FullPanel panel;
    panel.setStore(model::Source::Mcm, &store);
    panel.setMods(mods);
    const auto& pages = panel.mods()[0].pages;
    const auto page = std::ranges::find(pages, "Steppers and dropdowns", &model::Page::name);
    REQUIRE(page != pages.end());
    panel.select({ .mod = 0, .page = { static_cast<std::size_t>(page - pages.begin()) } });

    // they are at the end of the page: the thumbstick scrolls the page the ray is on
    const auto scrollToEnd = [&panel] {
        test_panel::drawFrame(panel, pageRow(3));
        test_panel::drawFrame(panel, pageRow(3));
        ImGui::GetIO().AddMouseWheelEvent(0.0f, -100.0f);
        test_panel::drawFrame(panel, pageRow(3));
    };
    WARN("Saved " << renderToFile(panel, "mcm-showcase-dropdown-files", POINTER_AWAY, false, scrollToEnd));
}

TEST_CASE("FullPanel render: a config spec's choices of files, one not in its folder, one of no file and one of a folder with none, and the list of one open", "[.render]")
{
    const test_files::TempFolder data;
    const test_files::TempFolder myGames;
    for (const auto* gobo : { "1_Round_Solid", "2_Round_Rings", "3_Round_Pattern", "4_F4_PA_Dim", "5_F4_PA_Bright", "6_Incandescent", "7_Round_Small" }) {
        data.write(std::format(R"(Textures\MyMod\Gobos\{}.DDS)", gobo), "");
    }
    data.write(R"(Presets\Night vision.json)", "");
    data.write(R"(Presets\Warm.ini)", "");
    myGames.write(R"(Mods_Config\MyMod\MyMod.toml)",
        "[Main]\r\n"
        "sHead = 'data\\Textures\\MyMod\\Gobos\\6_Incandescent.DDS'\r\n"
        "sWeapon = 'data\\Textures\\Effects\\Gobos\\9_Laser.dds'\r\n");
    auto mod = spec::loadConfigSpec(R"({
        "minSchemaVersion": 1, "modName": "MyMod", "displayName": "My Mod", "applies": "live",
        "files": { "main": { "format": "toml", "root": "myGames", "path": "Mods_Config/MyMod/MyMod.toml" } },
        "defaultFile": "main",
        "content": [
            { "type": "dropdown", "valueType": "string", "text": "Gobo on the head", "help": "The texture the light falls through.",
              "default": "data\\Textures\\MyMod\\Gobos\\6_Incandescent.DDS",
              "valueOptions": { "listFromFolder": { "path": "Textures/MyMod/Gobos", "mask": "*.dds" } }, "storage": { "path": ["Main", "sHead"] } },
            { "type": "dropdown", "valueType": "string", "text": "Gobo on a weapon", "default": "data\\Textures\\MyMod\\Gobos\\4_F4_PA_Dim.DDS",
              "valueOptions": { "listFromFolder": { "path": "Textures/MyMod/Gobos", "mask": "*.dds" } }, "storage": { "path": ["Main", "sWeapon"] } },
            { "type": "dropdown", "valueType": "string", "text": "Gobo in the hand", "default": "",
              "valueOptions": { "listFromFolder": { "path": "Textures/MyMod/Gobos", "mask": "*.dds", "noneText": "No gobo" } }, "storage": { "path": ["Main", "sHand"] } },
            { "type": "dropdown", "valueType": "string", "text": "Preset", "default": "Presets\\Warm.ini",
              "valueOptions": { "listFromFolder": { "path": "Presets" } }, "storage": { "path": ["Main", "sPreset"] } },
            { "type": "dropdown", "valueType": "string", "text": "Gobo in power armor", "default": "data\\Textures\\MyMod\\PA\\1.dds",
              "valueOptions": { "listFromFolder": { "path": "Textures/MyMod/PA", "mask": "*.dds" } }, "storage": { "path": ["Main", "sPowerArmor"] } }
        ]
    })");
    REQUIRE(mod);
    spec::ConfigSpecStore store(data.path, myGames.path);
    const auto panelOf = [&mod, &store] {
        FullPanel panel;
        panel.setStore(model::Source::ConfigSpec, &store);
        panel.setMods({ *mod });
        panel.select({ .mod = 0, .page = {} });
        return panel;
    };
    {
        auto panel = panelOf();
        WARN("Saved " << renderToFile(panel, "file-choices", pageRow(1)));
    }
    {
        // the list is opened by a press on its row, and then the ray is on a file of it
        auto panel = panelOf();
        const auto open = [&panel] {
            for (const bool held : { false, false, true, false, false }) {
                test_panel::drawFrame(panel, pageRow(0), held);
            }
        };
        WARN("Saved " << renderToFile(panel, "file-choices-open", ImVec2(900.0f, pageRow(0).y + theme::ROW_PITCH * 2.5f), false, open));
    }
}

TEST_CASE("FullPanel render: the choices of the config spec showcase that read their options in the game", "[.render]")
{
    const auto mods = spec::loadConfigSpecs(MODS_CONFIG_SPEC_SHOWCASE_DIR);
    REQUIRE(mods.size() == 1);
    const test_files::TempFolder myGames;
    test_properties::TestProperties lists;
    lists.lists[{ "Fallout4.esm", 0x1D98E2, "", "" }] = { "Abernathy Farm", "Cabot House", "The Castle", "Covenant", "Diamond City", "Drumlin Diner" };
    lists.lists[{ "Fallout4.esm", 0x78591, "", "" }] = { "Cait", "Codsworth", "Curie", "Paladin Danse", "Deacon", "John Hancock" };
    spec::ConfigSpecStore store(std::filesystem::path(MODS_CONFIG_SPEC_SHOWCASE_DIR).parent_path().parent_path(), myGames.path);
    FullPanel panel;
    panel.setStore(model::Source::ConfigSpec, &store);
    panel.setMods(mods);
    const auto& examples = panel.mods()[0].pages;
    const auto detailed = std::ranges::find(examples, "Detailed Examples", &model::Page::name);
    REQUIRE(detailed != examples.end());
    const auto page = std::ranges::find(detailed->pages, "Choices", &model::Page::name);
    REQUIRE(page != detailed->pages.end());
    panel.select({ .mod = 0, .page = { static_cast<std::size_t>(detailed - examples.begin()), static_cast<std::size_t>(page - detailed->pages.begin()) } });

    // they are at the end of the page: the thumbstick scrolls the page the ray is on
    const auto scrollToEnd = [&panel] {
        test_panel::drawFrame(panel, pageRow(3));
        test_panel::drawFrame(panel, pageRow(3));
        ImGui::GetIO().AddMouseWheelEvent(0.0f, -100.0f);
        test_panel::drawFrame(panel, pageRow(3));
    };
    WARN("Saved " << renderToFile(panel, "config-spec-showcase-game-options", POINTER_AWAY, false, scrollToEnd));
}

TEST_CASE("FullPanel render: the values of a page's settings, and the status of the mod", "[.render]")
{
    using model::SettingType;
    const auto global = [](const SettingType type, std::string text, const std::uint32_t formId, model::ValueOptions valueOptions = {}) {
        return model::Setting{ .type = type,
            .text = std::move(text),
            .help = "What the setting does.",
            .valueOptions = std::move(valueOptions),
            .storage = model::GlobalStorage{ .plugin = "MyMod.esp", .formId = formId } };
    };
    test_globals::TestGlobals globals;
    globals.values = { { { "MyMod.esp", 0x800 }, 1.0f }, { { "MyMod.esp", 0x801 }, 0.0f }, { { "MyMod.esp", 0x802 }, 1.3f }, { { "MyMod.esp", 0x803 }, 2.0f } };
    mcm::McmStore store;

    model::Mod mod{ .name = "Values", .displayName = "Values", .frontPage = {}, .pages = {} };
    mod.frontPage.items.push_back(global(SettingType::Switcher, "A switcher that is on", 0x800));
    mod.frontPage.items.push_back(global(SettingType::Switcher, "A switcher that is off", 0x801));
    mod.frontPage.items.push_back(global(SettingType::Slider, "A slider at 1.3", 0x802, { .min = 0.0f, .max = 2.0f, .step = 0.1f, .options = {} }));
    mod.frontPage.items.push_back(global(SettingType::Stepper, "A stepper at its third option", 0x803, optionsOf({ "2", "4", "8" })));
    mod.frontPage.items.push_back(global(SettingType::Dropdown, "A dropdown at its third option", 0x803, optionsOf({ "Spot", "Flood", "Lantern" })));
    mod.frontPage.items.push_back(global(SettingType::Switcher, "A global that is not in the game", 0x1234));
    mod.frontPage.items.push_back(setting(SettingType::Switcher, "A switcher that is kept nowhere"));

    // with the ray off the rows, where the status is, and on the row whose value is not available
    for (const bool onRow : { false, true }) {
        FullPanel panel;
        panel.setStore(model::Source::Mcm, &store);
        panel.setMods({ mod });
        panel.select({ .mod = 0, .page = {} });
        WARN("Saved " << renderToFile(panel, onRow ? "values-not-available" : "values", onRow ? pageRow(5) : POINTER_AWAY));
    }

    // a change that is made: Keep and Revert in the footer, and in the dialog that asks before the menu is closed
    FullPanel panel;
    panel.setStore(model::Source::Mcm, &store);
    panel.setMods({ mod });
    panel.select({ .mod = 0, .page = {} });
    store.set(std::get<model::Setting>(panel.mods()[0].frontPage.items[1]), true);
    REQUIRE(store.dirtyCount() == 1);
    WARN("Saved " << renderToFile(panel, "mcm-change-made", POINTER_AWAY));
    panel.close();
    REQUIRE(panel.isAsking());
    WARN("Saved " << renderToFile(panel, "mcm-close-dialog", POINTER_AWAY));
    store.discard();
}

TEST_CASE("FullPanel render: the Reset of the rows with a default, disabled on those that are at it", "[.render]")
{
    using model::SettingType;
    using Type = model::StoredType;
    const auto modSetting = [](const SettingType type, std::string text, std::string name, const Type valueType, model::ValueOptions valueOptions = {}) {
        return model::Setting{ .type = type,
            .text = std::move(text),
            .help = "What the setting does.",
            .valueOptions = std::move(valueOptions),
            .storage = model::ModSettingStorage{ .name = std::move(name), .type = valueType } };
    };
    const test_files::TempFolder files;
    files.write("Config/Defaults/settings.ini", "[Main]\nbOn=1\nbSame=1\nfStrength=1.0\nfSame=1.0\niHours=1\niMode=1\niSame=1\n");
    files.write("Settings/Defaults.ini", "[Main]\nbOn=0\nfStrength=1.300000\niHours=2\niMode=2\n");
    mcm::McmStore store(files.path);

    const model::ValueOptions range{ .min = 0.0f, .max = 2.0f, .step = 0.1f, .options = {} };
    model::Mod mod{ .name = "Defaults", .displayName = "Defaults", .frontPage = {}, .pages = {} };
    mod.frontPage.items.push_back(modSetting(SettingType::Switcher, "A switcher that is changed", "bOn:Main", Type::Bool));
    mod.frontPage.items.push_back(modSetting(SettingType::Switcher, "A switcher at its default", "bSame:Main", Type::Bool));
    mod.frontPage.items.push_back(modSetting(SettingType::Slider, "A slider that is changed", "fStrength:Main", Type::Float, range));
    mod.frontPage.items.push_back(modSetting(SettingType::Slider, "A slider at its default", "fSame:Main", Type::Float, range));
    mod.frontPage.items.push_back(modSetting(SettingType::Stepper, "A stepper that is changed", "iHours:Main", Type::Int, optionsOf({ "2", "4", "8" })));
    mod.frontPage.items.push_back(modSetting(SettingType::Dropdown, "A dropdown that is changed", "iMode:Main", Type::Int, optionsOf({ "Spot", "Flood", "Lantern" })));
    mod.frontPage.items.push_back(modSetting(SettingType::Dropdown, "A dropdown at its default", "iSame:Main", Type::Int, optionsOf({ "Spot", "Flood", "Lantern" })));

    // with the ray on the row of the slider that is changed, on its Reset, and with the trigger held on it.
    // And with the trigger held on the Reset of the slider at its default, which is disabled
    const float reset = test_panel::PANEL_WIDTH - test_panel::CONTENT_START - theme::SCROLLBAR_SIZE - theme::SPACE_2 - theme::CONTROL_HEIGHT * 0.5f;
    const std::array images{ std::tuple{ "reset", pageRow(2).x, 2, false },
        std::tuple{ "reset-hover", reset, 2, false },
        std::tuple{ "reset-pressed", reset, 2, true },
        std::tuple{ "reset-disabled", reset, 3, true } };
    for (const auto& [name, x, row, pressed] : images) {
        FullPanel panel;
        panel.setStore(model::Source::Mcm, &store);
        panel.setMods({ mod });
        panel.select({ .mod = 0, .page = {} });
        WARN("Saved " << renderToFile(panel, name, ImVec2(x, pageRow(row).y), pressed));
    }
}

TEST_CASE("FullPanel render: the keys of a mod's hotkeys", "[.render]")
{
    const test_files::TempFolder files;
    files.write("Config/Hotkeys/keybinds.json", R"({ "modName": "Hotkeys", "keybinds": [
        { "id": "one", "desc": "One", "action": { "type": "RunConsoleCommand", "command": "tgm" } },
        { "id": "two", "desc": "Two", "action": { "type": "RunConsoleCommand", "command": "tgm" } },
        { "id": "three", "desc": "Three", "action": { "type": "RunConsoleCommand", "command": "tgm" } },
        { "id": "four", "desc": "Four", "action": { "type": "RunConsoleCommand", "command": "tgm" } }
    ] })");
    files.write("Settings/Keybinds.json", R"({ "version": 1, "keybinds": [
        { "keycode": 116, "modifiers": 0, "modName": "Hotkeys", "id": "one" },
        { "keycode": 96, "modifiers": 7, "modName": "Hotkeys", "id": "two" },
        { "keycode": 260, "modifiers": 2, "modName": "Hotkeys", "id": "three" }
    ] })");
    mcm::McmStore store(files.path);

    model::Mod mod{ .name = "Hotkeys", .displayName = "Hotkeys", .frontPage = {}, .pages = {} };
    mod.frontPage.items.push_back(model::Hotkey{ .id = "one", .text = "A hotkey with a key", .help = "What the hotkey does." });
    mod.frontPage.items.push_back(model::Hotkey{ .id = "two", .text = "A hotkey with a key and every key that is held with it", .help = "What the hotkey does." });
    mod.frontPage.items.push_back(model::Hotkey{ .id = "three", .text = "A hotkey with a button of the mouse", .help = "What the hotkey does." });
    mod.frontPage.items.push_back(model::Hotkey{ .id = "four", .text = "A hotkey with no key", .help = "What the hotkey does." });
    mod.frontPage.items.push_back(model::Hotkey{ .id = "five", .text = "A hotkey the mod's keybinds.json does not have", .help = "What the hotkey does." });

    // with the ray on a hotkey with a key, and on the one that is not available
    for (const bool available : { true, false }) {
        FullPanel panel;
        panel.setStore(model::Source::Mcm, &store);
        panel.setMods({ mod });
        panel.select({ .mod = 0, .page = {} });
        WARN("Saved " << renderToFile(panel, available ? "hotkeys" : "hotkeys-not-available", pageRow(available ? 0 : 4)));
    }
}

TEST_CASE("FullPanel render: MCM Hotkeys, every MCM mod's hotkeys by mod, with a key picked", "[.render]")
{
    const test_keybinds::TestKeybinds mcmKeys;
    const test_files::TempFolder files;
    files.write("Config/Lamp/keybinds.json", R"({ "modName": "Lamp", "keybinds": [
        { "id": "Toggle", "desc": "Toggle the lamp", "action": { "type": "RunConsoleCommand", "command": "tgm" } },
        { "id": "Brighter", "desc": "Make the lamp brighter", "action": { "type": "RunConsoleCommand", "command": "tgm" } }
    ] })");
    files.write("Config/Radio/keybinds.json", R"({ "modName": "Radio", "keybinds": [
        { "id": "Toggle", "desc": "Toggle the radio", "action": { "type": "RunConsoleCommand", "command": "tgm" } },
        { "id": "Next", "desc": "Next station", "action": { "type": "RunConsoleCommand", "command": "tgm" } }
    ] })");
    files.write("Settings/Keybinds.json", R"({ "version": 1, "keybinds": [
        { "keycode": 71, "modifiers": 0, "modName": "Lamp", "id": "Toggle" },
        { "keycode": 72, "modifiers": 2, "modName": "Radio", "id": "Toggle" },
        { "keycode": 260, "modifiers": 0, "modName": "Radio", "id": "Next" }
    ] })");
    model::Mod lamp{ .name = "Lamp", .displayName = "Lamp", .frontPage = {}, .pages = {} };
    lamp.frontPage.items.push_back(model::Hotkey{ .id = "Toggle", .text = "Toggle", .help = "Turns the lamp on and off." });
    model::Mod radio{ .name = "Radio", .displayName = "Radio", .frontPage = {}, .pages = {} };
    auto entry = mcm::hotkeysEntry(files.path, { lamp, radio });
    REQUIRE(entry);
    mcm::McmStore store(files.path);

    FullPanel panel;
    panel.setStore(model::Source::Mcm, &store);
    panel.setMods({ std::move(lamp), std::move(radio), std::move(*entry) });
    const auto place = static_cast<std::size_t>(std::ranges::find(panel.mods(), "MCM Hotkeys", &model::Mod::displayName) - panel.mods().begin());
    panel.select({ .mod = place, .page = {} });
    const auto& brighter = std::get<model::Hotkey>(std::get<model::Group>(panel.mods()[place].frontPage.items[2]).items[1]);
    REQUIRE(store.setHotkey(brighter, { .keyCode = 66, .modifiers = 0 }));
    WARN("Saved " << renderToFile(panel, "mcm-hotkeys", pageRow(3)));

    // with only the hotkeys that have a key: Lamp's Brighter, which has none, is hidden, and nothing waits for a Save
    store.discard();
    REQUIRE(store.set(std::get<model::Setting>(panel.mods()[place].frontPage.items[0]), true));
    WARN("Saved " << renderToFile(panel, "mcm-hotkeys-bound-only", pageRow(0)));
}

TEST_CASE("FullPanel render: the texts of a mod's text inputs, and the controls the menu does not have", "[.render]")
{
    using Type = model::StoredType;
    const auto textInput = [](std::string text, std::string id, const Type type) {
        return model::Setting{ .type = model::SettingType::TextInput,
            .text = std::move(text),
            .help = "What the text is.",
            .valueOptions = {},
            .storage = model::ModSettingStorage{ .name = std::move(id), .type = type },
            .valueType = type };
    };
    const test_files::TempFolder files;
    files.write("Config/Texts/settings.ini", "[Main]\nsName=Sanctuary Hills\nsEmpty=\nsLong=A text that is much longer than the box it is shown in is wide\nfNumber=3.14\n");
    mcm::McmStore store(files.path);

    model::Mod mod{ .name = "Texts", .displayName = "Texts", .frontPage = {}, .pages = {} };
    mod.frontPage.items.push_back(textInput("A text", "sName:Main", Type::String));
    mod.frontPage.items.push_back(textInput("An empty text", "sEmpty:Main", Type::String));
    mod.frontPage.items.push_back(textInput("A long text", "sLong:Main", Type::String));
    mod.frontPage.items.push_back(textInput("A number", "fNumber:Main", Type::Float));
    mod.frontPage.items.push_back(textInput("A text that is in no file", "sMissing:Main", Type::String));
    mod.frontPage.items.push_back(model::Placeholder{ .text = "A control the menu does not have", .help = {}, .type = "color" });
    mod.frontPage.items.push_back(model::Placeholder{ .text = "A row with no type", .help = {}, .type = {} });

    // with the ray on a text input, and on a control the menu does not have
    for (const bool onText : { true, false }) {
        FullPanel panel;
        panel.setStore(model::Source::Mcm, &store);
        panel.setMods({ mod });
        panel.select({ .mod = 0, .page = {} });
        WARN("Saved " << renderToFile(panel, onText ? "text-inputs" : "controls-not-supported", pageRow(onText ? 0 : 5)));
    }

    // the long text is edited, after a press on its row, with more typed at its end, while SteamVR's keyboard
    // holds the ray
    FullPanel panel;
    panel.setStore(model::Source::Mcm, &store);
    panel.setMods({ mod });
    panel.select({ .mod = 0, .page = {} });
    const auto edit = [&panel] {
        for (const bool held : { false, false, true, false, false }) {
            test_panel::drawFrame(panel, pageRow(2), held);
        }
        ImGui::GetIO().AddInputCharactersUTF8(", and more");
    };
    WARN("Saved " << renderToFile(panel, "text-input-edited", POINTER_AWAY, false, edit));
}

TEST_CASE("FullPanel render: a slider that is dragged", "[.render]")
{
    using model::SettingType;
    const auto slider = [](std::string text, const std::uint32_t formId, const float max, const float step) {
        return model::Setting{ .type = SettingType::Slider,
            .text = std::move(text),
            .help = "How strong the feature is.",
            .valueOptions = { .min = 0.0f, .max = max, .step = step, .options = {} },
            .storage = model::GlobalStorage{ .plugin = "MyMod.esp", .formId = formId } };
    };
    test_globals::TestGlobals globals;
    globals.values = { { { "MyMod.esp", 0x800 }, 0.5f }, { { "MyMod.esp", 0x801 }, 40.0f } };
    mcm::McmStore store;

    model::Mod mod{ .name = "Sliders", .displayName = "Sliders", .frontPage = {}, .pages = {} };
    mod.frontPage.items.push_back(slider("Strength", 0x800, 2.0f, 0.1f));
    mod.frontPage.items.push_back(slider("Brightness", 0x801, 100.0f, 5.0f));
    mod.frontPage.items.push_back(slider("With no range", 0x801, 0.0f, 1.0f));

    FullPanel panel;
    panel.setStore(model::Source::Mcm, &store);
    panel.setMods({ std::move(mod) });
    panel.select({ .mod = 0, .page = {} });
    // on the track of the first slider, with the trigger held
    WARN("Saved " << renderToFile(panel, "slider-dragged", ImVec2(820.0f, pageRow(0).y), true));
}

TEST_CASE("FullPanel render: the step arrows of a slider", "[.render]")
{
    using model::SettingType;
    const auto slider = [](std::string text, const std::uint32_t formId) {
        return model::Setting{ .type = SettingType::Slider,
            .text = std::move(text),
            .help = "How strong the feature is.",
            .valueOptions = { .min = 0.0f, .max = 2.0f, .step = 0.1f, .options = {} },
            .storage = model::GlobalStorage{ .plugin = "MyMod.esp", .formId = formId } };
    };
    test_globals::TestGlobals globals;
    globals.values = { { { "MyMod.esp", 0x800 }, 1.0f }, { { "MyMod.esp", 0x801 }, 0.0f }, { { "MyMod.esp", 0x802 }, 2.0f } };

    // the arrow after the track of the first slider: 12 pixels into it, past the box of its value, Reset and the rows' end
    const float rowsRight = test_panel::PANEL_WIDTH - test_panel::CONTENT_START - theme::SCROLLBAR_SIZE - theme::SPACE_2;
    const ImVec2 onArrow(rowsRight - theme::CONTROL_HEIGHT - theme::SPACE_2 - theme::VALUE_WIDTH - theme::SPACE_2 - 12.0f, pageRow(0).y);

    // a panel for each, as it sets the theme on the first context it draws in
    const auto render = [&](const std::string& name, const bool pressed) {
        model::Mod mod{ .name = "Sliders", .displayName = "Sliders", .frontPage = {}, .pages = {} };
        mod.frontPage.items.push_back(slider("Under the ray", 0x800));
        mod.frontPage.items.push_back(slider("At the least", 0x801));
        mod.frontPage.items.push_back(slider("At the most", 0x802));
        auto readOnly = slider("Read-only", 0x800);
        readOnly.readOnly = true;
        mod.frontPage.items.push_back(std::move(readOnly));

        mcm::McmStore store;
        FullPanel panel;
        panel.setStore(model::Source::Mcm, &store);
        panel.setMods({ std::move(mod) });
        panel.select({ .mod = 0, .page = {} });
        WARN("Saved " << renderToFile(panel, name, onArrow, pressed));
    };
    render("slider-arrow-hover", false);
    render("slider-arrow-pressed", true);
}

TEST_CASE("FullPanel render: a stepper under the ray, and the open list of a dropdown", "[.render]")
{
    using model::SettingType;
    const auto choice = [](const SettingType type, std::string text, const std::uint32_t formId, model::ValueOptions valueOptions) {
        return model::Setting{ .type = type,
            .text = std::move(text),
            .help = "Where the flashlight is.",
            .valueOptions = std::move(valueOptions),
            .storage = model::GlobalStorage{ .plugin = "MyMod.esp", .formId = formId } };
    };
    std::vector<std::string> many;
    for (int i = 1; i <= 20; ++i) {
        many.push_back(std::format("Option {}", i));
    }
    test_globals::TestGlobals globals;
    globals.values = { { { "MyMod.esp", 0x800 }, 0.0f }, { { "MyMod.esp", 0x801 }, 1.0f }, { { "MyMod.esp", 0x802 }, 2.0f }, { { "MyMod.esp", 0x803 }, 11.0f } };
    mcm::McmStore store;

    model::Mod mod{ .name = "Choices", .displayName = "Choices", .frontPage = {}, .pages = {} };
    mod.frontPage.items.push_back(choice(SettingType::Stepper, "A stepper at its first option", 0x800, optionsOf({ "Low", "Medium", "High" })));
    mod.frontPage.items.push_back(choice(SettingType::Stepper, "A stepper at its second", 0x801, optionsOf({ "Low", "Medium", "High" })));
    mod.frontPage.items.push_back(choice(SettingType::Stepper, "A stepper at its last", 0x802, optionsOf({ "Low", "Medium", "High" })));
    mod.frontPage.items.push_back(
        choice(SettingType::Dropdown, "Three options", 0x801, optionsOf({ "Head", "Offhand", "A place with a name that is much longer than the list is wide" })));
    mod.frontPage.items.push_back(choice(SettingType::Dropdown, "Twenty options", 0x803, optionsOf(many)));
    mod.frontPage.items.push_back(choice(SettingType::Dropdown, "With no options", 0x800, {}));
    for (int i = 1; i <= 2; ++i) {
        mod.frontPage.items.push_back(setting(SettingType::Switcher, std::format("A row under the dropdowns {}", i)));
    }
    mod.frontPage.items.push_back(choice(SettingType::Dropdown, "At the bottom of the page", 0x801, optionsOf({ "Head", "Offhand", "Primary hand", "Chest" })));

    const auto panelOf = [&mod, &store] {
        FullPanel panel;
        panel.setStore(model::Source::Mcm, &store);
        panel.setMods({ mod });
        panel.select({ .mod = 0, .page = {} });
        return panel;
    };
    // where a control ends at the right, and the middle of a stepper's button to the option after
    const float right = test_panel::PANEL_WIDTH - test_panel::CONTENT_START - theme::SCROLLBAR_SIZE - theme::SPACE_2 - theme::CONTROL_HEIGHT - theme::SPACE_2;
    const float after = right - theme::CONTROL_HEIGHT * 0.5f;
    for (const bool pressed : { false, true }) {
        auto panel = panelOf();
        WARN("Saved " << renderToFile(panel, pressed ? "stepper-button-pressed" : "stepper-button-hover", ImVec2(after, pageRow(1).y), pressed));
    }

    // a list is opened by a press on its row, and then the ray is on an option of it. The list of the last
    // row opens over it
    const std::array lists{ std::pair{ "dropdown-open", 3 }, std::pair{ "dropdown-open-scrolls", 4 }, std::pair{ "dropdown-open-over", 8 } };
    for (const auto& [name, row] : lists) {
        auto panel = panelOf();
        const auto open = [&panel, row] {
            for (const bool held : { false, false, true, false, false }) {
                test_panel::drawFrame(panel, pageRow(row), held);
            }
        };
        const float optionY = row == 8 ? pageRow(row).y - theme::ROW_PITCH * 2.0f : pageRow(row).y + theme::ROW_PITCH * 2.0f;
        WARN("Saved " << renderToFile(panel, name, ImVec2(right - 150.0f, optionY), false, open));
    }
}

TEST_CASE("FullPanel render: the help line, with a help of each length", "[.render]")
{
    const std::array names{ "help-one-line", "help-two-lines", "help-three-lines", "help-cut", "help-name-alone" };
    for (int row = 0; row < static_cast<int>(names.size()); ++row) {
        auto panel = helpPanel();
        WARN("Saved " << renderToFile(panel, names[row], pageRow(row)));
    }
}

TEST_CASE("FullPanel render: a row of a page under the ray, and while the trigger is held on it", "[.render]")
{
    for (const bool pressed : { false, true }) {
        auto panel = testSetPanel();
        select(panel, "Sim Settlements 2", { "Gameplay" });
        WARN("Saved " << renderToFile(panel, pressed ? "page-row-pressed" : "page-row-hover", pageRow(2), pressed));
    }
}

TEST_CASE("FullPanel render: names too long for the title bar and for the tree", "[.render]")
{
    FullPanel panel;
    panel.setMods({ modOf("Sim Settlements 2 - All Chapters with the City Plan Contest Packs", { "Settlement Gameplay and City Plan Options of Chapter 2" }) });
    select(panel, "Sim Settlements 2 - All Chapters with the City Plan Contest Packs", { "Settlement Gameplay and City Plan Options of Chapter 2" });
    WARN("Saved " << renderToFile(panel, "long-names", POINTER_AWAY));
}

TEST_CASE("FullPanel render: the pages between the mod and the page as one ellipsis, as their crumbs do not fit", "[.render]")
{
    auto mod = modOf("Virtual Holsters", { "Calibration of the whole body" });
    mod.pages[0].pages.push_back({ .name = "Where the hands are held", .items = {} });
    mod.pages[0].pages[0].pages.push_back({ .name = "Fingers of the off hand", .items = {} });
    FullPanel panel;
    panel.setMods({ std::move(mod) });
    panel.select({ .mod = 0, .page = { 0, 0, 0 } });
    WARN("Saved " << renderToFile(panel, "crumbs-elided", POINTER_AWAY));
}

TEST_CASE("FullPanel render: a wider tree and a page in the rest of the panel", "[.render]")
{
    FullPanel panel;
    panel.setMods({ modOf("Sim Settlements 2 - All Chapters with the City Plan Contest Packs", { "Settlement Gameplay and City Plan Options of Chapter 2" }) });
    select(panel, "Sim Settlements 2 - All Chapters with the City Plan Contest Packs", { "Settlement Gameplay and City Plan Options of Chapter 2" });
    panel.setTreeWidth(theme::NAV_WIDTH * 1.5f);
    WARN("Saved " << renderToFile(panel, "wide-tree", POINTER_AWAY));
}

TEST_CASE("FullPanel render: the front page's Developer section, open with the ray on a config spec, folded, and listing all", "[.render]")
{
    const auto configSpec = [](const std::string& name, const int errors, const int warnings, const std::string& notAvailable = {}) {
        model::Mod mod{ .name = name, .displayName = name, .notAvailable = notAvailable, .source = model::Source::ConfigSpec };
        for (int i = 0; i < errors; ++i) {
            mod.problems.push_back({ .severity = model::Severity::Error, .row = "spec.json", .message = "It cannot be read: line 41, column 7.", .where = {}, .path = {} });
        }
        for (int i = 0; i < warnings; ++i) {
            mod.problems.push_back({ .severity = model::Severity::Warning, .row = "A row", .message = "Unknown field.", .where = {}, .path = {} });
        }
        return mod;
    };
    const auto panelWith = [&configSpec](const ui::DeveloperView& view) {
        std::vector<model::Mod> mods;
        mods.push_back(modOf("Baka Fullscreen Pip-Boy"));
        mods.push_back(configSpec("Immersive Flashlight VR", 2, 5));
        mods.push_back(configSpec("Mods Config FO4", 0, 0));
        mods.push_back(configSpec("Showcase", 0, 3));
        mods.push_back(configSpec("Virtual Holsters", 1, 0, "its spec.json cannot be read"));
        mods.push_back(configSpec("Sim Settlements 2", 0, 0, "its plugin SS2.esm is not loaded"));
        FullPanel panel;
        panel.setMods(std::move(mods));
        panel.setDeveloper(view, {});
        return panel;
    };

    auto open = panelWith({ .enabled = true, .show = ui::ShowConfigSpecs::NeedingAttention, .configSpec = "Showcase", .folded = false });
    // the ray on the first config spec's row, under the page's first line, its notices, the heading and the filter
    WARN("Saved " << renderToFile(open, "front-page-developer", ImVec2(700.0f, 425.0f)));
    auto folded = panelWith({ .enabled = true, .show = ui::ShowConfigSpecs::NeedingAttention, .configSpec = {}, .folded = true });
    WARN("Saved " << renderToFile(folded, "front-page-developer-folded", POINTER_AWAY));
    auto all = panelWith({ .enabled = true, .show = ui::ShowConfigSpecs::All, .configSpec = {}, .folded = false });
    WARN("Saved " << renderToFile(all, "front-page-developer-all", POINTER_AWAY));
}

TEST_CASE("FullPanel render: the config spec showcase's report, with the ray on a problem, and the row a problem shows in its focus ring", "[.render]")
{
    const auto mods = spec::loadConfigSpecs(MODS_CONFIG_SPEC_SHOWCASE_DIR);
    REQUIRE(mods.size() == 1);
    const test_files::TempFolder myGames;
    spec::ConfigSpecStore store(std::filesystem::path(MODS_CONFIG_SPEC_SHOWCASE_DIR).parent_path().parent_path(), myGames.path);
    FullPanel panel;
    panel.setStore(model::Source::ConfigSpec, &store);
    panel.setMods(mods);
    panel.setDeveloper({ .enabled = true, .show = ui::ShowConfigSpecs::All, .configSpec = {}, .folded = false }, {});
    REQUIRE(panel.openReport(0));
    // the ray on the first error, under the page's text, the live copy and the heading of the errors
    WARN("Saved " << renderToFile(panel, "config-spec-report", ImVec2(900.0f, 575.0f)));

    // the first problem with a row on the Mistakes page: its row in the ring, in a section that was folded or not
    const auto& problems = panel.mods()[0].problems;
    const auto onRow = std::ranges::find_if(problems, [](const model::Problem& problem) {
        return problem.place && problem.where.find("Mistakes") != std::string::npos && problem.message.starts_with("Its applies");
    });
    REQUIRE(onRow != problems.end());
    REQUIRE(panel.showProblem(0, static_cast<std::size_t>(onRow - problems.begin())));
    WARN("Saved " << renderToFile(panel, "config-spec-report-focused-row", POINTER_AWAY));
}

TEST_CASE("FullPanel render: the config spec showcase read from its live copy: its report with Reload's result, a copy that cannot be read, and its Developer row", "[.render]")
{
    const auto mods = spec::loadConfigSpecs(MODS_CONFIG_SPEC_SHOWCASE_DIR);
    REQUIRE(mods.size() == 1);
    const test_files::TempFolder myGames;
    spec::ConfigSpecStore store(std::filesystem::path(MODS_CONFIG_SPEC_SHOWCASE_DIR).parent_path().parent_path(), myGames.path);
    const auto folder = mods[0].folder;
    const auto copy = std::format(R"(My Games\Fallout4VR\Mods_Config\ModsConfigFO4VR\Dev\{}\spec.json)", folder);

    // a panel of its own for each image, as its style is set on the ImGui of its first draw: the showcase read
    // from its live copy, and the copy that cannot be read after it
    const auto panelWith = [&](const bool notRead) {
        FullPanel panel;
        panel.setStore(model::Source::ConfigSpec, &store);
        panel.setMods(mods);
        panel.setDeveloper({ .enabled = true, .show = ui::ShowConfigSpecs::NeedingAttention, .configSpec = {}, .folded = false }, {});
        auto live = mods[0];
        live.liveCopy = copy;
        panel.replaceMod(std::move(live), "10:42:05");
        if (notRead) {
            panel.modList().liveCopyNotRead(folder,
                copy,
                "10:43:12",
                "Not valid JSON: [json.exception.parse_error.101] parse error at line 41, column 7: syntax error while parsing object separator - unexpected string "
                "literal; expected '}'");
        }
        // and its installed spec.json is newer than the copy, which Overwrite warns of, as the menu tells it after a read
        panel.modList().setLiveCopyStale(folder, true);
        return panel;
    };

    // the ray on the heading of the sub-section of the copy, which is folded as the report opens and says the copy is stale
    constexpr ImVec2 LIVE_SPEC_HEADING(900.0f, 293.0f);
    auto folded = panelWith(false);
    REQUIRE(folded.openReport(0));
    WARN("Saved " << renderToFile(folded, "config-spec-report-live-copy-folded", LIVE_SPEC_HEADING));

    // opened by a press on its heading, the ray on Overwrite, which warns, under Reload with its info mark
    auto read = panelWith(false);
    REQUIRE(read.openReport(0));
    const auto open = [&read, LIVE_SPEC_HEADING] {
        for (const bool pressed : { false, false, true, false }) {
            test_panel::drawFrame(read, LIVE_SPEC_HEADING, pressed);
        }
    };
    WARN("Saved " << renderToFile(read, "config-spec-report-live-copy", ImVec2(900.0f, 398.0f), false, open));

    auto notRead = panelWith(true);
    REQUIRE(notRead.openReport(0));
    // the ray on the error of the copy, the first under the heading of the errors, which are scrolled into view
    const auto scrollToErrors = [&notRead] {
        test_panel::drawFrame(notRead, ImVec2(900.0f, 400.0f));
        test_panel::drawFrame(notRead, ImVec2(900.0f, 400.0f));
        ImGui::GetIO().AddMouseWheelEvent(0.0f, -2.0f);
        test_panel::drawFrame(notRead, ImVec2(900.0f, 400.0f));
    };
    WARN("Saved " << renderToFile(notRead, "config-spec-report-live-copy-not-read", ImVec2(900.0f, 400.0f), false, scrollToErrors));

    auto developer = panelWith(false);
    WARN("Saved " << renderToFile(developer, "front-page-developer-live-copy", ImVec2(900.0f, 270.0f)));
}

TEST_CASE("FullPanel render: a button's confirmation, a dangerous one, and the results of its runs", "[.render]")
{
    const test_files::TempFolder myGames;
    spec::ConfigSpecStore store({}, myGames.path);
    auto mod = spec::loadConfigSpec(R"({
        "minSchemaVersion": 1, "modName": "MyMod", "displayName": "FRIK", "applies": "save",
        "content": [
            { "type": "button", "text": "Calibrate height", "help": "Measures your height and updates the calibration.", "buttonText": "Calibrate",
              "action": { "type": "CallNativeFunction", "function": "calibrate" },
              "confirmation": { "title": "Calibrate your height?", "message": "Stand straight and look ahead until it is done.", "confirm": "Start" } },
            { "type": "button", "text": "Reset the calibration", "help": "Puts the body back as it was measured first.", "buttonText": "Reset",
              "action": { "type": "CallNativeFunction", "function": "reset" },
              "confirmation": { "title": "Reset the calibration?", "message": "This discards the current body calibration.", "dangerous": true } },
            { "type": "button", "text": "Open the Pip-Boy config", "help": "Moves the Pip-Boy on your wrist, in the world.", "buttonText": "Open",
              "action": { "type": "CallNativeFunction", "function": "pipboy" } },
            { "type": "button", "text": "Not in this DLL", "action": { "type": "CallNativeFunction", "function": "missing" } }
        ]
    })");
    REQUIRE(mod);
    store.clientCalls().addClient("MyMod",
        test_clients::TestClient{ .functions = { { "calibrate",
                                                     [](const auto&) {
                                                         return model::FunctionResult{ .done = true, .message = "Done: 1.78 m." };
                                                     } },
                                      { "reset",
                                          [](const auto&) {
                                              return model::FunctionResult{ .done = true, .message = {} };
                                          } },
                                      { "pipboy",
                                          [](const auto&) {
                                              return model::FunctionResult{ .done = false, .message = "The body is not ready yet." };
                                          } } } }
            .calls());
    FullPanel panel;
    panel.setStore(model::Source::ConfigSpec, &store);
    panel.setMods({ std::move(*mod) });
    panel.select({ .mod = 0, .page = {} });

    const auto press = [&panel](const ImVec2 at) {
        return [&panel, at] {
            for (const bool pressed : { false, false, true, false, false }) {
                test_panel::drawFrame(panel, at, pressed);
            }
        };
    };
    WARN("Saved " << renderToFile(panel, "button-confirmation", POINTER_AWAY, false, press(pageRow(0))));
    panel.back();
    WARN("Saved " << renderToFile(panel, "button-confirmation-dangerous", POINTER_AWAY, false, press(pageRow(1))));
    panel.back();

    // the result of a run that is done, read while the ray is on its row, one that failed, and one that does not run
    WARN("Saved " << renderToFile(panel, "button-result", pageRow(0), false, [&press] {
        press(pageRow(0))();
        const auto* dialog = ImGui::FindWindowByName("##confirmation");
        REQUIRE(dialog);
        // its confirming button, the rightmost
        const ImVec2 confirm(dialog->Pos.x + dialog->Size.x - theme::SPACE_6 - theme::SPACE_4, dialog->Pos.y + dialog->Size.y - theme::SPACE_6 - theme::CONTROL_HEIGHT * 0.5f);
        press(confirm)();
        press(pageRow(2))();
    }));
    WARN("Saved " << renderToFile(panel, "button-failed", pageRow(2), false, press(pageRow(2))));
    WARN("Saved " << renderToFile(panel, "button-not-in-dll", pageRow(3)));
}

TEST_CASE("FullPanel render: a button's style and its icon, under the ray, pressed and disabled, and every icon", "[.render]")
{
    const test_files::TempFolder myGames;
    spec::ConfigSpecStore store({}, myGames.path);
    auto mod = spec::loadConfigSpec(R"({
        "minSchemaVersion": 1, "modName": "MyMod", "displayName": "FRIK", "applies": "save",
        "content": [
            { "type": "button", "text": "Hide the HUD", "action": { "type": "RunConsoleCommand", "command": "tm" } },
            { "type": "button", "text": "Calibrate height", "help": "Measures your height.", "buttonText": "Calibrate", "style": "important", "icon": "target",
              "action": { "type": "RunConsoleCommand", "command": "tm" } },
            { "type": "button", "text": "Open the body setup", "buttonText": "Open", "style": "important", "icon": "window",
              "action": { "type": "CallNativeFunction", "function": "setup" } },
            { "type": "button", "text": "Delete every holster", "help": "It cannot be taken back.", "buttonText": "Delete", "style": "dangerous", "icon": "trash",
              "action": { "type": "RunConsoleCommand", "command": "tm" } },
            { "type": "button", "text": "Reset all settings", "buttonText": "Reset", "style": "dangerous", "action": { "type": "RunConsoleCommand", "command": "tm" } },
            { "type": "button", "text": "Find the panel", "style": "important", "action": { "type": "RunConsoleCommand", "command": "tm" } },
            { "type": "button", "text": "A long text beside an icon", "buttonText": "Show a notification now", "icon": "eye", "action": { "type": "RunConsoleCommand", "command": "tm" } },
            { "type": "button", "text": "Documentation", "buttonText": "Open", "action": { "type": "OpenURL", "url": "https://example.com" } }
        ]
    })");
    REQUIRE(mod);

    // the icons a row each, with no style and in the accent
    std::string icons;
    bool accent = false;
    for (const auto* name :
        { "play", "stop", "bolt", "target", "check", "window", "external", "link", "gear", "import", "export", "copy", "eye", "hand", "sound", "pin", "refresh", "trash" }) {
        icons += std::format(R"({}{{ "type": "button", "text": "{}", "buttonText": "{}", "icon": "{}", {} "action": {{ "type": "RunConsoleCommand", "command": "tm" }} }})",
            icons.empty() ? "" : ",",
            name,
            name,
            name,
            accent ? R"("style": "important",)" : "");
        accent = !accent;
    }
    auto iconMod = spec::loadConfigSpec(R"({ "minSchemaVersion": 1, "modName": "Icons", "displayName": "Icons", "applies": "save", "content": [)" + icons + "] }");
    REQUIRE(iconMod);

    FullPanel panel;
    panel.setStore(model::Source::ConfigSpec, &store);
    panel.setMods({ std::move(*mod), std::move(*iconMod) });
    panel.select({ .mod = 0, .page = {} });

    WARN("Saved " << renderToFile(panel, "button-styles", POINTER_AWAY));
    WARN("Saved " << renderToFile(panel, "button-style-hover", pageRow(1)));
    WARN("Saved " << renderToFile(panel, "button-style-pressed", pageRow(1), true));
    WARN("Saved " << renderToFile(panel, "button-style-dangerous-pressed", pageRow(3), true));
    WARN("Saved " << renderToFile(panel, "button-style-dangerous-asks", POINTER_AWAY, false, [&panel] {
        for (const bool pressed : { false, false, true, false, false }) {
            test_panel::drawFrame(panel, pageRow(3), pressed);
        }
    }));
    panel.back();

    panel.select({ .mod = 1, .page = {} });
    WARN("Saved " << renderToFile(panel, "button-icons", POINTER_AWAY));
    WARN("Saved " << renderToFile(panel, "button-icons-end", POINTER_AWAY, false, [&panel] {
        test_panel::drawFrame(panel, pageRow(3));
        test_panel::drawFrame(panel, pageRow(3));
        ImGui::GetIO().AddMouseWheelEvent(0.0f, -100.0f);
        test_panel::drawFrame(panel, pageRow(3));
    }));
}

TEST_CASE("FullPanel render: a script button of a mod with unsaved changes asks to save them first, also with its own confirmation and with an invalid one", "[.render]")
{
    const test_files::TempFolder myGames;
    test_actions::TestActions actions;
    spec::ConfigSpecStore store({}, myGames.path);
    auto mod = spec::loadConfigSpec(R"({
        "minSchemaVersion": 1, "modName": "MyMod", "displayName": "My Mod", "applies": "save",
        "files": { "main": { "format": "toml", "root": "myGames", "path": "Mods_Config/MyMod/MyMod.toml" } },
        "defaultFile": "main",
        "content": [
            { "type": "textinput", "valueType": "float", "text": "Height", "default": 1.5, "valueOptions": { "min": 0.5, "max": 2.5 },
              "storage": { "path": ["Main", "fHeight"] } },
            { "type": "button", "text": "Apply the preset", "help": "Sets the values of the preset.", "buttonText": "Apply",
              "action": { "type": "CallFunction", "form": "MyMod.esp|800", "function": "ApplyPreset" } },
            { "type": "button", "text": "Reset everything", "help": "Puts every value of the mod back.", "buttonText": "Reset",
              "action": { "type": "CallFunction", "form": "MyMod.esp|800", "function": "ResetAll" },
              "confirmation": { "title": "Reset everything?", "message": "This puts every value of the mod back.", "dangerous": true } }
        ]
    })");
    REQUIRE(mod);
    FullPanel panel;
    panel.setStore(model::Source::ConfigSpec, &store);
    panel.setMods({ std::move(*mod) });
    panel.select({ .mod = 0, .page = {} });
    const auto& height = std::get<model::Setting>(panel.mods()[0].frontPage.items[0]);

    const auto press = [&panel](const ImVec2 at) {
        return [&panel, at] {
            for (const bool pressed : { false, false, true, false, false }) {
                test_panel::drawFrame(panel, at, pressed);
            }
        };
    };
    CHECK(store.set(height, "2"s));
    WARN("Saved " << renderToFile(panel, "button-save-first-help", pageRow(1)));
    WARN("Saved " << renderToFile(panel, "button-save-first", POINTER_AWAY, false, press(pageRow(1))));
    panel.back();
    WARN("Saved " << renderToFile(panel, "button-save-first-dangerous", POINTER_AWAY, false, press(pageRow(2))));
    panel.back();
    CHECK(store.set(height, "3"s));
    WARN("Saved " << renderToFile(panel, "button-save-first-invalid", POINTER_AWAY, false, press(pageRow(1))));
}

TEST_CASE("FullPanel render: a tree grouped by category, closed under Favorites, with one open and the ray on a category, and with a mod of it selected", "[.render]")
{
    const auto in = [](const std::string& name, const std::string& category, const std::vector<std::string>& pages = {}) {
        auto mod = modOf(name, pages);
        mod.category = category;
        return mod;
    };
    std::vector<model::Mod> mods;
    mods.push_back(in("FallUI", "Interface", { "Inventory", "HUD" }));
    mods.push_back(in("Mods Config FO4", "Interface"));
    mods.push_back(in("Chemfluence", "Combat"));
    mods.push_back(in("Pack Attack NPC Edition", "Combat"));
    mods.push_back(in("Sim Settlements 2", "Settlements"));
    mods.push_back(in("A category with a name too long for its row", "A category with a name too long for its row"));
    mods.push_back(modOf("XDI"));
    mods.push_back(modOf("What's Your Name?"));
    mods[2].source = model::Source::Mcm;

    FullPanel panel;
    panel.setMods(std::move(mods));
    panel.modList().setCategoriesMinMods(0);

    const float rowsTop = test_panel::CONTENT_START + theme::TITLEBAR_HEIGHT + theme::SPACE_3 + theme::SPACE_2 + 40.0f + theme::SPACE_1;
    const auto row = [rowsTop](const int place) {
        return ImVec2(test_panel::CONTENT_START + theme::SPACE_2 + 100.0f,
            rowsTop + static_cast<float>(place) * (theme::CONTROL_HEIGHT + theme::SPACE_1) + theme::CONTROL_HEIGHT * 0.5f);
    };
    WARN("Saved " << renderToFile(panel, "categories-closed", test_panel::POINTER_AWAY));

    const auto press = [&panel](const ImVec2 at) {
        for (const bool pressed : { false, false, true, false, false }) {
            test_panel::drawFrame(panel, at, pressed);
        }
    };

    // Interface, the third category after Favorites, open and empty, is opened, and the ray stays on it
    WARN("Saved " << renderToFile(panel, "categories-open", row(3), false, [&] {
        press(row(3));
    }));

    // FallUI, its first mod, is selected, with its pages under it
    WARN("Saved " << renderToFile(panel, "categories-mod-selected", test_panel::POINTER_AWAY, false, [&] {
        press(row(4));
    }));

    // two mods the player gave Favorites are under it, and the ray on it says how a mod is put there
    panel.modList().setCategoryChoices({ { "xdi", "Favorites" }, { "sim settlements 2", "favorites" } });
    WARN("Saved " << renderToFile(panel, "categories-favorites", row(0)));

    // a list too short to be grouped has them first
    panel.modList().setCategoriesMinMods(20);
    WARN("Saved " << renderToFile(panel, "categories-favorites-flat", test_panel::POINTER_AWAY));
}

TEST_CASE("FullPanel render: the Categories page of the mod's own config spec, with a mod given another category", "[.render]")
{
    auto own = test_own_config_spec::ownConfigSpecs();
    REQUIRE(own.size() == 1);
    const auto table = model::loadCategoryTable(MODS_CONFIG_CATEGORY_TABLE);
    const auto in = [](const std::string& modName, const std::string& name, const std::string& category = {}) {
        auto mod = modOf(name);
        mod.name = modName;
        mod.category = category;
        return mod;
    };
    std::vector<model::Mod> mods{ in("SS2", "Sim Settlements 2"),
        in("FallUI", "FallUI - Inventory"),
        in("XDI", "XDI"),
        in("MyMod", "A mod of no table", "My Own"),
        in("Plain", "Plain mod") };
    mods.push_back(std::move(own[0]));

    spec::ConfigSpecStore store({}, {});
    std::map<std::string, std::function<std::vector<model::Option>(const model::Setting&)>> options;
    for (const auto& mod : mods) {
        options[model::CATEGORY_SETTING_ID + mod.name] = [&](const model::Setting&) {
            return model::categoryOptions(mods, table, {});
        };
    }
    // the menu's own client gives the page's rows as it is shown
    const auto content = [&] {
        return model::categoryPageContent(mods, table);
    };
    store.clientCalls().addClient("ModsConfigFO4VR", test_clients::TestClient{ .options = options, .pages = { { model::CATEGORIES_PAGE_ID, content } } }.calls());

    FullPanel panel;
    panel.setStore(model::Source::ConfigSpec, &store);
    panel.modList().setCategoriesMinMods(0);
    panel.setMods(mods);
    const auto ownPlace = static_cast<std::size_t>(std::ranges::find(panel.mods(), "ModsConfigFO4VR", &model::Mod::name) - panel.mods().begin());
    const auto& ownMod = panel.mods()[ownPlace];
    const auto page = static_cast<std::size_t>(std::ranges::find(ownMod.pages, model::CATEGORIES_PAGE_ID, &model::Page::id) - ownMod.pages.begin());
    panel.select({ .mod = ownPlace, .page = { page } });

    // XDI is given another category, which waits for a Save
    const auto& rows = std::get<model::Group>(ownMod.pages[page].items.back()).items;
    for (const auto& item : rows) {
        if (const auto& row = std::get<model::Setting>(item); row.id == "category.XDI") {
            REQUIRE(store.set(row, std::string("Gameplay")));
        }
    }
    WARN("Saved " << renderToFile(panel, "categories-page", test_panel::POINTER_AWAY));
}

TEST_CASE("FullPanel render: the Panel page of the mod's own config spec on flat: its keys and the pause menu's entry", "[.render]")
{
    auto own = test_own_config_spec::ownConfigSpecs(false);
    REQUIRE(own.size() == 1);
    spec::ConfigSpecStore store({}, {});
    FullPanel panel;
    panel.setStore(model::Source::ConfigSpec, &store);
    panel.setMods(std::move(own));
    const auto& ownMod = panel.mods()[0];
    // the flat Panel page follows VR's, of the same name, which the game hides
    const auto flatPage = std::ranges::find_last(ownMod.pages, "Panel", &model::Page::name);
    REQUIRE_FALSE(flatPage.empty());
    const auto page = static_cast<std::size_t>(flatPage.begin() - ownMod.pages.begin());
    panel.select({ .mod = 0, .page = { page } });
    WARN("Saved " << renderToFile(panel, "own-flat-panel-page", pageRow(5)));
}

TEST_CASE("FullPanel render: Type your own in the list of a row of the Categories page, the name typed, and offered in another row", "[.render]")
{
    auto own = test_own_config_spec::ownConfigSpecs();
    REQUIRE(own.size() == 1);
    const auto table = model::readCategoryTable(R"({ "categories": ["Gameplay"] })");
    REQUIRE(table);
    const auto in = [](const std::string& modName, const std::string& name, const std::string& category = {}) {
        auto mod = modOf(name);
        mod.name = modName;
        mod.category = category;
        return mod;
    };
    std::vector<model::Mod> mods{ in("MyMod", "A mod of no table", "My Own"), in("FallUI", "FallUI - Inventory"), in("Plain", "Plain mod"), in("XDI", "XDI") };
    mods.push_back(std::move(own[0]));

    // the rows offer the names in use, and the ones pending on the page, as the menu's own client does
    for (const auto& [name, typed, enter, other] : std::initializer_list<std::tuple<const char*, const char*, bool, bool>>{ { "categories-typed-entry", nullptr, false, false },
             { "categories-typed-name", "Mods I Like", false, false },
             { "categories-typed-offered", "Mods I Like", true, true } }) {
        spec::ConfigSpecStore store({}, {});
        FullPanel panel;
        const auto options = [&](const model::Setting&) {
            const auto& listed = panel.mods();
            const auto& ownMod = *std::ranges::find(listed, "ModsConfigFO4VR", &model::Mod::name);
            return model::categoryOptions(listed, *table, model::withPendingChoices({}, ownMod, store));
        };
        std::map<std::string, std::function<std::vector<model::Option>(const model::Setting&)>> callbacks;
        for (const auto& mod : mods) {
            callbacks[model::CATEGORY_SETTING_ID + mod.name] = options;
        }
        const auto rows = [&] {
            return model::categoryPageContent(panel.mods(), *table);
        };
        store.clientCalls().addClient("ModsConfigFO4VR", test_clients::TestClient{ .options = callbacks, .pages = { { model::CATEGORIES_PAGE_ID, rows } } }.calls());
        panel.setStore(model::Source::ConfigSpec, &store);
        panel.modList().setCategoriesMinMods(0);
        panel.setMods(mods);
        const auto ownPlace = static_cast<std::size_t>(std::ranges::find(panel.mods(), "ModsConfigFO4VR", &model::Mod::name) - panel.mods().begin());
        const auto& ownMod = panel.mods()[ownPlace];
        const auto page = static_cast<std::size_t>(std::ranges::find(ownMod.pages, model::CATEGORIES_PAGE_ID, &model::Page::id) - ownMod.pages.begin());
        panel.select({ .mod = ownPlace, .page = { page } });

        // the dropdown of the first row, A mod of no table, and Type your own after its four options
        const ImVec2 firstRow(855.0f, 212.0f);
        const ImVec2 entry(855.0f, 480.0f);
        const auto press = [&panel](const ImVec2 at) {
            for (const bool held : { false, false, true, false, false }) {
                test_panel::drawFrame(panel, at, held);
            }
        };
        const auto act = [&] {
            press(firstRow);
            if (!typed) {
                return;
            }
            press(entry);
            ImGui::GetIO().AddInputCharactersUTF8(typed);
            test_panel::drawFrame(panel, POINTER_AWAY);
            if (enter) {
                for (const bool down : { true, false }) {
                    ImGui::GetIO().AddKeyEvent(ImGuiKey_Enter, down);
                    test_panel::drawFrame(panel, POINTER_AWAY);
                }
            }
            if (other) {
                press(ImVec2(firstRow.x, firstRow.y + 2.0f * theme::ROW_PITCH));
            }
        };
        WARN("Saved " << renderToFile(panel, name, typed ? POINTER_AWAY : entry, false, act));
    }
}

TEST_CASE("FullPanel render: the menu in Japanese, Traditional and Simplified Chinese and Korean", "[.render]")
{
    auto& cjk = f4cf::render::internal::CjkFonts::get();
    for (const auto language : { "ja", "cn", "zhhans", "ko" }) {
        common::Texts::get().load("ModsConfigFO4", language, MODS_CONFIG_STRINGS_DIR);
        // the CJK fonts in before the first frame, as a CJK language preloads them
        cjk.requestLoad();
        while (!cjk.ready()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }

        {
            auto panel = testSetPanel();
            WARN("Saved " << renderToFile(panel, std::format("cjk-{}-front-page", language), POINTER_AWAY));
        }
        {
            auto panel = testSetPanel();
            select(panel, "Sim Settlements 2", { "Gameplay" });
            // Help, the third button from the right of the title bar
            const ImVec2 help(test_panel::PANEL_WIDTH - test_panel::CONTENT_START - theme::SPACE_2 * 3.0f - theme::CONTROL_HEIGHT * 2.5f,
                test_panel::CONTENT_START + theme::TITLEBAR_HEIGHT * 0.5f);
            WARN("Saved " << renderToFile(panel, std::format("cjk-{}-help-page", language), POINTER_AWAY, false, [&panel, help] {
                for (const bool pressed : { false, false, true, false }) {
                    test_panel::drawFrame(panel, help, pressed);
                }
            }));
        }

        // the menu's own pages, whose texts are the language's
        const auto mods = test_own_config_spec::ownConfigSpecs();
        const test_files::TempFolder myGames;
        const auto configFolder = myGames.path / "Mods_Config" / "ModsConfigFO4VR";
        std::filesystem::create_directories(configFolder);
        std::filesystem::copy_file(MODS_CONFIG_SHIPPED_CONFIG, configFolder / "ModsConfigFO4VR.toml");
        spec::ConfigSpecStore store({}, myGames.path);
        for (std::size_t page = 0; page <= mods[0].pages.size(); ++page) {
            FullPanel panel;
            panel.setStore(model::Source::ConfigSpec, &store);
            panel.setMods(mods);
            panel.select({ .mod = 0, .page = page == 0 ? std::vector<std::size_t>{} : std::vector<std::size_t>{ page - 1 } });
            WARN("Saved " << renderToFile(panel, std::format("cjk-{}-config-spec-page-{}", language, page), POINTER_AWAY));
        }
    }
    common::Texts::get().load("ModsConfigFO4", "en", MODS_CONFIG_STRINGS_DIR);
}
