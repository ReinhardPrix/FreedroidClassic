cmake_minimum_required(VERSION 3.22)
project(freedroid_android C)

foreach(source_var SDL3_SOURCE_DIR SDL3_IMAGE_SOURCE_DIR SDL3_MIXER_SOURCE_DIR)
    if(NOT DEFINED ${source_var} OR NOT IS_DIRECTORY "${${source_var}}")
        message(FATAL_ERROR "${source_var} must point to an SDL source directory")
    endif()
endforeach()

set(BUILD_SHARED_LIBS ON CACHE BOOL "" FORCE)
set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)

set(SDLIMAGE_SAMPLES OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_TESTS OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_BACKEND_STB ON CACHE BOOL "" FORCE)
set(SDLIMAGE_AVIF OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_GIF OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_JXL OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_LBM OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_PCX OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_PNM OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_QOI OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_SVG OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_TGA OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_TIF OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_WEBP OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_XCF OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_XPM OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_XV OFF CACHE BOOL "" FORCE)

set(SDLMIXER_SAMPLES OFF CACHE BOOL "" FORCE)
set(SDLMIXER_TESTS OFF CACHE BOOL "" FORCE)
set(SDLMIXER_VENDORED OFF CACHE BOOL "" FORCE)
set(SDLMIXER_WAVE ON CACHE BOOL "" FORCE)
set(SDLMIXER_VORBIS_STB ON CACHE BOOL "" FORCE)
set(SDLMIXER_VORBIS_VORBISFILE OFF CACHE BOOL "" FORCE)
set(SDLMIXER_FLAC OFF CACHE BOOL "" FORCE)
set(SDLMIXER_GME OFF CACHE BOOL "" FORCE)
set(SDLMIXER_MOD OFF CACHE BOOL "" FORCE)
set(SDLMIXER_MP3 OFF CACHE BOOL "" FORCE)
set(SDLMIXER_MIDI OFF CACHE BOOL "" FORCE)
set(SDLMIXER_OPUS OFF CACHE BOOL "" FORCE)
set(SDLMIXER_WAVPACK OFF CACHE BOOL "" FORCE)

add_subdirectory("${SDL3_SOURCE_DIR}" SDL EXCLUDE_FROM_ALL)
add_subdirectory("${SDL3_IMAGE_SOURCE_DIR}" SDL_image EXCLUDE_FROM_ALL)
add_subdirectory("${SDL3_MIXER_SOURCE_DIR}" SDL_mixer EXCLUDE_FROM_ALL)

set(FREEDROID_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../..")
set(FREEDROID_SOURCES
    BFont.c
    bullet.c
    enemy.c
    fd_memory.c
    graphics.c
    highscore.c
    influ.c
    init.c
    input.c
    level_editor.c
    main.c
    map.c
    menu.c
    misc.c
    sdl_compat.c
    ship.c
    sound.c
    takeover.c
    text.c
    touch_controls.c
    view.c
)
list(TRANSFORM FREEDROID_SOURCES PREPEND "${FREEDROID_ROOT}/src/")

configure_file(
    "${CMAKE_CURRENT_LIST_DIR}/freedroid_config_android.h"
    "${CMAKE_CURRENT_BINARY_DIR}/config.h"
    COPYONLY
)

add_library(main SHARED ${FREEDROID_SOURCES})
target_compile_features(main PRIVATE c_std_11)
target_compile_options(main PRIVATE -Wall -Wextra -Wno-unused-result)
target_compile_definitions(main PRIVATE
    ANDROID=1
    FD_DATADIR="."
    LOCAL_DATADIR="."
)
target_include_directories(main PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}"
    "${FREEDROID_ROOT}/src"
)
target_link_libraries(main PRIVATE
    SDL3::SDL3
    SDL3_image::SDL3_image
    SDL3_mixer::SDL3_mixer
    log
    m
)
