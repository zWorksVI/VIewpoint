// Viewpoint - Ego-Kamera fuer GTA VI (Build 1.0.2.1, Vodka + ViceHook). Nur offline.
// Gemeinsame Typen, sicherer Speicherzugriff, Vektorrechnung.
#pragma once
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace vp {

extern HMODULE g_module;
extern std::uintptr_t g_base;

// Zero means inactive. Only accept deadlines within the original time window,
// including when the 32-bit Windows tick counter wraps.
inline bool timerLive(DWORD deadline, DWORD now, DWORD duration) {
    return deadline != 0 && deadline != now && deadline-now <= duration;
}

// ---------------- Speicher ----------------
inline bool readMem(std::uintptr_t a, void* out, size_t n) {
    SIZE_T r = 0;
    return a > 0x10000 && a < 0x00007FFFFFFFFFFFull &&
           ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(a), out, n, &r) && r == n;
}
template <class T> T rd(std::uintptr_t a) { T v{}; readMem(a, &v, sizeof v); return v; }
inline void writeMem(std::uintptr_t a, const void* in, size_t n) { std::memcpy(reinterpret_cast<void*>(a), in, n); }
inline bool plausPtr(std::uintptr_t p) { return p > 0x10000 && p < 0x00007FFFFFFFFFFFull && (p & 7) == 0; }
template <class F> F dynProc(HMODULE m, const char* name) {
    return m ? reinterpret_cast<F>(reinterpret_cast<void*>(GetProcAddress(m, name))) : nullptr;
}

// ---------------- Vektoren ----------------
struct V3 { float x = 0, y = 0, z = 0; };
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(V3 a, float k) { return {a.x * k, a.y * k, a.z * k}; }
inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float len(V3 a) { return std::sqrt(dot(a, a)); }
inline V3 norm(V3 a) { float l = len(a); return l > 1e-6f ? a * (1.0f / l) : a; }
inline V3 lerp(V3 a, V3 b, float k) { return a + (b - a) * k; }
inline bool finite(V3 a) { return std::fabs(a.x) < 1e6f && std::fabs(a.y) < 1e6f && std::fabs(a.z) < 1e6f; }
inline float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
inline float wrapAngle(float x) { return std::remainder(x, 6.2831853f); }
inline float ease(float dt, float tau) { return tau > 0.0001f ? 1.0f - std::exp(-dt / tau) : 1.0f; }

struct Basis { V3 r, f, u; };
struct Angles { float yaw = 0, pitch = 0, roll = 0; };
inline Angles anglesOf(const Basis& b) {
    return {std::atan2(b.f.y, b.f.x), std::asin(clampf(b.f.z, -1, 1)), std::atan2(b.r.z, b.u.z)};
}
inline Basis basisOf(const Angles& a) {
    float cy = std::cos(a.yaw), sy = std::sin(a.yaw), cp = std::cos(a.pitch), sp = std::sin(a.pitch);
    float cr = std::cos(a.roll), sr = std::sin(a.roll);
    V3 f{cy * cp, sy * cp, sp}, r{sy, -cy, 0}, u{-cy * sp, -sy * sp, cp};
    return {r * cr + u * sr, f, u * cr - r * sr};
}

// Position, wie das Spiel sie in Matrizen packt: x/y = Sektor*32 + Rest, z direkt.
inline V3 unpack(const std::uint8_t* p) {
    float x, y, z; std::int16_t sx, sy;
    std::memcpy(&x, p, 4); std::memcpy(&y, p + 4, 4); std::memcpy(&z, p + 8, 4);
    std::memcpy(&sx, p + 12, 2); std::memcpy(&sy, p + 14, 2);
    return {sx * 32.0f + x, sy * 32.0f + y, z};
}
inline void pack(V3 v, std::uint8_t* p) {
    std::int16_t sx = static_cast<std::int16_t>(std::floor(v.x / 32.0f)), sy = static_cast<std::int16_t>(std::floor(v.y / 32.0f));
    float x = v.x - sx * 32.0f, y = v.y - sy * 32.0f;
    std::memcpy(p, &x, 4); std::memcpy(p + 4, &y, 4); std::memcpy(p + 8, &v.z, 4);
    std::memcpy(p + 12, &sx, 2); std::memcpy(p + 14, &sy, 2);
}

inline double nowSec() {
    static LARGE_INTEGER f{};
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    LARGE_INTEGER q; QueryPerformanceCounter(&q);
    return static_cast<double>(q.QuadPart) / static_cast<double>(f.QuadPart);
}

// Wert zwischen Threads: Schreiber zaehlt vor und nach dem Schreiben hoch, Leser wiederholt.
template <class T> struct Shared {
    volatile LONG seq = 0;
    T v{};
    void set(const T& x) { InterlockedIncrement(&seq); v = x; InterlockedIncrement(&seq); }
    T get() const {
        T x{};
        for (int i = 0; i < 100; i++) {
            LONG a = seq; MemoryBarrier(); x = v; MemoryBarrier();
            if (!(a & 1) && a == seq) break;
        }
        return x;
    }
};

}  // namespace vp
