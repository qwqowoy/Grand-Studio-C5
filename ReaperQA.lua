-- Run only in a separate new REAPER test instance with its own configuration.
local root = debug.getinfo(1,'S').source:sub(2):match('^(.*)[/\\]')..'/build/ReaperQA/'
local log=assert(io.open(root..'validation.txt','w'))
local function note(s) log:write(tostring(s)..'\n');log:flush() end
local function check()
  assert(reaper.CountTracks(0)==0 and reaper.IsProjectDirty(0)==0)
  local file=root..'C5-QA.RPP'
  assert(not reaper.file_exists(file),'Use a fresh test directory')
  local states={}
  for i=0,1 do
    reaper.InsertTrackAtIndex(i,false)
    local tr=reaper.GetTrack(0,i)
    local fx=reaper.TrackFX_AddByName(tr,'VST3i: Grand Studio C5',false,-1)
    note('instance '..i..' FX '..fx)
    assert(fx>=0)
    reaper.TrackFX_SetPresetByIndex(tr,fx,i+2)
    local ok,chunk=reaper.TrackFX_GetNamedConfigParm(tr,fx,'vst_chunk')
    note('chunk '..#chunk)
    assert(ok and #chunk>0)
    states[i]=chunk
  end
  assert(states[0]~=states[1],'two states identical')
  reaper.Main_SaveProjectEx(0,file,0)
  reaper.Main_openProject('noprompt:'..file)
  assert(reaper.CountTracks(0)==2)
  for i=0,1 do
    local ok,chunk=reaper.TrackFX_GetNamedConfigParm(reaper.GetTrack(0,i),0,'vst_chunk')
    note('reopen '..i..' equal '..tostring(chunk==states[i]))
    assert(ok and chunk==states[i])
  end
  note('PASS')
end
local ok,err=pcall(check)
if not ok then note(err) end
log:close()
