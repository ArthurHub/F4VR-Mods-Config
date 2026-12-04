#pragma once

#include "GameMenuBase.h"

namespace mods_config
{
    /**
     * The game side of the menu on flat Fallout 4, as GameMenu is in VR, beside the panel's window and its badge of
     * GameMenuBase: the keys a hotkey's row picks, the gamepad and its cursor. What VR alone has (haptics, adjusting in
     * the world, FRIK) does nothing here.
     */
    class FlatGameMenu final : public GameMenuBase
    {
    public:
        bool isGameMenuTakingInput() override;
        menu::HotkeyBinding hotkeyBinding() override;
        std::vector<model::HotkeyKey> keyPresses() override;
        std::vector<std::uint32_t> keyReleases() override;
        bool isGamepadConnected() override;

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

    protected:
        void applyInputLook() override;
    };
}
