#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "Drawing.h"
#include "model/ConfigDefinition.h"
#include "model/Store.h"

namespace mods_config::ui
{
    /**
     * How the row of a setting looks, from the setting and its store. The setting row draws it and devbench reports
     * it, so what an e2e test checks of a row is what the player sees.
     */
    struct RowView
    {
        // its value in the store, with whether it is available or invalid, and why
        model::StoredValue stored;

        // its enabledWhen holds, and its section's `maxOn` does not hold it off
        bool enabled = false;

        // why a switcher that is off cannot be turned on, as its section's `maxOn` is reached, which the help line says
        // in place of its help. Empty for none
        std::string limit;

        // it is only shown: read-only in its config spec, or a setting of the other game only
        bool readOnly = false;

        // the game a setting of the other game only does something in, which its help line says: Any for one of this game
        model::OnlyIn otherGameOnly = model::OnlyIn::Any;

        // the player can change it: it is available, enabled and not read-only
        bool editable = false;

        // its change waits for a Save. A value that is not available is never dirty
        bool dirty = false;

        // invalid in red before pending in amber
        ValueLook look = ValueLook::Saved;

        // the warning it tells, and none while its value is invalid, whose mark takes the warning's place. It views
        // the setting's own text, so the view lives no longer than the setting
        std::string_view warning;

        // when its change takes effect, only while it is dirty, and none where its store does not know or the setting
        // is overridden
        std::optional<model::Applies> applies;

        // what its warning says while another mod's key binding or MCM hotkey has its key too: empty for none
        std::string sharedKey;

        // what its help line notes while its key is a control of the game too, with the warning mark while it is pending:
        // empty for none
        std::string gameKey;

        // the mark after its name: invalid, warning, which an overridden setting has too, or none
        controls::Mark mark = controls::Mark::None;

        // what its Reset sets: its default, while its value is available and its control can show the default. None
        // for a slider with no range and a default that is none of the options, so the row has no Reset
        std::optional<model::Value> resetValue;

        // its Reset sets the default now: it is editable, not dirty, as the slot is Discard then, and not at its
        // default already, unless its value is invalid
        bool resets = false;
    };

    RowView rowViewOf(const model::Setting& setting, model::Store* store);
}
