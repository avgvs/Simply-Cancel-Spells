cmake_minimum_required(VERSION 3.21)

project(SimplyCancelSpells VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# CommonLibSSE NG (git submodule in extern/): SE and AE, no VR, no tests
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_VR OFF CACHE BOOL "" FORCE)
add_subdirectory(extern/CommonLibSSE-NG)

add_library(SimplyCancelSpells SHARED src/main.cpp)
target_link_libraries(SimplyCancelSpells PRIVATE CommonLibSSE::CommonLibSSE)
target_compile_options(SimplyCancelSpells PRIVATE /utf-8 /W4 /permissive-)
