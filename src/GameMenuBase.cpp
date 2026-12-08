#include "GameMenuBase.h"

#include <shellapi.h>

#include "Config.h"
#include "core/imgui/ImGuiImage.h"
#include "core/imgui/controls/Controls.h"

namespace mods_config
{
    /**
     * What the panel draws its images and icons with: an MCM image's pixels, and a config spec's textures, which the
     * game loads.
     */
    ui::ImageDrawer GameMenuBase::imageDrawer()
    {
        return { .textureSize =
                     [this](const std::string& texture) {
                         return textureSize(texture);
                     },
            .textureError =
                [this](const std::string& texture) {
                    return textureOf(texture).error();
                },
            .draw =
                [this](const model::Image& image, const ImVec2& min, const ImVec2& max) {
                    drawImage(image, min, max);
                },
            .drawIcon =
                [this](const std::string& texture, const ImVec2& min, const ImVec2& max, const ImU32 tint) {
                    imgui::addImage(ImGui::GetWindowDrawList(), textureOf(texture), min, max, tint);
                } };
    }

    void GameMenuBase::dropImageTextures()
    {
        _imageTextures.clear();
    }

    void GameMenuBase::openFile(const std::filesystem::path& file)
    {
        ShellExecuteW(nullptr, L"open", file.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }

    void GameMenuBase::showInFolder(const std::filesystem::path& file)
    {
        const auto select = L"/select,\"" + file.wstring() + L"\"";
        ShellExecuteW(nullptr, L"open", L"explorer.exe", select.c_str(), nullptr, SW_SHOWNORMAL);
    }

    void GameMenuBase::saveDeveloper(const ui::DeveloperView& view)
    {
        g_config.saveDeveloper(view);
    }

    void GameMenuBase::saveHelpOpened()
    {
        g_config.saveHelpOpened();
    }

    void GameMenuBase::saveMcmHotkeysBoundOnly(const bool on)
    {
        g_config.saveMcmHotkeysBoundOnly(on);
    }

    void GameMenuBase::saveRecentMods(const std::vector<model::RecentMod>& recent)
    {
        g_config.saveRecentMods(recent);
    }

    void GameMenuBase::saveTreeWidth(const float units)
    {
        g_config.saveTreeWidth(units);
    }

    void GameMenuBase::saveFlatPanel(const menu::FlatPanelShares& shares)
    {
        g_config.saveFlatPanel(shares);
    }

    void GameMenuBase::savePanelSize(const float width, const float height)
    {
        g_config.savePanelSize(width, height);
    }

    std::chrono::system_clock::time_point GameMenuBase::now()
    {
        return std::chrono::system_clock::now();
    }

    /**
     * Gives back the textures of the images and of the config specs, as the menu closes.
     */
    void GameMenuBase::dropAllTextures()
    {
        _imageTextures.clear();
        _configSpecTextures.clear();
    }

    /**
     * Opens the panel, in the theme first, as the panel takes its look from it: in VR in front of the player, where it
     * stays, with the wrist buttons hidden; on flat a window on the screen, with the badge hidden.
     */
    void GameMenuBase::openPanel(menu::PanelHandlers handlers)
    {
        setPanelTheme();
        _surface.open({ .draw = std::move(handlers.draw),
                          .wristTitle = "MODS CONFIG",
                          .restorePressed = std::move(handlers.restorePressed),
                          .exitPressed = std::move(handlers.exitPressed),
                          .minimizePressed = std::move(handlers.minimizePressed),
                          .drawBadge = std::move(handlers.drawMinimized),
                          .windowChanged = std::move(handlers.windowChanged),
                          .panelResized = std::move(handlers.panelResized),
                          .keyAwaited = std::move(handlers.waitingForKey) },
            g_config.panel);
        applyInputLook();
    }

    void GameMenuBase::closePanel()
    {
        _surface.close();
        dropAllTextures();
    }

    void GameMenuBase::setPanelShown(const bool shown)
    {
        _surface.setPanelShown(shown);
    }

    void GameMenuBase::setMinimizedShown(const bool shown)
    {
        _surface.setMinimizedShown(shown);
    }

    void GameMenuBase::recenterPanel()
    {
        _surface.recenter();
    }

    /**
     * Gives the framework the theme and the panel what the config has for its look, its size, its place and its move,
     * and the input its look.
     */
    void GameMenuBase::applyPanelLook()
    {
        setPanelTheme();
        _surface.applyLook(g_config.panel);
        applyInputLook();
    }

    bool GameMenuBase::backPressed()
    {
        return _surface.backPressed();
    }

    /**
     * Gives the framework its default theme, the design system's, with the config's see-through, which the controls,
     * ImGui's style, the keyboard and the panel's edge are drawn in.
     */
    void GameMenuBase::setPanelTheme()
    {
        imgui::Theme look;
        look.glass.a = static_cast<float>(g_config.panelBackgroundOpacity) / 255.0f;
        imgui::controls::get().setTheme(look);
    }

    /**
     * Draws an image of a mod's page in the panel: an MCM image with a texture that is made from its pixels
     * when it is first drawn, and a config spec's with its texture. Called while the panel's content is drawn.
     */
    void GameMenuBase::drawImage(const model::Image& image, const ImVec2& min, const ImVec2& max)
    {
        if (!image.pixels) {
            imgui::addImage(ImGui::GetWindowDrawList(), textureOf(image.texture), min, max);
            return;
        }
        const auto& pixels = *image.pixels;
        auto& texture = _imageTextures[&pixels];
        if (!texture) {
            texture = render::Texture::fromPixels(pixels.name, pixels.width, pixels.height, pixels.rgba);
        }
        imgui::addImage(ImGui::GetWindowDrawList(), *texture, min, max);
    }

    /**
     * The size of a config spec's texture in its pixels. None while the game has no view of it, as for a file
     * that is not there, whose reason the log has. Called while the panel's content is drawn, on the game thread.
     */
    std::optional<ImVec2> GameMenuBase::textureSize(const std::string& texture)
    {
        auto& loaded = textureOf(texture);
        if (!loaded.view() || loaded.width() == 0 || loaded.height() == 0) {
            return std::nullopt;
        }
        return ImVec2(static_cast<float>(loaded.width()), static_cast<float>(loaded.height()));
    }

    /**
     * A config spec's texture, by its path under `Data/Textures`, which the game loads the first time its view is asked
     * for: from a loose file or a BA2 archive, as a texture of a mesh is.
     */
    render::Texture& GameMenuBase::textureOf(const std::string& texture)
    {
        auto& loaded = _configSpecTextures[texture];
        if (!loaded) {
            // a config spec's path has `/` between its folders, and the game's has `\`
            auto path = R"(Data\Textures\)" + texture;
            std::ranges::replace(path, '/', '\\');
            loaded = render::Texture::load(path);
        }
        return *loaded;
    }
}
