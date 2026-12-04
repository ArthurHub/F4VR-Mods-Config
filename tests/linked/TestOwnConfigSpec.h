#pragma once

#include <vector>

#include "spec/ConfigSpecLoader.h"

namespace test_own_config_spec
{
    /**
     * The mod's own config spec, one for both games, read as a game of a version it runs on reads it: VR by default.
     */
    inline std::vector<mods_config::model::Mod> ownConfigSpecs(const bool isVR = true)
    {
        using namespace mods_config;
        const spec::PluginChecks checks{ .game = spec::RunningGame{ .isVR = isVR, .version = isVR ? "1.2.72.0" : "1.10.984.0" } };
        return spec::loadConfigSpecs(MODS_CONFIG_SPECS_DIR, {}, checks);
    }
}
