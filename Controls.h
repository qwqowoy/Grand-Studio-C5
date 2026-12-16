#pragma once
#include "Bank.h"
#include "Velocity.h"
struct Param {const char *zh,*en,*unit;float lo,hi,init;};
constexpr Param params[]={
 {"琴槌柔和度","Hammer softness","%",0,100,0},
 {"敲擊感","Strike","dB",-6,6,0},
 {"起音強度","Attack","dB",-9,9,0},
 {"起音柔化","Fade in","ms",0,20,0},
 {"力度層偏移","Layer shift","vel",-32,32,0},
 {"動態範圍","Dynamics","%",0,150,100},
 {"強奏亮度","Forte edge","dB",-6,6,0},
 {"弱奏柔和度","Piano softness","%",0,100,0},
 {"力度曲線","Velocity exponent","x",.3,3,1},
 {"最低力度","Minimum","vel",1,127,1},
 {"最高力度","Maximum","vel",1,127,127},
 {"弱奏靈敏度","Soft response","vel",-32,32,0},
 {"強奏靈敏度","Hard response","vel",-32,32,0},
 {"力度偏移","Velocity offset","vel",-32,32,0},
 {"延音長度","Sustain","%",10,100,100},
 {"低音衰減","Bass decay","dB/s",0,12,0},
 {"中音衰減","Middle decay","dB/s",0,12,0},
 {"高音衰減","Treble decay","dB/s",0,12,0},
 {"調律","Tuning","ct",-100,100,0},
 {"伸展調律","Stretch","ct",-40,40,0},
 {"放鍵衰減","Release","s",.1,4,1},
 {"制音效率","Damping","%",20,200,100},
 {"放鍵音量","Key noise","dB",-60,6,0},
 {"踏板音量","Pedal noise","dB",-60,6,0},
 {"原錄共鳴尾音","Recorded tails","dB",-60,6,0},
 {"低音厚度","Body","dB",-6,6,0},
 {"中音飽滿度","Fullness","dB",-6,6,0},
 {"高音透明度","Clarity","dB",-6,6,0},
 {"明亮度","Brightness","dB",-6,6,0},
 {"木質感","Wood","dB",-6,6,0},
 {"金屬光澤","Sheen","dB",-6,6,0},
 {"空氣感","Air","dB",-6,6,0},
 {"瞬態解析","Definition","dB",-6,6,0},
 {"寬度","Width","%",0,180,100},
 {"聲像","Pan","%",-100,100,0},
 {"中心頻率","EQ frequency","Hz",50,16000,1000},
 {"增益","EQ gain","dB",-12,12,0},
 {"品質因子","EQ Q","Q",.2,8,1},
 {"低切","Low cut","Hz",0,500,0},
 {"高切","High cut","Hz",1000,20000,20000},
 {"早期反射","Early reflection","%",0,60,0},
 {"預延遲","Pre-delay","ms",0,200,18},
 {"殘響長度","Decay","s",.2,10,1.8},
 {"吸音","Damping","%",0,100,48},
 {"空間殘響","Wet","%",0,100,0},
 {"主音量","Master","dB",-24,24,-9},
 {"安全限幅","Safety ceiling","",0,1,0},
 {"複音","Voices (64/128/256)","",0,2,2},
 {"空間大小","Room size","%",0,100,60},
 {"擴散","Diffusion","%",0,100,78},
 {"混響低切","Low cut","Hz",20,900,120},
 {"混響高切","High cut","Hz",1500,20000,14000},
 {"混響寬度","Stereo width","%",0,180,110},
 {"調變深度","Mod depth","ms",0,2,.25},
 {"調變速率","Mod rate","Hz",.05,2,.31},
 {"旁通","Bypass","",0,1,0}
};
constexpr int N=std::size(params);
constexpr const char* patches[]={"Original C5","Concert","Crystal","Romantic","Studio","Pop & Jazz"};
constexpr const char* chinese[]={"原音","演奏會","晶透","浪漫","錄音室","流行爵士"};
constexpr Param curves[]={{"音量","Gain","dB",-12,12,0},{"音高","Pitch","ct",-100,100,0},{"明亮度","Brightness","dB",-6,6,0},{"力度偏移","Velocity","vel",-32,32,0},{"起音","Attack","dB",-9,9,0},{"延音","Sustain","%",10,100,100},{"放鍵","Release","dB",-60,6,0},{"共鳴","Resonance","dB",-60,6,0}};
struct Controls{
 std::atomic<float> values[N],key[8][88];
 std::atomic<bool> dry{false},english{false};
 Velocity velocity;
 std::atomic<int> base{},space{};
 void room(int id){
  for(int i=0;i<13;i++)values[roomIds[i]]=rooms[id][i];
  space=id;
 }
 Controls(){velocity.set(shape(0),0);preset(0);}
 float operator[](int i)const{return dry?params[i].init:values[i].load();}
 float per(int i,int n)const{return dry?curves[i].init:key[i][n-21].load();}
 void preset(int id){
  for(int j=0;j<N;j++)values[j]=params[j].init;
  for(int j=0;j<8;j++)for(auto& k:key[j])k=curves[j].init;
  constexpr float table[][9]={
   {0,0,0,0,0,100,0,60,0},
   {3,0,1.5,1,.5,118,16,80,-.7},
   {0,1,-1,0,2,110,9,66,-.5},
   {22,-1,1,2,-1,108,13,74,0},
   {0,.5,0,.5,.7,96,3,36,-.3},
   {0,2,-1,1,1,102,5,38,-.8}};
  int ids[]={0,2,25,26,28,33,44,42,45};
  for(int i=0;i<9;i++)values[ids[i]]=table[id][i];
  values[45]=table[id][8]-9;
  base=id;room(std::array<int,6>{0,4,5,3,1,2}[id]);values[44]=table[id][6];
  dry=false;
 }
 var state()const{
  auto* o=new DynamicObject;var v(o);
  o->setProperty("version",2);o->setProperty("instrument","Grand Studio C5");
  o->setProperty("factory",base.load());o->setProperty("space",space.load());
  o->setProperty("dry",dry.load());o->setProperty("curve",velocity.kind.load());
  Array<var> a,b;
  for(auto& p:values)a.add(double(p.load()));
  for(auto& row:key)for(auto& p:row)a.add(double(p.load()));
  for(int y:velocity.points())b.add(y);
  o->setProperty("parameters",a);o->setProperty("points",b);return v;
 }
 String json()const{return JSON::toString(state(),true,16);}
 bool restore(String s){
  auto v=JSON::parse(s);bool old=v.isArray();
  int n=old?48:N;
  var a=old?v:v["parameters"];
  if(!a.isArray()||a.size()!=n+704)return false;
  int id=0,r=0,k=0;Points points=shape(0);
  if(!old){
   if(int(v["version"])!=2||v["instrument"].toString()!="Grand Studio C5"||v["points"].size()!=128)return false;
   id=v["factory"];r=v["space"];k=v["curve"];
   if(!isPositiveAndBelow(id,6)||!isPositiveAndBelow(r,7)||!isPositiveAndBelow(k,7))return false;
   for(int i=0;i<128;i++){if(!v["points"][i].isInt())return false;points[i]=v["points"][i];}
   if(!Velocity::valid(points))return false;
  }
  for(int i=0;i<a.size();i++){
   auto p=i<n?params[i]:curves[(i-n)/88];
   if(old&&i==42)p={nullptr,nullptr,nullptr,0,100,60};
   if(!(a[i].isDouble()||a[i].isInt())||!(float(a[i])>=p.lo&&float(a[i])<=p.hi))return false;
  }
  if(old){
   room(0);
   for(int j=1;j<127;j++)points[j]=roundToInt(127*powf(j/127.f,float(a[8])));
   k=6;
  }
  int i=0;for(;i<n;i++)values[i]=float(a[i]);
  if(old){values[42]=.25f+float(a[42])*.03f;values[8]=1;}
  for(auto& row:key)for(auto& p:row)p=float(a[i++]);
  velocity.set(points,k);base=id;space=r;dry=!old&&bool(v["dry"]);return true;
 }
};
