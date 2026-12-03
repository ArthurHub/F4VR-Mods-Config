#include "FlatGameMenu.h"

#include "Config.h"
#include "Theme.h"
#include "core/game/GameUtils.h"
#include "core/imgui/ImGuiSettings.h"
#include "core/imgui/ImGuiTheme.h"
#include "core/imgui/controls/Controls.h"
#include "flat/game/GameInput.h"
#include "flat/imgui/CanvasWindow.h"
#include "flat/imgui/GamepadCursor.h"
#include "flat/render/ScreenSize.h"
#include "mcm/McmHost.h"
#include "menu/FlatPlacement.h"

namespace
{
    // Esc, by F4SE's code: Back, which the framework keeps from the game while the panel takes the input
    constexpr std::uint32_t ESCAPE_KEY = 0x1B;

    // the room the badge's content is laid out in, in layout pixels: more than it takes, so the canvas follows its content
    constexpr imgui::CanvasSize BADGE_ROOM{ .width = 640.0f, .height = 320.0f };
}

namespace mods_config
{
    /**
     * Puts the menu's panel on the screen: a dedicated, interactive canvas that is a window the mouse moves and resizes,
     * which takes the mouse and the keys while it is shown, and the badge of the minimized panel, hidden. A drag of the
     * window tells the menu where it left it, as shares of the screen. None starts while a hotkey's row waits for a key, which a press of
     * a mouse button picks.
     */
    void FlatGameMenu::openPanel(menu::PanelHandlers handlers)
    {
        const auto width = static_cast<int>(menu::FLAT_PANEL_MIN_WIDTH);
        const auto height = static_cast<int>(menu::FLAT_PANEL_MIN_HEIGHT);
        _panel = std::make_unique<imgui::Canvas>("ModsConfigFO4_Panel", width, height);
        // the menu's one large canvas: at this size it needs a texture of its own, and a dropdown's list or a dialog opens inside it
        _panel->setDedicated(true);
        _panel->setInteractive(true);
        _waitingForKey = std::move(handlers.waitingForKey);
        imgui::setWindow(*_panel,
            { .minSize = { .width = menu::FLAT_PANEL_MIN_WIDTH, .height = menu::FLAT_PANEL_MIN_HEIGHT },
                .onChanged =
                    [windowChanged = std::move(handlers.windowChanged)](const imgui::CanvasRect& rect) {
                        const auto screen = render::screenSize();
                        if (windowChanged) {
                            windowChanged(menu::flatPanelShares(screen.width, screen.height, rect.left, rect.top, rect.width, rect.height));
                        }
                    },
                .dragsAllowed =
                    [this] {
                        return !_waitingForKey || !_waitingForKey();
                    } });
        _panel->setContent(std::move(handlers.draw));
        _panel->setPlacement([this](imgui::CanvasPlacement& out) {
            return placePanel(out);
        });

        _badge = std::make_unique<imgui::Canvas>("ModsConfigFO4_Badge", static_cast<int>(BADGE_ROOM.width), static_cast<int>(BADGE_ROOM.height));
        _badge->setAvailableContentSize(BADGE_ROOM);
        _badge->setContent(std::move(handlers.drawMinimized));
        _badge->setPlacement([this](imgui::CanvasPlacement& out) {
            return placeBadge(out);
        });
        _badgeShown = false;
        applyPanelLook();
    }

    void FlatGameMenu::closePanel()
    {
        _panel.reset();
        _badge.reset();
        _badgeShown = false;
        dropAllTextures();
    }

    void FlatGameMenu::setPanelShown(const bool shown)
    {
        _panel->setVisible(shown);
    }

    void FlatGameMenu::setMinimizedShown(const bool shown)
    {
        _badgeShown = shown;
    }

    /**
     * Gives the framework the design system's theme with the config's see-through, and the panel and the badge its look.
     * The panel's size on the screen follows the config each frame, in its placement.
     */
    void FlatGameMenu::applyPanelLook()
    {
        auto look = theme::designTheme();
        look.glass.a = static_cast<float>(g_config.panelBackgroundOpacity) / 255.0f;
        controls::get().setTheme(look);
        imgui::dressCanvas(*_panel, look);
        imgui::dressCanvas(*_badge, look);
        imgui::setGamepadCursor({ .cursorSpeed = g_config.gamepadCursorSpeed, .scrollSpeed = g_config.gamepadScrollSpeed });
    }

    /**
     * A press of Esc or of the gamepad's B while the panel is shown: the framework keeps it from the game then, so it does
     * not open the pause menu as well. While a row waits for a key, B is the key and not Back; Esc cancels the wait.
     */
    bool FlatGameMenu::backPressed()
    {
        if (!_panel || !_panel->isVisible()) {
            return false;
        }
        const auto& input = game::GameInput::get();
        return input.wasPressed(ESCAPE_KEY) || (input.wasPressed(game::GameInput::GAMEPAD_B) && !(_waitingForKey && _waitingForKey()));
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

    /**
     * The panel's window from the config's shares of the screen, and its layout's size from it at the scale of its text
     * size, worked out each frame from the screen's size: the framework keeps it on the screen and at its least size.
     * The canvases are rasterized at that scale, so the text is sharp: the framework follows a change of it.
     */
    bool FlatGameMenu::placePanel(imgui::CanvasPlacement& out)
    {
        const auto screen = render::screenSize();
        const auto window = menu::flatPanelWindow(screen.width, screen.height, g_config.flatPanel);
        _scale = window.scale;
        imgui::setSupersample(_scale);
        _panel->setPixelSize(static_cast<int>(std::lround(window.width / _scale)), static_cast<int>(std::lround(window.height / _scale)));
        out.screenX = window.left;
        out.screenY = window.top;
        out.screenScale = _scale;
        return true;
    }

    /**
     * The badge at the top right of the screen, at the panel's scale, while the menu is minimized and no game menu takes
     * the input: not over the Pip-Boy, a terminal or the pause menu. It is sized to its content once that is measured,
     * and shown from then.
     */
    bool FlatGameMenu::placeBadge(imgui::CanvasPlacement& out)
    {
        if (!_badgeShown || game::isGameMenuTakingInput()) {
            return false;
        }
        const auto& measured = _badge->measuredContentSize();
        if (measured) {
            const auto& padding = _badge->padding();
            const float edges = 2.0f * _badge->borderThickness();
            _badge->setPixelSize(static_cast<int>(std::ceil(measured->width + padding.left + padding.right + edges)),
                static_cast<int>(std::ceil(measured->height + padding.top + padding.bottom + edges)));
        }
        const auto screen = render::screenSize();
        const auto placement = menu::flatBadgePlacement(screen.width, screen.height, static_cast<float>(_badge->pixelWidth()), _scale);
        out.screenX = placement.left;
        out.screenY = placement.top;
        out.screenScale = placement.scale;
        out.show = measured.has_value();
        return true;
    }
}
