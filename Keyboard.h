#include "Curve.h"
struct Notes{
 std::atomic<int> down[128]{},gui[128]{};
 std::atomic<int> pedals[3]{};
 void send(Voices& e,const MidiMessage& m){
  if(m.isNoteOnOrOff())down[m.getNoteNumber()]=m.isNoteOn()?int(m.getVelocity()):0;
  if(m.isAllNotesOff()||m.isAllSoundOff())for(auto& v:down)v=0;
  if(m.isController()){
   int id=m.getControllerNumber();
   if(id==64||id==66||id==67)pedals[id==64?2:id==66?1:0]=m.getControllerValue();
  }
  e.event(m);
 }
 void poll(Voices& e){
  for(int n=21;n<=108;n++){
   int v=gui[n].exchange(0);
   if(v)send(e,v<0?MidiMessage::noteOff(1,n):MidiMessage::noteOn(1,n,uint8(v)));
  }
 }
};
struct Keys:Component{
 Notes& notes;
 Rectangle<float> areas[128];
 int held=-1;
 Keys(Notes& x):notes(x){}
 ~Keys()override{release();}
 void resized()override{
  float w=getWidth()/52.f,x=0,h=float(getHeight());
  for(int n=21;n<=108;n++){
   bool black=MidiMessage::isMidiNoteBlack(n);
   areas[n]=black?Rectangle<float>(x-w*.31f,0,w*.62f,h*.62f):Rectangle<float>(x,0,w-.9f,h);
   if(!black)x+=w;
  }
 }
 void release(){if(held>0)notes.gui[held]=-1;held=-1;}
 void mouseUp(const MouseEvent&)override{release();}
 void mouseDown(const MouseEvent& e)override{mouseDrag(e);}
 void mouseDrag(const MouseEvent& e)override{
  for(bool b:{true,false})for(int i=21;i<=108;i++)if(b==MidiMessage::isMidiNoteBlack(i)&&areas[i].contains(e.position)){
   if(i!=held){release();held=i;notes.gui[i]=jlimit(1,127,int(22+105*e.position.y/areas[i].getHeight()));}return;
  }release();
 }
 void paint(Graphics& g)override{
  for(bool b:{false,true})for(int i=21;i<=108;i++)if(b==MidiMessage::isMidiNoteBlack(i)){
   auto box=areas[i];auto c=notes.down[i]>0?gold:b?ink:paper;
   g.setGradientFill(ColourGradient(c.darker(.4f),0,0,c,0,box.getHeight(),false));
   g.fillRoundedRectangle(box,2);
   if(i%12==0){g.setColour(ink);g.setFont(12.f);g.drawText(MidiMessage::getMidiNoteName(i,true,true,4),box.removeFromBottom(24),Justification::centred);}
  }
 }
};

