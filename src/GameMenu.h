#pragma once

#include <memory>

#include "AdjustInWorld.h"
#include "GameMenuBase.h"

namespace mods_config
{
    /**
     * The game side of the config menu in VR, which its controller asks through its port, beside the panel in the world
     * and its wrist buttons of GameMenuBase: the pointer, Adjust in world, the controllers and FRIK.
     */
    class GameMenu final : public GameMenuBase
    {
    public:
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

    protected:
        void applyInputLook() override;

    private:
        static input::Hand pointingHand();

        // the tuning of a transform in the world, with the panel minimized
        AdjustInWorld _adjust;
    };
}
