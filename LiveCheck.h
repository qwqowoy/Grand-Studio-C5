#pragma once
struct LiveCheck:Timer {
 Device& d;Window& win;File root;String args;int startCount=0,ticks=0,step=0;
 std::ofstream log;
 LiveCheck(Device& dev,Window& w,File dir,String mode):d(dev),win(w),root(dir),args(mode),
  log(dir.getChildFile(mode+".txt").getFullPathName().toWideCharPointer()){startTimer(100);}
 void finish(bool ok){
  log<<(ok?"PASS":"FAIL")<<std::endl;
  stopTimer();JUCEApplication::getInstance()->setApplicationReturnValue(ok?0:2);JUCEApplication::quit();
 }
 void timerCallback()override{
  auto& body=*static_cast<Surface*>(win.getContentComponent());auto& panel=*body.settings;
  auto& e=static_cast<Studio&>(*body.editor);auto& w=d.piano.work;auto& c=w.c;
  if(++ticks>800)return finish(false);
  if(args.contains("-missing")){
   if(ticks<8)return;
   log<<panel.status.getText()<<std::endl;
   return finish(!d.dev&&!panel.online&&panel.missingMidi&&d.api==0);
  }
  if(!panel.online||!d.piano.bank.ready)return;
  if(step==0){
   log<<panel.summary<<" "<<d.dev->getName()<<" "<<panel.port.getText()<<std::endl;
   {auto out=root.getChildFile("audio.png").createOutputStream();if(out){out->setPosition(0);out->truncate();PNGImageFormat().writeImageToStream(panel.createComponentSnapshot(panel.getLocalBounds()),*out);}}
   if(args.contains("--isolated-desktop")){
    auto out=root.getChildFile(args.contains("-read")?"english.png":"chinese.png").createOutputStream();
    if(out){out->setPosition(0);out->truncate();PNGImageFormat().writeImageToStream(e.createComponentSnapshot(e.getLocalBounds()),*out);}
   }
   if(args.contains("-read")){
    auto name=w.slots.read(0);Controls slot;
    auto xml=XmlDocument::parse(root.getChildFile("device-3.xml"));
    bool deviceMatches=xml&&xml->getStringAttribute("name")==d.dev->getName()&&xml->getIntAttribute("rate")==int(d.hz)&&xml->getIntAttribute("buffer")==d.dev->getCurrentBufferSizeSamples()&&xml->getStringAttribute("midi")== (d.input?d.input->getIdentifier():String());
    log<<"device="<<deviceMatches<<" active="<<w.active<<" bank="<<w.bank<<" slot="<<w.selected<<" wet="<<c.values[44].load()<<" title="<<w.title<<" window="<<w.window<<std::endl;
    return finish(deviceMatches&&w.active==0&&w.bank==2&&w.selected==18&&w.title=="Snow"&&c.values[44]==39&&c.key[1][30]==-4.5f&&w.channel==3&&w.source(45)==11&&c.english&&e.page==0&&slot.restore(name)&&slot.values[44]==21&&w.clean!=c.json());
   }
   Controls seed;seed.room(5);auto raw=Slots::named(seed.json(),"Snow");
   if(!w.slots.put(0,raw,w.slots.read(0)))return finish(false);
   w.prompt=false;e.navigate(3);e.library.pick(0);e.library.cells[0].onClick();
   w.assign(45,11);w.channel=3;c.english=true;c.values[44]=31;c.key[1][30]=-4.5f;
   e.library.pick(18);e.navigate(0);startCount=d.callbacks;
  }
  ++step;
  if(step==22){
   Controls temp;Work saved(temp);bool ok=Session(root).load(saved)&&temp.values[44]==31;
   log<<"debounced="<<ok<<std::endl;if(!ok)return finish(false);w.channel=0;e.navigate(4);
  }
  if(step==28){log<<"fullscreen="<<win.isFullScreen()<<std::endl;if(!win.isFullScreen())return finish(false);e.navigate(0);}
  if(step>=32&&step<132){
   auto& k=e.knobs[28];k.setValue((step%20-10)*.12,sendNotificationSync);
   if(step%10==0)e.navigate((step/10)%4);
   if(step%20==0)c.room(1+(step/20)%6);
  }
  if(step==145){
   auto* dev=d.dev.get();dev->stop();int over=0;double sum=0,mx=0;
   for(int i=0;i<d.recorded;i++){sum+=d.times[i];mx=jmax(mx,d.times[i]);over+=d.times[i]>1e6*d.widths[i]/d.hz;}
   log<<"UI callbacks="<<d.callbacks.load()-startCount<<" recorded="<<d.recorded<<" mean="<<sum/jmax(1,d.recorded)<<" max="<<mx<<" over="<<over<<" xruns="<<dev->getXRunCount()<<std::endl;
   w.channel=3;c.values[44]=39;w.bank=2;w.selected=18;finish(!win.isFullScreen()&&d.callbacks>startCount+100);
  }
 }
};
