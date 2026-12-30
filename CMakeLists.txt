cmake_minimum_required(VERSION 3.20)

# Downloads get the time of extraction (CMake 3.24+). Older CMake (3.22 on Ubuntu 22.04) does
# this anyway and does not know the DOWNLOAD_EXTRACT_TIMESTAMP keyword.
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

# Makefile.version is the single source of truth for the version (make bump-version).
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/Makefile.version" CE_VERSION)
# Re-run configure when the bump rewrites the file, or the game keeps the old version.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS Makefile.version)
string(STRIP "${CE_VERSION}" CE_VERSION)
if(NOT CE_VERSION MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+$")
    message(FATAL_ERROR "Makefile.version must be MAJOR.MINOR.PATCH, got '${CE_VERSION}'")
endif()

project(circus_elephant VERSION ${CE_VERSION} LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

# Windows (MinGW): the C++ runtime goes into the .exe, so it starts without extra DLLs.
if(MINGW)
    add_link_options(-static)
endif()

# Strict warnings for our own targets only: raylib and GoogleTest are built as is.
# CE_WERROR=OFF keeps the warnings but does not stop the build (a newer compiler at home).
option(CE_WERROR "Treat warnings in our code as errors" ON)
function(ce_strict target)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    if(CE_WERROR)
        target_compile_options(${target} PRIVATE -Werror)
    endif()
endfunction()

# Game core: rules, physics, levels. Pure C++, no raylib, no output.
add_library(elephant_core STATIC
    src/core/game_info.cpp
    src/core/text/kv_file.cpp
    src/core/text/lang.cpp
    src/core/input/input_frame.cpp
    src/core/input/combo.cpp
    src/core/input/pad_layout.cpp
    src/core/input/controls.cpp
    src/core/input/controls_menu.cpp
    src/core/input/gamepad_watch.cpp
    src/core/party/cast.cpp
    src/core/party/minigame.cpp
    src/core/party/flow.cpp
    src/core/party/progress.cpp
    src/core/party/records.cpp
    src/core/party/name_entry.cpp
    src/core/settings/config.cpp
    src/core/settings/user_files.cpp
    src/core/settings/model_fit.cpp
    src/core/art/part_model.cpp
    src/core/time/fixed_step.cpp
    src/core/time/frame_stats.cpp
    src/core/script/script.cpp
    # Mini-game "circus": the elephant, hoops, levels.
    src/core/minigames/common/campaign.cpp
    src/core/minigames/common/level_header.cpp
    src/core/minigames/circus/circus.cpp
    src/core/minigames/circus/objects/hoop.cpp
    src/core/minigames/circus/objects/podium.cpp
    src/core/minigames/circus/objects/mice.cpp
    src/core/minigames/circus/objects/food.cpp
    src/core/minigames/circus/objects/lane.cpp
    src/core/minigames/circus/objects/clown.cpp
    src/core/minigames/circus/objects/level_object.cpp
    src/core/minigames/circus/level/level.cpp
    src/core/minigames/circus/settings/tunables.cpp
    src/core/minigames/circus/settings/config.cpp
    src/core/minigames/circus/world/world.cpp
    src/core/minigames/circus/game/game.cpp
    src/core/minigames/snake/snake.cpp
    src/core/minigames/snake/level/level.cpp
    src/core/minigames/snake/settings/tunables.cpp
    src/core/minigames/snake/settings/config.cpp
    src/core/minigames/snake/world/world.cpp
    src/core/minigames/snake/game/game.cpp
    # Mini-game "street": the elephant of the circus on three lanes.
    src/core/minigames/street/street.cpp
    # Mini-game "chase": the snake and the parrot in a maze, for two.
    src/core/minigames/chase/chase.cpp
    src/core/minigames/chase/settings/config.cpp
    src/core/minigames/chase/maze/maze.cpp
    src/core/minigames/chase/world/world.cpp
)
target_include_directories(elephant_core PUBLIC src)
target_compile_definitions(elephant_core PRIVATE CE_VERSION="${CE_VERSION}")
ce_strict(elephant_core)

include(cmake/raylib.cmake)

# The game: window, drawing, keyboard on top of the core.
set(CE_GAME_SOURCES
    src/app/main.cpp
    src/app/options.cpp
    src/app/desktop.cpp
    src/app/player_files.cpp
    src/app/game_app.cpp
    src/app/dev_tools.cpp
    src/app/save_picture.cpp
    src/app/script_run.cpp
    src/app/screen_shots.cpp
    src/app/minigames.cpp
    src/input/keyboard.cpp
    src/input/gamepad.cpp
    src/input/menu.cpp
    src/render/camera.cpp
    src/render/text.cpp
    src/render/models.cpp
    src/render/soft_shapes.cpp
    src/render/sprites.cpp
    # Screens around the mini-games.
    src/render/screens/menu.cpp
    src/render/screens/title.cpp
    src/render/screens/main_menu.cpp
    src/render/screens/minigame_list.cpp
    src/render/screens/controls.cpp
    src/render/screens/name_entry.cpp
    src/render/screens/high_scores.cpp
    src/render/screens/credits.cpp
    src/render/screens/place_cup.cpp
    src/render/screens/result.cpp
    src/render/screens/settings.cpp
    # Mini-game "circus".
    src/render/minigames/common/hud_parts.cpp
    src/render/minigames/common/shout_bubble.cpp
    src/render/minigames/common/feather.cpp
    src/render/minigames/common/felt.cpp
    src/render/minigames/common/hoop_parts.cpp
    src/render/minigames/common/circus_hall.cpp
    src/render/minigames/common/stage.cpp
    src/render/minigames/circus/circus_play.cpp
    src/render/minigames/circus/elephant_view.cpp
    src/render/minigames/circus/scene.cpp
    src/render/minigames/circus/clown_view.cpp
    src/render/minigames/circus/mice_view.cpp
    src/render/minigames/circus/hud.cpp
    src/render/minigames/circus/object_views.cpp
    src/render/minigames/circus/locations/registry.cpp
    src/render/minigames/circus/locations/arena.cpp
    src/render/minigames/circus/locations/street.cpp
    src/render/minigames/circus/obstacles/registry.cpp
    src/render/minigames/circus/obstacles/stand.cpp
    src/render/minigames/circus/obstacles/drum.cpp
    src/render/minigames/circus/obstacles/feather.cpp
    # Mini-game "snake".
    src/render/minigames/snake/snake_play.cpp
    src/render/minigames/snake/pair_view.cpp
    src/render/minigames/snake/scene.cpp
    src/render/minigames/snake/hud.cpp
    # Mini-game "street": the elephant of the circus on three lanes.
    src/render/minigames/street/street_play.cpp
    # Mini-game "chase".
    src/render/minigames/chase/chase_play.cpp
    src/render/minigames/chase/scene.cpp
    src/render/minigames/chase/hud.cpp
    # Sounds made in code.
    src/sound/sounds.cpp
)
add_executable(circus_elephant ${CE_GAME_SOURCES})
target_link_libraries(circus_elephant PRIVATE elephant_core raylib)
ce_strict(circus_elephant)

# The dev build: the same game plus tools for trying any level fast (CEL-00066).
add_executable(circus_elephant_dev ${CE_GAME_SOURCES})
target_compile_definitions(circus_elephant_dev PRIVATE CE_DEV_TOOLS)
target_link_libraries(circus_elephant_dev PRIVATE elephant_core raylib)
ce_strict(circus_elephant_dev)

# Windows: the icon and the description of the .exe; the game itself opens no console window, the
# dev build keeps it for its messages (CEL-00183).
if(WIN32)
    enable_language(RC)
    configure_file(packaging/windows/app.rc.in app.rc @ONLY)
    target_sources(circus_elephant PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/app.rc")
    target_sources(circus_elephant_dev PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/app.rc")
    set_target_properties(circus_elephant PROPERTIES WIN32_EXECUTABLE ON)
endif()

option(CE_BUILD_TESTS "Build core unit tests" ON)
if(CE_BUILD_TESTS)
    enable_testing()
    include(cmake/googletest.cmake)

    add_executable(elephant_tests
        tests/core/test_game_info.cpp
        tests/core/test_kv_file.cpp
        tests/core/test_lang.cpp
        tests/core/test_combo.cpp
        tests/core/test_config.cpp
        tests/core/test_model_fit.cpp
        tests/core/test_part_model.cpp
        tests/core/test_pad_layout.cpp
        tests/core/test_controls.cpp
        tests/core/test_controls_menu.cpp
        tests/core/test_gamepad_watch.cpp
        tests/core/test_cast.cpp
        tests/core/test_minigame.cpp
        tests/core/test_flow.cpp
        tests/core/test_progress.cpp
        tests/core/test_records.cpp
        tests/core/test_name_entry.cpp
        tests/core/test_script.cpp
        tests/core/test_frame_stats.cpp
        tests/core/minigames/circus/test_circus.cpp
        tests/core/minigames/circus/test_level.cpp
        tests/core/minigames/circus/test_world.cpp
        tests/core/minigames/street/test_street.cpp
        tests/core/minigames/test_level_music.cpp
        tests/core/minigames/snake/test_snake.cpp
        tests/core/minigames/chase/bots.cpp
        tests/core/minigames/chase/test_balance.cpp
        tests/core/minigames/chase/test_chase.cpp
    )
    target_link_libraries(elephant_tests PRIVATE elephant_core GTest::gtest_main)
    target_compile_definitions(elephant_tests PRIVATE CE_ASSETS_DIR="${CMAKE_SOURCE_DIR}/assets"
        CE_SCRIPTS_DIR="${CMAKE_SOURCE_DIR}/tests/scripts" CE_VERSION="${CE_VERSION}")
    ce_strict(elephant_tests)
    include(GoogleTest)
    gtest_discover_tests(elephant_tests)
endif()

# Linux packages (CEL-00184): `cpack -G DEB` / `cpack -G RPM` in the build folder, or `make package`.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    include(cmake/packages.cmake)
endif()
