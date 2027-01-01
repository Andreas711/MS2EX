cmake_minimum_required(VERSION 3.25)

project(MSlug2Win
    VERSION 0.5.0
    DESCRIPTION "Metal Slug 2 (NGM-2410) Native C++20 Reconstruction"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# The programs, and SDL3 below, bring the C++ runtime with them: they start on a computer that has no Visual C++ installed.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
if(NOT CMAKE_CONFIGURATION_TYPES)
    if(NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
    endif()
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/${CMAKE_BUILD_TYPE}")
endif()

if(NOT MSVC)
    # The 68000 wraps around, and so does the translated code. Without this, GCC and Clang take for granted that signed numbers never do.
    # And multiplying and adding in one step, as ARM processors can, rounds differently: two machines have to agree for a game online.
    add_compile_options(-fwrapv -ffp-contract=off "-ffile-prefix-map=${CMAKE_SOURCE_DIR}/=")
endif()

if(ANDROID)
    # On ARM processors a plain char has no sign. An emulator's x86 build has to behave like the phone's, or testing it would say little.
    add_compile_options(-funsigned-char)
endif()

option(MSLUG2_BUILD_SDL3 "Build the programs that need SDL3 (MSlug2, window_tests)" ON)

add_library(mslug2_recomp_core STATIC
    src/recomp/cartridge.cpp
    src/recomp/frame_list.cpp
    src/recomp/frame_runner.cpp
    src/recomp/game_picture.cpp
    src/recomp/motion.cpp
    src/recomp/terrain.cpp
    src/recomp/rom_identity.cpp
    src/recomp/sound_driver.cpp
    src/recomp/player_state.cpp
    src/recomp/stage_map.cpp
    src/recomp/stage_data.cpp
    src/recomp/campaign_dispatch.cpp
    src/recomp/campaign_menus.cpp
    src/recomp/campaign_mission1.cpp
    src/recomp/campaign_mission2.cpp
    src/recomp/campaign_mission3.cpp
    src/recomp/campaign_mission4.cpp
    src/recomp/campaign_mission5.cpp
    src/recomp/campaign_mission6.cpp
    src/recomp/campaign_others.cpp
    src/recomp/campaign_shared.cpp
)
target_include_directories(mslug2_recomp_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(MSVC)
    target_compile_options(mslug2_recomp_core PRIVATE /MP)
endif()

# Portable display and runtime layers: the LSPC video chip model, the reference renderer, the BIOS input model and the
# session that runs native frames against the HAL interfaces (include/mslug2/hal/). No OS or SDL headers.
add_library(mslug2_video STATIC
    src/video/direct_picture.cpp
    src/video/lspc.cpp
    src/video/moving_picture.cpp
    src/video/reference_renderer.cpp
)
target_include_directories(mslug2_video PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(mslug2_video PUBLIC mslug2_recomp_core)
# The YM2610 sound chip as native integer synthesis: register writes in, samples out.
add_library(mslug2_audio STATIC
    src/audio/ym2610.cpp
)
target_include_directories(mslug2_audio PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
add_library(mslug2_runtime STATIC
    src/runtime/bios_system_io.cpp
    src/runtime/file_storage.cpp
    src/runtime/game_menu.cpp
    src/runtime/game_session.cpp
    src/runtime/host_text.cpp
    src/runtime/memory_card.cpp
    src/runtime/mod_files.cpp
    src/runtime/online_game.cpp
    src/runtime/online_menu.cpp
    src/runtime/rollback.cpp
    src/runtime/second_pair.cpp
    src/runtime/session_machine.cpp
    src/runtime/smooth_display.cpp
    src/runtime/smooth_screen.cpp
    src/runtime/mod_menu.cpp
    src/runtime/mod_rules.cpp
    src/runtime/mods.cpp
    src/runtime/operator_settings.cpp
    src/runtime/original_pacing.cpp
    src/runtime/player_options.cpp
    src/runtime/sound_mixer.cpp
    src/runtime/sound_system.cpp
    src/runtime/start_state.cpp
    src/runtime/system_rom_display.cpp
    src/runtime/touch_controls.cpp
    src/runtime/zip_file.cpp
)
target_link_libraries(mslug2_runtime PUBLIC mslug2_recomp_core mslug2_video mslug2_audio)

if(MSLUG2_BUILD_SDL3)

include(FetchContent)

# Fetch SDL3 for windowing, input and framebuffer presentation
FetchContent_Declare(
    SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG        release-3.2.8
    GIT_SHALLOW    TRUE
)

set(SDL_SHARED ON CACHE BOOL "" FORCE)
set(SDL_STATIC OFF CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
if(UNIX AND NOT APPLE AND NOT ANDROID)
    # glibc 2.43 has new versions of these, and a program built there would start on no older system. SDL3 can do without them.
    foreach(function ACOSF ASINF ATAN2F LOG10F SQRTF)
        set(LIBC_HAS_${function} OFF CACHE INTERNAL "")
    endforeach()
endif()

FetchContent_MakeAvailable(SDL3)
if(MSVC)
    # SDL3.dll is passed on with the game: without the folder names of the computer that built it.
    file(TO_NATIVE_PATH "${sdl3_SOURCE_DIR}" sdl3_native)
    target_compile_options(SDL3-shared PRIVATE "/d1trimfile:${sdl3_native}")
else()
    target_compile_options(SDL3-shared PRIVATE "-ffile-prefix-map=${sdl3_SOURCE_DIR}=sdl3" "-ffile-prefix-map=${CMAKE_BINARY_DIR}=build")
endif()

# The game: an SDL3 window, pad input and 59.1856 Hz pacing around mslug2_runtime
set(game_sources
    src/platform/sdl3/card.cpp
    src/platform/sdl3/main.cpp
    src/platform/sdl3/udp_link.cpp
    src/platform/sdl3/sdl_platform.cpp
)
if(ANDROID)
    # Started by SDL's activity, which looks for libmain.so. tools/make_apk.py makes the app of it.
    add_library(MSlug2 SHARED ${game_sources} src/platform/sdl3/phone.cpp)
    set_target_properties(MSlug2 PROPERTIES OUTPUT_NAME main)
    target_link_libraries(MSlug2 PRIVATE log)
else()
    add_executable(MSlug2 ${game_sources})
endif()
target_link_libraries(MSlug2 PRIVATE mslug2_runtime SDL3::SDL3)
if(WIN32)
    target_link_libraries(MSlug2 PRIVATE ws2_32)
else()
    find_package(Threads REQUIRED)
    target_link_libraries(MSlug2 PRIVATE Threads::Threads)
endif()
if(UNIX AND NOT APPLE AND NOT ANDROID)
    # As on Windows: the program brings the C++ runtime with it and finds SDL3 beside itself.
    target_link_options(MSlug2 PRIVATE -static-libstdc++ -static-libgcc)
    set_target_properties(MSlug2 PROPERTIES BUILD_WITH_INSTALL_RPATH ON INSTALL_RPATH "$ORIGIN")
    add_custom_command(TARGET MSlug2 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:MSlug2>/$<TARGET_SONAME_FILE_NAME:SDL3::SDL3>)
endif()
if(MSVC)
    target_compile_options(MSlug2 PRIVATE /W4 /permissive- /utf-8)
endif()

# Copy SDL3.dll to output directory on Windows post-build
if(WIN32)
    add_custom_command(TARGET MSlug2 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3::SDL3>
            $<TARGET_FILE_DIR:MSlug2>
        COMMENT "Copying SDL3.dll to output directory..."
    )
endif()

endif()  # MSLUG2_BUILD_SDL3

enable_testing()
add_executable(recomp_tests tools/recomp_tests.cpp)
target_link_libraries(recomp_tests PRIVATE mslug2_recomp_core)
add_test(NAME recomp_entries COMMAND recomp_tests)
add_executable(stage_tests tools/stage_tests.cpp)
target_link_libraries(stage_tests PRIVATE mslug2_recomp_core)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS tools/stage/groups.inc)
file(STRINGS tools/stage/groups.inc stage_groups REGEX "^STAGE_GROUP")
foreach(entry IN LISTS stage_groups)
    string(REGEX REPLACE "STAGE_GROUP[(]([a-z_]+)[)]" "\\1" group "${entry}")
    target_sources(stage_tests PRIVATE tools/stage/${group}.cpp)
    add_test(NAME recomp_stage.${group} COMMAND stage_tests ${group})
endforeach()
add_executable(recomp_probe tools/recomp_probe.cpp)
target_link_libraries(recomp_probe PRIVATE mslug2_recomp_core)
if(MSVC)
    target_link_options(recomp_probe PRIVATE /STACK:8388608)
    # Keep individual assertion groups independently compilable.
    target_compile_options(stage_tests PRIVATE /MP /utf-8)
    target_link_options(stage_tests PRIVATE /STACK:4194304)
endif()
add_executable(display_tests tools/display_tests.cpp)
target_link_libraries(display_tests PRIVATE mslug2_runtime)
add_test(NAME display_runtime COMMAND display_tests)
add_executable(sound_tests tools/sound_tests.cpp)
target_link_libraries(sound_tests PRIVATE mslug2_runtime)
add_test(NAME sound_runtime COMMAND sound_tests)
add_executable(mod_tests tools/mod_tests.cpp)
target_link_libraries(mod_tests PRIVATE mslug2_runtime)
add_test(NAME mod_runtime COMMAND mod_tests)
add_executable(smooth_tests tools/smooth_tests.cpp)
target_link_libraries(smooth_tests PRIVATE mslug2_runtime)
add_test(NAME smooth_display COMMAND smooth_tests)
add_executable(direct_tests tools/direct_tests.cpp)
target_link_libraries(direct_tests PRIVATE mslug2_runtime)
add_test(NAME direct_picture COMMAND direct_tests)
if(MSLUG2_BUILD_SDL3 AND NOT ANDROID)
    add_executable(window_tests tools/window_tests.cpp src/platform/sdl3/sdl_platform.cpp src/platform/sdl3/card.cpp)
    target_link_libraries(window_tests PRIVATE mslug2_runtime SDL3::SDL3)
    add_executable(card_probe tools/card_probe.cpp src/platform/sdl3/card.cpp)
    target_link_libraries(card_probe PRIVATE mslug2_runtime SDL3::SDL3)
    add_test(NAME window COMMAND window_tests)
endif()
add_executable(touch_tests tools/touch_tests.cpp)
target_link_libraries(touch_tests PRIVATE mslug2_runtime)
add_test(NAME touch COMMAND touch_tests)
add_executable(options_tests tools/options_tests.cpp)
target_link_libraries(options_tests PRIVATE mslug2_runtime)
add_test(NAME options COMMAND options_tests)
add_executable(archive_tests tools/archive_tests.cpp)
target_link_libraries(archive_tests PRIVATE mslug2_runtime)
add_test(NAME archives COMMAND archive_tests)
add_executable(online_tests tools/online_tests.cpp)
target_link_libraries(online_tests PRIVATE mslug2_runtime)
add_test(NAME online_game COMMAND online_tests)
add_executable(sound_probe tools/sound_probe.cpp)
target_link_libraries(sound_probe PRIVATE mslug2_runtime)
add_executable(mixer_probe tools/mixer_probe.cpp)
target_link_libraries(mixer_probe PRIVATE mslug2_runtime)
add_executable(heap_probe tools/heap_probe.cpp)
target_link_libraries(heap_probe PRIVATE mslug2_runtime)
add_executable(display_probe tools/display_probe.cpp)
target_link_libraries(display_probe PRIVATE mslug2_runtime)
target_compile_definitions(mslug2_recomp_core PUBLIC $<$<CONFIG:Debug>:MSLUG_DEV_DIAGNOSTICS>)
target_sources(display_probe PRIVATE $<$<CONFIG:Debug>:tools/probe_allocations.cpp>)
find_package(Git QUIET)
set(revision "unknown")
if(Git_FOUND AND EXISTS "${CMAKE_SOURCE_DIR}/.git")
    execute_process(COMMAND "${GIT_EXECUTABLE}" rev-parse --short=12 HEAD
                    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}" OUTPUT_VARIABLE revision OUTPUT_STRIP_TRAILING_WHITESPACE)
endif()
target_compile_definitions(display_probe PRIVATE MSLUG_REVISION="${revision}")
add_executable(play_scripts tools/play_scripts.cpp)
target_link_libraries(play_scripts PRIVATE mslug2_runtime)
add_executable(branch_run tools/branch_search.cpp)
target_link_libraries(branch_run PRIVATE mslug2_recomp_core)
if(MSVC)
    target_link_options(branch_run PRIVATE /STACK:8388608)
    # tools/check_branches.py --search: the core once more, with counters on its edges and with work RAM that remembers what was read.
    set(traced "${CMAKE_BINARY_DIR}/traced/mslug2/recomp/cartridge.h")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS include/mslug2/recomp/cartridge.h tools/traced_ram.h)
    file(READ include/mslug2/recomp/cartridge.h header)
    string(REPLACE "WorkRam bytes{};" "traced::Bytes bytes{};" replaced "${header}")
    if(replaced STREQUAL header)
        message(FATAL_ERROR "cartridge.h: the work RAM array has changed, see tools/traced_ram.h")
    endif()
    string(REPLACE "#pragma once" "#pragma once\n#include \"traced_ram.h\"" replaced "${replaced}")
    file(CONFIGURE OUTPUT "${traced}" CONTENT "${replaced}" @ONLY)
    get_target_property(core_sources mslug2_recomp_core SOURCES)
    add_library(traced_core OBJECT EXCLUDE_FROM_ALL ${core_sources})
    target_compile_options(traced_core PRIVATE /MP /O1 /fsanitize-coverage=inline-8bit-counters /fsanitize-coverage=pc-table
                           /fsanitize-coverage=trace-cmp)
    add_executable(branch_search EXCLUDE_FROM_ALL tools/branch_search.cpp $<TARGET_OBJECTS:traced_core>)
    foreach(target traced_core branch_search)
        target_include_directories(${target} PRIVATE "${CMAKE_BINARY_DIR}/traced" tools include)
        target_compile_definitions(${target} PRIVATE MSLUG_SEARCH NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
    endforeach()
    target_link_options(branch_search PRIVATE /STACK:8388608)
    target_link_libraries(branch_search PRIVATE libsancov)
endif()
add_custom_target(dev_all DEPENDS display_probe sound_probe mixer_probe heap_probe play_scripts branch_run recomp_probe stage_tests recomp_tests display_tests sound_tests mod_tests smooth_tests direct_tests touch_tests options_tests archive_tests online_tests)
if(MSLUG2_BUILD_SDL3 AND NOT ANDROID)
    add_dependencies(dev_all MSlug2 window_tests card_probe)
endif()
