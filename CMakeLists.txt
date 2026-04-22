cmake_minimum_required(VERSION 3.20)
project(STUPAEngine VERSION 1.0.0 LANGUAGES C CXX)

# =============================================================================
# Global Settings
# =============================================================================
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Output binaries to windows_build/ or linux_build/ depending on platform
if(WIN32)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/windows_build)
else()
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/linux_build)
endif()

# Per-config subdirectory (Release/Debug) — flatten it so output lands directly
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG   ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})

# =============================================================================
# Options
# =============================================================================
option(STUPA_BUILD_EDITOR "Build the editor (main.exe / main)" ON)
option(STUPA_BUILD_GAME   "Build the game  (game.exe  / game)"  OFF)
option(STUPA_GAME_SCENE   "Path to the game scene JSON (game build only)"
       "${CMAKE_SOURCE_DIR}/../Scenes/game.json")

# =============================================================================
# External paths
# =============================================================================
set(EXT ${CMAKE_SOURCE_DIR}/External)

# --- GLFW -------------------------------------------------------------------
find_library(GLFW_LIB
    NAMES glfw3dll glfw3 glfw
    PATHS ${CMAKE_SOURCE_DIR}/lib
    NO_DEFAULT_PATH
)
if(NOT GLFW_LIB)
    message(FATAL_ERROR "glfw3 library not found in ${CMAKE_SOURCE_DIR}/lib")
endif()

# --- Assimp -----------------------------------------------------------------
find_library(ASSIMP_LIB
    NAMES assimp
    PATHS ${EXT}/assimp/lib
    NO_DEFAULT_PATH
)
if(NOT ASSIMP_LIB)
    message(FATAL_ERROR "assimp library not found in ${EXT}/assimp/lib")
endif()

# --- Bullet3 ----------------------------------------------------------------
set(BULLET_LIB_DIR ${EXT}/bullet3-3.25/build3/lib)

find_library(BULLET_LINEAR_MATH   NAMES LinearMath        PATHS ${BULLET_LIB_DIR} NO_DEFAULT_PATH)
find_library(BULLET_COMMON        NAMES Bullet3Common      PATHS ${BULLET_LIB_DIR} NO_DEFAULT_PATH)
find_library(BULLET_COLLISION     NAMES BulletCollision    PATHS ${BULLET_LIB_DIR} NO_DEFAULT_PATH)
find_library(BULLET_DYNAMICS      NAMES BulletDynamics     PATHS ${BULLET_LIB_DIR} NO_DEFAULT_PATH)

foreach(blib BULLET_LINEAR_MATH BULLET_COMMON BULLET_COLLISION BULLET_DYNAMICS)
    if(NOT ${blib})
        message(FATAL_ERROR "${blib} not found in ${BULLET_LIB_DIR}")
    endif()
endforeach()

# --- OpenSSL ----------------------------------------------------------------
find_library(SSL_LIB    NAMES ssl    PATHS ${EXT}/ssl/lib NO_DEFAULT_PATH)
find_library(CRYPTO_LIB NAMES crypto PATHS ${EXT}/ssl/lib NO_DEFAULT_PATH)

if(NOT SSL_LIB OR NOT CRYPTO_LIB)
    message(FATAL_ERROR "OpenSSL (ssl / crypto) not found in ${EXT}/ssl/lib")
endif()

# --- OpenGL (system) --------------------------------------------------------
find_package(OpenGL REQUIRED)

# =============================================================================
# Common include directories
# =============================================================================
set(STUPA_INCLUDES
    ${CMAKE_SOURCE_DIR}/include
    ${EXT}
    ${EXT}/gusmo
    ${EXT}/imgui
    ${EXT}/imgui/backends
    ${EXT}/entt/src
    ${EXT}/assimp/include
    ${EXT}/json/include
    ${EXT}/bullet3-3.25/src
    ${EXT}/ssl/include
    ${CMAKE_SOURCE_DIR}/scripts
    ${CMAKE_SOURCE_DIR}/src
)

# =============================================================================
# Common source files (shared between editor and game)
# =============================================================================
set(ENGINE_SOURCES
    # Engine core
    ${CMAKE_SOURCE_DIR}/src/Engine/renderer.cpp
    ${CMAKE_SOURCE_DIR}/src/Shaders/shaders.cpp
    ${CMAKE_SOURCE_DIR}/src/Engine/camera.cpp
    ${CMAKE_SOURCE_DIR}/src/Engine/DebugOverlay.cpp
    ${CMAKE_SOURCE_DIR}/src/UI/imguiManager.cpp
    ${CMAKE_SOURCE_DIR}/src/Engine/inputManager.cpp
    ${CMAKE_SOURCE_DIR}/src/UI/scenemanager.cpp
    ${CMAKE_SOURCE_DIR}/src/Engine/resources.cpp
    ${CMAKE_SOURCE_DIR}/src/Engine/modelloader.cpp
    ${CMAKE_SOURCE_DIR}/src/Engine/sceneserializer.cpp
    ${CMAKE_SOURCE_DIR}/src/Physics/bulletPhysics.cpp
    ${CMAKE_SOURCE_DIR}/src/Engine/components.cpp
    ${CMAKE_SOURCE_DIR}/src/Engine/logger.cpp
    ${CMAKE_SOURCE_DIR}/src/UI/guizmoManager.cpp

    # Lighting
    ${CMAKE_SOURCE_DIR}/src/Lights/LightingSystem.cpp

    # Animation
    ${CMAKE_SOURCE_DIR}/src/Animation/AnimationImporter.cpp
    ${CMAKE_SOURCE_DIR}/src/Animation/AnimationSystem.cpp
    ${CMAKE_SOURCE_DIR}/src/Animation/AnimationWorkspace.cpp
    ${CMAKE_SOURCE_DIR}/src/Animation/AnimationWorkspace_Timeline.cpp
    ${CMAKE_SOURCE_DIR}/src/Animation/AnimationWorkspace_Graph.cpp

    # Audio
    ${CMAKE_SOURCE_DIR}/src/Audio/audioSystem.cpp

    # Scripts base
    ${CMAKE_SOURCE_DIR}/src/ScriptBase/ScriptBase.cpp

    # Third party (bundled)
    ${CMAKE_SOURCE_DIR}/src/glad.c
    ${EXT}/imgui/imgui.cpp
    ${EXT}/imgui/imgui_draw.cpp
    ${EXT}/imgui/imgui_widgets.cpp
    ${EXT}/imgui/imgui_tables.cpp
    ${EXT}/imgui/backends/imgui_impl_glfw.cpp
    ${EXT}/imgui/backends/imgui_impl_opengl3.cpp
    ${EXT}/gusmo/ImGuizmo.cpp
)

# =============================================================================
# Common link libraries
# =============================================================================
set(STUPA_LINK_LIBS
    ${GLFW_LIB}
    OpenGL::GL
    ${ASSIMP_LIB}
    ${BULLET_DYNAMICS}
    ${BULLET_COLLISION}
    ${BULLET_COMMON}
    ${BULLET_LINEAR_MATH}
    ${SSL_LIB}
    ${CRYPTO_LIB}
)

if(WIN32)
    list(APPEND STUPA_LINK_LIBS gdi32)
endif()

if(UNIX AND NOT APPLE)
    # Linux needs these for OpenGL / windowing
    list(APPEND STUPA_LINK_LIBS dl pthread X11)
endif()

# =============================================================================
# Common compile definitions
# =============================================================================
set(STUPA_DEFINES
    _HAS_ASSIMP
)

# =============================================================================
# Helper: configure a STUPA target with all common settings
# =============================================================================
function(stupa_configure_target TARGET)
    target_include_directories(${TARGET} PRIVATE ${STUPA_INCLUDES})
    target_compile_definitions(${TARGET} PRIVATE ${STUPA_DEFINES})
    target_link_libraries(${TARGET} PRIVATE ${STUPA_LINK_LIBS})

    # Link against extra lib/scripts dirs
    target_link_directories(${TARGET} PRIVATE
        ${CMAKE_SOURCE_DIR}/lib
        ${CMAKE_SOURCE_DIR}/scripts
        ${EXT}/assimp/lib
        ${EXT}/bullet3-3.25/build3/lib
        ${EXT}/ssl/lib
    )

    # Debug info
    target_compile_options(${TARGET} PRIVATE
        $<$<CONFIG:Debug>:-g>
        $<$<CONFIG:Release>:-O2>
    )

    if(WIN32)
        # Console subsystem (matches -mconsole in the original scripts)
        set_target_properties(${TARGET} PROPERTIES
            LINK_FLAGS "-mconsole"
        )
    endif()
endfunction()

# =============================================================================
# Editor target  (main / main.exe)
# =============================================================================
if(STUPA_BUILD_EDITOR)
    add_executable(main
        ${CMAKE_SOURCE_DIR}/src/main.cpp
        ${ENGINE_SOURCES}
    )

    stupa_configure_target(main)

    # Add any game scripts that should also be available in the editor here:
    # target_sources(main PRIVATE ${CMAKE_SOURCE_DIR}/scripts/MyScript.cpp)

    message(STATUS "[STUPA] Editor target: main")
endif()

# =============================================================================
# Game target  (game / game.exe)
# =============================================================================
if(STUPA_BUILD_GAME)
    add_executable(game
        ${CMAKE_SOURCE_DIR}/src/game_main.cpp
        ${ENGINE_SOURCES}
    )

    stupa_configure_target(game)
    target_compile_definitions(game PRIVATE STUPA_GAME_BUILD)

    # Pass the scene path as a compile-time string
    target_compile_definitions(game PRIVATE
        STUPA_SCENE_PATH="${STUPA_GAME_SCENE}"
    )

    # -------------------------------------------------------------------------
    # Game-specific scripts — add your .cpp files here, e.g.:
    # target_sources(game PRIVATE ${CMAKE_SOURCE_DIR}/scripts/PlayerController.cpp)
    # -------------------------------------------------------------------------

    message(STATUS "[STUPA] Game target: game  (scene: ${STUPA_GAME_SCENE})")
endif()

# =============================================================================
# Summary
# =============================================================================
message(STATUS "---------------------------------------")
message(STATUS "  STUPA Engine CMake Configuration")
message(STATUS "---------------------------------------")
message(STATUS "  Build editor : ${STUPA_BUILD_EDITOR}")
message(STATUS "  Build game   : ${STUPA_BUILD_GAME}")
message(STATUS "  Output dir   : ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
message(STATUS "  C++ standard : ${CMAKE_CXX_STANDARD}")
message(STATUS "---------------------------------------")
