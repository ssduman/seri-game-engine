newaction {
  trigger = "open",
  description = "Open the Editor, --config=debug (default) or --config=release",
  execute = function()
    if #_ARGS > 0 then
      error("unexpected argument '" .. _ARGS[1] .. "', options start with two dashes, for example --config=release", 0)
    end

    local isWindows = os.host() == "windows"
    local config = _OPTIONS["config"]
    local editorDir = path.join(_MAIN_SCRIPT_DIR, "bin", platform_name .. "-" .. config .. "-x64", "Editor")
    local executable = path.join(editorDir, isWindows and "Editor.exe" or "Editor")

    if not os.isfile(executable) then
      error(executable .. " not found, run build --config=" .. config .. " first", 0)
    end

    print("=== opening " .. executable)

    local command
    if isWindows then
      command = string.format('start "" /D "%s" "%s"', path.translate(editorDir), path.translate(executable))
    else
      command = string.format('cd "%s" && exec ./Editor', editorDir)
    end

    if not os.execute(command) then
      error("could not open the editor", 0)
    end
  end
}
