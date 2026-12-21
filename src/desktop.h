#pragma once
#include "shared.h"
#include "layout.h"

// Both processes place their own child HWNDs. Never change Explorer styles,
// move its windows, or fall back to a top-level view covering the desktop.
struct DesktopSite {
    HWND parent=nullptr;
    HWND icons=nullptr;              // non-null on a raised desktop
    explicit operator bool() const {return parent!=nullptr;}
    Layout mode() const {return !parent?Layout::Missing:icons?Layout::Raised:Layout::Classic;}
    DWORD exStyle() const {
        return WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|(icons?WS_EX_LAYERED:0);
    }
    DWORD style() const {
        return WS_CHILD|WS_CLIPCHILDREN|(icons?0:WS_CLIPSIBLINGS);
    }
    bool usable() const {
        if(!parent || !IsWindow(parent))return false;
        if(!icons)return !FindWindowExW(parent,nullptr,L"SHELLDLL_DefView",nullptr);
        return GetParent(icons)==parent &&
            FindWindowExW(parent,nullptr,L"SHELLDLL_DefView",nullptr)==icons;
    }
    bool prepare(HWND w) const {
        if(!w || !usable() || GetParent(w)!=parent)return false;
        if(!icons)return true;
        // Win11's icon layer is itself a child of the same window. Keep
        // SetWall below it and above the shell's own wallpaper.
        return SetLayeredWindowAttributes(w,0,255,LWA_ALPHA)!=FALSE &&
            SetWindowPos(w,icons,0,0,0,0,SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE)!=FALSE;
    }
    bool reveal(HWND w) const {
        if(!usable() || GetParent(w)!=parent)return false;
        return SetWindowPos(w,icons?icons:HWND_TOP,0,0,0,0,
            SWP_NOACTIVATE|SWP_SHOWWINDOW|SWP_NOMOVE|SWP_NOSIZE)!=FALSE;
    }
    bool maintain(HWND w) const {
        if(!usable() || GetParent(w)!=parent)return false;
        if(!icons || !IsWindowVisible(w) || GetWindow(w,GW_HWNDPREV)==icons)return true;
        return SetWindowPos(w,icons,0,0,0,0,SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE)!=FALSE;
    }
};

static DWORD windowPid(HWND w) {
    DWORD id=0;
    if(w)GetWindowThreadProcessId(w,&id);
    return id;
}
static bool hasExtendedStyle(HWND w,LONG_PTR flag) {
    return w && (GetWindowLongPtrW(w,GWL_EXSTYLE)&flag)!=0;
}
struct ClassicSearch { DWORD shell; HWND result; };
static BOOL CALLBACK findClassic(HWND host,LPARAM param) {
    auto& search=*(ClassicSearch*)param;
    if(windowPid(host)!=search.shell)return TRUE;
    HWND icons=FindWindowExW(host,nullptr,L"SHELLDLL_DefView",nullptr);
    if(!icons || windowPid(icons)!=search.shell)return TRUE;
    HWND w=host;
    while((w=FindWindowExW(nullptr,w,L"WorkerW",nullptr))!=nullptr) {
        if(windowPid(w)!=search.shell || !IsWindowVisible(w) ||
           FindWindowExW(w,nullptr,L"SHELLDLL_DefView",nullptr))continue;
        RECT r={};
        if(!GetWindowRect(w,&r) || r.left>0 || r.top>0 ||
           r.right<GetSystemMetrics(SM_CXSCREEN) || r.bottom<GetSystemMetrics(SM_CYSCREEN))continue;
        search.result=w;
        return FALSE;
    }
    return TRUE;
}

static DesktopSite inspectDesktop() {
    DWORD shell=windowPid(GetShellWindow());
    if(!shell)return {};
    HWND prog=FindWindowW(L"Progman",nullptr);
    if(windowPid(prog)!=shell)return {};
    HWND icons=FindWindowExW(prog,nullptr,L"SHELLDLL_DefView",nullptr);
    HWND worker=FindWindowExW(prog,nullptr,L"WorkerW",nullptr);
    bool raised=hasExtendedStyle(prog,WS_EX_NOREDIRECTIONBITMAP);
    ClassicSearch classic={shell,nullptr};
    if(!raised)EnumWindows(findClassic,(LPARAM)&classic);
    Layout mode=chooseLayout({true,windowPid(icons)==shell,windowPid(worker)==shell,
        raised,hasExtendedStyle(icons,WS_EX_LAYERED),classic.result!=nullptr});
    if(mode==Layout::Raised)return {prog,icons};
    if(mode==Layout::Classic)return {classic.result,nullptr};
    return {};
}

static DesktopSite desktopLayer() {
    DWORD shell=windowPid(GetShellWindow());
    HWND prog=FindWindowW(L"Progman",nullptr);
    if(!shell || windowPid(prog)!=shell)return {};
    DesktopSite site=inspectDesktop();
    if(site.mode()==Layout::Classic)return site;
    bool raised=site.icons || hasExtendedStyle(prog,WS_EX_NOREDIRECTIONBITMAP);
    // On newer Explorer the hierarchy can already exist while the icon
    // surface is still opaque. Ask for the split even on this path.
    auto request=[&](WPARAM a,LPARAM b){
        if(windowPid(prog)!=shell)return;
        DWORD_PTR result=0;
        SendMessageTimeoutW(prog,0x052C,a,b,SMTO_ABORTIFHUNG|SMTO_BLOCK,700,&result);
    };
    if(!raised) {
        request(0,0);
        Sleep(60);
        site=inspectDesktop();
        if(site.mode()==Layout::Classic)return site;
    }
    request(0xD,0);request(0xD,1);
    for(int i=0;i<5;i++) {
        site=inspectDesktop();
        if(site)return site;
        Sleep(50);
    }
    if(raised)request(0,0);
    return inspectDesktop();
}
