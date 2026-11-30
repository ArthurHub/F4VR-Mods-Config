#include "PauseMenuRow.h"

#include "core/common/CommonUtils.h"
#include "core/game/ScaleformUtils.h"

using namespace RE::Scaleform;

namespace
{
    constexpr auto PAUSE_MENU = "PauseMenu";

    // the pause menu's list of rows, a BSScrollingList, and the clip its presses bubble to
    constexpr auto LIST_PATH = "root.Menu_mc.MainPanel_mc.List_mc";
    constexpr auto MENU_PATH = "root.Menu_mc";

    constexpr auto ROW_TEXT = "MODS CONFIG FO4";

    // A row's action follows its `index`: the game's rows are 0 to 14, Settings 8, MCM's 100 and DearModdingUI's 0x444D
    constexpr std::int32_t ROW_INDEX = 0x4D43;
    constexpr std::int32_t SETTINGS_INDEX = 8;
}

namespace mods_config
{
    /**
     * Adds the row's listeners to the pause menu's movie as it opens: on each frame of its root, and on a press of a row
     * of its list, which bubbles to its menu clip. The title screen, which loads the same movie, gets none.
     */
    void PauseMenuRow::attach()
    {
        const auto ui = RE::UI::GetSingleton();
        const auto menu = ui ? ui->GetMenu(PAUSE_MENU) : nullptr;
        // MCM sends a pause menu's opening of its own with no menu
        if (!menu || !menu->uiMovie) {
            return;
        }
        auto* movie = menu->uiMovie.get();
        GFx::Value root;
        GFx::Value menuClip;
        if (!movie->GetVariable(&root, "root") || !movie->GetVariable(&menuClip, MENU_PATH) || !menuClip.IsObject()) {
            logger::warn("The pause menu has no {}: no MODS CONFIG FO4 row", MENU_PATH);
            return;
        }
        if (!game::addScaleformEventListener(movie, root, "enterFrame", &_frameHandler) ||
            !game::addScaleformEventListener(movie, menuClip, "BSScrollingList::itemPress", &_pressHandler)) {
            logger::warn("The pause menu took no listener: no MODS CONFIG FO4 row");
        }
    }

    /**
     * Puts the row in below Settings, or last when the list has no Settings, while it is missing: the game fills the list
     * after the menu opens, and fills it again while open, as after a save is deleted. A row that is there is left where
     * it is.
     */
    void PauseMenuRow::FrameHandler::Call(const Params& params)
    {
        GFx::Value list;
        GFx::Value entries;
        if (!params.movie || !params.movie->GetVariable(&list, LIST_PATH) || !list.IsObject() || !list.GetMember("entryList", &entries) || !entries.IsArray()) {
            return;
        }
        if (entries.GetArraySize() == 0 || game::findScaleformListEntry(entries, ROW_INDEX)) {
            return;
        }
        const auto settings = game::findScaleformListEntry(entries, SETTINGS_INDEX);
        const auto slot = settings ? *settings + 1 : entries.GetArraySize();

        GFx::Value row;
        params.movie->CreateObject(&row);
        row.SetMember("text", GFx::Value(ROW_TEXT));
        row.SetMember("index", GFx::Value(ROW_INDEX));
        if (game::spliceScaleformListEntry(entries, slot, row)) {
            list.Invoke("InvalidateData");
            logger::info("MODS CONFIG FO4 row put in the pause menu at {}", slot);
        }
    }

    /**
     * A press of a row of the pause menu's list: ours when the list's selected entry has the row's index. The menu is
     * opened from the frame update, outside of the movie's event.
     */
    void PauseMenuRow::PressHandler::Call(const Params& params)
    {
        GFx::Value list;
        GFx::Value entry;
        GFx::Value index;
        if (params.argCount > 0 && params.args[0].GetMember("target", &list) && list.IsObject() && list.GetMember("selectedEntry", &entry) && entry.IsObject() &&
            entry.GetMember("index", &index)) {
            const auto number = game::getScaleformNumber(index);
            if (number && common::fEqual(static_cast<float>(*number), static_cast<float>(ROW_INDEX))) {
                logger::info("MODS CONFIG FO4 row pressed in the pause menu");
                _pressed = true;
            }
        }
    }
}
