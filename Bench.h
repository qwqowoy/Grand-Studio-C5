#pragma once
struct Bench:Timer {
 Device& d;
 std::ofstream log;
 bool highOnly=JUCEApplication::getCommandLineParameters().contains("--bench96");
 int test=0;bool running=false;
 double began=0,initialRate=0;int initialBuffer=0;
 Bench(Device& x):d(x),log(File::getCurrentWorkingDirectory().getChildFile("hardware.txt").getFullPathName().toWideCharPointer()){
  d.bench=true;startTimer(100);
 }
 void finish(){stopTimer();d.close();log.flush();JUCEApplication::quit();}
 void results(){
  auto& dev=*d.dev;
  dev.stop();
  log<<"actual "<<dev.getCurrentSampleRate()<<" / "<<dev.getCurrentBufferSizeSamples()<<" outLatency "<<dev.getOutputLatencyInSamples()<<" xruns "<<dev.getXRunCount()<<" callbacks "<<d.recorded<<std::endl;
  if(d.failed)log<<d.failure()<<std::endl;
  for(int part=-1;part<5;part++){
   std::vector<double> v;int over=0,total=0;
   for(int i=0;i<d.recorded;i++){
    int section=jmin(4,int(total/d.hz));total+=d.widths[i];
    if(part>=0&&section!=part)continue;
    v.push_back(d.times[i]);over+=d.times[i]>1e6*d.widths[i]/d.hz;
   }
   if(v.empty())continue;
   std::sort(v.begin(),v.end());
   log<<StringArray{"all","single","repeat","chord","pedal","dense"}[part+1]<<" "<<std::accumulate(v.begin(),v.end(),0.)/v.size()<<" "<<v[v.size()*95/100]<<" "<<v[v.size()*99/100]<<" "<<v.back()<<" "<<over<<std::endl;
  }
 }
 void timerCallback()override{
  if(!d.piano.bank.finished)return;
  if(!d.piano.bank.ready){log<<"bank load failed";return finish();}
  if(running){
   int m=int((Time::getMillisecondCounterHiRes()-began)/100);
   if(!d.failed&&m<112){
    auto& c=d.piano.controls;
    if(m%7==0){d.piano.setCurrentProgram(m/7%6);c.room(1+m/7%6);}
    c.velocity.set(shape(m%6),m%6);
    c.values[42]=.4f+.08f*m;c.values[44]=15.f+m%13;
    return;
   }
   results();running=false;
  }
  if(!test){
   for(int i:{1,2,0}){d.scan(i);log<<apiNames[i]<<" "<<d.names.joinIntoString(" | ")<<std::endl;}
   String err=d.select(yamaha);
   if(err.isNotEmpty()){log<<err<<std::endl;return finish();}
   initialRate=d.dev->getCurrentSampleRate();initialBuffer=d.dev->getDefaultBufferSize();
   log<<"initial "<<initialRate<<" default "<<initialBuffer<<" outputs "<<d.dev->getOutputChannelNames().joinIntoString(", ")<<std::endl;
   log<<"rates ";for(auto f:d.dev->getAvailableSampleRates())log<<f<<" ";
   log<<"\nbuffers ";for(auto f:d.dev->getAvailableBufferSizes())log<<f<<" ";log<<std::endl;
   log<<"scenario mean_us p95_us p99_us max_us overruns"<<std::endl;
  }
  if(highOnly&&test>0)test=9;
  if(test==9){
   if(initialRate>0&&initialBuffer>0)log<<"restore "<<initialRate<<" "<<initialBuffer<<" "<<d.start(initialRate,initialBuffer)<<std::endl;
   return finish();
  }
  int rate=test<3?44100:test<6?48000:96000,block=64<<(test%3);++test;
  if(highOnly){rate=96000;block=initialBuffer;}
  log<<"requested "<<rate<<" "<<block<<std::endl;
  if(!d.dev->getAvailableSampleRates().contains(double(rate))||!d.dev->getAvailableBufferSizes().contains(block)){log<<"not advertised"<<std::endl;return;}
  d.piano.controls.room(5);auto err=d.start(rate,block);
  if(err.isNotEmpty()){log<<err<<std::endl;return;}
  running=true;began=Time::getMillisecondCounterHiRes();
 }
};
