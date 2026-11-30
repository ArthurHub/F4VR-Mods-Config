#include "MinimizedBadge.h"

#include <format>

#include "Drawing.h"

namespace mods_config::ui
{
    /**
     * The badge's content, as ImGui items so its canvas is measured by them: the menu's title, the shown mod's changes
     * that wait for a Save or are invalid, in the footer's colors, and the key that restores the menu.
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
        ImGui::TextUnformatted(std::format("{} to restore", badge.restoreKey).c_str());
        ImGui::PopStyleColor();
    }
}
