#include "GameMenu.h"

#include "Config.h"
#include "api/FRIKApi.h"
#include "core/game/GameUtils.h"
#include "vr/imgui/ImGuiPointer.h"
#include "vr/input/VRControllersHaptic.h"

namespace mods_config
{
    /**
     * Gives the ray the config's look.
     */
    void GameMenu::applyInputLook()
    {
        imgui::pointer().setStyle(g_config.pointerStyle);
    }

    bool GameMenu::isLeftHanded()
    {
        return RE::VRSettings::IsLeftHandedMode();
    }

    bool GameMenu::isGameMenuTakingInput()
    {
        return game::isGameMenuTakingInput();
    }

    void GameMenu::playHaptic(const input::HapticPattern& pattern)
    {
        input::haptics().trigger(pointingHand(), pattern);
    }

    void GameMenu::startAdjust(const model::Setting& setting, model::Store& store)
    {
        _adjust.start(setting, store);
    }

    bool GameMenu::isAdjusting() const
    {
        return _adjust.isActive();
    }

    bool GameMenu::adjustFrame()
    {
        return _adjust.onFrameUpdate();
    }

    void GameMenu::cancelAdjust()
    {
        _adjust.cancel();
    }

    void GameMenu::stopAdjust()
    {
        _adjust.stop();
    }

    bool GameMenu::isFrikInstalled()
    {
        return frik::api::FRIKApi::inst != nullptr;
    }

    bool GameMenu::isFrikConfigOpen()
    {
        return frik::api::FRIKApi::inst->isConfigOpen();
    }

    /**
     * Open FRIK's main config through the Papyrus function its holotape calls: FRIK's API has no call
     * for it. The function takes no arguments.
     */
    void GameMenu::openFrikConfig()
    {
        logger::info("Open FRIK main config");
        game::callPapyrusGlobalFunction("FRIK:FRIK", "OpenMainConfigurationMode");
    }

    /**
     * The hand that points at the panel, which gets the pulse of its press and plays the pattern a haptic's press plays.
     */
    input::Hand GameMenu::pointingHand()
    {
        return imgui::pointer().state().primaryHand ? input::Hand::Primary : input::Hand::Offhand;
    }
}
