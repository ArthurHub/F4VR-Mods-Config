#include "Config.h"

#include <sstream>

#include "core/input/InputBindingParser.h"
#include "model/Categories.h"

using namespace common;

namespace
{
    // the main section, which both games' builds read, as they ship one config
    const char* DEFAULT_SECTION = "Main";
    const char* PANEL_SECTION = "Panel";
    const char* POINTER_SECTION = "Pointer";
    const char* DEVELOPER_SECTION = "Developer";
    const char* GAMEPAD_SECTION = "Gamepad";

    // the open keys the config ships: Home, as F10 is often a shader injector's, and A while the left stick is pressed in,
    // which no control of the game is
    constexpr std::uint32_t OPEN_MENU_KEY = 0x24;
    constexpr std::uint32_t PAD_LS = 272;
    constexpr std::uint32_t PAD_A = 276;

    // the shipped Back, as the TOML has it: a tap is shorter than 0.3 s, and the framework's move takes hold after it
    constexpr input::InputBinding BACK_BINDING{ .hand = input::Hand::Any, .type = input::ActivationType::Tap, .button = vr::k_EButton_Grip };

    /**
     * The menu's panel where the config has no key: the framework's, in a larger layout, 30 by 16 units. A panel smaller
     * than 16 by 10 has no room for the tree of the mods beside a page, and for the title bar and the footer; one larger
     * than 55 by 35 is more than the eyes take in at its distance. Walking away from it minimizes it.
     */
    f4cf::imgui::PanelSettings panelDefaults()
    {
        f4cf::imgui::PanelSettings defaults;
        defaults.width = mods_config::PANEL_WIDTH_DEFAULT;
        defaults.height = mods_config::PANEL_HEIGHT_DEFAULT;
        defaults.minWidth = 16.0f;
        defaults.minHeight = 10.0f;
        defaults.maxWidth = 55.0f;
        defaults.maxHeight = 35.0f;
        // a menu left behind waits on the wrist with its session, and Restore puts it in front of the player
        defaults.walkAway = f4cf::imgui::PanelWalkAway::Minimize;
        return defaults;
    }

    // which config specs the Developer section lists, by the text the config has for each
    constexpr std::array<std::pair<std::string_view, mods_config::ui::ShowConfigSpecs>, 3> SHOW_CONFIG_SPECS{ {
        { "attention", mods_config::ui::ShowConfigSpecs::NeedingAttention },
        { "all", mods_config::ui::ShowConfigSpecs::All },
        { "one", mods_config::ui::ShowConfigSpecs::OnlyOne },
    } };
}

namespace mods_config
{
    void Config::loadConfigInternal(const toml::table& config)
    {
        // both thumbsticks pressed in and held, the gesture FRIK uses for its own config
        openMenuBinding = getInputBindingValue(config,
            DEFAULT_SECTION,
            "kOpenMenuBinding",
            input::InputBinding{
                .hand = input::Hand::Primary,
                .type = input::ActivationType::LongPress,
                .button = vr::k_EButton_SteamVR_Touchpad,
                .modifier = input::InputModifier{ vr::k_EButton_SteamVR_Touchpad, input::Hand::Offhand },
                .duration = 1.0f,
            });

        // a tap of the grip of the hand that points: a press held longer moves the panel
        backBinding = getInputBindingValue(config, DEFAULT_SECTION, "kBackBinding", BACK_BINDING);

        highlightHelp = config[DEFAULT_SECTION]["bHighlightHelp"].value_or(true);
        mcmHotkeysBoundOnly = config[DEFAULT_SECTION]["bMcmHotkeysBoundOnly"].value_or(false);
        language = config[DEFAULT_SECTION]["sLanguage"].value_or(""s);

        // an entry that is not an array of names, the mod's first, is left out
        recentMods.clear();
        if (const auto* recent = config[DEFAULT_SECTION]["aRecentMods"].as_array()) {
            for (const auto& entry : *recent) {
                const auto* names = entry.as_array();
                if (!names || names->empty() || !names->is_homogeneous(toml::node_type::string)) {
                    continue;
                }
                model::RecentMod mod{ .modName = names->front().as_string()->get(), .pages = {} };
                for (std::size_t at = 1; at < names->size(); ++at) {
                    mod.pages.push_back(names->get(at)->as_string()->get());
                }
                recentMods.push_back(std::move(mod));
            }
        }

        openMenuKey = getKeyComboValue(config, DEFAULT_SECTION, "sOpenMenuKey", { .modifiers = 0, .held = {}, .key = OPEN_MENU_KEY });
        openMenuPad = getKeyComboValue(config, DEFAULT_SECTION, "sOpenMenuPad", { .modifiers = 0, .held = { PAD_LS }, .key = PAD_A });
        minimizeMenuKey = getKeyComboValue(config, DEFAULT_SECTION, "sMinimizeMenuKey", { .modifiers = input::MODIFIER_SHIFT, .held = {}, .key = OPEN_MENU_KEY });
        pauseMenuEntry = config[DEFAULT_SECTION]["bPauseMenuEntry"].value_or(true);

        // a panel has a size and stands in front of the player, and its window is on the screen, whatever the file says
        panel = imgui::readPanelSettings(config, panelDefaults());
        panel.backBinding = backBinding;
        const auto panelSection = config[PANEL_SECTION];
        // a tree narrower than this cuts most names short; the panel shows a wider one narrower where the page beside it
        // would have less room than its controls take
        treeWidth = (std::max)(panelSection["fTreeWidth"].value_or(TREE_WIDTH_DEFAULT), 4.0f);
        categoriesMinMods = (std::max)(panelSection["iCategoriesMinMods"].value_or(model::CATEGORIES_MIN_MODS_DEFAULT), 0);
        panelBackgroundOpacity = static_cast<std::uint8_t>(std::clamp(panelSection["iBackgroundOpacity"].value_or(BACKGROUND_OPACITY_DEFAULT), 0, 255));

        // a key that is missing keeps the framework's default look
        const imgui::PointerStyle defaults;
        const auto pointer = config[POINTER_SECTION];
        pointerStyle.rayOffset = getTransformValue(config, POINTER_SECTION, "tRayOffset", defaults.rayOffset);
        pointerStyle.rayColor = getColorValue(config, POINTER_SECTION, "cRayColor", defaults.rayColor);
        pointerStyle.rayWidth = pointer["fRayWidth"].value_or(defaults.rayWidth);
        pointerStyle.rayMaxLength = pointer["fRayMaxLength"].value_or(defaults.rayMaxLength);
        pointerStyle.rayFade = pointer["fRayFade"].value_or(defaults.rayFade);
        pointerStyle.markColor = getColorValue(config, POINTER_SECTION, "cMarkColor", defaults.markColor);
        pointerStyle.markSize = pointer["fMarkSize"].value_or(defaults.markSize);
        pointerStyle.markBorderColor = getColorValue(config, POINTER_SECTION, "cMarkBorderColor", defaults.markBorderColor);
        pointerStyle.markBorderWidth = pointer["fMarkBorderWidth"].value_or(defaults.markBorderWidth);
        pointerStyle.scrollSpeed = pointer["fScrollSpeed"].value_or(SCROLL_SPEED_DEFAULT);

        const auto gamepad = config[GAMEPAD_SECTION];
        gamepadCursorSpeed = (std::max)(gamepad["fCursorSpeed"].value_or(0.8f), 0.0f);
        gamepadScrollSpeed = (std::max)(gamepad["fScrollSpeed"].value_or(50.0f), 0.0f);

        // "none" is no pulse, and so is a word that is not a pattern
        pressHaptic = input::parseHapticPattern(pointer["sPressHaptic"].value_or("Tick"sv));

        // a word that is not one of the filter's lists the config specs that need attention
        const auto developerSection = config[DEVELOPER_SECTION];
        developer.enabled = developerSection["bDeveloperTools"].value_or(false);
        const auto show =
            std::ranges::find(SHOW_CONFIG_SPECS, developerSection["sShowConfigSpecs"].value_or("attention"sv), &std::pair<std::string_view, ui::ShowConfigSpecs>::first);
        developer.show = show != SHOW_CONFIG_SPECS.end() ? show->second : ui::ShowConfigSpecs::NeedingAttention;
        developer.configSpec = developerSection["sConfigSpec"].value_or(""s);
        developer.folded = developerSection["bFolded"].value_or(false);

        // last, so the menu gives its panel the values when all of them are read
        panelChanged = true;
    }

    /**
     * Moves the keys of VR's main section, `[ModsConfigFO4VR]` up to version 1, to `[Main]`, which both games read from
     * version 2. Flat Fallout 4 had no release before version 2, so a flat file has nothing to move.
     */
    void Config::updateConfigToLatestVersionCustom(const int currentVersion, const int /*latestVersion*/, const toml::table& old, common::TomlEditor& latest) const
    {
        if (currentVersion >= 2) {
            return;
        }
        const auto* oldMain = old["ModsConfigFO4VR"].as_table();
        if (!oldMain) {
            return;
        }
        for (const auto key : { "kOpenMenuBinding", "kBackBinding", "bHighlightHelp" }) {
            if (const auto* value = oldMain->get(key)) {
                logger::info("Migrating ModsConfigFO4VR.{} to {}.{}", key, DEFAULT_SECTION, key);
                latest.set({ DEFAULT_SECTION, key }, *value);
            }
        }
    }

    /**
     * Keeps the Developer section's filter and its fold, as a press on the menu's front page changed them, and
     * writes them to the file at once: the front page has no Save.
     */
    void Config::saveDeveloper(const ui::DeveloperView& view)
    {
        developer = view;
        const auto show = std::ranges::find(SHOW_CONFIG_SPECS, view.show, &std::pair<std::string_view, ui::ShowConfigSpecs>::second);
        saveConfigValues(DEVELOPER_SECTION, { { "sShowConfigSpecs", std::string(show->first) }, { "bFolded", view.folded } });
    }

    /**
     * Keeps the flat panel's window as a drag of it left it, its size and its center, and writes them to the file at
     * once: a drag has no Save. The text size stays.
     */
    void Config::saveFlatPanel(const imgui::FlatPanelShares& shares)
    {
        panel.window.width = shares.width;
        panel.window.height = shares.height;
        panel.window.centerX = shares.centerX;
        panel.window.centerY = shares.centerY;
        imgui::savePanelWindow(*this, shares);
    }

    /**
     * Keeps the VR panel's size as a drag of its corner left it, in its units, and writes it to the file at once: a drag
     * has no Save.
     */
    void Config::savePanelSize(const float width, const float height)
    {
        panel.width = width;
        panel.height = height;
        saveConfigValues(PANEL_SECTION, { { "fPanelWidth", width }, { "fPanelHeight", height } });
    }

    /**
     * Sets what the VR Panel page's Reset size and place resets to the defaults, without writing them: the panel's
     * scale, distance, height, background opacity and size, the thumbstick's scroll speed and the tree's width. The
     * panel takes them at the next frame update.
     */
    void Config::resetVrPanel()
    {
        const auto defaults = panelDefaults();
        panel.scale = defaults.scale;
        panel.distance = defaults.distance;
        panel.elevation = defaults.elevation;
        panel.width = defaults.width;
        panel.height = defaults.height;
        panelBackgroundOpacity = static_cast<std::uint8_t>(BACKGROUND_OPACITY_DEFAULT);
        pointerStyle.scrollSpeed = SCROLL_SPEED_DEFAULT;
        treeWidth = TREE_WIDTH_DEFAULT;
        panelChanged = true;
    }

    /**
     * Keeps the tree's width, in the panel's units, as a drag of the gap beside it left it, and writes it to the file at
     * once, rounded to two decimal places: a drag has no Save.
     */
    void Config::saveTreeWidth(const float units)
    {
        treeWidth = std::round(units * 100.0f) / 100.0f;
        saveConfigValue(PANEL_SECTION, "fTreeWidth", treeWidth);
    }

    /**
     * Turns off the highlight of Help, as the player first opened the Help page, and writes it to the file at once:
     * nothing else saves it.
     */
    void Config::saveHelpOpened()
    {
        highlightHelp = false;
        saveConfigValue(DEFAULT_SECTION, "bHighlightHelp", false);
    }

    /**
     * Keeps whether MCM Hotkeys shows only the hotkeys that have a key, as its switch was pressed, and writes it to the
     * file at once: the switch has no Save.
     */
    void Config::saveMcmHotkeysBoundOnly(const bool on)
    {
        mcmHotkeysBoundOnly = on;
        saveConfigValue(DEFAULT_SECTION, "bMcmHotkeysBoundOnly", on);
    }

    /**
     * Keeps the mods the player opened last, as the panel remembers them, and writes them to the file at once, as an
     * array of each mod's `modName` followed by the names of the pages to the page it was left on.
     */
    void Config::saveRecentMods(const std::vector<model::RecentMod>& recent)
    {
        recentMods = recent;
        toml::array list;
        for (const auto& mod : recent) {
            toml::array names;
            names.push_back(mod.modName);
            for (const auto& page : mod.pages) {
                names.push_back(page);
            }
            list.push_back(std::move(names));
        }
        std::ostringstream text;
        text << toml::toml_formatter(list, toml::toml_formatter::default_flags & ~toml::format_flags::indentation);
        saveConfigValue(DEFAULT_SECTION, "aRecentMods", text.str());
    }
}
