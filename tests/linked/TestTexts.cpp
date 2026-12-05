#include <filesystem>
#include <fstream>
#include <sstream>

#include <catch2/reporters/catch_reporter_event_listener.hpp>
#include <catch2/reporters/catch_reporter_registrars.hpp>

// The panel's English, as the DLL embeds it, loaded once before the tests run: the tests check the texts the panel
// shows in English, and a key the file misses shows as its token.
namespace
{
    class TextsListener : public Catch::EventListenerBase
    {
    public:
        using EventListenerBase::EventListenerBase;

        /**
         * Loads data/strings/ModsConfigFO4_en.txt as the mod's embedded English, with no translation file on disk.
         */
        void testRunStarting(const Catch::TestRunInfo&) override
        {
            std::ostringstream english;
            english << std::ifstream(MODS_CONFIG_STRINGS_EN, std::ios::binary).rdbuf();
            common::Texts::get().load("ModsConfigFO4", english.str(), "en", std::filesystem::path(MODS_CONFIG_TEST_OUTPUT_DIR) / "no-translations");
        }
    };
}

CATCH_REGISTER_LISTENER(TextsListener)
