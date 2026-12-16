cmake_minimum_required(VERSION 3.20)
project(sand-lab LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Bake C++ runtime inside the .exe so no extra DLLs are needed
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_executable(sand-lab WIN32
        src/main.cpp
        src/sim/World.cpp
        src/platform_win/Dx11Window.cpp
)

target_include_directories(sand-lab PRIVATE src)

target_link_libraries(sand-lab PRIVATE
        d3d11
        dxgi
        d3dcompiler
        user32
        gdi32
        winmm
)
