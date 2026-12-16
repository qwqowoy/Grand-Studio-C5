#pragma once
// File parsing on the message thread. Each slot belongs to one thread at a time.
struct Player {
 struct Event {double seconds; uint8 bytes[3];int size;};
 struct Track {std::atomic<int> state{0};std::vector<Event> list;} tracks[2];
 std::atomic<int> pending{-1};
 std::atomic<bool> stop{false},playing{false};
 int active=-1;size_t index=0;double time=0;
 bool queue(const File& file){
  auto stream=file.createInputStream();MidiFile midi;
  if(!stream||!midi.readFrom(*stream))return false;
  midi.convertTimestampTicksToSeconds();MidiMessageSequence seq;
  for(int i=0;i<midi.getNumTracks();++i)seq.addSequence(*midi.getTrack(i),0);
  for(int k=0;k<2;k++){
   auto& t=tracks[k];int expected=0;
   if(!t.state.compare_exchange_strong(expected,1))continue;
   t.list.clear();
   for(int i=0;i<seq.getNumEvents();i++){
    auto& m=seq.getEventPointer(i)->message;
    if(!m.isNoteOnOrOff()&&!m.isController())continue;
    Event e{m.getTimeStamp(),{},m.getRawDataSize()};if(e.size>3)continue;
    std::memcpy(e.bytes,m.getRawData(),e.size);t.list.push_back(e);
   }
   if(t.list.empty()){t.state=0;return false;}
   int old=pending.exchange(k);if(old>=0)tracks[old].state=0;
   return true;
  }return false;
 }
 void begin(Notes& keys,Voices& engine){
  int next=pending.exchange(-1);
  if(stop.exchange(false)||next>=0){
   if(active>=0){keys.send(engine,MidiMessage::allNotesOff(1));tracks[active].state=0;}
   active=next;index=0;time=0;playing=next>=0;
  }
 }
 int nextPos(double rate,int n){
  if(active<0||index>=tracks[active].list.size())return n;
  return jlimit(0,n,roundToInt((tracks[active].list[index].seconds-time)*rate));
 }
 void send(Notes& keys,Voices& engine){
  auto& e=tracks[active].list[index++];keys.send(engine,MidiMessage(e.bytes,e.size));
 }
 void finish(double duration){
  if(active<0)return;
  time+=duration;if(index==tracks[active].list.size()){
   tracks[active].state=0;active=-1;playing=false;
  }
 }
};
