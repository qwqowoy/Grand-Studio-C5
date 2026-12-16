#pragma once
#include <numeric>
#include <fstream>
static_assert(JUCE_ASIO && JUCE_WASAPI);
const String yamaha="Yamaha Steinberg USB ASIO";
const StringArray apiNames{"ASIO","WASAPI Exclusive","WASAPI Shared"};
struct Device:AudioIODeviceCallback,MidiInputCallback{
 Piano piano;
 using Type=AudioIODeviceType;
 std::unique_ptr<Type> type;
 std::unique_ptr<AudioIODevice> dev;
 std::unique_ptr<MidiInput> input;
 StringArray names;
 int api=0;
 MidiBuffer midi;
 struct Packet {uint8 bytes[3];int size;double time;};
 Packet packets[2048]{};
 AbstractFifo fifo{2048};
 std::atomic<bool> panic{},failed{};
 std::atomic<int> drops{},callbacks{};
 std::atomic<float> cpu{};
 CriticalSection errorMutex;
 String error;
 bool bench=false;
 int frames=0,next=0,recorded=0;
 double hz=48000;
 double times[32768]{};
 int widths[32768]{};
 Device(){midi.ensureSize(65536);}
 ~Device(){if(input)input->stop();close();}
 void close(){
  if(dev){dev->stop();dev->close();dev.reset();}
 }
 void scan(int id){
  close();api=id;
  type.reset(id==0?Type::createAudioIODeviceType_ASIO():Type::createAudioIODeviceType_WASAPI(id==1?WASAPIDeviceMode::exclusive:WASAPIDeviceMode::shared));
  names.clear();if(type){type->scanForDevices();names=type->getDeviceNames(false);}
 }
 String select(String name){
  close();failed=false;
  if(!names.contains(name))return "Device unavailable: "+name;
  dev.reset(type->createDevice(name,{}));
  if(!dev)return "createDevice failed: "+name;
  if(dev->getLastError().isNotEmpty())return dev->getLastError();
  if(dev->getOutputChannelNames().size()<2)return "No stereo outputs: "+name;
  return {};
 }
 String start(double rate,int block,int pair=0){
  if(!dev)return "No device";
  dev->stop();if(dev->isOpen())dev->close();
  failed=false;callbacks=0;cpu=0;
  BigInteger mask;mask.setRange(pair*2,2,true);
  auto s=dev->open({},mask,rate,block);
  if(s.isNotEmpty())return s;
  if(!dev->isOpen()||dev->getActiveOutputChannels().countNumberOfSetBits()!=2)return "Driver cannot open this stereo pair";
  dev->start(this);
  if(!dev->isPlaying())return "Start failed: "+dev->getLastError();
  return {};
 }
 void handleIncomingMidiMessage(MidiInput*,const MidiMessage& m)override{
  if(m.getRawDataSize()>3)return;
  auto slot=fifo.write(1);
  if(!slot.blockSize1){panic=true;++drops;return;}
  auto& b=packets[slot.startIndex1];b.size=m.getRawDataSize();b.time=m.getTimeStamp();
  std::memcpy(b.bytes,m.getRawData(),b.size);
 }
 void audioDeviceAboutToStart(AudioIODevice* d)override{
  hz=d->getCurrentSampleRate();int n=d->getCurrentBufferSizeSamples();
  piano.setRateAndBufferSizeDetails(hz,n);piano.prepareToPlay(hz,n);
  frames=next=recorded=0;
 }
 void audioDeviceStopped()override{piano.releaseResources();}
 void audioDeviceError(const String& msg)override{
  const ScopedLock guard(errorMutex);error=msg;failed=true;
 }
 String failure(){const ScopedLock guard(errorMutex);return error;}
 void scenario(int n){
  // 0-1 single, 1-2 repeats, 2-3 chords, 3-4 pedal, 4-7 dense sustained notes.
  while(next<frames+n){
   double t=next/hz;int pos=next-frames;
   auto add=[&](MidiMessage m){midi.addEvent(m,pos);};
   auto key=[&](int k){add(MidiMessage::noteOn(1,k,uint8(97)));};
   if(next==0)key(60);
   else if(t<1)add(MidiMessage::noteOff(1,60));
   else if(t<2){add(MidiMessage::noteOff(1,60));key(60);}
   else if(t<3){add(MidiMessage::allNotesOff(1));for(int k:{33,40,45,48,52,55,60,64,67,72,76,79})key(k);}
   else {
    add(MidiMessage::controllerEvent(1,64,127));
    int k=21+(next/73)%88;key(k);add(MidiMessage::noteOff(1,k));
   }
   next+=roundToInt(hz*(t<1?.5:t<2?.0625:t<3?.25:t<4?.04:.006));
  }
  frames+=n;
 }
 void audioDeviceIOCallbackWithContext(const float* const*,int,float* const* out,int channels,int n,const AudioIODeviceCallbackContext&)override{
  auto before=Time::getHighResolutionTicks();
  if(channels!=2||!out[0]||!out[1]){for(int j=0;j<channels;j++)if(out[j])FloatVectorOperations::clear(out[j],n);return;}
  AudioBuffer<float> buffer(out,2,n);
  if(bench)scenario(n);
  else{
   auto read=fifo.read(fifo.getNumReady());
   double now=Time::getMillisecondCounterHiRes()*.001;
   read.forEach([&](int i){auto& b=packets[i];midi.addEvent(b.bytes,b.size,jlimit(0,n-1,int(n+jlimit(-1.,0.,b.time-now)*hz)));});
   if(panic.exchange(false))midi.addEvent(MidiMessage::allNotesOff(1),n-1);
  }
  piano.processBlock(buffer,midi);
  if(bench)buffer.clear();
  double us=1e6*Time::highResolutionTicksToSeconds(Time::getHighResolutionTicks()-before);
  cpu=float(.95*cpu.load()+.05*us*hz/(n*10000.));
  if(bench&&recorded<32768){widths[recorded]=n;times[recorded++]=us;}
  ++callbacks;
 }
};
