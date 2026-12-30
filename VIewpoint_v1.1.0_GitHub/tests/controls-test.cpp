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
BOOL fakeRead(void* pad){std::memcpy(pad,&state,2); return TRUE;}
bool canHold=true; unsigned blocked=0;
BOOL fakeHold(HMODULE,const char*,unsigned){return canHold;}
void fakeBlock(unsigned b){blocked=b;}
template<class T> T testProc(HMODULE,const char* name){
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
 reset(); load();
 assert(keyboard(VK_F5,true) && !keyboard(VK_F5,false));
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


