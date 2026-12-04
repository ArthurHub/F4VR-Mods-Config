#include "FlatGameMenu.h"

#include "Config.h"
#include "core/game/GameUtils.h"
#include "flat/game/GameInput.h"
#include "flat/imgui/GamepadCursor.h"
#include "mcm/McmHost.h"

namespace mods_config
{
    /**
     * Gives the gamepad's cursor and its scroll the config's speeds.
     */
    void FlatGameMenu::applyInputLook()
    {
        imgui::setGamepadCursor({ .cursorSpeed = g_config.gamepadCursorSpeed, .scrollSpeed = g_config.gamepadScrollSpeed });
    }

    bool FlatGameMenu::isGameMenuTakingInput()
    {
        return game::isGameMenuTakingInput();
    }

    /**
     * Whether a hotkey's key can be picked now, as MCM's calls in the mod's hidden movie can bind it: in a loaded game,
     * the pause menu open or not. Else why not.
     */
    menu::HotkeyBinding FlatGameMenu::hotkeyBinding()
    {
        auto why = mcm::McmHost::get().whyNotBindable();
        return { .bindable = why.empty(), .why = std::move(why) };
    }

    /**
     * The keys and mouse buttons pressed in this frame, read from the game's input queue, with the Shift, Ctrl and Alt
     * held as each went down.
     */
    std::vector<model::HotkeyKey> FlatGameMenu::keyPresses()
    {
        std::vector<model::HotkeyKey> presses;
        for (const auto& press : game::GameInput::get().pressedKeys()) {
            presses.push_back({ .keyCode = press.keyCode, .modifiers = press.modifiers });
        }
        return presses;
    }

    /**
     * The keys and buttons let go of in this frame, read from the game's input queue.
     */
    std::vector<std::uint32_t> FlatGameMenu::keyReleases()
    {
        std::vector<std::uint32_t> releases;
        for (const auto& edge : game::GameInput::get().edges()) {
            if (!edge.down) {
                releases.push_back(edge.keyCode);
            }
        }
        return releases;
    }

    /**
     * Whether the game has a gamepad connected, as its input devices say.
     */
    bool FlatGameMenu::isGamepadConnected()
    {
        const auto* devices = RE::BSInputDeviceManager::GetSingleton();
        return devices && devices->IsGamepadConnected();
    }
}
