cmake_minimum_required(VERSION 3.20)
project(StarASIA VERSION 1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# x64 only
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Only x64 builds are supported")
endif()

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# ============ MinHook Library ============
add_library(minhook STATIC
    external/minhook-src/src/buffer.c
    external/minhook-src/src/hook.c
    external/minhook-src/src/trampoline.c
    external/minhook-src/src/hde/hde32.c
    external/minhook-src/src/hde/hde64.c
)

target_include_directories(minhook PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/external/minhook-src/include
)

set_target_properties(minhook PROPERTIES
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
)

# ============ ImGui Library ============
add_library(imgui STATIC
    external/imgui-src/imgui.cpp
    external/imgui-src/imgui_draw.cpp
    external/imgui-src/imgui_tables.cpp
    external/imgui-src/imgui_widgets.cpp
    external/imgui-src/backends/imgui_impl_dx11.cpp
    external/imgui-src/backends/imgui_impl_win32.cpp
)

target_include_directories(imgui PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/external/imgui-src
    ${CMAKE_CURRENT_SOURCE_DIR}/external/imgui-src/backends
)

target_link_libraries(imgui PUBLIC d3d11 dxgi)

set_target_properties(imgui PROPERTIES
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
)

# ============ Main DLL ============
add_library(StarASIA SHARED
    src/dllmain.cpp
    src/core/hooks.cpp
    src/features/movement.cpp
    src/features/combat.cpp
    src/features/stamina.cpp
    src/features/skills.cpp
    src/features/hitbox.cpp
    src/features/autocollect.cpp
    src/features/autofishing.cpp
    src/gui/hotkeys.cpp
    src/gui/dx11_hook.cpp
    src/gui/menu.cpp
    src/gui/esp.cpp
)

target_include_directories(StarASIA PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/external/minhook-src/include
    ${CMAKE_CURRENT_SOURCE_DIR}/external/imgui-src
    ${CMAKE_CURRENT_SOURCE_DIR}/external/imgui-src/backends
)

target_link_libraries(StarASIA PRIVATE minhook imgui d3d11 dxgi)

# Static runtime for standalone DLL
set_target_properties(StarASIA PROPERTIES
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
)

# ============ Injector ============
add_executable(Injector
    injector/main.cpp
    injector/Injector.manifest
)

set_target_properties(Injector PROPERTIES
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
    LINK_FLAGS "/MANIFESTUAC:\"level='requireAdministrator' uiAccess='false'\""
)
