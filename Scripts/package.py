import sys,zipfile,hashlib,re,shutil
from pathlib import Path as P
v=sys.argv[1]
if not re.fullmatch(r'\d+\.\d+\.\d+',v):raise ValueError(v)
root=P(__file__).resolve().parents[1]
out=P(sys.argv[2]).resolve()
out.mkdir(exist_ok=True,parents=True)
prefix="GrandStudioC5-v"+v
def sources():
 files=['.gitignore','CMakeLists.txt','LICENSE','THIRD_PARTY_NOTICES.md','SAMPLE_LICENSE.md','CREDITS.md','LICENSE-NOTES.md','README.md','README.zh-TW.md','CHANGELOG.md','CONTRIBUTING.md','SECURITY.md','RELEASE_NOTES.md','regions.txt','SHA256SUMS','asio-headers.sha256','ReaperQA.lua','verify.py']
 files+=('Bank.h Bench.h Check3.h Controls.h Curve.h Device.h Editor.h Effects.h Hall.h Keyboard.h Library.h LiveCheck.h MidiPage.h Panel.h Player.h Slots.h Tips.h Velocity.h VelocityView.h Voices.h Work.h Live.cpp Piano.cpp Test.cpp assets/Grand.png assets/Grand.ico assets/Grand.rc').split()
 for d in ['Scripts','Installer','docs','notices','third_party/signalsmith']:
  files.extend(p.relative_to(root).as_posix() for p in (root/d).iterdir() if p.is_file() and p.suffix in {'.txt','.md','.h','.html','.png','.ps1','.py','.iss','.isl'})
 for name in files:
  p=root/name
  if p.is_symlink() or not p.is_file():raise ValueError(name)
  if p.suffix not in ('.png','.ico') and re.search(rb'(?i)[a-z]:[\\/]users[\\/]|(?:github_pat_|gh[pousr]_)[\w]{15,}|-----BEGIN [A-Z ]*PRIVATE KEY',p.read_bytes()):raise ValueError(name)
  yield p,name
if '--tree' in sys.argv:
 for p,name in sources():
  dest=out/name;dest.parent.mkdir(exist_ok=True,parents=True);shutil.copy2(p,dest)
 sys.exit()
def add(z,folder,base):
 for f in folder.rglob('*'):
  if f.is_file():z.write(f,f.relative_to(base))
dist=root/'build/dist'
stage=root/'build/stage'
for kind in ['Standalone','VST3','Manual','Corresponding-Source']:
 with zipfile.ZipFile(out/(prefix+'-'+kind+'.zip'),'w',zipfile.ZIP_DEFLATED,compresslevel=5) as z:
  if kind=='Corresponding-Source':
   for p,name in sources():z.write(p,name)
   for name in ('asio.h','iasiodrv.h','asiosys.h','LICENSE.txt'):z.write(root/'build/asio'/name,'build/asio/'+name)
   archive=root/'build/juce.zip'
   if not archive.exists():archive=root/'juce.zip'
   if hashlib.sha256(archive.read_bytes()).hexdigest()!='69cbe15fc43c258cfe5e1c7475d5f476dec7565b22793b03e241bd4d5ba61c46':raise ValueError("JUCE")
   with zipfile.ZipFile(archive) as juce:
    for f in juce.namelist():
     rel=f.removeprefix('JUCE-8.0.8/')
     if rel.startswith(('extras/Build/','modules/')) or rel in ['LICENSE.md','CMakeLists.txt','README.md']:
      if not f.endswith('/') and '/AAX/SDK/' not in f:z.writestr(f,juce.read(f))
  else:
   add(z,stage,stage)
   z.write(root/'RELEASE_NOTES.md','RELEASE_NOTES.md')
   if kind=='Standalone':z.write(dist/'C5Live_artefacts/Release/Grand Studio C5.exe','Grand Studio C5.exe')
   if kind=='VST3':
    b=dist/'C5_artefacts/Release/VST3';add(z,b/'Grand Studio C5.vst3',b)
shutil.copy2(root/'RELEASE_NOTES.md',out/'RELEASE_NOTES.md')
targets=[out/(prefix+'-Windows-x64-Setup.exe'),out/'RELEASE_NOTES.md',*sorted(out.glob(prefix+'-*.zip'))]
if len(targets)!=6:raise ValueError('Unexpected files')
with (out/'SHA256SUMS.txt').open('w',encoding='ascii',newline='\n') as sums:
 for p in targets:
  if p.stat().st_size>=2**31:raise ValueError('Asset too large')
  with p.open('rb') as h:print(hashlib.file_digest(h,'sha256').hexdigest(),p.name,sep='  ',file=sums)
