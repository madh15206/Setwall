#pragma once
#include "coverage.h"
#include <dwmapi.h>

// One pass over visible application windows. If Explorer's icon host is
// encountered first, windows underneath it cannot obscure the wallpaper.
struct CoverageScan {
    DesktopCoverage uncovered;
    HWND excluding;
    DWORD shell;
    explicit CoverageScan(Box work, HWND skip)
        :uncovered(work),excluding(skip),shell(windowPid(GetShellWindow())){}
};
static bool shellClass(const wchar_t* name) {
    return !wcscmp(name,L"Progman") || !wcscmp(name,L"WorkerW") ||
           !wcscmp(name,L"Shell_TrayWnd") || !wcscmp(name,L"Shell_SecondaryTrayWnd") ||
           !wcscmp(name,L"MultitaskingViewFrame") || !wcscmp(name,L"#32768") ||
           !wcscmp(name,L"tooltips_class32") || !wcscmp(name,L"DesktopWindowXamlSource") ||
           !wcscmp(name,videoClass) || !wcscmp(name,monitorClass);
}
static bool opaqueWindow(HWND w,LONG_PTR style) {
    if(style & WS_EX_TRANSPARENT)return false;
    if(!(style & WS_EX_LAYERED))return true;
    DWORD flags=0; BYTE alpha=0;
    return GetLayeredWindowAttributes(w,nullptr,&alpha,&flags) &&
           (flags & LWA_ALPHA) && !(flags & LWA_COLORKEY) && alpha==255;
}
static BOOL CALLBACK subtractWindow(HWND w,LPARAM arg) {
    auto& scan=*reinterpret_cast<CoverageScan*>(arg);
    if(w==scan.excluding)return TRUE;
    WindowFacts f={};
    f.visible=IsWindowVisible(w)!=FALSE;
    if(!f.visible)return TRUE;
    f.minimized=IsIconic(w)!=FALSE;
    if(f.minimized)return TRUE;
    wchar_t name[128]={};
    if(!GetClassNameW(w,name,ARRAYSIZE(name)))return TRUE;
    f.shell=shellClass(name);
    if(f.shell) {
        if((!wcscmp(name,L"Progman") || !wcscmp(name,L"WorkerW")) &&
           scan.shell && windowPid(w)==scan.shell &&
           FindWindowExW(w,nullptr,L"SHELLDLL_DefView",nullptr))return FALSE;
        return TRUE;
    }
    LONG_PTR style=GetWindowLongPtrW(w,GWL_EXSTYLE);
    f.utility=(style & (WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE))!=0;
    if(f.utility || (GetWindowLongPtrW(w,GWL_STYLE)&WS_CHILD))return TRUE;
    f.opaque=opaqueWindow(w,style);
    if(!f.opaque)return TRUE;
    DWORD cloaked=0;
    if(FAILED(DwmGetWindowAttribute(w,DWMWA_CLOAKED,&cloaked,sizeof(cloaked))))return TRUE;
    f.cloaked=cloaked!=0;
    if(!countsAsCover(f))return TRUE;
    RECT r={};
    // GetWindowRect includes invisible sizing borders, which could fill
    // real gaps between tiled windows. Use the compositor's frame instead.
    if(FAILED(DwmGetWindowAttribute(w,DWMWA_EXTENDED_FRAME_BOUNDS,&r,sizeof(r))))return TRUE;
    return scan.uncovered.add({r.left,r.top,r.right,r.bottom})==Cover::Exposed;
}
static Cover primaryCoverage(HWND skip) {
    POINT origin={0,0};
    MONITORINFO mi={sizeof(mi)};
    if(!GetMonitorInfoW(MonitorFromPoint(origin,MONITOR_DEFAULTTOPRIMARY),&mi))return Cover::Exposed;
    RECT r=mi.rcWork;
    CoverageScan scan({r.left,r.top,r.right,r.bottom},skip);
    EnumWindows(subtractWindow,reinterpret_cast<LPARAM>(&scan));
    return scan.uncovered.state();
}
