#pragma once

#include <memory>

#include "AdjustInWorld.h"
#include "GameMenuBase.h"
#include "vr/imgui/UIImGuiPanel.h"
#include "vr/vrui/UIContainer.h"

namespace mods_config
{
    /**
     * The game side of the config menu in VR, which its controller asks through its port: one ImGui panel that is put in
     * front of the player and stays in the world, where the player can move it, a row of buttons on the offhand that
     * shows while the panel is minimized, Adjust in world, the controllers and FRIK.
     */
    class GameMenu final : public GameMenuBase
    {
    public:
        void openPanel(menu::PanelHandlers handlers) override;
        void closePanel() override;
        void setPanelShown(bool shown) override;
        void setMinimizedShown(bool shown) override;
        void recenterPanel() override;
        void applyPanelLook() override;
        bool backPressed() override;
        bool isLeftHanded() override;
        bool isGameMenuTakingInput() override;

        // MCM runs no hotkey for a button of a controller
        menu::HotkeyBinding hotkeyBinding() override
        {
            return {};
        }

        std::vector<model::HotkeyKey> keyPresses() override
        {
            return {};
        }

        std::vector<std::uint32_t> keyReleases() override
        {
            return {};
        }

        bool isGamepadConnected() override
        {
            return false;
        }

        void playHaptic(const input::HapticPattern& pattern) override;
        void startAdjust(const model::Setting& setting, model::Store& store) override;
        bool isAdjusting() const override;
        bool adjustFrame() override;
        void cancelAdjust() override;
        void stopAdjust() override;
        bool isFrikInstalled() override;
        bool isFrikConfigOpen() override;
        void openFrikConfig() override;

    private:
        void createWristButtons(std::function<void()> restorePressed, std::function<void()> exitPressed);
        static input::Hand pointingHand();

        std::shared_ptr<imgui::UIImGuiPanel> _panel;
        std::shared_ptr<vrui::UIContainer> _wristButtons;

        // the tuning of a transform in the world, with the panel minimized
        AdjustInWorld _adjust;
    };
}
