# 3D Physics Engine

## Building

You need these on your PATH (no Visual Studio dev shell required):

- **CMake** 3.24+
- **Ninja**
- **Clang** (LLVM)
- **Git** with **Git LFS** (`Libraries/` and `resources/` are stored in LFS)

On Windows, install them with:

```powershell
winget install Kitware.CMake Ninja-build.Ninja LLVM.LLVM Git.Git
```

The LLVM installer does not add itself to PATH. Either tick that option in the
installer or add `C:\Program Files\LLVM\bin` to PATH yourself, then open a new
terminal.

> On Windows the official LLVM clang uses the Microsoft C++ standard library and
> Windows SDK. It finds them by itself, so a dev shell isn't needed. They still
> have to be installed, though: install Visual Studio **or** the free
> "Build Tools for Visual Studio" with the *Desktop development with C++*
> workload. A machine that already has Visual Studio is fine.

Then, from the project root:

```powershell
cmake --preset debug          # first time only: downloads + builds GLFW and Assimp
cmake --build --preset debug
.\build\debug\PhysicsEngine.exe
```

Use `release` instead of `debug` for an optimised build (`build/release/`).

Run the exe **from the project root**, because shaders and models are loaded
by relative path.

GLFW and Assimp are fetched by CMake on the first configure, so there is
nothing to install for them by hand. ImGui, glad and stb_image are vendored in
`Libraries/`.
