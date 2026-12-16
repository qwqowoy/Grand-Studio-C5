#pragma once
struct PatchPad : TextButton {
 int number=0;
 String code,title;
 bool active=false,focus=false;
 std::function<void()> menu;
 void mouseDown(const MouseEvent& e)override{
  if(menu&&(e.mods.isPopupMenu()||e.x>getWidth()-42)){menu();return;}
  TextButton::mouseDown(e);
 }
 void paintButton(Graphics& g,bool hover,bool down)override{
  auto b=getLocalBounds().toFloat().reduced(1);
  g.setColour(active?gold:panel.brighter(down?.2f:hover?.09f:0.f));g.fillRoundedRectangle(b,7);
  if(!active&&focus){g.setColour(gold);g.drawRoundedRectangle(b,7,1);}
  g.setColour(active?ink:gold);g.setFont(20.f);
  g.drawText(code,16,0,54,getHeight(),Justification::centredLeft);
  g.setColour(active?ink:paper);g.setFont(21.f);
  g.drawFittedText(title,80,3,getWidth()-126,getHeight()-6,Justification::centredLeft,3,.63f);
  if(menu)for(int i=-1;i<2;i++)g.fillEllipse(float(getWidth()-24+7*i),getHeight()*.5f-2,4,4);
 }
};
struct Library:Component{
 Work& w;Controls& c;Slots& slots;
 int& selected;int& active;String& clean;
 PatchPad cells[8];TextButton banks[4],store,importFile;ToggleButton prompt;
 Label info;String clipboard;bool stage=false,busy=false;
 std::function<void()> changed;
 std::function<void(std::function<void()>)> guard;
 std::unique_ptr<FileChooser> chooser;
 String t(const char* z,const char* e){return trC(c.english,z,e);}
 explicit Library(Work& work):w(work),c(w.c),slots(w.slots),selected(w.selected),active(w.active),clean(w.clean){
  for(int i=0;i<4;i++){
   auto& b=banks[i];addAndMakeVisible(b);b.setBounds(i*118,0,110,38);
   b.setButtonText("Bank "+String::charToString(juce_wchar('A'+i)));
   b.onClick=[this,i]{w.bank=i;refresh();};
  }
  for(int i=0;i<8;i++){
   auto& b=cells[i];addAndMakeVisible(b);
   b.setBounds((i%2)*578,56+(i/2)*92,566,84);
   b.onClick=[this,i]{recall(w.bank*8+i);};
  }
  addAndMakeVisible(store);store.setBounds(474,0,186,38);
  store.onClick=[this]{saveTo(selected);};
  addAndMakeVisible(importFile);importFile.setBounds(673,0,150,38);
  importFile.onClick=[this]{file(-1);};
  addAndMakeVisible(prompt);prompt.setBounds(840,0,304,38);
  prompt.onClick=[this]{w.prompt=prompt.getToggleState();};
  addAndMakeVisible(info);info.setBounds(0,424,1130,31);
 }
 void refresh(){
  store.setVisible(!stage);importFile.setVisible(!stage);prompt.setVisible(!stage);info.setVisible(!stage);
  store.setButtonText(t("儲存到 ","Save to ")+Slots::code(selected));
  prompt.setButtonText(t("切換前詢問未儲存修改","Ask before losing edits"));prompt.setToggleState(w.prompt,dontSendNotification);
  importFile.setButtonText(t("匯入 JSON","Import JSON"));
  for(int i=0;i<4;i++){
   banks[i].setColour(TextButton::buttonColourId,w.bank==i?gold:panel);
   banks[i].setColour(TextButton::textColourOffId,w.bank==i?ink:paper);
  }
  for(int i=0;i<8;i++){
   int n=w.bank*8+i;auto& b=cells[i];auto data=slots.read(n);
   b.active=n==active;b.focus=n==selected;b.code=Slots::code(n);b.title=Slots::title(data);
   if(b.title.isEmpty())b.title=data.isEmpty()?t("空白","Empty"):t("未命名","Untitled");
   b.setName(b.code+" "+b.title);b.setTooltip(b.getName());
   if(stage)b.menu={};else b.menu=[this,n]{menu(n);};b.repaint();
  }
  info.setText(t("單擊立即切換。右鍵或點選 ⋯ 管理音色。空白格只會選取儲存位置。","Click to play. Right-click or use ... to manage. Empty slots only set a save destination."),dontSendNotification);
 }
 void pick(int n){w.bank=n/8;selected=n;refresh();}
 void recall(int n){
  if(busy||!isPositiveAndBelow(n,32))return;
  String data=slots.read(n);
  if(data.isEmpty()){pick(n);return;}
  Controls test;if(!test.restore(data)){info.setText(t("無效音色","Invalid preset"),dontSendNotification);return;}
  if(n==active&&clean==c.json()&&clean==test.json()){pick(n);return;}
  guard([this,n,data]{if(w.recall(n,data)){refresh();changed();}});
 }
 void commit(int n,String data,bool use,std::function<void()> after={}){
  auto old=slots.read(n);
  auto done=[safe=Component::SafePointer<Library>(this),n,data,old,use,after](int yes){
   if(!safe)return;
   auto& l=*safe.getComponent();l.busy=false;if(!yes)return;
   if(!l.slots.put(n,data,old)){l.info.setText(l.t("寫入失敗或格位已變更","Write failed or slot changed"),dontSendNotification);return;}
   if(use){l.w.active=n;l.w.title=Slots::title(data);l.clean=l.c.json();}
   else if(n==l.active){
    Controls stored;
    if(!stored.restore(data)||stored.json()!=l.clean){l.active=-1;l.w.title.clear();l.clean.clear();}
    else if(Slots::title(data)!=Slots::title(old))l.w.title=Slots::title(data);
   }
   l.pick(n);l.changed();if(after)after();
  };
  if(!slots.file(n).existsAsFile()){done(1);return;}
  busy=true;
  AlertWindow::showOkCancelBox(MessageBoxIconType::WarningIcon,Slots::code(n)+"  "+Slots::title(old),data.isEmpty()?t("確定刪除此格？","Delete this slot?"):t("覆寫已儲存的音色？","Overwrite the saved sound?"),t("確定","OK"),t("取消","Cancel"),this,ModalCallbackFunction::create(done));
 }
 void saveTo(int n,bool rename=false,std::function<void()> after={}){
  if(busy)return;
  auto src=rename?slots.read(n):c.json();String label=rename?Slots::title(src):w.title;
  if(label.isEmpty())label=patches[c.base];
  auto* alert=new AlertWindow(Slots::code(n),rename?t("重新命名","Rename"):t("音色名稱","Sound name"),MessageBoxIconType::NoIcon,this);
  alert->addTextEditor("name",label);alert->getTextEditor("name")->setInputRestrictions(64);
  alert->addButton(t("確定","OK"),1,KeyPress(KeyPress::returnKey));alert->addButton(t("取消","Cancel"),0,KeyPress(KeyPress::escapeKey));
  busy=true;
  alert->enterModalState(true,ModalCallbackFunction::create([safe=Component::SafePointer<Library>(this),alert,n,src,rename,after](int ok){
   if(!safe)return;safe->busy=false;
   auto name=alert->getTextEditorContents("name").trim();if(!ok||name.isEmpty())return;
   auto data=Slots::named(src,name);if(data.isNotEmpty())safe->commit(n,data,!rename,after);
  }),true);
 }
 void saveCurrent(std::function<void()> after={}){
  if(active>=0){commit(active,Slots::named(c.json(),w.title),true,after);return;}
  int n=selected;if(slots.file(n).existsAsFile())for(int i=0;i<32;i++)if(!slots.file(i).existsAsFile()){n=i;break;}
  saveTo(n,false,after);
 }
 void file(int n){
  bool exporting=n>=0;
  chooser=std::make_unique<FileChooser>("Grand Studio C5",File::getSpecialLocation(File::userDocumentsDirectory).getChildFile(exporting?Slots::code(n)+".json":"C5.json"),"*.json");
  chooser->launchAsync((exporting?FileBrowserComponent::saveMode|FileBrowserComponent::warnAboutOverwriting:FileBrowserComponent::openMode)|FileBrowserComponent::canSelectFiles,[this,n](auto& f){
   auto path=f.getResult();if(path==File())return;
   if(n>=0){auto data=slots.read(n);if(data.isNotEmpty()&&replaceText(path,data))info.setText("JSON OK",dontSendNotification);return;}
   auto data=path.loadFileAsString();Controls test;
   if(!test.restore(data)){info.setText(t("音色格式錯誤","Invalid preset"),dontSendNotification);return;}
   guard([this,data]{c.restore(data);w.applied(-1,Slots::title(data));clean.clear();changed();});
  });
 }
 void menu(int n){
  pick(n);auto src=slots.read(n);bool filled=src.isNotEmpty();PopupMenu m;
  m.addItem(1,t("儲存至此格","Save here"));m.addItem(2,t("重新命名","Rename"),filled);
  m.addItem(3,t("複製","Copy"),filled);m.addItem(4,t("貼上","Paste"),clipboard.isNotEmpty());
  m.addItem(5,t("匯出單一音色","Export preset"),filled);m.addSeparator();
  m.addItem(6,t("重設工作音色","Reset working sound"));m.addItem(7,t("刪除","Delete"),filled);
  m.showMenuAsync(PopupMenu::Options().withTargetComponent(&cells[n%8]),[safe=Component::SafePointer<Library>(this),n,src](int id){
   if(!safe)return;auto& l=*safe.getComponent();
   if(id==1||id==2)l.saveTo(n,id==2);
   if(id==3)l.clipboard=src;
   if(id==4)l.commit(n,l.clipboard,false);
   if(id==5)l.file(n);
   if(id==6)l.guard([safe]{if(safe){safe->c.preset(safe->c.base);safe->c.velocity.set(shape(0),0);safe->w.applied(-1,{});safe->changed();}});
   if(id==7)l.commit(n,{},false);
  });
 }
};
