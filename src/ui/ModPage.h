#pragma once

#include <cstdint>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "BindingEditor.h"
#include "Buttons.h"
#include "Choices.h"
#include "ColorEditor.h"
#include "HelpLine.h"
#include "HotkeyRows.h"
#include "PageImages.h"
#include "Sections.h"
#include "Sliders.h"
#include "TextInputs.h"
#include "TransformEditor.h"
#include "core/input/HapticPatterns.h"
#include "model/ConfigDefinition.h"
#include "model/Search.h"
#include "model/Store.h"

namespace mods_config::ui
{
    /**
     * What the drawing of a page tells.
     */
    struct PageDrawn
    {
        // the row the ray is on, for the help line: none in the gap between two rows, and on a row with no text.
        // The row of a dropdown while its list is open
        std::optional<PointedRow> pointed;

        // the item whose row the ray is on, for its mod's client: as `pointed`, and a section's heading with no help too
        const model::Item* pointedItem = nullptr;

        // a press did something in this frame: it changed a value, took hold of a slider, opened the list of
        // a dropdown, started the edit of a text input, ran the action of a button, or folded or opened a
        // section. Or the thumbstick stepped a slider or a stepper
        bool pressActed = false;

        // the pattern a press on a haptic played, which is its feedback in place of the pulse
        std::optional<input::HapticPattern> haptic;

        // the transform a press on Adjust in world tunes
        const model::Setting* adjust = nullptr;
    };

    /**
     * A page of a mod, in the content pane of the Full panel: its rows, in the order the mod gives them.
     * A section, a spacer, a text row and an image are drawn as they are, and a press on the heading of a
     * section that folds folds or opens it. A setting is drawn as its control,
     * with the value its store has for it, and a button as its text and a Run button, which runs its action in
     * the store, after its confirmation where it has one, and a text input as its text in a box, which a press edits. A hotkey is its text and the key the store has for it, which a press picks another key for while one can be bound. Any other row is its text and what it is, until the commit that draws its control.
     * While searching it has only the rows the search shows, in their sections, which are open.
     */
    /**
     * What a page is drawn with while the query has text: the query, and the items the search shows, whose names
     * have its match underlined, the rows of them a condition hides, which a filtered page has dimmed, and whether
     * the page has those items alone.
     */
    struct PageSearch
    {
        const model::SearchQuery* query = nullptr;
        const std::unordered_set<const model::Item*>* found = nullptr;
        const std::unordered_map<const model::Item*, model::HiddenRow>* hidden = nullptr;
        bool filtered = false;
    };

    class ModPage
    {
    public:
        /**
         * What is open over a setting's row: an editor, a dropdown's list, or the keyboard of a text input.
         */
        enum class EditorKind : std::uint8_t
        {
            Color,
            Transform,
            Binding,
            List,
            Keyboard,
        };

        struct OpenEditor
        {
            EditorKind kind = EditorKind::Color;
            const model::Setting* setting = nullptr;
        };

        void setImageDrawer(ImageDrawer drawer);
        void setLeftHanded(bool leftHanded);

        void setHotkeyInput(HotkeyInput input)
        {
            _hotkeyRows.setInput(std::move(input));
        }

        bool isWaitingForHotkey() const
        {
            return _hotkeyRows.isWaiting();
        }

        void lockClicks() const
        {
            _hotkeyRows.lockClicks();
        }

        PageDrawn draw(const model::Page& page, model::Store* store, const PageSearch& search = {});
        std::optional<OpenEditor> openEditor() const;
        bool isEditing() const;
        bool back();
        void resumeTransformEdit();
        void focus(const model::Item& item, const std::vector<const model::Group*>& sections);
        void reset();

        bool isFolded(const model::Group& group) const
        {
            return _sections.isFolded(group);
        }

        void setFolded(const model::Group& group, const bool folded)
        {
            _sections.setFolded(group, folded);
        }

    private:
        // with none an image from pixels keeps its room, and a texture is drawn as one the game does not load
        ImageDrawer _imageDrawer;

        // the player's handedness, which says what a button of a binding's hand is printed as
        bool _leftHanded = false;

        // the sliders of the page that is shown, and how the player edits one

        // its steppers and dropdowns, and the list that is open
        Choices _choices;

        // its text inputs, and the one that is edited
        TextInputs _textInputs;

        // the editor of its bindings, and the one that is open
        BindingEditor _bindingEditor;

        // the editor of its colors, and the one that is open
        ColorEditor _colorEditor;

        // the editor of its transforms, and the one that is open
        TransformEditor _transformEditor;

        // its sections that fold, and whether each is folded
        Sections _sections;

        // its buttons, the confirmation one shows, and the results of their runs
        Buttons _buttons;

        // its hotkeys, and the one that waits for a key
        HotkeyRows _hotkeyRows;

        // the item that has the focus ring, and none, and whether the page is scrolled to it as it is drawn next
        const model::Item* _focused = nullptr;
        bool _scrollToFocused = false;
    };
}
