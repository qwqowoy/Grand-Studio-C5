#pragma once
inline String trC(bool en,const char* z,const char* e){return String::fromUTF8(en?e:z);}
struct VelocityView:Component{
 Controls& c;Velocity& v;
 ComboBox presets;TextEditor xInput,yInput;
 TextButton actions[8];Label status;
 std::vector<std::pair<Points,int>> undo,redo;
 int selected=-1;std::unique_ptr<FileChooser> chooser;
 String t(const char* z,const char* e){return trC(c.english,z,e);}
 VelocityView(Controls& ctrl):c(ctrl),v(c.velocity){
  addAndMakeVisible(presets);presets.setBounds(820,4,308,34);
  presets.onChange=[this]{int id=presets.getSelectedItemIndex();if(id<0)return;mark();set(id==6?v.points():shape(id),id);select(-1);};
  int i=0;for(auto b:{&xInput,&yInput}){addAndMakeVisible(b);b->setInputRestrictions(3,"0123456789");b->setBounds(840+i++*156,100,112,30);}
  for(int j=0;j<8;j++){addAndMakeVisible(actions[j]);actions[j].setBounds(820+(j%2)*157,145+41*(j/2),149,33);actions[j].onClick=[this,j]{act(j);};}
  addAndMakeVisible(status);status.setBounds(820,316,310,90);
 }
 void refresh(){
  presets.clear(dontSendNotification);
  presets.addItemList(StringArray::fromTokens(t("線性｜原始力度|Soft｜輕觸即可強奏|Hard｜需較重觸鍵|靈敏｜提高弱奏輸出|寬動態｜拉開強弱|窄動態｜收斂強弱|自訂","Linear |Soft - lighter touch plays louder|Hard - firmer touch needed|Sensitive - boost quiet notes|Wide - expand contrast|Compressed - reduce contrast|Custom"),"|",""),1);
  presets.setSelectedItemIndex(v.kind,dontSendNotification);
  auto labels=StringArray::fromTokens(t("設定點|刪除點|復原|重做|重設|取消選取|儲存鍵盤設定|載入鍵盤設定","Set point|Delete|Undo|Redo|Reset|Deselect|Save profile|Load profile"),"|","");
  for(int i=0;i<8;i++)actions[i].setButtonText(labels[i]);
  status.setText(t("點選曲線區新增或拖曳控制點。右鍵刪除。\n兩端固定，灰柱為最近 96 次觸鍵。","Click to add, drag to move, right-click to remove.\nEndpoints are fixed. Bars show the last 96 notes."),dontSendNotification);
 }
 std::function<void()> changing;
 void mark(){if(changing)changing();if(undo.size()>=64)undo.erase(undo.begin());undo.emplace_back(v.points(),v.kind.load());redo.clear();}
 void set(const Points& p,int id=6){v.set(p,id);presets.setSelectedItemIndex(id,dontSendNotification);repaint();}
 void select(int i){
  selected=i;
  xInput.setText(i<0?"":String(i));yInput.setText(i<0?"":String(v.point[i].load()));
 }
 void place(int x,int y){
  auto p=v.points();int l=0,r=127;
  if(selected>0&&selected<127&&p[selected]>=0){
   l=r=selected;while(p[--l]<0){}while(p[++r]<0){}p[selected]=-1;
  }
  x=jlimit(l+1,r-1,x);
  l=r=x;while(p[--l]<0){}while(p[++r]<0){}
  p[x]=jlimit(p[l],p[r],y);set(p);select(x);
 }
 void act(int j){
  if(j==0&&!xInput.isEmpty()&&!yInput.isEmpty()){mark();place(xInput.getText().getIntValue(),yInput.getText().getIntValue());}
  if(j==1&&selected>0&&selected<127){mark();auto p=v.points();p[selected]=-1;set(p);select(-1);}
  if(j==2||j==3){
   auto& a=j==2?undo:redo;auto& b=j==2?redo:undo;
   if(!a.empty()){b.emplace_back(v.points(),v.kind.load());set(a.back().first,a.back().second);a.pop_back();select(-1);}
  }
  if(j==4){mark();set(shape(0),0);select(-1);}
  if(j==5)select(-1);
  if(j>=6){
   auto folder=c5Folder().getChildFile("Keyboards");folder.createDirectory();
   chooser=std::make_unique<FileChooser>("Keyboard",folder,"*.json");
   chooser->launchAsync((j==6?FileBrowserComponent::saveMode|FileBrowserComponent::warnAboutOverwriting:FileBrowserComponent::openMode)|FileBrowserComponent::canSelectFiles,[this,j](auto& f){
    auto file=f.getResult();if(file==File())return;
    if(j==6){file.withFileExtension("json").replaceWithText(JSON::toString(c.state()["points"]));return;}
    auto a=JSON::parse(file.loadFileAsString());if(a.size()!=128)return;
    Points p;for(int i=0;i<128;i++){if(!a[i].isInt())return;p[i]=a[i];}
    if(Velocity::valid(p)){mark();set(p);select(-1);}
   });
  }
 }
 static float px(int i){return 54+5.68f*i;}
 static float py(int i){return 388-2.77f*i;}
 void mouseDown(const MouseEvent& e)override{
  if(e.x<54||e.x>775||e.y<36||e.y>388)return;
  select(-1);
  for(int i=1;i<127;i++)if(v.point[i]>=0&&std::abs(px(i)-e.x)<7&&std::abs(py(v.point[i])-e.y)<8){select(i);break;}
  if(e.mods.isRightButtonDown()){act(1);return;}
  mark();if(selected<0)place(roundToInt((e.x-54)/5.68f),roundToInt((388-e.y)/2.77f));
 }
 void mouseDrag(const MouseEvent& e)override{if(selected>0&&!e.mods.isRightButtonDown())place(roundToInt((e.x-54)/5.68f),roundToInt((388-e.y)/2.77f));}
 void paint(Graphics& g)override{
  g.fillAll(ink);g.setColour(panel);g.fillRect(54,36,722,353);
  int hist[128]{};for(auto& k:v.recent)++hist[k];
  Path path;
  for(int i=0;i<128;i++){
   int val=v.lut[i];
   g.setColour(Colours::grey.withAlpha(.4f));
   if(i)g.fillRect(px(i)-2,388.f-jmin(340,hist[i]*10),4.f,float(jmin(340,hist[i]*10)));
   if(i%16==0||i==127){
    g.drawVerticalLine(int(px(i)),36,388);g.drawHorizontalLine(int(py(i)),54,776);
    g.setColour(paper);g.drawText(String(i),int(px(i))-18,392,36,20,Justification::centred);
    g.drawText(String(i),5,int(py(i))-10,44,20,Justification::right);
   }
   if(!i)path.startNewSubPath(px(0),py(0));else path.lineTo(px(i),py(val));
   if(v.point[i]>=0){g.setColour(i==selected?paper:gold);g.fillEllipse(px(i)-5,py(v.point[i])-5,10,10);}
  }
  g.setColour(gold);g.strokePath(path,PathStrokeType(2));
  int last=v.last;g.setColour(paper);
  if(last){g.drawVerticalLine(int(px(last/128)),36,388);g.drawEllipse(px(last/128)-7,py(last%128)-7,14,14,2);}
  g.drawText("Y   OUT",54,0,140,28,Justification::left);g.drawText("X   MIDI IN",354,412,160,22,Justification::centred);
  g.drawText("MIDI    "+String(last/128)+"     ->     "+String(last%128),820,46,300,27,Justification::left);
  g.drawText("X    IN",840,76,100,20,Justification::left);g.drawText("Y    OUT",996,76,110,20,Justification::left);
 }
};
