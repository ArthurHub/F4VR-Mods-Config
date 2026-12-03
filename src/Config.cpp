#include "Config.h"

#include "core/input/InputBindingParser.h"
#include "vr/vrui/UIManager.h"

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

    /**
     * A key binding's text in the config, as a key binding of the menu writes it (`Ctrl+121`, `274+275+271`): the
     * fallback for a text that is no key binding, with a warning.
     */
    mods_config::model::KeyCombo keyComboValue(const toml::node_view<const toml::node> section, const std::string_view key, const mods_config::model::KeyCombo& fallback)
    {
        const auto text = section[key].value<std::string>();
        if (!text) {
            return fallback;
        }
        auto combo = mods_config::model::keyComboOf(mods_config::model::KeyCodes::VirtualKey, *text);
        if (!combo) {
            logger::warn("{} = \"{}\" {}; using {}", key, *text, combo.error(), mods_config::model::keyComboName(fallback));
            return fallback;
        }
        return *combo;
    }

    // the shipped Back and move, as the TOML has them: a tap is shorter than 0.3 s, and the move takes hold after it
    constexpr input::InputBinding BACK_BINDING{ .hand = input::Hand::Any, .type = input::ActivationType::Tap, .button = vr::k_EButton_Grip };
    constexpr input::InputBinding MOVE_BINDING{ .hand = input::Hand::Any, .type = input::ActivationType::HoldDown, .button = vr::k_EButton_Grip, .duration = 0.3f };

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

        openMenuKey = keyComboValue(config[DEFAULT_SECTION], "sOpenMenuKey", { .modifiers = 0, .held = {}, .key = OPEN_MENU_KEY });
        openMenuPad = keyComboValue(config[DEFAULT_SECTION], "sOpenMenuPad", { .modifiers = 0, .held = { PAD_LS }, .key = PAD_A });

        // a panel has a size and stands in front of the player, whatever the file says
        const auto panel = config[PANEL_SECTION];
        panelScale = (std::max)(panel["fScale"].value_or(6.0f), 1.0f);
        panelDistance = (std::max)(panel["fDistance"].value_or(160.0f), 20.0f);
        panelElevation = panel["fHeight"].value_or(-40.0f);
        panelTilt = panel["fTilt"].value_or(6.0f);
        panelCurve = (std::max)(panel["fCurve"].value_or(1.0f), 0.0f);
        // a panel smaller than this has no room for the tree of the mods beside a page, and for the title bar and the footer
        panelWidth = (std::max)(panel["fPanelWidth"].value_or(30.0f), 16.0f);
        panelHeight = (std::max)(panel["fPanelHeight"].value_or(16.0f), 10.0f);
        // a tree narrower than this cuts most names short; the panel shows a wider one narrower where the page beside it
        // would have less room than its controls take
        treeWidth = (std::max)(panel["fTreeWidth"].value_or(TREE_WIDTH_DEFAULT), 4.0f);
        categoriesMinMods = (std::max)(panel["iCategoriesMinMods"].value_or(20), 0);
        // a window off the screen or larger than it is drawn on it, at its least size and the screen's at most
        const menu::FlatPanelShares flatDefaults;
        flatPanel.width = std::clamp(panel["fScreenWidth"].value_or(flatDefaults.width), 0.2f, 1.0f);
        flatPanel.height = std::clamp(panel["fScreenHeight"].value_or(flatDefaults.height), 0.2f, 1.0f);
        flatPanel.centerX = std::clamp(panel["fScreenX"].value_or(flatDefaults.centerX), 0.0f, 1.0f);
        flatPanel.centerY = std::clamp(panel["fScreenY"].value_or(flatDefaults.centerY), 0.0f, 1.0f);
        flatPanel.textSize = std::clamp(panel["fTextSize"].value_or(flatDefaults.textSize), 0.6f, 1.6f);
        panelBackgroundOpacity = static_cast<std::uint8_t>(std::clamp(panel["iBackgroundOpacity"].value_or(217), 0, 255));

        // the grip of the hand that points, held longer than a tap, which is Back
        moveBinding = getInputBindingValue(config, PANEL_SECTION, "kMoveBinding", MOVE_BINDING);
        moveSmoothing = panel["fMoveSmoothing"].value_or(vrui::WORLD_MOVE_SMOOTH_SECONDS);

        // the offhand thumbstick pressed in and held
        recenterBinding = getInputBindingValue(config,
            PANEL_SECTION,
            "kRecenterBinding",
            input::InputBinding{
                .hand = input::Hand::Offhand,
                .type = input::ActivationType::LongPress,
                .button = vr::k_EButton_SteamVR_Touchpad,
            });

        recenterDistance = panel["fRecenterDistance"].value_or(350.0f);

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
        pointerStyle.scrollSpeed = pointer["fScrollSpeed"].value_or(defaults.scrollSpeed);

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
    void Config::saveFlatPanel(const menu::FlatPanelShares& shares)
    {
        flatPanel.width = shares.width;
        flatPanel.height = shares.height;
        flatPanel.centerX = shares.centerX;
        flatPanel.centerY = shares.centerY;
        saveConfigValues(PANEL_SECTION, { { "fScreenWidth", shares.width }, { "fScreenHeight", shares.height }, { "fScreenX", shares.centerX }, { "fScreenY", shares.centerY } });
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
}
