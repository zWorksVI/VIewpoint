#include "common.h"
#include "main.h"
#include "settings.cpp"
#include "lang.cpp"
#include <cassert>
namespace vp {
HMODULE g_module=nullptr;
namespace controls {
void capture(int){}
void reset(){}
const char* label(int){return "Test";}
bool usingPad(){return false;}
}
}
void notice(const char*){}
void rectangle(float,float,float,float,unsigned){}
void line(const char* t,float,float,float,unsigned,int){assert(t && *t);}
#define showNotification notice
#define drawRect rectangle
#define drawText line
#include "menu.cpp"
int main(){
 using namespace vp;
 using namespace vp::menu;
 assert(!timerLive(0,0x90000000u,400));
 assert(timerLive(50,0xfffffff0u,400));
 assert(!timerLive(50,51,400) && !timerLive(50,50,400));
 char path[MAX_PATH];
 modPath(path,".ini");
 assert(std::strstr(path,"menu-test.ini"));
 auto put=[&](const char* key,const char* val){assert(WritePrivateProfileStringA("V2",key,val,path));};
 put("AimMode","broken"); put("Language","1e30"); put("NativeSightFov","500");
 put("NativeSightBlendMs","-20"); put("NativeSightSide","NaN");
 loadSettings();
 assert(cfg.aimMode==1 && cfg.lang==-1 && cfg.nativeFov==105 && cfg.nativeBlendMs==0 && cfg.nativeSide==0);
 cfg.aimMode=2;cfg.nativeFovOn=1;cfg.nativeFov=47;cfg.nativeSide=.035f;cfg.nativeBlendMs=170;
 loadSight(0x298D4E30);wcam.fov=61;saveSettings();cfg=Cfg{};loadSettings();loadSight(0x298D4E30);
 assert(wcam.fov==61 && cfg.aimMode==2 && cfg.nativeFov==47 && cfg.nativeSide==.035f && cfg.nativeBlendMs==170);
 for(int language=0;language<9;language++){
  cfg.lang=float(language);
  for(int id=0;id<lang::Count;id++)assert(lang::tr(lang::Id(id)) && *lang::tr(lang::Id(id)));
  for(int mode=0;mode<3;mode++)for(int zoom=0;zoom<2;zoom++){
   cfg.aimMode=float(mode);cfg.nativeFovOn=float(zoom);
   for(int tab=0;tab<5;tab++){
    Page page=build(tab);
    assert(page.n<=kMaxRows && page.items[page.n-1].kind==RESET);
    if(tab==1)assert(page.n==(mode==0?2:mode==1?3:7+zoom));
    for(int row=0;row<page.n;row++){
     auto it=page.items[row];
     if(it.id==EFOV) assert(tab==1 && mode==2 && zoom);
     drawItem(it,row,0,0,.285f,.042f,true,.016f);
    }
   }
  }
 }
 puts("OK timers, 9 languages, 5 tabs, aiming modes, INI validation and per-weapon persistence");
}
