#include <BinaryData.h>
#include "Curve.h"
#include "VelocityView.h"
#include "Library.h"
#include "Tips.h"
#include "MidiPage.h"
struct Studio:AudioProcessorEditor,private Timer{
 Piano& p;Controls& c;Skin skin;Component canvas;
 Keys keys;Curve curve;
 VelocityView velocityView{c};Library library{p.work};
 int revision=-1;TextButton home,resources;
 ComboBox patch,mode,tab,row,roomBox;
 TextButton clearClip,saveAs;Label dirty;int checkTick=0;
 TextButton lang,save,open,dry,ab,test,play,edit[4];
 MidiPage midiPage{p.work};TextButton leave,goBack,undoButton,redoButton;
 std::function<void(bool)> fullscreen;
 std::vector<String> back,forward;
 bool dragging=false;int lastKnob=-1,activity=0,flash=0;double lastEdit=0;
 FineSlider knobs[N];Label labels[N];TooltipWindow tips{this,450};
 String other;int page=0,group=0,seq=-1;
 std::unique_ptr<FileChooser> chooser;
 dsp::FFT fft{11};float data[4096]{};
 Studio(Piano& proc):AudioProcessorEditor(proc),p(proc),c(p.controls),keys(p.keyboard),curve(c){
  setLookAndFeel(&skin);addAndMakeVisible(canvas);canvas.setSize(1200,800);
  auto add=[&](Component& a,int x,int y,int w,int h=36){canvas.addAndMakeVisible(a);a.setBounds(x,y,w,h);};
  add(mode,367,25,138);add(patch,516,25,212);add(open,737,25,111);add(save,857,25,76);add(saveAs,940,25,107);add(lang,1056,25,116);
  add(midiPage,28,142,1144,448);
  add(leave,1010,18,160,48);leave.onClick=[this]{navigate(0);};
  add(goBack,1022,94,150,36);goBack.onClick=[this]{navigate(0);};
  add(undoButton,803,96,94);add(redoButton,905,96,94);
  undoButton.onClick=[this]{undoStep(false);};redoButton.onClick=[this]{undoStep(true);};
  add(resources,477,611,92,30);resources.setButtonText("C5 / ...");
  resources.setTooltip(String::fromUTF8("關於與採樣位置 / About and samples"));
  resources.onClick=[this]{about();};
  add(dirty,331,25,34);dirty.setColour(Label::textColourId,gold);
  add(clearClip,1104,611,72,29);clearClip.setVisible(false);clearClip.onClick=[this]{p.clip=0;};
  add(velocityView,28,150,1144,446);add(library,28,142,1144,455);add(roomBox,268,100,338);
  roomBox.onChange=[this]{if(roomBox.getSelectedId()){mark();c.room(roomBox.getSelectedItemIndex());layout();}};
  setWantsKeyboardFocus(true);
  add(home,25,24,307,40);home.setAlpha(0.f);home.setTooltip("Home / Esc");home.onClick=[this]{navigate(0);};
  library.guard=[this](auto next){confirmChange(next);};
  p.work.request=[this](int n){library.recall(n);};
  curve.changing=velocityView.changing=[this]{mark();};
  library.changed=[this]{back.clear();forward.clear();lastKnob=-1;
    for(auto& h:curve.history)h.clear();for(auto& h:curve.future)h.clear();velocityView.undo.clear();velocityView.redo.clear();velocityView.select(-1);layout();};
  add(tab,28,100,202);add(row,250,100,160);add(curve,28,151,1144,445);
  for(int i=0;i<4;i++){add(edit[i],430+i*108,100,100);edit[i].onClick=[this,i]{curve.action(i);};}
  add(keys,28,665,1144,110);add(dry,28,100,180);add(ab,220,100,140);add(test,374,100,180);add(play,570,100,180);
  for(int i=0;i<N;i++){
   auto& s=knobs[i];auto a=params[i];canvas.addChildComponent(s);canvas.addChildComponent(labels[i]);
   s.setRange(a.lo,a.hi,i==46||i==47||i==55||i==9||i==10?1:.01);s.setDoubleClickReturnValue(true,a.init);
   s.setTextBoxStyle(Slider::TextBoxBelow,false,115,23);
   s.setTextValueSuffix(String(" ")+a.unit);
   s.setScrollWheelEnabled(true);
   s.onDragStart=[this,i]{mark();dragging=true;lastKnob=i;};
   s.onDragEnd=[this]{dragging=false;lastKnob=-1;};
   s.onValueChange=[this,i]{
    auto now=Time::getMillisecondCounterHiRes();
    if(!dragging&&(lastKnob!=i||now-lastEdit>380))mark();
    lastKnob=i;lastEdit=now;
    c.values[i]=float(knobs[i].getValue());if(i==44&&c.values[i]>0){c.values[55]=0;knobs[55].setValue(0,dontSendNotification);}};
   labels[i].setJustificationType(Justification::centred);
  }
  knobs[47].valueFromTextFunction=[](const String& text){return text.getIntValue()<=64?0.:text.getIntValue()<=128?1.:2.;};
  knobs[55].textFromValueFunction=[this](double v){return v>.5?trC(c.english,"旁通","Bypassed"):trC(c.english,"啟用","Enabled");};
  knobs[47].textFromValueFunction=[](double v){return String(64<<int(v));};
  lang.onClick=[this]{c.english=!c.english;layout();};
  mode.onChange=[this]{navigate(mode.getSelectedItemIndex());};
  patch.onChange=[this]{int id=patch.getSelectedItemIndex();if(id<0)return;layout();
   confirmChange([this,id]{c.preset(id);p.work.applied(-1,{});library.changed();});};
  tab.onChange=[this]{group=tab.getSelectedItemIndex();layout();};
  row.onChange=[this]{curve.row=row.getSelectedItemIndex();curve.repaint();};
  open.onClick=[this]{navigate(page==3?0:3);};
  save.onClick=[this]{library.saveCurrent();};
  saveAs.onClick=[this]{navigate(3);int i=0;while(i<31&&library.slots.file(i).existsAsFile())i++;library.pick(i);};
  dry.onClick=[this]{mark();c.dry=!c.dry;layout();};
  ab.onClick=[this]{auto s=c.json();c.restore(other);other=s;layout();};other=c.json();
  play.onClick=[this]{
   if(p.player.playing){p.player.stop=true;return;}
   chooser=std::make_unique<FileChooser>("MIDI",File(),"*.mid;*.midi");
   chooser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles,[this](auto& f){if(f.getResult()!=File())p.player.queue(f.getResult());});
  };
  test.onClick=[this]{seq=0;p.clip=0;};
  setResizable(true,true);setResizeLimits(900,600,2100,1400);getConstrainer()->setFixedAspectRatio(1.5);
  setSize(1200,800);layout();startTimerHz(25);
 }
 void mark(){
  auto current=c.json();if(back.empty()||back.back()!=current)back.push_back(current);
  if(back.size()>64)back.erase(back.begin());forward.clear();lastKnob=-1;
 }
 void undoStep(bool redo){
  auto& src=redo?forward:back;auto& dest=redo?back:forward;
  while(!src.empty()&&src.back()==c.json())src.pop_back();
  if(src.empty())return;
  dest.push_back(c.json());c.restore(src.back());src.pop_back();lastKnob=-1;
  velocityView.select(-1);layout();
 }
 void navigate(int dest){
  if(dest<0)return;
  bool was=page==4;page=dest;p.work.learn=-1;
  if(was!=(page==4)&&fullscreen)fullscreen(page==4);
  layout();if(isShowing())grabKeyboardFocus();
 }
 bool keyPressed(const KeyPress& k)override{
  if(k==KeyPress::escapeKey){navigate(0);return true;}
  auto ch=CharacterFunctions::toLowerCase(juce_wchar(k.getKeyCode()));
  if(k.getModifiers().isCtrlDown()&&(ch=='z'||ch=='y')){
   undoStep(ch=='y'||k.getModifiers().isShiftDown());return true;
  }
  return false;
 }
 void confirmChange(std::function<void()> next){
  if(library.busy)return;
  if(!p.work.prompt||library.clean==c.json()){next();return;}
  library.busy=true;
  AlertWindow::showYesNoCancelBox(MessageBoxIconType::QuestionIcon,trC(c.english,"尚未儲存","Unsaved changes"),
   trC(c.english,"切換前儲存工作音色？","Save this sound before switching?"),trC(c.english,"儲存","Save"),trC(c.english,"捨棄","Discard"),trC(c.english,"取消","Cancel"),this,
   ModalCallbackFunction::create([safe=Component::SafePointer<Studio>(this),next](int id){
    if(!safe)return;safe->library.busy=false;
    if(id==1)safe->library.saveCurrent(next);else if(id==2)next();
   }));
 }
 ~Studio()override{p.work.request={};if(seq>=0)for(auto& x:p.keyboard.gui)x=-1;setLookAndFeel(nullptr);}
 void about(){
  auto msg=String::fromUTF8("Developer Preview  v" C5_RELEASE "\nSalamander Grand Piano V3 · Alexander Holm · CC BY 3.0\nJUCE 8.0.8 · Steinberg SDKs · Signalsmith DSP (MIT)\nLICENSE / SAMPLE_LICENSE.md / THIRD_PARTY_NOTICES.md\n")+sampleRoot().getFullPathName();
  AlertWindow::showOkCancelBox(MessageBoxIconType::InfoIcon,"Grand Studio C5",msg,
   trC(c.english,"選擇採樣目錄","Locate samples"),trC(c.english,"關閉","Close"),this,
   ModalCallbackFunction::create([safe=Component::SafePointer<Studio>(this)](int ok){
    if(!safe||!ok)return;
    safe->chooser=std::make_unique<FileChooser>("Samples - regions.txt",sampleRoot());
    safe->chooser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectDirectories,[safe](const FileChooser& f){
     auto path=f.getResult();if(!safe||path==File())return;
     auto map=path.getChildFile("regions.txt");
     bool good=map.existsAsFile()&&path.getChildFile("SalamanderGrandPianoV3_48khz24bit/48khz24bit/A0v1.wav").existsAsFile()&&replaceText(samplePreference(),path.getFullPathName());
     AlertWindow::showMessageBoxAsync(MessageBoxIconType::InfoIcon,"Grand Studio C5",good?String::fromUTF8("請重開程式或重載外掛 / Restart or reload plug-in"):String::fromUTF8("找不到採樣或無法儲存 / Missing samples or write failed"));
    });
   }));
 }
 void resized()override{float scale=jmin(getWidth()/1200.f,getHeight()/800.f);canvas.setTransform(AffineTransform::scale(scale).translated((getWidth()-1200*scale)*.5f,(getHeight()-800*scale)*.5f));}
 void layout(){
  bool en=c.english;revision=p.work.revision;
  open.setColour(TextButton::buttonColourId,page==3?gold:panel);open.setColour(TextButton::textColourOffId,page==3?ink:paper);
  lang.setButtonText(en?String::fromUTF8("繁體中文"):"English");save.setButtonText(en?"Save":String::fromUTF8("儲存"));open.setButtonText(trC(en,"使用者","User"));
  saveAs.setButtonText(trC(en,"另存","Save As"));
  dry.setButtonText(c.dry?(en?String::fromUTF8("Dry • ON"):String::fromUTF8("乾聲 • 開")):(en?String::fromUTF8("Dry • OFF"):String::fromUTF8("乾聲 • 關")));ab.setButtonText(String::fromUTF8("A   ⇄   B"));test.setButtonText(en?"Test phrase":String::fromUTF8("測試樂句"));
  auto fill=[](ComboBox& box,String list,int id){box.clear(dontSendNotification);box.addItemList(StringArray::fromTokens(list,"|",""),1);box.setSelectedItemIndex(id,dontSendNotification);};
  fill(mode,en?"Perform|Voice|Engineer|User|Stage|MIDI":String::fromUTF8("演奏模式|整音模式|工程模式|使用者音色|舞台模式|MIDI 設定"),page);
  fill(tab,en?"Hammer & velocity|String & sustain|Pedal & damper|Resonance|Tone|EQ & output|88 keys|Velocity curve|Reverb":String::fromUTF8("琴槌與力度|琴弦與延音|踏板與制音器|共鳴|音色塑造|等化與輸出|88 鍵編輯|力度曲線|進階混響"),group);
  patch.clear(dontSendNotification);for(int i=0;i<6;i++)patch.addItem(trC(en,"原廠 · ","Factory · ")+String(patches[i])+(en?String():"   "+String::fromUTF8(chinese[i])),i+1);
  if(library.active<0&&p.work.title.isEmpty())patch.setSelectedItemIndex(p.program,dontSendNotification);
  else patch.setText((library.active>=0?Slots::code(library.active)+"   ":String())+p.work.title,dontSendNotification);
  row.clear(dontSendNotification);for(int i=0;i<8;i++)row.addItem(String::fromUTF8(en?curves[i].en:curves[i].zh),i+1);
  row.setSelectedItemIndex(curve.row,dontSendNotification);
  roomBox.clear(dontSendNotification);
  for(int i=0;i<7;i++)roomBox.addItem(String(spaces[i])+(en?String():"   "+String::fromUTF8(spaceZh[i])),i+1);
  roomBox.setSelectedItemIndex(c.space,dontSendNotification);roomBox.setVisible(page==1&&group==8);
  velocityView.setVisible(page==1&&group==7);velocityView.refresh();
  bool stage=page==4;resources.setVisible(!stage);
  leave.setVisible(stage);leave.setButtonText(trC(en,"退出舞台  Esc","Exit stage  Esc"));
  for(auto* comp:std::initializer_list<Component*>{&mode,&patch,&open,&save,&saveAs,&lang,&home,&dirty,&keys})comp->setVisible(!stage);
  midiPage.setVisible(page==5);if(page==5)midiPage.refresh();
  goBack.setVisible(page!=0&&!stage);goBack.setButtonText(trC(en,"返回演奏   Esc","Perform   Esc"));
  undoButton.setVisible(page==1&&group!=6);redoButton.setVisible(page==1&&group!=6);
  undoButton.setButtonText(trC(en,"復原","Undo"));redoButton.setButtonText(trC(en,"重做","Redo"));
  library.stage=stage;library.setVisible(stage||page==3);library.setTopLeftPosition(28,stage?92:142);
  if(library.isVisible())library.refresh();
  bool show=page==1&&group==6;
  tab.setVisible(page==1);row.setVisible(show);curve.setVisible(show);
  StringArray names=StringArray::fromTokens(en?"Smooth|Reset|Undo|Redo":String::fromUTF8("平滑|重設|復原|重做"),"|","");
  for(int i=0;i<4;i++){edit[i].setButtonText(names[i]);edit[i].setVisible(show);}
  for(auto b:{&dry,&ab,&test,&play})b->setVisible(page==2);
  for(int j=0;j<N;j++){knobs[j].setVisible(false);labels[j].setVisible(false);}
  int borders[]={0,14,20,24,25,33,N};int main[]={28,0,24,14,33,44,45};
  int eqIds[]={33,34,35,36,37,38,39,45,46,47};
  int stageIds[]={28,0,33,44,45};
  int num=stage?5:page==0?7:page!=1?0:group==8?13:group==5?10:group>=6?0:group==0?13:borders[group+1]-borders[group];
  for(int j=0;j<num;j++){
   int id=stage?stageIds[j]:!page?main[j]:group==8?roomIds[j]:group==5?eqIds[j]:borders[group]+j+int(group==0&&j>=8);auto a=params[id];auto& s=knobs[id];auto& l=labels[id];
   int x=page?35+225*(j%5):33+j*163,y=page?148+150*(j/5):428;
   if(stage){x=35+228*j;y=519;}
   s.setSliderStyle(page&&!stage?Slider::LinearHorizontal:Slider::RotaryHorizontalVerticalDrag);
   int w=stage?215:page?205:154;s.setBounds(x,y+30,w,stage?153:page?79:131);l.setBounds(x,y,w,28);
   String name=String::fromUTF8(en?a.en:a.zh);
   s.setTooltip(helpFor(id,en)+"\n"+name+"   "+String(a.lo)+" ~ "+String(a.hi)+" "+a.unit+(en?"   Default ":String::fromUTF8("   預設 "))+String(a.init));
   l.setText(name,dontSendNotification);s.setValue(c.values[id],dontSendNotification);s.setVisible(true);l.setVisible(true);
  }clearClip.setTopLeftPosition(1104,stage?737:611);curve.repaint();velocityView.repaint();repaint();
 }
 bool notified=false;
 void timerCallback()override{
  if(!notified&&p.bank.finished&&!p.bank.ready){notified=true;resources.setButtonText("Samples!");about();return;}
  if(++checkTick%6==0)dirty.setText(c.json()!=library.clean?"*":"",dontSendNotification);
  if(velocityView.isVisible())velocityView.repaint();
  clearClip.setVisible(p.clip!=0);clearClip.setButtonText("CLIP x");clearClip.setColour(TextButton::textColourOffId,Colours::salmon);
  play.setButtonText(p.player.playing?"Stop MIDI":"MIDI ...");
  if(seq>=0){
   int notes[]={48,55,60,64,67,72,76,79,74,71,67,60};
   if(seq%9==0){if(seq)p.keyboard.gui[notes[seq/9-1]]=-1;if(seq==108){seq=-1;return;}p.keyboard.gui[notes[seq/9]]=45+seq/2;}
   seq++;
  }
  if(revision!=p.work.revision&&!dragging)layout();
  if(page==5)midiPage.update();
  if(activity!=p.work.activity){flash=7;activity=p.work.activity;}else if(flash>0)--flash;
  repaint();keys.repaint();
 }
 const Image grand=ImageCache::getFromMemory(BinaryData::Grand_png,BinaryData::Grand_pngSize);
 void hero(Graphics& g){
  g.setGradientFill(ColourGradient(Colour(0xff393939),840,235,ink,420,80,true));g.fillRect(25,92,1150,322);
  Graphics::ScopedSaveState state(g);
  g.setImageResamplingQuality(Graphics::highResamplingQuality);
  g.drawImage(grand,Rectangle<float>(560,99,550,308),RectanglePlacement::centred);
 }
 void paint(Graphics& g)override{
  g.fillAll(ink);g.addTransform(canvas.getTransform());
  bool en=c.english;
  auto text=[&](String s,int x,int y,int size,Colour col=paper){g.setFont(float(size));g.setColour(col);g.drawText(s,x,y,1160-x,size+8,Justification::left);};
  text("G R A N D   S T U D I O    /    C 5",28,25,22,gold);
  g.setColour(panel);g.fillRect(27,80,1145,2);
  if(page==4){
   g.setColour(gold);g.setFont(26.f);
   g.drawFittedText((library.active>=0?Slots::code(library.active)+"   ":String())+(p.work.title.isEmpty()?String(patches[p.program]):p.work.title),371,4,620,70,Justification::centredLeft,2,.62f);
   text("MIDI   "+String(p.engine.midi)+"   /   "+String(p.engine.velocity),570,96,18,flash?gold:paper);
   text("DSP   "+String(p.load.load(),1)+" %",965,96,18);
  }
  if(!page){
   hero(g);text("S A L A M A N D E R    /    V 3",60,147,16,gold);
   g.setColour(paper);g.setFont(49.f);g.drawFittedText(p.work.title.isEmpty()?String(patches[p.program]):p.work.title,57,171,492,94,Justification::centredLeft,3,.48f);text(en?String::fromUTF8("Stereo grand piano   •   16 layers"):String::fromUTF8(chinese[p.program])+String::fromUTF8("    ·    立體聲平台鋼琴    /    16 層"),62,268,19);
   text("Alexander Holm    /    CC BY 3.0",62,346,14,Colours::silver);
  }
  if(page==2){
   int pos=p.cursor;
   Path path,spec;
   for(int i=0;i<2048;i++){
    float x=float(i)*.26f,y=p.wave[(pos+i)&2047];data[i]=y*(.5f-.5f*cosf(.00306796f*i));
    y=255-jlimit(-95.f,95.f,145*y);if(i)path.lineTo(x+31,y);else path.startNewSubPath(x+31,y);
   }
   fft.performFrequencyOnlyForwardTransform(data);
   for(int i=1;i<1024;i++){float x=609+logf(float(i))*79,y=161-2*jlimit(-95.f,0.f,Decibels::gainToDecibels(data[i]/512));
    if(i==1)spec.startNewSubPath(x,y);else spec.lineTo(x,y);}
   g.setColour(gold);g.strokePath(path,PathStrokeType(1));g.strokePath(spec,PathStrokeType(1.5f));
   auto& e=p.engine;
   text("WAVE     /     L + R",30,360,16);text(String::fromUTF8("FFT     /     2048   ·   Hann"),612,360,16);
   text("MIDI   "+String(e.midi)+"     Velocity   "+String(e.velocity)+"     CC   "+String(e.cc/128)+"   "+String(e.cc%128),30,415,19);
   if(auto a=e.last.load())text("Layer   "+String(a->layer)+"     "+a->name,30,452,18,gold);
   text("RAM   "+String(p.bank.ready?p.bank.bytes/1048576:0)+" MiB     /    Streaming OFF      /     Voices   "+String(e.active),30,490,18);
   text("DSP   "+String(p.load.load(),2)+" %      "+String(p.us.load(),1)+String::fromUTF8(" µs       Over   ")+String(p.over)+"     /     "+String(p.getSampleRate())+" Hz",30,531,18);
  }
  if(page==4)g.addTransform(AffineTransform::translation(0,126));
  text(p.bank.ready?(en?"Ready":String::fromUTF8("就緒")):p.bank.finished?(en?"Bank error":String::fromUTF8("採樣載入失敗")):(en?"Loading ":String::fromUTF8("載入中 "))+String(p.bank.count),28,616,16,gold);
  for(int i=0;i<3;i++)text(StringArray{"UNA","SOS","SUS"}[i]+"  "+String(p.keyboard.pedals[i]),170+i*106,616,15,p.keyboard.pedals[i]?gold:Colours::grey);
  for(int i=0;i<2;i++){
   float db=Decibels::gainToDecibels(p.peak[i].load());
   text(String(i?"R   ":"L   ")+String(db,1)+"   RMS  "+String(Decibels::gainToDecibels(p.rms[i].load()),1),580,604+i*22,14);
   g.setColour(panel);g.fillRect(750,614+i*22,349,6);g.setColour(gold);g.fillRect(750,614+i*22,int(349*jlimit(0.f,1.f,1+db/60)),6);
  }

 }
};
