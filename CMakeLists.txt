cmake_minimum_required(VERSION 3.16)
project(Insider LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")

include(FetchContent)

# --- 1. Fetch Raylib ---
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
)
FetchContent_MakeAvailable(raylib)

# --- 2. Fetch JoltPhysics ---
set(USE_STATIC_MSVC_RUNTIME_LIBRARY OFF CACHE BOOL "" FORCE)
set(BUILD_SAMPLE_APP OFF CACHE BOOL "" FORCE)
set(BUILD_UNIT_TESTS OFF CACHE BOOL "" FORCE)
set(BUILD_VIEWER OFF CACHE BOOL "" FORCE)
set(TARGET_SAMPLES OFF CACHE BOOL "" FORCE)
set(TARGET_UNIT_TESTS OFF CACHE BOOL "" FORCE)
set(TARGET_VIEWER OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    JoltPhysics
    GIT_REPOSITORY https://github.com/jrouwe/JoltPhysics.git
    GIT_TAG master
    SOURCE_SUBDIR Build
)
FetchContent_MakeAvailable(JoltPhysics)

# --- 3. Engine Library ---
add_library(insider_engine STATIC
    owce/engine.cpp
    owce/world_pool.cpp
    owce/physics.cpp
    owce/physics_shapes.cpp
    owce/visibles.cpp
)
target_include_directories(insider_engine PUBLIC owce)
target_link_libraries(insider_engine PUBLIC raylib Jolt)

# --- 4. Executable ---
add_executable(insider
    main.cpp
    game/game.cpp
    game/player.cpp
    game/vehicle.cpp    
)
target_include_directories(insider PRIVATE game)
target_link_libraries(insider PRIVATE insider_engine)

add_custom_command(TARGET insider POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:insider>/Assets/JACKROURKE/Animations"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/Assets/JACKROURKE/Animations/rourke.glb"
        "$<TARGET_FILE_DIR:insider>/Assets/JACKROURKE/Animations/rourke.glb"
)
set_property(TARGET insider PROPERTY VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:insider>")