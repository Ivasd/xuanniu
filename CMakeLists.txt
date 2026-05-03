cmake_minimum_required(VERSION 3.10)

project(dm_Linux_Drive LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find nlohmann_json (header-only JSON library)
find_package(nlohmann_json QUIET)

# Plotter - UDP JSON plotter utility library
add_library(plotter STATIC
    tools/plotter.cpp
)
target_include_directories(plotter PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/tools
)
if(nlohmann_json_FOUND)
    target_link_libraries(plotter PUBLIC nlohmann_json::nlohmann_json)
endif()

# test_damiao - DM motor control executable
add_executable(test_damiao
    src/test_damiao.cpp
)
target_include_directories(test_damiao PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(test_damiao PRIVATE plotter)
if(nlohmann_json_FOUND)
    target_link_libraries(test_damiao PRIVATE nlohmann_json::nlohmann_json)
endif()
