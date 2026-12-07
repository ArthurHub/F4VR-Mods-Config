#include <filesystem>

#include <catch2/reporters/catch_reporter_event_listener.hpp>
#include <catch2/reporters/catch_reporter_registrars.hpp>

// The panel's English, data/strings/ModsConfigFO4_en.txt, loaded once before the tests run: the tests check the texts
// the panel shows in English, and a key the file misses shows as its token.
namespace
{
    class TextsListener : public Catch::EventListenerBase
    {
    public:
        using EventListenerBase::EventListenerBase;

        /**
         * Loads the panel's English from data/strings/, as the game reads it from its Interface/Translations/.
         */
        void testRunStarting(const Catch::TestRunInfo&) override
        {
            common::Texts::get().load("ModsConfigFO4", "en", MODS_CONFIG_STRINGS_DIR);
        }
    };
}

CATCH_REGISTER_LISTENER(TextsListener)
