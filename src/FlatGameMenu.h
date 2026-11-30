#pragma once

#include "GameMenuBase.h"

namespace mods_config
{
    /**
     * The game side of the menu on flat Fallout 4, as GameMenu is in VR: the panel on the screen. It has no panel yet,
     * so the menu does not show; what VR alone has (the wrist buttons, haptics, adjusting in the world, FRIK) does
     * nothing here.
     */
    class FlatGameMenu final : public GameMenuBase
    {
    public:
        void openPanel(menu::PanelHandlers) override
        {}

        void closePanel() override
        {}

        void setPanelShown(bool) override
        {}

        void setMinimizedShown(bool) override
        {}

        void recenterPanel() override
        {}

        void applyPanelLook() override
        {}

        bool backPressed() override
        {
            return false;
        }

        bool isLeftHanded() override
        {
            return false;
        }

        bool isGameMenuTakingInput() override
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
    };
}
