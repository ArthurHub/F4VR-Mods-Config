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
#include "model/Keys.h"

namespace
{
    using namespace mods_config;

    // the least width of the box of a hotkey's key, in the panel's pixels: not a token of the design system
    constexpr float KEY_MIN_WIDTH = 96.0f;

    // the popup of the dialog that asks about a key something else holds
    constexpr auto CONFLICT_POPUP = "##hotkeyConflict";

    // Delete, which clears the key of the row the pointer is on
    constexpr std::uint32_t DELETE_KEY = 0x2E;

    // the right mouse button, which clears it too: the panel has no other use for it
    constexpr std::uint32_t RIGHT_MOUSE_BUTTON = 257;

    /**
     * Whether a key is the one a key setting has, by its virtual-key code: its value, or its saved one while it is dirty.
     */
    bool isOwnKey(const model::Setting& setting, model::Store& store, const std::uint32_t virtualKey)
    {
        const auto isKey = [&](const std::optional<model::Value>& value) {
            const auto* code = value ? std::get_if<int>(&*value) : nullptr;
            return code && model::virtualKeyOf(setting.valueOptions.keyCodes, *code) == virtualKey;
        };
        return isKey(store.value(setting).value) || isKey(store.savedValue(setting));
    }
}

namespace mods_config::ui
{
    /**
     * Draws the box of a key, whose right edge is at `right`: as wide as its name, at the least width, centered in it,
     * a button while it can be pressed and a frame else. While it waits for a key it says so, in the text's color, and
     * else the key is in the color of its value's look. Returns where the box starts on the left.
     */
    float drawKeyBox(const float right, const float top, const std::string_view name, const KeyBox& box)
    {
        const float boxWidth = (std::max)(KEY_MIN_WIDTH, std::ceil(controls::textWidth(name)) + look().space3 * 2.0f);
        const auto frame = controls::controlBox(right - boxWidth, top, boxWidth);
        if (box.editable) {
            controls::drawButtonFrame(frame, box.pointed || box.waiting, box.pointed && box.held);
        } else {
            controls::drawFrame(frame);
        }
        controls::drawTextIn(frame, name, box.waiting ? ImGui::GetColorU32(ImGuiCol_Text) : valueColor(box.look), 0.5f);
        return frame.Min.x;
    }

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
        // a right click or Del on a row that does not wait clears its key
        if (editable && row.pointed && _waiting != &hotkey && clearPressed() && store->setHotkey(hotkey, {})) {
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
                _waitingKey = nullptr;
                _refused.clear();
            }
            stored = store->hotkey(hotkey);
        }

        const bool waiting = _waiting == &hotkey;
        const bool pending = stored.available && store->isHotkeyDirty(hotkey);
        key = std::get_if<std::string>(&stored.value);
        const std::string_view name = waiting ? WAITING_FOR_KEY : key ? std::string_view(*key) : "None";
        const bool held = pending && !stored.reason.empty();

        controls::drawRowState();
        ImGui::BeginDisabled(!editable);
        const float boxLeft = drawKeyBox(slotBox.Min.x - look().space2,
            pos.y,
            name,
            { .editable = editable, .pointed = row.pointed && !onSlot, .held = row.held, .waiting = waiting, .look = pending ? ValueLook::Pending : ValueLook::Saved });
        ui::drawLabel(pos,
            boxLeft - look().space3,
            hotkey.text,
            hotkey.textRuns,
            { .pending = pending, .applies = model::Applies::Unknown, .mark = held ? controls::Mark::Warning : controls::Mark::None },
            query);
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
            if (key && *key != "None") {
                pointed.help += std::format(" {}", CLEAR_KEY_HELP);
            }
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
            if (!model::isBindableKey(press.keyCode)) {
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
     * Whether the key of the row the pointer is on is cleared in this frame: by a right click, or by Del while no text is
     * typed, which it would delete in.
     */
    bool HotkeyRows::clearPressed() const
    {
        const bool typing = ImGui::GetIO().WantTextInput;
        return std::ranges::any_of(_input.presses, [typing](const model::HotkeyKey& press) {
            return press.keyCode == RIGHT_MOUSE_BUTTON || (press.keyCode == DELETE_KEY && !typing);
        });
    }

    /**
     * Edits the key of a key setting, as a hotkey's box does: a press on its row waits for the next key pressed, which
     * is taken in a later frame, also while the row is scrolled out, and a right click or Del while the pointer is on a
     * row that does not wait clears its key. A row that cannot be edited stops waiting, and its dialog closes. Returns whether a press or a
     * key acted.
     */
    bool HotkeyRows::editKey(const model::Setting& setting, model::Store* store, const bool editable, const bool pressed, const bool pointed)
    {
        if (!editable || !store) {
            if (_waitingKey == &setting) {
                _waitingKey = nullptr;
                _refused.clear();
            }
            if (_asking && _asking->setting == &setting) {
                _asking.reset();
            }
            return false;
        }
        if (pressed) {
            _waiting = nullptr;
            _waitingKey = &setting;
            _refused.clear();
            return true;
        }
        if (_waitingKey != &setting && pointed && clearPressed()) {
            const auto value = store->value(setting).value;
            const auto* code = std::get_if<int>(&value);
            return code && *code != 0 && store->set(setting, model::Value(0));
        }
        return _waitingKey == &setting && takeKey(setting, *store);
    }

    /**
     * Takes the first key of the frame a waiting key setting takes, which ends the wait: into the store, or into the
     * dialog first where a control of the game or another mod's hotkey holds it. Its own key is taken as it is. The Shift,
     * Ctrl and Alt held are left out, as a key has none, and a modifier alone and Esc are passed over. A key with no code
     * of the setting's kind and the menu's open key are refused with why. Returns whether a key was taken.
     */
    bool HotkeyRows::takeKey(const model::Setting& setting, model::Store& store)
    {
        for (const auto& press : _input.presses) {
            if (!model::isBindableKey(press.keyCode)) {
                continue;
            }
            const auto code = model::keyCodeOf(setting.valueOptions.keyCodes, press.keyCode);
            if (!code) {
                _refused = std::format("{} has no scan code, so it can't be this key. Press another.", model::keyName(press.keyCode));
                continue;
            }
            const bool own = isOwnKey(setting, store, press.keyCode);
            if (press.keyCode == _input.openKey && !own) {
                _refused = std::format("{} opens this menu, so it can't be this key. Press another.", _input.openKeyName);
                continue;
            }
            _waitingKey = nullptr;
            _refused.clear();
            if (auto holder = own ? std::nullopt : store.keyHolder(setting, *code)) {
                _asking = Asking{ .hotkey = nullptr, .setting = &setting, .key = {}, .code = *code, .holder = std::move(*holder) };
            } else {
                store.set(setting, model::Value(*code));
            }
            return true;
        }
        return false;
    }

    /**
     * What the help line says of a key setting while its row waits for a key: why the last key was refused, or what to
     * press. Empty while it does not wait.
     */
    std::string HotkeyRows::keyHelp(const model::Setting& setting) const
    {
        if (_waitingKey != &setting) {
            return {};
        }
        return !_refused.empty() ? _refused : std::string("Press the key to bind. Esc cancels.");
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
        if (!_waiting && !_waitingKey) {
            return false;
        }
        _waiting = nullptr;
        _waitingKey = nullptr;
        _refused.clear();
        return true;
    }

    /**
     * Forgets the row that waits, as another page is shown.
     */
    void HotkeyRows::reset()
    {
        _waiting = nullptr;
        _waitingKey = nullptr;
        _refused.clear();
        _asking.reset();
    }

    /**
     * The dialog that asks about a key a control of the game or another hotkey holds, as MCM's menu asks: a warning
     * dialog, in red, with what holds the key on lines of its own in amber. For the game's control, `Bind anyway`, as the control
     * keeps the key too, and for another hotkey, `Replace`, as it loses the key at the Save. Its confirming button picks
     * the key for the hotkey or the key setting, and Cancel, as Back, leaves its key as it was. Shown while a key is
     * asked about.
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
        if (pressed == 0 && _asking->setting) {
            store->set(*_asking->setting, model::Value(_asking->code));
        } else if (pressed == 0) {
            store->setHotkey(*_asking->hotkey, _asking->key);
        }
        _asking.reset();
        ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
        return true;
    }
}
