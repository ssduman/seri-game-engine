newoption {
  trigger = "no-clang",
  description = "Build with MSVC on Windows and GCC on Linux instead of clang, for the generate action",
}

newaction {
  trigger = "generate",
  description = "Generate project files for this platform (vs2026 on Windows, gmake on Linux), clang by default, --no-clang to use MSVC or GCC",
  execute = function()
    local generator = os.host() == "windows" and "vs2026" or "gmake"
    local clang = _OPTIONS["no-clang"] == nil
    print("=== generating projects with " .. generator .. (clang and " and clang" or (os.host() == "windows" and " and msvc" or " and gcc")))

    if not os.execute(string.format('"%s" %s%s', _PREMAKE_COMMAND, clang and "" or "--no-clang ", generator)) then
      error("premake " .. generator .. " failed", 0)
    end

    print("=== projects generated")
  end
}
