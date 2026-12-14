cmake_minimum_required(VERSION 3.22)
project(IsoArcade VERSION 1.0 LANGUAGES C CXX)

set(ISO_GAME "" CACHE STRING "Cartridge directory name below games")
if(NOT ISO_GAME MATCHES "^[a-z0-9][a-z0-9-]*$" OR NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/games/${ISO_GAME}/game.hpp")
    message(FATAL_ERROR "Select a cartridge with ./arcade build <slug> --target mac or web")
endif()
if(NOT EXISTS "${CMAKE_BINARY_DIR}/autogen.hpp")
    message(FATAL_ERROR "No generated art. Use ./arcade build ${ISO_GAME} first.")
endif()

set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
if(EMSCRIPTEN)
    set(PLATFORM Web CACHE STRING "" FORCE)
    set(OPENGL_VERSION "ES 3.0" CACHE STRING "" FORCE)
endif()
add_subdirectory(vendor/raylib-5.5 EXCLUDE_FROM_ALL)

add_executable(game lib/main.cpp)
target_compile_features(game PRIVATE cxx_std_20)
set_target_properties(game PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(game PRIVATE "${CMAKE_BINARY_DIR}" lib "games/${ISO_GAME}")
target_link_libraries(game PRIVATE raylib)
target_compile_options(game PRIVATE -Wall -Wextra -Wno-missing-field-initializers)

if(EMSCRIPTEN)
    set_target_properties(game PROPERTIES SUFFIX ".js")
    # raylib 5.5's miniaudio uses Module.HEAPF32 inside its Web Audio callback.
    target_link_options(game PRIVATE
        "-sEXPORTED_RUNTIME_METHODS=HEAPF32"
        "-sALLOW_MEMORY_GROWTH=1" "-sINITIAL_MEMORY=67108864" "-sSTACK_SIZE=2097152"
        "-sEXIT_RUNTIME=0" "-sENVIRONMENT=web"
        "-sMIN_WEBGL_VERSION=2" "-sMAX_WEBGL_VERSION=2")
elseif(APPLE)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/world_probe.cpp")
        add_executable(world_probe EXCLUDE_FROM_ALL tests/world_probe.cpp)
        target_compile_features(world_probe PRIVATE cxx_std_20)
        target_include_directories(world_probe PRIVATE "${CMAKE_BINARY_DIR}" lib)
        target_link_libraries(world_probe PRIVATE raylib)
    endif()
    set_target_properties(game PROPERTIES
        MACOSX_BUNDLE ON
        MACOSX_BUNDLE_GUI_IDENTIFIER "games.isoarcade.${ISO_GAME}"
        MACOSX_BUNDLE_BUNDLE_NAME "${ISO_GAME}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_BUNDLE_VERSION "1")
endif()
