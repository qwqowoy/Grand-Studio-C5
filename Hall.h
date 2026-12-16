#pragma once
#include "third_party/signalsmith/mix.h"
// Orthogonal 16-line FDN. The two read heads move between room geometries
// without flushing the late field or sweeping pitch through a large interval.
struct Hall {
 struct Line{
  std::vector<float> a;int head=0,mask=0;
  void init(int n){int len=nextPowerOfTwo(n+4);a.assign(len,0);mask=len-1;head=0;}
  float tap(float d)const{
   int k=int(d);float t=d-k;float x=a[(head-k)&mask];
   return x+t*(a[(head-k-1)&mask]-x);
  }
  void push(float v){a[head]=v;head=(head+1)&mask;}
 };
 Line late[16],pre[2],diff[2][4];
 float hz=48000,ms=48,amount[13]{},target[13]{},dec[16]{},phase[16]{},lp[16]{},low[2]{},high[2]{};
 float from=0,to=0,preA=0,preB=0,blend=1,smooth=0;
 bool first=true;
 int tick=0;
 float sine[2048]{};
 static constexpr float times[]={27.11f,29.53f,32.71f,35.17f,37.93f,41.09f,43.39f,47.47f,50.69f,53.11f,56.83f,61.31f,64.79f,68.21f,71.93f,77.59f};
 void prepare(double rate){
  hz=float(rate);ms=hz*.001f;first=true;blend=1;tick=0;smooth=1-std::exp(-1/(hz*.022f));
  for(int i=0;i<2048;i++)sine[i]=std::sin(i*MathConstants<float>::twoPi/2048);
  for(int i=0;i<16;i++){late[i].init(int(.115*hz));lp[i]=0;phase[i]=i*113.f;}
  for(int ch=0;ch<2;ch++){
   low[ch]=high[ch]=0;pre[ch].init(int(.29*hz));
   for(auto& d:diff[ch])d.init(int(.018*hz));
  }
 }
 void begin(const Controls& c){
  for(int i=0;i<13;i++)target[i]=c[roomIds[i]];
  target[0]=target[12]>.5f?0:target[0]*.01f;
  target[2]=.49f+.83f*target[2]*.01f;target[3]*=ms;
  target[6]=1-expf(-6.2831853f*target[6]/hz);
  target[7]=1-expf(-6.2831853f*target[7]/hz);
  target[5]=1-expf(-6.2831853f*(18000*powf(.085f,target[5]*.01f))/hz);
  if(first){
   std::copy_n(target,13,amount);from=to=target[2];preA=preB=target[3];first=false;
  }
  if(blend>=1&&(to!=target[2]||preB!=target[3])){
   from=to;preA=preB;to=target[2];preB=target[3];blend=0;
  }
 }
 void sample(float& a,float& b){
  for(int i=0;i<12;i++)amount[i]+=smooth*(target[i]-amount[i]);
  if(target[0]==0&&amount[0]<1e-6f)amount[0]=0;
  blend=jmin(1.f,blend+1/(hz*.18f));float m=blend*blend*(3-2*blend);
  auto tap=[&](Line& l,float d,float e){float y=l.tap(e);return m>=1?y:y+(1-m)*(l.tap(d)-y);};
  float src[2]={a,b},in[2],er[2]{};
  for(int j=0;j<2;j++){
   low[j]+=amount[6]*(src[j]-low[j]);high[j]+=amount[7]*(src[j]-low[j]-high[j]);
   pre[j].push(high[j]);
  }
  constexpr float ap[2][4]={{3.17f,5.21f,8.87f,13.19f},{3.79f,6.43f,9.97f,14.41f}};
  constexpr float echoes[]={5.9f,9.3f,15.7f,22.4f,31.1f,44.7f};
  for(int j=0;j<2;j++){
   float x=tap(pre[j],1+preA,1+preB);
   for(int k=0;k<6;k++){
    float t=(echoes[k]+j*1.31f)*ms;
    er[j]+=tap(pre[j^(k&1)],1+preA+t*from,1+preB+t*to)*(k%3==2?-.28f:.32f);
   }
   for(int k=0;k<4;k++){
    auto& d=diff[j][k];float delayed=d.tap(ap[j][k]*ms);
    float g=.0068f*amount[4],y=delayed-g*x;d.push(x+g*y);x=y;
   }
   in[j]=x;
  }
  if((tick++&31)==0)for(int i=0;i<16;i++)
   dec[i]=expf(-.006907755f*times[i]*(from+m*(to-from))/amount[1]);
  float v[16],left=0,right=0;
  for(int i=0;i<16;i++){
   float t=ms*times[i];
   phase[i]+=2048*amount[11]*(.69f+.043f*i)/hz;if(phase[i]>=2048)phase[i]-=2048;
   int idx=int(phase[i]);float mod=amount[10]*ms*(sine[idx]+(sine[(idx+1)&2047]-sine[idx])*(phase[i]-idx));
   float x=tap(late[i],t*from+mod,t*to+mod);
   lp[i]+=amount[5]*(x-lp[i]);v[i]=lp[i]*dec[i];
   left+=(i&2)?x:-x;right+=(i&4)?x:-x;
  }
  signalsmith::mix::Hadamard<float,16>::inPlace(v);
  for(int i=0;i<16;i++)late[i].push(v[(i+5)&15]+(i&8?-.245f:.245f)*in[i&1]);
  left=left*.235f+er[0]*amount[8]*.01f;right=right*.235f+er[1]*amount[8]*.01f;
  float mid=.5f*(left+right),side=.005f*amount[9]*(left-right);
  if(amount[0]>0){a+=amount[0]*(mid+side-a);b+=amount[0]*(mid-side-b);}
 }
};
