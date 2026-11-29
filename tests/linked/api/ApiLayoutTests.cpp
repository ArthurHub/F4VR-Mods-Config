#include <catch2/catch_test_macros.hpp>

#include <cstddef>

// Windows' headers refuse any packing but the default (winnt.h asserts it), so a mod has them from its PCH before it
// includes the API header, as here
#include <Windows.h>

// The header under the tightest packing a mod could leave on as it includes it: its own #pragma pack keeps every struct
// that passes between the DLLs at the layout of x64's default packing. Compiled without the PCH, which includes the
// header first, under no packing of its own.
#pragma pack(push, 1)
#include "api/ModsConfigFO4Api.h"
#pragma pack(pop)

using namespace mods_config::api;

// The layout of the structs that pass between the DLLs, which every mod's DLL and Mods Config's must agree on. A
// failure here is a change of the ABI: a struct only grows at its end, with MODS_CONFIG_FO4_API_VERSION raised, and
// these numbers are updated for it; a field moved or inserted breaks every client already built.
TEST_CASE("API layout: the structs that pass between the DLLs keep x64's default layout under any packing")
{
    STATIC_REQUIRE(sizeof(SettingValue) == 32);
    STATIC_REQUIRE(offsetof(SettingValue, text) == 8);
    STATIC_REQUIRE(offsetof(SettingValue, boolValue) == 16);
    STATIC_REQUIRE(offsetof(SettingValue, intValue) == 20);
    STATIC_REQUIRE(offsetof(SettingValue, floatValue) == 24);

    STATIC_REQUIRE(sizeof(FileView) == 24);
    STATIC_REQUIRE(offsetof(FileView, format) == 8);
    STATIC_REQUIRE(offsetof(FileView, path) == 16);

    STATIC_REQUIRE(sizeof(StorageView) == 56);
    STATIC_REQUIRE(offsetof(StorageView, pathCount) == 16);
    STATIC_REQUIRE(offsetof(StorageView, form) == 24);
    STATIC_REQUIRE(offsetof(StorageView, clientState) == 48);

    STATIC_REQUIRE(sizeof(SettingView) == 72);
    STATIC_REQUIRE(offsetof(SettingView, valueType) == 8);
    STATIC_REQUIRE(offsetof(SettingView, storage) == 16);

    STATIC_REQUIRE(sizeof(SettingChange) == 80);
    STATIC_REQUIRE(offsetof(SettingChange, previousValue) == 8);
    STATIC_REQUIRE(offsetof(SettingChange, value) == 40);
    STATIC_REQUIRE(offsetof(SettingChange, phase) == 72);

    STATIC_REQUIRE(sizeof(SavedSetting) == 72);
    STATIC_REQUIRE(offsetof(SavedSetting, baselineValue) == 8);
    STATIC_REQUIRE(offsetof(SavedSetting, value) == 40);

    STATIC_REQUIRE(sizeof(SaveBatch) == 40);
    STATIC_REQUIRE(offsetof(SaveBatch, settingCount) == 8);
    STATIC_REQUIRE(offsetof(SaveBatch, writtenFiles) == 16);
    STATIC_REQUIRE(offsetof(SaveBatch, fileCount) == 24);
    STATIC_REQUIRE(offsetof(SaveBatch, revision) == 32);

    STATIC_REQUIRE(sizeof(NamedValue) == 40);
    STATIC_REQUIRE(offsetof(NamedValue, value) == 8);

    STATIC_REQUIRE(sizeof(MenuEvent) == 32);
    STATIC_REQUIRE(offsetof(MenuEvent, pageId) == 8);
    STATIC_REQUIRE(offsetof(MenuEvent, pointedIds) == 16);
    STATIC_REQUIRE(offsetof(MenuEvent, pointedCount) == 24);
}
