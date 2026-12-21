cmake_minimum_required(VERSION 3.22)
project(silkedit-kde VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(ECM 6.0 REQUIRED NO_MODULE)
list(APPEND CMAKE_MODULE_PATH ${ECM_MODULE_PATH})
include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Widgets Qml Quick QuickControls2 Svg)
find_package(KF6 6.0 REQUIRED COMPONENTS CoreAddons Config I18n IconThemes Kirigami)
find_package(KF6KirigamiAddons REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(OpenSSL REQUIRED COMPONENTS Crypto)
find_package(Python3 REQUIRED COMPONENTS Interpreter)

# nlohmann::ordered_json and its iterators need these two
kde_enable_exceptions()
add_compile_options(-Wno-switch-enum)

set(LIBDIR ${CMAKE_CURRENT_SOURCE_DIR}/../lib/silkedit)

# The game data stays in the Ruby gem's YAML files. They are converted to JSON here and built into the program.
set(GAMEDATA)
function(add_game_data source)
    cmake_path(GET source STEM name)
    set(output ${CMAKE_CURRENT_BINARY_DIR}/gamedata/${name}.json)
    add_custom_command(OUTPUT ${output}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/gamedata
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/yaml2json.py ${source} ${output}
        DEPENDS ${source} ${CMAKE_CURRENT_SOURCE_DIR}/tools/yaml2json.py)
    set_source_files_properties(${output} PROPERTIES QT_RESOURCE_ALIAS ${name}.json)
    set(GAMEDATA ${GAMEDATA} ${output} PARENT_SCOPE)
endfunction()
foreach(name cheatdata.yaml zones.yaml zones_new.yaml enemylist.yaml alwaysactive.yaml voidmasses.json)
    add_game_data(${LIBDIR}/config/silksong/${name})
endforeach()
add_game_data(${CMAKE_CURRENT_SOURCE_DIR}/data/catalog.yaml)

file(GLOB IMAGES CONFIGURE_DEPENDS ${LIBDIR}/images/silksong/*.png)
foreach(image ${IMAGES})
    cmake_path(GET image FILENAME name)
    set_source_files_properties(${image} PROPERTIES QT_RESOURCE_ALIAS ${name})
endforeach()

configure_file(src/config.h.in config.h @ONLY)

add_library(engine STATIC src/engine.cpp src/savefile.cpp src/gamedata.cpp)
target_include_directories(engine PUBLIC src)
target_link_libraries(engine PUBLIC Qt6::Core KF6::I18n nlohmann_json::nlohmann_json PRIVATE OpenSSL::Crypto)

add_library(ui STATIC src/editor.cpp src/editor.h src/rowmodel.cpp src/rowmodel.h)
target_include_directories(ui PUBLIC src)
qt_policy(SET QTP0001 NEW)
qt_policy(SET QTP0004 NEW)
set(QML_FILES Main.qml Sidebar.qml OverviewPage.qml CheatsPage.qml TravelPage.qml ToolsPage.qml JournalPage.qml
    RawPage.qml ChangesPage.qml BackupsPage.qml EditorPage.qml)
foreach(file ${QML_FILES})
    set_source_files_properties(qml/${file} PROPERTIES QT_RESOURCE_ALIAS ${file})
    list(APPEND QML_PATHS qml/${file})
endforeach()
qt_add_qml_module(ui URI io.github.mstandish.silkedit VERSION 1.0 QML_FILES ${QML_PATHS})
qt_add_resources(ui gamedata PREFIX /gamedata FILES ${GAMEDATA})
qt_add_resources(ui images BIG_RESOURCES PREFIX /images FILES ${IMAGES})
set_source_files_properties(io.github.mstandish.silkedit.svg PROPERTIES QT_RESOURCE_ALIAS icon.svg)
qt_add_resources(ui icon PREFIX / FILES io.github.mstandish.silkedit.svg)
target_link_libraries(ui PUBLIC engine Qt6::Widgets Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Svg
    KF6::CoreAddons KF6::ConfigCore KF6::I18nQml KF6::IconThemes)

add_executable(silkedit-kde src/main.cpp)
target_include_directories(silkedit-kde PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(silkedit-kde PRIVATE ui uiplugin)

# Drives the window without a display, for tests/ui.sh
find_package(Qt6 REQUIRED COMPONENTS Test)
add_executable(ui-test EXCLUDE_FROM_ALL tests/ui-test.cpp)
target_link_libraries(ui-test PRIVATE ui uiplugin Qt6::Test)

# Runs the engine without the app, for tests/parity.sh
add_executable(engine-cli EXCLUDE_FROM_ALL tests/engine-cli.cpp)
target_link_libraries(engine-cli PRIVATE engine)
qt_add_resources(engine-cli cligamedata PREFIX /gamedata FILES ${GAMEDATA})

install(TARGETS silkedit-kde ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
install(PROGRAMS io.github.mstandish.silkedit.desktop DESTINATION ${KDE_INSTALL_APPDIR})
install(FILES io.github.mstandish.silkedit.metainfo.xml DESTINATION ${KDE_INSTALL_METAINFODIR})
install(FILES io.github.mstandish.silkedit.svg DESTINATION ${KDE_INSTALL_ICONDIR}/hicolor/scalable/apps)
