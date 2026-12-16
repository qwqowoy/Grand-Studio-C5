#pragma once
struct MidiPage:Component{
 Work& w;
 ComboBox channels,target;TextButton listen,clear;ToggleButton pc;
 Label heading,details,help,source;
 int ids[11]={45,28,0,44,33,35,36,37,38,39,N};
 MidiPage(Work& state):w(state){
  auto add=[this](Component& b,int x,int y,int width,int height=38){
   addAndMakeVisible(b);b.setBounds(x,y,width,height);
  };
  add(heading,36,21,700,40);heading.setFont(23.f);heading.setColour(Label::textColourId,gold);
  add(channels,40,87,255);add(pc,337,87,530);
  add(target,40,177,255);add(listen,337,177,166);add(clear,522,177,166);add(source,725,177,360);
  add(details,36,246,1060,68);add(help,36,325,1060,84);
  help.setColour(Label::textColourId,gold);
  channels.onChange=[this]{w.setChannel(channels.getSelectedItemIndex());};
  pc.onClick=[this]{w.programs=pc.getToggleState();};
  listen.onClick=[this]{w.learn=w.learn<0?ids[target.getSelectedItemIndex()]:-1;update();};
  clear.onClick=[this]{w.learn=-1;w.assign(ids[target.getSelectedItemIndex()],-1);update();};
  target.onChange=[this]{w.learn=-1;update();};
 }
 String t(const char* z,const char* e){return trC(w.c.english,z,e);}
 void refresh(){
  heading.setText(t("MIDI 輸入與控制器","MIDI input & controllers"),dontSendNotification);
  channels.clear(dontSendNotification);channels.addItem(t("所有通道","All channels"),1);
  for(int i=1;i<=16;i++)channels.addItem("MIDI   "+String(i),i+1);
  channels.setSelectedItemIndex(w.channel,dontSendNotification);
  pc.setButtonText(t("啟用 Program Change    0–31   →   A01–D08","Enable Program Change    0–31   →   A01–D08"));
  pc.setToggleState(w.programs,dontSendNotification);
  int i=jmax(0,target.getSelectedItemIndex());target.clear(dontSendNotification);
  int j=0;for(int id:ids)target.addItem(id==N?t("選擇音色格","Select slot"):t(params[id].zh,params[id].en),++j);
  target.setSelectedItemIndex(i,dontSendNotification);
  clear.setButtonText(t("解除映射","Unmap"));
  details.setText(t("選擇功能後點「開始學習」，再移動實體控制器。重新學習會取代舊映射。\nCC64、66、67 保留給踏板。音色選擇每 4 個 CC 數值對應一格，需啟用 Program Change。","Pick a target, press Learn and move a controller. Learning replaces the old assignment.\nPedals reserve CC 64, 66 and 67. Slot selection uses four values per slot and needs Program Change."),dontSendNotification);
  help.setText(t("舞台演奏前可在使用者頁關閉切換確認。換用 MIDI 通道會釋放原通道的音符。","For uninterrupted stage changes, disable the edit prompt on the User page. Changing channel releases held notes."),dontSendNotification);
  update();
 }
 void update(){
  int i=w.source(ids[jmax(0,target.getSelectedItemIndex())]);
  source.setText((i<0?t("未映射","Unassigned"):"CC "+String(i))+"      "+t("最近 CC  ","Last CC  ")+(w.ccLast<0?"—":String(w.ccLast)),dontSendNotification);
  listen.setButtonText(w.learn<0?t("開始學習","Learn"):t("等待 CC • 取消","Waiting • Cancel"));
 }
 void paint(Graphics& g)override{g.fillAll(panel);}
};
