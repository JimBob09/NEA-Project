cmake_minimum_required(VERSION 3.24)
project(PhysicsEngine LANGUAGES C CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Put the exe (and any DLLs) in the top of the build dir.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

# -----------------------------------------------------------------------------
# Third-party dependencies, downloaded and built from source on first configure
# (needs git + internet once; afterwards they live in the build dir).
# This means no machine-specific paths or prebuilt .lib files, so the project
# builds with clang, MSVC or GCC on any PC.
# -----------------------------------------------------------------------------
include(FetchContent)

# Build everything as static libs -> no DLLs to copy next to the exe.
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

# GLFW
set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)
FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.4
    GIT_SHALLOW    TRUE
    SYSTEM
)

# Assimp: only the OBJ importer is needed, which keeps the build quick.
set(ASSIMP_BUILD_TESTS                     OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS              OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_SAMPLES                   OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL                         OFF CACHE BOOL "" FORCE)
set(ASSIMP_NO_EXPORT                       ON  CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT  OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_OBJ_IMPORTER              ON  CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ZLIB                      ON  CACHE BOOL "" FORCE)
set(ASSIMP_WARNINGS_AS_ERRORS              OFF CACHE BOOL "" FORCE)
set(ASSIMP_INJECT_DEBUG_POSTFIX            OFF CACHE BOOL "" FORCE)
FetchContent_Declare(assimp
    GIT_REPOSITORY https://github.com/assimp/assimp.git
    GIT_TAG        v6.0.6
    GIT_SHALLOW    TRUE
    SYSTEM
)

FetchContent_MakeAvailable(glfw assimp)

find_package(OpenGL REQUIRED)

# -----------------------------------------------------------------------------
# The engine
# -----------------------------------------------------------------------------
add_executable(PhysicsEngine
    cli/Main.cpp
    lib/Application.cpp
    lib/Mesh.cpp
    lib/Model.cpp
    lib/PhysicsWorld.cpp
    lib/RigidBody.cpp
    lib/Shader.cpp
    lib/Texture.cpp
    Libraries/lib/glad.c
    Libraries/lib/stb_image.cpp
    Libraries/lib/imgui/imgui.cpp
    Libraries/lib/imgui/imgui_demo.cpp
    Libraries/lib/imgui/imgui_draw.cpp
    Libraries/lib/imgui/imgui_tables.cpp
    Libraries/lib/imgui/imgui_widgets.cpp
    Libraries/lib/imgui/backends/imgui_impl_glfw.cpp
    Libraries/lib/imgui/backends/imgui_impl_opengl3.cpp
)

target_include_directories(PhysicsEngine PRIVATE
    include
)
# Vendored third-party headers: SYSTEM so their warnings don't drown ours.
target_include_directories(PhysicsEngine SYSTEM PRIVATE
    Libraries/include
    Libraries/include/imgui
    Libraries/include/imgui/backends
)

target_link_libraries(PhysicsEngine PRIVATE
    glfw
    assimp::assimp
    OpenGL::GL
)

if(MSVC)
    # cl.exe or clang-cl
    target_compile_options(PhysicsEngine PRIVATE /W3 /permissive- /arch:SSE4.2)
else()
    # clang / gcc. The SIMD code in vec/quat/mat uses SSE3 + SSE4.1 intrinsics
    # (_mm_addsub_ps, _mm_dp_ps); unlike MSVC, clang/gcc refuse to compile those
    # unless the instruction set is enabled. Every x86-64 CPU since ~2009 has it.
    target_compile_options(PhysicsEngine PRIVATE -Wall -msse4.2)
    # Third-party code is not ours to fix: silence its warnings.
    foreach(dep assimp zlibstatic)
        if(TARGET ${dep})
            target_compile_options(${dep} PRIVATE -w)
        endif()
    endforeach()
endif()

# Shaders and resources are loaded by relative path, so run from the project
# root: .\build\debug\PhysicsEngine.exe
