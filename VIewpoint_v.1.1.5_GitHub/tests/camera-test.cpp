#include "camera.cpp"
#include <cassert>
namespace vp {
std::uintptr_t g_base=0;
namespace skel{ bool rig=false; Head pose; Matrix id{{{1,0,0},{0,1,0},{0,0,1}}, {}}; Head head(){pose.t=nowSec();return pose;} bool readMatrix(std::uintptr_t,Matrix& out){out=id;return rig;} }
namespace look{ bool aimHeld(){return false;} long dx=0;float stick=0;void takeMouse(long& x,long&){x=dx;dx=0;} void pad(float& x,float&){x=stick;} long mouseEvents(){return 0;} }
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

 vp::skel::ReleaseGuard guard;
 assert(!guard.protect(false,0,2));
 assert(guard.protect(true,1,2) && guard.protect(false,1.05,2));
 assert(guard.protect(false,1.051,2) && !guard.protect(false,1.0521,2));
 assert(guard.protect(true,2,2) && guard.protect(false,2.1,2));
 assert(guard.protect(true,2.101,2) && guard.protect(false,2.109,2));
 assert(!guard.protect(false,2.112,2));
 auto& pose=vp::skel::pose;
 auto& body=vp::skel::id;
 pose.valid=1; pose.arm[0]={0,.2f,0};
 assert(armLimit(pose,body,{},body.b,true,65,.008f,.15f)==.008f);
 assert(std::abs(armLimit(pose,body,{},body.b,false,65,.008f,.15f)-.085f)<.0001f);
 pose.arm[0]={1,.1f,0};
 assert(armLimit(pose,body,{},body.b,false,65,.008f,.15f)==.15f);
 pose.valid=5; pose.arm[2]={-1,.1f,0};
 assert(armLimit(pose,body,{},body.b,false,65,.008f,.15f)<.15f);
 vp::skel::rig=true;
 pose.local={0,0,1.7f};
 for(int hz:{30,60,144}){
   pose.samples=0;
   drop(); Params q;
   q.apply=q.foot=q.resumeFoot=q.adaptive=true;
   q.converge=q.hair=false; q.fwd=.04f;q.up=0;q.aimNear=.15f;
   float m[24]={};
   auto frame=[&]{
     m[0]=m[5]=m[10]=1;m[13]=-3;m[14]=1.7f;m[20]=65;m[21]=.1f;
     q.stamp=GetTickCount();set(q);s.t=vp::nowSec()-1./hz;
     onViewport(reinterpret_cast<uintptr_t>(m));
   };
   frame();assert(m[21]==.008f && std::abs(m[13]-.04f)<.0001f);
   q.moveSpeed=5;frame();assert(m[13]>.04f && m[13]<.16f);
   for(int i=1;i<hz;i++)frame();
   assert(std::abs(m[13]-.16f)<.0001f);
   q.aiming=q.longGun=true;pose.valid=1;pose.arm[0]={0,.3f,1.7f};
   frame();assert(m[21]==.008f);
   pose.arm[0].y=1;frame();assert(m[21]>.008f && m[21]<.15f);
   pose.arm[0].y=.3f;frame();assert(m[21]==.008f);
   // Stock close to the eye. Moving the head into view must immediately
   // restore a safe face cut, including on the release frame.
   q.moveSpeed=0; q.aimNear=.08f; q.pistol=q.protect=true; q.longGun=false;
   pose.arm[0].y=.1f;pose.samples=1;pose.surface[0]={0,.16f,1.7f};
   for (int j=0;j<hz;j++) {
      q.aiming=j%2==0;frame();
      assert(m[21]>=.1879f-m[13] && m[21]<=.15f);
   }
   assert(m[21]>.147f && m[21]<.15f);
   pose.surface[0].x=.6f;frame();assert(m[21]>.134f && m[21]<.136f);
   q.aiming=false;q.reload=true;frame();assert(st.reload && m[21]>.134f);
   q.protect=q.reload=false;pose.protectedPose=true;frame();assert(m[21]>.134f);
   pose.protectedPose=false;frame();assert(!st.faceVisible && m[21]==.008f);
   q.pistol=q.protect=false;q.aiming=true;q.aimNear=.15f;
   q.adaptive=false;frame();assert(m[21]==.15f);
   q.aiming=q.foot=false;q.car=q.adaptive=true;drop();frame();assert(m[21]==q.nearClip);
 }
 assert(useFgMode(0,true,true) && !useFgMode(0,false,true) && !useFgMode(0,true,false));
 assert(useFgMode(1,false,false) && !useFgMode(2,true,true));
 vp::skel::rig=false;
 for(int hz:{30,60,144}){
   drop(); Params a;
   a.buttons=a.apply=a.foot=a.aiming=a.resumeFoot=a.converge=true;
   a.hair=false;a.fallbackHead={0,0,1.7f};a.fwd=.04f;a.side=.06f;a.up=.05f;
   a.fov=56;a.aimNear=.13f;
   float m[24]={};
   auto render=[&](bool restore=true) {
     if(restore){
         std::memset(m,0,sizeof m);
         m[0]=m[5]=m[10]=1;m[13]=-3;m[14]=1.7f;m[20]=70;m[21]=.1f;
     }
     a.stamp=GetTickCount();set(a);s.t=vp::nowSec()-1./hz;
     onViewport(reinterpret_cast<uintptr_t>(m));
   };
   for(int i=0;i<2*hz;++i) {
      int tick=i*25/hz;
      a.raySample=tick+1;
      a.zero=tick%6==1 ? 300.f : tick%6==3 ? 0.f : 7.f;
      render();
      assert(std::fabs(m[4]/m[5]+.06f/3.96f)<.00001f);
   }
   const auto before=st.repeated;
   render(false);assert(st.repeated==before+1 && std::fabs(st.forward.x)<.00001f);
   a.zero=30;a.raySample++;render();render(false);assert(st.usedRange==7);
   a.raySample++;render();assert(st.usedRange==30);
   for(int i=0;i<hz/2;i++)render();
   assert(std::fabs(m[4]/m[5]+.06f/26.96f)<.00001f);
   a.zero=0;a.raySample++;for(int i=0;i<hz/4;i++)render();
   assert(st.usedRange==25);
   a.aiming=false;render();assert(m[4]==0 && st.usedRange==0);
   a.aiming=true;a.zero=1;a.raySample++;render();assert(m[4]==0 && m[5]==1);
   // Isolate global camera tests to 16 bytes owned by this process.
   alignas(16) std::uint8_t raw[16]{};vp::pack({32,2,4},raw);
   vp::g_base=reinterpret_cast<uintptr_t>(raw)-kGlobalPos;
   a.hair=true;a.fgCompat=false;render();assert(g_globalSet);
   const vp::V3 shifted=vp::unpack(raw);
   assert(vp::len(shifted-vp::V3{32,2,4})>1.f);
   for (int mode:{1,0,2,0}) {
       a.fgCompat=useFgMode(float(mode),true,true);render();
       assert(st.fgCompat==(mode!=2) && g_globalSet);
       assert(vp::len(vp::unpack(raw)-shifted)<.0001f);
   }
   vp::pack({-5,3,7},raw);render();
   assert(vp::len(vp::unpack(raw)-vp::V3{-5,3,7}-(s.lastEye-s.lastOrig))<.0001f);
   a.hair=false;render();assert(!g_globalSet);
   assert(vp::len(vp::unpack(raw)-vp::V3{-5,3,7})<.0001f);
   a.hair=true;
   a.car=true;a.foot=false;a.aiming=false;render();
   assert(!st.fgCompat && g_globalSet);drop();vp::g_base=0;
 }
 {
   DriveByGate g;
   assert(g.update(true,false,true,false,0xffffff80u));
   assert(g.update(true,false,false,false,111));
   assert(!g.update(true,false,false,false,112));
   assert(g.update(true,false,false,true,150));
   assert(!g.update(false,true,true,true,151));
   assert(!g.update(true,false,false,false,152));
 }
 vp::skel::rig=true;vp::skel::pose={};vp::skel::pose.local={0,0,1.7f};
 for(int hz:{30,60,144}) for(float yaw:{.34f,2.8f}){
   drop(); Params car;car.car=car.apply=car.resumeFoot=true;
   car.hair=false;car.fwd=.09f;car.up=-.02f;car.side=0;car.aimNear=.13f;
   DriveByGate gate;
   auto renderCar=[&](float gameYaw) {
       float m[24]={}; auto b=vp::basisOf({gameYaw,0,0});
       std::memcpy(m,&b.r,12);std::memcpy(m+4,&b.f,12);std::memcpy(m+8,&b.u,12);
       m[13]=-3;m[14]=1.7f;m[20]=68;m[21]=.1f;
       car.stamp=GetTickCount();set(car);s.t=vp::nowSec()-1./hz;
       onViewport(reinterpret_cast<uintptr_t>(m));return std::atan2(m[5],m[4]);
   };
   renderCar(1.570796f);auto prev=st.driveEntries;
   for(int i=0;i<2*hz;++i) {
       bool pulse=(i*10/hz)%2==0;
       car.carAim=gate.update(true,pulse,false,false,100+DWORD(i*1000/hz));
       car.driveGap=car.carAim&&!pulse;
       vp::look::dx=pulse?100:0;vp::look::stick=pulse?.7f:0;
       float angle=renderCar(pulse?yaw:1.55f);
       const auto dir=vp::basisOf({angle,0,0}).f;
       assert(vp::dot(s.lastEye-pose.local,dir)>=.1849f && st.nearUsed==car.closeNear);
       if(i>hz/4) assert(std::fabs(angle-yaw)<.0001f);
   }
   assert(st.driveEntries==prev+1);vp::look::stick=0;
   vp::look::dx=10;
   float gapYaw=renderCar(1.55f);assert(std::fabs(gapYaw-yaw+.022f)<.0001f);
   car.carAim=gate.update(true,false,false,false,2450);car.driveGap=false;
   assert(!car.carAim && std::fabs(renderCar(1.55f)-gapYaw)<.0002f);
   vp::look::dx=10;assert(renderCar(1.55f)<gapYaw);
 }
 // Packed positions on a moving, banked vehicle, leaning in either direction.
 for(int hz:{30,60,144}) for(float sign:{-1.f,1.f}) {
   drop(); Params car;car.apply=car.car=car.resumeFoot=true;
   car.hair=false;car.fwd=sign<0?.09f:.16f;car.side=.035f;car.up=-.02f;car.aimNear=.13f;
   pose={};pose.local={0,0,1.7f};
   body.b=vp::basisOf({.6f,.06f,-.1f});
   const auto dir=vp::basisOf({.6f+sign*1.57f,.23f,0});
   auto world=[&](vp::V3 v){return body.pos+body.b.r*v.x+body.b.f*v.y+body.b.u*v.z;};
   for(int i=0;i<3*hz;++i) {
       body.pos={-342.f+i*10.f/hz,512.f,6};
       car.carAim=i>0 && i<2*hz;
       pose.local.x=(i>hz/2 && i<hz)?-.12f*sign:0;
       pose.samples=car.carAim?1:0;
       pose.surface[0]=pose.local+vp::V3{-.19f*sign,0,0};
       float m[24]={};
       std::memcpy(m,&dir.r,12);std::memcpy(m+4,&dir.f,12);std::memcpy(m+8,&dir.u,12);
       auto raw=reinterpret_cast<unsigned char*>(m+12);
       vp::pack(world({0,-3,1.7f}),raw);m[20]=68;m[21]=.1f;
       car.stamp=GetTickCount();set(car);s.t=vp::nowSec()-1./hz;
       onViewport(reinterpret_cast<uintptr_t>(m));
       const auto eye=vp::unpack(raw), seat=world({car.side,car.fwd,1.7f+car.up});
       const vp::V3 axis{m[4],m[5],m[6]};
       if (car.carAim) {
           assert(vp::dot(eye-world(pose.local),axis)>=.1848f);
           assert(vp::dot(eye-world(pose.surface[0]),axis)>=.0298f);
           assert(vp::len(vp::cross(eye-seat,axis))<.0003f);
           assert(m[21]==car.closeNear);
       } else if (!i || i==3*hz-1) {
           assert(vp::len(eye-seat)<.0003f && m[21]==car.nearClip);
       }
   }
 }
 drop();
 const vp::Basis identity{{1,0,0},{0,1,0},{0,0,1}};
 auto fallback=driveByEye({0,.1f,0},{},pose,nullptr,identity,identity.r,true,.016f);
 assert(std::fabs(fallback.x-.185f)<.0001f && fallback.y==.1f);
 drop();
 assert(driveByEye({.3f,0,0},{},pose,nullptr,identity,identity.r,true,.016f).x==.3f);
 // Simulate a forearm or upper arm passing through the left window
 // camera. Reference against the identical seat and view with a clear arm.
 body={identity,{}};
 for(int hz:{30,60,144}) for(int profile:{0,1}) for(float yaw:{3.14159265f,3.8f,0.f,1.57079633f}) {
   drop();pose={};pose.local={0,0,1.7f};
   Params car;car.apply=car.car=car.carAim=car.resumeFoot=true;
   car.hair=false;car.fwd=profile?.16f:.09f;car.up=profile?-.02f:.06f;
   car.fov=profile?82.f:68.f;car.side=profile?.03f:0;
   const auto dir=vp::basisOf({yaw,profile?.2f:0.f,0});
   auto draw=[&](){
       float m[24]={};
       std::memcpy(m,&dir.r,12);std::memcpy(m+4,&dir.f,12);std::memcpy(m+8,&dir.u,12);
       m[13]=-3;m[14]=1.7f;m[20]=68;m[21]=.1f;
       car.stamp=GetTickCount();set(car);s.t=vp::nowSec()-1./hz;
       onViewport(reinterpret_cast<uintptr_t>(m));
       assert(vp::len(vp::V3{m[4],m[5],m[6]}-dir.f)<.0001f);
       assert(m[21]==car.closeNear && m[20]==car.fov);
       return s.lastEye;
   };
   const auto base=draw();
   for(int first:{0,1,2,3}) {
       const auto centre=base-dir.u*.025f;
       pose.arm[first]=centre+dir.f*.15f;
       pose.arm[first+2]=centre-dir.f*.15f;
       pose.valid=1u<<first;
       assert(vp::len(draw()-base)<.0001f);
       pose.valid|=1u<<(first+2);
       const auto lifted=draw();
       float expected=yaw>3.f ? (first>=2?.080f:.067f) : 0;
       assert(vp::len(lifted-base-dir.u*expected)<.0003f);
       assert(std::fabs(vp::dot(lifted-base,dir.f))<.0001f);
       for(int i=0;i<10;i++) assert(vp::len(draw()-lifted)<.0001f);
       pose.valid=0;
       float last=vp::len(lifted-base);
       for(int i=0;i<hz;i++){
           float d=vp::len(draw()-base);
           assert(d<=last+.0001f);
           last=d;
       }
       assert(last<.0001f);
   }
 }
 drop();pose={};pose.valid=1;
 pose.arm[0]={0,0,.06f};
 assert(driveArmLift(pose,body,{},identity.f,identity.u,.008f)==.12f);
 pose.valid=5;pose.arm[0]={0,-.4f,0};pose.arm[2]={0,.4f,0};
 assert(driveArmLift(pose,body,{},identity.f,identity.u,.008f)==0);
 puts("OK drive-by: arm clearance, left and rear-left, both arms, clear view, return, seat profiles");
 puts("OK drive-by: moving seat, face probes, lean, packed eye, aim axis, return, fallback");
 puts("OK drive-by: left/right, trigger gaps, conflicting mouse/pad, handoff, exit, timer wrap");
 puts("OK alternating misses, changed target, duplicate pass, FG auto/on/off hair alignment, global camera restore");
 puts("OK close pistol and projected face during ADS and release");
 puts("OK release guard, arms, sprint smoothing, near clip, car exclusion");
 puts("OK 30/60/144 Hz: FOV, eye, rapid aim, native handoff");
}
