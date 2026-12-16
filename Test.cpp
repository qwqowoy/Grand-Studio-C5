#include "Piano.cpp"
#include <iostream>
#include <numeric>
using std::cout;
void check(bool cond,const char* what){if(!cond){std::cerr<<"FAIL "<<what<<std::endl;std::exit(2);}}
#include "Check3.h"
void save(String path,AudioBuffer<float>& a){
 File f=File::getCurrentWorkingDirectory().getChildFile("listen/"+path+".wav");
 auto out=f.createOutputStream();check(out!=nullptr,"wav output");out->setPosition(0);out->truncate();
 WavAudioFormat format;
 std::unique_ptr<AudioFormatWriter> w(format.createWriterFor(out.release(),48000,2,24,{},0));
 check(w&&w->writeFromAudioSampleBuffer(a,0,a.getNumSamples()),"writing");
}
void stats(std::vector<double>& v,double rate,int block,int maxVoices){
 std::sort(v.begin(),v.end());
 cout<<rate<<","<<block<<","<<maxVoices<<","<<std::accumulate(v.begin(),v.end(),0.)/v.size()<<","<<v[v.size()*95/100]<<","<<v[v.size()*99/100]<<","<<v.back()<<","<<std::count_if(v.begin(),v.end(),[&](auto x){return x>1e6*block/rate;})<<std::endl;
}
int main(int argc,char** argv){
 ScopedJuceInitialiser_GUI init;
 auto ptr=std::make_unique<Piano>();auto& p=*ptr;
 auto& b=p.bank;
 auto dir=File::getCurrentWorkingDirectory().getChildFile("listen");dir.createDirectory();
 p.prepareToPlay(48000,128);
 {std::unique_ptr<AudioProcessorEditor> ui(p.createEditor());
 auto img=ui->createComponentSnapshot(ui->getLocalBounds());
 auto stream=dir.getChildFile("preview.png").createOutputStream();stream->setPosition(0);stream->truncate();PNGImageFormat().writeImageToStream(img,*stream);
 auto& ed=static_cast<Studio&>(*ui);check3(p,ed,dir); // P3 verification
 for(int id:{0,6,7,8,9}){
  ed.page=id==9?3:1;ed.group=id;ed.layout();
  auto out=dir.getChildFile("page"+String(id)+".png").createOutputStream();out->setPosition(0);out->truncate();
  PNGImageFormat().writeImageToStream(ui->createComponentSnapshot(ui->getLocalBounds()),*out);
 }}
 if(argc>1&&String(argv[1])=="preview")return 0;
 for(int i=0;i<1800&&!b.finished;i++)Thread::sleep(100);
 check(b.ready,"bank");
 check(b.count==641,"sample count");
 for(int n=21;n<=108;n++)for(int v=1;v<=127;v++){
  check(b.keys[1][n][v].wav!=nullptr,"key release");
  for(int j:{2,3})check((b.keys[j][n][v].wav!=nullptr)==(n<=88),"harmonics");
 }
 cout<<"Stereo samples "<<b.count<<" bytes "<<b.bytes<<std::endl;
 for(int n=21;n<=108;n++){
  int layers=0;
  for(int v=1;v<=127;v++){auto& z=b.keys[0][n][v];check(z.wav&&z.layer>=1&&z.layer<=16,"map");layers|=1<<(z.layer-1);}
  check(layers==65535,"16 layers");
 }
 auto& ctrl=p.controls;
 for(int id=0;id<6;id++){
  ctrl.velocity.set(shape(id),id);
  for(int j=1;j<=127;j++)check(ctrl.velocity.lut[j]>=ctrl.velocity.lut[j-1]&&ctrl.velocity.lut[j]>=1,"monotone");
 }
 ctrl.velocity.set(shape(0),0);
 for(int i=0;i<128;i++)check(ctrl.velocity.lut[i]==i,"identity LUT");
 auto original=p.controls.json();p.controls.preset(3);check(p.controls.restore(original)&&p.controls.json()==original,"json");
 MidiBuffer midi;midi.ensureSize(4096);AudioBuffer<float> a(2,128);
 Slots slots(dir.getChildFile("QA"));
 for(int id=0;id<32;id++){
  ctrl.preset(id%6);ctrl.room(id%7);ctrl.velocity.set(shape(id%6),id%6);ctrl.key[3][id]=float(id);
  auto raw=ctrl.json(),data=Slots::named(raw,Slots::code(id));
  check(data.isNotEmpty()&&slots.put(id,data,slots.read(id)),"write slot");
  check(!slots.put(id,data,"stale"),"overwrite guard");
  Controls fresh;check(fresh.restore(slots.read(id))&&fresh.json()==raw,"slot roundtrip");
  MemoryBlock saved;p.getStateInformation(saved);ctrl.preset(0);
  p.setStateInformation(saved.getData(),int(saved.getSize()));check(ctrl.json()==raw,"host state");
 }
 check(ctrl.restore(original),"reset");
 cout<<"P2 LUT, 32 slots and host snapshots passed"<<std::endl;
 auto dispatch=[&](MidiMessage msg){p.engine.event(msg);};
 auto on=[&](int n){dispatch(MidiMessage::noteOn(1,n,uint8(92)));};
 auto off=[&](int n){dispatch(MidiMessage::noteOff(1,n));};
 auto cc=[&](int id,int v){dispatch(MidiMessage::controllerEvent(1,id,v));};
 auto reset=[&]{p.prepareToPlay(48000,128);};
 auto locate=[&](int n)->Voice&{for(auto& v:p.engine.pool)if(!v.kind&&v.z&&v.note==n)return v;throw std::runtime_error("voice absent");};
 for(int i=0;i<7;i++){
  ctrl.velocity.set(shape(i),i);on(60);dispatch(MidiMessage::noteOn(1,60,uint8(0)));
  check(!locate(60).held,"zero velocity is note off");reset();
 }
 {
  auto initial=ctrl.json();reset();on(60);
  for(int i=0;i<12;i++)p.processBlock(a,midi);
  float delta=0;
  for(int id=0;id<32;id++){
   float end[2]{a.getSample(0,a.getNumSamples()-1),a.getSample(1,a.getNumSamples()-1)};
   check(p.work.recall(id,slots.read(id)),"live recall");
   p.processBlock(a,midi);
   for(int ch=0;ch<2;ch++)delta=jmax(delta,std::abs(end[ch]-a.getSample(ch,0)));
   check(locate(60).held,"held across recall");
   for(int i=0;i<5;i++)p.processBlock(a,midi);
  }
  off(60);p.processBlock(a,midi);check(!locate(60).held&&delta<1e-6f,"switch continuity");
  cout<<"32 held recalls, max boundary delta "<<delta<<std::endl;
  check(ctrl.restore(initial),"restore switch fixture");reset();
 }
 ctrl.velocity.set(shape(0),0);
 on(60);cc(66,127);on(62);off(60);off(62);
 p.processBlock(a,midi);
 check(locate(60).env==1&&locate(62).env<1,"sostenuto");
 cc(66,0);p.processBlock(a,midi);check(locate(60).env<1,"sostenuto up");
 reset();cc(67,127);on(60);check(locate(60).vel<92,"soft");reset();
 cc(64,32);on(60);off(60);p.processBlock(a,midi);float partial=locate(60).env;
 cc(64,127);p.processBlock(a,midi);check(partial<1&&partial==locate(60).env,"recapture");
 on(60);off(60);int repeated=0;for(auto& v:p.engine.pool)if(v.z&&!v.kind&&v.note==60)++repeated;
 check(repeated==2,"repeat");
 reset();on(60);off(60);p.processBlock(a,midi);check(locate(60).env<partial,"half");
 for(int j=0;j<=2;j++){
  reset();p.controls.values[47]=float(j);
  for(int i=0;i<(64<<j)+10;i++)on(21+i%88);
  p.processBlock(a,midi);int live=0;for(auto& v:p.engine.pool)if(v.z)++live;
  check(live==(64<<j),"stealing");
 }
 reset();p.controls.values[45]=0;float diff=0,peak=0;int roots=0;
 cout<<"Pedals, repeat, 64/128/256 limits, state passed"<<std::endl;
 for(int n=21;n<=108;n++){
  for(int v=1;v<=127;v++){
   auto& z=b.keys[0][n][v];if(v>1&&z.layer==b.keys[0][n][v-1].layer)continue;
   for(auto& voice:p.engine.pool)voice={};
   midi.addEvent(MidiMessage::noteOn(1,n,uint8(v)),0);p.processBlock(a,midi);
   check(p.engine.last.load()==&z,"velocity");
   for(int j=0;j<2;j++)for(int i=0;i<128;i++)check(std::isfinite(a.getSample(j,i)),"finite");
  }
  for(auto& voice:p.engine.pool)voice={};
  auto& z=b.keys[0][n][127];
  midi.addEvent(MidiMessage::noteOn(1,n,uint8(127)),0);
  if(z.root==n&&z.tune==0)++roots;
  for(int m=0;m<150;m++){
   p.processBlock(a,midi);peak=jmax(peak,a.getMagnitude(0,128));
   if(z.root==n&&z.tune==0)for(int j=0;j<2;j++)for(int i=0;i<128;i++)
    diff=jmax(diff,std::abs(a.getSample(j,i)-z.wav->getSample(j,16+m*128+i)*z.gain));
  }
 }
 cout<<"Max dry root error "<<diff<<" ff peak dB "<<Decibels::gainToDecibels(peak)<<std::endl;
 cout<<"Roots "<<roots<<std::endl;check(roots>0&&diff<1e-5&&peak>0,"identity");
 reset();p.setCurrentProgram(0);
 for(int strike:{120,127}){reset();for(int n:{36,48,55,60,64,67,72,76})dispatch(MidiMessage::noteOn(1,n,uint8(strike)));
 float chord=0;
 for(int i=0;i<750;i++){p.processBlock(a,midi);chord=jmax(chord,a.getMagnitude(0,128));}
 cout<<"8-note v"<<strike<<" peak "<<Decibels::gainToDecibels(chord)<<std::endl;}
 for(int id=0;id<7;id++){
  ctrl.room(id);reset();float mx=0;
  for(int n:{36,48,55,60,64,67,72,76})dispatch(MidiMessage::noteOn(1,n,uint8(127)));
  for(int i=0;i<750;i++){p.processBlock(a,midi);mx=jmax(mx,a.getMagnitude(0,128));}
  cout<<"FF "<<spaces[id]<<" peak "<<Decibels::gainToDecibels(mx)<<std::endl;
  check(mx<1,"room chord clips");
 }
 AudioBuffer<float> song(2,48000*12);
 double target=0;
 MidiMessageSequence phrase;
 auto add=[&](int step,MidiMessage m){m.setTimeStamp(step*120.);phrase.addEvent(m);};
 int notes[]={48,55,60,64,67,72,76,79,74,71,67,60,45,52,57,60,64,69,72,76,74,72,69,64,41,48,53,57,60,65,69,72};
 for(int i=0;i<32;i++){add(i,MidiMessage::noteOn(1,notes[i],uint8(36+int(65*sin(i*.093)))));add(i+2,MidiMessage::noteOff(1,notes[i]));}
 for(int i:{0,12,24,32}){add(i,MidiMessage::controllerEvent(1,64,110));add(i==32?39:i==24?32:i+12,MidiMessage::controllerEvent(1,64,0));}
 for(int n:{36,48,55,64,67,72}){add(32,MidiMessage::noteOn(1,n,uint8(90)));add(37,MidiMessage::noteOff(1,n));}
 phrase.updateMatchedPairs();
 MidiFile file;file.setTicksPerQuarterNote(240);file.addTrack(phrase);
 {auto stream=dir.getChildFile("phrase.mid").createOutputStream();stream->setPosition(0);stream->truncate();file.writeTo(*stream);}
 file.convertTimestampTicksToSeconds();
 for(int id=0;id<14;id++){
  p.setCurrentProgram(id<6?id:0);if(id==13){ctrl.room(5);ctrl.values[55]=1;}else if(id>=6)ctrl.room(id-6);dir.getChildFile(String(id)+".json").replaceWithText(p.controls.json());p.prepareToPlay(48000,128);int k=0;
  for(int i=0;i<song.getNumSamples();i+=128){
   while(k<file.getTrack(0)->getNumEvents()){
    auto& msg=file.getTrack(0)->getEventPointer(k)->message;
    int pos=roundToInt(msg.getTimeStamp()*48000)-i;if(pos>=128)break;
    if(!msg.isMetaEvent())midi.addEvent(msg,pos);++k;
   }
   p.processBlock(a,midi);for(int j=0;j<2;j++)song.copyFrom(j,i,a,j,0,128);
  }
  double power=0,mono=0;
  for(int i=0;i<song.getNumSamples();i++){
   double l=song.getSample(0,i),r=song.getSample(1,i);power+=.5*(l*l+r*r);mono+=.25*(l+r)*(l+r);
  }
  double rms=sqrt(power/song.getNumSamples());if(!id)target=rms;
  cout<<(id==13?"Bypass":id<6?patches[id]:spaces[id-6])<<" peak "<<Decibels::gainToDecibels(song.getMagnitude(0,song.getNumSamples()))<<" rms "<<20*log10(rms)<<" mono delta "<<10*log10(mono/power)<<std::endl;
  check(rms>0&&std::isfinite(rms),"render");
  if(id>=6){save(id==13?"Bypass":spaces[id-6],song);continue;}
  save(String(id),song);song.applyGain(float(target/rms));save(String(id)+"m",song);
 }
 cout<<"Hz,block,max voices,mean us,P95,P99,max,overruns"<<std::endl;
 p.setCurrentProgram(0);
 for(int rate:{44100,48000,88200,96000})for(int block:{128,256}){
  a.setSize(2,block);p.prepareToPlay(rate,block);std::vector<double> times;int high=0;
  for(int i=0;i<rate*7/block;i++){
   if(i==0)midi.addEvent(MidiMessage::controllerEvent(1,64,127),0);
   if(i%3==0&&i<900){
    int n=21+(i/3)%88;midi.addEvent(MidiMessage::noteOn(1,n,uint8(1+i%127)),0);midi.addEvent(MidiMessage::noteOff(1,n),block-1);
   }
   if(i==900)midi.addEvent(MidiMessage::controllerEvent(1,64,38),0);
   if(i==1000)midi.addEvent(MidiMessage::controllerEvent(1,64,100),0);
   p.processBlock(a,midi);times.push_back(p.us.load());high=jmax(high,p.engine.active.load());
   check(std::isfinite(a.getMagnitude(0,block)),"stress");
  }stats(times,rate,block,high);
 }

 p.prepareToPlay(48000,128);a.setSize(2,128);
 check(p.player.queue(dir.getChildFile("phrase.mid")),"MIDI import");
 for(int i=0;i<45000;i++){
  if(i>4500&&i%75==0){int n=21+i/75%88;midi.addEvent(MidiMessage::noteOn(1,n,uint8(1+i%127)),4);midi.addEvent(MidiMessage::noteOff(1,n),127);}
  p.processBlock(a,midi);check(std::isfinite(a.getMagnitude(0,128)),"long");
 }
 check(!p.player.playing,"MIDI finish");
 cout<<"120s playback passed"<<std::endl;
 ctrl.preset(0);ctrl.room(5);reset();
 cc(64,127);float longestPeak=0;int maximum=0;
 for(int i=0;i<45000;i++){
  if(i%50==0){
   int note=36+(i/50*7)%48;
   midi.addEvent(MidiMessage::noteOn(1,note,uint8(40+(i/50)%62)),0);
   midi.addEvent(MidiMessage::noteOff(1,note),110);
  }
  if(i%1000==0){ctrl.room(1+i/1000%6);ctrl.velocity.set(shape(i/1000%6),i/1000%6);}
  p.processBlock(a,midi);maximum=jmax(maximum,p.engine.active.load());
  float peakNow=a.getMagnitude(0,128);check(std::isfinite(peakNow),"sustain");longestPeak=jmax(longestPeak,peakNow);
 }
 cc(64,0);cout<<"120 s CC64 down, 900 strikes, voices incl. fades "<<maximum<<" peak "<<Decibels::gainToDecibels(longestPeak)<<std::endl;
 for(int id=1;id<=6;id++){
  Hall hall;hall.prepare(48000);ctrl.room(id);ctrl.values[44]=100;hall.begin(ctrl);
  double total=0,tail=0,last=0;
  for(int i=0;i<48000*10;i++){
   float l=i==0?1.f:0.f,r=l;hall.sample(l,r);
   double e=double(l)*l+double(r)*r;total+=e;
   if(i>24000)tail+=e;
   if(i>9*48000)last+=e;
  }
  check(std::isfinite(total)&&total>0&&last<1e-6*total,"tail");
  cout<<spaces[id]<<" 100% wet impulse, energy after 500ms "<<10*log10(tail/total)<<" dB, after 9s "<<10*log10(jmax(1e-30,last/total))<<" dB"<<std::endl;
 }

}
