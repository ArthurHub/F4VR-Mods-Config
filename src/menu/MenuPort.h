#pragma once

#include <chrono>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "core/imgui/FlatPlacement.h"
#include "core/input/HapticPatterns.h"
#include "model/ConfigDefinition.h"
#include "model/RecentMods.h"
#include "model/Store.h"
#include "spec/ConfigSpecLoader.h"
#include "ui/Developer.h"
#include "ui/PageImages.h"

namespace mods_config::menu
{
    // the panel's window on flat as shares of the screen, as the framework's panel keeps it
    using f4cf::imgui::FlatPanelShares;

    /**
     * Where the menu controller reads and writes, and the checks of the plugins a config spec asks about: the game's
     * folders in the mod, and a test's own folders in a test.
     */
    struct MenuSetup
    {
        // MCM's folder of the MCM mods' configs and settings, `Data\MCM`
        std::filesystem::path mcm;

        // the roots a config spec's files are kept under: the game's Data folder, and its folder of `My Games`
        std::filesystem::path data;
        std::filesystem::path myGames;

        // the installed config specs' folders, `Data\ModsConfigFO4\Config`, and the folder of their live copies
        std::filesystem::path configSpecs;
        std::filesystem::path liveCopies;

        // the categories the player gave mods, which the mod's own config spec writes
        std::filesystem::path categories;

        spec::PluginChecks plugins;

        // the tree lists MCM Hotkeys, every MCM mod's hotkeys on one page: on flat alone, as VR binds none
        bool mcmHotkeys = false;
    };

    /**
     * What the game does for the panel while it is shown: draw its content, the presses of Restore and Exit on the wrist
     * in VR, and the content of the badge that stands in for the minimized panel on flat. Each is called while the game
     * builds a frame or iterates its UI elements, so it only draws or asks.
     */
    struct PanelHandlers
    {
        std::function<void()> draw;
        std::function<void()> restorePressed;
        std::function<void()> exitPressed;
        std::function<void()> drawMinimized;

        // in VR, the player walked away from the panel, which minimizes the menu
        std::function<void()> minimizePressed;

        // a hotkey's row waits for a key, which a press of a mouse button picks: no drag of the flat window or of the VR
        // panel's corner starts
        std::function<bool()> waitingForKey;

        // on flat, a drag of the window left it where these shares of the screen have it
        std::function<void(const FlatPanelShares& shares)> windowChanged;

        // in VR, a drag of the panel's bottom right corner left it at this size, in the panel's units
        std::function<void(float width, float height)> panelResized;
    };

    /**
     * Whether a hotkey's key can be picked now, and why not, for the help line of its row, where it can be at another
     * time: never in VR, with no reason, as MCM runs no hotkey for a button of a controller.
     */
    struct HotkeyBinding
    {
        bool bindable = false;
        std::string why;
    };

    /**
     * The game side of the menu, which the menu controller asks of everything that is not game-free: the panel in the
     * world and the wrist buttons, the controllers and their haptics, Adjust in world, the textures of images, the
     * desktop's shell, FRIK, the writes of the mod's config, and the clock. The mod's adapter does it in the game, and a
     * test's records it.
     */
    class MenuPort
    {
    public:
        virtual ~MenuPort() = default;

        // the panel in front of the player, with the wrist buttons hidden, and the panel's look from the config
        virtual void openPanel(PanelHandlers handlers) = 0;

        // takes the panel and the wrist buttons out of the world, and gives back the textures of their images
        virtual void closePanel() = 0;

        // shows the panel again, in front of the player, or hides it
        virtual void setPanelShown(bool shown) = 0;

        // what stands in for the minimized panel: the wrist buttons in VR, the badge on flat
        virtual void setMinimizedShown(bool shown) = 0;
        virtual void recenterPanel() = 0;

        // gives the panel in the world what the config has for its look, its size and place, and its move
        virtual void applyPanelLook() = 0;

        // a short press of Back in this frame, on the hand that points at the panel
        virtual bool backPressed() = 0;

        virtual bool isLeftHanded() = 0;
        virtual bool isGameMenuTakingInput() = 0;

        virtual HotkeyBinding hotkeyBinding() = 0;

        // the keys and mouse buttons pressed in this frame, with the Shift, Ctrl and Alt held: none in VR
        virtual std::vector<model::HotkeyKey> keyPresses() = 0;

        // the keys and buttons let go of in this frame: none in VR
        virtual std::vector<std::uint32_t> keyReleases() = 0;

        // a gamepad is connected to the game: none in VR, where a key binding is read-only
        virtual bool isGamepadConnected() = 0;

        // plays a pattern on the hand that points at the panel
        virtual void playHaptic(const input::HapticPattern& pattern) = 0;

        // Adjust in world, which tunes a transform of the shown mod in its store: started, and ended by Done when
        // a frame of it returns true, or by Cancel, which gives the value back, or stopped as the menu closes
        virtual void startAdjust(const model::Setting& setting, model::Store& store) = 0;
        virtual bool isAdjusting() const = 0;
        virtual bool adjustFrame() = 0;
        virtual void cancelAdjust() = 0;
        virtual void stopAdjust() = 0;

        // what the panel draws its images and icons with, and the textures of the pixels of mods that are replaced
        virtual ui::ImageDrawer imageDrawer() = 0;
        virtual void dropImageTextures() = 0;

        // opens a file in the desktop's editor for its type, or its folder in Explorer, with the file selected
        virtual void openFile(const std::filesystem::path& file) = 0;
        virtual void showInFolder(const std::filesystem::path& file) = 0;

        virtual bool isFrikInstalled() = 0;
        virtual bool isFrikConfigOpen() = 0;
        virtual void openFrikConfig() = 0;

        // writes what the front page and the panel changed to the mod's config, at once
        virtual void saveDeveloper(const ui::DeveloperView& view) = 0;
        virtual void saveHelpOpened() = 0;
        virtual void saveMcmHotkeysBoundOnly(bool on) = 0;
        virtual void saveRecentMods(const std::vector<model::RecentMod>& recent) = 0;
        virtual void saveTreeWidth(float units) = 0;
        virtual void saveFlatPanel(const FlatPanelShares& shares) = 0;
        virtual void savePanelSize(float width, float height) = 0;

        virtual std::chrono::system_clock::time_point now() = 0;
    };
}
