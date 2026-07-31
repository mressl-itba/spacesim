cmake_minimum_required(VERSION 3.24)
project(spacesim)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Default to an optimized build. Without this, single-config generators
# (Makefiles, Ninja) build with no optimization at all, which makes any
# performance measurement meaningless. Override with -DCMAKE_BUILD_TYPE=Debug
# while debugging, or use the CMake Tools variant selector in Visual Studio Code.
get_property(IS_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT IS_MULTI_CONFIG AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS
        Debug Release RelWithDebInfo MinSizeRel)
endif()

include(FetchContent)

FetchContent_Declare(
    raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/6.0.tar.gz
)

FetchContent_MakeAvailable(raylib)

add_executable(sim_visualizer
    src/sim_visualizer.cpp
    src/physics/solver.cpp
    src/physics/mission.cpp
    src/renderer/body.cpp
    src/renderer/camera.cpp
    src/renderer/grid.cpp
    src/renderer/hud.cpp
    src/renderer/renderer.cpp
    src/renderer/skysphere.cpp
)

target_link_libraries(sim_visualizer PRIVATE raylib)

add_executable(sim_headless
    src/sim_headless.cpp
    src/physics/solver.cpp
    src/physics/mission.cpp
)

# The simulators open the ephemerides, textures and shaders through paths
# relative to the working directory. Mirror the resources next to each
# executable so the programs run correctly from the build directory (which is
# what Visual Studio Code and most IDEs do by default), and point the Visual
# Studio debugger at the source tree so it works there too.
foreach(target sim_visualizer sim_headless)
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/resources"
            "$<TARGET_FILE_DIR:${target}>/resources"
        COMMENT "Copying resources next to ${target}"
    )

    set_target_properties(${target} PROPERTIES
        VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    )
endforeach()
