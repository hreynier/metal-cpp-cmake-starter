cmake_minimum_required(VERSION 3.28.0)

# Create library definition for metal cpp bindings with extensions bundled
add_library(METAL_CPP
        ${CMAKE_CURRENT_SOURCE_DIR}/definition.cpp
)

# Metal cpp headers
target_include_directories(METAL_CPP PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/metal-cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/metal-cpp-extensions"
)

# Metal cpp library (linker)
target_link_libraries(METAL_CPP
        "-framework Metal"              # Core Metal API
        "-framework MetalKit"           # MTKView helpers
        "-framework AppKit"             # Windows, views (MacOS)
        "-framework Foundation"         # NS Types, Strings, etc.
        "-framework QuartzCore"         # CAMetalLayer
        # "-framework MetalFX"          # Upscaling / Optimisation (typically not needed)
)
