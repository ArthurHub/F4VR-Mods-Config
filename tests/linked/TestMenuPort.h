#pragma once

#include <chrono>
#include <filesystem>
#include <format>
#include <string>
#include <vector>

#include "menu/MenuPort.h"

// A double of the menu's game side for the menu controller's tests, which records what the controller asks of it.
namespace test_menu_port
{
    using namespace mods_config;
    using Calls = std::vector<std::string>;

    /**
     * A game side that records each call that does something in the game as a line of text, in order, and answers each
     * question with a field the test sets. It keeps the handlers of the panel it was asked to open, so a test can press
     * Restore and Exit on the wrist. Adjust in world is active from its start until it is cancelled or stopped, or the
     * test sets it.
     */
    class RecordingMenuPort final : public menu::MenuPort
    {
    public:
        Calls calls;

        // the answers to the controller's questions
        bool backIsPressed = false;
        bool leftHanded = false;
        bool gameMenuTakingInput = false;
        menu::HotkeyBinding hotkeys;
        std::vector<model::HotkeyKey> pressedKeys;
        std::vector<std::uint32_t> releasedKeys;
        bool gamepadConnected = false;
        bool adjusting = false;
        bool adjustEnds = false;
        bool frikInstalled = false;
        bool frikConfigOpen = false;
        std::chrono::system_clock::time_point time = std::chrono::system_clock::now();

        menu::PanelHandlers handlers;

        void openPanel(menu::PanelHandlers panelHandlers) override
        {
            handlers = std::move(panelHandlers);
            calls.emplace_back("openPanel");
        }

        void closePanel() override
        {
            handlers = {};
            calls.emplace_back("closePanel");
        }

        void setPanelShown(const bool shown) override
        {
            calls.push_back(shown ? "showPanel" : "hidePanel");
        }

        void setMinimizedShown(const bool shown) override
        {
            calls.push_back(shown ? "showMinimized" : "hideMinimized");
        }

        void recenterPanel() override
        {
            calls.emplace_back("recenterPanel");
        }

        void applyPanelLook() override
        {
            calls.emplace_back("applyPanelLook");
        }

        bool backPressed() override
        {
            return std::exchange(backIsPressed, false);
        }

        bool isLeftHanded() override
        {
            return leftHanded;
        }

        bool isGameMenuTakingInput() override
        {
            return gameMenuTakingInput;
        }

        menu::HotkeyBinding hotkeyBinding() override
        {
            return hotkeys;
        }

        std::vector<model::HotkeyKey> keyPresses() override
        {
            return std::exchange(pressedKeys, {});
        }

        std::vector<std::uint32_t> keyReleases() override
        {
            return std::exchange(releasedKeys, {});
        }

        bool isGamepadConnected() override
        {
            return gamepadConnected;
        }

        void playHaptic(const input::HapticPattern&) override
        {
            calls.emplace_back("playHaptic");
        }

        void startAdjust(const model::Setting& setting, model::Store&) override
        {
            adjusting = true;
            calls.push_back("startAdjust " + setting.id);
        }

        bool isAdjusting() const override
        {
            return adjusting;
        }

        bool adjustFrame() override
        {
            if (adjustEnds) {
                adjusting = false;
                calls.emplace_back("adjustDone");
            }
            return adjustEnds;
        }

        void cancelAdjust() override
        {
            adjusting = false;
            calls.emplace_back("cancelAdjust");
        }

        void stopAdjust() override
        {
            if (adjusting) {
                adjusting = false;
                calls.emplace_back("stopAdjust");
            }
        }

        ui::ImageDrawer imageDrawer() override
        {
            return {};
        }

        void dropImageTextures() override
        {
            calls.emplace_back("dropImageTextures");
        }

        void openFile(const std::filesystem::path& file) override
        {
            calls.push_back("openFile " + file.string());
        }

        void showInFolder(const std::filesystem::path& file) override
        {
            calls.push_back("showInFolder " + file.string());
        }

        bool isFrikInstalled() override
        {
            return frikInstalled;
        }

        bool isFrikConfigOpen() override
        {
            return frikConfigOpen;
        }

        void openFrikConfig() override
        {
            calls.emplace_back("openFrikConfig");
        }

        void saveDeveloper(const ui::DeveloperView& view) override
        {
            calls.push_back(std::string("saveDeveloper ") + (view.folded ? "folded" : "open"));
        }

        void saveHelpOpened() override
        {
            calls.emplace_back("saveHelpOpened");
        }

        void saveMcmHotkeysBoundOnly(const bool on) override
        {
            calls.push_back(std::string("saveMcmHotkeysBoundOnly ") + (on ? "on" : "off"));
        }

        void saveRecentMods(const std::vector<model::RecentMod>& recent) override
        {
            std::string text = "saveRecentMods";
            for (const auto& mod : recent) {
                text += " " + mod.modName;
                for (const auto& page : mod.pages) {
                    text += "/" + page;
                }
            }
            calls.push_back(std::move(text));
        }

        void saveTreeWidth(const float units) override
        {
            calls.push_back(std::format("saveTreeWidth {:.2f}", units));
        }

        void savePanelSize(const float width, const float height) override
        {
            calls.push_back(std::format("savePanelSize {:.2f} {:.2f}", width, height));
        }

        void saveFlatPanel(const menu::FlatPanelShares& shares) override
        {
            calls.push_back(std::format("saveFlatPanel {:.3f} {:.3f} {:.3f} {:.3f}", shares.width, shares.height, shares.centerX, shares.centerY));
        }

        std::chrono::system_clock::time_point now() override
        {
            return time;
        }

        /**
         * The calls recorded since the last take, which are cleared.
         */
        Calls take()
        {
            return std::exchange(calls, {});
        }
    };
}
