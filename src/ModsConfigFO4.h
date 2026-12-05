#pragma once

#include "Config.h"
#include "core/ModBase.h"
#include "core/game/GameMenusHandler.h"
#include "menu/MenuController.h"

#ifdef ENABLE_FALLOUT_VR
#include "GameMenu.h"
#else
#include "FlatGameMenu.h"
#endif

namespace mods_config
{
    class ModsConfigFO4 : public ModBase
    {
    public:
        // preloadRendering: the buttons on the hand and Adjust in world draw vrui text, whose font is built in the
        // background at load, or the first minimize stalls a frame for ~0.1 s
        ModsConfigFO4()
            : ModBase(Version::PROJECT, Version::NAME, &g_config, { .trampolineAllocationSize = 64, .setupMainGameLoop = true, .preloadRendering = true })
        {}

        static menu::MenuSetup menuSetup();

        mods_config::menu::MenuController& menu()
        {
            return _menu;
        }

        bool isFrikGestureTaken() const
        {
            return _frikGestureTaken;
        }

    protected:
        virtual void onModLoaded(const F4SE::LoadInterface* f4SE) override;
        virtual void onGameLoaded() override;
        virtual void onGameSessionLoaded() override;
        virtual void onFrameUpdate() override;

    private:
        // the name of the panel's translation files, ModsConfigFO4_<language>.txt, one for both games
        static constexpr std::string_view TEXTS_NAME = "ModsConfigFO4";

        void loadTexts();
        void loadMods();

#ifdef ENABLE_FALLOUT_VR
        void takeOpenGestureFromFRIK();
        void closeFavoritesOfOpenGesture(bool gestureFired);
#endif

        // the game side of the menu, which its controller asks
#ifdef ENABLE_FALLOUT_VR
        GameMenu _gameSide;
#else
        FlatGameMenu _gameSide;
#endif

        // the config menu
        mods_config::menu::MenuController _menu{ _gameSide, menuSetup() };

        // the game's menus opening and closing, as the loading screen that closes the menu
        game::GameMenusHandler _gameMenus;

        // FRIK's own open-config binding is turned off for the session
        bool _frikGestureTaken = false;

        // the mods are loaded in the first frame after the game loaded
        bool _modsLoaded = false;
    };

    // The ONE global to rule them ALL
    inline ModsConfigFO4 g_modsConfig;
}
