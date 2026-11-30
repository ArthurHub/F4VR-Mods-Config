#pragma once

namespace mods_config
{
    /**
     * Flat: the MODS CONFIG FO4 row of the pause menu, below Settings, which opens the menu over the pause menu. The
     * pause menu's movie is made each time it opens, so the row's listeners are added to each: one on each frame puts the
     * row in while it is missing, as the game fills the list after it opens and rebuilds it while open, and one on a press
     * of a row of the list. The row is never moved, so another mod's row (MCM's, DearModdingUI's) and ours keep their
     * places.
     */
    class PauseMenuRow
    {
    public:
        void attach();

        // whether the row was pressed since the last call: the menu opens from the frame update, not from the press
        bool takePress()
        {
            return std::exchange(_pressed, false);
        }

    private:
        // puts the row in each frame while it is missing
        class FrameHandler final : public RE::Scaleform::GFx::FunctionHandler
        {
        public:
            void Call(const Params& params) override;
        };

        // tells the row's press from another row's
        class PressHandler final : public RE::Scaleform::GFx::FunctionHandler
        {
        public:
            explicit PressHandler(bool& pressed)
                : _pressed(pressed)
            {}

            void Call(const Params& params) override;

        private:
            bool& _pressed;
        };

        bool _pressed = false;

        // the movies hold these for as long as they live; Scaleform's count of them starts at 1, so it never deletes them
        FrameHandler _frameHandler;
        PressHandler _pressHandler{ _pressed };
    };
}
