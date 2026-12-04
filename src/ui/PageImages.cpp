#include "PageImages.h"

#include <algorithm>
#include <cmath>
#include <format>

#include <imgui.h>

#include "Drawing.h"
#include "Theme.h"

namespace
{
    using namespace mods_config;

    /**
     * Resolves config spec and texture dimensions, preserving the aspect ratio for an unspecified side.
     * Missing textures use the available width and a control's height; wider images shrink to fit.
     */
    ImVec2 textureSize(const model::Image& image, const std::optional<ImVec2>& own, const float room)
    {
        ImVec2 size(image.width, image.height);
        if (!own) {
            size = ImVec2(size.x > 0.0f ? size.x : room, size.y > 0.0f ? size.y : look().controlHeight);
        } else if (size.x <= 0.0f && size.y <= 0.0f) {
            size = *own;
        } else if (size.x <= 0.0f) {
            size.x = size.y * own->x / own->y;
        } else if (size.y <= 0.0f) {
            size.y = size.x * own->y / own->x;
        }
        if (size.x > room) {
            size = ImVec2(room, size.y * room / size.x);
        }
        return ImVec2(std::round(size.x), std::round(size.y));
    }

}

namespace mods_config::ui
{
    /**
     * An image at the cursor, in the middle of a row's width. It is as large as in MCM's menu beside the rows'
     * text, and smaller where the row is not as wide. The row is as high as the image.
     */
    void drawImage(const model::Image& image, const ImageDrawer& drawer, const float width)
    {
        const auto pos = ImGui::GetCursorScreenPos();
        const float scale = (std::min)(mcmScale(), width / image.width);
        const ImVec2 size(std::round(image.width * scale), std::round(image.height * scale));
        ImGui::Dummy(ImVec2(width, size.y));
        if (drawer.draw && ImGui::IsItemVisible()) {
            const ImVec2 topLeft(pos.x + std::floor((width - size.x) * 0.5f), pos.y);
            drawer.draw(image, topLeft, ImVec2(topLeft.x + size.x, topLeft.y + size.y));
        }
    }

    /**
     * A config spec's texture at the cursor, in the middle of a row's width, with room above and below it. A
     * texture the game does not load is a box of its size with a dashed outline, that names it. Returns whether the
     * ray is on the row of a texture that is not loaded, with why as the reason.
     */
    bool drawTexture(const model::Image& image, const ImageDrawer& drawer, const float width, std::string& reason)
    {
        const auto own = drawer.textureSize ? drawer.textureSize(image.texture) : std::nullopt;
        const auto pos = ImGui::GetCursorScreenPos();
        const auto size = textureSize(image, own, width);
        ImGui::Dummy(ImVec2(width, size.y + look().space1 * 2.0f));
        if (!ImGui::IsItemVisible()) {
            return false;
        }
        const ImVec2 topLeft(pos.x + std::floor((width - size.x) * 0.5f), pos.y + look().space1);
        const ImVec2 bottomRight(topLeft.x + size.x, topLeft.y + size.y);
        if (own && drawer.draw) {
            drawer.draw(image, topLeft, bottomRight);
            return false;
        }
        const bool pointed = ImGui::IsItemHovered();
        if (pointed) {
            const auto error = drawer.textureError ? drawer.textureError(image.texture) : std::string();
            reason = error.empty() ? std::string("Not loaded: the game has not loaded it.") : std::format("Not loaded: {}.", error);
        }
        controls::drawDashedOutline(topLeft, bottomRight, colors().frameBorder);
        ImGui::PushFont(nullptr, look().detailFontSize);
        const auto text = "Not loaded: " + image.texture;
        const float left = (std::max)(topLeft.x + look().space2, std::floor((topLeft.x + bottomRight.x - controls::textWidth(text)) * 0.5f));
        controls::drawText(left, bottomRight.x - look().space2, topLeft.y, size.y, colors().muted, text);
        ImGui::PopFont();
        return pointed;
    }

    /**
     * The place of an MCM mod's own controls, which are Flash, at the cursor: a box of the row's width with a dashed
     * outline, as a texture that is not loaded has, with the row's text, where it has one, over the text that says
     * why they are not here, each centered and wrapped. The texts are drawn first, since the box is as high as they
     * are. Returns whether the ray is on the box.
     */
    bool drawFlashControls(const std::string_view text, const float width)
    {
        constexpr std::string_view EXPLANATION = "The mod's own controls go here. They are made in Flash, which this menu does not run: use them in MCM's menu.";
        const auto pos = ImGui::GetCursorScreenPos();
        const ImVec2 topLeft(pos.x, pos.y + look().space1);
        const float padding = look().space3;
        const float textWidth = width - padding * 2.0f;
        float y = topLeft.y + padding;
        if (!text.empty()) {
            const controls::TextPiece label{ .text = text, .color = ImGui::GetColorU32(ImGuiCol_Text) };
            y += controls::drawWrappedText({ &label, 1 }, controls::TextAlign::Center, ImVec2(topLeft.x + padding, y), textWidth) + look().space1;
        }
        const controls::TextPiece explanation{ .text = EXPLANATION, .color = colors().muted };
        y += controls::drawWrappedText({ &explanation, 1 }, controls::TextAlign::Center, ImVec2(topLeft.x + padding, y), textWidth);
        const ImVec2 bottomRight(topLeft.x + width, y + padding);
        controls::drawDashedOutline(topLeft, bottomRight, colors().frameBorder);
        ImGui::Dummy(ImVec2(width, bottomRight.y - pos.y + look().space1));
        return ImGui::IsItemHovered();
    }
}
