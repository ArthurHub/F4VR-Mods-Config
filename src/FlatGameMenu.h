#pragma once

#include <functional>
#include <memory>

#include "GameMenuBase.h"
#include "core/imgui/ImGuiCanvas.h"

namespace mods_config
{
    /**
     * The game side of the menu on flat Fallout 4, as GameMenu is in VR: the panel a window on the screen, moved and resized
     * with the mouse, its text at a scale of the screen's height, the mouse and keys through the framework, Esc for Back, and a badge
     * at the top right while the panel is minimized. What VR alone has (the wrist buttons, haptics, adjusting in the
     * world, FRIK) does nothing here.
     */
    class FlatGameMenu final : public GameMenuBase
    {
    public:
        void openPanel(menu::PanelHandlers handlers) override;
        void closePanel() override;
        void setPanelShown(bool shown) override;
        void setMinimizedShown(bool shown) override;
        void applyPanelLook() override;
        bool backPressed() override;
        bool isGameMenuTakingInput() override;
        menu::HotkeyBinding hotkeyBinding() override;
        std::vector<model::HotkeyKey> keyPresses() override;
        std::vector<std::uint32_t> keyReleases() override;
        bool isGamepadConnected() override;

        void recenterPanel() override
        {}

        bool isLeftHanded() override
        {
            return false;
        }

        void playHaptic(const input::HapticPattern&) override
        {}

        void startAdjust(const model::Setting&, model::Store&) override
        {}

        bool isAdjusting() const override
        {
            return false;
        }

        bool adjustFrame() override
        {
            return false;
        }

        void cancelAdjust() override
        {}

        void stopAdjust() override
        {}

        bool isFrikInstalled() override
        {
            return false;
        }

        bool isFrikConfigOpen() override
        {
            return false;
        }

        void openFrikConfig() override
        {}

    private:
        bool placePanel(imgui::CanvasPlacement& out);
        bool placeBadge(imgui::CanvasPlacement& out);

        std::unique_ptr<imgui::Canvas> _panel;
        std::unique_ptr<imgui::Canvas> _badge;

        // the scale the panel is drawn at this frame, which the badge is drawn at too
        float _scale = 1.0f;

        bool _badgeShown = false;

        // whether a row waits for a key, which a press of B picks rather than goes Back
        std::function<bool()> _waitingForKey;
    };
}
