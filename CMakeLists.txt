cmake_minimum_required(VERSION 3.22)

# The build tool and `--version` read the same file, so the version cannot
# drift between the app and the friendly front end.
file(READ "${CMAKE_CURRENT_LIST_DIR}/manifest.json" TP_MANIFEST)
string(JSON TP_VERSION GET "${TP_MANIFEST}" version)
project(Teleprompter_Vk VERSION ${TP_VERSION} LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(TP_BUILD_GUI "Build the Vulkan/Wayland teleprompter window" ON)


# ---------------------------------------------------------------------------
# The portable core (script parser, timeline, recents, recorder, settings): no Vulkan, no Wayland.
# ---------------------------------------------------------------------------
add_library(teleprompter_core STATIC
    src/script.cc
    src/recents.cc
    src/recorder.cc
    src/settings.cc)

target_include_directories(teleprompter_core PUBLIC include)
target_compile_features(teleprompter_core PUBLIC cxx_std_17)
# The sample script is a developer convenience and lives in test_Teleprompter, not here. A
# consumer that wants it loaded by default passes -DTP_SAMPLE_PATH=<file>; otherwise none is.
if(TP_SAMPLE_PATH)
    target_compile_definitions(teleprompter_core PUBLIC TP_SAMPLE_PATH="${TP_SAMPLE_PATH}")
endif()
target_link_libraries(teleprompter_core PUBLIC pthread)

if(MSVC)
    target_compile_options(teleprompter_core PRIVATE /W3 /utf-8)
else()
    target_compile_options(teleprompter_core PRIVATE -Wall -Wextra)
endif()

# ---------------------------------------------------------------------------
# First-party framework: vk_canvas (canvas, text, UI, app_shell, Wayland) and the font engine,
# both SHARED checkouts next to this app.
# ---------------------------------------------------------------------------
# Shared first-party libraries (T30): ONE checkout of each, next to the apps, never a per-app copy.
# Override with -DVK_CANVAS_DIR=... -DFONT_ENGINE_DIR=... -DVKC_DIR=...
get_filename_component(MINERVARR_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(VK_CANVAS_DIR   "${MINERVARR_ROOT}/src_VkCanvasLbLaw"    CACHE PATH "src_VkCanvasLbLaw checkout (sibling)")
set(FONT_ENGINE_DIR "${MINERVARR_ROOT}/src_VulkanFontEngine" CACHE PATH "src_VulkanFontEngine checkout (sibling)")
set(VKC_DIR         "${MINERVARR_ROOT}/src_VkCompute"        CACHE PATH "src_VkCompute checkout (sibling, optional)")
set(APP_SHELL_DIR   "${VK_CANVAS_DIR}/app_shell"
    CACHE PATH "app_shell source root (inside the consolidated Vk_Canvas repo)")

# A core-only build (TP_BUILD_GUI=OFF) must not need the sibling engines, the
# Vulkan loader, Wayland or slangc: it exists so `core` and its tests can be
# built on a machine that has none of them.
if(TP_BUILD_GUI)
    if(WIN32 OR ANDROID)
        message(FATAL_ERROR "The first teleprompter slice is Linux/Wayland.")
    endif()

    # What this application tells its shell.
    set(APP_SHELL_STATE_HOME ".local/state/teleprompter" CACHE STRING "" FORCE)
    set(APP_SHELL_APP_NAME "teleprompter" CACHE STRING "" FORCE)
    set(APP_SHELL_WIN_CLASS "TeleprompterMain" CACHE STRING "" FORCE)
    set(APP_SHELL_WINDOW_TITLE "Teleprompter" CACHE STRING "" FORCE)
    set(APP_SHELL_APP_ID "io.github.nerio.Teleprompter" CACHE STRING "" FORCE)

    add_subdirectory("${VK_CANVAS_DIR}/core" "${CMAKE_BINARY_DIR}/vk_canvas_build")

    # app_shell lives inside the consolidated Vk_Canvas repo and no longer
    # includes a generated legibility header; the prompter derives its own
    # monitor-height scale, so there is nothing to generate here.
    add_subdirectory("${APP_SHELL_DIR}" "${CMAKE_BINARY_DIR}/app_shell_build")

    add_subdirectory("${VK_CANVAS_DIR}/platform/linux" "${CMAKE_BINARY_DIR}/vk_canvas_linux_build")

    include("${VK_CANVAS_DIR}/cmake/VceShaders.cmake")
    if(NOT EXISTS "${VCE_SLANGC}")
        find_program(TP_SLANGC slangc)
        if(TP_SLANGC)
            set(VCE_SLANGC "${TP_SLANGC}" CACHE FILEPATH "Slang compiler" FORCE)
        else()
            message(FATAL_ERROR "slangc not found; install the Vulkan SDK or set -DVCE_SLANGC")
        endif()
    endif()

    # The font engine owns only the text passes (text_*, glyph_*); the canvas
    # passes (composite, tiling, coverage, overlay, image, shape) are vk_canvas's.
    vce_compile_slang(compile_font_shaders
        "${CMAKE_BINARY_DIR}/assets/shaders"
        "${FONT_ENGINE_DIR}/shaders_src"
        text_vert text_frag glyph_area glyph_resolve)
    # Compute entry points need the explicit stage.
    vce_compile_slang_stage(compile_font_compute_shaders
        "${CMAKE_BINARY_DIR}/assets/shaders"
        "${VK_CANVAS_DIR}/shaders_src"
        compute tiling coverage)

    vce_compile_slang(compile_canvas_shaders
        "${CMAKE_BINARY_DIR}/assets/shaders"
        "${VK_CANVAS_DIR}/shaders_src"
        composite_vert composite_frag
        overlay_vert overlay_frag image_vert image_frag shape_vert shape_frag)

    add_subdirectory(gui)
endif()
