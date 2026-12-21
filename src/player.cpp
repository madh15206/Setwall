// Windows Media Foundation in HWND rendering mode. No application frame loop.
#include "shared.h"
#include "desktop.h"
#include <mfapi.h>
#include <mfmediaengine.h>
#include <shlwapi.h>
#include <oleauto.h>
#include <stdlib.h>

static IMFMediaEngine* engine;
static IMFMediaEngineEx* extended;
static HWND surface;
static DesktopSite desktop;
static bool ready,held,shown;
static DWORD failCode;
static DWORD sampledFrames;
static ULONGLONG samplingStart;
static int frameCount(DWORD& out) {
    PROPVARIANT v={};
    HRESULT hr=extended->GetStatistics(MF_MEDIA_ENGINE_STATISTIC_FRAMES_RENDERED,&v);
    bool ok=SUCCEEDED(hr) && v.vt==VT_UI4;
    if(ok)out=v.ulVal;
    PropVariantClear(&v);
    return ok;
}
static void wakeSample() {
    sampledFrames=0;
    if(extended)frameCount(sampledFrames);
    samplingStart=GetTickCount64();
    SetTimer(surface,2,32,nullptr);
}
static void reveal() {
    if(shown)return;
    shown=desktop.reveal(surface);
    if(!shown){failCode=NO_DESKTOP;PostQuitMessage(1);}
}

static void quitWith(DWORD code) {
    failCode=code ? code : VIDEO_ERROR;
    PostQuitMessage(1);
}

class Events final : public IMFMediaEngineNotify {
    LONG refs=1;
    HWND target;
public:
    explicit Events(HWND w) : target(w) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid,void** out) override {
        if(!out) return E_POINTER;
        *out=nullptr;
        if(iid!=__uuidof(IUnknown) && iid!=__uuidof(IMFMediaEngineNotify)) return E_NOINTERFACE;
        *out=static_cast<IMFMediaEngineNotify*>(this); AddRef(); return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override {return InterlockedIncrement(&refs);}
    ULONG STDMETHODCALLTYPE Release() override {
        LONG n=InterlockedDecrement(&refs);
        if(!n){this->~Events(); HeapFree(GetProcessHeap(),0,this);}
        return n;
    }
    HRESULT STDMETHODCALLTYPE EventNotify(DWORD event,DWORD_PTR p1,DWORD p2) override {
        switch(event) {
        case MF_MEDIA_ENGINE_EVENT_NOTIFYSTABLESTATE: SetEvent((HANDLE)p1); break;
        case MF_MEDIA_ENGINE_EVENT_ERROR:
        case MF_MEDIA_ENGINE_EVENT_STREAMRENDERINGERROR:
        case MF_MEDIA_ENGINE_EVENT_FIRSTFRAMEREADY:
        case MF_MEDIA_ENGINE_EVENT_PLAYING:
        case MF_MEDIA_ENGINE_EVENT_FORMATCHANGE:
        case MF_MEDIA_ENGINE_EVENT_LOADEDMETADATA:
            PostMessageW(target,VIDEO_EVENT,event,p2);break;
        }
        return S_OK;
    }
};
inline void* operator new(size_t,void* ptr) noexcept {return ptr;}

static void fit(HWND w) {
    if(!extended || !engine) return;
    RECT dst{};
    DWORD sw=0,sh=0;
    if(!GetClientRect(w,&dst) || dst.right<=0 || dst.bottom<=0 ||
       FAILED(engine->GetNativeVideoSize(&sw,&sh)) || !sw || !sh) return;
    double ratio=(double(sw)*dst.bottom)/(double(sh)*dst.right);
    MFVideoNormalizedRect src={0,0,1,1};
    if(ratio>1) {src.left=float((1-1/ratio)*0.5); src.right=1-src.left;}
    else {src.top=float((1-ratio)*0.5); src.bottom=1-src.top;}
    MFARGB black={0,0,0,255};
    HRESULT hr=extended->UpdateVideoStream(&src,&dst,&black);
    if(ready && FAILED(hr)) quitWith(hr);
}

static LRESULT CALLBACK videoProc(HWND w,UINT msg,WPARAM a,LPARAM b) {
    switch(msg) {
    case WM_NCHITTEST: return HTTRANSPARENT;
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps; BeginPaint(w,&ps); EndPaint(w,&ps);
        if(ready)fit(w);
        return 0;
    }
    case VIDEO_ORDER:
        if(shown && !desktop.maintain(w))quitWith(NO_DESKTOP);
        return 0;
    case VIDEO_HOLD: {
        // Keep the actual video window and last frame attached behind the icons.
        // The decoder can resume in place even if Explorer has not repainted yet.
        if(!engine || !ready)return 0;
        const bool hold=a!=0;
        if(held!=hold) {
            if(hold)KillTimer(w,2);else wakeSample();
            HRESULT hr=hold?engine->Pause():engine->Play();
            if(SUCCEEDED(hr)) {
                held=hold;
                if(!held)InvalidateRect(w,nullptr,FALSE);
            }
        }
        HWND host=FindWindowW(monitorClass,nullptr);
        if(host)PostMessageW(host,Q_HELD,GetCurrentProcessId(),held);
        return 0;
    }
    case VIDEO_EVENT:
        if(a==MF_MEDIA_ENGINE_EVENT_ERROR || a==MF_MEDIA_ENGINE_EVENT_STREAMRENDERINGERROR) {
            quitWith((DWORD)b);return 0;
        }
        if(a==MF_MEDIA_ENGINE_EVENT_FIRSTFRAMEREADY){fit(w);reveal();return 0;}
        if(a==MF_MEDIA_ENGINE_EVENT_PLAYING && !ready) {
            ready=true;
            KillTimer(w,1);
            fit(w);reveal();
            HWND host=FindWindowW(monitorClass,nullptr);
            if(!failCode && host)PostMessageW(host,Q_READY,GetCurrentProcessId(),(LPARAM)w);
        } else fit(w);
        return 0;
    case WM_TIMER:
        if(a==1 && !ready)quitWith(LOAD_TIMEOUT);
        if(a==2 && extended) {
            if(GetTickCount64()-samplingStart>4000 || held) {KillTimer(w,2);return 0;}
            DWORD rendered=0;
            if(ready && frameCount(rendered) && rendered!=sampledFrames) {
                KillTimer(w,2);
                HWND host=FindWindowW(monitorClass,nullptr);
                if(host)PostMessageW(host,Q_FRAME,GetCurrentProcessId(),0);
            }
        }
        // Some graphics drivers require a visible HWND before delivering events.
        if(a==3){KillTimer(w,3);reveal();}
        return 0;
    case WM_CLOSE: PostQuitMessage(0);return 0;
    case WM_DESTROY: if(!failCode)quitWith(NO_DESKTOP);return 0;
    }
    return DefWindowProcW(w,msg,a,b);
}

static HRESULT start(const wchar_t* path) {
    IMFMediaEngineClassFactory* factory=nullptr;
    IMFAttributes* attr=nullptr;
    HRESULT hr=CoCreateInstance(CLSID_MFMediaEngineClassFactory,nullptr,CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(&factory));
    if(FAILED(hr))return hr;
    void* storage=HeapAlloc(GetProcessHeap(),0,sizeof(Events));
    if(!storage){factory->Release();return E_OUTOFMEMORY;}
    Events* events=new(storage) Events(surface);
    hr=MFCreateAttributes(&attr,2);
    if(SUCCEEDED(hr))hr=attr->SetUnknown(MF_MEDIA_ENGINE_CALLBACK,events);
    if(SUCCEEDED(hr))hr=attr->SetUINT64(MF_MEDIA_ENGINE_PLAYBACK_HWND,(UINT64)surface);
    if(SUCCEEDED(hr)){
        hr=factory->CreateInstance(MF_MEDIA_ENGINE_REAL_TIME_MODE,attr,&engine);
        if(FAILED(hr))hr=factory->CreateInstance(0,attr,&engine);
    }
    if(attr)attr->Release();
    factory->Release();
    events->Release();
    if(FAILED(hr))return hr;
    hr=engine->QueryInterface(IID_PPV_ARGS(&extended));
    wchar_t uri[2048];DWORD length=ARRAYSIZE(uri);
    if(SUCCEEDED(hr))hr=UrlCreateFromPathW(path,uri,&length,0);
    if(FAILED(hr))return hr;
    BSTR source=SysAllocString(uri);
    if(!source)return E_OUTOFMEMORY;
    hr=engine->SetLoop(TRUE);
    if(SUCCEEDED(hr))hr=engine->SetMuted(TRUE);
    if(SUCCEEDED(hr))hr=engine->SetSource(source);
    SysFreeString(source);
    if(SUCCEEDED(hr)){wakeSample();hr=engine->Play();}
    return hr;
}

int wmain(int argc,wchar_t** argv) {
    if(argc!=2 || !FindWindowW(monitorClass,nullptr))return NO_FILE;
    SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOOPENFILEERRORBOX|SEM_NOGPFAULTERRORBOX);
    desktop=desktopLayer();
    HWND parent=desktop.parent;
    if(!parent)return NO_DESKTOP;
    WNDCLASSW cls={};
    cls.hInstance=GetModuleHandleW(nullptr);
    cls.lpszClassName=videoClass;
    cls.lpfnWndProc=videoProc;
    if(!RegisterClassW(&cls))return WINDOW_ERROR;
    POINT pt={0,0};
    ScreenToClient(parent,&pt);
    surface=CreateWindowExW(desktop.exStyle(),videoClass,L"",
        desktop.style(),pt.x,pt.y,GetSystemMetrics(SM_CXSCREEN),
        GetSystemMetrics(SM_CYSCREEN),parent,nullptr,cls.hInstance,nullptr);
    if(!surface)return WINDOW_ERROR;
    if(!desktop.prepare(surface)){DestroyWindow(surface);return NO_DESKTOP;}
    SetTimer(surface,3,420,nullptr);
    HRESULT hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    if(FAILED(hr))return (int)hr;
    hr=MFStartup(MF_VERSION);
    if(FAILED(hr)){CoUninitialize();return (int)hr;}
    SetTimer(surface,1,15000,nullptr);
    hr=start(argv[1]);
    if(FAILED(hr))failCode=(DWORD)hr;
    else {
        MSG m;
        while(GetMessageW(&m,nullptr,0,0)>0) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
    }
    DWORD result=failCode;
    ready=false;
    if(engine)engine->Shutdown();
    if(extended){extended->Release();extended=nullptr;}
    if(engine){engine->Release();engine=nullptr;}
    if(IsWindow(surface))DestroyWindow(surface);
    MFShutdown();CoUninitialize();
    return (int)result;
}
