#pragma once

#include <memory>
#include <string>
#include <unordered_map>

#include "core/imgui/PanelSurface.h"
#include "core/render/Texture.h"
#include "menu/MenuPort.h"

namespace mods_config
{
    /**
     * The game side of the config menu that both games share: the panel, on the framework's PanelSurface, in VR in the
     * world with the wrist buttons and on flat a window with the badge, the textures of images, the desktop's shell, the
     * writes of the mod's config and the clock. GameMenu (VR) and FlatGameMenu add their input.
     */
    class GameMenuBase : public menu::MenuPort
    {
    public:
        void openPanel(menu::PanelHandlers handlers) override;
        void closePanel() override;
        void setPanelShown(bool shown) override;
        void setMinimizedShown(bool shown) override;
        void recenterPanel() override;
        void applyPanelLook() override;
        bool backPressed() override;
        ui::ImageDrawer imageDrawer() override;
        void dropImageTextures() override;
        void openFile(const std::filesystem::path& file) override;
        void showInFolder(const std::filesystem::path& file) override;
        void saveDeveloper(const ui::DeveloperView& view) override;
        void saveHelpOpened() override;
        void saveMcmHotkeysBoundOnly(bool on) override;
        void saveRecentMods(const std::vector<model::RecentMod>& recent) override;
        void saveTreeWidth(float units) override;
        void saveFlatPanel(const menu::FlatPanelShares& shares) override;
        void savePanelSize(float width, float height) override;
        std::chrono::system_clock::time_point now() override;

    protected:
        void dropAllTextures();

        // the input's look of each game, as the panel is opened and the config changes: VR's pointer, flat's gamepad
        // cursor
        virtual void applyInputLook() = 0;

    private:
        static void setPanelTheme();
        void drawImage(const model::Image& image, const ImVec2& min, const ImVec2& max);
        std::optional<ImVec2> textureSize(const std::string& texture);
        render::Texture& textureOf(const std::string& texture);

        // The textures of the images that were drawn, each by the pixels of the mod it is made from. They are
        // on the GPU while the menu is open, and are made again from the pixels when it is opened again
        std::unordered_map<const model::ImagePixels*, std::shared_ptr<render::Texture>> _imageTextures;

        // the textures of config specs that were drawn, by their paths under `Data/Textures`, which the game loads
        // as they are first drawn. They are given back to the game as the menu closes
        std::unordered_map<std::string, std::shared_ptr<render::Texture>> _configSpecTextures;

        imgui::PanelSurface _surface;
    };
}
