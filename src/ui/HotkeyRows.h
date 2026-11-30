#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "HelpLine.h"
#include "model/ConfigDefinition.h"
#include "model/Search.h"
#include "model/Store.h"

namespace mods_config::ui
{
    /**
     * What the hotkey rows are drawn with in a frame, from the game: whether a key can be bound now, why not where it can
     * be elsewhere, the keys pressed, and the menu's own open key, which no hotkey takes.
     */
    struct HotkeyInput
    {
        // on flat, while the panel is over the pause menu in a loaded game, where MCM takes a key
        bool bindable = false;

        // what the help line of a hotkey says while it is not bindable, where it is elsewhere: empty in VR
        std::string notBindable;

        // the keys and mouse buttons pressed in this frame, with the Shift, Ctrl and Alt held
        std::vector<model::HotkeyKey> presses;

        // the key that opens the menu, and its name
        std::uint32_t openKey = 0;
        std::string openKeyName;
    };

    /**
     * The hotkey rows of the page that is shown: the key of each in a box, and while a key can be bound, a press on the box
     * waits for the next key pressed, which the store keeps for a Save. The slot after the box is Discard while a key is
     * picked, and Clear for a hotkey with a key. It points into the page, so it is reset as another page is.
     */
    class HotkeyRows
    {
    public:
        void setInput(HotkeyInput input)
        {
            _input = std::move(input);
        }

        std::optional<PointedRow> draw(const model::Hotkey& hotkey, model::Store* store, bool& pressActed, const model::SearchQuery* query);
        bool cancel();
        void reset();

        bool isWaiting() const
        {
            return _waiting != nullptr;
        }

    private:
        bool takeKey(const model::Hotkey& hotkey, model::Store& store);

        HotkeyInput _input;

        // the hotkey whose row waits for a key, and why the last key pressed for it was refused
        const model::Hotkey* _waiting = nullptr;
        std::string _refused;
    };
}
