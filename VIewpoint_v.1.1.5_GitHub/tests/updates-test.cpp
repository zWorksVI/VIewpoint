#include "updates.cpp"
#include <cassert>
namespace vp {
void modPath(char (&path)[MAX_PATH],const char*) { std::strcpy(path,"obj\\updates-test.log"); }
}
using namespace vp::updates;
namespace {
int closed=0, sent=0;
DWORD code=302;
const wchar_t* redirect=L"https://github.com/zWorksVI/VIewpoint/releases/tag/v1.3.0";
Result simulate(DWORD response) {
    code=response; closed=sent=0;
    Http h{nullptr};
    h.WinHttpOpen=[](LPCWSTR,DWORD,LPCWSTR,LPCWSTR,DWORD)->HINTERNET{return &closed;};
    h.WinHttpSetTimeouts=[](HINTERNET,int a,int b,int c,int d)->BOOL{
        assert(a>0 && b>0 && c>0 && d>0);return TRUE;
    };
    h.WinHttpConnect=[](HINTERNET,LPCWSTR host,INTERNET_PORT port,DWORD)->HINTERNET{
        assert(Text(host)==L"github.com" && port==443);return &closed;
    };
    h.WinHttpOpenRequest=[](HINTERNET,LPCWSTR verb,LPCWSTR path,LPCWSTR,LPCWSTR,LPCWSTR*,DWORD flags)->HINTERNET{
        assert(Text(verb)==L"HEAD" && Text(path)==L"/zWorksVI/VIewpoint/releases/latest");
        assert(flags==WINHTTP_FLAG_SECURE);return &closed;
    };
    h.WinHttpSetOption=[](HINTERNET,DWORD key,LPVOID data,DWORD)->BOOL{
        assert(key==WINHTTP_OPTION_DISABLE_FEATURE);
        assert(*static_cast<DWORD*>(data)==(WINHTTP_DISABLE_REDIRECTS|WINHTTP_DISABLE_COOKIES|WINHTTP_DISABLE_AUTHENTICATION));
        return TRUE;
    };
    h.WinHttpSendRequest=[](HINTERNET,LPCWSTR headers,DWORD,LPVOID body,DWORD,DWORD n,DWORD_PTR)->BOOL{
        ++sent;assert(!headers && !body && !n);
        if (!code) {SetLastError(ERROR_WINHTTP_TIMEOUT);return FALSE;}
        return TRUE;
    };
    h.WinHttpReceiveResponse=[](HINTERNET,LPVOID)->BOOL{return TRUE;};
    h.WinHttpQueryHeaders=[](HINTERNET,DWORD key,LPCWSTR,LPVOID data,LPDWORD size,LPDWORD)->BOOL{
        if (key==(WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER)) {
            *static_cast<DWORD*>(data)=code;return TRUE;
        }
        assert(key==WINHTTP_QUERY_LOCATION);
        const DWORD n=DWORD(Text(redirect).size()*sizeof(wchar_t));
        if (n+sizeof(wchar_t)>*size) {SetLastError(ERROR_INSUFFICIENT_BUFFER);return FALSE;}
        std::memcpy(data,redirect,n+sizeof(wchar_t));*size=n;return TRUE;
    };
    h.WinHttpCloseHandle=[](HINTERNET)->BOOL{++closed;return TRUE;};
    return h.check();
}
}
int main(int argc,char** argv){
    poll(false);assert(status().state==State::Idle && !noticePending());
    if (argc==2 && !std::strcmp(argv[1],"--live")) {
        for(int i=0;i<2000;++i){
            poll(true);
            if(status().state!=State::Checking)break;
            Sleep(10);
        }
        printf("GitHub HEAD state %d, tag %s, error %lu\n",int(status().state),status().tag,status().error);
        return (status().state==State::Available || status().state==State::Current)?0:2;
    }
    auto check=[](Text url) {return compareLocation(url,"v1.2.0 RC1");};
    for (auto tag:{L"/zworksvi/viewpoint/releases/tag/v.1.1.5",L"/zworksvi/viewpoint/releases/tag/v1.1.5",
                  L"/zworksvi/viewpoint/releases/tag/1.1.5",L"/zworksvi/viewpoint/releases/tag/VIewpoint_v.1.1.5"}) {
        const auto same=compareLocation(tag,"v.1.1.5");
        assert(same.state==State::Current && !std::strcmp(same.tag,"v.1.1.5"));
        assert(compareLocation(tag,"v1.1.4").state==State::Available);
    }
    assert(compareLocation(L"/zworksvi/viewpoint/releases/tag/v1.1.0","v.1.1.5").state==State::Current);
    assert(compareLocation(L"/zworksvi/viewpoint/releases/tag/v.1.1.6","v.1.1.5").state==State::Available);
    assert(compareLocation(L"/zworksvi/viewpoint/releases/tag/v1.1.10","v.1.1.5").state==State::Available);
    assert(compareLocation(L"/zworksvi/viewpoint/releases/tag/v.1.1.5","v1.2.0 RC1").state==State::Current);
    assert(compareLocation(L"/zworksvi/viewpoint/releases/tag/v1.1.0").state==State::Current);
    redirect=L"https://github.com/zWorksVI/VIewpoint/releases/tag/v.1.1.5";
    assert(simulate(302).state==State::Current);
    redirect=L"https://github.com/zWorksVI/VIewpoint/releases/tag/v1.3.0";
    assert(compareLocation(L"/zworksvi/viewpoint/releases/tag/v1.2.0","v1.2.0").state==State::Current);
    assert(compareLocation(L"/zworksvi/viewpoint/releases/tag/v1.2.1","v1.2.0").state==State::Available);
    assert(check(L"/zworksvi/viewpoint/releases/tag/v1.1.99").state==State::Current);
    assert(check(L"/zworksvi/viewpoint/releases/tag/v0.99.99").state==State::Current);
    assert(check(L"/zworksvi/viewpoint/releases/tag/v1.2.0").state==State::Available);
    assert(check(L"/zworksvi/viewpoint/releases/tag/1.10.0").state==State::Available);
    assert(check(L"/zworksvi/viewpoint/releases/tag/VIewpoint-v2.0.0").state==State::Available);
    assert(check(L"/zworksvi/viewpoint/releases/tag/VIewpoint%20v1.2.1").state==State::Available);
    for(auto invalid:{L"",L"/zworksvi/viewpoint/releases/tag/v..1.1.5",L"/zworksvi/viewpoint/releases/tag/.1.1.5",L"/zworksvi/viewpoint/releases/tag/v1.3.0-rc1",L"https://github.com.invalid/zworksvi/viewpoint/releases/tag/v9.0.0",
        L"/zworksvi/viewpoint/releases/tag/v9.0",L"/zworksvi/viewpoint/releases/tag/v9.0.0/x",
        L"/zworksvi/viewpoint/releases/tag/v123456789.0.0",L"/other/viewpoint/releases/tag/v9.9.9"})
        assert(compareLocation(invalid).state==State::Unavailable);
    for(DWORD response:{0,200,403,404,429,500}) {
        auto r=simulate(response);
        assert(r.state==State::Unavailable && r.error==(response?response:ERROR_WINHTTP_TIMEOUT));
        assert(closed==3 && sent==1);
    }
    auto ok=simulate(302);
    assert(ok.state==compareLocation(redirect).state && !std::strcmp(ok.tag,"v.1.3.0") && closed==3 && sent==1);
    result.state=State::Checking;mailbox.set(compareLocation(redirect,"v1.2.0"));
    poll(false);assert(!noticePending());
    poll(true);assert(noticePending());markNotified();
    for(int i=0;i<1000;++i){poll(true);assert(!noticePending());}
    puts("OK GitHub HEAD, stable versions, RC handoff, invalid tags, HTTP errors, timeout, opt-out, one notice");
}
