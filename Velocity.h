#pragma once
using Points=std::array<int,128>;
inline Points shape(int id){
 Points p;p.fill(-1);p[0]=0;p[127]=127;
 constexpr int y[][3]={{32,64,96},{49,82,106},{17,45,83},{58,90,111},{16,64,112},{44,64,84}};
 if(id>0&&id<6)for(int j=0;j<3;j++)p[32*(j+1)]=y[id][j];
 return p;
}
struct Velocity {
 std::atomic<int> point[128]{},lut[128]{},recent[96]{},count{},kind{},last{};
 Points points()const{Points p;for(int i=0;i<128;i++)p[i]=point[i];return p;}
 static bool valid(const Points& p){
  if(p.front()!=0||p.back()!=127)return false;
  int prev=0;for(int y:p)if(y!=-1){if(y<prev||y>127)return false;prev=y;}return true;
 }
 void set(const Points& p,int id){
  if(!valid(p))return;
  int x[128],n=0;float slope[128]{},tangent[128]{};
  for(int i=0;i<128;i++){point[i]=p[i];if(p[i]>=0)x[n++]=i;}
  for(int i=0;i<n-1;i++)slope[i]=float(p[x[i+1]]-p[x[i]])/(x[i+1]-x[i]);
  tangent[0]=slope[0];tangent[n-1]=slope[n-2];
  for(int i=1;i+1<n;i++){
   float a=slope[i-1],b=slope[i];tangent[i]=a*b>0?2*a*b/(a+b):0;
  }
  lut[0]=0;
  for(int i=0;i+1<n;i++)for(int k=x[i]+1;k<=x[i+1];k++){
   float h=float(x[i+1]-x[i]),t=(k-x[i])/h,u=1-t;
   float y=(1+2*t)*u*u*p[x[i]]+(1+2*u)*t*t*p[x[i+1]]+h*t*u*(u*tangent[i]-t*tangent[i+1]);
   lut[k]=jlimit(1,127,roundToInt(y));
  }
  kind=id;
 }
 void push(int input,int output){
  int index=count.load();recent[index%96]=input;last=input*128+output;count=(index+1)%960000;
 }
};
constexpr const char* spaces[]={"Dry","Studio","Chamber","Recital Hall","Concert Hall","Winter Hall","Cathedral"};
constexpr const char* spaceZh[]={"乾聲","錄音室","室內樂廳","獨奏廳","音樂廳","冬季晶透空間","大教堂"};
constexpr int roomIds[]={44,42,48,41,49,43,50,51,40,52,53,54,55};
constexpr float rooms[][13]={
 {0,1.8,60,18,78,42,120,14000,20,110,.25,.31,0},
 {10,.64,25,7,72,55,140,10500,38,94,.12,.42,0},
 {15,1.25,40,12,82,50,145,11600,32,104,.22,.33,0},
 {17,1.85,56,19,87,44,125,13100,24,112,.27,.36,0},
 {20,2.55,74,26,90,46,115,12400,20,120,.34,.29,0},
 {21,3.25,83,34,93,28,215,16900,15,136,.26,.23,0},
 {26,6.1,98,48,96,62,150,9100,12,128,.52,.19,0}
};
