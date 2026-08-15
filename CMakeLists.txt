cmake_minimum_required(VERSION 3.21)
project(PhysicsEngine LANGUAGES C CXX)

# clangd (your Neovim LSP) reads the file this generates.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Where your hand-built Assimp lives. Override with -DASSIMP_ROOT=...
set(ASSIMP_ROOT "C:/Users/DELL/assimp" CACHE PATH "Root of the Assimp build tree")
set(ASSIMP_LIB "${ASSIMP_ROOT}/lib/Debug/assimp-vc145-mtd.lib")
set(ASSIMP_DLL "${ASSIMP_ROOT}/bin/Debug/assimp-vc145-mtd.dll")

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
)

target_include_directories(PhysicsEngine PRIVATE
    include
    Libraries/include
    "${ASSIMP_ROOT}/include"
)

target_link_libraries(PhysicsEngine PRIVATE
    "${CMAKE_SOURCE_DIR}/Libraries/lib/glfw3.lib"
    opengl32
    "${ASSIMP_LIB}"
)

if(MSVC)
    target_compile_options(PhysicsEngine PRIVATE /W3 /permissive- /sdl)
    target_compile_definitions(PhysicsEngine PRIVATE _CONSOLE)
    target_compile_options(PhysicsEngine PRIVATE $<$<CONFIG:Release>:/arch:SSE4.2>)
endif()

# Put the Assimp DLL next to the .exe so it can actually start
add_custom_command(TARGET PhysicsEngine POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${ASSIMP_DLL}" "$<TARGET_FILE_DIR:PhysicsEngine>"
)