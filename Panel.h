#pragma once
static String zh(const char* s){return String::fromUTF8(s);}
struct Settings:Component,Timer {
 Device& d;
 File config;
 ComboBox api,driver,rate,block,pair,port;
 Label labels[6],status,meter;
 TextButton apply,reset,panelButton;
 Array<MidiDeviceInfo> ports;
 Skin skin;
 bool pending=false,online=false,missingMidi=false;
 String wanted;
 File previousConfig=config.getSiblingFile("device-3.prev.xml");
 static bool valid(const XmlElement* x){
  return x&&x->hasTagName("AUDIO")&&isPositiveAndBelow(x->getIntAttribute("api",-1),3)&&x->getStringAttribute("name").isNotEmpty()&&x->getIntAttribute("rate")>0&&x->getIntAttribute("buffer")>0;
 }
 double lastTick=0;
 int previous=0;
 Settings(Device& device,File dir):d(device),config(dir.getChildFile("device-3.xml")){
  setLookAndFeel(&skin);
  bool en=d.piano.controls.english;
  auto names=StringArray::fromTokens(en?"Audio API|Output device|Sample rate|Buffer|Channels|MIDI input":zh("音訊介面|輸出裝置|取樣率|緩衝區|輸出聲道|MIDI 輸入"),"|","");
  int i=0;
  for(auto b:{&api,&driver,&rate,&block,&pair,&port}){
   auto& l=labels[i];l.setText(names[i],dontSendNotification);
   addAndMakeVisible(l);l.setBounds(20,16+44*i,140,36);
   addAndMakeVisible(b);b->setBounds(165,16+44*i,405,34);i++;
  }
  for(auto b:{&apply,&reset,&panelButton})addAndMakeVisible(b);
  apply.setBounds(24,295,135,36);reset.setBounds(170,295,156,36);panelButton.setBounds(336,295,234,36);
  apply.setButtonText(en?"Apply":zh("套用"));reset.setButtonText(en?"Reinitialise":zh("重新初始化"));
  panelButton.setButtonText("ASIO Control Panel");
  addAndMakeVisible(status);status.setBounds(20,340,558,72);
  addAndMakeVisible(meter);meter.setBounds(20,415,558,62);
  api.addItemList(apiNames,1);
  api.onChange=[this]{scan({},0,0,0);};
  driver.onChange=[this]{choose(0,0,0);};
  port.onChange=[this]{missingMidi=false;wanted.clear();openMidi();};
  reset.onClick=[this]{scan(driver.getText(),rate.getSelectedId(),block.getSelectedId(),pair.getSelectedItemIndex());if(apply.isEnabled())run();};
  apply.onClick=[this]{run();};
  panelButton.onClick=[this]{
   if(!d.dev)return;
   auto name=driver.getText();int channels=pair.getSelectedItemIndex();
   pending=online=false;d.dev->stop();
   d.dev->showControlPanel();
   scan(name,0,0,channels);
   if(apply.isEnabled())run();
  };
  auto xml=XmlDocument::parse(config);
  if(!valid(xml.get()))xml=XmlDocument::parse(previousConfig);
  if(!valid(xml.get()))xml=XmlDocument::parse(config.getSiblingFile("device-1.xml"));
  if(!valid(xml.get()))xml.reset();
  if(xml)wanted=xml->getStringAttribute("midi");
  int id=xml?jlimit(0,2,xml->getIntAttribute("api")):0;
  api.setSelectedItemIndex(id,dontSendNotification);
  auto selected=xml?xml->getStringAttribute("name"):d.bench?yamaha:String();
  scan(selected,xml?xml->getIntAttribute("rate"):0,xml?xml->getIntAttribute("buffer"):0,xml?xml->getIntAttribute("pair"):0);
  ports=MidiInput::getAvailableDevices();port.addItem(en?"Off":zh("關閉"),1);
  port.setSelectedId(1,dontSendNotification);
  for(auto& m:ports){
   int num=port.getNumItems()+1;port.addItem(m.name,num);
   if(xml?xml->getStringAttribute("midi")==m.identifier:d.bench&&m.name.containsIgnoreCase("CASIO"))port.setSelectedId(num,dontSendNotification);
  }
  missingMidi=wanted.isNotEmpty()&&port.getSelectedId()==1;
  if(xml||d.bench){if(apply.isEnabled())run();}
  else info(zh("請選擇裝置和 MIDI，再按套用 / Choose audio and MIDI, then Apply."));
  openMidi();
  setSize(595,490);startTimer(250);
 }
 ~Settings()override{stopTimer();setLookAndFeel(nullptr);}
 void paint(Graphics& g)override{g.fillAll(ink);}
 void info(String msg,bool err=false){
  status.setColour(Label::textColourId,err?Colours::salmon:gold);
  status.setText(msg,dontSendNotification);
 }
 void scan(String name,int f,int n,int channels){
  pending=online=false;
  d.scan(api.getSelectedItemIndex());driver.clear(dontSendNotification);
  driver.addItemList(d.names,1);
  if(name.isEmpty()&&d.names.size())name=d.names[0];
  driver.setSelectedItemIndex(d.names.indexOf(name),dontSendNotification);
  choose(f,n,channels);
  if(driver.getSelectedId()==0)info(api.getText()+" / "+name+zh("  找不到裝置，請確認連接與驅動程式。 Device unavailable."),true);
 }
 void choose(int f,int n,int channels){
  pending=online=false;
  for(auto b:{&rate,&block,&pair})b->clear(dontSendNotification);
  apply.setEnabled(false);panelButton.setEnabled(false);meter.setText({},dontSendNotification);
  auto err=d.select(driver.getText());
  if(err.isNotEmpty()){info(api.getText()+" / "+driver.getText()+" : "+err,true);return;}
  auto& dev=*d.dev;
  panelButton.setEnabled(d.api==0&&dev.hasControlPanel());
  auto rates=dev.getAvailableSampleRates();auto sizes=dev.getAvailableBufferSizes();
  for(auto r:rates)if(r>0)rate.addItem(String(int(r))+" Hz",int(r));
  for(auto s:sizes)if(s>0)block.addItem(String(s)+" samples",s);
  auto outs=dev.getOutputChannelNames();
  for(int i=0;i+1<outs.size();i+=2)pair.addItem(outs[i]+" / "+outs[i+1],1+i/2);
  if(!f)f=int(dev.getCurrentSampleRate());if(!n)n=dev.getDefaultBufferSize();
  rate.setSelectedId(f,dontSendNotification);block.setSelectedId(n,dontSendNotification);
  for(auto b:{&rate,&block})if(b->getSelectedItemIndex()<0)b->setSelectedItemIndex(0,dontSendNotification);
  pair.setSelectedItemIndex(jlimit(0,pair.getNumItems()-1,channels),dontSendNotification);
  apply.setEnabled(rate.getNumItems()&&block.getNumItems());
  info(apply.isEnabled()?zh("請套用設定 / Apply to start"):zh("驅動未提供可用格式 / No supported format"),!apply.isEnabled());
 }
 void openMidi(){
  if(d.input){d.input->stop();d.input.reset();d.panic=true;}
  int idx=port.getSelectedId()-2;
  if(idx>=0){
   d.input=MidiInput::openDevice(ports[idx].identifier,&d);
   if(!d.input){missingMidi=true;wanted=ports[idx].identifier;info("MIDI open failed: "+port.getText(),true);return;}
   d.input->start();
  }
  if(online)save();
 }
 int activePair=0;
 void save(){
  if(!d.dev||!d.dev->isPlaying())return;
  XmlElement s("AUDIO");
  s.setAttribute("api",d.api);s.setAttribute("name",d.dev->getName());
  s.setAttribute("pair",activePair);s.setAttribute("buffer",d.dev->getCurrentBufferSizeSamples());
  s.setAttribute("rate",d.dev->getCurrentSampleRate());
  if(d.input)s.setAttribute("midi",d.input->getIdentifier());
  if(missingMidi)s.setAttribute("midi",wanted);
  s.setAttribute("version",1);
  auto prior=XmlDocument::parse(config);
  if(valid(prior.get())&&prior->toString()==s.toString())return;
  if(valid(prior.get()))replaceText(previousConfig,prior->toString());else if(!previousConfig.existsAsFile())replaceText(previousConfig,s.toString());
  if(!replaceText(config,s.toString()))info("Cannot save "+config.getFullPathName(),true);
 }
 void run(){
  online=pending=false;activePair=pair.getSelectedItemIndex();
  auto e=d.start(rate.getSelectedId(),block.getSelectedId(),activePair);
  if(e.isNotEmpty()){info(api.getText()+" / "+driver.getText()+" / "+rate.getText()+" / "+block.getText()+" : "+e,true);return;}
  pending=true;lastTick=Time::getMillisecondCounterHiRes();previous=0;
  info(zh("等候驅動回呼 / Waiting for driver"));
 }
 String summary;
 void timerCallback()override{
  if(!pending&&!online){summary=zh("音訊未啟用 / Audio offline");return;}
  auto& v=*d.dev;int ticks=d.callbacks;
  double now=Time::getMillisecondCounterHiRes();
  if(previous!=ticks){previous=ticks;lastTick=now;}
  if(d.failed||now-lastTick>2500){
   info(v.getName()+" : "+(d.failed?d.failure():zh("超過 2.5 秒沒有音訊回呼，請重新初始化 / Callback timeout")),true);
   pending=online=false;v.stop();meter.setText({},dontSendNotification);return;
  }
  if(!ticks)return;
  double r=v.getCurrentSampleRate();int n=v.getCurrentBufferSizeSamples(),lat=v.getOutputLatencyInSamples();
  if(r<=0)return;
  if(pending){
   pending=false;online=true;
   bool changed=int(r)!=rate.getSelectedId()||n!=block.getSelectedId();
   info(v.getName()+(changed?zh("  驅動採用不同設定 / Driver override"):zh("  已連線 / Active")),changed);
   rate.setSelectedId(int(r),dontSendNotification);block.setSelectedId(n,dontSendNotification);
   if(missingMidi)info(zh("找不到上次 MIDI 輸入，請重新選擇 / MIDI input unavailable"),true);
   save();
  }
  summary=apiNames[d.api]+"    "+String(int(r))+" Hz    "+String(n)+" samples    OUT "+String(lat*1000./r,2)+" ms    DSP "+String(d.cpu.load(),1)+" %";
  meter.setText(summary+"\nOutput latency: "+String(lat)+" samples     XRuns: "+String(v.getXRunCount())+"    MIDI drops: "+String(d.drops.load()),dontSendNotification);
 }
};
struct Surface:Component,Timer {
 Device& d;
 std::unique_ptr<AudioProcessorEditor> editor;
 TextButton setup;
 Label readout;
 struct DeviceDialog:DialogWindow{using DialogWindow::DialogWindow;void closeButtonPressed()override{setVisible(false);}} dialog{zh("音訊裝置設定   /   Audio devices"),ink,true,true};
 Settings* settings;
 Surface(Device& dev,File dir):d(dev),editor(d.piano.createEditor()){
  addAndMakeVisible(*editor);addAndMakeVisible(setup);addAndMakeVisible(readout);
  setup.setButtonText(zh("音訊設定 / Audio"));setup.onClick=[this]{show();};
  dialog.setContentOwned(settings=new Settings(d,dir),true);
  setSize(1200,838);startTimer(350);
 }
 void show(){dialog.centreAroundComponent(this,595,490);dialog.setVisible(true);dialog.toFront(true);}
 bool warned=false;
 void timerCallback()override{
  readout.setText(settings->summary,dontSendNotification);
  if(settings->online&&!settings->missingMidi)warned=false;
  if((!settings->online||settings->missingMidi)&&!settings->pending&&!warned){warned=true;show();}
 }
 void paint(Graphics& g)override{g.fillAll(ink);}
 void resized()override{
  setup.setBounds(12,4,160,30);readout.setBounds(184,2,getWidth()-190,34);
  editor->setBounds(0,38,getWidth(),getHeight()-38);
 }
};
struct Window:DocumentWindow,private Timer{
 Work& work;Saver saver;
 void capture(bool final){
  if(!isFullScreen()&&!isMinimised())work.window=getWindowStateAsString();
  saver.tick(work,final);
  if(saver.failed)setName("Grand Studio C5 - Session save failed");
 }
 void timerCallback()override{capture(false);}
 ~Window()override{stopTimer();capture(true);}

 Window(Device& d,File dir):DocumentWindow("Grand Studio C5",ink,allButtons),work(d.piano.work),saver(Session(dir)){
  setUsingNativeTitleBar(true);auto* body=new Surface(d,dir);setContentOwned(body,true);
  static_cast<Studio&>(*body->editor).fullscreen=[this](bool enabled){setFullScreen(enabled);};
  setResizable(true,false);setResizeLimits(900,638,2100,1438);
  getConstrainer()->setFixedAspectRatio(1200./838);
  if(work.window.isEmpty()||!restoreWindowStateFromString(work.window))centreWithSize(getWidth(),getHeight());setVisible(true);startTimer(125);
 }
 void closeButtonPressed()override{JUCEApplication::quit();}
};

