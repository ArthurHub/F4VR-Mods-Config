#include "HotkeyRows.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <string_view>

#include <imgui.h>
#include <imgui_internal.h>

#include "Drawing.h"
#include "PageRows.h"
#include "Theme.h"

namespace
{
    using namespace mods_config;

    // the least width of the box of a hotkey's key, in the panel's pixels: not a token of the design system
    constexpr float KEY_MIN_WIDTH = 96.0f;

    // what the box says while it waits for a key
    constexpr std::string_view WAITING_TEXT = "Press a key...";

    // the codes of the keys a hotkey takes beside the keyboard's: mouse buttons 3 to 8, as MCM's menu takes them. The left
    // and right buttons press the panel, and the wheel scrolls it
    constexpr std::uint32_t FIRST_MOUSE_BUTTON = 258;
    constexpr std::uint32_t LAST_MOUSE_BUTTON = 263;
    constexpr std::uint32_t KEYBOARD_KEYS = 256;

    // Esc, which is Back and cancels the wait
    constexpr std::uint32_t ESCAPE = 0x1B;

    // the popup of the dialog that asks about a key something else holds
    constexpr auto CONFLICT_POPUP = "##hotkeyConflict";

    /**
     * Whether a key is Shift, Ctrl or Alt, of either side, which are held with a hotkey's key and are none alone.
     */
    bool isModifier(const std::uint32_t keyCode)
    {
        return (keyCode >= 0x10 && keyCode <= 0x12) || (keyCode >= 0xA0 && keyCode <= 0xA5);
    }

    /**
     * Whether a hotkey takes a key: a key of the keyboard but Esc and a modifier, or mouse button 3 to 8.
     */
    bool isBindable(const std::uint32_t keyCode)
    {
        if (keyCode < KEYBOARD_KEYS) {
            return keyCode != 0 && keyCode != ESCAPE && !isModifier(keyCode);
        }
        return keyCode >= FIRST_MOUSE_BUTTON && keyCode <= LAST_MOUSE_BUTTON;
    }
}

namespace mods_config::ui
{
    /**
     * The row of a hotkey at the cursor: its text, and the key it is bound to in a box as wide as its name, where a
     * control ends, with its slot after it. A hotkey with no key says `None`, and a picked key is pending, in amber, with
     * the warning mark while another hotkey holds it.
     * While a key can be bound, a press on the box waits for the next key pressed, a press on the slot discards the
     * picked key or clears the key, and the keys of this frame are taken here, also while the row is scrolled out. Else
     * the row is disabled, as a row that cannot be edited is, with the look of a row under the ray for its help.
     * With a query, where it matches the text is underlined.
     * Returns the row the ray is on, for the help line.
     */
    std::optional<PointedRow> HotkeyRows::draw(const model::Hotkey& hotkey, model::Store* store, bool& pressActed, const model::SearchQuery* query)
    {
        const auto pos = ImGui::GetCursorScreenPos();
        const float width = controls::rowWidth();
        auto stored = store ? store->hotkey(hotkey) : model::StoredValue{};
        const bool editable = stored.available && _input.bindable;
        const auto row = controls::addRow(editable);
        if (_waiting == &hotkey && !editable) {
            _waiting = nullptr;
        }
        if (_asking && _asking->hotkey == &hotkey && !editable) {
            _asking.reset();
        }
        if (_waiting == &hotkey && takeKey(hotkey, *store)) {
            pressActed = true;
            stored = store->hotkey(hotkey);
        }
        if (!row.shown) {
            return std::nullopt;
        }

        const bool dirty = stored.available && store->isHotkeyDirty(hotkey);
        const auto* key = std::get_if<std::string>(&stored.value);
        const bool hasKey = key && *key != "None";
        const auto& io = ImGui::GetIO();
        const auto slotBox = controls::controlBox(pos.x + width - look().controlHeight, pos.y, look().controlHeight);
        const bool hasSlot = editable && (dirty || hasKey);
        const bool onSlot = hasSlot && row.pointed && io.MousePos.x >= slotBox.Min.x - look().space1;
        const bool slotHeld = onSlot && io.MouseClickedPos[ImGuiMouseButton_Left].x >= slotBox.Min.x - look().space1;

        if (editable && row.pressed) {
            pressActed = true;
            if (slotHeld) {
                _waiting = nullptr;
                if (dirty) {
                    store->discardHotkey(hotkey);
                } else {
                    store->setHotkey(hotkey, {});
                }
            } else if (!onSlot) {
                _waiting = &hotkey;
                _refused.clear();
            }
            stored = store->hotkey(hotkey);
        }

        const bool waiting = _waiting == &hotkey;
        const bool pending = stored.available && store->isHotkeyDirty(hotkey);
        key = std::get_if<std::string>(&stored.value);
        const std::string_view name = waiting ? WAITING_TEXT : key ? std::string_view(*key) : "None";
        const float boxWidth = (std::max)(KEY_MIN_WIDTH, std::ceil(controls::textWidth(name)) + look().space3 * 2.0f);
        const auto box = controls::controlBox(slotBox.Min.x - look().space2 - boxWidth, pos.y, boxWidth);
        const bool held = pending && !stored.reason.empty();

        controls::drawRowState();
        ImGui::BeginDisabled(!editable);
        ui::drawLabel(pos,
            box.Min.x - look().space3,
            hotkey.text,
            hotkey.textRuns,
            { .pending = pending, .applies = model::Applies::Unknown, .mark = held ? controls::Mark::Warning : controls::Mark::None },
            query);
        if (editable) {
            controls::drawButtonFrame(box, (row.pointed && !onSlot) || waiting, row.pointed && !onSlot && row.held);
        } else {
            controls::drawFrame(box);
        }
        controls::drawTextIn(box, name, waiting ? ImGui::GetColorU32(ImGuiCol_Text) : valueColor(pending ? ValueLook::Pending : ValueLook::Saved), 0.5f);
        if (hasSlot) {
            controls::drawButtonFrame(slotBox, onSlot, onSlot && slotHeld && row.held);
            if (pending) {
                controls::drawUndoIcon(slotBox.GetCenter());
            } else {
                controls::drawIcon(controls::Icon::Cross, slotBox.GetCenter(), ImGui::GetColorU32(ImGuiCol_Text));
            }
        }
        ImGui::EndDisabled();

        if (!row.pointed) {
            return std::nullopt;
        }
        PointedRow pointed{ .text = hotkey.text, .help = {} };
        if (!stored.available) {
            pointed.help = std::move(stored.reason);
        } else if (!editable) {
            pointed.help = readOnlyHelp({}, _input.notBindable.empty() ? hotkey.help : std::format("{} {}", _input.notBindable, hotkey.help));
        } else if (waiting) {
            pointed.invalid = !_refused.empty();
            pointed.help = !_refused.empty()          ? _refused
                           : hotkey.allowModifierKeys ? "Press the key to bind, with Shift, Ctrl or Alt held as you like. Esc cancels."
                                                      : "Press the key to bind. Esc cancels.";
        } else if (onSlot) {
            const auto saved = store->savedHotkey(hotkey);
            pointed.help = pending ? std::format("Discard the change, back to {}.", saved.value_or("None")) : std::string("Clear the key: the hotkey has none.");
        } else if (held) {
            pointed.help = std::format("{} {}", stored.reason, hotkey.help);
        } else {
            pointed.help = hotkey.help.empty() ? std::string("Press to pick its key.") : hotkey.help;
        }
        return pointed;
    }

    /**
     * Takes the first key of the frame a waiting hotkey takes, with the Shift, Ctrl and Alt held unless it disallows
     * them, which ends the wait: into the store, or into the dialog first where a control of the game or another hotkey
     * holds it. A modifier alone and Esc, which Back cancels with, are passed over, and the menu's open key is refused with
     * why. Returns whether a key was taken.
     */
    bool HotkeyRows::takeKey(const model::Hotkey& hotkey, model::Store& store)
    {
        for (const auto& press : _input.presses) {
            if (!isBindable(press.keyCode)) {
                continue;
            }
            if (press.keyCode == _input.openKey) {
                _refused = std::format("{} opens this menu, so it can't be a hotkey's key. Press another.", _input.openKeyName);
                continue;
            }
            const model::HotkeyKey key{ .keyCode = press.keyCode, .modifiers = hotkey.allowModifierKeys ? press.modifiers : 0 };
            _waiting = nullptr;
            _refused.clear();
            if (auto holder = store.hotkeyHolder(hotkey, key)) {
                _asking = Asking{ .hotkey = &hotkey, .key = key, .holder = std::move(*holder) };
            } else {
                store.setHotkey(hotkey, key);
            }
            return true;
        }
        return false;
    }

    /**
     * Back: a row that waits for a key stops waiting. Returns whether one did.
     */
    bool HotkeyRows::cancel()
    {
        if (_asking) {
            _asking.reset();
            return true;
        }
        if (!_waiting) {
            return false;
        }
        _waiting = nullptr;
        _refused.clear();
        return true;
    }

    /**
     * Forgets the row that waits, as another page is shown.
     */
    void HotkeyRows::reset()
    {
        _waiting = nullptr;
        _refused.clear();
        _asking.reset();
    }

    /**
     * The dialog that asks about a key a control of the game or another hotkey holds, as MCM's menu asks: a warning
     * dialog, in red, with what holds the key on lines of its own in amber. For the game's control, `Bind anyway`, as the control
     * keeps the key too, and for another hotkey, `Replace`, as it loses the key at the Save. Its confirming button picks
     * the key for the hotkey, and Cancel, as Back, leaves the hotkey's key as it was. Shown while a key is asked about.
     * Returns whether a press answered it.
     */
    bool HotkeyRows::drawDialog(model::Store* store)
    {
        if (_asking && !store) {
            _asking.reset();
        }
        if (!controls::beginDialog(CONFLICT_POPUP, _asking.has_value(), controls::Tone::Error)) {
            return false;
        }
        const auto& holder = _asking->holder;
        if (holder.game) {
            controls::dialogTitle("Key used by the game", controls::Tone::Error);
            controls::dialogText(std::format("{} is the game's key for:", holder.keyName));
            controls::dialogHighlight(holder.name, controls::Tone::Warning);
            controls::dialogText("Binding will result in both actions being performed.");
        } else {
            controls::dialogTitle("Key held by another hotkey", controls::Tone::Error);
            controls::dialogText(std::format("{} is used by the mod:", holder.keyName));
            controls::dialogHighlight(holder.modName, controls::Tone::Warning);
            controls::dialogText("for:");
            controls::dialogHighlight(holder.name, controls::Tone::Warning);
            controls::dialogText("Replacing will unbind the other hotkey.");
        }

        const std::array buttons{ controls::DialogButton{ .label = holder.game ? "Bind anyway" : "Replace", .look = controls::ButtonLook::Danger },
            controls::DialogButton{ .label = "Cancel", .look = controls::ButtonLook::Quiet } };
        const int pressed = controls::dialogButtons(buttons);
        if (pressed < 0) {
            ImGui::EndPopup();
            return false;
        }
        if (pressed == 0) {
            store->setHotkey(*_asking->hotkey, _asking->key);
        }
        _asking.reset();
        ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
        return true;
    }
}
