# bodycountrecomp - ReXGlue Recompiled Project
#
# SDK boilerplate lives in generated/rexglue.cmake.

cmake_minimum_required(VERSION 3.25)
project(bodycountrecomp LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Fix git symlinks on Windows (libmspack in SDK uses symlinks)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/fix_symlinks.cmake)

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/build_optimizations.cmake)

# Build ReXGlue SDK from source (git submodule)
set(REXSDK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/rexglue-sdk" CACHE PATH "Path to rexglue-sdk source tree" FORCE)

# Enable both graphics backends
if(WIN32)
    set(REXGLUE_USE_D3D12 ON CACHE BOOL "Enable D3D12 graphics backend")
    set(REXGLUE_USE_D3D11 ON CACHE BOOL "Enable D3D11 graphics backend [experimental]")
endif()
set(REXGLUE_USE_VULKAN ON CACHE BOOL "Enable Vulkan graphics backend")

include(generated/rexglue.cmake)

# PC SETTINGS in the game's options (src/settings).
set(BODYCOUNTRECOMP_SETTINGS_SOURCES
    src/settings/capabilities.cpp
    src/settings/catalog.cpp
    src/settings/config_transaction.cpp
    src/settings/entry.cpp
    src/settings/page_rows.cpp
    src/settings/pages.cpp
    src/settings/persistence.cpp
    src/settings/session.cpp
    src/settings/ego/elements.cpp
    src/settings/ego/hooks.cpp
    src/settings/ego/layout.cpp
    src/settings/ego/screen.cpp
    src/settings/ego/screen_draw.cpp
    src/settings/ego/text.cpp
    src/settings/input/capture.cpp
    src/settings/input/capture_listener.cpp
    # The launcher's rows and settings files; the Launcher executable is unchanged.
    ${REXSDK_DIR}/src/launcher/launcher_manifest.cpp
    ${REXSDK_DIR}/src/launcher/launcher_bindings.cpp
    ${REXSDK_DIR}/src/launcher/launcher_settings.cpp
)

set(BODYCOUNTRECOMP_SOURCES
    src/main.cpp
    src/game_cvars.cpp
    src/fov/fov_hook.cpp
    src/fov/fov_settings.cpp
    src/menu/exit_game.cpp
    src/menu/gui.cpp
    src/menu/navigation.cpp
    src/menu/select_hook.cpp
    src/menu/xml/file_hook.cpp
    src/menu/xml/markup.cpp
    src/mouse/menu_bounds.cpp
    src/mouse/menu_hook.cpp
    src/mouse/menu_pointer.cpp
    src/mouse/mouse_look.cpp
    src/mouse/mouse_look_hook.cpp
    src/mouse/pad_tap.cpp
    src/platform/language_hook.cpp
    src/platform/skip_intro.cpp
    src/render/aspect_ratio.cpp
    src/render/draw_distance.cpp
    src/render/gpu_wait_hook.cpp
    src/render/graphics_backend.cpp
    src/render/native_memory_hook.cpp
    src/timing/audio_commands.cpp
    src/timing/frame_rate.cpp
    src/timing/landing_step.cpp
    src/timing/particle_step.cpp
    src/timing/step_fixes.cpp
    ${BODYCOUNTRECOMP_SETTINGS_SOURCES}
)

if(WIN32)
    list(APPEND BODYCOUNTRECOMP_SOURCES
        src/bodycountrecomp.rc
    )
endif()

if(WIN32)
    add_executable(bodycountrecomp WIN32 ${BODYCOUNTRECOMP_SOURCES})
else()
    add_executable(bodycountrecomp ${BODYCOUNTRECOMP_SOURCES})
endif()

rexglue_setup_target(bodycountrecomp GPU_PLUGINS xenos native)
# launcher/launcher_settings.h and its siblings (src/settings), and renderdoc_app.h that
# rex/ui/vulkan/device.h pulls in (src/settings/capabilities.cpp: upscaler support).
target_include_directories(bodycountrecomp PRIVATE
    "${REXSDK_DIR}/src"
    "${REXSDK_DIR}/thirdparty/renderdoc")

# The runtime and plugins next to the exe also when only they were rebuilt.
add_custom_target(bodycount_stage_runtime
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:rexruntime> $<TARGET_FILE:rexgpu-native> $<TARGET_FILE:rexgpu-xenos>
            $<TARGET_FILE_DIR:bodycountrecomp>
    DEPENDS rexruntime rexgpu-native rexgpu-xenos
    VERBATIM)
add_dependencies(bodycountrecomp bodycount_stage_runtime)

rexglue_add_launcher(bodycountrecomp ICON_RC src/bodycountrecomp.rc)

# SDL looks for this file (name set by settings/mapping.toml's
# hid_mappings_file) next to the exe at startup to fill in gamepads it
# doesn't already recognize. Sourced from
# https://github.com/mdqinc/SDL_GameControllerDB, see settings/README.md.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/settings/gamecontrollerdb.txt")
    add_custom_command(TARGET bodycountrecomp POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/settings/gamecontrollerdb.txt"
                "$<TARGET_FILE_DIR:bodycountrecomp>/gamecontrollerdb.txt"
        COMMENT "Copying gamecontrollerdb.txt next to bodycountrecomp.exe")
endif()
