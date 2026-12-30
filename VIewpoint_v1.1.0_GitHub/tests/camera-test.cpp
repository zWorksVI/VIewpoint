#include "camera.cpp"
#include <cassert>
namespace vp {
std::uintptr_t g_base=0;
namespace skel{ Head head(){return {};} bool readMatrix(std::uintptr_t,Matrix&){return false;} }
namespace look{ bool aimHeld(){return false;} void takeMouse(long&,long&){} void pad(float&,float&){} long mouseEvents(){return 0;} }
}
int main(){
 using namespace vp::camera;
 Params p;
 p.buttons=p.apply=p.sight=p.resumeFoot=true;
 p.converge=false;p.hair=false;p.fallbackHead={0,0,1.7f};p.fwd=.04f;p.side=0;p.up=0;
 p.zoom=42;p.fov=65;p.aimOffset={.02f,.06f,.04f};p.aimNear=.15f;
 for(int hz:{30,60,144}){
 drop();
 float last=65;
 for(int i=0;i<2*hz;i++){
 float m[24]={};m[0]=m[5]=m[10]=1;m[13]=-3;m[14]=1.7f;m[20]=70;
 p.aiming=i<hz/2 || (i>=hz && i%4<2);
 p.nativeReady=p.aiming && i>=2; if(p.nativeReady){m[13]=.04f;m[21]=.05f;}
 p.stamp=GetTickCount();set(p);s.t=vp::nowSec()-1./hz;
 onViewport(reinterpret_cast<uintptr_t>(m));
 assert(s.live && s.engage==1 && m[13]>=.039f && m[13]<.101f);
 if(i<hz/2)assert(m[20]<=last+.001f && m[21]>=.049f);
 if(i==hz/2-1)assert(m[20]==42 && m[13]>.099f);
 if(i==hz-1)assert(m[20]==65);
 last=m[20];
 }
 p.apply=false;set(p);float n[24]={};onViewport(reinterpret_cast<uintptr_t>(n));assert(!s.live);p.apply=true;
 }
 p.blendMs=0;p.aiming=p.nativeReady=true;p.zoom=0;p.aimOffset={};
 for(int mode=0;mode<3;mode++){
    p.sight=mode!=2;
    float m[24]={};m[0]=m[5]=m[10]=1;m[13]=mode==1?-3:.12f;m[14]=1.7f;m[20]=55;m[21]=.035f;
    p.stamp=GetTickCount();set(p);onViewport(reinterpret_cast<uintptr_t>(m));
    if(mode==0)assert(m[20]==55 && std::abs(m[13]-.12f)<.001f);
    else assert(m[20]==65 && std::abs(m[13]-.04f)<.001f);
 }
 puts("OK 30/60/144 Hz: FOV, eye, rapid aim, native handoff");
}
