cmake_minimum_required(VERSION 3.16)
project(xmas_demo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(COMMON_SOURCES
    src/main.cpp
    src/common/geometry.cpp
    src/common/font.cpp
    src/common/chiptune.cpp
    src/common/scene.cpp
)

if(WIN32)
    message(STATUS "Configuring Windows DirectX 12 build")
    add_executable(xmas_demo
        ${COMMON_SOURCES}
        src/platform/window_win32.cpp
        src/platform/audio_win32.cpp
        src/renderer/dx12_renderer.cpp
    )
    target_compile_definitions(xmas_demo PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
    target_link_libraries(xmas_demo PRIVATE
        d3d12
        dxgi
        d3dcompiler
        winmm
        user32
        gdi32
    )
    if(MSVC)
        # Static C++ runtime (/MT) so the Release .exe needs no VC++ Redistributable on any Windows PC
        set_property(TARGET xmas_demo PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
        target_compile_options(xmas_demo PRIVATE /W4 /O2 /utf-8)
    else()
        target_compile_options(xmas_demo PRIVATE -Wall -Wextra -Wno-missing-field-initializers -O2)
    endif()
else()
    message(STATUS "Configuring Linux Vulkan build")
    find_package(Vulkan REQUIRED)
    find_package(X11 REQUIRED)
    find_package(Threads REQUIRED)

    add_executable(xmas_demo
        ${COMMON_SOURCES}
        src/platform/window_linux.cpp
        src/platform/audio_linux.cpp
        src/renderer/vulkan_renderer.cpp
    )
    target_include_directories(xmas_demo PRIVATE ${Vulkan_INCLUDE_DIRS} ${X11_INCLUDE_DIR})
    target_link_libraries(xmas_demo PRIVATE
        ${Vulkan_LIBRARIES}
        ${X11_LIBRARIES}
        Threads::Threads
        ${CMAKE_DL_LIBS}
    )
    target_compile_options(xmas_demo PRIVATE -Wall -Wextra -Wno-missing-field-initializers -O2)
endif()

target_include_directories(xmas_demo PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
