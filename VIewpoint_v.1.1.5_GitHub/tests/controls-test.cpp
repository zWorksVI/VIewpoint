#include "common.h"
#include "menu.h"
#include "settings.h"
#include <cassert>
#include <cstdio>
namespace vp {
HMODULE g_module=nullptr;
void modPath(char (&path)[MAX_PATH],const char*) { GetFullPathNameA("obj\\controls-test.ini",MAX_PATH,path,nullptr); }
namespace menu {
bool open=false;
bool isOpen(){return open;}
void toggle(){open=!open;}
int last=0;
void key(DWORD k,bool){last=int(k);}
}
}
unsigned state=0;
int activeOwner=0;
int fakeOwner(char*,int){return activeOwner;}
BOOL fakeRead(void* pad){std::memcpy(pad,&state,2); return TRUE;}
bool canHold=true; unsigned blocked=0;
BOOL fakeHold(HMODULE,const char*,unsigned){return canHold;}
void fakeBlock(unsigned b){blocked=b;}
template<class T> T testProc(HMODULE,const char* name){
 if(!std::strcmp(name,"inputOwnerTop")) return reinterpret_cast<T>(fakeOwner);
 if(!std::strcmp(name,"getPadState")) return reinterpret_cast<T>(fakeRead);
 if(!std::strcmp(name,"blockGameInput")) return reinterpret_cast<T>(fakeBlock);
 if(!std::strcmp(name,"holdGamePad")) return reinterpret_cast<T>(fakeHold);
 return nullptr;
}
void fakeNotice(const char*){}
#include "main.h"
#define showNotification fakeNotice
#define dynProc testProc
#include "controls.cpp"
int main(){
 using namespace vp::controls;
 char path[MAX_PATH];vp::modPath(path,".ini");
 auto write=[&](const char* name,const char* value){
   assert(WritePrivateProfileStringA("Controls",name,value,path));
 };
 WritePrivateProfileStringA("Controls",nullptr,nullptr,path);
 load();
 assert(binding[0]==VK_DELETE && binding[1]==VK_END);
 assert(!keyboard(VK_F5,true) && !keyboard(VK_F6,true) && !vp::menu::open);
 write("ViewKey","116");write("MenuKey","117"); // previous defaults
 write("ViewPad","132");write("MenuPad","129");load();
 assert(binding[0]==VK_DELETE && binding[1]==VK_END && binding[2]==132 && binding[3]==129);
 write("ViewKey","71");load();assert(binding[0]=='G' && binding[1]==VK_END);
 write("ViewKey","116");write("MenuKey","46");load();
 assert(binding[0]==VK_END && binding[1]==VK_DELETE);
 write("ViewKey","72");write("MenuKey","74");load();
 assert(binding[0]=='H' && binding[1]=='J');
 reset();load();
 assert(GetPrivateProfileIntA("Controls","ViewKey",0,path)==72);
 assert(GetPrivateProfileIntA("Controls","ViewKeyV2",0,path)==VK_DELETE);
 activeOwner=1;
 assert(!keyboard(VK_DELETE,true) && !keyboard(VK_END,true) && !vp::menu::open);
 activeOwner=0;
 assert(keyboard(VK_DELETE,true) && !keyboard(VK_DELETE,false));
 assert(!keyboard(VK_END,true) && vp::menu::open);
 assert(!keyboard(VK_END,false) && vp::menu::open);
 assert(!keyboard(VK_END,true) && !vp::menu::open);
 for(unsigned k:{'W'+0u,'S'+0u,unsigned(VK_LBUTTON),unsigned(VK_RBUTTON),unsigned(VK_F5),unsigned(VK_F6)})
    assert(!keyboard(k,true) && !vp::menu::open);
 puts("OK RC5 migration, Del/End, menu isolation, driving and mouse keys");
 assert(!keyboard(0x76,true));
 vp::menu::last=0; state=0x80; assert(!poll());
 state=0x84; assert(poll()); assert(!poll());
 state=0; poll(); state=0x81; poll(); assert(vp::menu::open);
 state=1; poll(); assert(vp::menu::last==0);
 canHold=false; state=0; poll(); assert(blocked==2); canHold=true; state=2; poll(); assert(vp::menu::last==VK_DOWN);
 state=0; poll(); capture(2); poll(); state=0x100; poll(); state=0x1100; poll(); state=0; poll();
 assert(binding[2]==0x1100);
 capture(3); poll(); state=0x1000; poll(); state=0; poll(); assert(binding[3]==0x81);
 capture(0); keyboard('G',true); binding[0]=0; load(); assert(keyboard('G',true));
 capture(0); keyboard(0x76,true); assert(keyboard('G',true));
 vp::menu::toggle(); state=0x1100; assert(poll()); assert(!poll());
 assert(!valid(2, 0x7) && !valid(2,0) && valid(2,0x30000));
 capture(0); keyboard(VK_ESCAPE,true); assert(slot==-1);
 puts("OK keyboard, pad, conflicts, persistence, no repeats");
}


