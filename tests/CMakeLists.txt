# The mod's unit tests, run with ctest, built of the framework's test pieces
# (external/F4VR-CommonFramework/docs/mod-tests.md). The mod's code under test needs the framework and CommonLibF4, and
# not the game to run, so every test is in linked/: its executable compiles the sources it covers, with the mod's PCH,
# and links the framework and CommonLibF4 as the mod does.
# Test files sit in a folder per src/ area, and the mod's name and the folder start each test's CTest name
# ("ModsConfigFO4VR: linked: model: ..."), so they are a tree of their own beside the framework's, if those are built too.
# A test file is named *Tests.cpp, and its name is unique across the folders.

if(NOT TARGET F4CF::test_main)
  message(FATAL_ERROR ">> Catch2 not found for the unit tests. Add \"catch2\" to vcpkg.json, or configure with -DMOD_BUILD_TESTS=OFF.")
endif()


# >>> The tests of linked/, linked with the framework and CommonLibF4. There is no game in the process:
# F4CF::test_no_game sets REL::NO_GAME, so CommonLibF4 resolves every game address into a range that cannot be
# used, and a test that calls the game fails with an access violation.
add_executable(${PROJECT_NAME}_linked_tests
  linked/ConfigTests.cpp
  linked/api/ApiLayoutTests.cpp
  linked/api/NativeClientsTests.cpp
  linked/mcm/FallUITranslationsTests.cpp
  linked/mcm/McmGameTextsTests.cpp
  linked/mcm/McmLoaderTests.cpp
  linked/mcm/McmStoreTests.cpp
  linked/mcm/SwfImagesTests.cpp
  linked/menu/MenuControllerTests.cpp
  linked/model/CategoriesTests.cpp
  linked/model/ColorsTests.cpp
  linked/model/ConditionsTests.cpp
  linked/model/FileChoicesTests.cpp
  linked/model/InputBindingsTests.cpp
  linked/model/KeysTests.cpp
  linked/model/LanguagesTests.cpp
  linked/model/ModSummaryTests.cpp
  linked/model/OptionSetsTests.cpp
  linked/model/ParseCacheTests.cpp
  linked/model/SearchTests.cpp
  linked/model/SettingValuesTests.cpp
  linked/model/TextMarkupTests.cpp
  linked/model/TextStatesTests.cpp
  linked/model/TransformTuningTests.cpp
  linked/model/TransformsTests.cpp
  linked/model/UnsavedPagesTests.cpp
  linked/spec/ConfigSpecLoaderTests.cpp
  linked/spec/ContentSpecTests.cpp
  linked/spec/ActionSpecTests.cpp
  linked/spec/ActivationSphereSpecTests.cpp
  linked/spec/ChoiceOptionsSpecTests.cpp
  linked/spec/ConditionSpecTests.cpp
  linked/spec/FrameworkTypeSpecTests.cpp
  linked/spec/RequirementSpecTests.cpp
  linked/spec/SettingSpecTests.cpp
  linked/spec/StorageSpecTests.cpp
  linked/spec/ConfigSpecStoreTests.cpp
  linked/spec/IniFileTests.cpp
  linked/spec/LiveCopiesTests.cpp
  linked/spec/ModFileTests.cpp
  linked/spec/TomlFileTests.cpp
  linked/tools/ConfigSpecCheckTests.cpp
  linked/ui/BreadcrumbsTests.cpp
  linked/ui/ButtonViewTests.cpp
  linked/ui/ControlsRenderTests.cpp
  linked/ui/FullPanelRenderTests.cpp
  linked/ui/FullPanelTests.cpp
  linked/ui/LargePageTests.cpp
  linked/ui/MenuControlsTests.cpp
  linked/ui/ModListTests.cpp
  linked/ui/PanelTargetsTests.cpp
  linked/ui/NumbersTests.cpp
  linked/ui/PanelTextsTests.cpp
  linked/ui/RowViewTests.cpp
  linked/ui/SearchSessionTests.cpp
  linked/ui/StoreSessionTests.cpp
  # the helpers the tests share, beside the area folders
  linked/TestActions.cpp
  linked/TestActions.h
  linked/TestClients.h
  linked/TestEvents.cpp
  linked/TestEvents.h
  linked/TestFiles.h
  linked/TestGlobals.cpp
  linked/TestGlobals.h
  linked/TestIniSettings.cpp
  linked/TestIniSettings.h
  linked/TestKeybinds.cpp
  linked/TestKeybinds.h
  linked/TestMenuPort.h
  linked/TestPanel.h
  linked/TestProperties.cpp
  linked/TestProperties.h
  linked/TestRender.h
  linked/TestStore.h
  linked/TestTexts.cpp
  linked/TestSwf.h
  # the mod's sources under test. Not GameActions.cpp, GameGlobals.cpp, GameIniSettings.cpp, GameProperties.cpp,
  # mcm/McmEvents.cpp and mcm/McmKeybindCalls.cpp, which call the game: linked/TestActions.cpp, linked/TestEvents.cpp,
  # linked/TestGlobals.cpp, linked/TestIniSettings.cpp, linked/TestKeybinds.cpp and linked/TestProperties.cpp have the
  # tests' own functions in their place
  ${SOURCE_DIR}/Config.cpp
  ${SOURCE_DIR}/api/NativeClients.cpp
  ${SOURCE_DIR}/mcm/FallUITranslations.cpp
  ${SOURCE_DIR}/mcm/McmConfigImages.cpp
  ${SOURCE_DIR}/mcm/McmGameTexts.cpp
  ${SOURCE_DIR}/mcm/McmKeybinds.cpp
  ${SOURCE_DIR}/mcm/McmLoader.cpp
  ${SOURCE_DIR}/mcm/McmModSettings.cpp
  ${SOURCE_DIR}/mcm/McmStore.cpp
  ${SOURCE_DIR}/mcm/SwfImages.cpp
  ${SOURCE_DIR}/menu/MenuController.cpp
  ${SOURCE_DIR}/model/Categories.cpp
  ${SOURCE_DIR}/model/ChoiceOptions.cpp
  ${SOURCE_DIR}/model/ClientCalls.cpp
  ${SOURCE_DIR}/model/Colors.cpp
  ${SOURCE_DIR}/model/Conditions.cpp
  ${SOURCE_DIR}/model/FileChoices.cpp
  ${SOURCE_DIR}/model/Haptics.cpp
  ${SOURCE_DIR}/model/InputBindings.cpp
  ${SOURCE_DIR}/model/Keys.cpp
  ${SOURCE_DIR}/model/Languages.cpp
  ${SOURCE_DIR}/model/ModSummary.cpp
  ${SOURCE_DIR}/model/OptionSets.cpp
  ${SOURCE_DIR}/model/Search.cpp
  ${SOURCE_DIR}/model/SettingValues.cpp
  ${SOURCE_DIR}/model/TextMarkup.cpp
  ${SOURCE_DIR}/model/TextStates.cpp
  ${SOURCE_DIR}/model/TransformTuning.cpp
  ${SOURCE_DIR}/model/ActivationSpheres.cpp
  ${SOURCE_DIR}/model/Transforms.cpp
  ${SOURCE_DIR}/spec/IniFile.cpp
  ${SOURCE_DIR}/spec/LiveCopies.cpp
  ${SOURCE_DIR}/spec/ModFile.cpp
  ${SOURCE_DIR}/spec/PageContentReader.cpp
  ${SOURCE_DIR}/spec/ActionSpec.cpp
  ${SOURCE_DIR}/spec/ActivationSphereSpec.cpp
  ${SOURCE_DIR}/spec/ChoiceOptionsSpec.cpp
  ${SOURCE_DIR}/spec/ConditionSpec.cpp
  ${SOURCE_DIR}/spec/ConfigSpecLoader.cpp
  ${SOURCE_DIR}/spec/ConfigSpecReading.cpp
  ${SOURCE_DIR}/spec/ConfigSpecStore.cpp
  ${SOURCE_DIR}/spec/ContentSpec.cpp
  ${SOURCE_DIR}/spec/FrameworkTypeSpec.cpp
  ${SOURCE_DIR}/spec/RequirementSpec.cpp
  ${SOURCE_DIR}/spec/SettingSpec.cpp
  ${SOURCE_DIR}/spec/StorageSpec.cpp
  ${SOURCE_DIR}/spec/TomlFile.cpp
  ${SOURCE_DIR}/model/UnsavedPages.cpp
  ${SOURCE_DIR}/ui/BindingEditor.cpp
  ${SOURCE_DIR}/ui/Bindings.cpp
  ${SOURCE_DIR}/ui/Breadcrumbs.cpp
  ${SOURCE_DIR}/ui/ButtonIcons.cpp
  ${SOURCE_DIR}/ui/Buttons.cpp
  ${SOURCE_DIR}/ui/ButtonView.cpp
  ${SOURCE_DIR}/ui/Choices.cpp
  ${SOURCE_DIR}/ui/ColorEditor.cpp
  ${SOURCE_DIR}/ui/Colors.cpp
  ${SOURCE_DIR}/ui/ConfirmDialog.cpp
  ${SOURCE_DIR}/ui/Developer.cpp
  ${SOURCE_DIR}/ui/Drawing.cpp
  ${SOURCE_DIR}/ui/FrontPage.cpp
  ${SOURCE_DIR}/ui/FullPanel.cpp
  ${SOURCE_DIR}/ui/Haptics.cpp
  ${SOURCE_DIR}/ui/HelpLine.cpp
  ${SOURCE_DIR}/ui/HelpPage.cpp
  ${SOURCE_DIR}/ui/HotkeyRows.cpp
  ${SOURCE_DIR}/ui/MenuControls.cpp
  ${SOURCE_DIR}/ui/MinimizedBadge.cpp
  ${SOURCE_DIR}/ui/ModList.cpp
  ${SOURCE_DIR}/ui/ModPage.cpp
  ${SOURCE_DIR}/ui/Numbers.cpp
  ${SOURCE_DIR}/ui/ConfigSpecReport.cpp
  ${SOURCE_DIR}/ui/PageImages.cpp
  ${SOURCE_DIR}/ui/PageRows.cpp
  ${SOURCE_DIR}/ui/RowView.cpp
  ${SOURCE_DIR}/ui/SearchField.cpp
  ${SOURCE_DIR}/ui/SearchSession.cpp
  ${SOURCE_DIR}/ui/Sections.cpp
  ${SOURCE_DIR}/ui/SettingRow.cpp
  ${SOURCE_DIR}/ui/Sliders.cpp
  ${SOURCE_DIR}/ui/StoreSession.cpp
  ${SOURCE_DIR}/ui/TextInputs.cpp
  ${SOURCE_DIR}/ui/TitleBar.cpp
  ${SOURCE_DIR}/ui/TransformEditor.cpp
  ${SOURCE_DIR}/ui/Transforms.cpp
  ${SOURCE_DIR}/ui/ModTree.cpp
  ${SOURCE_DIR}/ui/UnsavedDialog.cpp
  # the config spec checker's check, which its exe runs (tools/config-spec-check/)
  ${ROOT_DIR}/tools/config-spec-check/ConfigSpecCheck.cpp
)

# No link-time optimization, which the framework's test pieces are not compiled for
set_target_properties(${PROJECT_NAME}_linked_tests PROPERTIES INTERPROCEDURAL_OPTIMIZATION OFF)

target_compile_features(${PROJECT_NAME}_linked_tests PRIVATE cxx_std_23)
target_compile_definitions(${PROJECT_NAME}_linked_tests PRIVATE _UNICODE
  # where the render tests save their images (TestRender.h)
  MODS_CONFIG_TEST_OUTPUT_DIR="${CMAKE_CURRENT_BINARY_DIR}/render"
  # the MCM showcase, which is an optional file of the mod
  MODS_CONFIG_MCM_SHOWCASE_DIR="${ROOT_DIR}/data/showcase/MCM/Config"
  # the mod's own config spec, one for both games, and the config file it edits as the mod ships it
  MODS_CONFIG_SPECS_DIR="${ROOT_DIR}/data/mod/ModsConfigFO4/Config"
  MODS_CONFIG_SHIPPED_CONFIG="${ROOT_DIR}/data/config/ModsConfigFO4.toml"
  # the table of the categories of known mods, as the mod ships it
  MODS_CONFIG_CATEGORY_TABLE="${ROOT_DIR}/data/mod/ModsConfigFO4/Categories.json"
  # the config spec showcase, which is an optional file of the mod
  MODS_CONFIG_SPEC_SHOWCASE_DIR="${ROOT_DIR}/data/showcase/ModsConfigFO4/Config"
  # the panel's English, which the DLL embeds, and the sources whose keys the texts test checks against it
  MODS_CONFIG_STRINGS_EN="${ROOT_DIR}/data/strings/ModsConfigFO4_en.txt"
  MODS_CONFIG_SOURCE_DIR="${SOURCE_DIR}"
  # the translations the mod ships, and the framework's English, whose keys each of them has too
  MODS_CONFIG_TRANSLATIONS_DIR="${ROOT_DIR}/data/mod/Interface/Translations"
  MODS_CONFIG_FRAMEWORK_STRINGS_EN="${F4VR_COMMON_FRAMEWORK_PATH_SELECTED}/data/strings/f4cf_en.txt"
)
# linked/ for the helpers the tests share ("TestPanel.h")
target_include_directories(${PROJECT_NAME}_linked_tests PRIVATE ${BUILD_DIR}/include ${SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/linked)
target_precompile_headers(${PROJECT_NAME}_linked_tests PRIVATE ${SOURCE_DIR}/PCH.h)
# the API header's layout test includes the header itself, under a packing of its own, which the PCH would include first
set_source_files_properties(linked/api/ApiLayoutTests.cpp PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
target_compile_options(${PROJECT_NAME}_linked_tests PRIVATE /utf-8 /permissive- /W4 /external:anglebrackets /external:W0)
target_link_libraries(${PROJECT_NAME}_linked_tests PRIVATE F4CF::framework F4CF::test_main F4CF::test_no_game F4CF::test_imgui ZLIB::ZLIB delayimp)

# openvr_api.dll is in the game's folder and not here, and the executable would not start without it. So it is
# loaded on its first call, which no test makes. Release drops the unused import whole, hence the ignored warning.
target_link_options(${PROJECT_NAME}_linked_tests PRIVATE /DELAYLOAD:openvr_api.dll /IGNORE:4199)

f4cf_discover_tests_by_folder(${PROJECT_NAME}_linked_tests PREFIX ${PROJECT_NAME})
