#include "UnsavedDialog.h"

#include <array>
#include <format>

#include <imgui.h>
#include <imgui_internal.h>

#include "Drawing.h"
#include "Plural.h"
#include "Theme.h"

namespace
{
    using namespace mods_config;

    // the dialog's popup's name, the same in every language
    constexpr auto TITLE = "Unsaved changes";

    // the keys of its title, and of its title for changes that are made already, as an MCM mod's are
    constexpr auto TITLE_TEXT = "unsavedDialog.title";
    constexpr auto MADE_TITLE = "unsavedDialog.madeTitle";

    /**
     * What the dialog says: the mod that has the changes, how many, and what the player was about to do. With
     * an invalid one Save is disabled, so it asks to Discard them. Changes that are made already are not invalid.
     */
    std::string questionText(const ui::UnsavedChanges& changes)
    {
        if (changes.made) {
            return pluralText("unsavedDialog.made", changes.count, changes.mod, changes.count, changes.next);
        }
        if (changes.invalid == 0) {
            return pluralText("unsavedDialog.unsaved", changes.count, changes.mod, changes.count, changes.next);
        }
        if (changes.count == 1) {
            return common::formatText("unsavedDialog.oneInvalid", changes.mod, changes.count, changes.next);
        }
        return pluralText("unsavedDialog.someInvalid", changes.invalid, changes.mod, changes.count, changes.next, changes.invalid);
    }
}

namespace mods_config::ui
{
    /**
     * The dialog that asks what to do with a mod's unsaved changes before the mod is left or the menu is
     * closed, as the design system's ConfirmDialog has it (`beginDialog`). Its title, the question, and Cancel,
     * Discard and Save at its right, with Save disabled while a change is invalid, as the footer's is. For changes
     * that are made already they are Revert and Keep, as the footer's are. It is shown while there are changes to ask about, and closed with none, as after Back. A pressed button
     * closes it too. Returns the button that was pressed.
     */
    DialogAnswer drawUnsavedDialog(const UnsavedChanges* changes)
    {
        if (!controls::beginDialog(TITLE, changes != nullptr, controls::Tone::Normal)) {
            return DialogAnswer::None;
        }

        ImGui::PushFont(nullptr, look().titleFontSize);
        const auto title = common::text(changes->made ? MADE_TITLE : TITLE_TEXT);
        ImGui::TextUnformatted(title.c_str());
        ImGui::PopFont();
        const auto question = questionText(*changes);
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextUnformatted(question.data(), question.data() + question.size());
        ImGui::PopTextWrapPos();

        const auto saveText = common::text(changes->made ? "footer.keep" : "footer.save");
        const auto discardText = common::text(changes->made ? "footer.revert" : "footer.discard");
        const auto cancelText = common::text("dialogButton.cancel");
        const std::array<controls::DialogButton, 3> buttons{ controls::DialogButton{ .label = saveText, .look = controls::ButtonLook::Primary, .disabled = changes->invalid > 0 },
            controls::DialogButton{ .label = discardText, .look = controls::ButtonLook::Secondary },
            controls::DialogButton{ .label = cancelText, .look = controls::ButtonLook::Quiet } };
        constexpr std::array ANSWERS{ DialogAnswer::Save, DialogAnswer::Discard, DialogAnswer::Cancel };
        const int pressed = controls::dialogButtons(buttons);
        const auto answer = pressed >= 0 ? ANSWERS[pressed] : DialogAnswer::None;

        if (answer != DialogAnswer::None) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
        return answer;
    }
}
