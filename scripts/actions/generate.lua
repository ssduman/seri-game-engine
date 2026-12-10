newoption {
  trigger = "clang",
  description = "Build with clang instead of MSVC or GCC, for the generate action",
}

newaction {
  trigger = "generate",
  description = "Generate project files for this platform (vs2026 on Windows, gmake on Linux), --clang to use clang",
  execute = function()
    local generator = os.host() == "windows" and "vs2026" or "gmake"
    local clang = _OPTIONS["clang"] ~= nil
    print("=== generating projects with " .. generator .. (clang and " and clang" or ""))

    if not os.execute(string.format('"%s" %s%s', _PREMAKE_COMMAND, clang and "--clang " or "", generator)) then
      error("premake " .. generator .. " failed", 0)
    end

    print("=== projects generated")
  end
}
