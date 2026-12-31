// Das Spiel kopiert einmal pro Bild den Rahmen der Kamera und baut daraus den Viewport
// (+0x4A24896: call +0x874E80; rcx Viewport, rdx Kopie: Matrix rechts/vorne/oben/Ort,
// +0x50 Sichtfeld, +0x54 Nahschnitt). Nur diese Kopie wird geaendert: kein Zeitversatz,
// keine Hardware-Haltepunkte, die Spielkamera bleibt fuer Animationen und Steuerung.
//
// Portiert aus vilaherba-design/gta6-vr (GPL-3.0): vivr/src/viewport.rs (Aufrufstelle, Seite
// mit Sprungcode CODE, Patch; global_cam fuer Haare) - Fundstelle urspruenglich aus larp (GPL-3).
// Cockpit-Blick = Fahrzeugkurs statt Verfolgerkamera: vivr/src/car.rs.
#include "camera.h"
#include "look.h"
#include "skeleton.h"

namespace vp::camera {
namespace {

constexpr std::uintptr_t kCallSite = 0x4A24896, kGlobalPos = 0xA02CF40 + 0x30;
constexpr size_t kPage = 0x1000, kFnSlot = 0x80, kOrigSlot = 0x88, kMarkAt = 0x90;
constexpr std::uint64_t kMark = 0x3157454956504456ull;   // "VDPVIEW1"
const std::uint8_t kCode[0x50] = {
    0x51, 0x52, 0x41, 0x50, 0x41, 0x51, 0x48, 0x83, 0xEC, 0x68, 0x0F, 0x11, 0x44, 0x24, 0x20, 0x0F,
    0x11, 0x4C, 0x24, 0x30, 0x0F, 0x11, 0x54, 0x24, 0x40, 0x0F, 0x11, 0x5C, 0x24, 0x50, 0x48, 0x8B,
    0x05, 0x5B, 0x00, 0x00, 0x00, 0x48, 0x85, 0xC0, 0x74, 0x02, 0xFF, 0xD0, 0x0F, 0x10, 0x44, 0x24,
    0x20, 0x0F, 0x10, 0x4C, 0x24, 0x30, 0x0F, 0x10, 0x54, 0x24, 0x40, 0x0F, 0x10, 0x5C, 0x24, 0x50,
    0x48, 0x83, 0xC4, 0x68, 0x41, 0x59, 0x41, 0x58, 0x5A, 0x59, 0xFF, 0x25, 0x38, 0x00, 0x00, 0x00};

std::uintptr_t g_page = 0;
Shared<Params> g_params;
Shared<Status> g_status;
volatile LONG g_busy = 0;

// Filter only the parallax correction in the current camera basis. Never
// filter the gameplay look axes (mouse, controller and weapon recoil).
struct AimCorrection {
    bool active=false, sampled=false;
    unsigned sample=0, weapon=0;
    float range=0, pending=0, lost=0;
    V3 offset{};
    V3 update(const Params& p, V3 gap, const Basis& game, float dt, Status& stats) {
        if (p.weapon!=weapon) { *this={}; weapon=p.weapon; }
        const float raw=p.zero;
        const bool valid=raw>0 && raw<=301 && std::isfinite(raw);
        if (!valid) lost+=dt; else lost=0;
        if (!sampled || p.raySample!=sample) {
            sample=p.raySample;
            sampled=true;
            stats.rawRange=valid ? raw : 0;
            // A missed cast is returned as 300 m. Confirm a discontinuity
            // with a second script sample, never with another render pass.
            if (!valid) { pending=0; stats.rayHeld++; }
            else if (range>0 && (raw>range*1.6f || raw<range*.625f) &&
                     !(pending>0 && raw>pending*.625f && raw<pending*1.6f)) {
                pending=raw;
                stats.rayHeld++;
            } else { range=raw; pending=0; }
        }
        if (lost>.15f) { range=25; pending=0; }
        stats.usedRange=range;
        const float depth=dot(gap,game.f)+range;
        V3 requested{};
        if (range>0 && depth>.2f) {
            const V3 slopes{dot(gap,game.r)/depth,0,dot(gap,game.u)/depth};
            if (finite(slopes) && dot(slopes,slopes)<.5625f) requested=slopes;
        }
        const float change=len(requested-offset);
        const float tau=change>.02f ? .022f : .042f;
        offset=active ? lerp(offset,requested,ease(dt,tau)) : requested;
        active=true;
        return norm(game.f+game.r*offset.x+game.u*offset.z);
    }
};

// Zustand zwischen zwei Bildern (nur im Haken benutzt)
struct State {
    bool live = false;
    AimCorrection correction;
    float originalFrame[24]{}, adjustedFrame[24]{};
    bool cached=false, fgLast=false;
    float fgClip=0;
    double t = 0;
    V3 sightLocal;
    V3 offsets;
    float running = 0, headTilt = 0, footFov = 0, clip = 0;
    bool footLive = false, sampling = false, poseLast = false;
    float sightFov = 0, sightNear = 0;
    float aimPhase = 0, engage = 0, carK = 0;
    bool drive=false, wasCar=false;
    Angles lastView{}, lastAimGame{}, bias{};
    float driveBlend=0, rollReturn=0;
    float driveLift=0;
    V3 driveShift; // offset in vehicle axes, separate from the saved seat
    V3 head, lastMat, vel, lastEye, lastOrig;
    float lookYaw = 0, lookPitch = 0, idle = 10;
} s;
Status st;

// Verschiebung auch auf die globale Kamera legen (Haare/Kleidung werden von dort gezeichnet)
bool g_globalSet = false;
V3 g_globalWrote, g_globalDelta;
void moveGlobal(const V3* delta) {
    std::uint8_t raw[16];
    if (!readMem(g_base + kGlobalPos, raw, sizeof raw)) return;
    V3 g = unpack(raw);
    bool changed = false;
    if (g_globalSet) {
        if (len(g - g_globalWrote) < 0.002f) { g = g - g_globalDelta; changed = true; }  // Spiel hat nicht neu geschrieben
        g_globalSet = false;
    }
    if (delta && finite(g) && len(*delta) < 15) {
        g = g + *delta;
        g_globalDelta = *delta;
        g_globalSet = true;
        changed = true;
    }
    if (changed && finite(g)) {
        pack(g, raw);
        writeMem(g_base + kGlobalPos, raw, sizeof raw);
        g_globalWrote = unpack(raw);
    }
}

bool basisOk(const Basis& b) {
    return std::fabs(dot(b.r, b.r) - 1) < 0.05f && std::fabs(dot(b.f, b.f) - 1) < 0.05f &&
           std::fabs(dot(b.r, b.f)) < 0.05f && std::fabs(dot(b.f, b.u)) < 0.05f;
}

void drop() {
    if (g_globalSet) moveGlobal(nullptr);
    s = State{};
}

// Project only joints in or near the field of view. A stock can extend
// behind the grip, so reserve more space on the trigger side for long guns.
// Dimensions below are conservative estimates in metres, not mesh bounds.
float armLimit(const skel::Head& h, const skel::Matrix& body, V3 eye,
               Basis look, bool longGun, float fov, float floor, float cut) {
    const float slope = std::tan(clampf(fov,25,105)*.008726646f);
    auto sample = [&](V3 local, float radius, float rear) {
        const V3 d = body.pos - eye + body.b.r*local.x + body.b.f*local.y + body.b.u*local.z;
        const float z = dot(d,look.f);
        if (z < -radius || z > cut+rear) return;
        const float span = std::max(0.f,z)*slope;
        if (std::fabs(dot(d,look.r)) > radius+span*2.4f ||
            std::fabs(dot(d,look.u)) > radius+span) return;
        cut = std::min(cut,std::max(floor,z-rear));
    };
    for (int i=0;i<2;i++) {
        const bool wrist = (h.valid & (1u<<i)) != 0;
        if (wrist) sample(h.arm[i],.105f, i==0 && longGun ? .31f : .115f);
        if (!(h.valid & (4u<<i))) continue;
        sample(h.arm[i+2],.085f,.09f);
        if (wrist) for (int j=1;j<5;j++)
            sample(lerp(h.arm[i],h.arm[i+2],.2f*j),.085f,.09f);
    }
    return cut;
}

// Estimate the nearest safe clipping distance from the *unfiltered* pose.
// The camera follows a smoothed head, but brows and lashes follow the real one.
float faceLimit(const skel::Head& h, const skel::Matrix& body, V3 eye,
                Basis look, float fov, float floor, bool closeFace) {
    auto relative = [&](V3 local) {
        return body.pos-eye+body.b.r*local.x+body.b.f*local.y+body.b.u*local.z;
    };
    // Pistols and reloads can tilt the eyes further forward than the
    // sampled skull extrema. Reserve a margin only while the head is intact.
    float limit=dot(relative(h.local),look.f)+(closeFace ? .175f : .135f);
    const float slope=std::tan(clampf(fov,25,105)*.008726646f);
    for(int i=0;i<h.samples;i++) {
        const V3 d=relative(h.surface[i]);
        const float z=dot(d,look.f);
        if(z<=0 || std::fabs(dot(d,look.u))>z*slope+.025f ||
           std::fabs(dot(d,look.r))>z*slope*2.4f+.025f) continue;
        limit=std::max(limit,z+(closeFace ? .028f : .018f));
    }
    return clampf(limit,floor,.25f);
}

// Estimate clearance for the eye and the first few cm of the view ray.
// Joint positions follow the current pose, never the filtered seat anchor.
// Segment radii include a small allowance for clothing and sample spacing.
float driveArmLift(const skel::Head& h, const skel::Matrix& body, V3 eye,
                   V3 axis, V3 up, float nearPlane) {
    float lift=0;
    auto sample=[&](V3 d,float radius) {
        d=d-axis*clampf(dot(d,axis),0.f,nearPlane+.02f);
        const float z=dot(d,up);
        const float d2=dot(d,d);
        const float r2=radius*radius;
        const float span2=r2-std::max(0.f,d2-z*z);
        if (span2<=0 || d2>=r2) return;
        // Feather the outer 15 mm to avoid a step as the sleeve passes.
        const float w=clampf((radius-std::sqrt(d2))/.015f,0.f,1.f);
        lift=std::max(lift,(z+std::sqrt(span2))*w);
    };
    V3 joint[6]{};
    for(int i=0;i<6;++i) {
        if (!(h.valid & (1u<<i))) continue;
        const V3 a=h.arm[i];
        joint[i]=body.pos-eye+body.b.r*a.x+body.b.f*a.y+body.b.u*a.z;
        const float radius=i>=4 ? .105f : .092f;
        sample(joint[i],radius);
        if (i<2 || !(h.valid & (1u<<(i-2)))) continue;
        // Do not bridge unrelated joints on an incomplete or changing rig.
        if (len(joint[i]-joint[i-2])>.55f) continue;
        for(int j=1;j<20;++j) sample(lerp(joint[i-2],joint[i],.05f*j),radius);
    }
    return std::min(lift,.12f);
}

// Only translate along the displayed aim ray. The stable seat can be
// behind the moving head when the player leans out of a side window.
V3 driveByEye(V3 seat, V3 head, const skel::Head& h, const skel::Matrix* body,
              Basis vehicle, V3 forward, bool active, float dt) {
    V3 shift=vehicle.r*s.driveShift.x+vehicle.f*s.driveShift.y+vehicle.u*s.driveShift.z;
    if (active) {
        const V3 axis=norm(forward);
        auto depth=[&](V3 local) {
            return dot(body->pos-seat+body->b.r*local.x+body->b.f*local.y+body->b.u*local.z,axis);
        };
        // Include the face margin even if a low-detail rig has no probes.
        float need=(body ? depth(h.local) : dot(head-seat,axis))+.185f;
        if (body) for(int i=0;i<h.samples;++i)
            need=std::max(need,depth(h.surface[i])+.03f);
        need=std::max(0.f,need);
        // Clear an approaching face immediately. Only damp motion back
        // towards the seat, without dragging the old aim direction along.
        float retreat=std::max(0.f,dot(shift,axis)-need)*(1.f-ease(dt,.065f));
        shift=axis*(need+retreat);
    } else {
        shift=shift*(1.f-ease(dt,.055f));
        if (len(shift)<.001f) shift={};
    }
    s.driveShift={dot(shift,vehicle.r),dot(shift,vehicle.f),dot(shift,vehicle.u)};
    return seat+shift;
}

void onViewport(std::uintptr_t frame) {
    st.calls++;
    const Params p = g_params.get();
    const bool held = p.buttons && look::aimHeld();
    if (!p.apply || (p.vanillaAim && held)) { st.off++; drop(); return; }
    if (GetTickCount() - p.stamp > 300) { st.stale++; drop(); return; }   // Script steht: Menue, Laden

    float m[24];
    std::memcpy(m, reinterpret_cast<const void*>(frame), sizeof m);
    // Some render paths feed our already altered copy back through the
    // hook. Restore the input only on an exact match of all 96 bytes.
    if ((p.foot || p.car) && s.live && s.cached && std::memcmp(m,s.adjustedFrame,sizeof m)==0) {
        std::memcpy(m,s.originalFrame,sizeof m);
        st.repeated++;
    }
    s.cached=p.foot || p.car;
    if (s.cached) std::memcpy(s.originalFrame,m,sizeof m);
    const Basis game{{m[0], m[1], m[2]}, {m[4], m[5], m[6]}, {m[8], m[9], m[10]}};
    if (!basisOk(game)) { st.badBasis++; drop(); return; }

    const double now = nowSec();
    const float dt = s.live ? clampf(static_cast<float>(now - s.t), 0.0001f, 0.1f) : 0.016f;
    s.t = now;

    // Kopf und Koerper: Weltmatrix genau jetzt, Kopfknochen aus der letzten Pose
    const skel::Head h = skel::head();
    skel::Matrix body;
    const bool haveMat = now - h.t < 0.5 && skel::readMatrix(h.matrix, body);
    s.carK += ((p.car ? 1.0f : 0.0f) - s.carK) * (s.live ? ease(dt, 0.15f) : 1.0f);
    V3 head;
    const bool walking = p.foot && s.carK < .001f;
    const bool reset = !s.live || !s.footLive || (haveMat && !s.sampling);
    if (haveMat) {
        const float tau = p.smooth + (0.35f - p.smooth) * s.carK;   // im Auto ruhiger Sitzpunkt
        if (!s.live || (walking && reset) || len(h.local - s.head) > 0.5f) s.head = h.local;
        // Keep the seat anchor in local space while the ped leans out.
        else if (!(p.car && p.carAim && s.wasCar)) s.head = lerp(s.head, h.local, ease(dt, tau));
        head = body.pos + body.b.r * s.head.x + body.b.f * s.head.y + body.b.u * s.head.z;
        V3 v = s.live ? (body.pos - s.lastMat) * (1.0f / dt) : V3{};
        if (len(v) > 120 || (walking && reset)) v = {};
        s.vel = lerp(s.vel, v, ease(dt, 0.1f));
        s.lastMat = body.pos;
    } else {
        head = p.fallbackHead;
        s.vel = {};
        st.noMatrix++;
    }
    s.sampling = haveMat;
    s.footLive = walking;
    // Die Kopie traegt den Ort wie alle Matrizen des Spiels gepackt (Sektor*32 + Rest, Sektoren im 4. Wert).
    // Zur Sicherheit beide Lesarten pruefen: die, die beim Kopf liegt, gilt und wird auch so zurueckgeschrieben.
    const V3 asPlain{m[12], m[13], m[14]};
    const V3 asPacked = unpack(reinterpret_cast<const std::uint8_t*>(&m[12]));
    const float dPlain = finite(asPlain) ? len(head - asPlain) : 1e9f, dPacked = finite(asPacked) ? len(head - asPacked) : 1e9f;
    const bool packed = dPacked < dPlain;
    V3 orig = packed ? asPacked : asPlain;
    if (!finite(head) || !(std::min(dPlain, dPacked) <= 30)) {
        st.tooFar++; st.farPlain = dPlain; st.farPacked = dPacked;
        drop();
        return;
    }
    (packed ? st.packed : st.plain)++;
    if (!p.sight && s.live && len(orig - s.lastEye) < 0.005f) { orig = s.lastOrig; st.reused++; }  // Kopie enthaelt noch unseren Ort

    if (p.buttons) { st.original=orig; st.forward=game.f; st.sampleTime=GetTickCount(); }

    // Blickrichtung
    const Angles ga = anglesOf(game);
    Angles view = ga;
    Basis vehicle = game;
    const bool drivingAim=p.car && p.carAim;
    long dx = 0, dy = 0;
    look::takeMouse(dx, dy);
    float px = 0, py = 0;
    look::pad(px, py);
    if (haveMat) {
        const Angles b = anglesOf(body.b);
        vehicle = basisOf({b.yaw, b.pitch * p.tilt, b.roll * p.tilt});
    }
    // Drain both input sources each frame, but only integrate them in
    // free look. The game already handles both while aiming.
    const bool returning=s.drive && p.car && !drivingAim && haveMat;
    if (returning) {
        const Angles b=anglesOf(vehicle);
        s.lookYaw=wrapAngle(s.lastView.yaw-b.yaw);
        s.lookPitch=s.lastView.pitch-b.pitch;
        s.rollReturn=wrapAngle(s.lastView.roll-b.roll*std::cos(s.lookYaw));
        s.idle=0;
    }
    if (p.car && haveMat && !drivingAim) {
        const bool input = dx || dy || px != 0 || py != 0;
        if (px != 0 || py != 0) st.pad++;
        s.idle = input ? 0 : s.idle + dt;
        const float extent=std::max(2.8f,std::fabs(s.lookYaw));
        s.lookYaw=clampf(s.lookYaw-dx*.0022f*p.mouseSens-px*2.6f*dt,-extent,extent);
        s.lookPitch=clampf(s.lookPitch-dy*.0018f*p.mouseSens+py*1.8f*dt,
                           std::min(-1.1f,s.lookPitch),std::max(.9f,s.lookPitch));
        if (s.idle > p.recenter) {
            const float k = ease(dt, 0.3f);
            s.lookYaw -= s.lookYaw * k;
            s.lookPitch -= s.lookPitch * k;
        }
        st.maxLook = std::max(st.maxLook, std::fabs(s.lookYaw));
    } else {
        s.lookYaw = s.lookPitch = 0;
        s.idle = 10;
    }
    const float cockpit = haveMat ? s.carK : 0;
    bool turned = false;
    if (drivingAim) {
        ++st.driveFrames;
        if (!s.drive) {
            ++st.driveEntries;
            s.driveBlend=s.wasCar ? 1.f : 0.f;
            s.bias={wrapAngle(s.lastView.yaw-ga.yaw),s.lastView.pitch-ga.pitch,
                    wrapAngle(s.lastView.roll-ga.roll)};
        }
        s.rollReturn=0;
        const bool gap=p.driveGap && s.drive;
        if (gap) {
            // Ignore the chase camera between shots. Keep look responsive
            // if the player really let go, even before the grace period ends.
            ++st.driveGaps;
            auto& a=s.lastAimGame;
            a.yaw=wrapAngle(a.yaw-dx*.0022f*p.mouseSens-px*2.6f*dt);
            a.pitch=clampf(a.pitch-dy*.0018f*p.mouseSens+py*1.8f*dt,-1.55f,1.55f);
        } else s.lastAimGame=ga;
        s.driveBlend=std::max(0.f,s.driveBlend-dt/.10f);
        const float k=s.driveBlend*s.driveBlend*(3.f-2.f*s.driveBlend);
        if (k>0 || gap) {
            const auto& a=s.lastAimGame;
            view={wrapAngle(a.yaw+s.bias.yaw*k),clampf(a.pitch+s.bias.pitch*k,-1.55f,1.55f),
                  wrapAngle(a.roll+s.bias.roll*k)};
            turned=true;
        }
    } else if (cockpit > 0.001f) {
        const Angles b = anglesOf(vehicle);
        const Angles want{b.yaw + s.lookYaw, clampf(b.pitch + s.lookPitch, -1.4f, 1.4f), b.roll * std::cos(s.lookYaw)+s.rollReturn};
        s.rollReturn*=1.f-ease(dt,.08f);
        view = {wrapAngle(ga.yaw + wrapAngle(want.yaw - ga.yaw) * cockpit), ga.pitch + (want.pitch - ga.pitch) * cockpit,
                ga.roll + wrapAngle(want.roll - ga.roll) * cockpit};
        turned = true;
    }
    if (!p.car) s.rollReturn=0;
    s.drive=drivingAim;
    s.wasCar=p.car && haveMat;
    s.lastView=view;
    Basis look = turned ? basisOf(view) : game;

    // Augpunkt zu Fuss: in Blickrichtung vor dem Kopf
    const V3 up{0, 0, 1};
    V3 flat = norm(V3{look.f.x, look.f.y, 0});
    const V3 right{flat.y, -flat.x, 0};
    const float down = clampf(-look.f.z / 0.8f, 0, 1);
    // Only filter camera offsets, never mouse or stick orientation. The old
    // run push differentiated a stepped body matrix, alternating 0 / full push.
    const float speed = len(s.vel);
    const bool tiltHead = p.hideHead && !held;
    V3 offset{p.side,p.fwd,p.up};
    float run = clampf((speed-2)/3,0,1);
    float tilt = tiltHead ? 1.f : 0.f;
    float baseFov = p.fov;
    if (walking) {
        const float tau = clampf(p.smooth,0,.3f);
        const float mix = reset ? 1.f : ease(dt,tau);
        const float moving = clampf((p.moveSpeed-2)/3,0,1);
        s.running += (moving-s.running)*(reset ? 1.f : ease(dt,tau*2.f));
        s.offsets = lerp(s.offsets,offset,mix);
        s.headTilt += (tilt-s.headTilt)*mix;
        s.footFov += (baseFov-s.footFov)*mix;
        run=s.running; offset=s.offsets; tilt=s.headTilt; baseFov=s.footFov;
    }
    const V3 tilted = norm(V3{look.f.x, look.f.y, look.f.z*.7f});
    const V3 dir = walking ? norm(lerp(flat,tilted,tilt)) : (tiltHead ? tilted : flat);
    V3 foot = head + dir * (offset.y + p.lookDown * down) + right * offset.x + up * (offset.z + .03f * down);
    if (haveMat) foot = foot + norm(V3{body.b.f.x, body.b.f.y, 0}) * (p.runFwd * run);
    foot = head + (foot - head) * p.collide;
    // Augpunkt im Fahrzeug: fest in den Fahrzeugachsen
    const V3 seat = head + vehicle.r * p.side + vehicle.f * p.fwd + vehicle.u * p.up + s.vel * (p.syncMs * 0.001f);
    V3 eye = lerp(foot, seat, s.carK);

    // Cache the last native eye relative to the head, never the chase camera.
    // On release the cached eye follows the player until the blend reaches zero.
    const float unit = m[20] > 0 && m[20] < 3.2f ? 0.0174533f : 1.0f;
    const bool ready = p.sight && p.nativeReady && len(orig-head) < .85f;
    if (ready) {
        const V3 d = orig-head;
        s.sightLocal = {dot(d,game.r),dot(d,game.f),dot(d,game.u)};
        s.sightFov = clampf(m[20]/unit,1,179);
        s.sightNear = m[21];
    }
    const float step = p.blendMs > 0 ? dt*1000.f/p.blendMs : 1.f;
    s.aimPhase = p.sight ? clampf(s.aimPhase + (ready ? step : -step),0,1) : 0;
    const float k = s.aimPhase*s.aimPhase*(3-2*s.aimPhase);
    if (k > 0) {
        const V3 d = s.sightLocal + p.aimOffset;
        eye = lerp(eye,head + game.r*d.x + game.f*d.y + game.u*d.z,k);
    }
    if (drivingAim || p.resumeFoot || (p.sight && held)) s.engage = 1;
    s.engage += (1.0f - s.engage) * ease(dt, 0.08f);
    if (s.engage < 0.99f) eye = lerp(orig, eye, s.engage);
    if (p.buttons && p.converge && !p.sight && !p.car && (held || p.aiming)) {
        if (reset) s.correction={};
        look.f=s.correction.update(p,orig-eye,game,dt,st);
        look.r=norm(game.r-look.f*dot(game.r,look.f));
        look.u=cross(look.r,look.f);
        turned=true;
    } else {
        s.correction={};
        st.rawRange=st.usedRange=0;
    }
    if (!p.car) {
        s.driveShift={};
        s.driveLift=0;
    } else if (drivingAim || dot(s.driveShift,s.driveShift)>0 || s.driveLift>0) {
        eye=driveByEye(eye,head,h,haveMat ? &body : nullptr,vehicle,look.f,drivingAim,dt);
        // Keep the RC8 aim axis and face clearance. Lift only when the
        // actual arm pose intersects a left-side drive-by camera.
        const V3 axis=norm(look.f);
        const V3 liftDir=norm(vehicle.u-axis*dot(vehicle.u,axis));
        const float left=clampf(-dot(axis,vehicle.r)*4.f,0.f,1.f);
        float needed=0;
        if (drivingAim && haveMat && h.valid && left>0)
            needed=left*driveArmLift(h,body,eye,axis,liftDir,clampf(p.closeNear,.003f,.05f));
        s.driveLift=std::max(needed,s.driveLift*(1.f-ease(dt,.075f)));
        if (s.driveLift<.0005f) s.driveLift=0;
        eye=eye+liftDir*s.driveLift;
        if (needed>0) {
            ++st.driveArmFrames;
            st.maxArmLift=std::max(st.maxArmLift,needed);
        }
    }
    if (!finite(eye) || !basisOk(look)) { drop(); return; }

    // Wert-Kontrolle: Sprung = Bewegung des Auges, die die Figur nicht erklaert
    if (s.live && s.engage > 0.99f) {
        const float jump = len(eye - s.lastEye - s.vel * dt);
        float& mx = p.car ? st.maxCar : st.maxFoot;
        mx = std::max(mx, jump);
        if (jump > 0.25f) (p.car ? st.jumpsCar : st.jumpsFoot)++;
    }

    if (packed) pack(eye, reinterpret_cast<std::uint8_t*>(&m[12]));
    else { m[12] = eye.x; m[13] = eye.y; m[14] = eye.z; }
    if (turned) {
        const V3 rows[3] = {look.r, look.f, look.u};
        for (int i = 0; i < 3; i++) { m[i * 4] = rows[i].x; m[i * 4 + 1] = rows[i].y; m[i * 4 + 2] = rows[i].z; }
    }
    const float targetFov = p.zoom > 0 ? p.zoom : s.sightFov;
    const float fov = k > 0 ? baseFov + (targetFov-baseFov)*k : baseFov;
    m[20] = fov * unit;
    const bool poseVisible = p.carAim || held || p.aiming || p.protect || (haveMat && h.protectedPose);
    const float nearClip = poseVisible ? std::max(p.nearClip,p.aimNear) : p.nearClip;
    float clip = k > 0 && s.sightNear > 0 ? nearClip + (s.sightNear-nearClip)*k : nearClip;
    st.pistol=walking && p.pistol;
    st.reload=walking && p.reload;
    st.faceVisible=walking && poseVisible;
    st.samples=haveMat ? h.samples : 0;
    // With the face behind the eye, keep nearby hands and guns in view.
    if (drivingAim) clip=std::min(clip,clampf(p.closeNear,.003f,.05f));
    else if (p.carAim && p.aimNear>0 && haveMat)
        clip=std::max(clip,faceLimit(h,body,eye,look,fov,p.nearClip,true));
    if (st.pistol) st.pistolFrames++;
    if (st.reload) st.reloadFrames++;
    if (walking && p.adaptive) {
        const float floor = clampf(p.closeNear,.003f,.05f);
        // Keep the existing per-weapon cut as the upper bound during ADS.
        float limit = poseVisible && p.aimNear>0 ? clampf(p.aimNear,floor,.45f) : floor;
        if (poseVisible && haveMat && h.valid)
            limit = armLimit(h,body,eye,look,p.longGun,fov,floor,limit);
        if (k>0 && s.sightNear>0) limit += (std::min(floor,s.sightNear)-limit)*k;
        // RC1 could let a close forearm lower the cut all the way to 8 mm
        // while the head was intact. Bound it even during clip recovery.
        float safe=0;
        if (poseVisible && p.aimNear>0) {
            const bool closeFace=p.pistol || p.reload || (h.protectedPose && !p.aiming && !held);
            safe=haveMat ? faceLimit(h,body,eye,look,fov,floor,closeFace)
                         : std::max(closeFace ? .16f : .10f,p.aimNear);
            if (k>0 && s.sightNear>0) {
                // In native first person the game already hides the face.
                // Keep its near plane, compensating for a rearward user offset.
                const float native=clampf(s.sightNear-std::min(0.f,p.aimOffset.y),floor,.45f);
                safe=std::max(safe*(1-k)+native*k, floor);
            }
            if (safe>limit) st.faceFrames++;
            limit=std::max(limit,safe);
        }
        if (!haveMat && !poseVisible && p.hideHead) limit=p.nearClip;
        if (limit < clip) st.closeFrames++;
        // Open immediately for geometry, recover gradually during a continuous hold.
        if (reset || !s.clip || !s.poseLast || !poseVisible || limit < s.clip) s.clip=limit;
        else s.clip += (limit-s.clip)*ease(dt,.045f);
        s.clip = std::max(safe,s.clip);
        clip = s.clip;
    } else s.clip=0;
    st.fgCompat=p.foot && p.fgCompat;
    st.xessLoaded=p.xessLoaded;
    if (st.fgCompat) st.fgFrames++;
    // Suppress tiny fluctuations in the near plane while aiming. A larger
    // face cut takes effect immediately, a closer arm still opens the plane.
    if (st.fgCompat && walking && p.adaptive && poseVisible && k==0) {
        if (!reset && s.fgLast && s.poseLast && s.fgClip>=clip && s.fgClip-clip<.004f)
            clip=s.fgClip;
        s.fgClip=clip;
        s.fgLast=true;
    } else s.fgLast=false;
    s.poseLast=poseVisible;
    st.nearUsed = m[21] = clip;
    if (s.cached) std::memcpy(s.adjustedFrame,m,sizeof m);
    std::memcpy(reinterpret_cast<void*>(frame), m, sizeof m);

    const V3 delta = eye - orig;
    // Hair, clothing and body hair need the viewport delta even with XeSS FG.
    // The compatibility mode only stabilizes the near plane.
    if (p.hair) moveGlobal(&delta);
    else if (g_globalSet) moveGlobal(nullptr);
    s.lastEye = eye;
    s.lastOrig = orig;
    s.live = true;
    st.applied++;
    st.speed = speed;
    st.fov = fov;
    st.lookYaw = s.lookYaw;
}

void __stdcall callback(std::uintptr_t, std::uintptr_t frame) {
    if (!frame || InterlockedExchange(&g_busy, 1)) return;
    onViewport(frame);
    g_status.set(st);
    InterlockedExchange(&g_busy, 0);
}

// Freie Seite in Reichweite eines rel32-Aufrufs
std::uintptr_t allocNear(std::uintptr_t site) {
    const std::uintptr_t gran = 0x10000, start = site & ~(gran - 1);
    for (std::uintptr_t k = 1; k < 0x7000; k++)
        for (std::uintptr_t want : {start - k * gran, start + k * gran}) {
            void* got = VirtualAlloc(reinterpret_cast<void*>(want), kPage, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
            if (!got) continue;
            const long long d = static_cast<long long>(reinterpret_cast<std::uintptr_t>(got)) - static_cast<long long>(site + 5);
            if (d > INT32_MIN + 0x1000ll && d < INT32_MAX - 0x1000ll) return reinterpret_cast<std::uintptr_t>(got);
            VirtualFree(got, 0, MEM_RELEASE);
        }
    return 0;
}

void setSlot(std::uintptr_t a, std::uintptr_t v) {
    InterlockedExchange64(reinterpret_cast<volatile LONG64*>(a), static_cast<LONG64>(v));
}

}  // namespace

const char* install() {
    st.hooked = false;
    if (g_page) { st.hooked = true; return nullptr; }
    const std::uintptr_t site = g_base + kCallSite;
    std::uint8_t op = 0;
    std::int32_t rel = 0;
    if (!g_base || !readMem(site, &op, 1) || op != 0xE8 || !readMem(site + 1, &rel, 4)) return "camera hook point not found";
    const std::uintptr_t dest = site + 5 + static_cast<std::intptr_t>(rel);
    const std::uintptr_t fn = reinterpret_cast<std::uintptr_t>(&callback);
    if (rd<std::uint64_t>(dest + kMarkAt) == kMark) {   // Seite einer frueher geladenen Kopie
        setSlot(dest + kFnSlot, fn);
        g_page = dest;
        st.hooked = true;
        return nullptr;
    }
    if (((site + 1) & 63) > 60) return "camera hook alignment";
    const std::uintptr_t page = allocNear(site);
    if (!page) return "no free memory page";
    std::memcpy(reinterpret_cast<void*>(page), kCode, sizeof kCode);
    setSlot(page + kOrigSlot, dest);        // eine bereits vorhandene Umleitung (Vodka-FOV) laeuft weiter
    setSlot(page + kFnSlot, fn);
    std::memcpy(reinterpret_cast<void*>(page + kMarkAt), &kMark, 8);
    if (!FlushInstructionCache(GetCurrentProcess(),reinterpret_cast<void*>(page),sizeof kCode)) {
        VirtualFree(reinterpret_cast<void*>(page),0,MEM_RELEASE);
        return "camera cache flush failed";
    }
    DWORD old = 0;
    if (!VirtualProtect(reinterpret_cast<void*>(site), 5, PAGE_EXECUTE_READWRITE, &old)) {
        VirtualFree(reinterpret_cast<void*>(page),0,MEM_RELEASE);
        return "game code not writable";
    }
    std::int32_t value = static_cast<std::int32_t>(static_cast<long long>(page) - static_cast<long long>(site + 5));
    // xchg ist immer atomar (lock): ein laufender Thread sieht den alten oder den neuen Aufruf
#ifdef _MSC_VER
    InterlockedExchange(reinterpret_cast<volatile LONG*>(site + 1), value);
#else
    __asm__ __volatile__("xchgl %0, (%1)" : "+r"(value) : "r"(site + 1) : "memory");
#endif
    VirtualProtect(reinterpret_cast<void*>(site), 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(site), 5);
    g_page = page;
    st.hooked = true;
    return nullptr;
}

void remove() {
    if (!g_page) return;
    g_params.set(Params{});
    setSlot(g_page + kFnSlot, 0);   // Sprungcode bleibt und reicht nur noch durch
    for (int i = 0; i < 100 && g_busy; i++) Sleep(1);
    if (g_globalSet) moveGlobal(nullptr);
    g_page = 0;
}

void set(const Params& p) { g_params.set(p); }
Status status() { Status x = g_status.get(); x.hooked = g_page != 0; return x; }

void describe(FILE* f) {
    const Status x = status();
    std::fprintf(f, "  Wert-Kontrolle: Haken %s, Viewport-Aufrufe %ld, angewendet %ld, unser Ort wiedergesehen %ld, ohne Matrix %ld; "
                    "Spruenge >0.25 m zu Fuss %ld (max %.2f), im Auto %ld (max %.2f)\n",
                 x.hooked ? "ja" : "nein", x.calls, x.applied, x.reused, x.noMatrix, x.jumpsFoot, x.maxFoot, x.jumpsCar, x.maxCar);
    std::fprintf(f, "  Bild: gepackt %ld, direkt %ld; nicht angewendet: aus %ld, Script steht %ld, Matrix ungueltig %ld, zu weit %ld (%.0f / %.0f m)\n",
                 x.packed, x.plain, x.off, x.stale, x.badBasis, x.tooFar, x.farPlain, x.farPacked);
    std::fprintf(f,"  Drive-by entries %ld, frames %ld, gap frames %ld\n",
                 x.driveEntries,x.driveFrames,x.driveGaps);
    std::fprintf(f,"  Drive-by arm clearance %ld frames, max lift %.1f mm\n",
                 x.driveArmFrames,x.maxArmLift*1000.f);
    std::fprintf(f,"  XeSS FG DLL %d, compatibility %d (%ld frames), repeated viewport copies %ld\n",
                 x.xessLoaded,x.fgCompat,x.fgFrames,x.repeated);
    std::fprintf(f,"  Aim range raw/used %.2f/%.2f m, held samples %ld\n",x.rawRange,x.usedRange,x.rayHeld);
    std::fprintf(f,"  Reload %d (%ld frames), pistol %d, face cut active %d, samples %d\n",x.reload,x.reloadFrames,x.pistol,x.faceVisible,x.samples);
    std::fprintf(f,"  Face guard frames %ld, pistol frames %ld\n",x.faceFrames,x.pistolFrames);
    std::fprintf(f, "  Clip: %.1f mm, closer frames %ld\n", x.nearUsed*1000.0, x.closeFrames);
    std::fprintf(f, "  Cockpit: Maus-Ereignisse %ld, Pad-Bilder %ld, groesster Blickwinkel %.2f rad, Tempo zuletzt %.1f m/s\n",
                 look::mouseEvents(), x.pad, x.maxLook, x.speed);
}

}  // namespace vp::camera
