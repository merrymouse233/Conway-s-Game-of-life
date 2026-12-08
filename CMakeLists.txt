cmake_minimum_required(VERSION 3.22)
project(ConwayLife LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(BUILD_SHARED_LIBS OFF)

include(FetchContent)
FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.0.0
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(SFML)

set(APP_SOURCES main.cpp engine.cpp parser.cpp ui.cpp)
if(WIN32 AND EXISTS "${CMAKE_SOURCE_DIR}/app.rc")
    list(APPEND APP_SOURCES app.rc)
endif()

add_executable(ConwayLife WIN32 ${APP_SOURCES})
target_link_libraries(ConwayLife PRIVATE SFML::Graphics SFML::Window SFML::System)
if(WIN32)
    target_link_libraries(ConwayLife PRIVATE SFML::Main)
endif()

if(MSVC)
    target_compile_options(ConwayLife PRIVATE /O2 /utf-8)
endif()
