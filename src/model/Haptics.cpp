#include "Haptics.h"

#include <algorithm>
#include <array>
#include <format>

#include "core/common/CommonUtils.h"
#include "core/input/HapticPatterns.h"

namespace
{
    using namespace mods_config::model;
    using f4cf::input::HapticPattern;

    // None and the patterns of the framework's library, in the library's order, as the design system's Haptic has them
    constexpr std::array HAPTICS{
        HapticOption{ NO_HAPTIC, "haptic.none", "haptic.none.help", std::nullopt },
        HapticOption{ "Tick", "haptic.tick", "haptic.tick.help", HapticPattern::Tick },
        HapticOption{ "Click", "haptic.click", "haptic.click.help", HapticPattern::Click },
        HapticOption{ "DoubleClick", "haptic.doubleClick", "haptic.doubleClick.help", HapticPattern::DoubleClick },
        HapticOption{ "TripleClick", "haptic.tripleClick", "haptic.tripleClick.help", HapticPattern::TripleClick },
        HapticOption{ "Success", "haptic.success", "haptic.success.help", HapticPattern::Success },
        HapticOption{ "Warning", "haptic.warning", "haptic.warning.help", HapticPattern::Warning },
        HapticOption{ "Error", "haptic.error", "haptic.error.help", HapticPattern::Error },
        HapticOption{ "Notification", "haptic.notification", "haptic.notification.help", HapticPattern::Notification },
        HapticOption{ "Start", "haptic.start", "haptic.start.help", HapticPattern::Start },
        HapticOption{ "Stop", "haptic.stop", "haptic.stop.help", HapticPattern::Stop },
        HapticOption{ "RampUp", "haptic.rampUp", "haptic.rampUp.help", HapticPattern::RampUp },
        HapticOption{ "RampDown", "haptic.rampDown", "haptic.rampDown.help", HapticPattern::RampDown },
        HapticOption{ "Heartbeat1", "haptic.heartbeat1", "haptic.heartbeat1.help", HapticPattern::Heartbeat1 },
        HapticOption{ "Heartbeat2", "haptic.heartbeat2", "haptic.heartbeat2.help", HapticPattern::Heartbeat2 },
        HapticOption{ "Heartbeat3", "haptic.heartbeat3", "haptic.heartbeat3.help", HapticPattern::Heartbeat3 },
        HapticOption{ "Buzz", "haptic.buzz", "haptic.buzz.help", HapticPattern::Buzz },
        HapticOption{ "MidBuzz", "haptic.midBuzz", "haptic.midBuzz.help", HapticPattern::MidBuzz },
        HapticOption{ "LongBuzz", "haptic.longBuzz", "haptic.longBuzz.help", HapticPattern::LongBuzz },
    };

    /**
     * The haptic a text names, as the framework reads it: with no regard to case, spaces, underscores and hyphens, and
     * `off` and an empty text are None. None for a text that names no haptic.
     */
    const HapticOption* hapticOfText(const std::string_view text)
    {
        const auto key = f4cf::common::normalizeConfigToken(text);
        if (key.empty() || key == "off") {
            return HAPTICS.data();
        }
        const auto found = std::ranges::find_if(HAPTICS, [&key](const HapticOption& option) {
            return f4cf::common::normalizeConfigToken(option.value) == key;
        });
        return found != HAPTICS.end() ? &*found : nullptr;
    }
}

namespace mods_config::model
{
    /**
     * None and the 18 patterns of the framework's library, in the library's order.
     */
    std::span<const HapticOption> hapticOptions()
    {
        return HAPTICS;
    }

    /**
     * The haptics as the options of a choice, each its value as the framework names it and its text, which a haptic
     * setting has as its own options.
     */
    std::vector<Option> hapticChoiceOptions()
    {
        std::vector<Option> options;
        options.reserve(HAPTICS.size());
        for (const auto& option : HAPTICS) {
            options.push_back({ .value = std::string(option.value), .text = common::text(option.text) });
        }
        return options;
    }

    /**
     * The haptic a value of a haptic setting is, by its name as the framework writes it. None for a value that is no
     * haptic, as a name the library does not have.
     */
    const HapticOption* findHaptic(const Value& value)
    {
        const auto* text = std::get_if<std::string>(&value);
        if (!text) {
            return nullptr;
        }
        const auto found = std::ranges::find(HAPTICS, std::string_view(*text), &HapticOption::value);
        return found != HAPTICS.end() ? &*found : nullptr;
    }

    /**
     * The text of a haptic as the framework names it, so two texts of one haptic are the same text: `double click` is
     * `DoubleClick`, and `off` and an empty text are `none`. A text that names no haptic is as it is.
     */
    std::string canonicalHaptic(const std::string& text)
    {
        const auto* option = hapticOfText(text);
        return option ? std::string(option->value) : text;
    }

    /**
     * How long a pattern plays, in seconds: the length of its keyframes.
     */
    float hapticLength(const input::HapticPattern pattern)
    {
        float length = 0.0f;
        for (const auto& segment : input::getHapticPattern(pattern)) {
            length += segment.duration;
        }
        return length;
    }

    /**
     * The help of a haptic as the help line shows it: how it feels, what it is for, and how long it plays, as
     * `Two quick taps. For turning something on, or a change of mode. 0.11 s.`
     */
    std::string hapticHelp(const HapticOption& option)
    {
        const auto help = common::text(option.help);
        return option.pattern ? common::formatText("haptic.length", help, hapticLength(*option.pattern)) : help;
    }
}
