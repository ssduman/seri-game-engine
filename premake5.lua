is_windows = os.target() == "windows"

premake.tools.gcc.tools.ar = "gcc-ar"
premake.tools.clang.tools.ar = "llvm-ar"

platform_name = is_windows and "win" or "linux"
outputdir = platform_name .. "-%{cfg.buildcfg:lower()}-x64"

engine_version = (io.readfile(_MAIN_SCRIPT_DIR .. "/seri/seri/core/Literals.h") or ""):match('kVersion%s*=%s*"([^"]+)"')

msvc_version = "14.51.36231"

vcpkg_triplet = is_windows and "x64-windows" or "x64-linux-dynamic"
vcpkg_root = _MAIN_SCRIPT_DIR .. "/vcpkg_installed/" .. vcpkg_triplet
vcpkg_bin = is_windows and "bin" or "lib"

IncludeDir = {}
IncludeDir["vcpkg"] = vcpkg_root .. "/include"
IncludeDir["glad"] = "%{wks.location}/seri/third_party/glad/include"
IncludeDir["tracy"] = "%{wks.location}/seri/third_party/tracy"

LibDir = {}
LibDir["vcpkg_release"] = vcpkg_root .. "/lib"
LibDir["vcpkg_debug"] = vcpkg_root .. "/debug/lib"

BinDir = {}
BinDir["vcpkg_release"] = vcpkg_root .. "/" .. vcpkg_bin
BinDir["vcpkg_debug"] = vcpkg_root .. "/debug/" .. vcpkg_bin

Lib = {}
Lib["assimp_release"] = is_windows and "assimp-vc145-mt" or "assimp"
Lib["assimp_debug"] = is_windows and "assimp-vc145-mtd" or "assimpd"

include "scripts/actions/install.lua"
include "scripts/actions/generate.lua"
include "scripts/actions/build.lua"
include "scripts/actions/open.lua"
include "scripts/actions/package.lua"
include "scripts/actions/docs.lua"
include "scripts/actions/help.lua"

workspace "Seri Game Engine"
  architecture "x86_64"
  startproject "Editor"
  configurations { "Debug", "Release" }
  multiprocessorcompile "On"

  filter "system:windows"
    toolsversion (msvc_version)
    systemversion "10.0.26100.0"
  filter {}

  if not _OPTIONS["no-clang"] then
    filter "system:windows"
      toolset "clang"
    filter "system:linux"
      toolset "clang-21"
    filter {}
    buildoptions { "-Wno-switch", "-Wno-unused-variable", "-Wno-unused-but-set-variable", "-Wno-unused-private-field" }
  else
    filter "system:linux"
      toolset "gcc-15"
    filter {}
  end

  group "Core"
    include "seri"
  group ""

  group "Editor"
    include "editor"
  group ""

  group "Test"
    include "test"
  group ""

  group "Dependencies"
    include "seri/third_party/glad"
    include "seri/third_party/tracy"
  group ""
