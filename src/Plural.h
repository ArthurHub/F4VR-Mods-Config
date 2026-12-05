#pragma once

#include <cstddef>
#include <string>
#include <string_view>

#include "core/common/Texts.h"

namespace mods_config
{
    /**
     * The text of a plural by a count: the key `<key>.one` for 1 and `<key>.other` for any other count, with the
     * arguments put in, the count among them where the text shows it. The texts test reads `pluralText("<key>"` as a use
     * of both keys.
     */
    template <typename... Args>
    std::string pluralText(const std::string_view key, const std::size_t count, const Args&... args)
    {
        return common::formatText(std::string(key) + (count == 1 ? ".one" : ".other"), args...);
    }
}
