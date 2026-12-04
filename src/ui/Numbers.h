#pragma once

#include <optional>
#include <string>

#include "model/ConfigDefinition.h"

// How the number of a setting is written, in its control and in the help line, as its display says: the
// design system's NumberDisplay.

namespace mods_config::ui
{
    int stepDecimals(float step);
    bool isPercent(const model::Setting& setting);
    std::string numberText(const model::Setting& setting, float value, bool withUnit = true);
    int shownDecimals(const model::Setting& setting);
    std::string typedText(const model::Setting& setting, float value);
    std::optional<float> typedValue(const model::Setting& setting, const std::string& text);
    std::string percentDetail(const model::Setting& setting, float value);
    std::optional<float> fieldNumber(const std::string& text);
    std::string fieldText(const model::Setting& setting, const std::string& text);
}
