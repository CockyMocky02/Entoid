cmake_minimum_required(VERSION 3.28)

project(ECS LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Disable C++ module dependency scanning
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

include(FetchContent)

FetchContent_Declare(SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.1.0
    GIT_SHALLOW ON
)

FetchContent_MakeAvailable(SFML)

# Executable
add_executable(ECS
    src/main.cpp
    src/ecs.cpp
    src/util.cpp
)

# Header files
target_include_directories(ECS PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Link SFML to executable
target_link_libraries(ECS PRIVATE SFML::Graphics)
