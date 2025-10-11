# ====
#  METAL SHADER COMPILATION
# =====
#
# This provides some functions for compiling (.metal) shaders into Metal Libraries (.metallib) via (.air)


IF(NOT APPLE)
    message(WARNING "Metal shaders can only be compiled on macOS")
    return()
ENDIF()

# Find xcrun
find_program(XCRUN_EXECUTABLE xcrun)
IF(NOT XCRUN_EXECUTABLE)
    message(FATAL_ERROR "xcrun not found. Make sure Xcode Command Line Tools are installed.")
    return()
ENDIF()


# ====
# Compile a single metal shader
# ====

function(compile_metal_shader SHADER_SOURCE SHADER_OUTPUT)
    get_filename_component(SHADER_NAME ${SHADER_SOURCE} NAME_WE)
    get_filename_component(SHADER_DIR ${SHADER_SOURCE} DIRECTORY)

    # .air file
    set(AIR_FILE ${CMAKE_CURRENT_BINARY_DIR}/${SHADER_NAME}.air)

    # Compile metal to air
    add_custom_command(
        OUTPUT ${AIR_FILE}
        COMMAND ${XCRUN_EXECUTABLE} -sdk macosx metal
            -c ${SHADER_SOURCE}
            -o ${AIR_FILE}
            -I${SHADER_DIR}
        DEPENDS ${SHADER_SOURCE}
        COMMENT "Compiling Metal shader: ${SHADER_NAME}.metal -> ${SHADER_NAME}.air"
        VERBATIM
    )

    # Link .air to .metallib
    add_custom_command(
        OUTPUT ${SHADER_OUTPUT}
        COMMAND ${XCRUN_EXECUTABLE} -sdk macosk metal
            ${AIR_FILE}
            -o ${SHADER_OUTPUT}
        DEPENDS ${AIR_FILE}
        COMMENT "Creating Metal library: ${SHADER_NAME}.metallib"
        VERBATIM
    )
endfunction()

# ====
# Add multiple shaders to a single library
# ====

function(add_metal_library LIBRARY_NAME EXECUTABLE_TARGET)
    set(METAL_SOURCES ${ARGN})

    if(NOT METAL_SOURCES)
        message(FATAL_ERROR "add_metal_library: No shader sources provided")
    endif()

    set(AIR_FILES "")
    set(METALLIB_FILE ${CMAKE_CURRENT_BINARY_DIR}/${LIBRARY_NAME}.metallib)

    # Compile each .metal file to .air
    foreach(METAL_SOURCE ${METAL_SOURCES})
        # Handle both absolute and relative paths
        if(NOT IS_ABSOLUTE ${METAL_SOURCE})
            set(METAL_SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/${METAL_SOURCE})
        endif()

        if(NOT EXISTS ${METAL_SOURCE})
            message(FATAL_ERROR "Metal shader source not found: ${METAL_SOURCE}")
        endif()

        get_filename_component(SHADER_NAME ${METAL_SOURCE} NAME_WE)
        get_filename_component(SHADER_DIR ${METAL_SOURCE} DIRECTORY)
        set(AIR_FILE ${CMAKE_CURRENT_BINARY_DIR}/${SHADER_NAME}.air)

        add_custom_command(
            OUTPUT ${AIR_FILE}
            COMMAND ${XCRUN_EXECUTABLE} -sdk macosx metal
                -c ${METAL_SOURCE}
                -o ${AIR_FILE}
                -I${SHADER_DIR}
            DEPENDS ${METAL_SOURCE}
            COMMENT "Compiling Metal shader: ${SHADER_NAME}.metal"
            VERBATIM
        )

        list(APPEND AIR_FILES ${AIR_FILE})
    endforeach()

    # Combine all .air files into a single .metallib
    add_custom_command(
        OUTPUT ${METALLIB_FILE}
        COMMAND ${XCRUN_EXECUTABLE} -sdk macosx metallib
            ${AIR_FILES}
            -o ${METALLIB_FILE}
        DEPENDS ${AIR_FILES}
        COMMENT "Linking Metal library: ${LIBRARY_NAME}.metallib"
        VERBATIM
    )

    # Create a custom target for the metal library
    add_custom_target(${LIBRARY_NAME}_shaders ALL
        DEPENDS ${METALLIB_FILE}
    )

    # Copy metallib to the executable's output directory
    add_custom_command(
        TARGET ${LIBRARY_NAME}_shaders POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy
            ${METALLIB_FILE}
            $<TARGET_FILE_DIR:${EXECUTABLE_TARGET}>/${LIBRARY_NAME}.metallib
        COMMENT "Copying ${LIBRARY_NAME}.metallib to executable directory"
        VERBATIM
    )

    # Make the executable depend on the shaders
    add_dependencies(${EXECUTABLE_TARGET} ${LIBRARY_NAME}_shaders)

    # Set a property so the executable knows where to find the metallib
    set_target_properties(${EXECUTABLE_TARGET} PROPERTIES
        METAL_LIBRARY_NAME ${LIBRARY_NAME}.metallib
    )
endfunction()

# =====
# add_metal_library_glob
# =====
# Automatically finds and compiles all .metal files in a directory
#
# Usage:
#   add_metal_library_glob(<library_name> <executable_target> <shader_directory>)
#
# Arguments:
#   library_name      - Name for the output library (without .metallib extension)
#   executable_target - The executable target that needs this shader library
#   shader_directory  - Directory to search for .metal files (relative or absolute)
#
# Example:
#   add_metal_library_glob(shaders MyApp shaders)
#   add_metal_library_glob(shaders MyApp ${CMAKE_SOURCE_DIR}/shaders)
#
# Note: This will find all .metal files in the directory (non-recursive by default)
#       If you need recursive search, use GLOB_RECURSE instead of GLOB
#
function(add_metal_library_glob LIBRARY_NAME EXECUTABLE_TARGET SHADER_DIRECTORY)
    # Handle relative paths
    if(NOT IS_ABSOLUTE ${SHADER_DIRECTORY})
        set(SHADER_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/${SHADER_DIRECTORY})
    endif()

    if(NOT EXISTS ${SHADER_DIRECTORY})
        message(FATAL_ERROR "Shader directory not found: ${SHADER_DIRECTORY}")
    endif()

    # Find all .metal files in the directory
    file(GLOB_RECURSE METAL_SOURCES "${SHADER_DIRECTORY}/*.metal")

    # Optional: Use GLOB_RECURSE to search subdirectories too
    # file(GLOB_RECURSE METAL_SOURCES "${SHADER_DIRECTORY}/*.metal")

    if(NOT METAL_SOURCES)
        message(WARNING "No .metal files found in ${SHADER_DIRECTORY}")
        return()
    endif()

    # Print found shaders
    list(LENGTH METAL_SOURCES SHADER_COUNT)
    message(STATUS "Found ${SHADER_COUNT} Metal shader(s) in ${SHADER_DIRECTORY}:")
    foreach(SHADER ${METAL_SOURCES})
        get_filename_component(SHADER_NAME ${SHADER} NAME)
        message(STATUS "  - ${SHADER_NAME}")
    endforeach()

    # Use the existing add_metal_library function
    add_metal_library(${LIBRARY_NAME} ${EXECUTABLE_TARGET} ${METAL_SOURCES})
endfunction()
