cmake_minimum_required(VERSION 3.18)
project(GimmickAudioTool VERSION 0.1.2 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
# MSVC ships <stdatomic.h> (src/core/frame_ring.h) behind this flag (VS 2022 17.5+).
if(CMAKE_C_COMPILER_ID STREQUAL "MSVC")
  add_compile_options(/experimental:c11atomics)
endif()

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(GAT_FETCH_PORTAUDIO
       "Always build PortAudio from source via FetchContent instead of using a system copy" OFF)
option(GAT_WERROR "Treat compiler warnings in src/ and tests/ as errors" OFF)
option(GAT_BUILD_TESTS "Build the tests (run with ctest)" ON)
option(GAT_LTO "Enable link-time optimization in release configurations" ON)
option(GAT_STATIC_CRT "Link the MSVC runtime statically (/MT); ignored otherwise" ON)
set(RNNOISE_MODEL_ARCHIVE "" CACHE FILEPATH
    "Pre-downloaded rnnoise_data-<hash>.tar.gz (skips the model download)")

if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW) # keep timestamps of fetched archives
endif()

# Set before any target exists so it reaches FetchContent'd GLFW; portaudio_static is patched below.
if(MSVC AND GAT_STATIC_CRT)
  if(DEFINED CMAKE_MSVC_RUNTIME_LIBRARY)
    message(STATUS "GAT_STATIC_CRT ignored: CMAKE_MSVC_RUNTIME_LIBRARY "
                   "is already set (${CMAKE_MSVC_RUNTIME_LIBRARY})")
  else()
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    message(STATUS "Linking the MSVC runtime statically (/MT)")
  endif()
endif()

if(GAT_LTO)
  include(CheckIPOSupported)
  check_ipo_supported(RESULT _ipo_supported OUTPUT _ipo_error)
  if(_ipo_supported)
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELWITHDEBINFO TRUE)
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_MINSIZEREL TRUE)
  else()
    message(STATUS "IPO/LTO not supported by this toolchain: ${_ipo_error}")
  endif()
endif()

find_library(MATH_LIBRARY m)

function(gat_warnings target)
  if(MSVC)
    target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS)
    # /utf-8: i18n tables and translated messages contain UTF-8 literals.
    target_compile_options(${target} PRIVATE /utf-8 /W3 $<$<BOOL:${GAT_WERROR}>:/WX>)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra $<$<BOOL:${GAT_WERROR}>:-Werror>)
  endif()
endfunction()

# RNNoise (git submodule, built from source)
set(RNNOISE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/rnnoise)
if(NOT EXISTS ${RNNOISE_DIR}/src/denoise.c)
  message(FATAL_ERROR "RNNoise submodule missing. Run: git submodule update --init --recursive")
endif()

# The trained weights are a separate tarball named by model_version.
if(EXISTS ${RNNOISE_DIR}/src/rnnoise_data.c AND EXISTS ${RNNOISE_DIR}/src/rnnoise_data.h)
  set(RNNOISE_MODEL_SRC_DIR ${RNNOISE_DIR}/src)
else()
  file(READ ${RNNOISE_DIR}/model_version RNNOISE_MODEL_HASH)
  string(STRIP "${RNNOISE_MODEL_HASH}" RNNOISE_MODEL_HASH)
  set(RNNOISE_MODEL_DIR ${CMAKE_CURRENT_BINARY_DIR}/rnnoise_model/${RNNOISE_MODEL_HASH})
  set(RNNOISE_MODEL_SRC_DIR ${RNNOISE_MODEL_DIR}/src)

  if(NOT EXISTS ${RNNOISE_MODEL_SRC_DIR}/rnnoise_data.c)
    if(RNNOISE_MODEL_ARCHIVE)
      set(_archive ${RNNOISE_MODEL_ARCHIVE})
    else()
      set(_archive ${CMAKE_CURRENT_BINARY_DIR}/rnnoise_data-${RNNOISE_MODEL_HASH}.tar.gz)
      set(_url https://media.xiph.org/rnnoise/models/rnnoise_data-${RNNOISE_MODEL_HASH}.tar.gz)
      message(STATUS "Downloading RNNoise model (~60 MB): ${_url}")
      file(DOWNLOAD ${_url} ${_archive}
           EXPECTED_HASH SHA256=${RNNOISE_MODEL_HASH}
           STATUS _status TLS_VERIFY ON)
      list(GET _status 0 _code)
      if(NOT _code EQUAL 0)
        file(REMOVE ${_archive})
        message(FATAL_ERROR "RNNoise model download failed: ${_status}\n"
                            "Download ${_url} manually and pass -DRNNOISE_MODEL_ARCHIVE=<path>.")
      endif()
    endif()
    file(SHA256 ${_archive} _actual_hash)
    if(NOT _actual_hash STREQUAL RNNOISE_MODEL_HASH)
      message(FATAL_ERROR "${_archive} has SHA-256 ${_actual_hash}, expected ${RNNOISE_MODEL_HASH}")
    endif()
    file(ARCHIVE_EXTRACT INPUT ${_archive} DESTINATION ${RNNOISE_MODEL_DIR}
         PATTERNS src/rnnoise_data.c src/rnnoise_data.h)
  endif()
endif()

add_library(rnnoise STATIC
  ${RNNOISE_DIR}/src/denoise.c
  ${RNNOISE_DIR}/src/rnn.c
  ${RNNOISE_DIR}/src/pitch.c
  ${RNNOISE_DIR}/src/kiss_fft.c
  ${RNNOISE_DIR}/src/celt_lpc.c
  ${RNNOISE_DIR}/src/nnet.c
  ${RNNOISE_DIR}/src/nnet_default.c
  ${RNNOISE_DIR}/src/parse_lpcnet_weights.c
  ${RNNOISE_DIR}/src/rnnoise_tables.c
  ${RNNOISE_MODEL_SRC_DIR}/rnnoise_data.c
)
target_include_directories(rnnoise
  PUBLIC ${RNNOISE_DIR}/include
  PRIVATE ${RNNOISE_DIR}/src ${RNNOISE_MODEL_SRC_DIR})
target_compile_definitions(rnnoise PRIVATE RNNOISE_BUILD)
if(MSVC)
  target_compile_definitions(rnnoise PRIVATE _CRT_SECURE_NO_WARNINGS)
  target_compile_options(rnnoise PRIVATE /wd4244 /wd4305)
endif()
if(MATH_LIBRARY)
  target_link_libraries(rnnoise PUBLIC ${MATH_LIBRARY})
endif()

# PortAudio: system package (vcpkg / Homebrew / apt) or FetchContent fallback
set(PORTAUDIO_TARGET "")
if(NOT GAT_FETCH_PORTAUDIO)
  find_package(portaudio CONFIG QUIET)
  if(TARGET portaudio_static)
    set(PORTAUDIO_TARGET portaudio_static)
  elseif(TARGET portaudio)
    set(PORTAUDIO_TARGET portaudio)
  elseif(TARGET PortAudio::PortAudio)
    set(PORTAUDIO_TARGET PortAudio::PortAudio)
  else()
    find_package(PkgConfig QUIET)
    if(PKG_CONFIG_FOUND)
      pkg_check_modules(PORTAUDIO QUIET IMPORTED_TARGET portaudio-2.0)
      if(PORTAUDIO_FOUND)
        set(PORTAUDIO_TARGET PkgConfig::PORTAUDIO)
      endif()
    endif()
  endif()
endif()

if(PORTAUDIO_TARGET)
  message(STATUS "Using system PortAudio (${PORTAUDIO_TARGET})")
else()
  message(STATUS "Building PortAudio from source via FetchContent")
  include(FetchContent)
  set(PA_BUILD_SHARED OFF CACHE BOOL "" FORCE)
  set(PA_BUILD_STATIC ON CACHE BOOL "" FORCE)
  set(PA_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
  # PortAudio v19.7.0 declares cmake_minimum_required(2.8); CMake >= 4 needs this.
  set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
  FetchContent_Declare(portaudio
    URL https://github.com/PortAudio/portaudio/archive/refs/tags/v19.7.0.tar.gz
    URL_HASH SHA256=5af29ba58bbdbb7bbcefaaecc77ec8fc413f0db6f4c4e286c40c3e1b83174fa0)
  FetchContent_MakeAvailable(portaudio)
  unset(CMAKE_POLICY_VERSION_MINIMUM)
  set(PORTAUDIO_TARGET portaudio_static)
  if(MSVC)
    # PortAudio's CMP0091 is OLD, so it ignores CMAKE_MSVC_RUNTIME_LIBRARY: set the flag directly.
    if(GAT_STATIC_CRT)
      target_compile_options(portaudio_static PRIVATE
        $<$<CONFIG:Debug>:/MTd> $<$<NOT:$<CONFIG:Debug>>:/MT>)
    else()
      target_compile_options(portaudio_static PRIVATE
        $<$<CONFIG:Debug>:/MDd> $<$<NOT:$<CONFIG:Debug>>:/MD>)
    endif()
  endif()
endif()

# Application
set(PLAYBACK_PIPELINE_SOURCES
  src/core/playback.c
  src/core/denoise.c
  src/core/framebuf.c
  src/core/frame_ring.c
  src/core/clock.c
)
set(I18N_SOURCES
  src/i18n/i18n.c
  src/i18n/i18n_en.c
  src/i18n/i18n_de.c
  src/i18n/i18n_fr.c
  src/i18n/i18n_es.c
  src/i18n/i18n_pt.c
)
set(SETTINGS_SOURCES
  src/util/settings.c
  src/util/settings_path.c
  src/util/file.c
  src/util/str.c
)
set(FILTER_SOURCES
  src/core/engine.c
  src/core/devices.c
  src/core/auto_output.c
  src/core/capture.c
  ${PLAYBACK_PIPELINE_SOURCES}
  ${I18N_SOURCES}
  ${SETTINGS_SOURCES}
)
if(WIN32)
  set(INSTANCE_SOURCES src/platform/instance_win32.c)
  set(UTIL_PLATFORM_SOURCES src/util/file_win32.c src/util/settings_path_win32.c)
else()
  set(INSTANCE_SOURCES src/platform/instance_posix.c)
  set(UTIL_PLATFORM_SOURCES src/util/file_posix.c src/util/settings_path_posix.c)
endif()
list(APPEND FILTER_SOURCES ${UTIL_PLATFORM_SOURCES})
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  list(APPEND FILTER_SOURCES src/core/vmic_linux.c src/core/vmic_pulse.c)
else()
  list(APPEND FILTER_SOURCES src/core/vmic_stub.c)
endif()
add_library(gat-core STATIC ${FILTER_SOURCES})
target_include_directories(gat-core PUBLIC src)
target_link_libraries(gat-core PUBLIC ${PORTAUDIO_TARGET} rnnoise)
if(MATH_LIBRARY)
  # clock.c llrint()
  target_link_libraries(gat-core PUBLIC ${MATH_LIBRARY})
endif()
if(WIN32)
  # SHGetKnownFolderPath + CoTaskMemFree in src/util/settings_path_win32.c
  target_link_libraries(gat-core PUBLIC shell32 ole32)
endif()
gat_warnings(gat-core)

# Windows exe resources: mkicon renders src/assets/icon.c into app.ico for app.rc.
if(WIN32)
  enable_language(RC)
  add_executable(mkicon src/assets/mkicon.c src/assets/icon.c)
  gat_warnings(mkicon)
  if(MATH_LIBRARY)
    target_link_libraries(mkicon PRIVATE ${MATH_LIBRARY})
  endif()
  set(APP_ICO ${CMAKE_CURRENT_BINARY_DIR}/app.ico)
  add_custom_command(OUTPUT ${APP_ICO}
    COMMAND mkicon ${APP_ICO}
    DEPENDS mkicon)
  set(RC_VERSION
      ${PROJECT_VERSION_MAJOR},${PROJECT_VERSION_MINOR},${PROJECT_VERSION_PATCH},0)
  configure_file(src/assets/app.rc.in ${CMAKE_CURRENT_BINARY_DIR}/app.rc @ONLY)
  set(APP_RESOURCES ${CMAKE_CURRENT_BINARY_DIR}/app.rc ${APP_ICO})
  set_source_files_properties(${APP_ICO} PROPERTIES GENERATED TRUE)
  set_source_files_properties(${CMAKE_CURRENT_BINARY_DIR}/app.rc
    PROPERTIES OBJECT_DEPENDS ${APP_ICO})
endif()

# GUI: src/app, src/assets + gat-core, on Nuklear + GLFW + OpenGL 2.
set(OpenGL_GL_PREFERENCE LEGACY) # libGL.so.1, also present without GLVND
find_package(OpenGL REQUIRED)
if(UNIX AND NOT APPLE)
  find_package(X11)
  if(NOT X11_FOUND OR NOT X11_Xrandr_INCLUDE_PATH OR NOT X11_Xinerama_INCLUDE_PATH
     OR NOT X11_Xkb_INCLUDE_PATH OR NOT X11_Xcursor_INCLUDE_PATH OR NOT X11_Xi_INCLUDE_PATH)
    message(FATAL_ERROR "GimmickAudioTool needs the X11 development files. Install them with\n"
                        "  sudo apt-get install xorg-dev libgl1-mesa-dev")
  endif()
endif()
if(APPLE)
  enable_language(OBJC) # GLFW's Cocoa backend is Objective-C
endif()

include(FetchContent)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE)
FetchContent_Declare(glfw
  URL https://github.com/glfw/glfw/archive/refs/tags/3.4.tar.gz
  URL_HASH SHA256=c038d34200234d071fae9345bc455e4a8f2f544ab60150765d7704e08f3dac01)
FetchContent_Declare(nuklear
  URL https://github.com/Immediate-Mode-UI/Nuklear/archive/bab18497df988c171fd0d82baad798e1e0e34259.tar.gz
  URL_HASH SHA256=d091dfc65a62645f18c604e2c5126c687511e9fa4d580b2b62f14852c63f5975)
FetchContent_MakeAvailable(glfw)
FetchContent_MakeAvailable(nuklear) # header-only, no CMakeLists.txt to add

# Nuklear and its backend, compiled once without the project warning flags.
add_library(gat-nk STATIC src/nuklear/nk_impl.c)
target_include_directories(gat-nk SYSTEM PUBLIC
  ${nuklear_SOURCE_DIR} ${nuklear_SOURCE_DIR}/demo/glfw_opengl2)
target_link_libraries(gat-nk PUBLIC glfw OpenGL::GL)
if(MSVC)
  target_compile_definitions(gat-nk PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
if(MATH_LIBRARY)
  target_link_libraries(gat-nk PUBLIC ${MATH_LIBRARY})
endif()
if(APPLE)
  target_compile_definitions(gat-nk PUBLIC GL_SILENCE_DEPRECATION)
endif()

# The GUI fonts are compiled in as C arrays by the mkfont host tool, so no font
# files are needed at runtime; it only re-runs when a TTF (or mkfont) changes.
add_executable(mkfont src/assets/mkfont.c)
gat_warnings(mkfont)
set(GUI_FONT_C "")
foreach(GUI_FONT_NAME Lexend-Regular-Latin Lexend-SemiBold-Latin dejavusans-icons)
  string(TOLOWER ${GUI_FONT_NAME} GUI_FONT_LOWER)
  string(REPLACE "-" "_" GUI_FONT_SYM ${GUI_FONT_LOWER})
  set(GUI_FONT_TTF ${CMAKE_CURRENT_SOURCE_DIR}/src/assets/fonts/${GUI_FONT_NAME}.ttf)
  set(GUI_FONT_ONE_C ${CMAKE_CURRENT_BINARY_DIR}/embedded_${GUI_FONT_SYM}.c)
  add_custom_command(OUTPUT ${GUI_FONT_ONE_C}
    COMMAND mkfont ${GUI_FONT_TTF} ${GUI_FONT_ONE_C} embedded_${GUI_FONT_SYM}_ttf
    DEPENDS mkfont ${GUI_FONT_TTF}
    COMMENT "Embedding ${GUI_FONT_TTF}")
  list(APPEND GUI_FONT_C ${GUI_FONT_ONE_C})
endforeach()

# Footer version: PROJECT_VERSION unless overridden at configure time (releases pass it via -D).
set(GAT_VERSION "" CACHE STRING "Version string (GUI footer and --version)")
if(NOT GAT_VERSION)
  set(GAT_VERSION "v${PROJECT_VERSION}")
endif()

add_executable(GimmickAudioTool
  src/main.c
  src/app/app.c src/app/app_window.c src/app/app_nuklear.c
  src/app/app_state.c src/app/app_devices.c src/app/app_tray.c src/app/app_draw.c
  src/app/theme/theme.c
  src/app/widgets/buttons.c src/app/widgets/filter_switch.c
  src/app/widgets/text.c src/app/widgets/cursor.c src/app/widgets/icons.c
  src/app/widgets/tooltip.c
  src/app/popups/popup.c src/app/popups/settings_popup.c
  src/app/panels/hero.c src/app/panels/feedback.c
  src/app/sections/header.c src/app/sections/device_rows.c src/app/sections/device_combo.c
  src/app/sections/filter_row.c src/app/sections/start_button.c
  src/app/sections/status_panel.c
  src/app/licenses/licenses.c src/app/licenses/licenses_files.c src/assets/icon.c src/platform/dock.c
  ${INSTANCE_SOURCES}
  ${GUI_FONT_C})
target_compile_definitions(GimmickAudioTool PRIVATE
  GAT_VERSION="${GAT_VERSION}")
target_link_libraries(GimmickAudioTool PRIVATE gat-core gat-nk glfw)
gat_warnings(GimmickAudioTool)
set_target_properties(GimmickAudioTool PROPERTIES WIN32_EXECUTABLE TRUE)
if(MSVC)
  target_link_options(GimmickAudioTool PRIVATE /ENTRY:mainCRTStartup)
endif()
if(WIN32)
  # shell32/ole32: links, tray, known folders; gdi32: tray bitmap; dwmapi: pinned shadow; advapi32: Run key
  target_link_libraries(GimmickAudioTool PRIVATE shell32 ole32 gdi32 dwmapi advapi32)
  target_sources(GimmickAudioTool PRIVATE
    src/platform/tray_win32.c src/platform/autostart_win32.c src/platform/os_win32.c
    src/platform/dock_win32.c ${APP_RESOURCES})
endif()
if(APPLE)
  target_sources(GimmickAudioTool PRIVATE
    src/platform/tray_macos.m src/platform/autostart_macos.c src/platform/os_macos.c
    src/platform/dock_macos.c)
  set_source_files_properties(src/platform/tray_macos.m PROPERTIES COMPILE_OPTIONS -fobjc-arc)
  target_link_libraries(GimmickAudioTool PRIVATE "-framework AppKit") # NSStatusItem
endif()
if(UNIX AND NOT APPLE)
  target_sources(GimmickAudioTool PRIVATE
    src/platform/tray_x11.c src/platform/autostart_linux.c src/platform/os_linux.c
    src/platform/dock_x11.c)
  target_link_libraries(GimmickAudioTool PRIVATE X11::X11) # XEmbed tray icon
endif()

# The Licenses popup reads LICENSE-<name>.txt next to the exe.
add_custom_command(TARGET GimmickAudioTool POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
          ${CMAKE_CURRENT_SOURCE_DIR}/LICENSE
          $<TARGET_FILE_DIR:GimmickAudioTool>/LICENSE-gimmick-audio-tool.txt)
file(GLOB GUI_LICENSE_FILES CONFIGURE_DEPENDS
  ${CMAKE_CURRENT_SOURCE_DIR}/third_party/licenses/LICENSE-*.txt)
foreach(GUI_LICENSE_FILE ${GUI_LICENSE_FILES})
  get_filename_component(GUI_LICENSE_NAME ${GUI_LICENSE_FILE} NAME)
  add_custom_command(TARGET GimmickAudioTool POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${GUI_LICENSE_FILE} $<TARGET_FILE_DIR:GimmickAudioTool>/${GUI_LICENSE_NAME})
endforeach()

# Tests (no audio devices needed)
if(GAT_BUILD_TESTS)
  enable_testing()

  # gat-<name>-test from SOURCES with -Isrc, warning flags and add_test().
  function(gat_add_test name)
    add_executable(gat-${name}-test ${ARGN})
    target_include_directories(gat-${name}-test PRIVATE src)
    gat_warnings(gat-${name}-test)
    add_test(NAME ${name} COMMAND gat-${name}-test)
  endfunction()

  gat_add_test(clock
    tests/clock_test.c
    src/core/clock.c
  )

  gat_add_test(frame
    tests/frame_test.c
  )

  gat_add_test(frame_ring
    tests/frame_ring_test.c
    src/core/frame_ring.c
  )
  if(NOT WIN32)
    # pthread stress test inside frame_ring_test.c
    find_package(Threads REQUIRED)
    target_link_libraries(gat-frame_ring-test PRIVATE Threads::Threads)
  endif()

  gat_add_test(framebuf
    tests/framebuf_test.c
    src/core/framebuf.c
    src/core/frame_ring.c
    src/core/denoise.c
  )
  target_link_libraries(gat-framebuf-test PRIVATE rnnoise)

  gat_add_test(pipeline
    tests/pipeline_test.c
    src/core/capture.c
    src/core/playback.c
    src/core/denoise.c
    src/core/framebuf.c
    src/core/frame_ring.c
    src/core/clock.c
  )
  target_link_libraries(gat-pipeline-test PRIVATE ${PORTAUDIO_TARGET} rnnoise)

  gat_add_test(pcm
    tests/pcm_test.c
    ${PLAYBACK_PIPELINE_SOURCES}
  )
  target_link_libraries(gat-pcm-test PRIVATE ${PORTAUDIO_TARGET} rnnoise)

  gat_add_test(i18n
    tests/i18n_test.c
    ${I18N_SOURCES}
  )

  gat_add_test(settings
    tests/settings_test.c
    ${SETTINGS_SOURCES}
    ${UTIL_PLATFORM_SOURCES}
  )
  if(WIN32)
    # SHGetKnownFolderPath + CoTaskMemFree in src/util/settings_path_win32.c
    target_link_libraries(gat-settings-test PRIVATE shell32 ole32)
  endif()

  gat_add_test(instance
    tests/instance_test.c
    ${INSTANCE_SOURCES}
  )
endif()

# Installs <target> and its runtime DLLs at the prefix root, the layout of the release archives.
function(gat_install target)
  install(TARGETS ${target} RUNTIME DESTINATION .)
  if(WIN32 AND NOT CMAKE_VERSION VERSION_LESS 3.21)
    install(FILES $<TARGET_RUNTIME_DLLS:${target}> DESTINATION .)
  endif()
endfunction()

gat_install(GimmickAudioTool)
