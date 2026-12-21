#pragma once
#include <wchar.h>
// Pure policy functions, independent of Win32 and Media Foundation.
enum class View { Visible, Maximized, Capture, Fullscreen };
enum class Action { Play, Hold, Unload, Park };
inline bool asciiEqual(const wchar_t* a,const wchar_t* lower) {
    while(*a && *lower) {
        wchar_t ch=*a++;
        if(ch>=L'A' && ch<=L'Z')ch+=L'a'-L'A';
        if(ch!=*lower++)return false;
    }
    return !*a && !*lower;
}
inline bool isCapture(const wchar_t* image) {
    return asciiEqual(image,L"screenclippinghost.exe") || asciiEqual(image,L"screensketch.exe") ||
           asciiEqual(image,L"snippingtool.exe") || asciiEqual(image,L"shellexperiencehost.exe") ||
           asciiEqual(image,L"snippingtoolhost.exe");
}
inline bool isBrowser(const wchar_t* image) {
    const wchar_t* const names[]={L"chrome.exe",L"msedge.exe",L"firefox.exe",L"brave.exe",
        L"vivaldi.exe",L"opera.exe",L"browser.exe",L"zen.exe",L"arc.exe",L"librewolf.exe"};
    for(auto name:names)if(asciiEqual(image,name))return true;
    return false;
}
inline View classify(int x,int y,int right,int bottom,int mx,int my,int mr,int mb,
                     bool maximized,bool primary,const wchar_t* image) {
    if(isCapture(image))return View::Capture;
    const bool full=x<=mx+2 && y<=my+2 && right>=mr-2 && bottom>=mb-2;
    if(full && !isBrowser(image))return View::Fullscreen;
    if(primary && (maximized || full))return View::Maximized;
    return View::Visible;
}
// Capture keeps the previous action. Preserve the existing fullscreen game
// policy even on a secondary display. All other modes depend on coverage.
inline View decideView(View focused,bool primaryCovered) {
    if(focused==View::Capture || focused==View::Fullscreen)return focused;
    return primaryCovered?View::Maximized:View::Visible;
}
// A brief foreground overlay must never tear down the renderer. Confirm
// unknown fullscreen windows before releasing GPU resources for a game.
struct Transitions {
    unsigned long long since=0,window=0;
    Action previous=Action::Play;
    unsigned long long coveredSince=0;
    bool covering=false;
    Action next(View view,unsigned long long id,unsigned long long now) {
        if(view!=View::Fullscreen) {
            window=0;
            if(view==View::Capture)return previous;
            if(view==View::Visible) {
                covering=false;
                return previous=Action::Play;
            }
            if(!covering){coveredSince=now;covering=true;}
            if(previous==Action::Unload || previous==Action::Park || now-coveredSince>=1200)
                return previous=Action::Park;
            return previous=Action::Hold;
        }
        covering=false;
        if(previous==Action::Park)return previous=Action::Unload;
        if(window!=id) {window=id;since=now;}
        if(previous==Action::Unload || now-since>=1500)return previous=Action::Unload;
        return previous=Action::Hold;
    }
};
inline double systemPercent(unsigned long long ticks100ns,
                            unsigned long long elapsedMs,unsigned logicalCpus) {
    return (elapsedMs && logicalCpus) ? double(ticks100ns)/(100.0*elapsedMs*logicalCpus) : 0;
}
