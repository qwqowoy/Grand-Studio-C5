#include "Piano.cpp"
#include "Device.h"
#include "Bench.h"
#include "Panel.h"
#include "LiveCheck.h"
struct Live:JUCEApplication{
 std::unique_ptr<LiveCheck> qa;
 std::unique_ptr<Device> device;
 std::unique_ptr<Bench> bench;
 std::unique_ptr<Window> window;
 const String getApplicationName()override{return "Grand Studio C5";}
 const String getApplicationVersion()override{return JUCE_APPLICATION_VERSION_STRING;}
 void initialise(const String& args)override{
  if(args.contains("--slot-qa")){
   // Run twice in a dedicated test directory, never touching user banks.
   Slots s(File::getCurrentWorkingDirectory().getChildFile("build/SlotRestart"));
   Controls c;c.preset(2);c.room(5);c.velocity.set(shape(4),4);c.key[0][45]=-2.75f;
   bool ok=true;
   for(int n=0;n<32;n++){
    c.key[1][n]=float(n);auto str=Slots::named(c.json(),Slots::code(n));
    if(args.contains("write"))ok&=s.put(n,str,s.read(n));
    else ok&=s.read(n)==str;
   }
   setApplicationReturnValue(ok?0:2);quit();return;
  }
  device=std::make_unique<Device>();
  if(args.contains("--bench"))bench=std::make_unique<Bench>(*device);
  else {
   auto dir=c5Folder();
   bool testing=args.contains("--p3-qa-");
   if(testing){
    dir=(args.contains("--isolated-desktop") ? File::getSpecialLocation(File::tempDirectory).getChildFile("GrandStudioC5-DesktopAcceptance") : File::getCurrentWorkingDirectory()).getChildFile("LiveQA");dir.createDirectory();
    if(args.contains("-missing"))dir=dir.getChildFile("Missing");
    device->piano.work.slots.folder=dir.getChildFile("User");device->bench=true;
    if(args.contains("-missing")){
     dir.createDirectory();
     replaceText(dir.getChildFile("device-3.xml"),"<AUDIO api='0' name='Absent QA ASIO' rate='44100' buffer='128' midi='Absent MIDI'/>");
    }
   }
   Session(dir).load(device->piano.work);window=std::make_unique<Window>(*device,dir);
   if(testing)qa=std::make_unique<LiveCheck>(*device,*window,dir,args);
  }
 }
 void shutdown()override{qa.reset();if(device)device->close();bench.reset();window.reset();device.reset();}
};
START_JUCE_APPLICATION(Live)

