#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <tuple>
#include <vector>

#include "model/ConfigDefinition.h"

// The properties of scripts of a test, in place of the game's: TestProperties.cpp is the tests' own
// `getProperty`, `setProperty`, `getOptionTexts` and `getFormText`, in place of the mod's.
namespace test_properties
{
    /**
     * The properties a store reads and writes while it lives, each by its plugin, the id of its form,
     * its script and its name, with the value its script keeps. It starts with none, and one that is not in
     * the map is not in the game. They are kept in one map for all the tests, so a test has one of these at
     * a time.
     */
    struct TestProperties
    {
        TestProperties();

        std::map<std::tuple<std::string, std::uint32_t, std::string, std::string>, mods_config::model::Value>& values;

        // whether a property that is set keeps its value until runSetters, as Papyrus runs a property's setter on its
        // own time; off at the start
        bool& late;

        // the lists a choice reads its options from, each by its plugin, the id of its form, and the script and
        // the name of a property, which are empty for a FormList, with its texts
        std::map<std::tuple<std::string, std::uint32_t, std::string, std::string>, std::vector<std::string>>& lists;

        // the names and the descriptions of forms, each by its plugin, the id of its form, and whether it is the
        // description, with its text
        std::map<std::tuple<std::string, std::uint32_t, bool>, std::string>& formTexts;

        void runSetters() const;
    };
}
