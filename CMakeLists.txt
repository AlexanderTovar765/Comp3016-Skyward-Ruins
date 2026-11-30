cmake_minimum_required(VERSION 3.20)
project(SkywardRuins VERSION 0.3 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

option(SR_FORCE_FETCH "Always download GLFW instead of using an installed copy" OFF)
option(SR_BUILD_TESTS "Build the unit tests" ON)

include(FetchContent)

# -----------------------------------------------------------------------------
# Dependencies (approved lab libraries): GLFW, GLAD, GLM
# GLFW: an installed copy is used when present; otherwise its official release
# archive is downloaded from GitHub when CMake configures the project.
# -----------------------------------------------------------------------------
if(NOT SR_FORCE_FETCH)
    find_package(glfw3 3.3 QUIET)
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
    src/game/Primitives.cpp
    src/util/PixelFont.cpp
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
    src/app/Menus.cpp
)
target_link_libraries(SkywardRuins PRIVATE sr_core glad glfw OpenGL::GL)
target_compile_definitions(SkywardRuins PRIVATE SR_SOURCE_DIR="${CMAKE_SOURCE_DIR}")

if(MSVC)
    target_compile_options(SkywardRuins PRIVATE /W4 /permissive-)
    set_property(DIRECTORY ${CMAKE_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT SkywardRuins)
    set_target_properties(SkywardRuins PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:SkywardRuins>")
else()
    target_compile_options(SkywardRuins PRIVATE -Wall -Wextra)
endif()

# Copy the shaders next to the executable on every build
add_custom_target(copy_resources ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/shaders" "$<TARGET_FILE_DIR:SkywardRuins>/shaders"
    COMMENT "Copying shaders")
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
