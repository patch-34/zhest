-- On a fresh runner only. Export the host-native format and parameter identifiers.
local r = reaper
local dir = os.getenv("ZHEST_RUN")
if not dir or os.getenv("GITHUB_ACTIONS") ~= "true" then return end
local function write(name, data)
  local f=assert(io.open(dir.."/"..name,"a"))
  f:write(data.."\n")
  f:close()
end
local function report(s) write("report.txt","ZTEST "..s) end
local function run()
  report(r.GetAppVersion())
  assert(r.CountTracks(0)==0)
  local names={}
  for i=0,8191 do
    local ok,n,id=r.EnumInstalledFX(i)
    if not ok then break end
    if n:lower():find("zhest") then
      report(n.." / "..id)
      if n:match("^VST3") then names.VST3=n elseif n:match("^AU") then names.AU=n end
    end
  end
  for i,kind in ipairs({"VST3","AU"}) do
    r.InsertTrackAtIndex(i-1,false)
    local tr=r.GetTrack(0,i-1)
    local n=names[kind] or (kind.."i: P34 ZHEST (patch34)")
    local fx=r.TrackFX_AddByName(tr,n,false,-1)
    report(n.." index "..fx)
    if fx>=0 then
      local ids={}
      for j=0,r.TrackFX_GetNumParams(tr,fx)-1 do
        local _,label=r.TrackFX_GetParamName(tr,fx,j,"")
        local _,ident=r.TrackFX_GetParamIdent(tr,fx,j,"")
        report(kind.." "..j.." "..label.." "..ident.." "..r.TrackFX_GetParamNormalized(tr,fx,j))
        ids[label]=j
      end
      for _,label in ipairs({"Manual glitch","Output","Waveform","Case"}) do
        if ids[label] then
          local env=r.GetFXEnvelope(tr,fx,ids[label],true)
          if env then
            r.DeleteEnvelopePointRange(env,-1,100)
            r.InsertEnvelopePoint(env,0,0,0,0,false,true)
            r.InsertEnvelopePoint(env,2,1,1,0,false,true)
            r.Envelope_SortPoints(env)
          end
        end
      end
      local _,chunk=r.GetTrackStateChunk(tr,"",false)
      write("report.txt","BEGIN-"..kind.."\n"..chunk.."\nEND-"..kind)
    end
  end
  assert(names.VST3 and names.AU,"not all native formats were scanned")
end
local ok,err=xpcall(run,debug.traceback)
if not ok then report("ZFAIL "..err) end
write("finished",ok and "PASS" or "FAIL")
