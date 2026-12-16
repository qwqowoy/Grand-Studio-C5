#pragma once
#include "Slots.h"
#include <mutex>
#include <condition_variable>

// Presets are always P2 documents. Only instance snapshots have this envelope.
struct Work {
 Controls& c;Slots slots;
 int bank=0,selected=0,active=-1;
 String title,clean,window;
 bool prompt=true;
 std::atomic<int> channel{},learn{-1},mapping[128],pending{-1},revision{},activity{},ccLast{-1};
 std::atomic<bool> programs{true},transition{},resetNotes{};
 std::atomic<int> factoryChange{-1};
 std::function<void(int)> request;
 explicit Work(Controls& ctrl):c(ctrl),clean(ctrl.json()){for(auto& m:mapping)m=-1;}
 static bool allowed(int cc){return cc>=0&&cc<120&&cc!=64&&cc!=66&&cc!=67;}
 void assign(int dest,int cc){
  for(auto& m:mapping)if(m==dest)m=-1;
  if(allowed(cc))mapping[cc]=dest;
  ++revision;
 }
 int source(int dest)const{for(int i=0;i<120;i++)if(mapping[i]==dest)return i;return -1;}
 void setChannel(int n){if(channel.exchange(n)!=n)resetNotes=true;}
 bool route(const MidiMessage& m){
  auto ch=channel.load();if(ch&&m.getChannel()!=ch)return false;
  ++activity;
  if(m.isProgramChange()){
   if(programs&&m.getProgramChangeNumber()<32)pending=m.getProgramChangeNumber();
   return false;
  }
  if(!m.isController())return true;
  int k=m.getControllerNumber();ccLast=k;
  if(!allowed(k))return true;
  int id=learn.exchange(-1);
  if(id>=0){assign(id,k);return false;}
  id=mapping[k];if(id<0)return true;
  int raw=m.getControllerValue();
  if(id==N){if(programs)pending=raw/4;return false;}
  auto a=params[id];float value=a.lo+(a.hi-a.lo)*raw/127.f;
  if(id==46||id==47||id==55)value=std::round(value);
  c.values[id]=value;if(id==44&&raw)c.values[55]=0;
  ++revision;return false;
 }
 void applied(int n,String name){
  active=n;title=name;if(n>=0){selected=n;bank=n/8;}
  clean=c.json();transition=true;++revision;
 }
 bool recall(int n,const String& data){
  if(!isPositiveAndBelow(n,32)||!c.restore(data))return false;
  applied(n,Slots::title(data));return true;
 }
 void poll(){
  int f=factoryChange.exchange(-1);
  if(f>=0){active=-1;title.clear();clean=c.json();++revision;}
  int n=pending.exchange(-1);if(n<0)return;
  if(request)request(n);else recall(n,slots.read(n));
 }
 String snapshot(bool standalone)const{
  auto* obj=new DynamicObject;var v(obj);
  obj->setProperty("schema",3);obj->setProperty("sound",c.state());
  obj->setProperty("baseline",clean);obj->setProperty("title",title);
  obj->setProperty("active",active);obj->setProperty("selected",selected);obj->setProperty("bank",bank);
  obj->setProperty("english",c.english.load());obj->setProperty("prompt",prompt);
  obj->setProperty("channel",channel.load());obj->setProperty("programs",programs.load());
  Array<var> a;for(auto& m:mapping)a.add(m.load());obj->setProperty("learn",a);
  if(standalone)obj->setProperty("window",window);
  return JSON::toString(v,true,16);
 }
 bool restore(String data,bool standalone){
  var v=JSON::parse(data);
  if(!v.hasProperty("schema")){
   if(!c.restore(data))return false;
   applied(-1,{});return true;
  }
  if(int(v["schema"])!=3||v["learn"].size()!=128)return false;
  int a=v["active"],b=v["bank"],s=v["selected"],ch=v["channel"];
  if(a< -1||a>31||b<0||b>3||s<0||s>31||ch<0||ch>16)return false;
  for(auto key:{"active","bank","selected","channel"})if(!v[key].isInt())return false;
  for(auto key:{"english","prompt","programs"})if(!v[key].isBool())return false;
  for(int i=0;i<128;i++){auto m=v["learn"][i];if(!m.isInt()||int(m)<-1||int(m)>N||(!allowed(i)&&int(m)!=-1))return false;}
  Controls valid;if((v["baseline"].toString().isNotEmpty()&&!valid.restore(v["baseline"].toString()))||!c.restore(JSON::toString(v["sound"],true,16)))return false;
  clean=v["baseline"].toString();active=a;bank=b;selected=s;title=v["title"].toString().substring(0,64);
  c.english=bool(v["english"]);prompt=v["prompt"];programs=bool(v["programs"]);channel=ch;
  for(int i=0;i<128;i++)mapping[i]=int(v["learn"][i]);
  if(standalone)window=v["window"].toString();
  factoryChange=-1;learn=-1;pending=-1;++revision;return true;
 }
};
inline bool replaceText(const File& f,const String& data){
 if(f.getParentDirectory().createDirectory().failed())return false;
 TemporaryFile tmp(f);
 return tmp.getFile().replaceWithText(data)&&tmp.overwriteTargetFileWithTemporary();
}
struct Session {
 File file,backup;
 explicit Session(File dir=c5Folder()):file(dir.getChildFile("session-3.json")),backup(dir.getChildFile("session-3.prev.json")){}
 bool load(Work& w)const{return w.restore(file.loadFileAsString(),true)||w.restore(backup.loadFileAsString(),true);}
 bool store(String data)const{
  Controls ctrl;Work check(ctrl);
  if(!check.restore(data,true))return false;
  String old=file.loadFileAsString();
  if(data==old)return true;
  if(check.restore(old,true)){if(!replaceText(backup,old))return false;}
  else if(!check.restore(backup.loadFileAsString(),true)&&!replaceText(backup,data))return false;
  return replaceText(file,data);
 }
};
// The message thread supplies immutable snapshots. A single writer coalesces
// pending saves. Destruction drains the last snapshot after audio has stopped.
struct Saver {
 Session session;std::mutex mutex;std::condition_variable cv;
 String previous,queued;double due=0;bool stopping=false;
 std::atomic<bool> failed{};std::thread thread;
 explicit Saver(Session s):session(s),thread([this]{
  std::unique_lock lock(mutex);
  for(;;){
   cv.wait(lock,[this]{return stopping||queued.isNotEmpty();});
   if(queued.isEmpty()&&stopping)break;
   String data=std::exchange(queued,String());lock.unlock();
   failed=!session.store(data);lock.lock();
  }
 }){}
 void tick(const Work& w,bool final=false){
  double now=Time::getMillisecondCounterHiRes();String state=w.snapshot(true);
  if(state!=previous){previous=state;due=now+650;}
  if(final||(due&&now>=due)){
   {std::lock_guard lock(mutex);queued=previous;}
   due=0;cv.notify_one();
  }
 }
 ~Saver(){{std::lock_guard lock(mutex);stopping=true;}cv.notify_one();thread.join();}
};
