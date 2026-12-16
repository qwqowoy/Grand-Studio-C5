#include "Voices.h"
#include "Effects.h"
#include "Keyboard.h"
#include "Player.h"
#include "Work.h"
struct Piano:AudioProcessor,private Timer{
 Bank bank;Controls controls;Work work{controls};
 float previous[2]{},bridge[2]{};int ramp=0;bool sounded=false;
 void timerCallback()override{work.poll();}
 Voices engine{bank,controls};
 Effects effects;
 Notes keyboard;Player player;
 std::atomic<float> peak[2]{},rms[2]{},us{},load{},wave[2048]{};
 std::atomic<int> cursor{},over{},clip{};
 std::thread worker;
 Piano():AudioProcessor(BusesProperties().withOutput("Stereo",AudioChannelSet::stereo(),true)),worker([this]{try{bank.load();}catch(...){bank.ready=false;}bank.finished=true;}){startTimer(12);}
 ~Piano() override{stopTimer();worker.join();}
 const String getName()const override{return "Grand Studio C5";}
 void prepareToPlay(double rate,int)override{sounded=false;ramp=0;work.transition=false;engine.prepare(rate);effects.prepare(rate);}
 void releaseResources()override{}
 bool isBusesLayoutSupported(const BusesLayout& b)const override{return b.getMainOutputChannelSet()==AudioChannelSet::stereo();}
 bool acceptsMidi()const override{return true;}
 bool producesMidi()const override{return false;}
 double getTailLengthSeconds()const override{return 45;}
 int getNumPrograms()override{return 6;}
 std::atomic<int>& program=controls.base;
 int getCurrentProgram()override{return program;}
 void setCurrentProgram(int id)override{if(isPositiveAndBelow(id,6)){controls.preset(id);work.factoryChange=id;work.transition=true;}}
 const String getProgramName(int i)override{return patches[jlimit(0,5,i)];}
 void changeProgramName(int,const String&)override{}
 void getStateInformation(MemoryBlock& b)override{auto s=work.snapshot(false);b.replaceAll(s.toRawUTF8(),s.getNumBytesAsUTF8());}
 void setStateInformation(const void* p,int n)override{work.restore(String::fromUTF8((const char*)p,n),false);}
 void processBlock(AudioBuffer<float>& a,MidiBuffer& m)override{
  ScopedNoDenormals guard;
  auto t=Time::getHighResolutionTicks();
  a.clear();int n=a.getNumSamples(),pos=0;if(!n)return;
  auto l=a.getWritePointer(0),r=a.getWritePointer(1);
  bool switching=work.transition.exchange(false);
  if(work.resetNotes.exchange(false))keyboard.send(engine,MidiMessage::allNotesOff(1));
  keyboard.poll(engine);player.begin(keyboard,engine);
  auto advance=[&](int end){
   for(int i;(i=player.nextPos(engine.sr,n))<end;){
    if(i>pos)engine.render(l+pos,r+pos,i-pos);
    pos=i;player.send(keyboard,engine);
   }
   if(end>pos)engine.render(l+pos,r+pos,end-pos);pos=end;
  };
  for(auto ev:m){
   int i=jlimit(pos,n,ev.samplePosition);
   advance(i);
   if(ev.numBytes<=3){auto msg=ev.getMessage();if(work.route(msg))keyboard.send(engine,msg);}pos=i;
  }
  advance(n);player.finish(n/engine.sr);
  m.clear();
  if(!controls.dry)effects.process(controls,l,r,n);else a.applyGain(Decibels::decibelsToGain(controls.values[45].load()));
  // Short output bridge only on a sound change. Existing voices and FDN stay live.
  const int length=jmax(1,int(engine.sr*.006));
  if(switching&&sounded){ramp=length;bridge[0]=previous[0];bridge[1]=previous[1];}
  for(int i=0;i<n&&ramp;i++,--ramp){
   float t=float(ramp)/length;t=t*t*(3-2*t);
   l[i]+=t*(bridge[0]-l[i]);r[i]+=t*(bridge[1]-r[i]);
  }
  previous[0]=l[n-1];previous[1]=r[n-1];sounded=true;
  for(int j=0;j<2;j++){
   peak[j]=jmax(peak[j]*.993f,a.getMagnitude(j,0,n));rms[j]=a.getRMSLevel(j,0,n);if(a.getMagnitude(j,0,n)>=1)clip=1;
  }
  int k=cursor;for(int i=0;i<n;i++)wave[k++&2047]=(l[i]+r[i])*.5f;cursor=k&2047;
  us=float(Time::highResolutionTicksToSeconds(Time::getHighResolutionTicks()-t)*1e6);
  load=float(us*engine.sr*.0001/n);if(load>100)++over;
 }
 bool hasEditor()const override{return true;}
 AudioProcessorEditor* createEditor()override;
};
#include "Editor.h"
AudioProcessorEditor* Piano::createEditor(){return new Studio(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Piano;}
