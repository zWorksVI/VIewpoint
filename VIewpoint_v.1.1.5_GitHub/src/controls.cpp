#include "controls.h"
#include "settings.h"
#include "menu.h"
#include "main.h"

namespace vp::controls {
namespace {
// F5 toggles forced on-foot controls in Tequila and VODKA Continued.
// Tequila also uses F6 for mouse capture. Do not bind these on upgrade.
constexpr unsigned defaults[] = {VK_DELETE,VK_END,0x84,0x81};
const char* names[] = {"ViewKeyV2","MenuKeyV2","ViewPad","MenuPad"};
const char* legacyNames[] = {"ViewKey","MenuKey"};
unsigned binding[4] = {defaults[0],defaults[1],defaults[2],defaults[3]};
int slot = -1;
bool padUI = false, armed = false;
unsigned pending = 0, previous = 0, suppress = 0;
DWORD start = 0;
bool valid(int i, unsigned v) {
    if (i < 2) return v >= 8 && v < 255 && v != 0x76 && v != VK_NUMPAD0 &&
        v != VK_ESCAPE && v != VK_BACK && v != VK_RETURN && (v == VK_END || !(v >= VK_PRIOR && v <= VK_DOWN))
        && !(v >= 0xc3 && v <= 0xda);
    return v && !(v & ~0x3f3ffu) && !(v & (v-1) & ((v & (v-1))-1));
}
void save() {
    char path[MAX_PATH], buf[20];
    modPath(path,".ini");
    for(int i=0;i<4;i++) {
        std::snprintf(buf,sizeof buf,"%u",binding[i]);
        WritePrivateProfileStringA("Controls",names[i],buf,path);
    }
}
void assign(unsigned v) {
    unsigned other = binding[slot ^ 1];
    if (!valid(slot,v) || (slot<2 ? other==v : ((other&v)==v || (other&v)==other))) {
        showNotification("VIewpoint: reserved / conflict");
    } else {
        if (slot<2 && (v==VK_F5 || v==VK_F6))
            showNotification("VIewpoint: also remap this key in your runner");
        binding[slot]=v; save();
    }
    slot=-1;
}
}
void load() {
    char path[MAX_PATH];
    modPath(path,".ini");
    // New bindings take precedence. Retain unrelated custom keys, including
    // when an old custom key happens to be the other action's new default.
    for(int i=0;i<2;i++) {
        unsigned v=GetPrivateProfileIntA("Controls",names[i],0,path);
        if (!v) {
            v=GetPrivateProfileIntA("Controls",legacyNames[i],0,path);
            if (v==VK_F5 || v==VK_F6) v=0;
        }
        binding[i]=valid(i,v) ? v : 0;
    }
    if (binding[0]==binding[1]) binding[0]=binding[1]=0;
    for(int i=0;i<2;i++) if (!binding[i])
        binding[i]=binding[i^1]==defaults[i] ? defaults[i^1] : defaults[i];
    for(int i=2;i<4;i++) {
        unsigned v=GetPrivateProfileIntA("Controls",names[i],defaults[i],path);
        binding[i]=valid(i,v)?v:defaults[i];
    }
    unsigned common=binding[2]&binding[3];
    if(common==binding[2] || common==binding[3]) {binding[2]=defaults[2];binding[3]=defaults[3];}
}
void reset(){ for(int i=0;i<4;i++) binding[i]=defaults[i]; save(); }
void capture(int i){ slot=i; pending=0; armed=false; start=GetTickCount(); }
bool usingPad(){ return padUI; }
const char* label(int i){
    if(i==slot) return "...";
    static char buf[64];
    unsigned v=binding[i];
    if(i<2) {
        if(v==VK_DELETE || v==VK_END) {
            const bool de=(GetUserDefaultUILanguage()&0x3ff)==7;
            return v==VK_DELETE ? (de?"Entf":"Del") : (de?"Ende":"End");
        }
        if(v>=VK_F1 && v<=VK_F24) std::snprintf(buf,sizeof buf,"F%u",v-VK_F1+1);
        else if((v>='A'&&v<='Z')||(v>='0'&&v<='9')) std::snprintf(buf,sizeof buf,"%c",int(v));
        else std::snprintf(buf,sizeof buf,"VK %02X",v);
    } else {
        const char* text[]={"Up","Down","Left","Right","Start","View","LS","RS","LB","RB","","","A","B","X","Y","LT","RT"};
        buf[0]=0;
        for(int j=17;j>=0;j--) if(v&(1u<<j)){ if(buf[0]) std::strcat(buf," + "); std::strcat(buf,text[j]); }
    }
    return buf;
}
bool keyboard(DWORD key,bool first){
    if(key>=0xc3 && key<=0xda) return false;
    padUI=false;
    if(slot>=0){
        if(first && (key==VK_ESCAPE || key==VK_BACK)) slot=-1;
        else if(first && slot<2) assign(key);
        return false;
    }
    // End is also a favourite key inside ViceMenu. Respect the current
    // ViceHook UI owner without blocking any game controls ourselves.
    if (!menu::isOpen() && (key==binding[0] || key==binding[1])) {
        static auto owner=dynProc<int(*)(char*,int)>(GetModuleHandleW(L"ViceHook.dll"),"inputOwnerTop");
        char name[104]{};
        if(owner && owner(name,sizeof name)>0) return false;
    }
    if(key==binding[1]) { if(first) menu::toggle(); return false; }
    if(key==binding[0]) return first;
    menu::key(key,first);
    return false;
}
bool poll(){
    struct Pad { WORD buttons; BYTE lt,rt; SHORT lx,ly,rx,ry; } pad{};
    static auto vh=GetModuleHandleW(L"ViceHook.dll");
    static auto read=dynProc<BOOL(*)(Pad*)>(vh,"getPadState");
    static auto hold=dynProc<BOOL(*)(HMODULE,const char*,unsigned)>(vh,"holdGamePad");
    static auto block=dynProc<void(*)(unsigned)>(vh,"blockGameInput");
    static unsigned direction=0;
    const DWORD now=GetTickCount();
    if(slot>=0 && (now-start>10000 || !menu::isOpen())) slot=-1;
    if(!menu::isOpen() || slot>=0 || suppress) direction=0;
    if(!read || !read(&pad)){ direction=previous=suppress=pending=0; return false; }
    unsigned v=(pad.buttons&0xf3ffu)|(pad.lt>30?0x10000u:0)|(pad.rt>30?0x20000u:0);
    unsigned old=previous, press=v&~old;
    previous=v;
    if(press) padUI=true;
    suppress &= v;
    unsigned mask=suppress;
    if(menu::isOpen()) mask|=slot>=0?0x3f3ffu:0x330fu;
    for(int i=2;i<4;i++){
        unsigned b=binding[i];
        if(!(b&(b-1)) || (v&b)==b) mask|=b;
        else if(v&b) mask|=b&~v;
    }
    const bool blocked = hold && mask && hold(g_module,"VIewpoint",mask);
    if(!blocked && block && menu::isOpen()) block(2);
    if(slot>=0){
        if(!armed) { armed=v==0; return false; }
        if(slot<2){ if(press&0x2000) slot=-1; return false; }
        pending|=v;
        if(!v && pending) assign(pending);
        return false;
    }
    // Releasing one chord button must not turn its other button into a menu press.
    if(suppress) return false;
    for(int i=3;i>=2;i--){
        unsigned b=binding[i];
        if((v&b)!=b || (old&b)==b) continue;
        if(menu::isOpen() && !(b&(b-1)) && (b&0x330f)) continue;
        direction=0;
        suppress=b;
        if(i==3) menu::toggle();
        return i==2;
    }
    if(!menu::isOpen()) return false;
    static DWORD repeat=0;
    direction &= v;
    if(press&15) { direction=press&15; repeat=now+380; }
    else if(direction && static_cast<int>(now-repeat)>=0) { press|=direction; repeat=now+95; }
    const int keys[]={VK_UP,VK_DOWN,VK_LEFT,VK_RIGHT,0,0,0,0,VK_PRIOR,VK_NEXT,0,0,VK_RETURN,VK_BACK};
    for(int j=0;j<14;j++) if(keys[j] && (press&(1u<<j))) menu::key(keys[j],true);
    return false;
}
}
