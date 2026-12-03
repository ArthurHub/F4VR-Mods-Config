#pragma once

#include <optional>

#include "BindingEditor.h"
#include "Choices.h"
#include "ColorEditor.h"
#include "HelpLine.h"
#include "HotkeyRows.h"
#include "PageImages.h"
#include "PageRows.h"
#include "Sliders.h"
#include "TextInputs.h"
#include "TransformEditor.h"
#include "core/input/HapticPatterns.h"
#include "model/ConfigDefinition.h"
#include "model/Store.h"

namespace mods_config::ui
{
    // The value store and control editors used by a setting row, owned by the menu and page.
    struct SettingRowContext
    {
        model::Store* store = nullptr;
        Choices& choices;
        TextInputs& textInputs;
        BindingEditor& bindingEditor;
        ColorEditor& colorEditor;
        TransformEditor& transformEditor;

        // the wait for a key setting's key, and its dialog, which the page's hotkeys share
        HotkeyRows& hotkeyRows;

        // what a binding's icons are drawn with, and the player's handedness, which says what a button of a hand is
        // printed as
        const ImageDrawer& imageDrawer;
        bool leftHanded = false;

        // while searching, for a row the search shows: the query, whose match its name has underlined
        const model::SearchQuery* query = nullptr;

        // a key binding's gamepad box: the hidden setting it keeps, of the same content. None for a row of one box
        const model::Setting* gamepadPart = nullptr;
    };

    // Hover help and whether an input acted while drawing and editing a setting row.
    struct SettingRowDrawn
    {
        std::optional<PointedRow> pointed;
        bool pressActed = false;

        // the pattern a press played: a haptic's Play, or an option picked in its list. It is the press's feedback, in
        // place of the menu's pulse
        std::optional<input::HapticPattern> haptic;

        // the transform a press on Adjust in world tunes
        const model::Setting* adjust = nullptr;
    };

    SettingRowDrawn drawSettingRow(const model::Setting& setting, const SettingRowContext& context);
}
