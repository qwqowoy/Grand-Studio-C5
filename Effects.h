#pragma once
#include "Controls.h"
#include "Hall.h"
struct Resonance { virtual ~Resonance()=default; virtual void add(float*,float*,int) noexcept=0; };
struct Effects{
 struct Filter{
  float a[6]{},s[2][2]{};
  void set(std::array<float,6> b){for(int i=0;i<6;i++)a[i]=b[i]/b[3];}
  float run(int i,float x){
   auto* p=s[i];float y=x*a[0]+p[0];
   p[0]=x*a[1]-y*a[4]+p[1];p[1]=x*a[2]-y*a[5];return y;
  }
 }eq[10];
 Hall hall;
 double sr=48000;
 void prepare(double rate){
  sr=rate;hall.prepare(rate);
  for(auto& f:eq)f={};
 }
 void process(Controls& c,float* l,float* r,int n){
  using Co=dsp::IIR::ArrayCoefficients<float>;
  float freq[]={105,580,4900,2500,330,7900,13900,c[35]};
  bool enabled[10]{};
  for(int j=0;j<8;j++){
   float db=c[j==7?36:25+j];
   if((enabled[j]=db!=0)){
    float gain=Decibels::decibelsToGain(db);
    eq[j].set(j==3||j==6?Co::makeHighShelf(sr,freq[j],.707f,gain):Co::makePeakFilter(sr,freq[j],j==7?c[37]:.85f,gain));
   }
  }
  if((enabled[8]=c[38]>0))eq[8].set(Co::makeHighPass(sr,c[38]));
  if((enabled[9]=c[39]<20000))eq[9].set(Co::makeLowPass(sr,c[39]));
  float w=c[33]*.01f,p=c[34]*.01f,g=Decibels::decibelsToGain(c[45]);
  bool limit=c[46]>=.5f;
  hall.begin(c);
  for(int i=0;i<n;i++){
   float side=(l[i]-r[i])*(w-1)*.5f;
   float a=(l[i]+side)*(1-jmax(p,0.f)),z=(r[i]-side)*(1+jmin(p,0.f));
   for(int j=0;j<10;j++)if(enabled[j]){a=eq[j].run(0,a);z=eq[j].run(1,z);}
   hall.sample(a,z);
   float gain=limit?jmin(g,.98f/jmax(.00001f,std::abs(a),std::abs(z))):g;
   l[i]=a*gain;r[i]=z*gain;
  }
 }
};
