-- P34 ZHEST / native 0.3.0 checks. Run once in REAPER for macOS.
-- REAPER supplies its own AU and VST3 chunks and host parameter identifiers.
local r = reaper
local title = "P34 ZHEST • 0.3.0 check"
local dir = assert(debug.getinfo(1, "S").source:match("^@(.+/)"))
local source = dir .. "Timeline.RPP"
local tracks = {
  -- format, name, case, wave, parameter, start
  {"VST3", "01  VST3  |  Glitch L", 0, 0, "Manual glitch", 8},
  {"AU",   "02  AU  |  Glitch R",   1, 3, "Manual glitch", 12},
  {"VST3", "03  VST3  |  Output L", 2, 1, "Output", 16},
  {"AU",   "04  AU  |  Output R",   2, 0, "Output", 20}
}

local function instruments()
  local names = {}
  for i = 0, 65535 do
    local ok, name = r.EnumInstalledFX(i)
    if not ok then break end
    local kind = name:match("^(VST3)i?:") or name:match("^(AU)i?:")
    if kind and name:lower():match(":%s*p34 zhest%s*%(patch34%)") then
      names[kind] = name
    end
  end
  return names
end

local function parameterMap(track)
  local ids = {}
  for j = 0, r.TrackFX_GetNumParams(track, 0)-1 do
    local _, label = r.TrackFX_GetParamName(track, 0, j, "")
    ids[label:lower()] = j
  end
  return function(label)
    return assert(ids[label:lower()], "Missing parameter: " .. label .. ". Requires ZHEST 0.2.0 or newer.")
  end
end

local function curve(row)
  local t = row[6]
  local normal, target = 0, 1
  if row[5] == "Output" then normal, target = 40/48, 4/48 end
  return {{0, normal}, {t, normal}, {t+1, target}, {t+3, target}, {t+4, normal}, {32, normal}}
end

local function setup(tr, row, names)
  local kind = row[1]
  local name = names[kind] or (kind .. "i: P34 ZHEST (patch34)")
  local fx = r.TrackFX_AddByName(tr, name, false, -1)
  assert(fx == 0, "Could not load " .. name .. ". Check the FX browser and scan paths.")
  local ok, actual = r.TrackFX_GetFXName(tr, 0, "")
  assert(ok and actual:match("^" .. kind .. "i?:") and actual:lower():find("zhest", 1, true),
         "Unexpected instrument: " .. tostring(actual))
  assert(not r.TrackFX_GetOffline(tr, 0) and r.TrackFX_GetEnabled(tr, 0), name .. " is unavailable")
  r.SetMediaTrackInfo_Value(tr, "I_AUTOMODE", 0)
  local id = parameterMap(tr)
  local function set(label, norm)
    assert(r.TrackFX_SetParamNormalized(tr, 0, id(label), norm), "Cannot set " .. label)
    r.TrackFX_EndParamEdit(tr, 0, id(label))
    assert(math.abs(r.TrackFX_GetParamNormalized(tr, 0, id(label)) - norm) < 0.001, label .. " readback failed")
  end
  set("Case", row[3]/2)
  set("Waveform", row[4]/3)
  set("Manual glitch", 0)
  set("Output", 40/48)
  local env = assert(r.GetFXEnvelope(tr, 0, id(row[5]), true), "Missing envelope for " .. row[5])
  local read, chunk = r.GetEnvelopeStateChunk(env, "", false)
  if read then
    chunk = chunk:gsub("ACT [^\n]+", "ACT 1 -1"):gsub("VIS [^\n]+", "VIS 1 1 1")
                 :gsub("ARM [^\n]+", "ARM 0"):gsub("LANEHEIGHT [^\n]+", "LANEHEIGHT 54 0")
    assert(r.SetEnvelopeStateChunk(env, chunk, false))
    env = assert(r.GetFXEnvelope(tr, 0, id(row[5]), false))
  end
  r.DeleteEnvelopePointRange(env, -1, 1000000)
  local points = curve(row)
  for _, p in ipairs(points) do
    assert(r.InsertEnvelopePoint(env, p[1], p[2], 0, 0, false, true))
  end
  r.Envelope_SortPoints(env)
  assert(r.CountEnvelopePoints(env) == #points, "Wrong envelope point count")
  for i, p in ipairs(points) do
    local found, t, value = r.GetEnvelopePoint(env, i-1)
    assert(found and math.abs(t-p[1]) < 0.00001 and math.abs(value-p[2]) < 0.0001,
           "Envelope readback failed on " .. row[2])
  end
  r.TrackFX_Show(tr, 0, 2)
  r.TrackFX_Show(tr, 0, 0)
end

local function build()
  assert(r.GetGlobalAutomationOverride() <= 0 or r.GetGlobalAutomationOverride() == 1,
         "Set the global automation override to No override or Read, then try again.")
  assert(r.file_exists(source), "Keep Timeline.RPP next to this script.")
  local names = instruments()
  local before = r.EnumProjects(-1, "")
  r.Main_OnCommand(40859, 0) -- new tab
  local tab = r.EnumProjects(-1, "")
  assert(tab and tab ~= before, "Could not create a separate project tab.")
  r.Main_openProject("template:" .. source)
  local proj, file = r.EnumProjects(-1, "")
  assert(proj and proj ~= before and (file == "" or file == source) and r.CountTracks(proj) == 4, "Could not open the test template.")
  for i, row in ipairs(tracks) do
    local tr = r.GetTrack(proj, i-1)
    local _, name = r.GetSetMediaTrackInfo_String(tr, "P_NAME", "", false)
    assert(name == row[2] and r.TrackFX_GetCount(tr) == 0 and r.CountTrackMediaItems(tr) == 7,
           "Timeline mismatch on track " .. i)
  end
  for i, row in ipairs(tracks) do setup(r.GetTrack(proj, i-1), row, names) end
  r.SetEditCurPos(0, false, false)
  r.TrackList_AdjustWindows(false)
  r.UpdateArrange()
  local folder = assert(os.getenv("HOME")) .. "/ZHEST-Checks"
  r.RecursiveCreateDirectory(folder, 0)
  local base = folder .. "/P34_ZHEST_0.3.0_" .. os.date("%Y%m%d_%H%M%S")
  local path, i = base .. ".RPP", 1
  while r.file_exists(path) do
    i = i+1
    path = base .. "_" .. i .. ".RPP"
  end
  assert(r.EnumProjects(-1, "") == proj, "Test tab changed during setup.")
  r.Main_SaveProjectEx(proj, path, 8)
  assert(r.file_exists(path), "Could not save " .. path)
  local f = assert(io.open(path, "rb"))
  local data = f:read("*a")
  f:close()
  local _, envelopes = data:gsub("<PARMENV%s", "")
  assert(envelopes >= 4, "Check the saved FX envelopes in " .. path)
  r.ShowMessageBox("Готово. 2 VST3 + 2 AU, 4 огибающие.\n\n" .. path ..
    "\n\nНажми Play. После прохода заряди только 04 маленькой чёрной кнопкой. Сохрани копию через Save As, закрой её и открой снова.", title, 0)
end

local ok, reason = xpcall(build, debug.traceback)
if not ok then r.ShowMessageBox(tostring(reason), title, 0) end
