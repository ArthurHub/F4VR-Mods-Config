// What the checker has in place of the mod's functions that call the game, as there is no game: a value the game keeps,
// as a global or a script's property, is not there, and nothing is run or sent. The checker reads only the files.

#include "GameActions.h"
#include "GameValues.h"
#include "mcm/McmKeybindCalls.h"

namespace mods_config
{
    std::optional<float> getGlobal(const model::GlobalStorage&)
    {
        return std::nullopt;
    }

    bool setGlobal(const model::GlobalStorage&, float)
    {
        return false;
    }

    std::optional<model::Value> getProperty(const model::PropertyStorage&)
    {
        return std::nullopt;
    }

    bool setProperty(const model::PropertyStorage&, const model::Value&)
    {
        return false;
    }

    std::optional<std::vector<std::string>> getOptionTexts(const model::GameOptions&)
    {
        return std::nullopt;
    }

    std::string getFormText(const model::GameText&)
    {
        return {};
    }

    std::optional<model::Value> getGameIniSetting(std::string_view)
    {
        return std::nullopt;
    }

    bool callFunction(const model::CallFunction&)
    {
        return false;
    }

    bool runConsoleCommand(const model::ConsoleCommand&)
    {
        return false;
    }

    bool openWebLink(const model::WebLink&)
    {
        return false;
    }

    void sendSavedMessage(const std::string&, const std::vector<std::string>&)
    {}
}

// MCM is not there: no key is held, and none is taken
namespace mods_config::mcm
{
    std::optional<KeyHolder> keyHolder(model::HotkeyKey)
    {
        return std::nullopt;
    }

    std::optional<std::string> gameControlOf(model::HotkeyKey)
    {
        return std::nullopt;
    }

    bool clearKeybind(model::HotkeyKey)
    {
        return false;
    }

    void commitKeybinds()
    {}
}
