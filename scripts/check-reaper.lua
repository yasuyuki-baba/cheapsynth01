-- Ask REAPER to discover and instantiate each format in a blank project.
local report = os.getenv("CHEAP_TEST_REPORT")
local log = assert(io.open(report .. ".tmp", "w"))
local function check()
  log:write("REAPER ", reaper.GetAppVersion(), "\n")
  reaper.InsertTrackAtIndex(0, false)
  local track = reaper.GetTrack(0, 0)
  local found = {}
  local index = 0
  while true do
    local ok, name = reaper.EnumInstalledFX(index)
    if not ok then break end
    if name:lower():find("cheapsynth01", 1, true) then
      log:write("Detected ", name, "\n")
      local format = name:match("^(%u+%d*)i?:")
      if format then found[format] = name end
    end
    index = index + 1
  end
  for _, format in ipairs({"VST3", "CLAP", "AU"}) do
    local name = assert(found[format], "Missing " .. format)
    local fx = reaper.TrackFX_AddByName(track, name, false, -1)
    assert(fx >= 0 and reaper.TrackFX_GetNumParams(track, fx) > 3, "Cannot load " .. name)
    log:write("Loaded ", name, "\n")
    reaper.TrackFX_Delete(track, fx)
  end
end
local ok, err = pcall(check)
log:write(ok and "PASS" or tostring(err), "\n")
log:close()
os.rename(report .. ".tmp", report)
