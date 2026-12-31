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
bool header=false,footer=false;
const char* expectedHelp=nullptr;
void line(const char* t,float,float,float,unsigned,int){
    assert(t && *t);
    if (!std::strcmp(t,"v.1.1.5")) header=true;
    if (expectedHelp && !std::strcmp(t,expectedHelp)) footer=true;
}
#define showNotification notice
#define drawRect rectangle
#define drawText line
#include "updates.cpp"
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
 WritePrivateProfileStringA("V2","CheckUpdates",nullptr,path);
 loadSettings();assert(cfg.checkUpdates==1);
 put("CheckUpdates","0");loadSettings();assert(cfg.checkUpdates==0);
 put("CheckUpdates","1");loadSettings();assert(cfg.checkUpdates==1);
 auto general=build(3);
 assert(general.n==8 && general.items[6].id==UPDATECHECK);
 change(general,general.items[6],0,true);
 saveSettings();loadSettings();assert(cfg.checkUpdates==0);
 change(general,general.items[7],0,true);assert(cfg.checkUpdates==0);
 put("XeSSFGCompatibility","3"); put("AimMode","broken"); put("Language","1e30"); put("NativeSightFov","500");
 put("NativeSightBlendMs","-20"); put("NativeSightSide","NaN");
 put("CloseNearClip","0"); put("HeadReleaseDelayMs","-1");
 loadSettings();
 assert(cfg.fgMode==0);cfg.fgMode=2;
 assert(cfg.adaptiveClip==1 && cfg.closeNear==.003f && cfg.releaseMs==2);
 assert(cfg.aimMode==1 && cfg.lang==-1 && cfg.nativeFov==105 && cfg.nativeBlendMs==0 && cfg.nativeSide==0);
 cfg.aimMode=2;cfg.nativeFovOn=1;cfg.nativeFov=47;cfg.nativeSide=.035f;cfg.nativeBlendMs=170;
 loadSight(0x298D4E30);wcam.fov=61;saveSettings();cfg=Cfg{};loadSettings();loadSight(0x298D4E30);
 assert(cfg.fgMode==2);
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
     if(it.id==FGCOMPAT) {
         assert(tab==3 && standard(FGCOMPAT)==0);
         for(int value=0;value<=2;value++)assert(*choiceName(FGCOMPAT,value));
     }
     if(it.id==EFOV) assert(tab==1 && mode==2 && zoom);
     drawItem(it,row,0,0,.285f,.042f,true,.016f);
    }
   }
  }
 }
 // Exercise the real header and update status while the menu stays open.
 g_page=3;g_row=7;g_open=true;cfg.checkUpdates=1;
 updates::result.state=updates::State::Checking;
 expectedHelp=lang::tr(lang::UpdateChecking);
 draw({});assert(header && footer);
 updates::mailbox.set(updates::compareLocation(L"/zworksvi/viewpoint/releases/tag/v.1.1.5"));
 updates::poll(true);
 expectedHelp=lang::tr(lang::UpdateCurrent);footer=false;
 draw({});assert(footer && !updates::noticePending());
 g_open=false;g_row=0;
 puts("OK v.1.1.5 menu header and live status refresh");
 // Two different models with identical lower 32 bits.
 constexpr ModelKey first=0xABCDEF015555AAAAull, second=0xA12345675555AAAAull;
 for (auto section:{"Vehicle_ABCDEF015555AAAA","Vehicle_A12345675555AAAA"})
    WritePrivateProfileStringA(section,nullptr,nullptr,path);
 loadSight(0);g_page=2;
 cfg.vFov=80;cfg.vUp=.04f;cfg.vFwd=.11f;cfg.vSide=0;
 cfg.cockpit=1;cfg.tilt=1;cfg.mouseSens=1;cfg.recenter=1;
 auto alter=[&](Value id,int steps) {
     Page page=build(2); assert(page.n==10);
     for (int i=0;i<page.n;i++) if (page.items[i].id==id) {
         change(page,page.items[i],steps,id==NONE);return;
     }
     assert(false);
 };
 alter(VEHICLEOWN,1);assert(!ownVehicle());
 selectVehicle(first);assert(!ownVehicle());
 alter(VEHICLEOWN,1);assert(ownVehicle() && vehicleSettings().vFov==80);
 alter(VFOV,3);alter(VUP,4);alter(VFWD,-1);alter(VSIDE,2);
 alter(TILT,-2);alter(COCKPIT,1);alter(MOUSE,2);alter(RECENTER,1);
 assert(cfg.vFov==80 && cfg.vUp==.04f && cfg.cockpit==1);
 selectVehicle(second);assert(!ownVehicle() && vehicleSettings().vFov==80);
 alter(VEHICLEOWN,1);alter(VFOV,-4);saveSettings(); // no weapon
 loadSettings();selectVehicle(first);
 auto closeEnough=[](float a,float b){return std::fabs(a-b)<.0001f;};
 const auto& v=vehicleSettings();
 assert(ownVehicle() && v.vFov==86 && closeEnough(v.vUp,.08f) && closeEnough(v.vFwd,.10f) && closeEnough(v.vSide,.02f));
 assert(v.cockpit==0 && closeEnough(v.tilt,.8f) && closeEnough(v.mouseSens,1.2f) && closeEnough(v.recenter,1.2f));
 alter(VEHICLEOWN,1);selectVehicle(0);selectVehicle(first);
 assert(!ownVehicle() && vehicleSettings().vFov==80);
 alter(VEHICLEOWN,1);assert(vehicleSettings().vFov==86);
 alter(NONE,1);assert(ownVehicle() && vehicleSettings().vFov==80 && vehicleSettings().cockpit==1);
 selectVehicle(second);assert(ownVehicle() && vehicleSettings().vFov==72);
 selectVehicle(0);assert(&vehicleSettings()==&cfg && cfg.vFov==80);
 selectVehicle(first);assert(ownVehicle() && vehicleSettings().vFov==80);
 char label[96]{};
 const char* json=R"([{"key":"abcdef015555aaaa", "id":"a", "name":"Vehicle A"},{"key":"a12345675555aaaa","id":"b","name":""}])";
 assert(lookupModel(json,first,label) && !std::strcmp(label,"Vehicle A"));
 assert(lookupModel(json,second,label) && !std::strcmp(label,"b"));
 assert(!lookupModel(json,0,label) && !lookupModel("[{",first,label));
 puts("OK vehicle switching, 64-bit keys, all 8 controls, INI save, restore, reset, labels");
 puts("OK timers, 9 languages, 5 tabs, aiming modes, INI validation and per-weapon persistence");
}
