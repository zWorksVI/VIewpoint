// VIewpoint - GPL-3.0
// One HTTPS HEAD per plugin session. No response body, redirect follow,
// credentials, downloads or installs. Only the script thread talks to ViceHook.
#include "updates.h"
#include "common.h"
#include "settings.h"
#include <winhttp.h>
#include <string_view>

namespace vp::updates {
namespace {
using Text=std::wstring_view;
struct Version { unsigned part[3]{}; };

bool strip(Text& s,Text prefix) {
    if (s.size()<prefix.size()) return false;
    for (size_t i=0;i<prefix.size();++i) {
        wchar_t c=s[i];
        if (c>=L'A' && c<=L'Z') c+=L'a'-L'A';
        if (c!=prefix[i]) return false;
    }
    s.remove_prefix(prefix.size());
    return true;
}

bool parse(Text tag,Version& v) {
    if (strip(tag,L"viewpoint")) {
        if (!strip(tag,L"-") && !strip(tag,L"_") && !strip(tag,L"%20")) return false;
    }
    if (strip(tag,L"v")) strip(tag,L"."); // Accept v.1.1.5 and v1.1.5.
    for (int i=0;i<3;++i) {
        if (i && !strip(tag,L".")) return false;
        unsigned digits=0, n=0;
        while (!tag.empty() && tag.front()>=L'0' && tag.front()<=L'9') {
            if (++digits>6) return false;
            n=n*10+unsigned(tag.front()-L'0');
            tag.remove_prefix(1);
        }
        if (!digits) return false;
        v.part[i]=n;
    }
    return tag.empty(); // Ignore preview suffixes and all other remote text.
}

Result failure(DWORD code) {
    Result r{State::Unavailable};
    r.error=code;
    return r;
}

Result compareLocation(Text location,const char* installed=version) {
    strip(location,L"https://github.com");
    if (!strip(location,L"/zworksvi/viewpoint/releases/tag/")) return failure(ERROR_INVALID_DATA);
    Version remote{},local{};
    wchar_t current[24]{};
    size_t i=0;
    for (; installed[i] && installed[i]!=' '; ++i) {
        if (i>=23) return failure(ERROR_INVALID_DATA);
        current[i]=wchar_t(installed[i]);
    }
    if (!parse(location,remote) || !parse(current,local)) return failure(ERROR_INVALID_DATA);
    bool newer=installed[i]!='\0'; // A final release replaces the RC of the same version.
    for (int j=0;j<3;++j) if (remote.part[j]!=local.part[j]) {
        newer=remote.part[j]>local.part[j];
        break;
    }
    Result r{newer ? State::Available : State::Current};
    std::snprintf(r.tag,sizeof r.tag,"v.%u.%u.%u",remote.part[0],remote.part[1],remote.part[2]);
    return r;
}

// Resolve the system WinHTTP library on the worker, never from DllMain.
struct Http {
    HMODULE dll;
#define VP_HTTP(name) decltype(&::name) name=dynProc<decltype(&::name)>(dll,#name)
    VP_HTTP(WinHttpOpen);
    VP_HTTP(WinHttpSetTimeouts);
    VP_HTTP(WinHttpConnect);
    VP_HTTP(WinHttpOpenRequest);
    VP_HTTP(WinHttpSetOption);
    VP_HTTP(WinHttpSendRequest);
    VP_HTTP(WinHttpReceiveResponse);
    VP_HTTP(WinHttpQueryHeaders);
    VP_HTTP(WinHttpCloseHandle);
#undef VP_HTTP
    HINTERNET session=nullptr,connection=nullptr,request=nullptr;

    ~Http() {
        if (request) WinHttpCloseHandle(request);
        if (connection) WinHttpCloseHandle(connection);
        if (session) WinHttpCloseHandle(session);
        if (dll) FreeLibrary(dll);
    }
    Result check() {
        if (!WinHttpOpen || !WinHttpSetTimeouts || !WinHttpConnect || !WinHttpOpenRequest ||
            !WinHttpSetOption || !WinHttpSendRequest || !WinHttpReceiveResponse ||
            !WinHttpQueryHeaders || !WinHttpCloseHandle) return failure(ERROR_PROC_NOT_FOUND);
        session=WinHttpOpen(L"VIewpoint-UpdateCheck",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                            WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0);
        if (!session || !WinHttpSetTimeouts(session,2500,3000,3000,4000)) return failure(GetLastError());
        connection=WinHttpConnect(session,L"github.com",INTERNET_DEFAULT_HTTPS_PORT,0);
        if (!connection) return failure(GetLastError());
        request=WinHttpOpenRequest(connection,L"HEAD",L"/zWorksVI/VIewpoint/releases/latest",
                  nullptr,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE);
        DWORD disable=WINHTTP_DISABLE_REDIRECTS|WINHTTP_DISABLE_COOKIES|WINHTTP_DISABLE_AUTHENTICATION;
        if (!request || !WinHttpSetOption(request,WINHTTP_OPTION_DISABLE_FEATURE,&disable,sizeof disable) ||
            !WinHttpSendRequest(request,nullptr,0,nullptr,0,0,0) ||
            !WinHttpReceiveResponse(request,nullptr)) return failure(GetLastError());
        DWORD code=0,size=sizeof code;
        if (!WinHttpQueryHeaders(request,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,
                                 nullptr,&code,&size,nullptr)) return failure(GetLastError());
        if (code!=301 && code!=302 && code!=303 && code!=307 && code!=308) return failure(code);
        wchar_t location[512]{};
        size=sizeof location;
        if (!WinHttpQueryHeaders(request,WINHTTP_QUERY_LOCATION,nullptr,location,&size,nullptr))
            return failure(GetLastError());
        if (size>=sizeof location || size%sizeof(wchar_t)) return failure(ERROR_INVALID_DATA);
        return compareLocation({location,size/sizeof(wchar_t)});
    }
};

Shared<Result> mailbox;
Result result;
bool notified=false;
DWORD WINAPI worker(void* ref) {
    {
        Http http{LoadLibraryExW(L"winhttp.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32)};
        mailbox.set(http.dll ? http.check() : failure(GetLastError()));
    }
    FreeLibraryAndExitThread(static_cast<HMODULE>(ref),0);
    return 0;
}

void start() {
    // Pin the loaded image by address until the last worker instruction.
    HMODULE ref=nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                            reinterpret_cast<LPCWSTR>(&mailbox),&ref)) {
        mailbox.set(failure(GetLastError()));
        return;
    }
    HANDLE thread=CreateThread(nullptr,0,worker,ref,0,nullptr);
    if (!thread) {
        mailbox.set(failure(GetLastError()));
        FreeLibrary(ref);
    } else CloseHandle(thread);
}
} // namespace

void poll(bool enabled) {
    if (!enabled) return;
    if (result.state==State::Idle) {
        result.state=State::Checking;
        start();
    }
    if (result.state!=State::Checking) return;
    auto done=mailbox.get();
    if (done.state==State::Idle) return;
    result=done;
    char path[MAX_PATH];
    modPath(path,".log");
    if (FILE* f=std::fopen(path,"a")) {
        if (result.state==State::Unavailable)
            std::fprintf(f,"  GitHub update check unavailable (code %lu)\n",result.error);
        else std::fprintf(f,"  GitHub latest %s, installed %s, update %s\n",result.tag,version,
                          result.state==State::Available ? "available" : "not needed");
        std::fclose(f);
    }
}
const Result& status() { return result; }
bool noticePending() { return result.state==State::Available && !notified; }
void markNotified() { notified=true; }
} // namespace vp::updates
