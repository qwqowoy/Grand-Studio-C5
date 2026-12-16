#pragma once
inline File c5Folder(){return File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("Grand Studio C5");}
struct Slots{
 File folder;
 explicit Slots(File f=c5Folder().getChildFile("User")):folder(f){}
 static String code(int n){return String::charToString(juce_wchar('A'+n/8))+String(n%8+1).paddedLeft('0',2);}
 File file(int n)const{return folder.getChildFile(code(n)+".json");}
 String read(int n)const{return file(n).loadFileAsString();}
 static String title(String data){return JSON::parse(data)["name"].toString();}
 static String named(String data,String name){
  Controls tmp;if(!tmp.restore(data))return {};
  auto state=tmp.state();state.getDynamicObject()->setProperty("name",name.trim().substring(0,64));
  return JSON::toString(state,true,16);
 }
 bool put(int n,String data,String expected){
  if(!isPositiveAndBelow(n,32)||folder.createDirectory().failed())return false;
  InterProcessLock guard("GrandStudioC5Slots");
  if(!guard.enter(500))return false;
  bool ok=false;
  if(read(n)==expected){
   if(data.isEmpty())ok=file(n).deleteFile();
   else{
    Controls tmp;TemporaryFile safe(file(n));
    ok=tmp.restore(data)&&safe.getFile().replaceWithText(data)&&safe.overwriteTargetFileWithTemporary();
   }
  }
  guard.exit();return ok;
 }
};
