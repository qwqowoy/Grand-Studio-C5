#pragma once
#include "Controls.h"
struct Voice{
 const Region* z{};double pos=16,step=1,age=0;
 int note=0,vel=0,kind=0,fade=0;
 bool held=true,latch=false;
 float level=1,env=1,peak=0,bass[2]{};
};
struct Voices{
 Bank& bank;Controls& c;Sinc sinc;
 Voice pool[288]{};
 double sr=48000; int pedal=0,cycle[2]{};
 bool sost=false,soft=false;
 std::atomic<const Region*> last{};
 std::atomic<int> active{},midi{},cc{},velocity{};
 void prepare(double r){sr=r;sinc.setup(sr);for(auto& v:pool)v={};pedal=0;soft=sost=false;}
 Voice& allocate(){
  Voice* best=nullptr,*free=nullptr;float score=1e10f;int count=0;
  for(auto& v:pool){
   if(!v.z){free=&v;continue;}
   if(v.fade)continue;
   ++count;
   float s=(v.kind?0.f:v.held?10.f:v.latch||pedal>=64?2.f:1.f)+v.peak+(v.age<.04?5.f:0.f);
   if(s<score){best=&v;score=s;}
  }
  if(count>= (64<<jlimit(0,2,roundToInt(c[47])))&&best&&free)best->fade=128;
  if(free)return *free;
  return best?*best:pool[0];
 }
 void start(int n,int vel,int type,float elapsed=0){
  int k=type==0?jlimit(1,127,roundToInt(vel+c[4])):vel;
  auto& z=type==7?bank.keys[3][n][k]:type<3?bank.keys[type][n][k]:bank.pedals[type-3];
  if(!z.wav)return;
  auto& v=allocate();v={};v.z=&z;v.note=n;v.vel=vel;v.kind=type==7?2:type;
  float ct=z.tune+c[18]+c.per(1,n)+c[19]*std::pow((n-64.f)/44.f,3.f);
  v.step=48000/sr*(v.kind>=3?1:std::exp2((n-z.root+ct/100.)/12));
  float db=c.per(0,n);
  if(type==1)db+=c[22]+c.per(6,n)-elapsed*z.decay;
  if(v.kind==2)db+=c[24]+c.per(7,n)-elapsed*z.decay;
  if(v.kind>=3)db=c[23];
  v.level=z.gain*Decibels::decibelsToGain(db)*std::pow(vel/127.f,z.track*.02f*(type?1:c[5]*.01f));
  if(!type){last=&z;midi=n;velocity=vel;}
 }
 void event(const MidiMessage& m){
  if(!bank.ready)return;
  if(m.isAllSoundOff()||m.isAllNotesOff()){for(auto& v:pool)if(v.z)v.fade=128;pedal=0;sost=soft=false;return;}
  if(m.isController()){
   int id=m.getControllerNumber(),value=m.getControllerValue();cc=id*128+value;
   if(id==64){
    int down=value>=64;
    if((value>=126&&pedal<126)||(value<=1&&pedal>1)){
     if(!down)for(auto& v:pool)if(v.z&&v.kind>=5)v.fade=128;
     start(60,127,3+2*down+(cycle[down]++%2));
    }
    pedal=value;
   }
   if(id==66){
    bool b=value>=64;
    if(sost!=b)for(auto& v:pool)v.latch=b&&v.held&&!v.kind;
    sost=b;
   }
   if(id==67)soft=value>=64;
   return;
  }
  if(!m.isNoteOnOrOff())return;
  int n=m.getNoteNumber();if(n<21||n>108)return;
  if(m.isNoteOn()){
   float x=m.getVelocity()/127.f;
   int vel=roundToInt((c.dry?int(m.getVelocity()):c.velocity.lut[m.getVelocity()].load())+c[13]+c.per(3,n)+c[11]*(1-x)+c[12]*x-(soft?14:0));
   vel=jlimit(int(c[9]),jmax(int(c[9]),int(c[10])),vel);c.velocity.push(m.getVelocity(),vel);start(n,vel,0);
  }else{
   Voice* a=nullptr;
   for(auto& v:pool)if(v.z&&!v.kind&&v.note==n&&v.held&&(!a||v.age>a->age))a=&v;
   if(a){a->held=false;int vel=a->vel;float t=float(a->age);start(n,vel,1,t);start(n,vel,2,t);start(n,vel,7,t);}
  }
 }
 void render(float* l,float* r,int frames){
  int used=0;
  for(auto& v:pool)if(v.z){
   ++used;
   auto& a=*v.z->wav;
   int n=v.note;
   float damping=!v.kind&&!v.held&&!v.latch&&pedal<64?(1-pedal/64.f)*c[21]*.01f/c[20]/v.z->release:0;
   float loss=v.kind?0:c[n<48?15:n<72?16:17]+.1f*(200-c[14]-c.per(5,n));
   float mult=expf(float((-9.21*damping-.115129*loss)/sr));
   float x=v.vel/127.f;
   float edge=v.kind?0:c.per(2,n)+x*c[6]-.08f*(c[0]+(1-x)*c[7]);
   float high=Decibels::decibelsToGain(edge)-1;
   float attack=Decibels::decibelsToGain(c[2]+c.per(4,n))-1;
   float strike=Decibels::decibelsToGain(c[1])-1;
   float def=Decibels::decibelsToGain(c[32])-1;
   float ramp=c[3]*.001f,alpha=1-expf(float(-15080/sr));
   float peak=0;
   for(int i=0;i<frames;i++){
    if(v.pos>=a.getNumSamples()-16||v.env<.00001f){v.z=nullptr;break;}
    float amp=v.env*v.level,t=float(v.age);
    float fast=jmax(0.f,1-t*50);
    if(!v.kind)amp*=(1+attack*jmax(0.f,1-t*10))*(1+strike*fast)*(ramp>0?jmin(1.f,t/ramp):1);
    if(v.fade)amp*=v.fade/128.f;
    for(int ch=0;ch<2;ch++){
     float y=sinc.read(a.getReadPointer(ch),v.pos);
     v.bass[ch]+=alpha*(y-v.bass[ch]);
     y=amp*(y+(y-v.bass[ch])*(high+(v.kind?0:def*fast)));
     (ch?r:l)[i]+=y;peak=jmax(peak,std::abs(y));
    }
    v.env*=mult;v.age+=1/sr;v.pos+=v.step;
    if(v.fade&&!--v.fade){v.z=nullptr;break;}
   }
   v.peak=jmax(peak,v.peak*.9f);
  }
  active=used;
 }
};
