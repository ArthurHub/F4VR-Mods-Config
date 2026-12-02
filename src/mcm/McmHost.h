#pragma once

#include <cstddef>
#include <optional>
#include <string>

#include "McmStore.h"
#include "model/Store.h"

namespace mods_config::mcm
{
    /**
     * Flat: MCM's own keybind calls, with the pause menu closed. A hidden menu of the mod's loads the game's
     * `MainMenu.swf` with the game's LoadMovie, so F4SE runs MCM's Scaleform callback on it, which adds `root.mcm` as on
     * the pause menu's movie. MCM keeps its keybinds once, in mcm.dll, so a call on this movie is a call on the pause
     * menu's. The movie is never shown or advanced and takes no input. A load closes every menu, so it is opened again
     * as each game session starts.
     */
    class McmHost
    {
    public:
        static McmHost& get()
        {
            static McmHost instance;
            return instance;
        }

        void open();
        std::string whyNotBindable();
        std::optional<KeyHolder> getKeybind(model::HotkeyKey key);
        bool call(const char* function, const RE::Scaleform::GFx::Value* args, std::uint32_t count);

    private:
        McmHost() = default;

        RE::Scaleform::GFx::Movie* mcmMovie() const;
        std::optional<std::size_t> keybindCount() const;

        bool _registered = false;

        // the player's file of MCM had keys as the session started, read once a session
        bool _playerFileHasKeys = false;

        // MCM held a key in this session: it read the player's keys, so it holding none later is the player's doing, as
        // a key taken from its last hotkey, and not a new game's
        bool _heldKeys = false;
    };
}
