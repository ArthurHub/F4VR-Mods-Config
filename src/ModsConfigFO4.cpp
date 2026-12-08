#include "ModsConfigFO4.h"

#include "core/common/Texts.h"
#include "core/game/GameTranslations.h"
#include "core/game/GameUtils.h"
#include "core/game/PauseMenuEntry.h"
#include "core/game/PlayerNodes.h"
#include "core/perf/Perf.h"
#include "devbench/MCDevBench.h"
#include "mcm/McmLoader.h"
#include "model/Categories.h"
#include "model/Languages.h"
#include "spec/ConfigSpecLoader.h"

#ifdef ENABLE_FALLOUT_VR
#include "api/FRIKApi.h"
#include "vr/input/VRControllersManager.h"
#else
#include "flat/game/GameInput.h"
#include "mcm/McmHost.h"
#endif

#ifdef ENABLE_FALLOUT_VR
namespace
{
    /**
     * Whether a binding's button is held on a hand together with its modifier, which is on that hand when the modifier
     * names none, as VRControllersManager::check reads it.
     */
    bool isHeldWithModifier(const f4cf::input::InputBinding& binding, const f4cf::input::Hand hand)
    {
        auto& controllers = f4cf::input::controllers();
        return controllers.isPressHeldDown(hand, binding.button) && controllers.isPressHeldDown(binding.modifier->hand.value_or(hand), binding.modifier->button);
    }
}
#endif

// F4SE's entry points, which hand its calls to the mod
F4CF_PLUGIN_EXPORTS()

#ifdef ENABLE_FALLOUT_VR
using namespace frik::api;

namespace
{
    // the FRIK API version that added the config overrides
    constexpr std::uint32_t FRIK_API_CONFIG_OVERRIDE_VERSION = 4;
    constexpr auto FRIK_INI_SECTION = "Fallout4VRBody";
    constexpr auto FRIK_OPEN_CONFIG_KEY = "sOpenConfigButton";

    // The owner of the menu's override of FRIK's gesture, which FRIK's row in the menu names. It is not the menu's
    // F4SE name, which owns its previews: the menu leaves those out of a setting's overrides, and a preview of the key
    // would replace this override, one per owner and key, and its Discard would clear it.
    constexpr auto FRIK_GESTURE_OWNER = "Mods Config FO4 VR";
}
#endif

namespace
{
    // the game's main menu, which CommonLibF4 has no class of
    constexpr std::string_view MAIN_MENU = "MainMenu";
}

namespace mods_config
{
    /**
     * The game's folders for the menu: MCM's, the Data folder and the game's folder of `My Games` for a config spec's
     * files, the config specs' and their live copies', in the mod's folder of My Games, and the categories the player
     * gave mods, beside the mod's config, as the mod's own config spec has it. And the game's checks of its plugins.
     * The global mod is made while the program's statics are, and the framework's paths are looked up on their first
     * call, so they are there for it.
     */
    menu::MenuSetup ModsConfigFO4::menuSetup()
    {
        const auto modFolder = std::format(R"({}\{})", config::modsConfigPath(), Version::PROJECT);
        return { .mcm = R"(Data\MCM)",
            .data = "Data",
            .myGames = config::myGamesPath(),
            .configSpecs = spec::CONFIG_SPEC_FOLDER,
            .liveCopies = modFolder + R"(\Dev)",
            .categories = modFolder + R"(\Categories.toml)",
            .plugins = spec::gamePluginChecks(),
#ifdef ENABLE_FALLOUT_VR
            .mcmHotkeys = false };
#else
            .mcmHotkeys = true };
#endif
    }

    /**
     * Run F4SE plugin load and initialize the plugin given the init handle.
     */
    void ModsConfigFO4::onModLoaded(const F4SE::LoadInterface*)
    {
        devbench::setupDevBenchTool();
        // given to the menu as the framework connects the mod's client at kPostLoad
        _menu.registerOwnOptions();
    }

    /**
     * On game fully loaded initialize things that should be initialized only once.
     */
    void ModsConfigFO4::onGameLoaded()
    {
        loadTexts();
        g_config.subscribeForConfigChangedEvent("panelLanguage", { { "Main", "sLanguage" } }, [this](const auto&) {
            languageChanged();
        });

#ifdef ENABLE_FALLOUT_VR
        takeOpenGestureFromFRIK();
#endif

        // A loading screen and the main menu close the menu without asking, before the world it showed its values in is
        // left: a config spec's unsaved changes are discarded and its live previews put back, and an MCM mod's changes
        // stay, as they are made already. The event comes on the game thread, between frames.
        _gameMenus.init([this](const std::string& menu, const bool opened) {
            if (opened && (menu == RE::LoadingMenu::MENU_NAME || menu == MAIN_MENU) && _menu.isOpen()) {
                logger::info("{} opened: close config menu without asking", menu);
                _menu.close();
            }
        });

        // its entry in the pause menu's Settings opens the menu. On flat over the pause menu, which stays open and paused:
        // closing the menu returns to it. In VR it closes the pause menu.
        // The config turns the entry off; the framework adds it for the whole session, so a change applies the next time
        // the game starts
        if (g_config.pauseMenuEntry) {
            game::PauseMenuEntry::get().add("MODS CONFIG FO4", [this] {
#ifdef ENABLE_FALLOUT_VR
                if (auto* queue = RE::UIMessageQueue::GetSingleton()) {
                    queue->AddMessage("PauseMenu", RE::UI_MESSAGE_TYPE::kHide);
                }
#endif
                if (_menu.isMinimized()) {
                    _menu.requestRestore();
                } else {
                    _menu.open();
                }
            });
        } else {
            logger::info("No entry in the pause menu's Settings: bPauseMenuEntry is off");
        }
        _gameLoaded = true;
    }

    /**
     * Loads the panel's texts in its language, the config's or else the game's: its translation file on disk, over its
     * English file beside it. It is the menu's language, which the native API gives and every client of version 3 is
     * told, so a mod on the framework loads its own texts in it; this mod's own framework client is told too, and its
     * texts are in it already.
     */
    void ModsConfigFO4::loadTexts()
    {
        const auto language = model::panelLanguage(g_config.language, game::gameLanguage());
        auto& texts = common::Texts::get();
        texts.setMenuLanguage(language);
        texts.load(model::PANEL_TEXTS_NAME, language);
        _language = texts.language();
        _menu.tellLanguageChanged();
    }

    /**
     * Shows the panel's texts in the language the config picks now, at once: a Save of the menu's own config spec, or a
     * change of the file. The config specs are read again, as their texts are looked up as they are read; the MCM
     * mods' texts are the game's, in its language.
     */
    void ModsConfigFO4::languageChanged()
    {
        if (model::panelLanguage(g_config.language, game::gameLanguage()) == common::Texts::get().language()) {
            return;
        }
        loadTexts();
        if (_modsLoaded) {
            _menu.requestReadConfigSpecsAgain();
        }
    }

    /**
     * Loads the MCM mods and the config specs, in the game's language, once: what a mod's menu holds does not change
     * while the game runs. Called in the first frame after the game loaded, not on F4SE's kGameLoaded: a mod without a
     * plugin, as Uneducated Shooter, adds its translation file to the game's table on kGameLoaded, which F4SE sends to
     * this plugin before the ones whose names sort after it. The frame update runs before it too, at the main menu, and
     * the rows the menu makes for a config spec take their texts from the panel's, which onGameLoaded loads.
     */
    void ModsConfigFO4::loadMods()
    {
        _modsLoaded = true;
        const auto translations = game::loadGameTranslations();
        auto mods = spec::withConfigSpecs(mcm::loadInstalledMods(translations), spec::loadInstalledConfigSpecs(translations));
        _menu.setMods(std::move(mods), translations, model::loadCategoryTable(model::CATEGORY_TABLE_FILE));
    }

    /**
     * Game session can be initialized multiple times as it is fired on new game and save loaded events.
     */
    void ModsConfigFO4::onGameSessionLoaded()
    {
        _menu.close();
#ifndef ENABLE_FALLOUT_VR
        // MCM's keybind calls, in a hidden movie, which the load closed
        mcm::McmHost::get().open();
#endif
    }

    /**
     * On every frame if player is initialized.
     */
    void ModsConfigFO4::onFrameUpdate()
    {
        F4CF_PERF_FUNCTION();
        // before the player is loaded, so the mods are there before the menu can open
        if (!_modsLoaded && _gameLoaded) {
            loadMods();
        }
        if (!game::isPlayerLoaded()) {
            return;
        }

#ifdef ENABLE_FALLOUT_VR
        // the gesture shows a minimized menu again, as Restore on the wrist does. While a transform is tuned in the world
        // its sticks are the tuning's, and Done and Cancel end it
        const bool gesture = !_menu.isAdjusting() && input::controllers().check(g_config.openMenuBinding);
        closeFavoritesOfOpenGesture(gesture);
        if (gesture) {
            if (_menu.isMinimized()) {
                _menu.requestRestore();
            } else if (_menu.isOpen()) {
                _menu.askToClose();
            } else {
                _menu.open();
            }
        }

        // Not while the button of the open gesture is held as well. With the defaults that is both thumbsticks,
        // the gesture that closes the menu: without this the panel jumps before it closes.
        const auto& openBinding = g_config.openMenuBinding;
        if (!input::controllers().isPressHeldDown(openBinding.hand, openBinding.button) && input::controllers().check(g_config.panel.recenterBinding)) {
            _menu.recenter();
        }
#else
        // the open key does what VR's gesture does. It opens the menu only while no game menu takes the input: over the
        // pause menu, its row does. The keyboard's is a key typed while a text field takes the typing
        if ((!_menu.isTyping() && game::GameInput::get().wasPressed(g_config.openMenuKey)) || game::GameInput::get().wasPressed(g_config.openMenuPad)) {
            if (_menu.isMinimized()) {
                _menu.requestRestore();
            } else if (_menu.isOpen() && !_menu.isWaitingForKey()) {
                // a hotkey's row that waits for a key refuses it instead
                _menu.askToClose();
            } else if (!_menu.isOpen() && !game::isGameMenuTakingInput()) {
                _menu.open();
            }
        } else if (!_menu.isTyping() && game::GameInput::get().wasPressed(g_config.minimizeMenuKey)) {
            // the minimize key does what the title bar's - does, and restores as the open key does; nothing while closed
            if (_menu.isMinimized()) {
                _menu.requestRestore();
            } else if (_menu.isOpen() && !_menu.isWaitingForKey()) {
                _menu.requestMinimize();
            }
        }
#endif

        _menu.onFrameUpdate();
    }

#ifdef ENABLE_FALLOUT_VR
    /**
     * Closes the game's favorites, which the press of the primary thumbstick in the default open gesture opens. They are
     * closed in every frame both buttons of the gesture are held, in either order, as the game shows them a frame or two
     * after the press, and when the gesture fires: a gesture with no modifier has only that, so its own button still opens them.
     */
    void ModsConfigFO4::closeFavoritesOfOpenGesture(const bool gestureFired)
    {
        const auto& binding = g_config.openMenuBinding;
        const bool bothHeld = binding.modifier && binding.type != input::ActivationType::Disabled && binding.type != input::ActivationType::AxisDirection &&
                              (binding.hand == input::Hand::Any ? isHeldWithModifier(binding, input::Hand::Primary) || isHeldWithModifier(binding, input::Hand::Offhand)
                                                                : isHeldWithModifier(binding, binding.hand));
        if ((gestureFired || bothHeld) && _gameMenus.isFavoritesMenuOpen()) {
            logger::info("Close the game's favorites, opened by the open gesture");
            game::closeFavoriteMenu();
        }
    }

    /**
     * The menu opens with the gesture FRIK uses for its own config, so with FRIK installed its binding is
     * turned off for the session. FRIK is not required: without it only the gesture of this mod exists.
     */
    void ModsConfigFO4::takeOpenGestureFromFRIK()
    {
        // the oldest API with isConfigOpen, which the menu's quick launch entry for FRIK asks
        const int err = FRIKApi::initialize(2);
        if (err != 0) {
            logger::info("FRIK API is not available (error {}), the menu works without it", err);
            return;
        }
        logger::info("FRIK (v{}) API (v{}) init successful", FRIKApi::inst->getModVersion(), FRIKApi::inst->getVersion());

        if (FRIKApi::inst->getVersion() < FRIK_API_CONFIG_OVERRIDE_VERSION) {
            logger::warn("FRIK API v{} has no config overrides: FRIK's config opens with the same gesture as this menu", FRIKApi::inst->getVersion());
            return;
        }
        _frikGestureTaken = FRIKApi::inst->setConfigValueOverride(FRIK_GESTURE_OWNER, FRIK_INI_SECTION, FRIK_OPEN_CONFIG_KEY, "none");
        logger::info("Take the open config gesture from FRIK: {}", _frikGestureTaken ? "done" : "failed");
    }
#endif
}
