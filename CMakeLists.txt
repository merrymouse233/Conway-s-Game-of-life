cmake_minimum_required(VERSION 3.22)
project(ConwayLife LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(BUILD_SHARED_LIBS OFF)
set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)

include(FetchContent)
FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.0.0
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(SFML)

add_executable(ConwayLife WIN32 main.cpp engine.cpp parser.cpp ui.cpp)
target_link_libraries(ConwayLife PRIVATE SFML::Graphics SFML::Window SFML::System)

if(WIN32)
    target_compile_definitions(ConwayLife PRIVATE NOMINMAX)
    target_link_libraries(ConwayLife PRIVATE SFML::Main comdlg32)
endif()

if(MSVC)
    target_compile_options(ConwayLife PRIVATE /O2 /utf-8)
endif()
