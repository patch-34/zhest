-- Verification without a DAW. Capture calls to a small test double with deliberately
-- different AU and VST parameter orders. Feed the actual MIDI and curves to Engine.h.
local root = "Checks/0.3.0/"
local file = assert(io.open(root .. "Timeline.RPP"))
local data = file:read("*a")
file:close()
local all, tab, notice = {}, 1, ""
local fx = {"VST3i: P34 ZHEST (patch34)", "AUi: P34 ZHEST (patch34)"}
local function nop() end
local function yes() return true end
local function zero() return 0 end
reaper = {
  GetGlobalAutomationOverride = function() return -1 end,
  file_exists = function(p)
    local f=io.open(p, "rb")
    if not f then return false end
    f:close()
    return true
  end,
  EnumInstalledFX = function(i) return fx[i+1] ~= nil, fx[i+1] end,
  EnumProjects = function() return tab, "" end,
  Main_OnCommand = function(n) assert(n==40859) tab=2 end,
  Main_openProject = function(p)
    assert(tab==2 and p == "template:"..root.."Timeline.RPP")
    for block in data:gmatch("  <TRACK\n(.-)\n  >") do
      local _, count = block:gsub("<ITEM\n", "")
      all[#all+1] = {name=block:match('NAME "([^"]+)"'), count=count, block=block, params={}}
    end
  end,
  CountTracks = function() return #all end,
  GetTrack = function(_, i) return all[i+1] end,
  GetSetMediaTrackInfo_String = function(tr) return true, tr.name end,
  TrackFX_GetCount=zero, CountTrackMediaItems=function(tr) return tr.count end,
  TrackFX_AddByName = function(tr, name)
    tr.fx = name
    tr.labels = name == fx[1] and {"Waveform","Manual glitch","Case","Output"}
                               or {"Output","Case","Waveform","Manual glitch"}
    return 0
  end,
  TrackFX_GetFXName=function(tr) return true, tr.fx end,
  TrackFX_GetOffline=function() return false end, TrackFX_GetEnabled=yes,
  SetMediaTrackInfo_Value=nop, TrackFX_GetNumParams=function() return 4 end,
  TrackFX_GetParamName=function(tr, _, i) return true, tr.labels[i+1] end,
  TrackFX_SetParamNormalized=function(tr, _, i, v) tr.params[tr.labels[i+1]]=v return true end,
  TrackFX_GetParamNormalized=function(tr, _, i) return tr.params[tr.labels[i+1]] end,
  TrackFX_EndParamEdit=nop,
  GetFXEnvelope=function(tr, _, i, create)
    if create then tr.env={name=tr.labels[i+1]} end
    return tr.env
  end,
  GetEnvelopeStateChunk=function() return true,"<PARMENV 3\nACT 0\nARM 1\nVIS 0 0 0\nLANEHEIGHT 0 0\n>\n" end,
  SetEnvelopeStateChunk=function(_,s) return s:find("ACT 1") and s:find("ARM 0") and s:find("VIS 1") end,
  DeleteEnvelopePointRange=nop,
  InsertEnvelopePoint=function(e,t,v,shape) assert(shape==0) e[#e+1]={t,v} return true end,
  Envelope_SortPoints=nop, CountEnvelopePoints=function(e) return #e end,
  GetEnvelopePoint=function(e,i) return true,table.unpack(e[i+1]) end,
  TrackFX_Show=nop, SetEditCurPos=nop, TrackList_AdjustWindows=nop, UpdateArrange=nop,
  RecursiveCreateDirectory=nop, ShowMessageBox=function(s) notice=s end,
  Main_SaveProjectEx=function(project,path,flag)
    assert(project==2 and flag==8)
    local f=assert(io.open(path,"w"))
    f:write(("<PARMENV \n"):rep(4))
    f:close()
  end,
}
os.date=function() return "mock" end
dofile(root.."Make_Check.lua")
assert(notice:find("Готово"),notice)
assert(#all==4)
for i,tr in ipairs(all) do
  local env=tr.env
  assert(tr.fx==fx[(i-1)%2+1] and #env==6 and env.name==(i<3 and "Manual glitch" or "Output"))
  assert(tr.params.Case==({0,.5,1,1})[i])
  assert(env[2][1]==4*i+4 and env[5][1]==4*i+8 and env[6][1]==32)
  print("T",i-1,math.floor(3*tr.params.Waveform+.5))
  for _,p in ipairs(env) do print("P",p[1],p[2]) end
  for start,len,notes in tr.block:gmatch("POSITION (%d+)\n +LENGTH (%d+).-HASDATA 1 960 QN\n(.-)\n      >") do
    local ticks,active=0,{}
    for dt,status,a,b in notes:gmatch("E (%d+) (%x%x) (%x%x) (%x%x)") do
      ticks=ticks+dt
      if status=="90" then assert(not active[a]) active[a]=true
      elseif status=="80" then assert(active[a]) active[a]=nil end
      print("E",start*48000+ticks*25,tonumber(status,16),tonumber(a,16),tonumber(b,16))
    end
    assert(ticks==len*1920 and not next(active))
  end
end
