#include "look.h"

namespace vp::look {
namespace {
volatile LONG g_dx = 0, g_dy = 0, g_events = 0;
volatile bool g_on = false;
volatile LONG g_padAim = 0;
volatile float g_px = 0, g_py = 0;
volatile DWORD g_tid = 0;
HMODULE g_u32 = nullptr;

typedef BOOL(WINAPI* GetCursorPosFn)(LPPOINT);
typedef HWND(WINAPI* ForegroundFn)();
typedef DWORD(WINAPI* WindowPidFn)(HWND, LPDWORD);
typedef LRESULT(WINAPI* NextHookFn)(HHOOK, int, WPARAM, LPARAM);
GetCursorPosFn g_cursor = nullptr;
ForegroundFn g_fg = nullptr;
WindowPidFn g_pid = nullptr;
NextHookFn g_next = nullptr;

LRESULT CALLBACK mouseProc(int code, WPARAM w, LPARAM l) {
    if (code == HC_ACTION && w == WM_MOUSEMOVE && g_on) {
        const MSLLHOOKSTRUCT* m = reinterpret_cast<const MSLLHOOKSTRUCT*>(l);
        POINT c;
        DWORD pid = 0;
        g_pid(g_fg(), &pid);
        if (pid == GetCurrentProcessId() && g_cursor(&c)) {
            const LONG dx = m->pt.x - c.x, dy = m->pt.y - c.y;   // vorgeschlagene minus aktuelle Position
            if ((dx || dy) && std::labs(dx) < 600 && std::labs(dy) < 600) {
                InterlockedExchangeAdd(&g_dx, dx);
                InterlockedExchangeAdd(&g_dy, dy);
                InterlockedIncrement(&g_events);
            }
        }
    }
    return g_next(nullptr, code, w, l);
}

DWORD WINAPI thread(LPVOID) {
    g_u32 = LoadLibraryA("user32.dll");
    typedef HHOOK(WINAPI* SetHookFn)(int, HOOKPROC, HINSTANCE, DWORD);
    typedef BOOL(WINAPI* UnhookFn)(HHOOK);
    typedef BOOL(WINAPI* GetMsgFn)(LPMSG, HWND, UINT, UINT);
    SetHookFn set = dynProc<SetHookFn>(g_u32, "SetWindowsHookExA");
    UnhookFn unhook = dynProc<UnhookFn>(g_u32, "UnhookWindowsHookEx");
    GetMsgFn get = dynProc<GetMsgFn>(g_u32, "GetMessageA");
    g_cursor = dynProc<GetCursorPosFn>(g_u32, "GetCursorPos");
    g_fg = dynProc<ForegroundFn>(g_u32, "GetForegroundWindow");
    g_pid = dynProc<WindowPidFn>(g_u32, "GetWindowThreadProcessId");
    g_next = dynProc<NextHookFn>(g_u32, "CallNextHookEx");
    if (!set || !unhook || !get || !g_cursor || !g_fg || !g_pid || !g_next) return 0;
    // Hier das Spiel-Modul angeben, nicht die Mod: ViceHook laedt Plugins aus einer Temp-Kopie, meldet
    // aber den Pfad im mods-Ordner. Mit g_module laedt user32 die Mod dann ein zweites Mal (Absturz, Tequila).
    HHOOK h = set(WH_MOUSE_LL, mouseProc, GetModuleHandleW(nullptr), 0);
    if (!h) return 0;
    MSG msg;
    while (get(&msg, nullptr, 0, 0) > 0) {}
    unhook(h);
    return 0;
}
}  // namespace

void start() {
    DWORD id = 0;
    HANDLE t = CreateThread(nullptr, 0, thread, nullptr, 0, &id);
    if (t) CloseHandle(t);
    g_tid = id;
}
void stop() {
    typedef BOOL(WINAPI* PostFn)(DWORD, UINT, WPARAM, LPARAM);
    PostFn post = dynProc<PostFn>(g_u32, "PostThreadMessageA");
    g_on = false;
    if (post && g_tid) post(g_tid, WM_QUIT, 0, 0);
}
void listen(bool on) {
    if (on && !g_on) { InterlockedExchange(&g_dx, 0); InterlockedExchange(&g_dy, 0); }
    g_on = on;
}
void takeMouse(long& dx, long& dy) { dx = InterlockedExchange(&g_dx, 0); dy = InterlockedExchange(&g_dy, 0); }
void pollPad() {
    struct Pad { WORD buttons; BYTE lt, rt; SHORT lx, ly, rx, ry; };
    typedef BOOL (*Fn)(Pad*);
    static Fn fn = dynProc<Fn>(GetModuleHandleW(L"ViceHook.dll"), "getPadState");
    Pad p{};
    float x = 0, y = 0;
    if (fn && fn(&p)) {
        if (std::abs(static_cast<int>(p.rx)) > 6000) x = p.rx / 32767.0f;
        if (std::abs(static_cast<int>(p.ry)) > 6000) y = p.ry / 32767.0f;
    }
    InterlockedExchange(&g_padAim, p.lt > 30);
    g_px = x; g_py = y;
}
void pad(float& x, float& y) { x = g_px; y = g_py; }
bool aimHeld() {
    typedef SHORT(WINAPI* KeyFn)(int);
    static KeyFn key = dynProc<KeyFn>(LoadLibraryA("user32.dll"), "GetAsyncKeyState");
    if (key && (key(VK_RBUTTON) & 0x8000)) return true;
    return g_padAim != 0;
}
long mouseEvents() { return g_events; }
}  // namespace vp::look
