#pragma once
void check3(Piano& p,Studio& ed,File dir){
 auto& w=p.work;auto& c=p.controls;
 auto root=dir.getChildFile("P3-sandbox");root.createDirectory();
 auto old=w.snapshot(true);w.slots.folder=root.getChildFile("Slots");
 w.prompt=false;
 Controls seed;seed.preset(2);seed.room(4);
 String a=Slots::named(seed.json(),"Winter Lights");
 check(w.slots.put(0,a,w.slots.read(0)),"slot fixture");
 ed.open.onClick();check(ed.page==3,"toggle enter");ed.open.onClick();check(ed.page==0,"toggle exit");
 ed.open.onClick();ed.library.cells[0].onClick();check(w.active==0&&c.base==2&&w.title=="Winter Lights","single click");
 c.values[44]=37; c.key[0][47]=3.25f;c.velocity.set(shape(4),4);
 auto before=c.json();ed.library.cells[1].onClick();check(c.json()==before&&w.active==0,"empty slot");
 ed.keyPressed(KeyPress(KeyPress::escapeKey));check(ed.page==0,"escape");
 w.learn=45;w.route(MidiMessage::controllerEvent(1,64,127));check(w.learn==45,"reserved CC");
 w.route(MidiMessage::controllerEvent(1,11,123));check(w.source(45)==11,"learn");
 w.channel=2;w.window="test-window";c.english=true;
 Session session(root);
 check(session.store(w.snapshot(true)),"initial save");
 c.values[44]=38;check(session.store(w.snapshot(true)),"second save");
 Controls second;Work other(second);
 check(session.load(other)&&second.json()==c.json()&&other.active==0&&other.source(45)==11&&other.channel==2&&second.english,"session");
 check(w.slots.read(0)==a,"preset isolation");
 session.file.replaceWithText("{");check(session.load(other)&&second.json()==before,"backup recovery");
 w.channel=0;w.route(MidiMessage::programChange(1,0));w.poll();check(c.json()==seed.json(),"program change");
 w.route(MidiMessage::programChange(1,1));w.poll();check(c.json()==seed.json(),"empty PC");
 w.programs=false;c.values[44]=35;w.route(MidiMessage::programChange(1,0));w.poll();check(c.values[44]==35,"PC off");
 w.route(MidiMessage::controllerEvent(1,11,127));check(c.values[45]==24,"mapped CC");
 check(other.restore(w.snapshot(false),false)&&other.window=="test-window","host isolation");
 second.values[45]=-4;check(c.values[45]==24,"instance isolation");
 check(w.restore(old,true),"reset QA");ed.layout();
 ed.navigate(1);ed.group=4;ed.layout();auto& knob=ed.knobs[28];
 knob.onDragStart();knob.setValue(1,sendNotificationSync);knob.setValue(3,sendNotificationSync);knob.onDragEnd();
 ed.undoStep(false);check(c.values[28]==0,"undo drag");ed.undoStep(true);check(c.values[28]==3,"redo drag");
 ed.curve.row=0;ed.curve.mark();c.key[0][11]=2;ed.undoStep(false);check(c.key[0][11]==0,"key undo");
 ed.velocityView.mark();c.velocity.set(shape(2),2);ed.undoStep(false);check(c.velocity.kind==0,"velocity undo");
 for(int id:{3,4,5}){
  ed.navigate(id);check(ed.library.isVisible()==(id!=5),"page visibility");
  for(bool en:{false,true}){
   c.english=en;ed.layout();auto out=dir.getChildFile("p3-"+String(id)+(en?"en":"zh")+".png").createOutputStream();
   out->setPosition(0);out->truncate();PNGImageFormat().writeImageToStream(ed.createComponentSnapshot(ed.getLocalBounds()),*out);
  }
  ed.keyPressed(KeyPress(KeyPress::escapeKey));check(ed.page==0,"stage escape");
 }
 check(w.restore(old,true),"final reset");ed.layout();
 cout<<"P3 navigation, slots, session, backup, host, MIDI passed"<<std::endl;
}
