cmake_minimum_required(VERSION 3.25)
project(Captura LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(cmake/Hardening.cmake)

# The release workflow passes the version (-DCAPTURA_VERSION=1.2.3); local builds are 0.0.0.
set(CAPTURA_VERSION "0.0.0" CACHE STRING "Version stamped into Captura.exe")

if(NOT CAPTURA_VERSION MATCHES "^([0-9]+)\\.([0-9]+)\\.([0-9]+)$")
    message(FATAL_ERROR "CAPTURA_VERSION must look like 1.2.3, got '${CAPTURA_VERSION}'")
endif()

set(CAPTURA_VERSION_MAJOR ${CMAKE_MATCH_1})
set(CAPTURA_VERSION_MINOR ${CMAKE_MATCH_2})
set(CAPTURA_VERSION_PATCH ${CMAKE_MATCH_3})
configure_file(res/Version.h.in ${CMAKE_CURRENT_BINARY_DIR}/generated/Version.h @ONLY)

# Everything except the entry point lives in a library, so the tests can link the same code.
add_library(CapturaCore STATIC
    src/Animation.cpp
    src/App.cpp
    src/AppIcon.cpp
    src/Clipboard.cpp
    src/GpuContext.cpp
    src/Hotkey.cpp
    src/Image.cpp
    src/ImageFile.cpp
    src/Paths.cpp
    src/PopupMotion.cpp
    src/PreviewPopup.cpp
    src/PrintScreenHook.cpp
    src/SaveQueue.cpp
    src/ScreenCapture.cpp
    src/SelectionOverlay.cpp
    src/Settings.cpp
    src/SettingsDialog.cpp
    src/ShortcutConflicts.cpp
    src/Startup.cpp
    src/Surfaces.cpp
    src/TrayIcon.cpp
    src/Window.cpp
)

target_include_directories(CapturaCore PUBLIC src res)

target_compile_definitions(CapturaCore PUBLIC
    UNICODE
    _UNICODE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    _WIN32_WINNT=0x0A00
)

target_link_libraries(CapturaCore PUBLIC
    comctl32
    d2d1
    d3d11
    dcomp
    dwmapi
    dwrite
    dxguid
    ole32
    shcore
    shell32
    shlwapi
    windowscodecs
)

add_executable(Captura WIN32
    src/main.cpp
    res/Captura.rc
    res/Captura.manifest
)

target_include_directories(Captura PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/generated)
target_link_libraries(Captura PRIVATE CapturaCore)

foreach(target CapturaCore Captura)
    apply_project_rules(${target})
    target_compile_options(${target} PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:/EHsc>
        $<$<AND:$<COMPILE_LANGUAGE:CXX>,$<CONFIG:Release>>:/O2 /GL /Gy>
    )
endforeach()

target_link_options(Captura PRIVATE
    $<$<CONFIG:Release>:/LTCG /OPT:REF /OPT:ICF>
)

enable_testing()

add_executable(CapturaTests
    tests/main.cpp
    tests/TestContext.cpp
    tests/AnimationTests.cpp
    tests/HotkeyTests.cpp
    tests/PopupMotionTests.cpp
    tests/ScreenCaptureTests.cpp
)

target_link_libraries(CapturaTests PRIVATE CapturaCore)
apply_project_rules(CapturaTests)
target_compile_options(CapturaTests PRIVATE /EHsc)
add_test(NAME CapturaTests COMMAND CapturaTests)
