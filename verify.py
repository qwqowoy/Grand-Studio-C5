"""Independent checks of the written 24-bit previews."""
import wave,math,json,pathlib,hashlib
folder=pathlib.Path('listen')
def measure(path):
 with wave.open(str(path)) as w:
  assert (w.getnchannels(),w.getsampwidth(),w.getframerate(),w.getnframes())==(2,3,48000,576000)
  raw=w.readframes(w.getnframes())
 vals=[int.from_bytes(raw[i:i+3],'little',signed=True) for i in range(0,len(raw),3)]
 peak=max(abs(min(vals)),max(vals))
 assert 0<peak<8388607
 return 10*math.log10(sum(x*x for x in vals)/len(vals)/2**46)
matched=[]
for i in range(6):
 state=json.loads((folder/f'{i}.json').read_text(encoding='utf-8-sig'))
 assert state['version']==2 and len(state['parameters'])==760 and len(state['points'])==128
 raw=measure(folder/f'{i}.wav')
 matched.append(measure(folder/f'{i}m.wav'))
 print(i,round(raw,5),round(matched[-1],5))
assert max(matched)-min(matched)<.001
assert len(set(hashlib.sha256((folder/f'{i}.wav').read_bytes()).digest() for i in range(6)))==6
print("PASS 12 stereo 24-bit 48 kHz WAVs, no full-scale samples, matched RMS spread <0.001 dB")


base=pathlib.Path('build/P11-frozen/listen/0.wav')
if base.exists():assert base.read_bytes()==(folder/'Dry.wav').read_bytes()
for title in ['Dry','Studio','Chamber','Recital Hall','Concert Hall','Winter Hall','Cathedral']:
 print(title,measure(folder/(title+'.wav')))
