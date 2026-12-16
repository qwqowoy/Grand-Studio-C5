#pragma once
const Colour gold(0xffdfbe86),panel(0xff202328),ink(0xff101215),paper(0xffedeae4);
struct Skin:LookAndFeel_V4{
 Skin(){
  setDefaultSansSerifTypefaceName("Microsoft JhengHei UI");
  setColour(TextButton::buttonColourId,panel);setColour(TextButton::textColourOffId,paper);
  setColour(ComboBox::backgroundColourId,panel);
  setColour(Slider::rotarySliderFillColourId,gold);setColour(Slider::trackColourId,gold);setColour(Slider::thumbColourId,paper);
 }
 void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float value,float a,float b,Slider&)override{
  auto box=Rectangle<float>(x,y,w,h).reduced(7);
  auto centre=box.getCentre();float r=jmin(box.getWidth(),box.getHeight())*.5f;
  g.setGradientFill(ColourGradient(Colour(0xff43464a),centre.x,centre.y-r,ink,centre.x,centre.y+r,false));
  g.fillEllipse(centre.x-r,centre.y-r,r*2,r*2);
  for(int j=0;j<=42;j++){
   float angle=a+(b-a)*j/42;
   g.setColour(j<=42*value?gold:Colours::dimgrey);
   g.drawLine({centre.getPointOnCircumference(r+2,angle),centre.getPointOnCircumference(r+6,angle)},1.7f);
  }
  g.setColour(paper);g.drawLine({centre.getPointOnCircumference(r*.62f,a+(b-a)*value),centre.getPointOnCircumference(r*.93f,a+(b-a)*value)},2);
 }
};
struct Curve:Component{
 Controls& c; int row=0,first=0,end=0,prev=0;bool select=false;
 using Snapshot=std::array<float,88>;
 std::vector<Snapshot> history[8],future[8];
 Curve(Controls& x):c(x){}
 Snapshot snapshot(){Snapshot s;for(int i=0;i<88;i++)s[i]=c.key[row][i];return s;}
 std::function<void()> changing;
 void mark(){if(changing)changing();if(history[row].size()>=64)history[row].erase(history[row].begin());history[row].push_back(snapshot());future[row].clear();}
 void action(int a){
  auto& h=a==3?future[row]:history[row];auto& f=a==3?history[row]:future[row];
  if(a>=2){
   if(h.empty())return;f.push_back(snapshot());
   for(int i=0;i<88;i++)c.key[row][i]=h.back()[i];h.pop_back();
  }else{
   mark();auto s=snapshot();
   for(int i=jmin(first,end);i<=jmax(first,end);i++)c.key[row][i]=a?curves[row].init:(s[jmax(0,i-1)]+2*s[i]+s[jmin(87,i+1)])*.25f;
  } repaint();
 }
 int index(int x){return jlimit(0,87,(x-56)*88/(getWidth()-70));}
 void mouseDown(const MouseEvent& e)override{
  select=e.mods.isShiftDown()||e.mods.isRightButtonDown();
  prev=index(e.x);if(!e.mods.isCtrlDown())first=end=prev;
  if(!select)mark();mouseDrag(e);
 }
 void mouseDrag(const MouseEvent& e)override{
  int i=index(e.x);
  if(select)end=i;
  else{
   auto p=curves[row];float v=jmap(jlimit(0.f,1.f,(e.y-36.f)/(getHeight()-120)),p.hi,p.lo);
   if(e.mods.isCtrlDown()){
    for(int k=jmin(first,end);k<=jmax(first,end);k++)c.key[row][k]=v;
   }else{
    float old=c.key[row][prev];
    for(int k=jmin(prev,i);k<=jmax(prev,i);k++)c.key[row][k]=i==prev?v:old+(v-old)*(k-prev)/(i-prev);
    prev=end=i;
   }
  }repaint();
 }
 void paint(Graphics& g)override{
  g.fillAll(panel);auto p=curves[row];float dx=(getWidth()-70)/88.f,h=getHeight()-120.f;
  auto y=[&](float v){return 36+h*(p.hi-v)/(p.hi-p.lo);};
  g.setColour(gold.withAlpha(.12f));g.fillRect(56+jmin(first,end)*dx,36.f,(std::abs(first-end)+1)*dx,h);
  for(int i=0;i<=4;i++){
   float v=p.lo+(p.hi-p.lo)*i/4;
   g.setColour(Colours::grey);g.drawHorizontalLine(int(y(v)),56,getWidth()-14.f);
   g.drawText(String(v,1),0,int(y(v))-10,51,20,Justification::centredRight);
  }
  g.setColour(paper);g.drawText(MidiMessage::getMidiNoteName(21+end,true,true,4)+"   MIDI "+String(21+end)+"    "+String(c.key[row][end].load(),2)+" "+p.unit+"        Shift + drag   /   Ctrl + drag",56,3,700,25,Justification::left);
  g.drawHorizontalLine(int(y(p.init)),56,getWidth()-14.f);
  Path path;g.setFont(10.f);
  for(int i=0;i<88;i++){
   float x=56+(i+.5f)*dx,v=y(c.key[row][i]);
   if(!i)path.startNewSubPath(x,v);else path.lineTo(x,v);
   g.setColour(gold);g.fillEllipse(x-3,v-3,6,6);
   Graphics::ScopedSaveState save(g);g.addTransform(AffineTransform::rotation(-MathConstants<float>::halfPi,x,h+45));
   g.setColour(paper);g.drawText(String(i+21)+" "+MidiMessage::getMidiNoteName(i+21,true,true,4),int(x)-68,int(h+39),67,12,Justification::right);
  }
  g.setColour(gold);g.strokePath(path,PathStrokeType(1.5f));
 }
};
