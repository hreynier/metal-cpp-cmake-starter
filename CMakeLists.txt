cmake_minimum_required(VERSION 3.28.0)
project(MetalCPPCMakeStarter VERSION 1.0.0 LANGUAGES CXX)

# Generate compile_commands.json for IDE support
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Add CMake directory to module path

list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")

# =====
# CPM - C++ Package Management
# =====

include(cmake/CPM.cmake)

# =====
# External Dependencies
# =====

include(cmake/Dependencies.cmake)

# =====
# Metal Shader Compilation
# =====

include(cmake/MetalShaders.cmake)

# =====
# Metal Library
# =====
# Use the metal library we defined as a subdirectory

add_subdirectory(metal-cpp)

# =====
# Executable
# =====

add_executable(${PROJECT_NAME} src/main.cpp)

target_link_libraries(${PROJECT_NAME} PRIVATE
    METAL_CPP
    glfw
)

# =====
# Compile Shaders
# =====

add_metal_library_glob(shaders ${PROJECT_NAME} src/shaders)

# Add compiler warnings
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" OR CMAKE_CXX_COMPILER_ID MATCHES "GNU")
    target_compile_options(${PROJECT_NAME} PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
elseif(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE
        /W4
    )
endif()
