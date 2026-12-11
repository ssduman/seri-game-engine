# Install

* How to set up, build, run, version and package Seri Game Engine on Windows and Linux

## Requirements

### Windows

* Visual Studio 2026 or Visual Studio Build Tools 2026:
    - Workload: `Desktop development with C++`
    - Component: `Windows 11 SDK 10.0.26100`
    - Component: `MSVC Build Tools v14.51 for x64/x86`
    - Component: `C++ Clang compiler for Windows (22.1.3)`
    - Component: `MSBuild support for LLVM (clang-cl) toolset`

### Linux

* GCC 15 or newer

### Clang

* Clang 21 or newer

### vcpkg

```
git clone https://github.com/microsoft/vcpkg
cd <path-to-vcpkg>
```
* For Linux: `./bootstrap-vcpkg.sh`
* For Windows: `bootstrap-vcpkg.bat`

## Build and Run

### 1. Install

* For Linux: `VCPKG_ROOT=<path-to-vcpkg> ./seri.sh install`
* For Windows: `set "VCPKG_ROOT=<path-to-vcpkg>" && seri.bat install`

### 2. Generate

* For Linux: `./seri.sh generate`
* For Windows: `seri.bat generate`
    - `--no-clang` to use MSVC on Windows and GCC on Linux instead

### 3. Build

* Open `Seri Game Engine.slnx` or
* For Linux: `./seri.sh build`
* For Windows: `seri.bat build`
    - Debug is default
    - `--config=[debug|release]`
    - `--rebuild` to rebuild

### 4. Open

* For Linux: `./seri.sh open`
* For Windows: `seri.bat open`
    - Debug is default
    - `--config=[debug|release]`
    - `<name>` opens the project in `projects/<name>`

## Version

* Update `kVersion` in `seri/seri/core/Literals.h`
* Update `version` in `vcpkg.json`
* Rename `Unreleased` in `CHANGELOG.md` to `vX.Y.Z - YYYY-MM-DD`, it must match `kVersion`
* Tag the release commit as `vX.Y.Z`

## Package

* For Linux: `./seri.sh package`
* For Windows: `seri.bat package`

## Help

* For Linux: `./seri.sh help`
* For Windows: `seri.bat help`

## Dependencies ##

* Binaries distributed with this project: `Premake`
* Packages distributed with this project: `glad`, `tracy`

* [GLFW](https://github.com/glfw/glfw)
* [glad](https://github.com/Dav1dde/glad)
* [stb](https://github.com/nothings/stb)
* [GLM](https://github.com/g-truc/glm)
* [FreeType](https://github.com/freetype/freetype)
* [assimp](https://github.com/assimp/assimp)
* [Dear ImGui](https://github.com/ocornut/imgui)
* [ImGuizmo](https://github.com/CedricGuillemet/ImGuizmo)
* [miniaudio](https://github.com/mackron/miniaudio)
* [SDL](https://github.com/libsdl-org/SDL)
* [EnTT](https://github.com/skypjack/entt)
* [yaml-cpp](https://github.com/jbeder/yaml-cpp)
* [fmt](https://github.com/fmtlib/fmt)
* [efsw](https://github.com/SpartanJ/efsw)
* [Lua](https://github.com/lua/lua)
* [sol2](https://github.com/ThePhD/sol2)
* [spdlog](https://github.com/gabime/spdlog)
* [doctest](https://github.com/doctest/doctest/)
* [Native File Dialog Extended](https://github.com/btzy/nativefiledialog-extended)
* [Jolt Physics](https://github.com/jrouwe/joltphysics)
* [Tracy Profiler](https://github.com/wolfpld/tracy)
* [vcpkg](https://github.com/microsoft/vcpkg)
* [Premake](https://github.com/premake/premake-core)
