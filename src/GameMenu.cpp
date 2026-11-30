#include "GameMenu.h"

#include "Config.h"
#include "Theme.h"
#include "api/FRIKApi.h"
#include "core/common/MatrixUtils.h"
#include "core/game/GameUtils.h"
#include "ui/Drawing.h"
#include "vr/imgui/ImGuiKeyboard.h"
#include "vr/imgui/ImGuiPointer.h"
#include "vr/imgui/ImGuiThemeVR.h"
#include "vr/input/VRControllersHaptic.h"
#include "vr/input/VRControllersManager.h"
#include "vr/vrui/UIButtonPanel.h"
#include "vr/vrui/UIManager.h"
#include "vr/vrui/UIPanelStyle.h"
#include "vr/vrui/UITextPanel.h"

using namespace vrui;

namespace
{
    constexpr float WRIST_BUTTON_WIDTH = 3.0f;
    constexpr float WRIST_BUTTON_HEIGHT = 2.5f;
    constexpr float WRIST_BUTTON_TEXT_HEIGHT = 0.5f;
    constexpr float WRIST_TITLE_TEXT_HEIGHT = 0.75f;
    constexpr float WRIST_BUTTON_GAP = 0.5f;

    // where the wrist buttons lie, from the framework's place on the wrist: position, then degrees around x, y and z
    const RE::NiTransform WRIST_BUTTONS_OFFSET = common::MatrixUtils::getTransform(0, 0, 0, 0, 0, 0);

    // the icons of the wrist buttons, under the mod's `Data\Textures\ModsConfigFO4VR`
    constexpr auto RESTORE_ICON = R"(vrui\restore.dds)";
    constexpr auto EXIT_ICON = R"(vrui\exit.DDS)";
}

namespace mods_config
{
    /**
     * Puts the menu's panel in front of the player, and left there: a panel that follows the head moves under the ray.
     * The player moves it by holding it with the config's move button. When they walk away from it, it is put in front
     * of them again. The menu is not closed for that, as it can hold changes that are not saved yet. The wrist buttons
     * are made with it, hidden.
     */
    void GameMenu::openPanel(menu::PanelHandlers handlers)
    {
        _panel = std::make_shared<imgui::UIImGuiPanel>("ModsConfigFO4_Panel", g_config.panelWidth, g_config.panelHeight);
        applyPanelLook();
        // the menu's one ImGui panel: at this size it needs a texture of its own, and a dropdown's list or a dialog opens inside it
        _panel->setDedicated(true);
        _panel->setInteractive(true);
        _panel->setContent(std::move(handlers.draw));
        vrui::uiManager().attachPresetToWorldAtHMD(_panel, g_config.recenterDistance);
        createWristButtons(std::move(handlers.restorePressed), std::move(handlers.exitPressed));
    }

    void GameMenu::closePanel()
    {
        vrui::uiManager().detachElement(_panel, true);
        vrui::uiManager().detachElement(_wristButtons, true);
        _panel.reset();
        _wristButtons.reset();
        dropAllTextures();
    }

    /**
     * Shows the panel again, put in front of the player wherever it was left, or hides it.
     */
    void GameMenu::setPanelShown(const bool shown)
    {
        if (shown) {
            vrui::uiManager().recenterWorldElement(_panel);
        }
        _panel->setVisibility(shown);
    }

    void GameMenu::setMinimizedShown(const bool shown)
    {
        _wristButtons->setVisibility(shown);
    }

    void GameMenu::recenterPanel()
    {
        vrui::uiManager().recenterWorldElement(_panel);
    }

    /**
     * Gives the ray the config's look, the framework the design system's theme with the config's see-through, and the
     * panel its look, its size and scale, its place from where it was put in front of the player, and how it is moved:
     * after a short press, where that is Back. The place is from where the panel is now, also after a hand moved it.
     * The theme gives the framework's keyboard the panel's see-through; Back closes it.
     */
    void GameMenu::applyPanelLook()
    {
        imgui::pointer().setStyle(g_config.pointerStyle);
        auto look = theme::designTheme();
        look.glass.a = static_cast<float>(g_config.panelBackgroundOpacity) / 255.0f;
        controls::get().setTheme(look);
        _panel->setStyle(imgui::panelStyle(look));
        // the canvas follows the size at its next frame, with as many pixels per unit
        _panel->setSize(g_config.panelWidth, g_config.panelHeight);
        _panel->setScale(g_config.panelScale);
        _panel->setPosition(0, g_config.panelDistance, g_config.panelElevation);
        _panel->setRotation(common::MatrixUtils::getMatrixFromEulerAnglesDegrees(g_config.panelTilt, 0, 0));
        // the radius is in the panel's own units, so the curve is the same at any scale and distance; 0 is flat
        _panel->setCurveRadius(g_config.panelCurve * g_config.panelDistance / g_config.panelScale);
        vrui::uiManager().setWorldMoveBinding(g_config.moveBinding);
        vrui::uiManager().setWorldMoveSmoothing(g_config.moveSmoothing);
        imgui::keyboard().setCloseBinding(g_config.backBinding);
    }

    /**
     * A short press of Back on the hand that points at the panel, either hand, whose wand is hidden from the game then:
     * the game does not get the press, and a press while the player looks away is the game's. While the framework's
     * keyboard is open, Back is its close binding, which closes it as Done does, keeping the text, and not a step of
     * the menu.
     */
    bool GameMenu::backPressed()
    {
        return !imgui::keyboard().isOpen() && imgui::pointer().state().canvas && input::controllers().check(g_config.backBinding, pointingHand());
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
     * The buttons on the offhand wrist under the menu's title, which show only while the panel is minimized: Restore
     * shows the panel again, and Exit closes the menu, which asks first while the mod that is shown has unsaved changes.
     */
    void GameMenu::createWristButtons(std::function<void()> restorePressed, std::function<void()> exitPressed)
    {
        const auto restoreButton = std::make_shared<UIButtonPanel>("ModsConfigFO4_RestoreButton", WRIST_BUTTON_WIDTH, WRIST_BUTTON_HEIGHT);
        restoreButton->setTextHeight(WRIST_BUTTON_TEXT_HEIGHT);
        restoreButton->setImage(RESTORE_ICON);
        restoreButton->setBottomText("RESTORE");
        restoreButton->setOnPressHandler([restorePressed = std::move(restorePressed)](UIButtonPanel*) {
            restorePressed();
        });

        const auto exitButton = std::make_shared<UIButtonPanel>("ModsConfigFO4_ExitButton", WRIST_BUTTON_WIDTH, WRIST_BUTTON_HEIGHT);
        exitButton->setTextHeight(WRIST_BUTTON_TEXT_HEIGHT);
        exitButton->setImage(EXIT_ICON);
        exitButton->setBottomText("EXIT");
        exitButton->setOnPressHandler([exitPressed = std::move(exitPressed)](UIButtonPanel*) {
            exitPressed();
        });

        const auto buttons = std::make_shared<UIContainer>("ModsConfigFO4_WristButtonRow", UIContainerLayout::HorizontalCenter, WRIST_BUTTON_GAP);
        buttons->addElement(restoreButton);
        buttons->addElement(exitButton);

        const auto title = std::make_shared<UITextPanel>("ModsConfigFO4_WristTitle");
        title->setStyle(UIPanelStyle{ .color = F4CF_PANEL_STYLE.color });
        title->setTextHeight(WRIST_TITLE_TEXT_HEIGHT);
        title->setContent([](std::vector<TextRow>& rows) {
            rows.emplace_back("MODS CONFIG", std::nullopt, render::TextDecoration::Underline);
        });

        // the title over the buttons: a column stacks its rows from the bottom up
        _wristButtons = std::make_shared<UIContainer>("ModsConfigFO4_WristButtons", UIContainerLayout::VerticalUp, WRIST_BUTTON_GAP);
        _wristButtons->addElement(buttons);
        _wristButtons->addElement(title);
        _wristButtons->setVisibility(false);

        vrui::uiManager().attachPresetToOffhandWrist(_wristButtons, WRIST_BUTTONS_OFFSET);
    }

    /**
     * The hand that points at the panel, which gets the pulse of its press, plays the pattern a haptic's press plays,
     * and has Back and the thumbstick.
     */
    input::Hand GameMenu::pointingHand()
    {
        return imgui::pointer().state().primaryHand ? input::Hand::Primary : input::Hand::Offhand;
    }
}
