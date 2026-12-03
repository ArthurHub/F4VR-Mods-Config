#include "RowView.h"

#include "Choices.h"
#include "PageRows.h"
#include "model/Conditions.h"
#include "model/SettingValues.h"

namespace
{
    using namespace mods_config;

    // the build's game: a setting of the other game only is only shown
#ifdef ENABLE_FALLOUT_VR
    constexpr auto THIS_GAME = model::OnlyIn::Vr;
#else
    constexpr auto THIS_GAME = model::OnlyIn::Flat;
#endif

    /**
     * The store's default of a setting when its control can show it: a choice's must be one of its options, and a
     * slider needs a range. Unsupported values have none either.
     */
    std::optional<model::Value> shownDefault(const model::Setting& setting, model::Store& store)
    {
        auto value = store.defaultValue(setting);
        if (!value) {
            return std::nullopt;
        }
        const bool shown = model::isChoice(setting.type)
                               ? ui::chosenOption(store.options(setting), { .value = *value, .available = true, .reason = {} }).has_value()
                               : model::isControlValue(setting.type, *value) && (setting.type != model::SettingType::Slider || setting.valueOptions.max > setting.valueOptions.min);
        return shown ? value : std::nullopt;
    }
}

namespace mods_config::ui
{
    /**
     * How the row of a setting looks now, read from its store. With no store nothing is available, so the row
     * shows no value, cannot be edited and has no Reset.
     */
    RowView rowViewOf(const model::Setting& setting, model::Store* store)
    {
        RowView view;
        view.stored = store ? store->value(setting) : model::StoredValue{};
        view.limit = store ? store->limitReason(setting) : std::string();
        view.enabled = (!setting.enabledWhen || model::holds(*setting.enabledWhen, store)) && view.limit.empty();
        view.otherGameOnly = setting.onlyIn != THIS_GAME ? setting.onlyIn : model::OnlyIn::Any;
        view.readOnly = setting.readOnly || view.otherGameOnly != model::OnlyIn::Any;
        view.editable = view.stored.available && view.enabled && !view.readOnly;
        view.dirty = view.stored.available && store->isDirty(setting);
        view.look = view.stored.invalid ? ValueLook::Invalid : view.dirty ? ValueLook::Pending : ValueLook::Saved;
        view.warning = view.stored.invalid ? std::string_view() : warningOf(setting.warnings, store);
        // an overridden setting's change takes effect when the override ends, which the help line says instead
        view.applies = view.dirty && view.stored.overrides.empty() ? store->applies(setting) : std::nullopt;
        view.sharedKey = store && setting.type == model::SettingType::KeyBinding ? store->sharedKey(setting) : std::string();
        view.gameKey = store && setting.type == model::SettingType::KeyBinding ? store->gameKey(setting) : std::string();
        // a control of the game the key is too is marked while the change is pending, as an MCM hotkey's picked key is
        const bool gameKeyPending = view.dirty && !view.gameKey.empty();
        view.mark = view.stored.invalid                                                                                    ? controls::Mark::Error
                    : !view.warning.empty() || !view.stored.overrides.empty() || !view.sharedKey.empty() || gameKeyPending ? controls::Mark::Warning
                                                                                                                           : controls::Mark::None;
        view.resetValue = view.stored.available ? shownDefault(setting, *store) : std::nullopt;
        view.resets = view.editable && !view.dirty && view.resetValue && (view.stored.invalid || !model::sameValue(view.stored.value, *view.resetValue));
        return view;
    }
}
