#include "skeleton.h"
#include <cstdlib>
// These paths must never reach live game functions in offline tests.
namespace TestPed {
Vector3 GET_PED_BONE_COORDS(Ped,int,Vector3){std::abort();}
int GET_PED_BONE_INDEX(Ped,int){std::abort();}
bool IS_PED_RAGDOLL(Ped){std::abort();}
}
namespace TestEntity { Vector3 GET_ENTITY_FORWARD_VECTOR(Ped){std::abort();} }
#define PED TestPed
#define ENTITY TestEntity
#include "skeleton.cpp"
#include <cassert>
namespace vp {
std::uintptr_t g_base=0;
namespace look { bool held=false; bool aimHeld(){return held;} }
}
int main(){
    using namespace vp::skel;
    // 1 chest, 2 head, 3 upper arm, 4 forearm, 5 hand, 6 finger, 7 hair,
    // 8 weapon, 9 attached accessory. Simulate all bones close to the head.
    const std::int16_t tab[]={-1,0,1,1,3,4,5,2}, ex[]={5,8};
    const int joints[]={5,-1,4,-1,3,-1};
    for(int i=2;i<10;i++)g_mask[i]=1;
    excludeArms(g_mask,-1,10,tab,true,ex,joints);
    excludeArms(g_mask,8,kMaxBones+1,tab,true,ex,joints);
    assert(g_mask[3]==1);
    excludeArms(g_mask,8,10,tab,true,ex,joints);
    for(int i=0;i<10;i++)assert(g_mask[i]==(i==2 || i==7));
    alignas(16) unsigned char skeleton[512]={};
    alignas(16) Bone buf[21]={};
    for(auto& bone:buf) for(int i=0;i<3;i++)bone.s[i]=1;
    Bone* obj=buf+11;
    obj[1].t[2]=1.25f; obj[2].t[2]=1.7f; obj[4].t[2]=1.35f; obj[5].t[2]=1.6f;
    g_skel=reinterpret_cast<uintptr_t>(skeleton);
    g_head=2;g_sink=1;g_prim=8;g_total=10;g_pmOff=0x40;maskData=g_skel;
    arms[0]=5;arms[2]=4;arms[4]=3;obj[3].t[2]=1.45f;g_extras=true;
    auto put=[&](int off,auto v){std::memcpy(skeleton+off,&v,sizeof v);};
    put(0,reinterpret_cast<uintptr_t>(buf));put(0x18,maskData);put(0x40,maskData);
    put(0x1d0,8);put(0x1d4,10);put(0x1d8,10);
    g_orig=[](uint64_t,uint64_t,uint64_t,uint64_t)->uint64_t{return 17;};
    auto frame=[](){assert(detour(g_skel,0,0,0)==17);};
    LoweringGuard test;
    Head hand; hand.valid=1;hand.local.z=1.7f;hand.arm[0].z=1.6f;
    assert(!test.keep(false,true,false,1,hand)); // idle pistol
    assert(test.keep(false,true,true,2,hand)); // reloading
    assert(test.keep(false,true,false,3,hand));
    assert(test.keep(false,true,false,3.4,hand)); // still raised
    hand.arm[0].z=1.05f;
    assert(!test.keep(false,true,false,3.41,hand));
    assert(test.keep(true,true,false,4,hand));
    assert(test.keep(false,true,false,4.1,hand));
    assert(test.keep(false,true,false,4.25,hand)); // avoid early pistol snap
    assert(test.keep(true,true,false,4.26,hand)); // re-aim cancels release
    hand.valid=0;
    assert(test.keep(false,true,false,5,hand));
    assert(!test.keep(false,true,false,5.71,hand)); // missing joint
    assert(test.keep(false,false,true,6,hand));
    assert(test.keep(true,false,false,7,hand)); // held aim through reload
    assert(!test.keep(false,false,false,8,hand));
    // Drive-by must preserve the pose even without on-foot aim buttons.
    hideFor(400,false,true,2);frame();
    assert(head().protectedPose && fullSize(obj[2]) && fullSize(buf[2]));
    assert(head().valid==21 && head().arm[4].z==1.45f && fullSize(obj[3]));
    // The full-size head stays intact while the reload signal remains set.
    probeCount=1;probes[0]=7;obj[7].t[2]=1.74f;obj[7].t[1]=.13f;
    for(int i=0;i<120;i++) {
        vp::look::held=(i%8)<3;
        hideFor(0,true,false,2,true,true);frame();
        assert(head().samples==1 && head().surface[0].y==.13f);
        assert(fullSize(obj[2]) && fullSize(buf[2]) && fullSize(obj[7]));
    }
    vp::look::held=false;
    hideFor(400,true,false,2,true,false);frame();
    assert(head().protectedPose && fullSize(obj[2]));
    lowering.start=vp::nowSec()-.35;guard.until=0;
    frame();assert(head().protectedPose && fullSize(obj[2]));
    // End the same reload with the pistol still equipped. No toggle or
    // weapon change should be needed to hide both head and face again.
    Bone saved[21];std::memcpy(saved,buf,sizeof buf);
    obj[5].t[2]=1.05f;frame();
    assert(!head().protectedPose && obj[2].s[0]==.01f && obj[7].s[0]==.01f);
    assert(fullSize(obj[5]) && fullSize(obj[8]));
    std::memcpy(buf,saved,sizeof buf);
    hideFor(400,true,true,2);frame();
    assert(head().protectedPose && head().valid==5 && fullSize(obj[2]));
    hideFor(400,true,false,2);frame();
    assert(head().protectedPose && fullSize(obj[2]) && fullSize(buf[2]));
    guard.until=vp::nowSec()-.01;
    vp::look::held=true;frame();assert(fullSize(obj[2]));
    vp::look::held=false;frame();assert(fullSize(obj[2]));
    guard.until=vp::nowSec()-.01;
    put(0x18,uintptr_t(0));frame();assert(fullSize(obj[2]));
    put(0x18,maskData);hideFor(400,true,false,2,true,false);frame();
    assert(!head().protectedPose);
    assert(obj[2].s[0]==.01f && buf[2].s[0]==.01f && obj[2].t[2]==1.25f);
    for(int i:{3,4,5,6,8,9})assert(fullSize(obj[i]) && fullSize(buf[i]));
    puts("OK reload, lowering, lost wrist, skeleton layout, aim, release, re-aim, arm, finger and weapon protection");
}

extern "C" {
MH_STATUS WINAPI MH_Initialize(){std::abort();}
MH_STATUS WINAPI MH_Uninitialize(){std::abort();}
MH_STATUS WINAPI MH_CreateHook(LPVOID,LPVOID,LPVOID*){std::abort();}
MH_STATUS WINAPI MH_EnableHook(LPVOID){std::abort();}
MH_STATUS WINAPI MH_DisableHook(LPVOID){std::abort();}
}
