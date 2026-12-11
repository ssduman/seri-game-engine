newaction {
  trigger = "open",
  description = "Open the Editor, optionally a project under projects/ by name (open sandbox), --config=debug (default) or --config=release",
  execute = function()
    if #_ARGS > 1 then
      error("unexpected argument '" .. _ARGS[2] .. "', options start with two dashes, for example --config=release", 0)
    end

    local isWindows = os.host() == "windows"
    local config = _OPTIONS["config"]
    local editorDir = path.join(_MAIN_SCRIPT_DIR, "bin", platform_name .. "-" .. config .. "-x64", "Editor")
    local executable = path.join(editorDir, isWindows and "Editor.exe" or "Editor")

    if not os.isfile(executable) then
      error(executable .. " not found, run build --config=" .. config .. " first", 0)
    end

    local projectArg = ""
    if _ARGS[1] then
      local projectDir = path.join(_MAIN_SCRIPT_DIR, "projects", _ARGS[1])
      local projectFile = os.matchfiles(path.join(projectDir, "*.sproject"))[1]
      if not projectFile then
        error("no .sproject found in " .. projectDir, 0)
      end
      projectArg = string.format(' -project "%s"',isWindows and path.translate(projectFile) or projectFile)
      print("=== opening " .. executable .. " with " .. projectFile)
    else
      print("=== opening " .. executable)
    end

    local command
    if isWindows then
      command = string.format('start "" /D "%s" "%s"%s', path.translate(editorDir), path.translate(executable), projectArg)
    else
      command = string.format('cd "%s" && exec ./Editor%s', editorDir, projectArg)
    end

    if not os.execute(command) then
      error("could not open the editor", 0)
    end
  end
}
