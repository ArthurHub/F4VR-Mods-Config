#include "MinimizedBadge.h"

#include <format>

#include "Drawing.h"

namespace mods_config::ui
{
    /**
     * The badge's content, as ImGui items so its canvas is measured by them: the menu's title, the shown mod's changes
     * that wait for a Save or are invalid, in the footer's colors, and the keys that restore the menu.
     */
    void drawMinimizedBadge(const MinimizedBadge& badge)
    {
        ImGui::PushFont(nullptr, look().titleFontSize);
        ImGui::PushStyleColor(ImGuiCol_Text, colors().accent);
        ImGui::TextUnformatted("MODS CONFIG");
        ImGui::PopStyleColor();
        ImGui::PopFont();

        if (badge.look == StatusLook::Pending || badge.look == StatusLook::Invalid) {
            ImGui::PushStyleColor(ImGuiCol_Text, badge.look == StatusLook::Invalid ? colors().error : colors().warning);
            ImGui::TextUnformatted(badge.status.c_str());
            ImGui::PopStyleColor();
        }

        ImGui::PushStyleColor(ImGuiCol_Text, colors().muted);
        const auto restore = badge.restoreKey.empty() ? common::text("badge.restore.pauseMenu") : common::formatText("badge.restore.key", badge.restoreKey);
        ImGui::TextUnformatted(restore.c_str());
        ImGui::PopStyleColor();
    }
}
