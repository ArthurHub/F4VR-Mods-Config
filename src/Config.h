#pragma once

#include <atomic>
#include <optional>

#include "Resources.h"
#include "core/common/CommonUtils.h"
#include "core/config/ConfigBase.h"
#include "core/imgui/PanelSurface.h"
#include "core/input/HapticPatterns.h"
#include "model/Keys.h"
#include "model/RecentMods.h"
#include "ui/Developer.h"
#include "vr/imgui/ImGuiPointer.h"
#include "vr/input/VRControllersManager.h"

namespace mods_config
{
    class Config : public ConfigBase
    {
    public:
        explicit Config()
            : ConfigBase(Version::PROJECT, IDR_CONFIG)
        {}

        // Opens and closes the config menu
        input::InputBinding openMenuBinding;

        // Back, on the hand that points at the menu's panel, where the binding is on that hand
        input::InputBinding backBinding;

        // Flat: the key that opens and closes the config menu, with the Shift, Ctrl and Alt held with it, and the
        // gamepad's button or chord that does, by F4SE's codes (Home is 0x24). A key of 0 is none.
        model::KeyCombo openMenuKey;
        model::KeyCombo openMenuPad;

        // Flat: the key that minimizes the open config menu and restores a minimized one, Shift-Home by default
        model::KeyCombo minimizeMenuKey;

        // The menu's entry in the pause menu's Settings, read as the game starts
        bool pauseMenuEntry = true;

        // Help in the menu's title bar stands out, until the player first opens the Help page
        bool highlightHelp = false;

        // Flat: MCM Hotkeys shows only the hotkeys that have a key, as MCM's own Hotkey Manager does
        bool mcmHotkeysBoundOnly = false;

        // The language of the panel's own texts, as its translation files name it (`de`), or empty for the game's
        std::string language;

        // The mods the player opened last, newest first, each at the page it was left on, which the menu's front page
        // lists under Recent: the menu writes them
        std::vector<model::RecentMod> recentMods;

        // The menu's panel, from the framework's [Panel] keys over the menu's defaults: the room for its rows, in the
        // panel's own units, which the scale makes larger, so a larger panel shows more of a page with its text at the
        // same size; where it is put in front of the player, how it curves and how it is moved and put in front of them
        // again; its window on flat, which a drag of it writes; and Back, the key of [Main].
        imgui::PanelSettings panel;

        // The width of the tree of the mods on the left of the panel, in the panel's own units: the page beside
        // it has the rest of the panel's width. A panel too narrow for it shows it narrower. On flat a drag writes it.
        float treeWidth = 0.0f;

        // From how many mods the tree is grouped by category: 0 groups any list.
        int categoriesMinMods = 0;

        // How much the panel's background hides the world behind it: 0 for none of it, 255 for all.
        std::uint8_t panelBackgroundOpacity = 0;

        // Set when the values are loaded, also when the file changes while the game runs or a session override sets a
        // value, which can be on another thread than the menu's. The menu clears it when it gives its panel the values again.
        std::atomic<bool> panelChanged = false;

        // The pointer of the menu: where the ray is on the hand, how the ray and the mark on the menu look,
        // and how fast the thumbstick scrolls
        imgui::PointerStyle pointerStyle;

        // Flat: how fast the gamepad's right stick moves the cursor, in the screen's heights a second, and its left stick
        // scrolls, in lines of text a second, each at a full push. 0 for none.
        float gamepadCursorSpeed = 0.0f;
        float gamepadScrollSpeed = 0.0f;

        // The pulse the hand that points gets as its press does something in the menu. Nothing for no pulse.
        std::optional<input::HapticPattern> pressHaptic;

        // The Developer tools, for a config spec's author: whether they are on, which config specs the menu's front page
        // lists, the one it lists alone, and whether its section is folded
        ui::DeveloperView developer;

        void saveDeveloper(const ui::DeveloperView& view);
        void saveFlatPanel(const imgui::FlatPanelShares& shares);
        void savePanelSize(float width, float height);
        void resetVrPanel();
        void saveTreeWidth(float units);
        void saveHelpOpened();
        void saveMcmHotkeysBoundOnly(bool on);
        void saveRecentMods(const std::vector<model::RecentMod>& recent);

    protected:
        virtual void loadConfigInternal(const toml::table& config) override;
        virtual void updateConfigToLatestVersionCustom(int currentVersion, int latestVersion, const toml::table& old, common::TomlEditor& latest) const override;
    };

    // the tree's width in the panel's units as the config ships it
    inline constexpr float TREE_WIDTH_DEFAULT = 8.0f;

    // the VR panel's size where the config has none, in its units, which Reset size and place sets
    inline constexpr float PANEL_WIDTH_DEFAULT = 30.0f;
    inline constexpr float PANEL_HEIGHT_DEFAULT = 16.0f;

    // the background's opacity and the thumbstick's scroll speed where the config has none, as the shipped config has them
    inline constexpr int BACKGROUND_OPACITY_DEFAULT = 225;
    inline constexpr float SCROLL_SPEED_DEFAULT = 50.0f;

    // Global singleton for easy access
    inline Config g_config;
}
