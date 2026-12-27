cmake_minimum_required(VERSION 3.16)
project(blitz_roguelite VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SDL2 REQUIRED)
find_package(SDL2_mixer QUIET)

set(SOURCES
    src/main.cpp
)

if(CMAKE_SYSTEM_NAME STREQUAL "WindowsStore")
    add_executable(blitz_roguelite WIN32 ${SOURCES})
    configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/uwp/Package.appxmanifest
        ${CMAKE_CURRENT_BINARY_DIR}/Package.appxmanifest
        COPYONLY
    )
    file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/uwp/Assets DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
else()
    add_executable(blitz_roguelite ${SOURCES})
endif()

target_include_directories(blitz_roguelite PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${SDL2_INCLUDE_DIRS}
)

if(TARGET SDL2::SDL2)
    target_link_libraries(blitz_roguelite PRIVATE
        $<TARGET_NAME_IF_EXISTS:SDL2::SDL2main>
        SDL2::SDL2
    )
else()
    target_link_libraries(blitz_roguelite PRIVATE ${SDL2_LIBRARIES})
endif()

if(TARGET SDL2_mixer::SDL2_mixer)
    target_link_libraries(blitz_roguelite PRIVATE SDL2_mixer::SDL2_mixer)
    target_compile_definitions(blitz_roguelite PRIVATE BLITZ_HAS_SDL_MIXER=1)
endif()

if(MSVC)
    target_compile_options(blitz_roguelite PRIVATE /W4)
else()
    target_compile_options(blitz_roguelite PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
if(BUILD_TESTING AND NOT CMAKE_SYSTEM_NAME STREQUAL "WindowsStore")
    add_executable(blitz_roguelite_tests tests/smoke_test.cpp)
    target_include_directories(blitz_roguelite_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(MSVC)
        target_compile_options(blitz_roguelite_tests PRIVATE /W4)
    else()
        target_compile_options(blitz_roguelite_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME blitz_roguelite_smoke COMMAND blitz_roguelite_tests)

    add_executable(blitz_roguelite_wave6_tests tests/wave6_test.cpp)
    target_include_directories(blitz_roguelite_wave6_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(MSVC)
        target_compile_options(blitz_roguelite_wave6_tests PRIVATE /W4)
    else()
        target_compile_options(blitz_roguelite_wave6_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME blitz_roguelite_wave6 COMMAND blitz_roguelite_wave6_tests)

    add_executable(blitz_roguelite_xbox_cert_tests tests/xbox_cert_test.cpp)
    target_include_directories(blitz_roguelite_xbox_cert_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(MSVC)
        target_compile_options(blitz_roguelite_xbox_cert_tests PRIVATE /W4)
    else()
        target_compile_options(blitz_roguelite_xbox_cert_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME blitz_roguelite_xbox_cert COMMAND blitz_roguelite_xbox_cert_tests)

    add_executable(blitz_roguelite_u1_tests tests/u1_polish_test.cpp)
    target_include_directories(blitz_roguelite_u1_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(MSVC)
        target_compile_options(blitz_roguelite_u1_tests PRIVATE /W4)
    else()
        target_compile_options(blitz_roguelite_u1_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME blitz_roguelite_u1 COMMAND blitz_roguelite_u1_tests)

    add_executable(blitz_roguelite_playtest_ux_tests tests/playtest_ux_test.cpp)
    target_include_directories(blitz_roguelite_playtest_ux_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(MSVC)
        target_compile_options(blitz_roguelite_playtest_ux_tests PRIVATE /W4)
    else()
        target_compile_options(blitz_roguelite_playtest_ux_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME blitz_roguelite_playtest_ux COMMAND blitz_roguelite_playtest_ux_tests)

    add_executable(blitz_roguelite_playtest_defense_tests tests/playtest_defense_quarters_test.cpp)
    target_include_directories(blitz_roguelite_playtest_defense_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(MSVC)
        target_compile_options(blitz_roguelite_playtest_defense_tests PRIVATE /W4)
    else()
        target_compile_options(blitz_roguelite_playtest_defense_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME blitz_roguelite_playtest_defense COMMAND blitz_roguelite_playtest_defense_tests)

    add_executable(blitz_roguelite_camera_juice_tests tests/blitz_camera_juice_test.cpp)
    target_include_directories(blitz_roguelite_camera_juice_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(MSVC)
        target_compile_options(blitz_roguelite_camera_juice_tests PRIVATE /W4)
    else()
        target_compile_options(blitz_roguelite_camera_juice_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME blitz_roguelite_camera_juice COMMAND blitz_roguelite_camera_juice_tests)

    add_executable(blitz_roguelite_gamebreaker_tests tests/gamebreaker_test.cpp)
    target_include_directories(blitz_roguelite_gamebreaker_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(MSVC)
        target_compile_options(blitz_roguelite_gamebreaker_tests PRIVATE /W4)
    else()
        target_compile_options(blitz_roguelite_gamebreaker_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME blitz_roguelite_gamebreaker COMMAND blitz_roguelite_gamebreaker_tests)

    add_executable(blitz_roguelite_local_coop_tests tests/local_coop_test.cpp)
    target_include_directories(blitz_roguelite_local_coop_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(MSVC)
        target_compile_options(blitz_roguelite_local_coop_tests PRIVATE /W4)
    else()
        target_compile_options(blitz_roguelite_local_coop_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME blitz_roguelite_local_coop COMMAND blitz_roguelite_local_coop_tests)

    add_executable(blitz_roguelite_gameplay_depth_tests tests/gameplay_depth_test.cpp)
    target_include_directories(blitz_roguelite_gameplay_depth_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(MSVC)
        target_compile_options(blitz_roguelite_gameplay_depth_tests PRIVATE /W4)
    else()
        target_compile_options(blitz_roguelite_gameplay_depth_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME blitz_roguelite_gameplay_depth COMMAND blitz_roguelite_gameplay_depth_tests)

    add_executable(blitz_roguelite_relics_synergy_tests tests/relics_synergy_test.cpp)
    target_include_directories(blitz_roguelite_relics_synergy_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(MSVC)
        target_compile_options(blitz_roguelite_relics_synergy_tests PRIVATE /W4)
    else()
        target_compile_options(blitz_roguelite_relics_synergy_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME blitz_roguelite_relics_synergy COMMAND blitz_roguelite_relics_synergy_tests)
endif()
