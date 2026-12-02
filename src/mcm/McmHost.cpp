#include "McmHost.h"

#include "McmKeybinds.h"
#include "core/game/PlayerNodes.h"
#include "flat/game/HiddenMenu.h"

namespace
{
    using namespace mods_config;

    // the menu of the mod's that hosts MCM's calls, and the game's menu whose movie it loads
    constexpr auto HOST_MENU = "ModsConfigFO4_McmHost";
    constexpr auto GAME_MOVIE = "MainMenu";

    // MCM's folder in the game
    constexpr auto MCM_FOLDER = R"(Data\MCM)";

    // what GetKeybind's keybindType says: a hotkey of a mod, and a control of the game
    constexpr std::int32_t KEYBIND_OF_MCM = 1;
    constexpr std::int32_t KEYBIND_OF_GAME = 2;

    using GFxValue = RE::Scaleform::GFx::Value;

    /**
     * The hidden menu with the game's MainMenu.swf, which MCM adds its calls to: at the HUD's depth, never shown or
     * advanced, taking no input, and not keeping the game from saving.
     */
    class McmHostMenu final : public f4cf::game::HiddenMenu
    {
    public:
        McmHostMenu()
            : HiddenMenu(HOST_MENU, GAME_MOVIE)
        {
            depthPriority = RE::UI_DEPTH_PRIORITY::kHUD;
            menuFlags.set(RE::UI_MENU_FLAGS::kAllowSaving,
                RE::UI_MENU_FLAGS::kCompanionAppAllowed,
                RE::UI_MENU_FLAGS::kAdvancesUnderPauseMenu,
                RE::UI_MENU_FLAGS::kRendersUnderPauseMenu,
                RE::UI_MENU_FLAGS::kDontHideCursorWhenTopmost);
        }

        static RE::IMenu* create(const RE::UIMessage&)
        {
            return new McmHostMenu();
        }
    };

    /**
     * A whole number member of a value MCM returns, and 0 for one that is not there.
     */
    std::int32_t intMember(const GFxValue& value, const char* name)
    {
        GFxValue member;
        if (!value.GetMember(name, &member)) {
            return 0;
        }
        return member.IsInt()      ? member.GetInt()
               : member.IsUInt()   ? static_cast<std::int32_t>(member.GetUInt())
               : member.IsNumber() ? static_cast<std::int32_t>(member.GetNumber())
                                   : 0;
    }

    /**
     * A text member of a value MCM returns, and empty for one that is not there.
     */
    std::string textMember(const GFxValue& value, const char* name)
    {
        GFxValue member;
        return value.GetMember(name, &member) && member.IsString() ? std::string(member.GetString()) : std::string();
    }
}

namespace mods_config::mcm
{
    /**
     * As a game session starts: registers the hidden menu once and asks the game to open it, and reads whether the
     * player's file of MCM has keys, for a new game, where MCM has none.
     */
    void McmHost::open()
    {
        if (!_registered) {
            _registered = f4cf::game::registerHiddenMenu(HOST_MENU, &McmHostMenu::create);
        }
        if (_registered) {
            f4cf::game::showMenu(HOST_MENU);
        }
        _playerFileHasKeys = McmKeybinds::playerFileHasKeys(MCM_FOLDER);
        _heldKeys = false;
    }

    /**
     * Why a hotkey's key cannot be picked now, as the help line of its row says: not before a game is loaded, not where
     * MCM gave the hidden movie no calls, and not while MCM holds no keys though its file has some, as in a new game before
     * a save is loaded, where a Save would write the file with the new key alone. Once MCM held a key in the session, it
     * holding none is the player's doing, which binds as any other. Empty while a key can be picked.
     */
    std::string McmHost::whyNotBindable()
    {
        const auto* ui = RE::UI::GetSingleton();
        if (!f4cf::game::isPlayerLoaded() || !ui || ui->GetMenuOpen("MainMenu")) {
            return "Bind its key in a loaded game.";
        }
        if (!mcmMovie()) {
            return "MCM's calls are not there: bind its key in MCM's menu.";
        }
        if (_playerFileHasKeys && !_heldKeys) {
            const auto count = keybindCount();
            _heldKeys = count && *count > 0;
            if (count == 0u) {
                return "Load a save first: MCM reads the player's hotkeys as a save loads.";
            }
        }
        return {};
    }

    /**
     * What MCM has a key bound to, as its menu asks it: a hotkey of a mod, or a control of the game. None for a free key,
     * and while the hidden movie has no calls.
     */
    std::optional<KeyHolder> McmHost::getKeybind(const model::HotkeyKey key)
    {
        auto* movie = mcmMovie();
        if (!movie) {
            return std::nullopt;
        }
        GFxValue args[2]{ GFxValue(static_cast<std::int32_t>(key.keyCode)), GFxValue(static_cast<std::int32_t>(key.modifiers)) };
        GFxValue info;
        if (!movie->Invoke("root.mcm.GetKeybind", &info, args, 2) || !info.IsObject()) {
            return std::nullopt;
        }
        const auto type = intMember(info, "keybindType");
        if (type != KEYBIND_OF_MCM && type != KEYBIND_OF_GAME) {
            return std::nullopt;
        }
        return KeyHolder{ .game = type == KEYBIND_OF_GAME, .modName = textMember(info, "modName"), .id = textMember(info, "keybindID"), .name = textMember(info, "keybindName") };
    }

    /**
     * Calls one of MCM's functions on the hidden movie, `root.mcm.<function>`, with its arguments. Returns what it returns,
     * which is whether it did what it was asked, and false while the hidden movie has no calls. A function that returns
     * nothing, as OnMCMClose, gives true once it is called.
     */
    bool McmHost::call(const char* function, const GFxValue* args, const std::uint32_t count)
    {
        auto* movie = mcmMovie();
        if (!movie) {
            logger::warn("MCM's {} is not called: the hidden movie has no MCM calls", function);
            return false;
        }
        GFxValue result;
        if (!movie->Invoke(std::format("root.mcm.{}", function).c_str(), &result, args, count)) {
            logger::warn("MCM's {} could not be called", function);
            return false;
        }
        return !result.IsBoolean() || result.GetBoolean();
    }

    /**
     * The hidden movie, while its menu is open and MCM added its calls to it. None else.
     */
    RE::Scaleform::GFx::Movie* McmHost::mcmMovie() const
    {
        auto* ui = RE::UI::GetSingleton();
        if (!ui || !ui->GetMenuOpen(HOST_MENU)) {
            return nullptr;
        }
        const auto menu = ui->GetMenu(HOST_MENU);
        auto* movie = menu ? menu->uiMovie.get() : nullptr;
        GFxValue mcm;
        return movie && movie->GetVariable(&mcm, "root.mcm") && mcm.IsObject() ? movie : nullptr;
    }

    /**
     * How many keys MCM holds now, of every mod. None while the hidden movie has no calls.
     */
    std::optional<std::size_t> McmHost::keybindCount() const
    {
        auto* movie = mcmMovie();
        GFxValue all;
        if (!movie || !movie->Invoke("root.mcm.GetAllKeybinds", &all, nullptr, 0) || !all.IsArray()) {
            return std::nullopt;
        }
        return all.GetArraySize();
    }
}
