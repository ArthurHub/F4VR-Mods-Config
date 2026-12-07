# ModsConfigSpecCheck: checks a mod's config spec as the menu reads it, against the files the mod ships. It is the
# menu's own config spec code, game-free as in the unit tests, with NoGame.cpp in place of the functions that call the
# game. The framework carries the built exe for every mod's pre-commit, with the panel's English beside it, which the
# menu's reasons are written in: `cmake --build build --config Release --target update_framework_spec_check` copies
# both there.

add_executable(ModsConfigSpecCheck
  Main.cpp
  ConfigSpecCheck.cpp
  ConfigSpecCheck.h
  NoGame.cpp
  ${SOURCE_DIR}/model/ActivationSpheres.cpp
  ${SOURCE_DIR}/model/Categories.cpp
  ${SOURCE_DIR}/model/ChoiceOptions.cpp
  ${SOURCE_DIR}/model/ClientCalls.cpp
  ${SOURCE_DIR}/model/Colors.cpp
  ${SOURCE_DIR}/model/Conditions.cpp
  ${SOURCE_DIR}/model/FileChoices.cpp
  ${SOURCE_DIR}/model/Haptics.cpp
  ${SOURCE_DIR}/model/InputBindings.cpp
  ${SOURCE_DIR}/model/Keys.cpp
  ${SOURCE_DIR}/model/ModSummary.cpp
  ${SOURCE_DIR}/model/OptionSets.cpp
  ${SOURCE_DIR}/model/SettingValues.cpp
  ${SOURCE_DIR}/model/TextMarkup.cpp
  ${SOURCE_DIR}/model/TextStates.cpp
  ${SOURCE_DIR}/model/Transforms.cpp
  ${SOURCE_DIR}/spec/ActionSpec.cpp
  ${SOURCE_DIR}/spec/ActivationSphereSpec.cpp
  ${SOURCE_DIR}/spec/ChoiceOptionsSpec.cpp
  ${SOURCE_DIR}/spec/ConditionSpec.cpp
  ${SOURCE_DIR}/spec/ConfigSpecLoader.cpp
  ${SOURCE_DIR}/spec/ConfigSpecReading.cpp
  ${SOURCE_DIR}/spec/ConfigSpecStore.cpp
  ${SOURCE_DIR}/spec/ContentSpec.cpp
  ${SOURCE_DIR}/spec/FrameworkTypeSpec.cpp
  ${SOURCE_DIR}/spec/IniFile.cpp
  ${SOURCE_DIR}/spec/LiveCopies.cpp
  ${SOURCE_DIR}/spec/ModFile.cpp
  ${SOURCE_DIR}/spec/PageContentReader.cpp
  ${SOURCE_DIR}/spec/RequirementSpec.cpp
  ${SOURCE_DIR}/spec/SettingSpec.cpp
  ${SOURCE_DIR}/spec/StorageSpec.cpp
  ${SOURCE_DIR}/spec/TomlFile.cpp
)

# no link-time optimization, which the framework's no-game piece is not compiled for
set_target_properties(ModsConfigSpecCheck PROPERTIES INTERPROCEDURAL_OPTIMIZATION OFF)
target_compile_features(ModsConfigSpecCheck PRIVATE cxx_std_23)
target_compile_definitions(ModsConfigSpecCheck PRIVATE _UNICODE)
target_include_directories(ModsConfigSpecCheck PRIVATE ${BUILD_DIR}/include ${SOURCE_DIR})
target_precompile_headers(ModsConfigSpecCheck PRIVATE ${SOURCE_DIR}/PCH.h)
target_compile_options(ModsConfigSpecCheck PRIVATE /utf-8 /permissive- /W4 /external:anglebrackets /external:W0)
# F4CF::test_no_game: no game in the process, and the framework's logger on the output, which Main.cpp turns off
target_link_libraries(ModsConfigSpecCheck PRIVATE F4CF::framework F4CF::test_no_game delayimp)
# openvr_api.dll is in the game's folder: loaded on its first call, which the checker never makes
target_link_options(ModsConfigSpecCheck PRIVATE /DELAYLOAD:openvr_api.dll /IGNORE:4199)

# the panel's English beside the exe, which Main.cpp loads from the exe's folder
add_custom_command(TARGET ModsConfigSpecCheck POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "${ROOT_DIR}/data/strings/ModsConfigFO4_en.txt" "$<TARGET_FILE_DIR:ModsConfigSpecCheck>/ModsConfigFO4_en.txt"
  VERBATIM
)

# Copies the Release exe and the panel's English to the framework, which carries them for the mods' pre-commit; run by
# hand when the config spec format changes, as a build's exe differs byte for byte from the last one's
add_custom_target(update_framework_spec_check
  COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:ModsConfigSpecCheck> "${ROOT_DIR}/external/F4VR-CommonFramework/tools/config-spec-check/ModsConfigSpecCheck.exe"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "${ROOT_DIR}/data/strings/ModsConfigFO4_en.txt" "${ROOT_DIR}/external/F4VR-CommonFramework/tools/config-spec-check/ModsConfigFO4_en.txt"
  DEPENDS ModsConfigSpecCheck
  COMMENT "Copying ModsConfigSpecCheck.exe and ModsConfigFO4_en.txt to the framework's tools/config-spec-check/"
  VERBATIM
)
