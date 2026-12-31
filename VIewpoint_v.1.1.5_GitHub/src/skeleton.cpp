// Skelett: Pose-Hook (MinHook) bei +0x4DA5740. Kopf samt Haar-/Zubehoerknochen wird auf 0,01
// verkleinert und in einen Brustknochen gesetzt.
// Prinzip aus vilaherba-design/gta6-vr (GPL-3.0), vivr/src/lead.rs: "Kopf verkleinern und in die Brust".
#include "skeleton.h"
#include "look.h"
#include "natives.h"
extern "C" {
#include "minhook/MinHook.h"
}

namespace vp::skel {
namespace {

constexpr int kMaxBones = 2048;
constexpr std::uintptr_t kPoseFn = 0x4DA5740, kPlayerPed = 0xAB56E38, kPedVtable = 0x62F7170;
constexpr float kTiny = 0.01f;

typedef std::uint64_t (*PoseFn)(std::uint64_t, std::uint64_t, std::uint64_t, std::uint64_t);
PoseFn g_orig = nullptr;
bool g_hooked = false, g_tried = false;
volatile std::uintptr_t g_skel = 0;
volatile DWORD g_hideUntil = 0;
struct Policy { bool buttons, aiming; float delayMs; bool pistol, reload; };
Shared<Policy> policy;
SRWLOCK poseLock = SRWLOCK_INIT;
ReleaseGuard guard;
LoweringGuard lowering;
volatile LONG guarded = 0;
int arms[6] = {-1,-1,-1,-1,-1,-1};
int probes[kProbes]{}, probeCount=0;
std::uintptr_t maskData = 0;
// ViceHook SDK: uppercase ELF bone name hash, mapped to a game tag.
constexpr int tag(const char* name) {
    unsigned h=0;
    for (; *name; ++name) {
        h=(h<<4)+static_cast<unsigned>(*name);
        const unsigned hi=h&0xf0000000u;
        h=(h^(hi>>24))&~hi;
    }
    return int(h%0xfe8fu)+0x170;
}
static_assert(tag("SKEL_HEAD")==21030 && tag("SKEL_R_FOREARM")==0xD3AB);
constexpr int tags[] = {tag("SKEL_R_HAND"),tag("SKEL_L_HAND"),tag("SKEL_R_FOREARM"),
                        tag("SKEL_L_FOREARM"),tag("SKEL_R_UPPERARM"),tag("SKEL_L_UPPERARM")};
volatile bool g_extras = false;
int g_head = -1, g_sink = -1, g_prim = 0, g_total = 0, g_masked = 0;
std::uint8_t g_mask[kMaxBones];
int g_pmOff = 0, g_pmStride = 0;
bool g_pmRows = false;
Shared<Head> g_headOut;
volatile LONG g_frames = 0, g_layoutMismatch = 0;

struct Bone { float q[4], t[4], s[4]; };   // 0x30 Byte: Drehung, Position, Skalierung

bool readBone(std::uintptr_t buf, int index, Bone& b) { return readMem(buf + static_cast<std::uintptr_t>(index) * 0x30, &b, sizeof b); }
V3 pos(const Bone& b) { return {b.t[0], b.t[1], b.t[2]}; }
bool fullSize(const Bone& b) { return std::fabs(b.s[0] - 1) < 0.25f && std::fabs(b.s[1] - 1) < 0.25f && std::fabs(b.s[2] - 1) < 0.25f; }

// Zerlegt die 16 Floats in Basis + Position (je nach gefundener Anordnung)
Matrix decodeMatrix(const float* M, int st, bool rows) {
    Matrix m;
    const float *a = M, *b = M + st, *c = M + 2 * st, *d = M + 3 * st;
    if (st == 4) m.pos = unpack(reinterpret_cast<const std::uint8_t*>(d));
    else m.pos = {d[0], d[1], d[2]};
    if (!rows) m.b = {{a[0], a[1], a[2]}, {b[0], b[1], b[2]}, {c[0], c[1], c[2]}};
    else m.b = {{a[0], b[0], c[0]}, {a[1], b[1], c[1]}, {a[2], b[2], c[2]}};
    return m;
}
V3 toWorld(const Matrix& m, V3 p) { return m.pos + m.b.r * p.x + m.b.f * p.y + m.b.u * p.z; }

bool measure(std::uintptr_t s, std::uintptr_t buf, int total, bool protect, Head& h, bool driveBy) {
    Bone b;
    if (!g_pmOff || !readBone(buf, total + 1 + g_head, b)) return false;
    h = g_headOut.get();
    if (fullSize(b)) h.local = pos(b);              // schon verkleinert: letzten Ort behalten
    else if (h.t <= 0) return false;
    h.protectedPose = protect;
    h.valid = 0;
    if (protect) for (int i=0;i<(driveBy ? 6 : 4);i++) {
        const int idx=arms[i];
        if (idx<=0 || idx>=g_prim || !readBone(buf,total+1+idx,b) || !fullSize(b)) continue;
        const V3 joint = pos(b);
        if (!finite(joint) || len(joint-h.local)>1.65f) continue;
        h.arm[i]=joint;
        h.valid |= 1u<<i;
    }
    h.samples=0;
    if (protect) for(int n=0;n<probeCount;n++) {
        const int idx=probes[n];
        if (idx<=0 || idx>=g_prim || !readBone(buf,total+1+idx,b) || !fullSize(b)) continue;
        const V3 pt=pos(b);
        if (finite(pt) && len(pt-h.local)<.20f) h.surface[h.samples++]=pt;
    }
    h.matrix = rd<std::uintptr_t>(s + g_pmOff);
    h.t = nowSec();
    return finite(h.local) && plausPtr(h.matrix);
}

// Nie beim Zielen: auch ein nur verkleinerter Kopf veraendert die Zielhaltung (im Spiel geprueft, 2.4).
bool shrink(std::uintptr_t buf, int total) {
    const std::uintptr_t obj = buf + static_cast<std::uintptr_t>(total + 1) * 0x30;
    Bone head;
    if (!readBone(obj, g_head, head)) return false;
    if (!fullSize(head)) return std::fabs(head.s[0])<.05f;
    Bone sink{};
    const bool sunk = g_sink >= 0 && g_sink < total && !g_mask[g_sink] && readBone(obj, g_sink, sink) && finite(pos(sink));
    const V3 pivot = pos(head);
    for (int i = 0; i < total; i++) {
        if (!g_mask[i] || (i >= g_prim && !g_extras)) continue;
        Bone b;
        if (!readBone(obj, i, b)) continue;
        if (sunk) {
            V3 p = pos(sink) + (pos(b) - pivot) * kTiny;
            b.t[0] = p.x; b.t[1] = p.y; b.t[2] = p.z;
        }
        for (int k = 0; k < 3; k++) b.s[k] *= kTiny;
        writeMem(obj + static_cast<std::uintptr_t>(i) * 0x30, &b, sizeof b);
    }
    Bone local;   // lokaler Eintrag des Kopfes passend dazu
    if (readBone(buf, g_head, local) && fullSize(local)) {
        for (int k = 0; k < 3; k++) local.s[k] *= kTiny;
        writeMem(buf + static_cast<std::uintptr_t>(g_head) * 0x30, &local, sizeof local);
    }
    return true;
}

std::uint64_t detour(std::uint64_t a, std::uint64_t b, std::uint64_t c, std::uint64_t d) {
    std::uint64_t ret = g_orig(a, b, c, d);
    if (a && a == g_skel && TryAcquireSRWLockExclusive(&poseLock)) {
        if (a != g_skel || g_head < 0) { ReleaseSRWLockExclusive(&poseLock); return ret; }
        const int total = rd<int>(a + 0x1D4), active = rd<int>(a + 0x1D8);
        const std::uintptr_t buf = rd<std::uintptr_t>(a);
        if (active != total || rd<std::uintptr_t>(a + 0x18) != maskData || rd<int>(a + 0x1D0) != g_prim) InterlockedIncrement(&g_layoutMismatch);   // Anordnung unsicher: nichts anfassen
        else if (plausPtr(buf) && total == g_total && g_head < total) {
            InterlockedIncrement(&g_frames);
            const Policy mode = policy.get();
            const bool aiming = mode.aiming || mode.reload || (mode.buttons && look::aimHeld());
            const double now=nowSec();
            if (!mode.buttons) { guard={}; lowering={}; }
            const bool delay=mode.buttons && guard.protect(aiming,now,mode.delayMs);
            Head h;
            const bool measured=measure(a,buf,total,aiming || delay || lowering.pending,h,aiming && !mode.buttons);
            const bool settling=mode.buttons && lowering.keep(aiming,mode.pistol,mode.reload,now,h);
            const bool protect=delay || settling || aiming;
            if (protect && !aiming) InterlockedIncrement(&guarded);
            bool hidden=false;
            const Policy latest=policy.get();
            if (a == g_skel && !protect && !latest.aiming && !latest.reload &&
                timerLive(g_hideUntil, GetTickCount(), 400) &&
                !(mode.buttons && look::aimHeld())) hidden=shrink(buf,total);
            // Do not open the near plane until this pose has actually been masked.
            if (measured) {
                h.protectedPose=(mode.buttons || aiming) && !hidden;
                g_headOut.set(h);
            }
        }
        ReleaseSRWLockExclusive(&poseLock);
    }
    return ret;
}

void excludeArms(std::uint8_t* mask,int prim,int total,const std::int16_t* tab,
                 bool haveEx,const std::int16_t* ex,const int (&joints)[6]) {
    if (prim<=0 || prim>total || total>kMaxBones) return;
    // Never let proximity to the face select an arm, hand, finger or attached item.
    auto underArm = [&](int bone,int root) {
        for (int c=bone,k=0; k<60 && c>0 && c<prim; k++,c=tab[c]) if (c==root) return true;
        return false;
    };
    const int extra=total-prim;
    bool protectedArm[kMaxBones]{};
    for (int i=0;i<prim;i++)
        for (int j : joints) if (j>0 && underArm(i,j)) { protectedArm[i]=true; break; }
    for (int i=prim;i<total && haveEx;i++) {
        int c=i;
        for (int n=0;n<extra && c>=prim && c<total;n++) c=ex[c-prim];
        if (c>=0 && c<prim) protectedArm[i]=protectedArm[c];
    }
    for (int i=0;i<total;i++) if (protectedArm[i]) mask[i]=0;
}

// Weltmatrix im Skelett suchen: hinter dem Zeiger steht eine Drehmatrix, mit der der Kopfknochen
// dort landet, wo das Spiel den Kopf meldet.
void findMatrix(Ped ped, std::uintptr_t sk, V3 headLocal) {
    const Vector3 hb = PED::GET_PED_BONE_COORDS(ped, 21030, Vector3{});
    const Vector3 ef = ENTITY::GET_ENTITY_FORWARD_VECTOR(ped);
    float best = 0.35f;
    for (int off = 8; off <= 0x180; off += 8) {
        if (off == 0x18) continue;
        const std::uintptr_t mp = rd<std::uintptr_t>(sk + off);
        float M[16];
        if (!plausPtr(mp) || !readMem(mp, M, sizeof M)) continue;
        for (int st = 4; st >= 3; st--)
            for (int rows = 0; rows < 2; rows++) {
                const Matrix m = decodeMatrix(M, st, rows != 0);
                const Basis& q = m.b;
                if (std::fabs(len(q.r) - 1) > 0.1f || std::fabs(len(q.f) - 1) > 0.1f || std::fabs(len(q.u) - 1) > 0.1f) continue;
                if (std::fabs(dot(q.r, q.f)) > 0.1f || std::fabs(dot(q.r, q.u)) > 0.1f || std::fabs(dot(q.f, q.u)) > 0.1f) continue;
                if (dot(q.f, V3{ef.x, ef.y, ef.z}) < 0.97f) continue;
                const float e = len(toWorld(m, headLocal) - V3{hb.x, hb.y, hb.z});
                if (e < best) { best = e; g_pmOff = off; g_pmStride = st; g_pmRows = rows != 0; }
            }
    }
}

}  // namespace

bool installHook() {
    if (g_tried) return g_hooked;
    g_tried = true;
    void* fn = reinterpret_cast<void*>(g_base + kPoseFn);
    static const std::uint8_t sig[] = {0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xEC,0x28,0x01,0x00,0x00};
    std::uint8_t got[sizeof sig];
    if (!g_base || !readMem(g_base + kPoseFn, got, sizeof got)) return false;
    if (std::memcmp(got, sig, sizeof sig) && got[0] != 0xE9) return false;   // 0xE9 = schon umgeleitet
    if (MH_Initialize() != MH_OK) return false;
    if (MH_CreateHook(fn, reinterpret_cast<void*>(detour), reinterpret_cast<void**>(&g_orig)) != MH_OK) return false;
    g_hooked = MH_EnableHook(fn) == MH_OK;
    return g_hooked;
}

void removeHook() {
    g_hideUntil = 0;
    if (!g_hooked) return;
    MH_DisableHook(reinterpret_cast<void*>(g_base + kPoseFn));
    MH_Uninitialize();
    g_hooked = false;
}

bool hooked() { return g_hooked; }
void hideFor(DWORD ms, bool buttons, bool aiming, float delayMs, bool pistol, bool reload) {
    if (!ms) g_hideUntil = 0;
    policy.set({buttons,aiming,delayMs,pistol,reload});
    g_hideUntil = ms ? GetTickCount() + ms : 0;
}
void setExtras(bool on) { g_extras = on; }
Head head() { return g_headOut.get(); }

bool readMatrix(std::uintptr_t mp, Matrix& out) {
    float M[16];
    if (!g_pmStride || !plausPtr(mp) || !readMem(mp, M, sizeof M)) return false;
    out = decodeMatrix(M, g_pmStride, g_pmRows);
    return finite(out.pos) && std::fabs(len(out.b.f) - 1) < 0.1f && std::fabs(len(out.b.r) - 1) < 0.1f;
}

void resolve(Ped me, bool allowNewMask) {
    const std::uintptr_t ped = rd<std::uintptr_t>(g_base + kPlayerPed);
    if (!plausPtr(ped) || rd<std::uintptr_t>(ped) != g_base + kPedVtable) { g_skel = 0; return; }
    const std::uintptr_t a = rd<std::uintptr_t>(ped + 0xD8); if (!plausPtr(a)) { g_skel=0; return; }
    const std::uintptr_t b = rd<std::uintptr_t>(a + 0x10);   if (!plausPtr(b)) { g_skel=0; return; }
    const std::uintptr_t sk = rd<std::uintptr_t>(b + 0x60);  if (!plausPtr(sk)) { g_skel = 0; return; }
    if (sk != g_skel) g_skel = 0;
    const std::uintptr_t buf = rd<std::uintptr_t>(sk), data = rd<std::uintptr_t>(sk + 0x18);
    const int prim = rd<int>(sk + 0x1D0), total = rd<int>(sk + 0x1D4);
    const int head = PED::GET_PED_BONE_INDEX(me, 21030);
    if (!plausPtr(buf) || !plausPtr(data) || prim < 100 || prim > 1200 || total < prim || total > 2000 || head <= 0 || head >= prim) return;

    const std::uintptr_t obj = buf + static_cast<std::uintptr_t>(total + 1) * 0x30;
    auto bonePos = [obj](int i) { Bone x{}; readBone(obj, i, x); return pos(x); };
    Bone first{}, firstObj{}, headObj{};
    if (!readBone(buf, 0, first) || !readBone(obj, 0, firstObj) || !readBone(obj, head, headObj)) return;
    for (const Bone* x : {&first, &firstObj}) {
        const float l = x->q[0] * x->q[0] + x->q[1] * x->q[1] + x->q[2] * x->q[2] + x->q[3] * x->q[3];
        if (!(l > 0.98f && l < 1.02f)) return;
    }
    if (g_pmOff && !PED::IS_PED_RAGDOLL(me)) {   // laufend pruefen; passt die Drehung nicht mehr, neu suchen
        Matrix m;
        const Vector3 ef = ENTITY::GET_ENTITY_FORWARD_VECTOR(me);
        if (readMatrix(rd<std::uintptr_t>(sk + g_pmOff), m) && dot(m.b.f, V3{ef.x, ef.y, ef.z}) < 0.9f) g_pmOff = 0;
    }
    if (!g_pmOff && fullSize(headObj)) findMatrix(me, sk, pos(headObj));

    if (g_total == total && g_prim == prim && head == g_head && data == maskData && g_masked > 0) { g_skel = sk; return; }
    g_skel = 0;  // gleiche Anordnung
    if (!allowNewMask) return;                       // beim Zielen nie neu auswaehlen
    if (!fullSize(headObj)) return;

    static std::int16_t tab[1300], ex[1300];
    const std::uintptr_t tp = rd<std::uintptr_t>(data + 0x40);
    if (!plausPtr(tp) || !readMem(tp, tab, static_cast<size_t>(prim) * 2) || tab[0] != -1) return;
    const V3 ho = pos(headObj);

    for (int i=0;i<prim;i++) if (tab[i] < -1 || tab[i]>=prim) return;
    int joints[6];
    for (int i=0;i<6;i++) {
        const int j = PED::GET_PED_BONE_INDEX(me,tags[i]);
        joints[i] = j>0 && j<prim && j!=head ? j : -1;
    }
    int hands[2]={joints[0],joints[1]};
    V3 hp[2];
    for (int h = 0; h < 2; h++) {
        if (hands[h] <= 0 || hands[h] >= prim) { hands[h] = -1; hp[h] = {1000, 1000, 1000}; continue; }
        hp[h] = bonePos(hands[h]);
        if (!finite(hp[h])) return;
    }
    auto nearHand = [&](V3 p) { return len(p - hp[0]) < 0.30f || len(p - hp[1]) < 0.30f; };
    auto under = [&](int bone, int root) {
        for (int c = bone, k = 0; k < 60 && c > 0; k++, c = tab[c]) if (c == root) return true;
        return false;
    };

    static std::uint8_t mask[kMaxBones], bad[kMaxBones], anc[kMaxBones];
    std::memset(mask, 0, sizeof mask); std::memset(bad, 0, sizeof bad); std::memset(anc, 0, sizeof anc);
    for (int i = 0; i < prim; i++) mask[i] = under(i, head) && !under(i, hands[0]) && !under(i, hands[1]);
    for (int i = 0; i < prim; i++) if (mask[i] && i != head && len(bonePos(i) - ho) > 0.20f) bad[i] = 1;
    for (int i = 0; i < prim; i++)
        for (int c = i, k = 0; k < 60 && c > 0; k++, c = tab[c]) if (bad[c]) { mask[i] = 0; break; }
    // Knochen dicht am Kopf ausserhalb des Teilbaums (z.B. Ohren), nie die Halskette
    for (int c = head, k = 0; c >= 0 && k < 60; k++, c = tab[c]) anc[c] = 1;
    for (int i = 0; i < prim; i++) {
        if (mask[i] || anc[i]) continue;
        const V3 p = bonePos(i);
        if (!nearHand(p) && p.z > ho.z - 0.03f && len(p - ho) < 0.12f) mask[i] = 1;
    }
    // Brustknochen: erster Vorfahre mindestens 0,28 m unter dem Kopf
    int sink = -1;
    for (int c = tab[head], k = 0; c > 0 && k < 40; k++, c = tab[c])
        if (ho.z - bonePos(c).z >= 0.28f) { sink = c; break; }
    // Kleidungs-/Haarknochen hinter den Hauptknochen
    const std::uintptr_t ep = rd<std::uintptr_t>(sk + 0x198);
    const int extra = total - prim;
    const bool haveEx = extra > 0 && extra <= 1300 && plausPtr(ep) && readMem(ep, ex, static_cast<size_t>(extra) * 2);
    for (int pass = 0; pass < 2; pass++)
        for (int i = prim; i < total; i++) {
            if (mask[i]) continue;
            const V3 p = bonePos(i);
            const float dist = len(p - ho);
            const int parent = haveEx ? ex[i - prim] : -1;
            const bool linked = parent >= 0 && parent < total && mask[parent];
            const bool above = p.z > ho.z - 0.03f && !nearHand(p);
            if (above && ((linked && dist < 0.28f) || dist < 0.16f)) mask[i] = 1;
        }
    excludeArms(mask,prim,total,tab,haveEx,ex,joints);
    if (!mask[head]) return;
    int count = 0;
    for (int i = 0; i < total; i++) count += mask[i];
    if (count < 3 || count > 450) return;
    // Select extreme skull descendants only when a new skeleton is resolved.
    // Probe these indices on subsequent intact poses, without modifying them.
    constexpr V3 dirs[kProbes]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1},
        {1,1,1},{1,1,-1},{-1,1,1},{-1,1,-1},{1,-1,1},{1,-1,-1},{-1,-1,1},{-1,-1,-1}};
    float scores[kProbes]{};
    int best[kProbes]{};
    for (int i=1;i<prim;i++) if (i!=head && mask[i] && under(i,head)) {
        const V3 rel=bonePos(i)-ho;
        if(!finite(rel) || len(rel)>.18f) continue;
        for(int j=0;j<kProbes;j++) {
            const float score=dot(rel,dirs[j]);
            if (score>scores[j]) { scores[j]=score; best[j]=i; }
        }
    }
    AcquireSRWLockExclusive(&poseLock);
    guard={}; lowering={};
    probeCount=0;
    for (int i:best) if (i && std::find(probes,probes+probeCount,i)==probes+probeCount)
        probes[probeCount++]=i;
    std::memcpy(arms,joints,sizeof arms); maskData=data;
    std::memcpy(g_mask, mask, sizeof g_mask);
    g_sink = sink; g_prim = prim; g_total = total; g_masked = count; g_head = head;
    g_skel = sk;
    ReleaseSRWLockExclusive(&poseLock);
}

void describe(FILE* f) {
    std::fprintf(f,"  Arm indices R/L hand %d/%d forearm %d/%d, release poses protected %ld\n",
                 arms[0],arms[1],arms[2],arms[3],guarded);
    std::fprintf(f, "  Kopf: Haken %s, Skelett %llX, %d Knochen, Brust %d, Pose-Bilder %ld, Anordnung abweichend %ld; Matrix +%X/%d/%d\n",
                 g_hooked ? "ja" : "nein", static_cast<unsigned long long>(g_skel), g_masked, g_sink, g_frames, g_layoutMismatch,
                 g_pmOff, g_pmStride, static_cast<int>(g_pmRows));
}

}  // namespace vp::skel
