#include "ConfigSpecStore.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <expected>
#include <format>
#include <memory>
#include <ranges>
#include <span>
#include <unordered_set>
#include <variant>
#include <vector>

#include "GameActions.h"
#include "GameValues.h"
#include "IniFile.h"
#include "PageContentReader.h"
#include "TomlFile.h"
#include "core/common/CommonUtils.h"
#include "core/perf/Perf.h"
#include "mcm/McmKeybindCalls.h"
#include "model/ActivationSpheres.h"
#include "model/Colors.h"
#include "model/FileChoices.h"
#include "model/Haptics.h"
#include "model/InputBindings.h"
#include "model/Keys.h"
#include "model/ModSummary.h"
#include "model/OptionSets.h"
#include "model/SessionEvents.h"
#include "model/SettingValues.h"
#include "model/Transforms.h"

using namespace mods_config;

namespace
{
    /**
     * A value of a choice of files as its option has it, for a value that names one of its files in another way, as
     * with other separators, another case or no `data\`: the option's value is the default's form of it. Any other
     * value as it is.
     */
    model::Value asFileOption(const model::Setting& setting, const std::vector<model::Option>& options, model::Value value)
    {
        const auto* text = std::get_if<std::string>(&value);
        if (!setting.valueOptions.folderOptions || !text) {
            return value;
        }
        const auto found = model::findFileOption(options, *setting.valueOptions.folderOptions, *text);
        return found ? options[*found].value : value;
    }

    /**
     * A value as a reason shows it: a text in quotes, and a number as short as it can be written.
     */
    std::string valueText(const model::Value& value)
    {
        if (const auto* on = std::get_if<bool>(&value)) {
            return *on ? "true" : "false";
        }
        if (const auto* whole = std::get_if<int>(&value)) {
            return std::format("{}", *whole);
        }
        if (const auto* number = std::get_if<float>(&value)) {
            return std::format("{}", *number);
        }
        return std::format("\"{}\"", std::get<std::string>(value));
    }

    /**
     * The path of a config spec's file from its root, as written in its config spec.
     */
    std::filesystem::path filePath(const model::File& file)
    {
        return std::filesystem::path(std::u8string(file.path.begin(), file.path.end()));
    }

    /**
     * A path as the menu compares one with another: absolute, normal, with the separators of Windows and in lower case,
     * as Windows matches a file's name with no regard to case.
     */
    std::string comparablePath(const std::filesystem::path& path)
    {
        std::error_code error;
        const auto text = std::filesystem::absolute(path, error).lexically_normal().make_preferred().u8string();
        return common::str_tolower(std::string(text.begin(), text.end()));
    }

    /**
     * Whether a path is in a folder, or in a folder in it.
     */
    bool isInFolder(const std::filesystem::path& path, const std::filesystem::path& folder)
    {
        auto folderText = comparablePath(folder);
        if (!folderText.ends_with('\\')) {
            folderText += '\\';
        }
        return comparablePath(path).starts_with(folderText);
    }

    /**
     * A key binding's value as MCM keeps a key: its F4SE code and its Shift, Ctrl and Alt. None for no key, for a value
     * that is no key binding, and for a chord, which MCM has none of.
     */
    std::optional<model::HotkeyKey> mcmKeyOf(const model::Setting& setting, const model::Value& value)
    {
        const auto combo = model::keyComboOf(setting.valueOptions.keyCodes, value);
        if (!combo || combo->key == 0 || !combo->held.empty()) {
            return std::nullopt;
        }
        return model::HotkeyKey{ .keyCode = combo->key, .modifiers = combo->modifiers };
    }

    /**
     * The name of a config spec's file, which names it in a reason, as a reason of its file does.
     */
    std::string fileName(const model::File& file)
    {
        const auto name = filePath(file).filename().u8string();
        return { name.begin(), name.end() };
    }

    /**
     * A value of the type a setting keeps, as its control has it: a slider has a number, also for a whole
     * number, a text input that takes a number has the text of it, a binding has its table's text and a haptic its
     * pattern's name as the framework writes them, a color and a transform their table's text with the keys it has, each
     * of the three its line in an INI file, and a dropdown of an activation sphere's key the option of a word the
     * framework reads.
     * None for a value its control does not show: a switcher of anything but true or false, a slider of a text, a key of
     * anything but a whole number, and a binding, a haptic, a color and a transform of anything but a text.
     */
    std::optional<model::Value> controlValue(const model::Setting& setting, const model::Value& stored)
    {
        switch (setting.type) {
        case model::SettingType::Switcher:
            if (std::holds_alternative<bool>(stored)) {
                return stored;
            }
            break;
        case model::SettingType::Slider:
            if (const auto* whole = std::get_if<int>(&stored)) {
                return static_cast<float>(*whole);
            }
            if (std::holds_alternative<float>(stored)) {
                return stored;
            }
            break;
        case model::SettingType::Stepper:
        case model::SettingType::Dropdown:
            if (const auto* text = std::get_if<std::string>(&stored); text && setting.valueOptions.sphereWords != model::SphereWords::None) {
                return model::canonicalSphereWord(setting.valueOptions.sphereWords, setting.valueOptions.options, *text);
            }
            return stored;
        case model::SettingType::KeyBinding:
            // a code, or the text of a key with its modifiers, as its value type keeps it
            if (setting.valueType == model::StoredType::String ? std::holds_alternative<std::string>(stored) : std::holds_alternative<int>(stored)) {
                return model::canonicalValue(setting.type, setting.tableForm, stored);
            }
            break;
        case model::SettingType::TextInput:
            if (const auto* whole = std::get_if<int>(&stored)) {
                return std::format("{}", *whole);
            }
            if (const auto* number = std::get_if<float>(&stored)) {
                return std::format("{}", *number);
            }
            return stored;
        case model::SettingType::InputBinding:
        case model::SettingType::Haptic:
        case model::SettingType::Color:
        case model::SettingType::Transform:
            return model::canonicalValue(setting.type, setting.tableForm, stored);
        }
        return std::nullopt;
    }

    /**
     * A value of the type a setting keeps, as its control has it (`controlValue`), and as its option has it for a
     * choice of files (`asFileOption`).
     */
    std::optional<model::Value> controlValue(const model::Setting& setting, const std::vector<model::Option>& options, const model::Value& stored)
    {
        auto value = controlValue(setting, stored);
        return value ? std::optional(asFileOption(setting, options, std::move(*value))) : std::nullopt;
    }

    /**
     * A value of a type that is no value in particular: false, 0, and an empty text.
     */
    model::Value zeroOf(const model::StoredType type)
    {
        switch (type) {
        case model::StoredType::Bool:
            return false;
        case model::StoredType::Int:
            return 0;
        case model::StoredType::Float:
            return 0.0f;
        case model::StoredType::String:
            break;
        }
        return std::string();
    }

    /**
     * The value a setting shows while it has none of its own: its default, or else its least, the first of its
     * options, or the zero of its type.
     */
    model::Value noneValue(const model::Setting& setting, const std::vector<model::Option>& options)
    {
        if (setting.defaultValue) {
            if (auto value = controlValue(setting, options, *setting.defaultValue)) {
                return std::move(*value);
            }
        }
        if (setting.type == model::SettingType::Slider) {
            return setting.valueOptions.min;
        }
        if (model::isChoice(setting.type) && !options.empty()) {
            return options.front().value;
        }
        return controlValue(setting, zeroOf(setting.valueType)).value_or(zeroOf(setting.valueType));
    }

    /**
     * A value the player sets, as its control has it, if it is of the type its control shows: a bool of a
     * switcher, a number of a slider, a value of its type of a choice, a whole number of a key, and a text of a text input. A number of
     * a whole number setting is the nearest whole number, and the text of a number is written as short as it
     * can be. None for a value of another type. It can still be no value of its setting (`model::valueProblem`).
     */
    std::optional<model::Value> typedValue(const model::Setting& setting, const model::Value& value)
    {
        switch (setting.type) {
        case model::SettingType::Switcher:
            if (std::holds_alternative<bool>(value)) {
                return value;
            }
            break;
        case model::SettingType::Slider:
            if (const auto* number = std::get_if<float>(&value)) {
                return setting.valueType == model::StoredType::Int ? std::round(*number) : *number;
            }
            break;
        case model::SettingType::Stepper:
        case model::SettingType::Dropdown:
            if (value.index() == zeroOf(setting.valueType).index()) {
                return value;
            }
            break;
        case model::SettingType::KeyBinding:
            if (value.index() == zeroOf(setting.valueType).index()) {
                return model::canonicalValue(setting.type, setting.tableForm, value);
            }
            break;
        case model::SettingType::TextInput:
            if (const auto* text = std::get_if<std::string>(&value); text && model::isNumberField(setting)) {
                if (const auto number = model::fieldNumber(setting.valueType, *text)) {
                    return setting.valueType == model::StoredType::Int ? std::format("{}", static_cast<int>(*number)) : std::format("{}", *number);
                }
                return value;
            } else if (text) {
                return value;
            }
            break;
        case model::SettingType::InputBinding:
        case model::SettingType::Haptic:
        case model::SettingType::Color:
        case model::SettingType::Transform:
            return model::canonicalValue(setting.type, setting.tableForm, value);
        }
        return std::nullopt;
    }

    /**
     * Why a value the player set is no value of its setting, for the help line: the value and what is wrong
     * with it, as `Invalid: 12 is not from 1 to 9.` A text of a text input is `the text`, as it can be long, and a
     * binding has the framework's reason alone, as its row shows its text, as a haptic has its own. Empty for a value
     * that is one.
     */
    std::string typedReason(const model::Setting& setting, const std::vector<model::Option>& options, const model::Value& value)
    {
        const auto problem = model::valueProblem(setting, options, value);
        if (problem.empty()) {
            return {};
        }
        if (model::isFrameworkType(setting.type)) {
            return common::formatText("storeReason.invalid", problem);
        }
        const auto* text = std::get_if<std::string>(&value);
        const bool isText = setting.type == model::SettingType::TextInput && !model::isNumberField(setting);
        const auto shown = isText ? common::text("storeReason.theText") : model::isNumberField(setting) && model::fieldNumber(setting.valueType, *text) ? *text : valueText(value);
        return common::formatText("storeReason.invalidValue", shown, problem);
    }

    /**
     * A value as its file keeps it, in the type of its setting, from the value its control has: the number of
     * a slider of a whole number is the whole number, and the text of a text input that takes a number is
     * that number. The value is one of the setting, as a pending value is.
     */
    model::Value storedValue(const model::Setting& setting, const model::Value& value)
    {
        if (setting.type == model::SettingType::Slider && setting.valueType == model::StoredType::Int) {
            return static_cast<int>(std::round(std::get<float>(value)));
        }
        if (!model::isNumberField(setting)) {
            return value;
        }
        const auto& text = std::get<std::string>(value);
        if (setting.valueType == model::StoredType::Int) {
            int whole = 0;
            std::from_chars(text.data(), text.data() + text.size(), whole);
            return whole;
        }
        float number = 0.0f;
        std::from_chars(text.data(), text.data() + text.size(), number);
        return number;
    }

    /**
     * Why a value in a file, as its control has it, is not one of its setting, as `model::valueProblem` says. Empty for
     * a value that is one. It names the value by its path and its file, as a reason of its file does, but for a
     * binding, which has the framework's reason alone, as its row shows its text, and a haptic, which names its text.
     */
    std::string invalidReason(const model::Setting& setting, const std::vector<model::Option>& options, const model::Value& value, const std::string& path, const std::string& file)
    {
        const auto problem = model::valueProblem(setting, options, value);
        if (problem.empty()) {
            return {};
        }
        if (model::isFrameworkType(setting.type)) {
            return common::formatText("storeReason.invalid", problem);
        }
        return common::formatText("storeReason.invalidInFile", path, valueText(value), file, problem);
    }

    /**
     * Whether a setting is kept in the game, in a global or in a property of a script, which the game keeps
     * in the save.
     */
    bool isInGame(const model::Storage& storage)
    {
        return std::holds_alternative<model::GlobalStorage>(storage) || std::holds_alternative<model::PropertyStorage>(storage);
    }

    /**
     * A form as a config spec names it, by its plugin and its id in hex: `Fallout4.esm|38`.
     */
    std::string formText(const std::string& plugin, const std::uint32_t formId)
    {
        return std::format("{}|{:X}", plugin, formId);
    }

    /**
     * The value a setting's mod's client is told a setting had before its change, in the setting's type: its baseline,
     * or its default where its file has no value of its type, and else the value it has now, which is stored.
     */
    model::Value clientBaseline(const model::Setting& setting, const std::optional<model::Value>& baseline, const model::Value& stored)
    {
        return baseline ? storedValue(setting, *baseline) : setting.defaultValue.value_or(stored);
    }

    /**
     * A global, a property or a state of the mod's client as a reason names it: `the global Fallout4.esm|38`.
     */
    std::string gameName(const model::Storage& storage)
    {
        if (const auto* global = std::get_if<model::GlobalStorage>(&storage)) {
            return "the global " + formText(global->plugin, global->formId);
        }
        if (const auto* state = std::get_if<model::ClientStateStorage>(&storage)) {
            return std::format("the state {} of its mod's client", state->name);
        }
        const auto& property = std::get<model::PropertyStorage>(storage);
        return std::format("the property {} of {}", property.name, formText(property.plugin, property.formId));
    }

    /**
     * Where a setting that is saved keeps its value, as a key that stays the same as its config spec is read
     * again: the name of its file in the config spec with its path, or its global, its property or its state.
     */
    std::string storageKey(const model::Setting& setting)
    {
        const auto* file = std::get_if<model::FileStorage>(&setting.storage);
        if (!file) {
            return gameName(setting.storage);
        }
        auto key = file->file;
        for (const auto& name : file->path) {
            key += '/' + name;
        }
        return key;
    }

    /**
     * Whether a value is of the type a setting keeps, as a client gives it: no number is cast, so a whole number is no
     * value of a float.
     */
    bool isOfType(const model::Value& value, const model::StoredType type)
    {
        switch (type) {
        case model::StoredType::Bool:
            return std::holds_alternative<bool>(value);
        case model::StoredType::Int:
            return std::holds_alternative<int>(value);
        case model::StoredType::Float:
            return std::holds_alternative<float>(value);
        case model::StoredType::String:
            break;
        }
        return std::holds_alternative<std::string>(value);
    }

    /**
     * The value a setting keeps in the game now, in the type of its value, or why it is not available, as
     * `the global MyMod.esp|800 is not in the game`: its global or its property is not in the game, or keeps
     * no value of the setting's type, as a global, which keeps a number, does not for a setting of a text.
     */
    std::expected<model::Value, std::string> readGame(const model::Setting& setting)
    {
        std::optional<model::Value> read;
        if (const auto* global = std::get_if<model::GlobalStorage>(&setting.storage)) {
            if (const auto number = getGlobal(*global)) {
                read = *number;
            }
        } else {
            read = getProperty(std::get<model::PropertyStorage>(setting.storage));
        }
        if (!read) {
            return std::unexpected(std::format("{} is not in the game", gameName(setting.storage)));
        }
        auto typed = model::asStoredType(*read, setting.valueType);
        if (!typed) {
            return std::unexpected(std::format("{} is {}, which is no value of the setting's valueType", gameName(setting.storage), valueText(*read)));
        }
        return std::move(*typed);
    }

    /**
     * Writes a value into the game, where a storage keeps it, in the type of its setting's value: a global
     * keeps a number, which is 1 and 0 for a bool. Returns false for a global or a property that is not in the
     * game.
     */
    bool writeGame(const model::Storage& storage, const model::Value& stored)
    {
        if (const auto* global = std::get_if<model::GlobalStorage>(&storage)) {
            const auto number = model::asStoredType(stored, model::StoredType::Float);
            return number && setGlobal(*global, std::get<float>(*number));
        }
        return setProperty(std::get<model::PropertyStorage>(storage), stored);
    }

    /**
     * Runs the action of a setting that Save wrote: a `CallFunction`, a `CallGlobalFunction` and a
     * `CallNativeFunction` have the value written in place of each of their `{value}` parameters, as the file or the
     * game keeps it, and a `RunConsoleCommand` runs its line. A function of the mod's DLL runs by its mod's name.
     */
    void runAction(const model::Setting& setting, const model::Value& written, const model::ClientCalls& functions, const std::string& modName)
    {
        if (const auto* native = std::get_if<model::NativeFunction>(&setting.action)) {
            auto arguments = native->arguments;
            for (const auto place : native->valueArguments) {
                arguments[place].value = storedValue(setting, written);
            }
            functions.call(modName, native->function, arguments);
            return;
        }
        if (const auto* call = std::get_if<model::CallFunction>(&setting.action)) {
            auto filled = *call;
            for (const auto& argument : filled.valueArguments) {
                filled.arguments[argument.place] = storedValue(setting, written);
            }
            filled.valueArguments.clear();
            callFunction(filled);
        } else if (const auto* command = std::get_if<model::ConsoleCommand>(&setting.action)) {
            runConsoleCommand(*command);
        }
    }

    /**
     * Adds the settings of the items to the list, with those of the groups among them.
     */
    void addSettings(const std::vector<model::Item>& items, std::vector<const model::Setting*>& settings)
    {
        for (const auto& item : items) {
            if (const auto* setting = std::get_if<model::Setting>(&item)) {
                settings.push_back(setting);
            } else if (const auto* group = std::get_if<model::Group>(&item)) {
                addSettings(group->items, settings);
            }
        }
    }

    /**
     * Marks each page whose rows its mod's client gives, with the pages under it, as not available for the reason, and
     * as available for none.
     */
    void markContentPages(std::vector<model::Page>& pages, const std::string& reason)
    {
        for (auto& page : pages) {
            if (page.contentFromClient) {
                page.notAvailable = reason;
            }
            markContentPages(page.pages, reason);
        }
    }

    /**
     * Adds the settings of pages to the list, with those of the pages under them.
     */
    void addSettings(const std::vector<model::Page>& pages, std::vector<const model::Setting*>& settings)
    {
        for (const auto& page : pages) {
            addSettings(page.items, settings);
            addSettings(page.pages, settings);
        }
    }

    /**
     * Why a setting kept in a storage the store does not read is not available.
     */
    std::string unknownStorageReason(const model::UnknownStorage& storage)
    {
        if (storage.type == "global") {
            return "Not available: its global is not a plugin and an id in hex, as MyMod.esp|800.";
        }
        if (storage.type == "property") {
            return "Not available: its property names no form as a plugin and an id in hex, as MyMod.esp|800, or has no propertyName.";
        }
        if (storage.type == "clientState") {
            return "Not available: its clientState names no state of its mod's client.";
        }
        if (storage.type == "binding") {
            return "Not available: a binding is kept in a value of a TOML or an INI file.";
        }
        if (storage.type == "color") {
            return "Not available: a color is kept in a value of a TOML or an INI file.";
        }
        if (storage.type == "transform") {
            return "Not available: a transform is kept in a value of a TOML or an INI file.";
        }
        if (storage.type == "transform parts") {
            return "Not available: its config spec turns off its position, its rotation and its scale.";
        }
        if (storage.type == "color parts") {
            return "Not available: its parts do not name a slider with a range for each of its red, green and blue.";
        }
        return storage.type == "file" ? "Not available: the setting names no file of its config spec, or no value of it." : "Not available: the setting has no storage.";
    }

    /**
     * The id an item is told by while the ray is on it: a setting's, and a section's and a button's own. Empty for none.
     */
    std::string_view pointedId(const model::Item& item)
    {
        if (const auto* setting = std::get_if<model::Setting>(&item)) {
            return setting->id;
        }
        if (const auto* group = std::get_if<model::Group>(&item)) {
            return group->id;
        }
        const auto* button = std::get_if<model::Button>(&item);
        return button ? std::string_view(button->id) : std::string_view();
    }

    /**
     * Finds an item among items and in their groups, and adds to the ids the item's and those of the groups it is in,
     * innermost first, as it returns from them. Returns whether it found it.
     */
    bool addPointedIds(const std::vector<model::Item>& items, const model::Item& target, std::vector<std::string>& ids)
    {
        for (const auto& item : items) {
            const auto* group = std::get_if<model::Group>(&item);
            if (&item != &target && !(group && addPointedIds(group->items, target, ids))) {
                continue;
            }
            if (const auto id = pointedId(item); !id.empty()) {
                ids.emplace_back(id);
            }
            return true;
        }
        return false;
    }

    /**
     * Finds an item in pages and the pages under them, and adds the ids it tells, as `addPointedIds` does. Returns
     * whether it found it.
     */
    bool addPointedIds(const std::vector<model::Page>& pages, const model::Item& target, std::vector<std::string>& ids)
    {
        return std::ranges::any_of(pages, [&target, &ids](const model::Page& page) {
            return addPointedIds(page.items, target, ids) || addPointedIds(page.pages, target, ids);
        });
    }

    /**
     * What the ray on an item tells its mod's client: the item's id and those of the groups it is in, innermost first,
     * by where the item is in its config spec, whatever page it is drawn on. Empty for an item the mod does not have.
     */
    std::vector<std::string> pointedIds(const model::Mod& mod, const model::Item& item)
    {
        std::vector<std::string> ids;
        if (!addPointedIds(mod.frontPage.items, item, ids)) {
            addPointedIds(mod.pages, item, ids);
        }
        return ids;
    }
}

namespace mods_config::spec
{
    ConfigSpecStore::ConfigSpecStore(std::filesystem::path dataFolder, std::filesystem::path myGamesFolder)
        : _dataFolder(std::move(dataFolder)),
          _myGamesFolder(std::move(myGamesFolder))
    {}

    /**
     * Starts the session of a mod, after it ends the one of the mod before it: its files, its globals and its
     * properties are read now, and the value of each setting is its baseline. One that is not in the game is
     * not available, with the reason.
     * A file that is not there has none of its values, and a key the file does not have is its setting's
     * default: both are clean, and the first Save that changes one of them writes it. A file that cannot be
     * read, or is no TOML, has its settings not available, with the reason. A value that is not of its setting's type, outside its limits or no option of its choice is
     * invalid, with the reason: of the game, one that is no value of the setting's type is not available.
     * A choice that reads its options in the game reads them now, and is not available while its list is not
     * in the game.
     * A read-only setting is never invalid: it has the value of its file as it is, none where the file has
     * none, and is not available where the file's value is not of its type.
     */
    void ConfigSpecStore::open(const model::Mod& mod)
    {
        close();
        _modName = mod.name;
        _modDisplayName = mod.displayName;
        _clientStates.clear();
        _mod = &mod;
        _clientCalls.send(_modName, model::ClientEvent::ModShown);
        readValues(mod);
    }

    /**
     * Keeps the mod whose session it is at its new place, as the menu's mods are sorted again after another one is
     * read: the place it had is freed. Its settings, which the session keeps by their addresses, did not move.
     */
    void ConfigSpecStore::modMoved(const model::Mod& mod)
    {
        if (_mod && mod.name == _modName) {
            _mod = &mod;
        }
    }

    /**
     * Reads the values of the mod's files and of the game as the baseline of its settings, with why one is not
     * available or is invalid, as `open` has it.
     */
    void ConfigSpecStore::readValues(const model::Mod& mod)
    {
        _savedKeys.reset();
        _keyNotes.reset();
        const auto files = openFiles(mod);
        _options.read(mod, &_clientCalls, { .data = _dataFolder, .myGames = _myGamesFolder });
        addSettings(mod.frontPage.items, _settingList);
        addSettings(mod.pages, _settingList);
        addLimits(mod.frontPage.items);
        addLimits(mod.pages);
        for (const auto* setting : _settingList) {
            _settings.try_emplace(setting->id, setting);
            auto& entry = _entries[setting];
            readBaseline(*setting, entry, files, mod);
            if (entry.notAvailable.empty()) {
                entry.overrides = readOverrides(*setting);
            }
        }
        for (const auto* setting : _settingList) {
            if (const auto* color = std::get_if<model::ColorPartsStorage>(&setting->storage)) {
                for (const auto* part : colorParts(*color)) {
                    if (part) {
                        _colorOfPart.insert_or_assign(part, setting);
                    }
                }
            }
        }
        forgetPlaces();
        logger::debug("Read {} settings of '{}', of {} files and of the game", _settingList.size(), mod.name, files.size());
    }

    /**
     * Opens each file of the mod where the session started, and reads the ones that are there. A file that cannot be
     * read has the reason its settings are not available; one that is not there has its settings at their defaults.
     */
    ConfigSpecStore::FilesOfSession ConfigSpecStore::openFiles(const model::Mod& mod)
    {
        FilesOfSession files;
        for (const auto& [name, file] : mod.files) {
            auto& read = files[name];
            const auto path = _filePaths.insert_or_assign(name, pathOf(file)).first->second;
            auto& modFile = _files[name];
            modFile = file.format == model::FileFormat::Toml ? std::unique_ptr<ModFile>(std::make_unique<TomlFile>(path)) : std::make_unique<IniFile>(path);
            if (!std::filesystem::exists(path)) {
                logger::debug("The file '{}' of '{}' is not there: its settings have their defaults", path.string(), mod.name);
                continue;
            }
            if (const auto result = modFile->read(); !result) {
                logger::warn("The file '{}' of '{}' cannot be read: {}", path.string(), mod.name, result.error());
                read.notAvailable = std::format("Not available: {}", result.error());
                continue;
            }
            read.file = modFile.get();
        }
        return files;
    }

    /**
     * Reads the baseline of a setting, with why it is not available or is invalid, as `open` has it: of the game, of a
     * state of the mod's client, or of a file. A choice whose options set other settings has none of its own: its value
     * is that of the settings it sets, which are read as settings of their own. Neither has a color kept in sliders.
     */
    void ConfigSpecStore::readBaseline(const model::Setting& setting, Entry& entry, const FilesOfSession& files, const model::Mod& mod) const
    {
        if (!controlValue(setting, zeroOf(setting.valueType))) {
            entry.notAvailable = "Not available: its control does not show a value of its valueType.";
            return;
        }
        if (const auto reason = _options.notAvailable(setting); !reason.empty()) {
            entry.notAvailable = reason;
            return;
        }
        if (const auto* unknown = std::get_if<model::UnknownStorage>(&setting.storage)) {
            entry.notAvailable = unknownStorageReason(*unknown);
            return;
        }
        if (model::setsOthers(setting) || std::holds_alternative<model::ColorPartsStorage>(setting.storage)) {
            return;
        }
        if (isInGame(setting.storage)) {
            auto stored = readGame(setting);
            if (!stored) {
                entry.notAvailable = std::format("Not available: {}.", stored.error());
                return;
            }
            const auto& options = _options.of(setting);
            entry.baseline = controlValue(setting, options, *stored);
            if (!setting.readOnly) {
                entry.invalid = invalidReason(setting, options, *entry.baseline, gameName(setting.storage), "the game");
            }
            return;
        }
        if (const auto* state = std::get_if<model::ClientStateStorage>(&setting.storage)) {
            readClientState(setting, *state, entry);
            return;
        }
        readFileBaseline(setting, entry, files, mod);
    }

    /**
     * Reads the baseline of a setting kept in a file: its value there, or its default where the file has none, as a
     * file that is not there. A read-only setting has none then, and a value of the wrong type makes it not available,
     * where any other setting's is invalid.
     */
    void ConfigSpecStore::readFileBaseline(const model::Setting& setting, Entry& entry, const FilesOfSession& files, const model::Mod& mod) const
    {
        const auto& storage = std::get<model::FileStorage>(setting.storage);
        const auto file = files.find(storage.file);
        if (file == files.end() || !file->second.notAvailable.empty()) {
            entry.notAvailable = file != files.end() ? file->second.notAvailable : "Not available: the setting names no file of its config spec.";
            return;
        }
        const auto& options = _options.of(setting);
        const auto* modFile = file->second.file;
        if (!modFile || !modFile->contains(storage.path)) {
            if (setting.readOnly) {
                return;
            }
            if (!setting.defaultValue) {
                entry.notAvailable = "Not available: the file has no value of the setting, and its config spec gives it no default.";
                return;
            }
            entry.baseline = controlValue(setting, options, *setting.defaultValue);
            return;
        }
        // a binding, a color and a transform in a TOML file are the text of their table, which their control reads
        auto stored = !model::keptAsTable(setting) ? modFile->value(storage.path, setting.valueType) : modFile->tableText(storage.path).transform([](std::string text) {
            return model::Value(std::move(text));
        });
        if (!stored) {
            if (setting.readOnly) {
                entry.notAvailable = std::format("Not available: {}.", stored.error());
            } else {
                entry.invalid = std::format("Invalid: {}.", stored.error());
            }
            return;
        }
        entry.baseline = controlValue(setting, options, *stored);
        if (!setting.readOnly) {
            entry.invalid = invalidReason(setting, options, *entry.baseline, modFile->pathName(storage.path), fileName(mod.files.at(storage.file)));
        }
    }

    /**
     * Reads the baseline of a setting kept in a state of the mod's client: the client's answer, in the type of the
     * setting's value as a value of the game is. A state the client does not answer is not available, with the reason,
     * and an answer of another type is invalid, as a value of a file is, or not available for a read-only setting.
     */
    void ConfigSpecStore::readClientState(const model::Setting& setting, const model::ClientStateStorage& state, Entry& entry) const
    {
        const auto answer = _clientCalls.state(_modName, state.name);
        if (!answer) {
            entry.notAvailable = _clientCalls.notAnswered(_modName, _modDisplayName, state.name);
            return;
        }
        const auto typed = model::asStoredType(*answer, setting.valueType);
        if (!typed) {
            const auto reason = std::format("{} is {}, which is no value of the setting's valueType", gameName(setting.storage), valueText(*answer));
            if (setting.readOnly) {
                entry.notAvailable = std::format("Not available: {}.", reason);
            } else {
                entry.invalid = std::format("Invalid: {}.", reason);
            }
            return;
        }
        entry.baseline = controlValue(setting, _options.of(setting), *typed);
        if (!setting.readOnly) {
            entry.invalid = invalidReason(setting, _options.of(setting), *entry.baseline, "the state " + state.name, "its mod's DLL");
        }
    }

    /**
     * Asks the mod's client what is set in place of a setting's value for the session, as by another mod: each override
     * with its value as the setting's control shows it, and its text where it is not of the setting. None for a setting
     * of no file, the game or a state of the client, and for a choice that sets other settings, which has theirs.
     */
    std::vector<model::Override> ConfigSpecStore::readOverrides(const model::Setting& setting) const
    {
        const bool told =
            std::holds_alternative<model::FileStorage>(setting.storage) || isInGame(setting.storage) || std::holds_alternative<model::ClientStateStorage>(setting.storage);
        if (!told || model::setsOthers(setting)) {
            return {};
        }
        std::vector<model::Override> overrides;
        for (auto& given : _clientCalls.overrides(_modName, clientSetting(setting))) {
            auto shown = model::asStoredType(given.value, setting.valueType).and_then([&](const model::Value& typed) {
                return controlValue(setting, _options.of(setting), typed);
            });
            // a text as the client gave it, unquoted: the help line shows it where the control has no name for it
            const auto* text = std::get_if<std::string>(&given.value);
            overrides.push_back({ .owner = std::move(given.owner), .value = std::move(shown), .text = text ? *text : valueText(given.value) });
        }
        if (!overrides.empty()) {
            logger::debug("'{}' of '{}' is overridden by '{}' with {}", setting.id, _modName, overrides.front().owner, overrides.front().text);
        }
        return overrides;
    }

    /**
     * The owners of the overrides of the settings a choice that sets other settings sets, each once, in the order of
     * its settings: a pick of it does nothing while one of them is overridden.
     */
    std::vector<model::Override> ConfigSpecStore::setOverrides(const model::Setting& choice) const
    {
        std::vector<model::Override> owners;
        for (const auto* target : setTargets(choice)) {
            const auto entry = _entries.find(target);
            if (entry == _entries.end()) {
                continue;
            }
            for (const auto& found : entry->second.overrides) {
                if (std::ranges::none_of(owners, [&found](const model::Override& owner) {
                        return owner.owner == found.owner;
                    })) {
                    owners.push_back({ .owner = found.owner, .value = std::nullopt, .text = {} });
                }
            }
        }
        return owners;
    }

    /**
     * Where a file of the mod is: the path the mod's client answers for its `pathFromClientState`, as a mod that loads
     * another file at runtime has it, while that is a file of its format under the game's Data folder or `My Games`. Its
     * root and its path otherwise: with no state, no client, a client that does not answer it, and another path, which
     * the log names. The client is asked as the mod is selected and as its values are read again.
     */
    std::filesystem::path ConfigSpecStore::pathOf(const model::File& file) const
    {
        auto declared = (file.root == model::FileRoot::Data ? _dataFolder : _myGamesFolder) / filePath(file);
        if (file.pathFromClientState.empty()) {
            return declared;
        }
        const auto answer = _clientCalls.state(_modName, file.pathFromClientState);
        const auto* text = answer ? std::get_if<std::string>(&*answer) : nullptr;
        if (!text) {
            logger::debug("The client of '{}' gives no path in its state '{}': its file is '{}'", _modName, file.pathFromClientState, declared.string());
            return declared;
        }
        std::filesystem::path given(std::u8string(text->begin(), text->end()));
        const auto extension = given.extension().u8string();
        const auto format = file.format == model::FileFormat::Toml ? ".toml" : ".ini";
        if (!given.is_absolute() || common::str_tolower(std::string(extension.begin(), extension.end())) != format ||
            !(isInFolder(given, _dataFolder) || isInFolder(given, _myGamesFolder))) {
            logger::warn("The client of '{}' gives the path '{}' in its state '{}', which is no {} file under the game's Data folder or My Games: its file is '{}'",
                _modName,
                *text,
                file.pathFromClientState,
                format,
                declared.string());
            return declared;
        }
        logger::debug("The client of '{}' gives its file '{}' in its state '{}'", _modName, *text, file.pathFromClientState);
        return given;
    }

    /**
     * Ends the session of the mod: its values are forgotten, also the pending ones, why a Save failed and the
     * last Save, and the game has the baseline of each setting that is previewed again. The settings that take
     * effect after a restart that its Saves wrote are kept.
     * It does not read the mod, which can be gone by now: the menu's mods are replaced before it is called.
     */
    void ConfigSpecStore::close()
    {
        rollBack();
        if (!_modName.empty()) {
            showPointed(nullptr);
            showPage(nullptr);
            _clientCalls.send(_modName, model::ClientEvent::ModLeft);
        }
        _modName.clear();
        _modDisplayName.clear();
        _mod = nullptr;
        _files.clear();
        _filePaths.clear();
        _options.clear();
        _settingList.clear();
        _settings.clear();
        _colorOfPart.clear();
        _entries.clear();
        _limits.clear();
        _limitsOf.clear();
        _saveFailure.clear();
        _lastSave.reset();
        _keyNotes.reset();
    }

    /**
     * Nothing: the session's baseline is read as the mod is selected, and a value that changed in a file since
     * is kept by the next Save, unless the player changed the same setting.
     */
    void ConfigSpecStore::pageShown()
    {}

    /**
     * Marks each page of a config spec whose rows its mod's client gives as not available while the client cannot be
     * asked for them, with the reason the tree shows, and as available again once it can. It asks the client nothing, so
     * it is done for every mod as a search starts too.
     */
    void ConfigSpecStore::readTexts(model::Mod& mod)
    {
        if (mod.pageContent) {
            markContentPages(mod.pages, _clientCalls.contentNotAsked(mod.name, mod.displayName));
        }
    }

    /**
     * Asks the mod's client for the rows of a page that has `contentFromClient`, reads them against the mod's config spec
     * and puts them in the page in place of the rows it gave before, with their problems in place of the page's earlier
     * ones. Not while one of the page's own rows has a pending change, which new rows would drop. A client that gives no
     * rows leaves the page with none, and the reason. The mod's values are read again, which reads the new rows' too.
     */
    bool ConfigSpecStore::readPageContent(model::Mod& mod, model::Page& page)
    {
        if (!page.contentFromClient || &mod != _mod || !mod.pageContent) {
            return false;
        }
        std::vector<const model::Setting*> settings;
        addSettings(page.items, settings);
        if (std::ranges::any_of(settings, [this](const model::Setting* setting) {
                return isDirty(*setting);
            })) {
            logger::debug("The page '{}' of '{}' is not asked for its rows again: one of them has a change", page.id, _modName);
            return false;
        }
        std::expected<PageContent, std::string> content = std::unexpected(std::string());
        if (auto text = _clientCalls.content(mod.name, mod.displayName, page.id); !text) {
            content = std::unexpected(std::move(text.error()));
        } else {
            static const model::Translations noTexts;
            content =
                spec::readPageContent(*mod.pageContent, page.id, *text, _translations ? *_translations : noTexts, _plugins, { .data = _dataFolder, .myGames = _myGamesFolder });
            if (!content) {
                content = std::unexpected(std::format("Not available: {}.", content.error()));
            }
        }

        // the old rows go, and nothing of the session points at them any more
        for (const auto* setting : settings) {
            _entries.erase(setting);
        }
        const auto path = std::format("giveContent(\"{}\")", page.id);
        std::erase_if(mod.problems, [&path](const model::Problem& problem) {
            return problem.path.starts_with(path);
        });
        if (content) {
            page.items = std::move(content->items);
            page.contentNotGiven.clear();
            for (const auto& problem : content->problems) {
                logger::debug("Config spec '{}': {} of {}: {} ({})",
                    mod.displayName,
                    problem.severity == model::Severity::Error ? "error" : "warning",
                    problem.row,
                    problem.message,
                    problem.path);
            }
            mod.problems.insert(mod.problems.end(), content->problems.begin(), content->problems.end());
            logger::info("The page '{}' of '{}' has {} rows from its mod's client{}",
                page.id,
                _modName,
                page.items.size(),
                content->problems.empty() ? "" : std::format(", with {}, each in the log at debug level", model::countOf(content->problems.size(), "problem")));
        } else {
            spec::forgetPageContent(*mod.pageContent, page.id);
            page.items.clear();
            page.contentNotGiven = std::move(content.error());
            logger::info("The page '{}' of '{}' has no rows: {}", page.id, _modName, page.contentNotGiven);
        }
        readAgain();
        return true;
    }

    /**
     * The value of a setting, as `ownValue` has it, and a switcher that is on in a section over its `maxOn` is
     * invalid, with the reason of the innermost such section, however it got there: read so, or by a choice that set it.
     */
    model::StoredValue ConfigSpecStore::value(const model::Setting& setting)
    {
        auto stored = ownValue(setting);
        const auto limits = _limitsOf.find(&setting);
        if (limits == _limitsOf.end() || !stored.available || stored.invalid || !isOn(setting)) {
            return stored;
        }
        for (const auto place : limits->second) {
            if (const auto& limit = _limits[place]; placesOn(limit) > limit.maxOn) {
                stored.invalid = true;
                stored.reason = overLimitReason(limit);
                break;
            }
        }
        return stored;
    }

    /**
     * The value of a setting by itself: its pending value, or else its baseline. One that is not available has the
     * reason, and so has one that is invalid: a pending value the player set so, or the file's value, which is
     * the setting's default where it is not of its type. A read-only setting whose file has no value of it is
     * not available, with no reason: it has no value to show.
     * A color kept in sliders is their `r,g,b` or `r,g,b,a`, as `model::colorPartsValue` makes it of their values.
     */
    model::StoredValue ConfigSpecStore::ownValue(const model::Setting& setting)
    {
        if (const auto* color = std::get_if<model::ColorPartsStorage>(&setting.storage)) {
            return model::colorPartsValue(colorParts(*color), [this](const model::Setting& part) {
                return value(part);
            });
        }
        if (model::setsOthers(setting)) {
            if (const auto option = setOption(setting, Reading::Current)) {
                return { .value = setting.valueOptions.options[*option].value, .available = true, .invalid = false, .reason = {}, .overrides = setOverrides(setting) };
            }
            return { .value = model::blankChoiceValue(setting),
                .available = true,
                .invalid = false,
                .reason = "None of its options: their settings are set otherwise.",
                .overrides = setOverrides(setting) };
        }
        const auto none = noneValue(setting, _options.of(setting));
        const auto found = _entries.find(&setting);
        if (found == _entries.end()) {
            return { .value = none, .available = false, .invalid = false, .reason = {} };
        }
        const auto& entry = found->second;
        if (!entry.notAvailable.empty()) {
            return { .value = none, .available = false, .invalid = false, .reason = entry.notAvailable };
        }
        if (entry.pending) {
            return { .value = *entry.pending, .available = true, .invalid = !entry.pendingInvalid.empty(), .reason = entry.pendingInvalid, .overrides = entry.overrides };
        }
        if (setting.readOnly && !entry.baseline) {
            return { .value = none, .available = false, .invalid = false, .reason = {} };
        }
        return { .value = entry.baseline.value_or(none), .available = true, .invalid = !entry.invalid.empty(), .reason = entry.invalid, .overrides = entry.overrides };
    }

    /**
     * The value of the setting of an id, which a condition names its setting by.
     */
    model::StoredValue ConfigSpecStore::valueById(const std::string_view id)
    {
        const auto found = _settings.find(id);
        return found != _settings.end() ? value(*found->second) : model::StoredValue{};
    }

    /**
     * Sets the pending value of a setting. A value that is the baseline leaves the setting clean, so the Save
     * does not write it. One that is no value of the setting, as a number outside its limits or a text that is
     * no number, is pending and invalid, with the reason, and Save writes nothing while it is. A `live` setting
     * of the game is previewed: the game has its value at once, but for an invalid one, which leaves the
     * preview before it. A value that is set ends the last Save, and its failure.
     * Returns false for a value that is not set: one of a setting that is read-only or not available, and one
     * that is not of the type its control shows.
     * A color kept in sliders sets each of them to its channel, a pending value of its own, as `model::partsOfColor`
     * makes it: a slider that is at its channel already keeps its value, and so does its alpha's while the color has none.
     */
    bool ConfigSpecStore::set(const model::Setting& setting, const model::Value& value)
    {
        F4CF_PERF_FUNCTION();
        _keyNotes.reset();
        if (model::setsOthers(setting)) {
            return pickSets(setting, value);
        }
        if (const auto* color = std::get_if<model::ColorPartsStorage>(&setting.storage)) {
            const auto* text = std::get_if<std::string>(&value);
            const auto parts = colorParts(*color);
            if (!text || setting.readOnly || std::ranges::contains(parts, nullptr)) {
                return false;
            }
            std::vector<model::Value> current;
            for (const auto* part : parts) {
                current.push_back(this->value(*part).value);
            }
            const auto values = model::partsOfColor(parts, *text, current);
            if (values.empty()) {
                return false;
            }
            bool setAll = true;
            for (std::size_t i = 0; i < parts.size(); ++i) {
                if (values[i]) {
                    setAll = set(*parts[i], *values[i]) && setAll;
                }
            }
            return setAll;
        }
        const auto found = _entries.find(&setting);
        if (setting.readOnly || found == _entries.end() || !found->second.notAvailable.empty()) {
            return false;
        }
        auto typed = typedValue(setting, value);
        if (!typed) {
            logger::debug("A value of another type than '{}' has is not set", setting.text);
            return false;
        }
        auto& entry = found->second;
        typed = asFileOption(setting, _options.of(setting), std::move(*typed));
        _saveFailure.clear();
        _lastSave.reset();
        if (entry.baseline && model::sameValue(*typed, *entry.baseline)) {
            entry.pending.reset();
            entry.pendingInvalid.clear();
        } else {
            entry.pending = std::move(*typed);
        }
        forgetPlaces();
        // the client offers the pending values of a choice with a typed entry: a typed value is one of its options then
        if (setting.valueOptions.typedOption) {
            _options.readAgain();
        }
        if (entry.pending) {
            entry.pendingInvalid = typedReason(setting, _options.of(setting), *entry.pending);
        }
        if (setting.applies == model::Applies::Live && isInGame(setting.storage) && entry.pendingInvalid.empty()) {
            F4CF_PERF_SCOPE("preview");
            preview(setting, entry);
        }
        {
            F4CF_PERF_SCOPE("previewToClient");
            previewToClient(setting, entry);
        }
        return true;
    }

    /**
     * The default of a setting, as its config spec gives it, as its control has it. A color kept in sliders has the
     * color of their defaults, and none while one of them has none.
     */
    std::optional<model::Value> ConfigSpecStore::defaultValue(const model::Setting& setting)
    {
        if (model::setsOthers(setting)) {
            const auto option = setOption(setting, Reading::Default);
            return option ? std::optional(setting.valueOptions.options[*option].value) : std::nullopt;
        }
        if (const auto* color = std::get_if<model::ColorPartsStorage>(&setting.storage)) {
            auto defaults = model::colorPartsValue(colorParts(*color), [this](const model::Setting& part) {
                auto value = defaultValue(part);
                return model::StoredValue{ .value = value.value_or(model::Value()), .available = value.has_value(), .invalid = false, .reason = {} };
            });
            return defaults.available ? std::optional(std::move(defaults.value)) : std::nullopt;
        }
        return setting.defaultValue ? controlValue(setting, _options.of(setting), *setting.defaultValue) : std::nullopt;
    }

    /**
     * Whether a setting has a pending value. A choice that sets other settings has none of its own: it is dirty while one
     * of them is, and so is a color kept in sliders.
     */
    bool ConfigSpecStore::isDirty(const model::Setting& setting) const
    {
        if (model::setsOthers(setting)) {
            return std::ranges::any_of(setTargets(setting), [this](const model::Setting* target) {
                return isDirty(*target);
            });
        }
        if (const auto* color = std::get_if<model::ColorPartsStorage>(&setting.storage)) {
            return std::ranges::any_of(colorParts(*color), [this](const model::Setting* part) {
                return part && isDirty(*part);
            });
        }
        const auto found = _entries.find(&setting);
        return found != _entries.end() && found->second.pending.has_value();
    }

    /**
     * How many settings have a pending value: the sliders of a color count once, as its one row.
     */
    std::size_t ConfigSpecStore::dirtyCount() const
    {
        std::unordered_set<const model::Setting*> changed;
        for (const auto& [setting, entry] : _entries) {
            if (entry.pending) {
                const auto color = _colorOfPart.find(setting);
                changed.insert(color != _colorOfPart.end() ? color->second : setting);
            }
        }
        return changed.size();
    }

    /**
     * The sliders of a color kept in them, of the mod that is selected, in their order. None for an id that no setting
     * of it has.
     */
    std::vector<const model::Setting*> ConfigSpecStore::colorParts(const model::ColorPartsStorage& storage) const
    {
        std::vector<const model::Setting*> parts;
        for (const auto& id : storage.parts) {
            const auto found = _settings.find(id);
            parts.push_back(found != _settings.end() ? found->second : nullptr);
        }
        return parts;
    }

    /**
     * The dirty settings that are invalid, and each section over its `maxOn` with a dirty switcher in it, which counts
     * once: the player is turning its switchers off, and Save waits until they fit. One over its limit as it was read,
     * and not changed, is not counted, as an invalid value that was read is not.
     */
    std::size_t ConfigSpecStore::invalidCount() const
    {
        const auto settings = std::ranges::count_if(_entries, [](const auto& entry) {
            return entry.second.pending && !entry.second.pendingInvalid.empty();
        });
        const auto limits = std::ranges::count_if(_limits, [this](const Limit& limit) {
            return placesOn(limit) > limit.maxOn && std::ranges::any_of(limit.switchers, [this](const model::Setting* switcher) {
                return isDirty(*switcher);
            });
        });
        return static_cast<std::size_t>(settings + limits);
    }

    /**
     * Why a switcher that is off cannot be turned on: its places would take one of its sections over its `maxOn`, the
     * innermost such. Empty for one that is on or not available, and for any other setting.
     */
    std::string ConfigSpecStore::limitReason(const model::Setting& setting)
    {
        const auto limits = _limitsOf.find(&setting);
        if (limits == _limitsOf.end() || !ownValue(setting).available || isOn(setting)) {
            return {};
        }
        for (const auto place : limits->second) {
            if (const auto& limit = _limits[place]; placesOn(limit) + setting.countsAs > limit.maxOn) {
                return std::format("At most {} can be on here. Turn one off first.", limit.maxOn);
            }
        }
        return {};
    }

    /**
     * Adds the sections with a `maxOn` among the items, in their nested sections too, with their switchers, and each
     * switcher's sections innermost first: a nested section is added after the one it is in.
     */
    void ConfigSpecStore::addLimits(const std::vector<model::Item>& items)
    {
        for (const auto& item : items) {
            const auto* group = std::get_if<model::Group>(&item);
            if (!group) {
                continue;
            }
            if (group->maxOn > 0) {
                std::vector<const model::Setting*> settings;
                addSettings(group->items, settings);
                Limit limit{ .maxOn = group->maxOn, .switchers = {} };
                for (const auto* setting : settings) {
                    if (setting->type == model::SettingType::Switcher) {
                        limit.switchers.push_back(setting);
                        auto& places = _limitsOf[setting];
                        places.insert(places.begin(), _limits.size());
                    }
                }
                _limits.push_back(std::move(limit));
            }
            addLimits(group->items);
        }
    }

    /**
     * Adds the sections with a `maxOn` of pages, and of the pages under them.
     */
    void ConfigSpecStore::addLimits(const std::vector<model::Page>& pages)
    {
        for (const auto& page : pages) {
            addLimits(page.items);
            addLimits(page.pages);
        }
    }

    /**
     * Whether a switcher is on: its pending value, or else its baseline, or else its default, as a value read that is
     * not of its type has. Hidden and disabled ones count too, as their value is kept. One that is not available, and
     * a read-only one whose file has no value of it, are off.
     */
    bool ConfigSpecStore::isOn(const model::Setting& setting) const
    {
        const auto found = _entries.find(&setting);
        if (found == _entries.end() || !found->second.notAvailable.empty()) {
            return false;
        }
        const auto& entry = found->second;
        const auto* value = entry.pending ? &*entry.pending : entry.baseline ? &*entry.baseline : !setting.readOnly && setting.defaultValue ? &*setting.defaultValue : nullptr;
        const auto* on = value ? std::get_if<bool>(value) : nullptr;
        return on && *on;
    }

    /**
     * The places a section's switchers that are on take: each its `countsAs`. Counted once until a value changes, as each
     * row of the section asks in every frame, and a count of each would grow with the square of the section's size.
     */
    int ConfigSpecStore::placesOn(const Limit& limit) const
    {
        if (!limit.places) {
            int places = 0;
            for (const auto* switcher : limit.switchers) {
                if (isOn(*switcher)) {
                    places += switcher->countsAs;
                }
            }
            limit.places = places;
        }
        return *limit.places;
    }

    /**
     * Forgets the places each section's switchers take, so the next `placesOn` counts them again. Called wherever a
     * setting's pending value, baseline or availability changes, which `isOn` reads.
     */
    void ConfigSpecStore::forgetPlaces()
    {
        for (const auto& limit : _limits) {
            limit.places.reset();
        }
    }

    /**
     * Why the switchers that are on in a section over its `maxOn` are invalid, with how many to turn off: the fewest,
     * the ones that take the most places first.
     */
    std::string ConfigSpecStore::overLimitReason(const Limit& limit) const
    {
        const auto places = placesOn(limit);
        std::vector<int> counts;
        for (const auto* switcher : limit.switchers) {
            if (isOn(*switcher)) {
                counts.push_back(switcher->countsAs);
            }
        }
        std::ranges::sort(counts, std::greater{});
        int freed = 0;
        int off = 0;
        for (const auto count : counts) {
            if (places - freed <= limit.maxOn) {
                break;
            }
            freed += count;
            ++off;
        }
        return std::format("At most {} can be on here, and {} are. Turn {} off.", limit.maxOn, places, off);
    }

    /**
     * When a change of a setting takes effect, as its `applies` says, also a `live` one of a file, which no native
     * client previews yet: its mod can act on the change in its own way. None for a read-only setting, which is
     * not set.
     */
    std::optional<model::Applies> ConfigSpecStore::applies(const model::Setting& setting) const
    {
        if (setting.readOnly) {
            return std::nullopt;
        }
        return setting.applies;
    }

    std::size_t ConfigSpecStore::dirtyRestartCount() const
    {
        return static_cast<std::size_t>(std::ranges::count_if(_entries, [this](const auto& entry) {
            return entry.second.pending && applies(*entry.first) == model::Applies::Restart;
        }));
    }

    std::size_t ConfigSpecStore::savedRestartCount(const model::Mod& mod) const
    {
        const auto found = _savedForRestart.find(mod.name);
        return found != _savedForRestart.end() ? found->second.size() : 0;
    }

    /**
     * Writes the dirty settings into their files, each file in one write, in the order of the config spec, and a
     * setting then has the value written as its baseline. A file is read again as it is written, so a value
     * that changed in it since the session started stays, but for one the player changed too, and a file that
     * is not there is created. The dirty settings of the game are written after every file, and the action of
     * each setting that was written runs then, in the order of the config spec, with the value written. The ones
     * written that take effect after a restart are kept for the mod, and how many they are is the last Save.
     * Then the mod's client is told once what the Save wrote: each setting, with its value before, and the files,
     * and each F4SE plugin of its config spec is sent the F4SE message of the Save. A setting kept in a state of the
     * client is written by that alone, as the client applies it.
     * Nothing is written before every file has its new text, checked to read back, every global and property is
     * in the game, and the client of every state is there, and the files already written are put back when a write fails: a Save that
     * fails changes no file and no value of the game, and keeps every setting dirty.
     * Returns the reason, which is in the log too, for a Save that does not write every dirty setting, as
     * `showcase.toml cannot be written`. While a dirty setting is invalid nothing is written, and the reason
     * is not a failure of the Save: the UI does not save then.
     */
    std::expected<void, std::string> ConfigSpecStore::saveChanges()
    {
        if (const auto invalid = invalidCount(); invalid > 0) {
            logger::warn("The changes of '{}' are not saved, as {} of them are not valid", _modName, invalid);
            return std::unexpected(std::format("{} value{} not valid", invalid, invalid == 1 ? " is" : "s are"));
        }
        _saveFailure.clear();
        _lastSave.reset();
        const auto failed = [this](const std::string& reason) {
            _saveFailure = reason;
            return std::unexpected(reason);
        };

        auto saves = prepareFileSaves();
        if (!saves) {
            return failed(saves.error());
        }
        if (const auto ready = checkStoresReady(); !ready) {
            return failed(ready.error());
        }
        if (const auto committed = commitFiles(*saves); !committed) {
            return failed(committed.error());
        }
        SettingsWritten written;
        const auto saved = applySaved(*saves, written);
        announceSave(*saves, written);
        if (!saved) {
            return failed(saved.error());
        }
        return {};
    }

    /**
     * Prepares the new text of each file that has dirty settings: their values, and the removal of a value that is the
     * default of a setting that keeps none, which was there before the session too. The reason, which is in the log
     * too, for a file that cannot have them; nothing is written yet.
     */
    std::expected<std::vector<ConfigSpecStore::FileSave>, std::string> ConfigSpecStore::prepareFileSaves()
    {
        std::vector<FileSave> saves;
        for (const auto& [name, file] : _files) {
            std::vector<ModFile::Change> changes;
            std::vector<const model::Setting*> settings;
            for (const auto* setting : _settingList) {
                const auto& entry = _entries.at(setting);
                const auto* storage = std::get_if<model::FileStorage>(&setting->storage);
                if (!storage || storage->file != name) {
                    continue;
                }
                // a value that is the default of a setting that keeps none of it is removed, also one that was there
                // before the session, which is not a change the mod is told. The default is in its control's type, as
                // the value is: a number text input's is its text
                const auto defaultValue = setting->omitDefault ? this->defaultValue(*setting) : std::nullopt;
                const auto isDefault = [&defaultValue](const std::optional<model::Value>& value) {
                    return value && defaultValue && model::sameValue(*value, *defaultValue);
                };
                if (entry.pending) {
                    changes.push_back(
                        { .path = storage->path, .value = storedValue(*setting, *entry.pending), .table = model::keptAsTable(*setting), .remove = isDefault(entry.pending) });
                    settings.push_back(setting);
                } else if (isDefault(entry.baseline) && file->contains(storage->path)) {
                    changes.push_back({ .path = storage->path, .value = storedValue(*setting, *entry.baseline), .table = false, .remove = true });
                }
            }
            if (settings.empty()) {
                continue;
            }
            if (const auto result = file->prepare(changes); !result) {
                logger::warn("The changes of '{}' are not saved, as its file '{}' cannot have them: {}", _modName, name, result.error());
                return std::unexpected(result.error());
            }
            saves.push_back({ .name = name, .file = file.get(), .settings = std::move(settings) });
        }
        return saves;
    }

    /**
     * Whether every place a dirty setting outside a file is kept in is there to be written: its global or property is in
     * the game, and the mod's client of its state is connected. The reason, which is in the log too, for one that is not.
     */
    std::expected<void, std::string> ConfigSpecStore::checkStoresReady() const
    {
        for (const auto* setting : _settingList) {
            if (!_entries.at(setting).pending) {
                continue;
            }
            if (isInGame(setting->storage)) {
                if (const auto stored = readGame(*setting); !stored) {
                    logger::warn("The changes of '{}' are not saved, as a setting of the game is not available: {}", _modName, stored.error());
                    return std::unexpected(stored.error());
                }
            } else if (std::holds_alternative<model::ClientStateStorage>(setting->storage) && !_clientCalls.isConnected(_modName)) {
                logger::warn("The changes of '{}' are not saved, as its client, which keeps {}, is not there or is cut off", _modName, gameName(setting->storage));
                return std::unexpected(std::format("{}'s DLL is not loaded, or its client is cut off", _modDisplayName));
            }
        }
        return {};
    }

    /**
     * Writes each prepared file, in the order of the config spec. Where one cannot be written, the files written before it
     * are put back, in the reverse order, so a Save that fails changes no file. The reason, which is in the log too.
     */
    std::expected<void, std::string> ConfigSpecStore::commitFiles(const std::vector<FileSave>& saves) const
    {
        for (std::size_t next = 0; next < saves.size(); ++next) {
            if (const auto result = saves[next].file->commit(); !result) {
                logger::warn("The changes of '{}' are not saved, as its file '{}' cannot be written: {}", _modName, saves[next].name, result.error());
                for (const auto& written : std::span(saves).first(next) | std::views::reverse) {
                    if (const auto restored = written.file->restore(); !restored) {
                        logger::error("The file '{}' of '{}' is not put back as it was: {}", written.name, _modName, restored.error());
                    }
                }
                return std::unexpected(result.error());
            }
        }
        return {};
    }

    /**
     * Makes the settings a Save wrote clean, their written value their baseline, once the files are written: the
     * settings of the files, then those of the game, which are written now, and then those of the client's states,
     * which the client applies as the batch tells it. Each is added to `written` with its value before. A value the game
     * no longer has stays dirty, and the reason of the first is returned: the rest of the Save stands.
     */
    std::expected<void, std::string> ConfigSpecStore::applySaved(const std::vector<FileSave>& saves, SettingsWritten& written)
    {
        std::expected<void, std::string> saved;
        const auto wrote = [this, &written](const model::Setting* setting) {
            auto& entry = _entries.at(setting);
            written.emplace(setting, clientBaseline(*setting, entry.baseline, storedValue(*setting, *entry.pending)));
            entry.baseline = std::move(entry.pending);
            entry.pending.reset();
            entry.invalid.clear();
            forgetPlaces();
            // the file has the value the client shows now, which the batch tells it
            _clientPreviews.erase(setting);
        };
        for (const auto& fileSave : saves) {
            std::ranges::for_each(fileSave.settings, wrote);
        }
        for (const auto* setting : _settingList) {
            const auto& entry = _entries.at(setting);
            if (!entry.pending || !isInGame(setting->storage)) {
                continue;
            }
            if (!writeGame(setting->storage, storedValue(*setting, *entry.pending))) {
                logger::warn("The change of '{}' to {} is not saved: it is not in the game", _modName, gameName(setting->storage));
                if (saved) {
                    saved = std::unexpected(std::format("{} is not in the game", gameName(setting->storage)));
                }
                continue;
            }
            _previews.erase(setting);
            wrote(setting);
        }
        // the client applies a state of its own as the batch tells it
        for (const auto* setting : _settingList) {
            if (_entries.at(setting).pending && std::holds_alternative<model::ClientStateStorage>(setting->storage)) {
                wrote(setting);
            }
        }
        return saved;
    }

    /**
     * What follows the settings a Save wrote, in the order of the config spec: each one's action runs with its value, and
     * one that takes effect after a restart is kept for the mod and counted as the last Save. Then, where it wrote any,
     * the mod's client is told once what it wrote, with the files, and each F4SE plugin of the config spec is sent the
     * F4SE message of the Save.
     */
    void ConfigSpecStore::announceSave(const std::vector<FileSave>& saves, const SettingsWritten& written)
    {
        std::size_t restarts = 0;
        model::SaveBatch batch;
        for (const auto* setting : _settingList) {
            const auto before = written.find(setting);
            if (before == written.end()) {
                continue;
            }
            const auto& value = *_entries.at(setting).baseline;
            runAction(*setting, value, _clientCalls, _modName);
            if (applies(*setting) == model::Applies::Restart) {
                _savedForRestart[_modName].insert(storageKey(*setting));
                ++restarts;
            }
            batch.settings.push_back({ .setting = clientSetting(*setting), .before = before->second, .value = storedValue(*setting, value) });
        }
        _lastSave = restarts;
        logger::info("Saved {} changes of '{}', {} of them take effect after a restart", written.size(), _modName, restarts);
        if (!written.empty()) {
            for (const auto& fileSave : saves) {
                batch.files.push_back(clientFile(std::string(fileSave.name)));
            }
            batch.revision = ++_saveRevisions[_modName];
            _clientCalls.sendSave(_modName, batch);
            sendSavedMessage(_modName, _mod->f4sePlugins);
        }
    }

    /**
     * Writes the dirty settings, as saveChanges does, and publishes the Save as a devbench event.
     */
    std::expected<void, std::string> ConfigSpecStore::save()
    {
        auto saved = saveChanges();
        _savedKeys.reset();
        _keyNotes.reset();
        model::publishSaved(_modName, saved);
        return saved;
    }

    /**
     * Takes back the pending values: each setting has its baseline again, also an invalid one of its file,
     * and the game has the baseline of each setting that is previewed again. The last Save is over, also one
     * that failed.
     */
    void ConfigSpecStore::discard()
    {
        _keyNotes.reset();
        rollBack();
        _saveFailure.clear();
        _lastSave.reset();
        const bool typed = hasPendingTyped();
        for (auto& entry : _entries | std::views::values) {
            entry.pending.reset();
            entry.pendingInvalid.clear();
        }
        forgetPlaces();
        if (typed) {
            _options.readAgain();
        }
        model::publishDiscarded(_modName);
    }

    /**
     * Takes back the pending value of one setting: it has its baseline again, also an invalid one of its file, the game
     * has the baseline of one it has a preview of, and the mod's client is told the Discard of one it was told the
     * preview of. It ends the last Save, and its failure, as a set does.
     */
    void ConfigSpecStore::discard(const model::Setting& setting)
    {
        _keyNotes.reset();
        if (model::setsOthers(setting)) {
            for (const auto* target : setTargets(setting)) {
                discard(*target);
            }
            return;
        }
        if (const auto* color = std::get_if<model::ColorPartsStorage>(&setting.storage)) {
            for (const auto* part : colorParts(*color)) {
                if (part) {
                    discard(*part);
                }
            }
            return;
        }
        const auto found = _entries.find(&setting);
        if (found == _entries.end() || !found->second.pending) {
            return;
        }
        auto& entry = found->second;
        _saveFailure.clear();
        _lastSave.reset();
        entry.pending.reset();
        entry.pendingInvalid.clear();
        forgetPlaces();
        if (setting.valueOptions.typedOption) {
            _options.readAgain();
        }
        if (_previews.contains(&setting)) {
            preview(setting, entry);
        }
        previewToClient(setting, entry);
        model::publishDiscarded(_modName, &setting);
    }

    /**
     * The options of a choice: those it has or reads, and for one that takes a typed value, its value last while that
     * is none of them, so its list shows it and has it chosen. The value is the pending one, or else the baseline; an
     * empty text is not offered.
     */
    const std::vector<model::Option>& ConfigSpecStore::options(const model::Setting& setting) const
    {
        const auto& options = _options.of(setting);
        const auto found = setting.valueOptions.typedOption ? _entries.find(&setting) : _entries.end();
        if (found == _entries.end()) {
            return options;
        }
        const auto& entry = found->second;
        const auto& value = entry.pending ? entry.pending : entry.baseline;
        const auto* text = value ? std::get_if<std::string>(&*value) : nullptr;
        if (!text || text->empty() || std::ranges::any_of(options, [&value](const model::Option& option) {
                return model::sameValue(option.value, *value);
            })) {
            return options;
        }
        entry.typedOptions = options;
        entry.typedOptions.push_back({ .value = *value, .text = *text });
        return entry.typedOptions;
    }

    /**
     * Whether a choice with a typed entry has a pending value, which its client offers among its options.
     */
    bool ConfigSpecStore::hasPendingTyped() const
    {
        return std::ranges::any_of(_entries, [](const auto& entry) {
            return entry.first->valueOptions.typedOption && entry.second.pending;
        });
    }

    /**
     * The baseline of a dirty setting: none for a clean one, and for one whose file has a value of another type. A dirty
     * color kept in sliders has the color of their baselines, of those that are dirty, and the others' values.
     */
    std::optional<model::Value> ConfigSpecStore::savedValue(const model::Setting& setting)
    {
        if (model::setsOthers(setting)) {
            const auto option = isDirty(setting) ? setOption(setting, Reading::Saved) : std::nullopt;
            return option ? std::optional(setting.valueOptions.options[*option].value) : std::nullopt;
        }
        if (const auto* color = std::get_if<model::ColorPartsStorage>(&setting.storage)) {
            if (!isDirty(setting)) {
                return std::nullopt;
            }
            auto saved = model::colorPartsValue(colorParts(*color), [this](const model::Setting& part) {
                if (auto baseline = savedValue(part)) {
                    return model::StoredValue{ .value = std::move(*baseline), .available = true, .invalid = false, .reason = {} };
                }
                return value(part);
            });
            return saved.available ? std::optional(std::move(saved.value)) : std::nullopt;
        }
        const auto found = _entries.find(&setting);
        return found != _entries.end() && found->second.pending ? found->second.baseline : std::nullopt;
    }

    /**
     * A config spec has no hotkeys.
     */
    model::StoredValue ConfigSpecStore::hotkey(const model::Hotkey&)
    {
        return { .value = std::string(), .available = false, .invalid = false, .reason = "Not available: a config spec has no hotkeys." };
    }

    /**
     * What holds a key binding's key: what MCM has it bound to, as a hotkey's row asks it, with its Shift, Ctrl and Alt, a
     * control of the game or another mod's hotkey, and else another key binding (`keyBindingHolder`). Each keeps the key,
     * as the mod reads its own file and MCM never hears of it, so both run on it. MCM is not asked for a chord, which it
     * has none of, nor outside a loaded game, without MCM, and in VR.
     */
    std::optional<model::HotkeyHolder> ConfigSpecStore::keyHolder(const model::Setting& setting, const model::Value& value)
    {
        const auto key = mcmKeyOf(setting, value);
        const auto holder = key ? mcm::keyHolder(*key) : std::nullopt;
        if (!holder) {
            const auto combo = model::keyComboOf(setting.valueOptions.keyCodes, value);
            return combo ? keyBindingHolder(*combo, &setting) : std::nullopt;
        }
        auto name = holder->game || !holder->name.empty() ? holder->name : std::format("{}: {}", holder->modName, holder->id);
        return model::HotkeyHolder{ .game = holder->game,
            .shared = !holder->game,
            .name = std::move(name),
            .modName = holder->modName,
            .keyName = model::keyComboName({ .modifiers = key->modifiers, .held = {}, .key = key->keyCode }) };
    }

    /**
     * The key binding of a config spec that has a key, with its Shift, Ctrl, Alt and the buttons held, all the same: of
     * the mod that is selected, by its value now, but the setting asked for, and of the other config specs of the menu,
     * by their saved values, read from their files, or their defaults where a file has none. Each mod reads its own file,
     * so both keep the key (`shared`). None for no key and a free one.
     */
    std::optional<model::HotkeyHolder> ConfigSpecStore::keyBindingHolder(const model::KeyCombo& combo, const model::Setting* except)
    {
        if (combo.key == 0) {
            return std::nullopt;
        }
        const auto holderOf = [&combo](const model::Setting& setting, const std::string& modName) {
            return model::HotkeyHolder{ .game = false, .shared = true, .name = setting.text, .modName = modName, .keyName = model::keyComboName(combo) };
        };
        const auto holds = [&combo](const model::Setting& setting, const model::Value& value) {
            const auto held = model::keyComboOf(setting.valueOptions.keyCodes, value);
            return held && *held == combo;
        };
        for (const auto* setting : _settingList) {
            if (setting != except && setting->type == model::SettingType::KeyBinding) {
                if (const auto stored = value(*setting); stored.available && holds(*setting, stored.value)) {
                    return holderOf(*setting, _modDisplayName);
                }
            }
        }
        for (const auto& saved : savedKeys()) {
            if (saved.combo == combo && !(_mod && saved.modName == _modName)) {
                return model::HotkeyHolder{ .game = false, .shared = true, .name = saved.text, .modName = saved.modDisplayName, .keyName = model::keyComboName(combo) };
            }
        }
        return std::nullopt;
    }

    /**
     * The saved key bindings of every config spec of the menu that have a key, kept until a Save or the next read of the
     * selected mod: each file is read once, and a setting its file has no value of has its default.
     */
    const std::vector<ConfigSpecStore::SavedKey>& ConfigSpecStore::savedKeys()
    {
        if (_savedKeys) {
            return *_savedKeys;
        }
        auto& keys = _savedKeys.emplace();
        if (!_allMods) {
            return keys;
        }
        for (const auto& mod : *_allMods) {
            if (mod.source != model::Source::ConfigSpec) {
                continue;
            }
            std::vector<const model::Setting*> settings;
            addSettings(mod.frontPage.items, settings);
            addSettings(mod.pages, settings);
            std::map<std::string, std::unique_ptr<ModFile>, std::less<>> files;
            for (const auto* setting : settings) {
                const auto* storage = std::get_if<model::FileStorage>(&setting->storage);
                const auto file = storage ? mod.files.find(storage->file) : mod.files.end();
                if (setting->type != model::SettingType::KeyBinding || file == mod.files.end()) {
                    continue;
                }
                auto& read = files[storage->file];
                if (!read) {
                    const auto path = (file->second.root == model::FileRoot::Data ? _dataFolder : _myGamesFolder) / filePath(file->second);
                    read = file->second.format == model::FileFormat::Toml ? std::unique_ptr<ModFile>(std::make_unique<TomlFile>(path)) : std::make_unique<IniFile>(path);
                    if (std::filesystem::exists(path)) {
                        (void)read->read();
                    }
                }
                const auto saved = read->contains(storage->path) ? read->value(storage->path, setting->valueType) : std::unexpected(std::string());
                const auto keyValue = saved ? std::optional(*saved) : setting->defaultValue;
                const auto combo = keyValue ? model::keyComboOf(setting->valueOptions.keyCodes, *keyValue) : std::unexpected(std::string());
                if (combo && combo->key != 0) {
                    keys.push_back({ .combo = *combo, .modName = mod.name, .modDisplayName = mod.displayName, .text = setting->text });
                }
            }
        }
        return keys;
    }

    /**
     * What a key binding of the selected mod warns while another mod's key binding or MCM hotkey has its key too, as both
     * run on it: `Used by My Mod: Open too.`. A control of the game is a note of its help line (`gameKey`), as most keys
     * are one.
     */
    std::string ConfigSpecStore::sharedKey(const model::Setting& setting)
    {
        const auto* notes = keyNotes(setting);
        return notes ? notes->shared : std::string();
    }

    /**
     * What a key binding of the selected mod's help line notes while its key is a control of the game too, as both run on
     * it: `Also the game's Activate.`.
     */
    std::string ConfigSpecStore::gameKey(const model::Setting& setting)
    {
        const auto* notes = keyNotes(setting);
        return notes ? notes->game : std::string();
    }

    /**
     * What a key binding of the selected mod says of its key that something else has too, made for every key binding of
     * the mod at once, as one is first asked for after a change: an MCM hotkey or another key binding (`shared`), else
     * a control of the game (`game`). None for a key no other has, and in VR, where no key is read.
     */
    const ConfigSpecStore::KeyNotes* ConfigSpecStore::keyNotes(const model::Setting& setting)
    {
#ifdef ENABLE_FALLOUT_VR
        (void)setting;
        return nullptr;
#else
        if (!_keyNotes) {
            auto& notes = _keyNotes.emplace();
            for (const auto* keyed : _settingList) {
                if (keyed->type != model::SettingType::KeyBinding) {
                    continue;
                }
                const auto stored = value(*keyed);
                const auto combo = stored.available ? model::keyComboOf(keyed->valueOptions.keyCodes, stored.value) : std::unexpected(std::string());
                if (!combo || combo->key == 0) {
                    continue;
                }
                const auto key = mcmKeyOf(*keyed, stored.value);
                const auto mcmHolder = key ? mcm::keyHolder(*key) : std::nullopt;
                if (mcmHolder && !mcmHolder->game) {
                    notes[keyed].shared = std::format("Used by {}: {} too.", mcmHolder->modName, mcmHolder->name.empty() ? mcmHolder->id : mcmHolder->name);
                } else if (const auto holder = keyBindingHolder(*combo, keyed)) {
                    notes[keyed].shared = std::format("Used by {}: {} too.", holder->modName, holder->name);
                } else if (const auto control = key ? mcm::gameControlOf(*key) : std::nullopt) {
                    notes[keyed].game = std::format("Also the game's {}.", *control);
                }
            }
        }
        const auto found = _keyNotes->find(&setting);
        return found != _keyNotes->end() ? &found->second : nullptr;
#endif
    }

    /**
     * Runs the action of a button at once: a `CallFunction` and a `CallGlobalFunction` call their function,
     * which Papyrus runs on its own time, and a `RunConsoleCommand` runs its line in the console.
     * Returns false for a row with no action, for an action the store does not run, and for a function whose
     * form or script is not in the game.
     */
    /**
     * The value of a state of the mod's client, which it asks once a frame. Not available while the client does not
     * answer it, and for a mod with no client.
     */
    model::StoredValue ConfigSpecStore::clientState(const std::string_view name)
    {
        auto key = common::str_tolower(std::string(name));
        auto found = _clientStates.find(key);
        if (found == _clientStates.end()) {
            found = _clientStates.emplace(std::move(key), _clientCalls.state(_modName, name)).first;
        }
        if (!found->second) {
            return { .value = {}, .available = false, .invalid = false, .reason = "Not available: its mod's client does not answer it." };
        }
        return { .value = *found->second, .available = true, .invalid = false, .reason = {} };
    }

    /**
     * The value of a setting of the game's INI as the game runs now, which its settings menu changes while the menu is
     * open. Not available for one the game does not have, and for a color.
     */
    model::StoredValue ConfigSpecStore::gameIniSetting(const std::string_view name)
    {
        auto value = getGameIniSetting(name);
        if (!value) {
            return { .value = {}, .available = false, .invalid = false, .reason = "Not available: the game's INI has no such setting." };
        }
        return { .value = std::move(*value), .available = true, .invalid = false, .reason = {} };
    }

    /**
     * Tells the mod's client that a page of its config spec that has an `id` is left and another is shown, as the
     * player goes to it. Nothing for the page that is shown already.
     */
    void ConfigSpecStore::showPage(const model::Page* page)
    {
        const std::string pageId = page ? page->id : std::string();
        if (_modName.empty() || pageId == _pageId) {
            return;
        }
        if (!_pageId.empty()) {
            _clientCalls.send(_modName, model::ClientEvent::PageLeft, _pageId);
        }
        _pageId = pageId;
        if (!_pageId.empty()) {
            _clientCalls.send(_modName, model::ClientEvent::PageShown, _pageId);
        }
    }

    /**
     * Tells the mod's client what the ray is on as it changes: the ids of the item's row and of the groups it is in,
     * innermost first, and none for no item. Nothing while it is what the client was told last.
     */
    void ConfigSpecStore::showPointed(const model::Item* item)
    {
        auto ids = item && _mod ? pointedIds(*_mod, *item) : std::vector<std::string>();
        if (_modName.empty() || ids == _pointed) {
            return;
        }
        _pointed = std::move(ids);
        _clientCalls.sendPointed(_modName, _pointed);
    }

    /**
     * Reads the values of the mod's files and of the game again, as its own UI can have changed them while the menu
     * was minimized. A clean setting takes its new value as its baseline. A pending one stays the player's, as Save
     * keeps it, and is clean where the new value is the player's. One the game or the mod's client has a preview of
     * keeps its baseline: the game, or the state, has the preview.
     */
    void ConfigSpecStore::readAgain()
    {
        _savedKeys.reset();
        _keyNotes.reset();
        if (!_mod) {
            return;
        }
        auto before = std::move(_entries);
        _entries.clear();
        _files.clear();
        _filePaths.clear();
        _settingList.clear();
        _settings.clear();
        _colorOfPart.clear();
        _limits.clear();
        _limitsOf.clear();
        _options.clear();
        readValues(*_mod);
        for (auto& [setting, entry] : _entries) {
            const auto found = before.find(setting);
            if (found == before.end() || !entry.notAvailable.empty()) {
                continue;
            }
            if (_previews.contains(setting) || (std::holds_alternative<model::ClientStateStorage>(setting->storage) && _clientPreviews.contains(setting))) {
                entry.baseline = found->second.baseline;
            }
            const auto& pending = found->second.pending;
            if (pending && !(entry.baseline && model::sameValue(*pending, *entry.baseline))) {
                entry.pending = pending;
                entry.pendingInvalid = found->second.pendingInvalid;
            }
        }
        forgetPlaces();
        // the options were read with nothing pending
        if (hasPendingTyped()) {
            _options.readAgain();
        }
        // a setting the client shows that is clean now, as its file has the player's value, ends its preview
        for (auto preview = _clientPreviews.begin(); preview != _clientPreviews.end();) {
            const auto entry = _entries.find(preview->first);
            if (entry == _entries.end() || !entry->second.pending) {
                discardOnClient(preview->second);
                preview = _clientPreviews.erase(preview);
            } else {
                ++preview;
            }
        }
        logger::info("Read the values of '{}' again", _modName);
    }

    /**
     * Sets a pending value the mod's client hands the menu, of a setting by its id, in its valueType, as the player's
     * edit is set: a `live` one is previewed and told to the client. Unlike the player's, a value that is no value of its
     * setting is not set. The result says why one is not: its mod is not the session's, the id is no setting's, the
     * setting is read-only or not available, the value is of another type or no value of the setting, or it turns on a
     * switcher that its section's `maxOn` holds off.
     */
    std::expected<void, std::string> ConfigSpecStore::setPendingValue(const std::string_view modName, const std::string_view id, const model::Value& value)
    {
        if (!_mod || common::str_tolower(std::string(modName)) != common::str_tolower(_modName)) {
            return std::unexpected(std::string("the menu does not show its mod"));
        }
        const auto found = _settings.find(id);
        if (found == _settings.end()) {
            return std::unexpected(std::string("its config spec has no setting of that id"));
        }
        const auto& setting = *found->second;
        if (setting.readOnly) {
            return std::unexpected(std::string("the setting is read-only"));
        }
        if (const auto& entry = _entries.at(&setting); !entry.notAvailable.empty()) {
            return std::unexpected(entry.notAvailable);
        }
        if (!isOfType(value, setting.valueType)) {
            return std::unexpected(std::format("{} is not of the setting's valueType", valueText(value)));
        }
        const auto& options = _options.of(setting);
        auto typed = controlValue(setting, options, value).and_then([&setting](const model::Value& control) {
            return typedValue(setting, control);
        });
        if (!typed) {
            return std::unexpected(std::format("{} is not a value its control shows", valueText(value)));
        }
        typed = asFileOption(setting, options, std::move(*typed));
        if (auto reason = typedReason(setting, options, *typed); !reason.empty()) {
            return std::unexpected(std::move(reason));
        }
        if (const auto* on = std::get_if<bool>(&*typed); on && *on) {
            if (auto reason = limitReason(setting); !reason.empty()) {
                return std::unexpected(std::move(reason));
            }
        }
        set(setting, *typed);
        return {};
    }

    /**
     * Forgets the states of the mod's client asked in the frame before, so each is asked again.
     */
    void ConfigSpecStore::startFrame()
    {
        _clientStates.clear();
    }

    /**
     * Why an action does not run: a function of the mod's DLL whose client is not there, is cut off, or did not
     * register it. Empty for any other.
     */
    std::string ConfigSpecStore::notRunnable(const model::Action& action) const
    {
        const auto* native = std::get_if<model::NativeFunction>(&action);
        return native ? _clientCalls.notRunnable(_modName, _modDisplayName, native->function) : std::string();
    }

    /**
     * Why a setting is not previewed by its mod's client: it is not `live`, the client is not loaded or is cut off, or
     * the setting is overridden.
     * Nothing would move in the world as it is tuned then. Empty for one that is.
     */
    std::string ConfigSpecStore::notPreviewed(const model::Setting& setting) const
    {
        if (applies(setting) != model::Applies::Live) {
            return "Not available: its change does not show as it is made, so nothing would move in the world.";
        }
        if (!_clientCalls.isConnected(_modName)) {
            return std::format("Not available: it needs {}'s DLL to show its change, and that is not loaded.", _modDisplayName);
        }
        if (const auto entry = _entries.find(&setting); entry != _entries.end() && !entry->second.overrides.empty()) {
            return std::format("Not available: {} sets it in place of its own value, so nothing would move in the world.", entry->second.overrides.front().owner);
        }
        return {};
    }

    /**
     * Runs an action at once: a script, console command, desktop web link or function of the mod's DLL.
     * A browser launch or native function that fails gives a message for the button's help line.
     */
    model::ActionResult ConfigSpecStore::run(const model::Action& action)
    {
        if (const auto* call = std::get_if<model::CallFunction>(&action)) {
            return { .ran = callFunction(*call), .failed = false, .message = {} };
        }
        if (const auto* command = std::get_if<model::ConsoleCommand>(&action)) {
            return { .ran = runConsoleCommand(*command), .failed = false, .message = {} };
        }
        if (const auto* link = std::get_if<model::WebLink>(&action)) {
            const bool opened = openWebLink(*link);
            return { .ran = true, .failed = !opened, .message = opened ? "Opened in your desktop browser." : "Could not open the link in your desktop browser." };
        }
        if (const auto* native = std::get_if<model::NativeFunction>(&action); native && notRunnable(action).empty()) {
            auto result = _clientCalls.call(_modName, native->function, native->arguments);
            return { .ran = true, .failed = !result.done, .message = std::move(result.message) };
        }
        return {};
    }

    /**
     * Writes the value a `live` setting of the game has now into the game: its pending value, as a preview,
     * or its baseline, as it is set back. The baseline of one that is previewed is kept, which a Discard
     * writes back, and so does the end of the session. A pending value of an overridden setting is not written.
     */
    void ConfigSpecStore::preview(const model::Setting& setting, const Entry& entry)
    {
        // an overridden setting shows no change before its Save, as none shows after it
        if (entry.pending && !entry.overrides.empty()) {
            return;
        }
        const auto& shown = entry.pending ? *entry.pending : *entry.baseline;
        if (!writeGame(setting.storage, storedValue(setting, shown))) {
            logger::warn("The change of '{}' to {} is not previewed: it is not in the game", _modName, gameName(setting.storage));
            return;
        }
        if (entry.pending) {
            _previews.insert_or_assign(&setting, Preview{ .storage = setting.storage, .baseline = storedValue(setting, *entry.baseline) });
        } else {
            _previews.erase(&setting);
        }
    }

    /**
     * Tells the mod's client the change of a `live` setting: its valid pending value, as a Preview, with the value it was
     * told before, its baseline at first, and a Discard back to the baseline as the setting is clean again. A Preview
     * within `_previewInterval` of the one before is held, and told by `frameUpdate` once it is past. A setting of
     * the game is in it already, as the store previews it first, and the client can do what more it needs. One of a
     * state of the client is applied by the client as it is told it. An invalid pending value leaves the client with the
     * preview before it. Nothing for a setting that is not `live`, and no Preview for one that is overridden.
     */
    void ConfigSpecStore::previewToClient(const model::Setting& setting, const Entry& entry)
    {
        const bool told =
            std::holds_alternative<model::FileStorage>(setting.storage) || isInGame(setting.storage) || std::holds_alternative<model::ClientStateStorage>(setting.storage);
        if (setting.applies != model::Applies::Live || !told || !_mod) {
            return;
        }
        const auto found = _clientPreviews.find(&setting);
        if (!entry.pending) {
            if (found != _clientPreviews.end()) {
                discardOnClient(found->second);
                _clientPreviews.erase(found);
            }
            return;
        }
        // an overridden setting is not previewed: the preview would show a change its Save then takes back, as the
        // override applies again
        if (!entry.pendingInvalid.empty() || !entry.overrides.empty()) {
            return;
        }
        auto value = storedValue(setting, *entry.pending);
        if (found != _clientPreviews.end()) {
            auto& preview = found->second;
            if (model::sameValue(preview.change.value, value)) {
                preview.held.reset();
                return;
            }
            preview.held = std::move(value);
            tellHeld(preview, _clock());
            return;
        }
        const auto baseline = clientBaseline(setting, entry.baseline, value);
        ClientPreview preview{ .change = { .setting = clientSetting(setting), .previous = baseline, .value = std::move(value), .phase = model::ChangePhase::Preview },
            .baseline = baseline,
            .toldAt = _clock() };
        _clientCalls.sendChange(_modName, preview.change);
        _clientPreviews.emplace(&setting, std::move(preview));
    }

    /**
     * Tells the mod's client the value a preview holds, once `_previewInterval` is past since it was told the one
     * before: a value dragged changes in every frame, and a mod can take long to apply one.
     */
    void ConfigSpecStore::tellHeld(ClientPreview& preview, const std::chrono::steady_clock::time_point now) const
    {
        if (!preview.held || now - preview.toldAt < _previewInterval) {
            return;
        }
        preview.change.previous = std::exchange(preview.change.value, std::move(*preview.held));
        preview.held.reset();
        preview.change.phase = model::ChangePhase::Preview;
        preview.toldAt = now;
        _clientCalls.sendChange(_modName, preview.change);
    }

    /**
     * Tells the mod's client the last value of each preview it was not told yet, as its interval is past, so the value
     * a drag ends on is previewed.
     */
    void ConfigSpecStore::frameUpdate()
    {
        if (_clientPreviews.empty()) {
            return;
        }
        const auto now = _clock();
        for (auto& preview : _clientPreviews | std::views::values) {
            tellHeld(preview, now);
        }
    }

    /**
     * A setting as the mod's client is told it: its id and type, and where it is kept, in a file of the mod, in the game
     * or in a state of the client.
     */
    /**
     * The settings the options of a choice that sets other settings set, by their `sets` and their `alsoSets`, each once,
     * in the order the options name them. An id of no setting of the session is left out.
     */
    std::vector<const model::Setting*> ConfigSpecStore::setTargets(const model::Setting& choice) const
    {
        std::vector<const model::Setting*> targets;
        for (const auto& option : choice.valueOptions.options) {
            for (const auto* sets : { &option.sets, &option.alsoSets }) {
                for (const auto& set : *sets) {
                    const auto found = _settings.find(set.setting);
                    if (found != _settings.end() && std::ranges::find(targets, found->second) == targets.end()) {
                        targets.push_back(found->second);
                    }
                }
            }
        }
        return targets;
    }

    /**
     * The option of a choice that sets other settings that their values are: the first whose sets they all have, as
     * `model::hasSetValue` matches one. Of their values now, their defaults, or their baselines while they are dirty. An
     * option that sets nothing is never one, nor one whose setting has no such value. None for no option.
     */
    std::optional<std::size_t> ConfigSpecStore::setOption(const model::Setting& choice, const Reading reading)
    {
        const auto valueOf = [this, reading](const model::Setting& target) -> std::optional<model::Value> {
            if (reading == Reading::Default) {
                return defaultValue(target);
            }
            if (reading == Reading::Saved) {
                if (auto saved = savedValue(target)) {
                    return saved;
                }
            }
            const auto stored = value(target);
            return stored.available ? std::optional(stored.value) : std::nullopt;
        };
        const auto& options = choice.valueOptions.options;
        for (std::size_t place = 0; place < options.size(); ++place) {
            const auto& sets = options[place].sets;
            const bool holds = !sets.empty() && std::ranges::all_of(sets, [this, &valueOf](const model::OptionSet& set) {
                const auto found = _settings.find(set.setting);
                const auto have = found != _settings.end() ? valueOf(*found->second) : std::nullopt;
                return have && model::hasSetValue(*found->second, *have, set.value);
            });
            if (holds) {
                return place;
            }
        }
        return std::nullopt;
    }

    /**
     * Sets the values an option of a choice that sets other settings sets, its `sets` and its `alsoSets`, each a pending
     * value of its own setting, previewed and saved as any: a transform's and a color's on the parts it names. A setting
     * that is read-only or not available is left as it is. Returns false for a value that is no option.
     */
    bool ConfigSpecStore::pickSets(const model::Setting& choice, const model::Value& picked)
    {
        const auto& options = choice.valueOptions.options;
        const auto option = std::ranges::find_if(options, [&picked](const model::Option& candidate) {
            return model::sameValue(candidate.value, picked);
        });
        if (option == options.end()) {
            return false;
        }
        for (const auto* sets : { &option->sets, &option->alsoSets }) {
            for (const auto& setValue : *sets) {
                const auto found = _settings.find(setValue.setting);
                if (found == _settings.end() || found->second->readOnly) {
                    continue;
                }
                const auto& target = *found->second;
                if (const auto current = value(target); current.available) {
                    set(target, model::withSetValue(target, current.value, setValue.value));
                }
            }
        }
        return true;
    }

    model::ClientSetting ConfigSpecStore::clientSetting(const model::Setting& setting) const
    {
        model::ClientSetting told{ .id = setting.id, .valueType = setting.valueType };
        if (const auto* storage = std::get_if<model::FileStorage>(&setting.storage)) {
            told.file = clientFile(storage->file);
            told.path = storage->path;
        } else if (const auto* global = std::get_if<model::GlobalStorage>(&setting.storage)) {
            told.form = formText(global->plugin, global->formId);
        } else if (const auto* property = std::get_if<model::PropertyStorage>(&setting.storage)) {
            told.form = formText(property->plugin, property->formId);
            told.script = property->script;
            told.property = property->name;
        } else if (const auto* state = std::get_if<model::ClientStateStorage>(&setting.storage)) {
            told.clientState = state->name;
        }
        return told;
    }

    /**
     * A file of the mod as its client is told it: its name in the config spec, its format and its absolute path, from
     * the game's Data folder or from `My Games`. One the config spec does not have has no path.
     */
    model::ClientFile ConfigSpecStore::clientFile(const std::string& name) const
    {
        const auto file = _mod->files.find(name);
        if (file == _mod->files.end()) {
            return { .name = name };
        }
        const auto found = _filePaths.find(name);
        auto path = found != _filePaths.end() ? found->second : pathOf(file->second);
        // the API's texts are UTF-8
        const auto text = path.make_preferred().u8string();
        return { .name = name, .format = file->second.format, .path = std::string(text.begin(), text.end()) };
    }

    /**
     * Tells the mod's client that a setting it shows a preview of is back at its baseline.
     */
    void ConfigSpecStore::discardOnClient(ClientPreview& preview) const
    {
        preview.held.reset();
        preview.change.previous = std::exchange(preview.change.value, preview.baseline);
        preview.change.phase = model::ChangePhase::Discard;
        _clientCalls.sendChange(_modName, preview.change);
    }

    /**
     * Writes the baseline of each setting of the game that is previewed back into the game, and tells the mod's client
     * that each `live` setting it shows a preview of is back at its baseline, so no preview outlives the change it shows.
     */
    void ConfigSpecStore::rollBack()
    {
        // the game has the baseline before the client is told it
        for (const auto& preview : _previews | std::views::values) {
            writeGame(preview.storage, preview.baseline);
        }
        _previews.clear();
        for (auto& preview : _clientPreviews | std::views::values) {
            discardOnClient(preview);
        }
        _clientPreviews.clear();
    }
}
