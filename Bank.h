#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <fstream>
#include <immintrin.h>
#include <map>
using namespace juce;
struct Region {
 AudioBuffer<float>* wav{};
 int root{},layer{};
 float gain{},track{},tune{},release{},decay{};
 String name;
};
inline File samplePreference(){
 return File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("Grand Studio C5/samples.path");
}
inline File sampleRoot(){
 auto dir=SystemStats::getEnvironmentVariable("GRAND_STUDIO_C5_DIR",{});
 if(dir.isEmpty())dir=samplePreference().loadFileAsString().trim();
 if(File::isAbsolutePath(dir))return File(dir);
 return File::getSpecialLocation(File::commonApplicationDataDirectory).getChildFile("Grand Studio/Grand Studio C5/Samples");
}
struct Bank {
 std::map<std::string,AudioBuffer<float>> audio;
 Region keys[4][128][128]{}, pedals[4]{};
 std::atomic<int> count{};
 std::atomic<bool> ready{},finished{};
 int64 bytes{};
 void load(){
  File dir=sampleRoot();
  std::ifstream in(dir.getChildFile("regions.txt").getFullPathName().toWideCharPointer());
  std::string path;
  int kind,lo,hi,v,w,root,layer;
  float db,track,tune,release,decay;
  while(in>>kind>>lo>>hi>>v>>w>>root>>layer>>db>>track>>tune>>release>>decay>>path){
   if(kind<0||kind>6||root<0||root>127||lo<0||lo>hi||v>w||File::isAbsolutePath(path)||path.find(":")!=std::string::npos||hi>127||v<1||w>127||path.find("..")!=std::string::npos)return;
   auto& a=audio[path];
   if(!a.getNumSamples()){
    WavAudioFormat format;
    std::unique_ptr<AudioFormatReader> r(format.createReaderFor(dir.getChildFile(path).createInputStream().release(),true));
    if(!r || r->numChannels!=2 || r->sampleRate!=48000 || r->bitsPerSample!=24)return;
    int n=(int)r->lengthInSamples;
    a.setSize(2,n+32);a.clear();
    if(!r->read(&a,16,n,0,true,true))return;
    bytes+=8LL*(n+32);++count;
   }
   Region z{&a,root,layer,Decibels::decibelsToGain(db),track,tune,release,decay,path};
   if(kind>=3)pedals[kind-3]=z;
   else for(int k=lo;k<=hi;k++)for(int j=v;j<=w;j++)keys[kind==2&&keys[2][k][j].wav?3:kind][k][j]=z;
  }
  for(int k=21;k<=108;k++)for(int j=1;j<=127;j++)if(!keys[0][k][j].wav)return;
  ready=count==641;
 }
};
// Windowed sinc, precomputed fractional phases. Identity at integer native positions.
struct Sinc {
 alignas(16) float coeff[1024][24]{};
 void setup(double rate){
  double cutoff=std::min(1.,rate/48000.);
  for(int i=0;i<1024;i++){
   double sum=0;
   for(int j=0;j<24;j++){
    double x=j-11-i/1024., p=MathConstants<double>::pi*x;
    sum+=coeff[i][j]=float((x==0?cutoff:sin(p*cutoff)/p)*(.42+.5*cos(p/12)+.08*cos(p/6)));
   }
   for(auto& c:coeff[i])c/=float(sum);
  }
 }
 float read(const float* a,double pos)const{
  int i=int(pos);a+=i-11;
  auto* c=coeff[int((pos-i)*1024)];
  __m128 x=_mm_setzero_ps(),y=x;
  for(int j=0;j<24;j+=8){
   x=_mm_add_ps(x,_mm_mul_ps(_mm_loadu_ps(a+j),_mm_load_ps(c+j)));
   y=_mm_add_ps(y,_mm_mul_ps(_mm_loadu_ps(a+j+4),_mm_load_ps(c+j+4)));
  }
  x=_mm_add_ps(x,y);x=_mm_add_ps(x,_mm_movehl_ps(x,x));
  return _mm_cvtss_f32(_mm_add_ss(x,_mm_shuffle_ps(x,x,1)));
 }
};
