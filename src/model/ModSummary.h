#pragma once

#include <cstddef>
#include <string>
#include <string_view>

#include "ConfigDefinition.h"

namespace mods_config::model
{
    std::string countOf(std::size_t count, std::string_view thing);
    std::string summaryOf(const Mod& mod);
}
