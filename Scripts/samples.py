"""Python 3.12+, GRAND_STUDIO_C5_DIR points to the shared content root."""
import hashlib, os, sys, urllib.request, tarfile
from pathlib import Path
base=Path(__file__).resolve().parents[1]
root=Path(os.environ["GRAND_STUDIO_C5_DIR"]).resolve()
root.mkdir(exist_ok=True,parents=True)
def digest(p):
 with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
items=[s.split(maxsplit=1) for s in (base/"SHA256SUMS").read_text().splitlines() if s.strip()]
if "--download" in sys.argv:
 sha,name=items[0];archive=root/name
 if not archive.exists():
  urllib.request.urlretrieve("https://archive.org/download/SalamanderGrandPianoV3/"+name,archive)
 if digest(archive)!=sha:raise ValueError("Archive digest")
 dest=root/"SalamanderGrandPianoV3_48khz24bit"
 if dest.exists():raise FileExistsError(dest)
 with tarfile.open(archive) as t:t.extractall(root,filter="data")
 target=root/"regions.txt"
 if not target.exists():target.write_bytes((base/"regions.txt").read_bytes())
waves=[]
for sha,name in items[1:]:
 if name.endswith("Retuned.sfz"):continue
 if digest(root/name)!=sha:raise ValueError(name)
 if name.endswith(".wav"):
  waves.append('Source: "{#Assets}\\'+name.replace("/","\\")+'"; DestDir: "{#Samples}\\{#Lib}\\48khz24bit"; Components: samples; Flags: ignoreversion; Check: NeedWave(' + repr(Path(name).name) + ", " + repr(sha) + ')')
if len(waves)!=641:raise ValueError("sample count")
if (base/"regions.txt").read_text()!=(root/"regions.txt").read_text():raise ValueError("map")
(base/"build").mkdir(exist_ok=True)
(base/"build/waves.iss").write_text("\n".join(waves)+"\n")
print("641 WAVs, original SFZ, credits and playback map checked")
