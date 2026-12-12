cmake_minimum_required(VERSION 3.20)
project(SkywardRuins VERSION 1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

option(SR_FORCE_FETCH "Always download GLFW and Assimp instead of using installed copies" OFF)
option(SR_BUILD_TESTS "Build the unit tests" ON)
set(IRRKLANG_ROOT "" CACHE PATH "Path to the irrKlang SDK (the folder containing include/ and lib/). Leave empty to build without sound.")

include(FetchContent)

# -----------------------------------------------------------------------------
# Dependencies (approved lab libraries): GLFW, GLAD, GLM
# GLFW: an installed copy is used when present; otherwise its official release
# archive is downloaded from GitHub when CMake configures the project.
# -----------------------------------------------------------------------------
if(NOT SR_FORCE_FETCH)
    find_package(glfw3 3.3 QUIET)
    find_package(assimp QUIET)
endif()

if(NOT TARGET glfw)
    message(STATUS "GLFW not found - fetching")
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE) # Linux only: X11 is enough
    # Downloaded as a zip archive rather than cloned, so Git doesn't need to be installed
    # (university lab PCs often don't have it on the PATH that Visual Studio's CMake uses).
    FetchContent_Declare(glfw
        URL https://github.com/glfw/glfw/releases/download/3.4/glfw-3.4.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    FetchContent_MakeAvailable(glfw)
endif()

# GLM is header-only, so it is bundled in external/glm (MIT licence, external/glm/copying.txt).
# No download is needed, which makes the project build on PCs without internet or Git.
if(NOT TARGET glm::glm)
    add_library(glm INTERFACE)
    target_include_directories(glm INTERFACE "${CMAKE_SOURCE_DIR}/external/glm")
    add_library(glm::glm ALIAS glm)
endif()

# Assimp (model loading). Downloaded as a zip like GLFW, so Git isn't needed. Only the
# OBJ importer is built, which keeps the first build to a few minutes. Its source goes
# in a short folder (.deps/assimp) because Assimp has very deep file paths that can
# go past Windows' 260-character path limit inside Visual Studio's build folder.
if(TARGET assimp::assimp)
    set(SR_ASSIMP_TARGET assimp::assimp)
else()
    message(STATUS "Assimp not found - fetching (OBJ importer only; the first build takes a few minutes)")
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
    set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)
    set(ASSIMP_NO_EXPORT ON CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_OBJ_IMPORTER ON CACHE BOOL "" FORCE)
    set(SR_ASSIMP_URL "https://github.com/assimp/assimp/archive/refs/tags/v5.4.3.zip" CACHE STRING "Where to download Assimp from")
    FetchContent_Declare(assimp
        URL ${SR_ASSIMP_URL}
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        SOURCE_DIR "${CMAKE_SOURCE_DIR}/.deps/assimp")
    FetchContent_MakeAvailable(assimp)
    set(SR_ASSIMP_TARGET assimp)
endif()

find_package(OpenGL REQUIRED)

# GLAD (generated for OpenGL 4.5 core profile, checked into external/glad)
add_library(glad STATIC external/glad/src/glad.c)
target_include_directories(glad PUBLIC external/glad/include)

# -----------------------------------------------------------------------------
# sr_core: game logic with no OpenGL, so it can be unit-tested
# -----------------------------------------------------------------------------
add_library(sr_core STATIC
    src/game/Physics.cpp
    src/game/LevelGenerator.cpp
    src/game/Level.cpp
    src/game/FlyCamera.cpp
    src/game/OrbitCamera.cpp
    src/game/Player.cpp
    src/game/RunState.cpp
    src/game/HighScores.cpp
    src/game/Lighthouse.cpp
    src/game/Pendulum.cpp
    src/game/Decor.cpp
    src/game/Story.cpp
    src/game/Primitives.cpp
    src/util/PixelFont.cpp
    src/util/Noise.cpp
    src/util/ProceduralTextures.cpp
)
target_include_directories(sr_core PUBLIC src)
target_link_libraries(sr_core PUBLIC glm::glm)
target_compile_definitions(sr_core PUBLIC GLM_FORCE_SILENT_WARNINGS)

if(MSVC)
    target_compile_options(sr_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(sr_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

# -----------------------------------------------------------------------------
# The executable
# -----------------------------------------------------------------------------
add_executable(SkywardRuins
    src/app/main.cpp
    src/app/App.cpp
    src/core/Window.cpp
    src/core/Input.cpp
    src/core/GLDebug.cpp
    src/util/Paths.cpp
    src/gfx/Shader.cpp
    src/gfx/Mesh.cpp
    src/gfx/Renderer.cpp
    src/gfx/UiRenderer.cpp
    src/gfx/Texture.cpp
    src/gfx/ShadowMap.cpp
    src/gfx/Model.cpp
    src/audio/Audio.cpp
    src/app/Hud.cpp
    src/app/Menus.cpp
)
target_link_libraries(SkywardRuins PRIVATE sr_core glad glfw ${SR_ASSIMP_TARGET} OpenGL::GL)
target_compile_definitions(SkywardRuins PRIVATE SR_SOURCE_DIR="${CMAKE_SOURCE_DIR}")

if(MSVC)
    target_compile_options(SkywardRuins PRIVATE /W4 /permissive-)
    set_property(DIRECTORY ${CMAKE_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT SkywardRuins)
    set_target_properties(SkywardRuins PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:SkywardRuins>")
else()
    target_compile_options(SkywardRuins PRIVATE -Wall -Wextra)
endif()

# irrKlang (optional at build time so the project still compiles without the SDK)
if(IRRKLANG_ROOT)
    find_path(IRRKLANG_INCLUDE_DIR irrKlang.h PATHS "${IRRKLANG_ROOT}/include" NO_DEFAULT_PATH)
    find_library(IRRKLANG_LIBRARY NAMES irrKlang IrrKlang
        PATHS "${IRRKLANG_ROOT}/lib/Winx64-visualStudio" "${IRRKLANG_ROOT}/lib/Win32-visualStudio" "${IRRKLANG_ROOT}/bin/linux-gcc-64"
        NO_DEFAULT_PATH)
    if(IRRKLANG_INCLUDE_DIR AND IRRKLANG_LIBRARY)
        message(STATUS "irrKlang found: ${IRRKLANG_LIBRARY}")
        target_include_directories(SkywardRuins PRIVATE "${IRRKLANG_INCLUDE_DIR}")
        target_link_libraries(SkywardRuins PRIVATE "${IRRKLANG_LIBRARY}")
        target_compile_definitions(SkywardRuins PRIVATE SR_USE_IRRKLANG=1)
        if(WIN32)
            file(GLOB IRRKLANG_DLLS "${IRRKLANG_ROOT}/bin/winx64-visualStudio/*.dll")
            foreach(dll ${IRRKLANG_DLLS})
                add_custom_command(TARGET SkywardRuins POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${dll}" "$<TARGET_FILE_DIR:SkywardRuins>")
            endforeach()
        endif()
    else()
        message(WARNING "IRRKLANG_ROOT set but irrKlang.h / library not found - building without sound")
    endif()
endif()

# Copy the shaders next to the executable on every build
add_custom_target(copy_resources ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/shaders" "$<TARGET_FILE_DIR:SkywardRuins>/shaders"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/assets"  "$<TARGET_FILE_DIR:SkywardRuins>/assets"
    COMMENT "Copying shaders and assets")
add_dependencies(SkywardRuins copy_resources)

# -----------------------------------------------------------------------------
# Unit tests (run with: ctest --output-on-failure)
# -----------------------------------------------------------------------------
if(SR_BUILD_TESTS)
    enable_testing()
    add_executable(sr_tests tests/test_main.cpp)
    target_link_libraries(sr_tests PRIVATE sr_core)
    add_test(NAME sr_tests COMMAND sr_tests)
endif()
