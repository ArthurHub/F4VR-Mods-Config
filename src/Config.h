#pragma once

#include <atomic>
#include <optional>

#include "Resources.h"
#include "core/common/CommonUtils.h"
#include "core/config/ConfigBase.h"
#include "core/input/HapticPatterns.h"
#include "menu/FlatPlacement.h"
#include "model/Keys.h"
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

        // Help in the menu's title bar stands out, until the player first opens the Help page
        bool highlightHelp = false;

        // The size of the menu's panel, with its text and its rows, and where it is put in front of the player:
        // how far, how much above the eyes, and tilted back by how many degrees. The distance and the elevation
        // are in game units.
        float panelScale = 0.0f;
        float panelDistance = 0.0f;
        float panelElevation = 0.0f;
        float panelTilt = 0.0f;

        // How much the panel curves toward the player, as its radius over its distance: at 1 its sides are as far from
        // the player as its middle, higher is flatter, and 0 is flat.
        float panelCurve = 0.0f;

        // The room on the panel for its rows, in the panel's own units, which the scale makes larger: a larger
        // panel shows more of a page, with its text at the same size.
        float panelWidth = 0.0f;
        float panelHeight = 0.0f;

        // The width of the tree of the mods on the left of the panel, in the panel's own units: the page beside
        // it has the rest of the panel's width. A panel too narrow for it shows it narrower. On flat a drag writes it.
        float treeWidth = 0.0f;

        // From how many mods the tree is grouped by category: 0 groups any list.
        int categoriesMinMods = 0;

        // Flat: the panel's window, its size and its center as shares of the screen, which a drag of it writes, and its
        // text size, 1 for VR's
        menu::FlatPanelShares flatPanel;

        // How much the panel's background hides the world behind it: 0 for none of it, 255 for all.
        std::uint8_t panelBackgroundOpacity = 0;

        // Set when the values are loaded, also when the file changes while the game runs or a session override sets a
        // value, which can be on another thread than the menu's. The menu clears it when it gives its panel the values again.
        std::atomic<bool> panelChanged = false;

        // Moves the menu's panel, from when it fires with the pointer on the panel until its button is released, on
        // the hand that points
        input::InputBinding moveBinding;

        // How smoothly the panel follows the hand that moves it: the time it takes to catch up, in seconds,
        // which steadies the hand's shake. 0 for no smoothing.
        float moveSmoothing = 0.0f;

        // Puts the menu's panel in front of the player again
        input::InputBinding recenterBinding;

        // The panel is also put in front of the player again when they are further than this from it, in game
        // units. 0 for never. It is read when the menu opens.
        float recenterDistance = 0.0f;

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
        void saveFlatPanel(const menu::FlatPanelShares& shares);
        void saveTreeWidth(float units);
        void saveHelpOpened();

    protected:
        virtual void loadConfigInternal(const toml::table& config) override;
        virtual void updateConfigToLatestVersionCustom(int currentVersion, int latestVersion, const toml::table& old, common::TomlEditor& latest) const override;
    };

    // the tree's width in the panel's units as the config ships it
    inline constexpr float TREE_WIDTH_DEFAULT = 8.0f;

    // Global singleton for easy access
    inline Config g_config;
}
