#pragma once

#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace mods_config::spec_check
{
    /**
     * What to check: a mod's config spec folder, which holds its spec.json; the files the mod ships for the config
     * spec's files of `My Games`, by the names its `files` gives them, as `config` for the mod's TOML; and the mod's own
     * tree of the game's Data folder, as `data/mod`, which its files of the Data folder and its choices of files are read
     * from. With none, they are not there. And the game it is read as, VR or flat: with none, every condition on the game
     * holds and a text by game is the VR one.
     */
    struct Request
    {
        std::filesystem::path specFolder;
        std::map<std::string, std::filesystem::path> files;
        std::filesystem::path dataFolder;
        std::optional<bool> isVR;
    };

    std::vector<std::string> checkConfigSpec(const Request& request);
}
