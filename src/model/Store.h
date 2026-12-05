#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "ConfigDefinition.h"

// The store of the settings model: the values of the mod that is selected, which the UI asks for and sets.
// See docs/design/model.md.

namespace mods_config::model
{
    /**
     * A value set in place of a setting's own for the game session, as by another mod, so a change of the setting is
     * saved but does nothing while it is there: who set it, by the name they gave, and its value as the setting's
     * control shows it, with its text for a value that is not of the setting. A choice that sets other settings has
     * their owners alone.
     */
    struct Override
    {
        std::string owner;
        std::optional<Value> value;
        std::string text;
    };

    /**
     * The value of a setting as its store has it now.
     */
    struct StoredValue
    {
        // in the type of its setting: a bool for a switcher, a float for a slider, and the value of the
        // chosen option for a stepper and a dropdown
        Value value;

        // false for a value that cannot be read or written: its row is disabled
        bool available = false;

        // the value is shown and edited, but is no value of its setting: one in a file that is not of its type,
        // outside its limits, of a length its text input does not allow, or no option of its choice, or one the
        // player set so, as a text that is no number. It is the value as it is read where that is of its type,
        // and the setting's default where it is not
        bool invalid = false;

        // why it is not available or is invalid, for the player. Empty for a storage the menu does not read yet
        std::string reason;

        // the overrides of an available value, the one in effect first: none for one that is not overridden
        std::vector<Override> overrides = {};
    };

    /**
     * A key of a hotkey, as MCM keeps it: a key's virtual-key code or a mouse button's code from 256, and the Shift (1),
     * Ctrl (2) and Alt (4) held with it. A code of 0 is no key.
     */
    struct HotkeyKey
    {
        std::uint32_t keyCode = 0;
        std::uint32_t modifiers = 0;

        bool operator==(const HotkeyKey&) const = default;
        auto operator<=>(const HotkeyKey&) const = default;
    };

    /**
     * What a key picked for a hotkey takes it from, which the player is asked about first: a control of the game, by its
     * name, which keeps the key too, another hotkey, by its name and its mod, which loses it, or another config spec's key
     * binding (`shared`), which keeps it too, as its mod reads its own file. With the key's own name.
     */
    struct HotkeyHolder
    {
        bool game = false;
        bool shared = false;
        std::string name;
        std::string modName;
        std::string keyName;
    };

    /**
     * What a run of an action did: whether it ran, whether it failed, as a function of a mod's DLL can, and the
     * message of its result, which can be none.
     */
    struct ActionResult
    {
        bool ran = false;
        bool failed = false;
        std::string message;
    };

    /**
     * The part of a store that only reads the selected mod's values, which the model's read-only helpers take:
     * conditions, search, text states, unsaved pages and the row view. Reading can fill a store's caches, but never
     * changes its session.
     */
    class StoreReader
    {
    public:
        virtual ~StoreReader() = default;

        /**
         * The value of a setting of the mod whose session it is.
         */
        virtual StoredValue value(const Setting& setting) = 0;

        /**
         * The value of the setting of an id, of the mod whose session it is. It is not available for an id
         * that no setting of the mod has.
         */
        virtual StoredValue valueById(std::string_view id) = 0;

        /**
         * Whether a setting is dirty: its value is not the one its session started with, or the last Save kept, and
         * waits for a Save, or is written already, which a Save keeps and a Discard writes back.
         */
        virtual bool isDirty(const Setting& setting) const = 0;

        /**
         * Whether the player picked another key for a hotkey than the one it has, which waits for a Save. False for a
         * store with no hotkeys.
         */
        virtual bool isHotkeyDirty(const Hotkey&) const
        {
            return false;
        }

        /**
         * When a change of a setting takes effect in its running mod, as its config spec says: unknown for an MCM
         * mod's. None for one that is not set, as a read-only one.
         */
        virtual std::optional<Applies> applies(const Setting& setting) const = 0;

        /**
         * The value of a state of the selected mod's client, by its name, which a `clientState` condition asks: not
         * available for a mod with no client, and while the client does not answer it.
         */
        virtual StoredValue clientState(std::string_view)
        {
            return {};
        }

        /**
         * The value of a setting of the game's INI, by its name, which a `gameIniSetting` condition and placeholder ask:
         * not available for a store whose mods cannot name one, and for a setting the game does not have.
         */
        virtual StoredValue gameIniSetting(std::string_view)
        {
            return {};
        }

        // what a key binding's warning says while another mod's key binding or MCM hotkey has its key too, as `Used by My
        // Mod: Open too.`. Empty for none, and for any other setting
        virtual std::string sharedKey(const Setting&)
        {
            return {};
        }

        // what a key binding's help line notes while its key is a control of the game too, as `Also the game's
        // Activate.`. Empty for none, and for any other setting
        virtual std::string gameKey(const Setting&)
        {
            return {};
        }

        // the same of an MCM hotkey's bound key
        virtual std::string hotkeyGameKey(const Hotkey&)
        {
            return {};
        }

        /**
         * Why a switcher that is off cannot be turned on: it would take more places than a section's `maxOn` has,
         * as `At most 8 can be on here. Turn one off first.` Empty for one that can, and for a store with no limits.
         */
        virtual std::string limitReason(const Setting&)
        {
            return {};
        }
    };

    /**
     * The values of the mod that is selected. The UI reads the definition to know what to draw, and asks the
     * store for every value: it never reads or writes a global, a file or a script property itself.
     */
    class Store : public StoreReader
    {
    public:
        virtual ~Store() = default;

        /**
         * Starts the editing session of a mod, as the mod is selected. It ends the session of the mod before it.
         */
        virtual void open(const Mod& mod) = 0;

        /**
         * Ends the editing session, as the mod is left for no other. Nothing with no session.
         */
        virtual void close() = 0;

        /**
         * The mod whose session it is was moved, as the menu sorts its mods again after another one is read: a store that
         * keeps the mod reads it at its new place from now on. Its pages and rows did not move.
         */
        virtual void modMoved(const Mod& /*mod*/)
        {}

        /**
         * Another page of the mod whose session it is is shown: a store reads the values it keeps in files again.
         */
        virtual void pageShown() = 0;

        /**
         * Reads into the rows of a mod the texts they take from the game: of the mod whose session it is after `open`
         * and after `pageShown`, and of every mod of its source as a search starts, which finds them by those texts.
         * It needs no session. Nothing for a store whose rows take none.
         */
        virtual void readTexts(Mod& /*mod*/)
        {}

        /**
         * Asks the mod's client for the rows of a page of the mod whose session it is that has `contentFromClient`, and
         * puts them in the page: as it is shown, and again while it is. Returns whether it asked, as the page has new rows
         * then, which point nowhere the old ones did. False for a store whose pages have their own rows.
         */
        virtual bool readPageContent(Mod& /*mod*/, Page& /*page*/)
        {
            return false;
        }

        /**
         * Sets the value of a setting. Returns whether it is set. A store that keeps a change for a Save sets a
         * value of the setting's type that is no value of it, as invalid.
         */
        virtual bool set(const Setting& setting, const Value& value) = 0;

        /**
         * The default of a setting, in the type of its value, which Reset sets as any other value is set.
         * None for a setting that has no default.
         */
        virtual std::optional<Value> defaultValue(const Setting& setting) = 0;

        /**
         * The options of a choice: its definition's, or the ones its store read in the game for one that
         * reads them there. None while that list cannot be read: its value is not available then, with the reason.
         */
        virtual const std::vector<Option>& options(const Setting& setting) const = 0;

        /**
         * How many settings of the session are dirty.
         */
        virtual std::size_t dirtyCount() const = 0;

        /**
         * Whether a change is written as it is set, as an MCM mod's is, so a script reads it before a Save, which then
         * only keeps it.
         */
        virtual bool writesChangesAtOnce() const
        {
            return false;
        }

        /**
         * How many dirty settings are invalid: the player set them to no value of theirs, and Save writes
         * nothing while there is one. An invalid value that was read, and not changed, is not counted.
         */
        virtual std::size_t invalidCount() const = 0;

        /**
         * How many dirty settings take effect after the game is restarted.
         */
        virtual std::size_t dirtyRestartCount() const = 0;

        /**
         * The last Save, until the next change, Discard or the end of the session: how many of the settings it
         * wrote take effect after the game is restarted. None while there is no such Save.
         */
        virtual std::optional<std::size_t> lastSave() const = 0;

        /**
         * How many settings of a mod that take effect after the game is restarted the Saves of this run of the
         * game wrote. Each counts once, also one that was set back and saved again: the store does not know
         * what the mod has read.
         */
        virtual std::size_t savedRestartCount(const Mod& mod) const = 0;

        /**
         * Writes the dirty settings, which are then clean: the values written are their new baseline. Returns
         * why, for a Save that does not write every one, as `showcase.toml cannot be written`. Nothing is
         * written while a dirty setting is invalid.
         */
        virtual std::expected<void, std::string> save() = 0;

        /**
         * Why the last Save did not write every dirty setting, until the next change, Save or Discard, or the
         * end of the session. Empty while there is none.
         */
        virtual std::string_view saveFailure() const = 0;

        /**
         * Takes back every pending value, so each setting has its baseline again and is clean.
         */
        virtual void discard() = 0;

        /**
         * Takes back the pending value of one setting, as its row's Discard does, so it has its baseline again and
         * is clean. Nothing for a setting that is clean.
         */
        virtual void discard(const Setting& setting) = 0;

        /**
         * The value a dirty setting has again as its change is discarded: its saved value, in the type of its value.
         * None for a setting that is clean, and for one whose saved value is not one of its type.
         */
        virtual std::optional<Value> savedValue(const Setting& setting) = 0;

        /**
         * The key a hotkey is bound to, as a text: its name, with the keys that are held with it, and the key the player
         * picked while one waits for a Save. It is not available for a hotkey its source does not have. A picked key
         * another hotkey holds has that as its reason.
         */
        virtual StoredValue hotkey(const Hotkey& hotkey) = 0;

        /**
         * Picks a key for a hotkey, which waits for a Save, as a setting's change does: no key clears it. The key it has
         * makes it clean again. Returns whether it is picked: not for a hotkey that is not available, and not by a store
         * with no hotkeys.
         */
        virtual bool setHotkey(const Hotkey&, HotkeyKey)
        {
            return false;
        }

        /**
         * What a key would take from if it were picked for a hotkey: a control of the game, or another hotkey. None for a
         * free key, for no key, and for a store with no hotkeys.
         */
        virtual std::optional<HotkeyHolder> hotkeyHolder(const Hotkey&, HotkeyKey)
        {
            return std::nullopt;
        }

        /**
         * Takes back the key picked for a hotkey, as its row's Discard does. Nothing for one that is clean.
         */
        virtual void discardHotkey(const Hotkey&)
        {}

        /**
         * The name of the key a dirty hotkey has again as its change is discarded. None for one that is clean.
         */
        virtual std::optional<std::string> savedHotkey(const Hotkey&)
        {
            return std::nullopt;
        }

        /**
         * What a key would take from if it were picked for a key binding, by its value as the binding keeps it, as a
         * hotkey's does: a control of the game, which keeps the key too, or another mod's hotkey, which loses it at the
         * Save. None for a free key, for no key, where it cannot be asked, and for a store with no key bindings.
         */
        virtual std::optional<HotkeyHolder> keyHolder(const Setting&, const Value&)
        {
            return std::nullopt;
        }

        /**
         * The page of the selected mod that is shown, after its session starts and as another is shown, which a store
         * tells its mod's client: the mod's front page for none.
         */
        virtual void showPage(const Page*)
        {}

        /**
         * The item of the selected mod whose row the ray is on, each frame of the panel, which a store tells its mod's
         * client as it changes: none for no row.
         */
        virtual void showPointed(const Item*)
        {}

        /**
         * Reads the values of the selected mod again, as its own UI can have changed them: a clean setting takes its
         * new value, and a pending one stays the player's. Nothing for a store that reads its values as they are asked.
         */
        virtual void readAgain()
        {}

        /**
         * A frame of the panel starts: a store asks the states of its mod's client again as they are next asked.
         */
        virtual void startFrame()
        {}

        /**
         * Why an action of the selected mod does not run, which its button's help line says: empty for one that runs,
         * or that the store does not know to be unable to. The UI tells an action the menu does not run, and one that
         * runs nothing, by itself.
         */
        virtual std::string notRunnable(const Action&) const
        {
            return {};
        }

        /**
         * Why a setting's change is not previewed as it is made, which is why it cannot be tuned in the world: empty for
         * one that is.
         */
        virtual std::string notPreviewed(const Setting&) const
        {
            return {};
        }

        /**
         * Runs an action. Returns whether it is run: not one the store does not run, and not one whose
         * target is not there, and what it did.
         */
        virtual ActionResult run(const Action& action) = 0;
    };
}
