"""Installed-product test. Start with python -I. Local host tools are never packaged."""
from pathlib import Path
import sys, os, time, gc, wave
root=Path.cwd()
sys.path.insert(0,str(root/'HostTools'))
import numpy as np
from pedalboard import VST3Plugin,load_plugin
def verify(cond,msg):
 if not cond:raise AssertionError(msg)
 print("PASS",msg,flush=True)
bundle=Path(os.environ['CommonProgramFiles'])/'VST3'/'Grand Studio C5.vst3'
verify((bundle/'Contents/Resources/moduleinfo.json').is_file(),"bundle metadata")
module=bundle/'Contents/x86_64-win'/bundle.name
verify('Grand Studio C5' in VST3Plugin.get_plugin_names_for_file(str(module)),'installed module scan')
a=load_plugin(str(module))
verify(a.is_instrument,"initialization")
rate=48000
def render(plugin,events,seconds):
 audio=plugin([(bytes(msg),t) for t,msg in events],duration=seconds,sample_rate=rate,num_channels=2,buffer_size=128,reset=False)
 if not np.isfinite(audio).all():raise ValueError('NaN/Inf')
 return audio
def note(n,vel=90):
 return [(0.,[144,n,vel]),(.1,[128,n,0])]
def ready(p):
 for _ in range(120):
  if np.max(np.abs(render(p,note(60),.2)))>1.e-6:return
  time.sleep(.5)
 raise RuntimeError('Sample loading timeout')
ready(a)
print('Host parameters',list(a.parameters),flush=True)
verify('program' in a.parameters,"factory program exposed")
param=a.parameters['program']
param.raw_value=0.4
time.sleep(.1)
print('program',param.raw_value,flush=True)
verify(abs(param.raw_value-.4)<.01,'program read/write')
events=[]
for n in range(21,109):
 for t,m in note(n):events.append(((n-21)*.25+t,m))
render(a,[],8)
out=render(a,events,29)
print('peak/end',float(np.max(np.abs(out))),float(np.max(np.abs(out[:,-4800:]))),flush=True)
verify(out.shape==(2,29*rate) and np.max(abs(out))>1.e-5 and np.max(abs(out[:,-4800:]))<.01,'full length finite stereo, decaying tail')
with wave.open('installed-88.wav','wb') as f:
 f.setparams((2,2,rate,0,'NONE',''));f.writeframes((np.clip(out.T,-1,1)*32767).astype('<i2').tobytes())
for n in range(21,109):
 x=render(a,note(n),8)[:,:11000]
 if np.max(abs(x))<1.e-6:raise AssertionError(n)
print('PASS 88 isolated notes',flush=True)
dry=render(a,note(60),8)
held=render(a,[(0.,[176,64,127]),*note(60),(2.,[176,64,0])],8)
rms=lambda x:float(np.mean(x*x)**.5)
print('pedal energy',rms(dry[:,rate:2*rate]),rms(held[:,rate:2*rate]),flush=True)
verify(rms(held[:,rate:2*rate])>rms(dry[:,rate:2*rate])*1.1,'CC64 holds after note off')
b=load_plugin(str(module));ready(b)
b.parameters['program'].raw_value=.8
time.sleep(.2)
x=a.raw_state;y=b.raw_state
verify(x!=y,'independent snapshots')
param.raw_value=0.;time.sleep(.1)
a.raw_state=x
time.sleep(.2)
print('state sizes',len(x),len(a.raw_state),flush=True)
verify(a.raw_state==x and b.raw_state==y,'restore, second instance unchanged')
del param,a,b;gc.collect()
print('PASS release',flush=True)
