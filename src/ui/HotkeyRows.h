#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "Drawing.h"
#include "HelpLine.h"
#include "model/ConfigDefinition.h"
#include "model/Keys.h"
#include "model/Search.h"
#include "model/Store.h"

namespace mods_config::ui
{
    /**
     * What the hotkey rows and the key settings are drawn with in a frame, from the game: whether a hotkey's key can be
     * bound now, why not where it can be elsewhere, the keys pressed, and the menu's own open keys, which no other key takes.
     */
    struct HotkeyInput
    {
        // on flat, in a loaded game, where MCM's calls in the mod's hidden movie take a hotkey's key
        bool bindable = false;

        // what the help line of a hotkey says while it is not bindable, where it is elsewhere: empty in VR
        std::string notBindable;

        // the keys and mouse buttons pressed in this frame, with the Shift, Ctrl and Alt held: on flat, a key setting
        // takes them also while a hotkey is not bindable
        std::vector<model::HotkeyKey> presses;

        // the keys that open the menu, the keyboard's and the gamepad's, each with what is held with it: none in VR
        std::vector<model::KeyCombo> openKeys;

        // the keys and buttons let go of in this frame, after its presses: a gamepad's chord is taken as the first is
        std::vector<std::uint32_t> releases;

        // a gamepad is connected, so a key binding's gamepad box is shown
        bool gamepadConnected = false;
    };

    // the key of what the box of a key says while it waits for one
    constexpr std::string_view WAITING_FOR_KEY = "hotkey.waiting";

    // the key of what the help line of a key with a key says: a right click, the gamepad's X or Del on its row clears it
    constexpr std::string_view CLEAR_KEY_HELP = "hotkey.clearKey.help";

    /**
     * How the box of a key is drawn: whether it can be pressed, the pointer on it and held on it, whether it waits for a
     * key, and the look of its value.
     */
    struct KeyBox
    {
        bool editable = false;
        bool pointed = false;
        bool held = false;
        bool waiting = false;
        ValueLook look = ValueLook::Saved;
    };

    /**
     * What a box of a key binding takes while it waits: any key, or, in a row of two boxes, the keyboard's and the mouse's
     * alone, or the gamepad's buttons alone.
     */
    enum class KeyKinds : std::uint8_t
    {
        Any,
        NotGamepad,
        Gamepad,
    };

    float keyBoxWidth(std::string_view name);
    float drawKeyBox(float right, float top, std::string_view name, const KeyBox& box);

    /**
     * The hotkey rows of the page that is shown, and the key of its key settings: the key of each in a box, and while a
     * key can be bound, a press on the box waits for the next key pressed, which the store keeps for a Save. The slot
     * after a hotkey's box is Discard while a key is picked, and Clear for a hotkey with a key. A key a control of the
     * game or another hotkey holds is asked about first, in a dialog, as MCM's menu asks. It points into the page, so it
     * is reset as another page is.
     */
    class HotkeyRows
    {
    public:
        // the frame's keys, before its rows: a key pressed while a row waits, or the dialog asks, is that row's alone
        void setInput(HotkeyInput input)
        {
            _input = std::move(input);
            _clearable = !isWaiting();
        }

        std::optional<PointedRow> draw(const model::Hotkey& hotkey, model::Store* store, bool& pressActed, const model::SearchQuery* query);
        bool editKey(const model::Setting& setting, model::Store* store, bool editable, bool pressed, bool pointed, KeyKinds takes = KeyKinds::Any);
        std::string keyHelp(const model::Setting& setting) const;
        std::string waitingName(const model::Setting& setting) const;
        static std::string waitingName(bool keepsModifiers, const std::vector<std::uint32_t>& chord);
        bool drawDialog(model::Store* store);
        bool cancel();
        void reset();

        // a row waits for a key, or the dialog asks about the one pressed
        bool isWaiting() const
        {
            return _waiting != nullptr || _waitingKey != nullptr || _asking.has_value();
        }

        void lockClicks() const;

        bool gamepadConnected() const
        {
            return _input.gamepadConnected;
        }

        // the row of a key setting waits for a key
        bool isWaitingFor(const model::Setting& setting) const
        {
            return _waitingKey == &setting;
        }

        // the row of a key setting waits for a key, and refused the last one pressed
        bool isKeyRefused(const model::Setting& setting) const
        {
            return _waitingKey == &setting && !_refused.empty();
        }

    private:
        bool clearPressed() const;
        bool takeKey(const model::Hotkey& hotkey, model::Store& store);
        bool takeKey(const model::Setting& setting, model::Store& store);
        bool bindKey(const model::Setting& setting, model::Store& store, const model::KeyCombo& combo);
        void stopWaiting();

        HotkeyInput _input;

        // the frame's keys can clear the key of the row the pointer is on: no row waited as they were given, so a key
        // that ends a wait clears no row drawn after the waiting one
        bool _clearable = true;

        // the hotkey or the key setting whose row waits for a key, and why the last key pressed for it was refused
        const model::Hotkey* _waiting = nullptr;
        const model::Setting* _waitingKey = nullptr;
        KeyKinds _waitingTakes = KeyKinds::Any;
        std::string _refused;

        // the gamepad's buttons pressed for a key binding kept as a text, in their order, and the Shift, Ctrl and Alt
        // held with the last: the first let go of binds them, the last pressed the key and the others held
        std::vector<std::uint32_t> _chord;
        std::uint32_t _chordModifiers = 0;

        /**
         * A key pressed for a hotkey or a key binding that the dialog asks about, as something else holds it: the key of
         * a hotkey, and the value of a key binding's, as it keeps it.
         */
        struct Asking
        {
            const model::Hotkey* hotkey = nullptr;
            const model::Setting* setting = nullptr;
            model::HotkeyKey key;
            model::Value value;
            model::HotkeyHolder holder;
        };

        std::optional<Asking> _asking;
    };
}
