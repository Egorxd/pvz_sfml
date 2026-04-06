cmake_minimum_required(VERSION 3.16)
project(PvzCourseworkSFML LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SFML 2.5 COMPONENTS graphics window system audio REQUIRED)

add_executable(pvz_sfml
    src/main.cpp
    src/Game.cpp
)

target_include_directories(pvz_sfml PRIVATE src)
target_link_libraries(pvz_sfml PRIVATE sfml-graphics sfml-window sfml-system sfml-audio)

if (WIN32)
    add_custom_command(TARGET pvz_sfml POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:pvz_sfml>/assets)
else()
    add_custom_command(TARGET pvz_sfml POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:pvz_sfml>/assets)
endif()
