// Native controller and monitor. This process never loads the video engine.
#include "shared.h"
#include "policy.h"
#include "input_path.h"
#include "conversion.h"
#include <psapi.h>
#include <wtsapi32.h>
#include <stdio.h>
#include <stdlib.h>
#include <io.h>
#include <conio.h>
#include <fcntl.h>

static wchar_t exe[MAX_PATH],bin[MAX_PATH],video[MAX_PATH],cache[MAX_PATH],selection[MAX_PATH];
static bool exists(const wchar_t* name) {
    DWORD a=GetFileAttributesW(name);
    return a!=INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}
static int error(const wchar_t* msg) { wprintf(L"SetWall: %ls\n",msg);return 1; }
static bool initPaths() {
    wchar_t home[MAX_PATH],root[MAX_PATH];
    DWORD n=GetModuleFileNameW(nullptr,exe,MAX_PATH);
    if(!n||n>=MAX_PATH)return false;
    wcscpy(bin,exe);
    wchar_t* p=wcsrchr(bin,L'\\');
    if(!p)return false;
    *p=0;
    n=GetEnvironmentVariableW(L"LOCALAPPDATA",home,MAX_PATH);
    if(!n||n>=MAX_PATH || !fmt(root,L"%ls\\SetWall",home) ||
       !fmt(cache,L"%ls\\Cache",root) || !fmt(selection,L"%ls\\current.txt",root) ||
       !fmt(video,L"%ls\\setwall-video.exe",bin))return false;
    CreateDirectoryW(root,nullptr);
    return CreateDirectoryW(cache,nullptr)||GetLastError()==ERROR_ALREADY_EXISTS;
}
static bool readSelection(wchar_t (&path)[MAX_PATH]) {
    wchar_t key[18]={};
    HANDLE f=CreateFileW(selection,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,
                          nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE)return false;
    DWORD bytes=0;
    bool ok=ReadFile(f,key,sizeof(key)-sizeof(wchar_t),&bytes,nullptr) && bytes==32;
    CloseHandle(f);
    return ok && wcsspn(key,L"0123456789abcdef")==16 &&
           fmt(path,L"%ls\\%ls.mp4",cache,key) && exists(path);
}
static bool writeSelection(const wchar_t* key) {
    wchar_t temp[MAX_PATH];
    if(!fmt(temp,L"%ls.new",selection))return false;
    HANDLE f=CreateFileW(temp,GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE)return false;
    DWORD bytes=0;
    bool ok=WriteFile(f,key,32,&bytes,nullptr)&&bytes==32;
    CloseHandle(f);
    if(ok && MoveFileExW(temp,selection,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return true;
    DeleteFileW(temp);
    return false;
}
static uint64_t fileKey(const wchar_t* path,const WIN32_FILE_ATTRIBUTE_DATA& a,
                        media::Size box,media::Rate rate) {
    // Cache identity only. Include the output profile version and source metadata.
    uint64_t h=14695981039346656037ULL;
    auto add=[&](uint32_t x){h=(h^x)*1099511628211ULL;};
    add(4);add(box.w);add(box.h);add(rate.num);add(rate.den);
    for(;*path;path++)add(*path);
    add(a.nFileSizeLow);add(a.nFileSizeHigh);
    add(a.ftLastWriteTime.dwHighDateTime);add(a.ftLastWriteTime.dwLowDateTime);
    return h;
}
static bool spawn(const wchar_t* app,wchar_t* command,DWORD flags,PROCESS_INFORMATION& pi) {
    STARTUPINFOW si={};si.cb=sizeof(si);
    return CreateProcessW(app,command,nullptr,nullptr,FALSE,flags,nullptr,bin,&si,&pi)!=FALSE;
}
static const wchar_t probeCommand[]=
    L"\"%ls\" -v error -protocol_whitelist file -select_streams V:0 "
    L"-show_entries stream=width,height,avg_frame_rate,r_frame_rate:stream_side_data=rotation "
    L"-of default=noprint_wrappers=1 -o \"%ls\" \"%ls\"";

// Use a unique, bounded metadata file. No shell, user tags, inherited handles or network.
static bool inspectVideo(const wchar_t* path,media::Source& source) {
    wchar_t ffprobe[MAX_PATH],temp[MAX_PATH],cmd[2048];
    if(!fmt(ffprobe,L"%ls\\tools\\ffprobe.exe",bin) || !exists(ffprobe) ||
       wcslen(cache)>MAX_PATH-14 || !GetTempFileNameW(cache,L"swp",0,temp))return false;
    PROCESS_INFORMATION pi={};
    DWORD code=1;
    if(fmt(cmd,probeCommand,ffprobe,temp,path) &&
       spawn(ffprobe,cmd,CREATE_NO_WINDOW|BELOW_NORMAL_PRIORITY_CLASS,pi)) {
        CloseHandle(pi.hThread);
        if(WaitForSingleObject(pi.hProcess,20000)==WAIT_OBJECT_0)
            GetExitCodeProcess(pi.hProcess,&code);
        else {TerminateProcess(pi.hProcess,1);WaitForSingleObject(pi.hProcess,500);}
        CloseHandle(pi.hProcess);
    }
    bool ok=false;
    if(!code) {
        HANDLE f=CreateFileW(temp,GENERIC_READ,0,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(f!=INVALID_HANDLE_VALUE) {
            char data[2048]={};
            DWORD len=0;
            ok=ReadFile(f,data,sizeof(data),&len,nullptr) && len && len<sizeof(data)
                && !memchr(data,0,len) && media::parseProbe(data,source);
            CloseHandle(f);
        }
    }
    DeleteFileW(temp);
    return ok;
}

static void printRate(media::Rate rate) {
    if(rate.num%rate.den)wprintf(L"%.3f fps",rate.fps());
    else wprintf(L"%u fps",rate.num/rate.den);
}

static int pick(unsigned count) {
    if(count==1) {wprintf(L"  (only choice)\n");return 0;}
    wprintf(L"  [Q] Cancel\nPress a number: ");
    fflush(stdout);
    DWORD mode;
    const bool console=GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE),&mode)!=FALSE;
    for(;;) {
        int key=console?_getch():getchar();
        if(console && (key==0 || key==224)){_getch();continue;}
        if(key=='\n'||key=='\r')continue;
        int i=media::keyIndex(key,count);
        if(i==-2){wprintf(L"\nCancelled. Your wallpaper is unchanged.\n");return -1;}
        if(i>=0){wprintf(L"%d\n",i+1);return i;}
        if(!console){error(L"Invalid choice. Your wallpaper is unchanged.");return -1;}
        wprintf(L"\nChoose 1-%u or Q to cancel: ",count);
        fflush(stdout);
    }
}

static bool chooseProfile(media::Source source,media::Size& box,media::Rate& rate) {
    media::Choices choices=media::choices(source);
    wprintf(L"Source: %ux%u at ",source.size.w,source.size.h);
    printRate(source.rate);
    wprintf(L"\nFrame rate   ");
    for(unsigned i=0;i<choices.rateCount;++i) {
        if(choices.rateCount>1)wprintf(L"[%u] ",i+1);
        printRate(choices.rates[i]);wprintf(L"  ");
    }
    int f=pick(choices.rateCount);
    if(f<0)return false;
    rate=choices.rates[f];
    wprintf(L"Resolution   ");
    for(unsigned i=0;i<choices.sizeCount;++i) {
        auto size=choices.sizes[i];
        if(choices.sizeCount>1)wprintf(L"[%u] ",i+1);
        unsigned shortSide=size.w<size.h?size.w:size.h;
        if(shortSide==720 || shortSide==1080 || shortSide==1440 || shortSide==2160)
            wprintf(L"%up  ",shortSide);
        else wprintf(L"%ux%u  ",size.w,size.h);
    }
    int s=pick(choices.sizeCount);
    if(s<0)return false;
    box=choices.sizes[s];
    wprintf(L"High quality  |  up to %ux%u at ",box.w,box.h);
    printRate(rate);
    wprintf(L"  |  Lanczos, CRF 15, slow preset\n");
    return true;
}

static const wchar_t encodeCommand[]=
    L"\"%ls\" -hide_banner -loglevel error -stats -nostdin -y -xerror "
    L"-filter_threads 2 -threads 2 -protocol_whitelist file -i \"%ls\" "
    L"-map 0:V:0 -an -sn -dn -map_metadata -1 -map_chapters -1 "
    L"-vf \"fps=fps=%u/%u,scale=w='min(iw,%u)':h='min(ih,%u)':"
    L"force_original_aspect_ratio=decrease:force_divisible_by=2:flags=lanczos+accurate_rnd,setsar=1\" "
    L"-c:v libx264 -preset slow -crf 15 -refs 3 -threads 2 -pix_fmt yuv420p "
    L"-g 48 -movflags +faststart -abort_on empty_output \"%ls\"";

// Resolve Windows' Downloads known folder only for import commands.
// Keep Shell and COM libraries out of the long-lived monitor.
static bool downloadsDirectory(wchar_t (&dir)[MAX_PATH]) {
    constexpr GUID downloads={0x374de290,0x123f,0x4565,{0x91,0x64,0x39,0xc4,0x92,0x5e,0x46,0x7b}};
    using GetFolder=HRESULT (WINAPI*)(const GUID&,DWORD,HANDLE,PWSTR*);
    using FreeMem=void (WINAPI*)(void*);
    HMODULE shell=LoadLibraryExW(L"shell32.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    HMODULE ole=LoadLibraryExW(L"ole32.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    bool ok=false;
    if(shell && ole) {
        FARPROC getProc=GetProcAddress(shell,"SHGetKnownFolderPath");
        FARPROC releaseProc=GetProcAddress(ole,"CoTaskMemFree");
        GetFolder get=nullptr;FreeMem release=nullptr;
        static_assert(sizeof(get)==sizeof(getProc) && sizeof(release)==sizeof(releaseProc));
        memcpy(&get,&getProc,sizeof(get));
        memcpy(&release,&releaseProc,sizeof(release));
        PWSTR value=nullptr;
        if(get && release && SUCCEEDED(get(downloads,0,nullptr,&value)) && value && *value)
            ok=SUCCEEDED(StringCchCopyW(dir,MAX_PATH,value));
        if(value && release)release(value);
    }
    if(ole)FreeLibrary(ole);
    if(shell)FreeLibrary(shell);
    if(ok)return true;
    wchar_t home[MAX_PATH];
    DWORD n=GetEnvironmentVariableW(L"USERPROFILE",home,MAX_PATH);
    return n && n<MAX_PATH && fmt(dir,L"%ls\\Downloads",home);
}

static bool prepare(const wchar_t* arg,wchar_t (&key)[17]) {
    wchar_t path[MAX_PATH],out[MAX_PATH],temp[MAX_PATH],ff[MAX_PATH],cmd[4096];
    wchar_t downloads[MAX_PATH]={},candidate[MAX_PATH]={};
    bool simple=bareName(arg);
    if(simple && downloadsDirectory(downloads))
        arg=preferDownload(arg,downloads,candidate,exists);
    DWORD n=GetFullPathNameW(arg,MAX_PATH,path,nullptr);
    WIN32_FILE_ATTRIBUTE_DATA info={};
    if(!n||n>=MAX_PATH || wcschr(path,L'"') || path[1]!=L':' ||
       !GetFileAttributesExW(path,GetFileExInfoStandard,&info) ||
       (info.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)) {
        if(simple && arg!=candidate){
            error(L"Video not found in Downloads or the current folder. Check the filename and extension.");
            return false;
        }
        error(L"Choose an existing local video. Quote paths containing spaces and keep paths under 260 characters.");return false;
    }
    const wchar_t *ext=wcsrchr(path,L'.');
    if(!ext || (_wcsicmp(ext,L".mp4") && _wcsicmp(ext,L".m4v") &&
       _wcsicmp(ext,L".mov") && _wcsicmp(ext,L".webm") && _wcsicmp(ext,L".mkv"))) {
        error(L"Use MP4, M4V, MOV, MKV or WebM.");return false;
    }
    media::Source source={};
    if(!inspectVideo(path,source)) {
        error(L"Cannot read the video size or frame rate. Check the file and run setwall doctor. Your wallpaper is unchanged.");
        return false;
    }
    media::Size box={};
    media::Rate rate={};
    if(!chooseProfile(source,box,rate))return false;
    if(!fmt(key,L"%016llx",fileKey(path,info,box,rate)) || !fmt(out,L"%ls\\%ls.mp4",cache,key) ||
       !fmt(temp,L"%ls\\%ls.part.mp4",cache,key) || !fmt(ff,L"%ls\\tools\\ffmpeg.exe",bin)){
        error(L"Cache path is too long.");return false;
    }
    if(exists(out)){wprintf(L"Using cached video.\n");return true;}
    if(!exists(ff)){error(L"Missing ffmpeg.exe. Run Install.cmd again.");return false;}
    // All input names are passed directly to CreateProcess, never to a shell.
    // No network protocols, no audio, no extra tracks, no embedded chapters.
    if(!fmt(cmd,encodeCommand,ff,path,rate.num,rate.den,box.w,box.h,temp))return false;
    wprintf(L"Preparing a silent H.264 copy. Wait for completion.\n");
    fflush(stdout);
    PROCESS_INFORMATION pi={};
    if(!spawn(ff,cmd,BELOW_NORMAL_PRIORITY_CLASS,pi)) {
        error(L"Could not run FFmpeg. Check the installation.");return false;
    }
    CloseHandle(pi.hThread);
    WaitForSingleObject(pi.hProcess,INFINITE);
    DWORD result=1;GetExitCodeProcess(pi.hProcess,&result);CloseHandle(pi.hProcess);
    if(result || !MoveFileExW(temp,out,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(temp);error(L"Conversion failed. Check the file and available disk space. Your previous selection is unchanged.");return false;
    }
    return true;
}

#include "preview.h"
#include "visibility.h"
static HWND monitor;
static DWORD lastWake=MAXDWORD,parks;
static ULONGLONG wakeStart,skipUntil,rescanAt;
static HWND minimizing,lastForeground;
static Cover desktopCover=Cover::Exposed;
static bool eventsPending;
static UINT checkMs;
static void changeCheck(UINT next) {
    if(checkMs!=next && SetTimer(monitor,1,next,nullptr))checkMs=next;
}
static HANDLE job;
static PROCESS_INFORMATION child={};
static bool manual,locked,screenOff,playing,closing;
static DWORD failure;
static State state=OFF;
static ULONGLONG retryAt,startedAt;
static int lostCount;
static UINT taskbarCreated;
static const GUID displayState={0x6fe69556,0x704a,0x47a0,{0x8f,0x24,0xc2,0x8d,0x93,0x6f,0xda,0x47}};

static Transitions policy;
static HWND playerWindow;
static bool held,requestedHold,raisedPlayer;
static ULONGLONG checkLayerAt;
static DWORD launches,holds,fullUnloads;
static int screenW,screenH,originX,originY;

static bool geometryChanged() {
    const int w=GetSystemMetrics(SM_CXSCREEN),h=GetSystemMetrics(SM_CYSCREEN);
    const int x=GetSystemMetrics(SM_XVIRTUALSCREEN),y=GetSystemMetrics(SM_YVIRTUALSCREEN);
    const bool changed=screenW!=w || screenH!=h || originX!=x || originY!=y;
    screenW=w;screenH=h;originX=x;originY=y;
    return changed;
}
static View foreground(HWND w) {
    if(!w || w==GetShellWindow() || w==GetDesktopWindow() || IsIconic(w) || !IsWindowVisible(w))
        return View::Visible;
    wchar_t name[100]={};
    GetClassNameW(w,name,ARRAYSIZE(name));
    if(shellClass(name))return View::Visible;
    MONITORINFO mi={sizeof(mi)}; RECT r;
    if(!GetMonitorInfoW(MonitorFromWindow(w,MONITOR_DEFAULTTONEAREST),&mi) || !GetWindowRect(w,&r))
        return View::Visible;
    RECT m=mi.rcMonitor;
    const RECT work=mi.rcWork;
    const bool fillsWork=r.left<=work.left+2 && r.top<=work.top+2 &&
                         r.right>=work.right-2 && r.bottom>=work.bottom-2;
    const bool zoomed=IsZoomed(w)!=FALSE || fillsWork;
    const bool primary=(mi.dwFlags&MONITORINFOF_PRIMARY)!=0;
    View base=classify(r.left,r.top,r.right,r.bottom,m.left,m.top,m.right,m.bottom,
                       zoomed,primary,L"");
    if(base==View::Visible)return base;
    // Only inspect the executable name of the covering foreground window.
    // No window titles, screenshots or paths are recorded.
    wchar_t path[1024]={}; DWORD pid=0,len=ARRAYSIZE(path);
    GetWindowThreadProcessId(w,&pid);
    static DWORD cachedPid;
    static HWND cachedWindow;
    static bool capture,browser;
    if(cachedPid!=pid || cachedWindow!=w || !pid) {
        HANDLE proc=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
        if(proc) {
            if(!QueryFullProcessImageNameW(proc,0,path,&len))path[0]=0;
            CloseHandle(proc);
        }
        const wchar_t* last=wcsrchr(path,L'\\');
        const wchar_t* image=last?last+1:path;
        cachedPid=pid;cachedWindow=w;capture=isCapture(image);browser=isBrowser(image);
    }
    if(capture)return View::Capture;
    // With an auto-hidden taskbar, the outer rectangle of a maximized
    // standard window can extend beyond the screen. Its client area is smaller.
    if(base==View::Fullscreen && zoomed) {
        RECT client={};
        if(GetClientRect(w,&client) && client.bottom+2<m.bottom-m.top)
            return primary?View::Maximized:View::Visible;
    }
    if(base==View::Fullscreen && browser)return primary?View::Maximized:View::Visible;
    if(base==View::Fullscreen) {
        DWORD cloak=0;
        if(!opaqueWindow(w,GetWindowLongPtrW(w,GWL_EXSTYLE)) ||
           (SUCCEEDED(DwmGetWindowAttribute(w,DWMWA_CLOAKED,&cloak,sizeof(cloak))) && cloak))
            return View::Visible;
    }
    return base;
}
static void clearChild() {
    CloseHandle(child.hProcess);
    child={};
    wakeStart=0;playing=false;playerWindow=nullptr;held=false;requestedHold=false;
}
static void unload() {
    if(!child.hProcess)return;
    PostThreadMessageW(child.dwThreadId,WM_QUIT,0,0);
    if(WaitForSingleObject(child.hProcess,1400)==WAIT_TIMEOUT) {
        // Only the exact child handle that we spawned, never an arbitrary PID.
        TerminateProcess(child.hProcess,0);
        WaitForSingleObject(child.hProcess,500);
    }
    clearChild();
}
static void launch() {
    wchar_t file[MAX_PATH],cmd[1024];
    if(!readSelection(file)||!exists(video)||!fmt(cmd,L"\"%ls\" \"%ls\"",video,file)) {
        failure=NO_FILE;return;
    }
    if(!spawn(video,cmd,CREATE_SUSPENDED|DETACHED_PROCESS|NORMAL_PRIORITY_CLASS,child)) {
        failure=GetLastError();return;
    }
    if(!AssignProcessToJobObject(job,child.hProcess)||ResumeThread(child.hThread)==(DWORD)-1) {
        TerminateProcess(child.hProcess,1);
        CloseHandle(child.hThread);clearChild();failure=JOB_ERROR;return;
    }
    CloseHandle(child.hThread);child.hThread=nullptr;
    ++launches;startedAt=GetTickCount64();
}
static void reconcile() {
    if(closing)return;
    ULONGLONG now=GetTickCount64();
    if(child.hProcess && WaitForSingleObject(child.hProcess,0)==WAIT_OBJECT_0) {
        DWORD code=VIDEO_ERROR;
        GetExitCodeProcess(child.hProcess,&code);
        clearChild();
        if(code==NO_DESKTOP && ++lostCount<=3)retryAt=now+1800;
        else failure=code?code:VIDEO_ERROR;
    }
    if(child.hProcess && !playing && now-startedAt>22000) {unload();failure=LOAD_TIMEOUT;}
    if(manual||locked||screenOff) {
        policy=Transitions{};minimizing=nullptr;rescanAt=0;
        changeCheck(2000);
        unload();dropPreview();state=manual?PAUSED:SLEEPING;return;
    }
    HWND fg=GetForegroundWindow();
    // Do not assume that selecting a small window reveals the desktop.
    // During a minimize animation subtract *only* the remaining windows.
    // Win+D can then wake the player early without waking under a browser.
    if(minimizing && now>=skipUntil){minimizing=nullptr;rescanAt=0;}
    if(fg!=lastForeground){lastForeground=fg;rescanAt=0;}
    View view=(minimizing && fg==minimizing)?View::Visible:foreground(fg);
    if(view!=View::Fullscreen && view!=View::Capture) {
        if(now>=rescanAt) {
            desktopCover=primaryCoverage(minimizing);
            rescanAt=now+(desktopCover==Cover::Exposed?1400:480);
        }
    } else rescanAt=0;
    view=decideView(view,desktopCover!=Cover::Exposed);
    bool newFullscreen=view==View::Fullscreen && policy.window!=(UINT_PTR)fg;
    bool newCover=view==View::Maximized && !policy.covering;
    Action action=policy.next(view,(UINT_PTR)fg,now);
    if(newFullscreen && action!=Action::Unload)SetTimer(monitor,3,1550,nullptr);
    if(newCover)SetTimer(monitor,4,1230,nullptr);
    if(action==Action::Unload) {
        if(child.hProcess)++fullUnloads;
        if(state!=COVERED || (preview && now>=checkOrderAt))showPreview();
        unload();state=COVERED;changeCheck(500);return;
    }
    if(action==Action::Park || (action==Action::Hold && !child.hProcess && policy.covering)) {
        if(showPreview()) {
            if(state!=PARKED)++parks;
            unload();state=PARKED;changeCheck(500);return;
        }
        // A missing or unusable still must not bring back the old flash.
        action=Action::Hold;
    }
    changeCheck(action==Action::Hold?250:800);
    if(!failure && !child.hProcess && now>=retryAt) {
        if(state==PARKED || state==COVERED){wakeStart=now;lastWake=MAXDWORD;}
        launch();
    }
    if(playing && playerWindow) {
        if(raisedPlayer && now>=checkLayerAt) {
            checkLayerAt=now+1500;
            PostMessageW(playerWindow,VIDEO_ORDER,0,0);
        }
        bool wantHold=action==Action::Hold;
        if((requestedHold!=wantHold || held!=wantHold) &&
            PostMessageW(playerWindow,VIDEO_HOLD,wantHold,0)) {
            if(!wantHold && requestedHold){wakeStart=now;lastWake=MAXDWORD;}
            if(wantHold)wakeStart=0;
            requestedHold=wantHold;
        }
    }
    state=failure?FAILED_VIDEO:!playing?STARTING:held?HELD:PLAYING;
}
static void reload() {
    if(closing)return;
    unload();dropPreview();lostCount=0;failure=0;retryAt=0;
    policy=Transitions{};minimizing=nullptr;rescanAt=0;wakeStart=0;lastWake=MAXDWORD;
    reconcile();
}
static LRESULT CALLBACK monitorProc(HWND w,UINT m,WPARAM a,LPARAM b) {
    switch(m) {
    case Q_READY: {
        DWORD owner=0;
        if(a==child.dwProcessId && child.hProcess && b &&
            GetWindowThreadProcessId((HWND)b,&owner)==child.dwThreadId && owner==a) {
            playing=true;lostCount=0;playerWindow=(HWND)b;
            raisedPlayer=hasExtendedStyle(playerWindow,WS_EX_LAYERED);
            SetPriorityClass(child.hProcess,BELOW_NORMAL_PRIORITY_CLASS);
            if(preview)ShowWindow(preview,SW_HIDE);
            reconcile();
        }
        return 1;
    }
    case Q_HELD:
        if(child.hProcess && a==child.dwProcessId && playing) {
            if(!held && b)++holds;
            held=b!=0;state=held?HELD:PLAYING;
        }
        return 1;
    case Q_MINIMIZE:
        if(!closing && !manual && !locked && !screenOff &&
           (state==HELD || state==PARKED || state==COVERED || requestedHold)) {
            minimizing=(HWND)a;skipUntil=GetTickCount64()+240;rescanAt=0;
            SetTimer(w,5,250,nullptr);
            reconcile();
        }
        return 1;
    case Q_FRAME:
        if(child.hProcess && child.dwProcessId==a && wakeStart && !requestedHold) {
            lastWake=(DWORD)(GetTickCount64()-wakeStart);
            wakeStart=0;
        }
        return 1;
    case Q_WAKE_MS:return lastWake;
    case Q_PARKS:return parks;
    case Q_COVERAGE:return static_cast<LRESULT>(desktopCover);
    case Q_LAUNCHES:return launches;
    case Q_HOLDS:return holds;
    case Q_UNLOADS:return fullUnloads;
    case Q_STATE: return state;
    case Q_PID: return child.dwProcessId;
    case Q_ERROR: return failure;
    case Q_LOAD: manual=false;reload();return 1;
    case Q_PAUSE: manual=true;reconcile();return 1;
    case Q_EXIT: case WM_CLOSE: PostQuitMessage(0);return 1;
    case WM_DISPLAYCHANGE: rescanAt=0;if(monitor && geometryChanged())reload();return 0;
    case WM_SETTINGCHANGE:
        if(monitor && a==SPI_SETWORKAREA){rescanAt=0;SetTimer(w,2,25,nullptr);}
        break;
    case WM_WTSSESSION_CHANGE:
        if(a==WTS_SESSION_LOCK || a==WTS_CONSOLE_DISCONNECT)locked=true;
        if(a==WTS_SESSION_UNLOCK || a==WTS_CONSOLE_CONNECT || a==WTS_REMOTE_CONNECT)locked=false;
        reconcile();return 0;
    case WM_POWERBROADCAST:
        if(a==PBT_POWERSETTINGCHANGE && b) {
            const POWERBROADCAST_SETTING* s=(const POWERBROADCAST_SETTING*)b;
            if(IsEqualGUID(s->PowerSetting,displayState)&&s->DataLength==sizeof(DWORD)) {
                screenOff=s->Data[0]==0;reconcile();
            }
        } else if(a==PBT_APMSUSPEND){screenOff=true;reconcile();}
        else if(a==PBT_APMRESUMEAUTOMATIC||a==PBT_APMRESUMESUSPEND){screenOff=false;reconcile();}
        return TRUE;
    case WM_TIMER:
        if(a>=2 && a<=5)KillTimer(w,a);
        if(a==2)eventsPending=false;
        if(a>=2 && a<=5)rescanAt=0;
        reconcile();return 0;
    case WM_ENDSESSION: if(a)PostQuitMessage(0);return 0;
    }
    if(!closing && taskbarCreated && m==taskbarCreated) { reload();return 0; }
    return DefWindowProcW(w,m,a,b);
}
static void CALLBACK focusChange(HWINEVENTHOOK,DWORD event,HWND w,LONG object,LONG childId,DWORD,DWORD) {
    if(!monitor || closing || manual || locked || screenOff)return;
    if(event>=EVENT_OBJECT_CREATE) {
        if(!w || object!=OBJID_WINDOW || childId!=0 || GetAncestor(w,GA_ROOT)!=w)return;
        if(GetWindowLongPtrW(w,GWL_EXSTYLE)&(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE))return;
    }
    if(event==EVENT_SYSTEM_MINIMIZESTART && w && w==GetForegroundWindow())
        PostMessageW(monitor,Q_MINIMIZE,(WPARAM)w,0);
    // Coalesce bursts without indefinitely postponing the first scan.
    if(!eventsPending)eventsPending=SetTimer(monitor,2,32,nullptr)!=0;
}
static HWINEVENTHOOK listen(DWORD first,DWORD last) {
    return SetWinEventHook(first,last,nullptr,focusChange,0,0,
        WINEVENT_OUTOFCONTEXT|WINEVENT_SKIPOWNPROCESS);
}
static int watch() {
    HANDLE mutex=CreateMutexW(nullptr,TRUE,L"Local\\SetWall.Monitor.99B61.v1");
    if(!mutex || GetLastError()==ERROR_ALREADY_EXISTS)return 1;
    job=CreateJobObjectW(nullptr,nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits={};
    limits.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if(!job||!SetInformationJobObject(job,JobObjectExtendedLimitInformation,&limits,sizeof(limits)))return 1;
    WNDCLASSW cls={};
    cls.hInstance=GetModuleHandleW(nullptr);cls.lpfnWndProc=monitorProc;cls.lpszClassName=monitorClass;
    if(!RegisterClassW(&cls))return 1;
    monitor=CreateWindowExW(WS_EX_TOOLWINDOW,monitorClass,L"SetWall Monitor",WS_POPUP,
        0,0,0,0,nullptr,nullptr,cls.hInstance,nullptr);
    if(!monitor)return 1;
    geometryChanged();
    taskbarCreated=RegisterWindowMessageW(L"TaskbarCreated");
    WTSRegisterSessionNotification(monitor,NOTIFY_FOR_THIS_SESSION);
    HPOWERNOTIFY power=RegisterPowerSettingNotification(monitor,&displayState,DEVICE_NOTIFY_WINDOW_HANDLE);
    HWINEVENTHOOK hooks[]={
        listen(EVENT_SYSTEM_FOREGROUND,EVENT_SYSTEM_FOREGROUND),
        listen(EVENT_SYSTEM_MINIMIZESTART,EVENT_SYSTEM_MINIMIZEEND),
        listen(EVENT_SYSTEM_MOVESIZEEND,EVENT_SYSTEM_MOVESIZEEND),
        listen(EVENT_OBJECT_SHOW,EVENT_OBJECT_HIDE),
        listen(EVENT_OBJECT_CLOAKED,EVENT_OBJECT_UNCLOAKED)
    };
    changeCheck(800);
    reconcile();
    MSG msg;
    while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
    closing=true;
    for(auto hook:hooks)if(hook)UnhookWinEvent(hook);
    if(power)UnregisterPowerSettingNotification(power);
    WTSUnRegisterSessionNotification(monitor);
    unload();dropPreview();DestroyWindow(monitor);CloseHandle(job);CloseHandle(mutex);return 0;
}

// IPC carries only command numbers, never file paths or pointers.
static HWND findMonitor() {return FindWindowW(monitorClass,nullptr);}
static DWORD ask(HWND w,UINT command) {
    DWORD_PTR value=0;
    if(!w||!SendMessageTimeoutW(w,command,0,0,SMTO_ABORTIFHUNG|SMTO_BLOCK,5000,&value))
        return MAXDWORD;
    return DWORD(value);
}
static int stop() {
    HWND w=findMonitor();
    if(!w)return 0;
    DWORD pid=0;GetWindowThreadProcessId(w,&pid);
    HANDLE h=OpenProcess(SYNCHRONIZE,FALSE,pid);
    if(ask(w,Q_EXIT)!=1){if(h)CloseHandle(h);return error(L"Monitor did not respond.");}
    if(h) {
        DWORD result=WaitForSingleObject(h,6000);CloseHandle(h);
        if(result!=WAIT_OBJECT_0)return error(L"Still shutting down. Check setwall status.");
    }
    wprintf(L"Stopped. Use setwall resume to load the last video.\n");return 0;
}
static const wchar_t* describe(DWORD s) {
    switch(s) {
    case OFF:return L"Stopped";
    case PLAYING:return L"Playing";
    case STARTING:return L"Starting";
    case PAUSED:return L"Paused manually (video unloaded)";
    case SLEEPING:return L"Locked or screen off (video unloaded)";
    case COVERED:return L"Fullscreen app (video unloaded). Return to the desktop to play.";
    case PARKED:return L"Standby (desktop covered, still frame, video unloaded)";
    case HELD:return L"Paused with last frame visible (player retained). Minimize to resume.";
    case FAILED_VIDEO:return L"Playback error";
    default:return L"Monitor did not respond";
    }
}
static int report(HWND w,DWORD s) {
    wprintf(L"%ls\n",describe(s));
    if(s==MAXDWORD)return 1;
    if(s==PARKED && w) {
        DWORD detail=ask(w,Q_COVERAGE);
        if(detail==(DWORD)Cover::Single)wprintf(L"One window covers the primary work area.\n");
        if(detail==(DWORD)Cover::Combined)wprintf(L"Multiple windows cover the primary work area.\n");
    }
    if(s==FAILED_VIDEO) {
        DWORD code=ask(w,Q_ERROR);
        wprintf(L"Code 0x%08lX. ",code);
        switch(code) {
        case NO_DESKTOP:return error(L"Explorer wallpaper layer unavailable. Run setwall doctor, then retry setwall resume after Explorer loads.");
        case 0xc0000135u:return error(L"A required DLL is missing. Run setwall doctor. Windows N requires the Media Feature Pack.");
        case 0xc0000139u:return error(L"A Windows API is missing. Check Windows components and run setwall doctor.");
        case NO_FILE:return error(L"Missing video cache or player. Select the file again or reinstall.");
        case WINDOW_ERROR:return error(L"Could not attach to the desktop. Use a normal non-admin terminal.");
        case JOB_ERROR:return error(L"Unable to start the isolated player. Try a normal Windows CMD.");
        case LOAD_TIMEOUT:return error(L"Video did not start in time. Run setwall resume.");
        default:return error(L"Check Windows Media Foundation, graphics drivers and the cached MP4. Try setwall resume.");
        }
    }
    return 0;
}
static int activate(bool login=false) {
    wchar_t path[MAX_PATH],command[1024];
    if(!readSelection(path))return login?0:error(L"No cached wallpaper. Run setwall \"example.mp4\" first.");
    if(!preparePreview(path) && !login)
        wprintf(L"Could not create the standby frame. Keeping the video loaded while browsing.\n");
    HWND w=findMonitor();
    if(w) {
        if(login)return 0;
        if(ask(w,Q_LOAD)!=1)return error(L"Monitor did not respond.");
    } else {
        PROCESS_INFORMATION pi={};
        fmt(command,L"\"%ls\" --watch",exe);
        if(!spawn(exe,command,DETACHED_PROCESS|BELOW_NORMAL_PRIORITY_CLASS,pi))return error(L"Cannot start monitor.");
        CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
        if(login)return 0;
        for(int i=0;i<50 && !w;i++){Sleep(80);w=findMonitor();}
        if(!w)return error(L"Monitor failed to start. Check setwall status.");
    }
    DWORD s=STARTING;
    for(int i=0;i<60;i++) {
        s=ask(w,Q_STATE);
        if(s!=STARTING && s!=OFF)break;
        Sleep(150);
    }
    if(s==STARTING)wprintf(L"Check setwall status in a few seconds. ");
    return report(w,s);
}
static const wchar_t runKey[]=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static const wchar_t runName[]=L"SetWall.Local.99B61";
// Query only SetWall's current-user Run entry. Task Manager and group
// policy may independently suppress sign-in apps.
static int startupStatus() {
    wchar_t registered[512]={},module[MAX_PATH],expected[512];
    DWORD bytes=sizeof(registered);
    LSTATUS r=RegGetValueW(HKEY_CURRENT_USER,runKey,runName,RRF_RT_REG_SZ,
                           nullptr,registered,&bytes);
    if(r==ERROR_FILE_NOT_FOUND || r==ERROR_PATH_NOT_FOUND) {
        wprintf(L"Start at sign-in: off\n");return 0;
    }
    if(r!=ERROR_SUCCESS)return error(L"Could not read the current-user startup entry.");
    DWORD n=GetModuleFileNameW(nullptr,module,MAX_PATH);
    if(!n || n>=MAX_PATH || !fmt(expected,L"\"%ls\" --login",module))
        return error(L"Cannot check this installation.");
    if(_wcsicmp(expected,registered))
        return error(L"The startup entry points to a different command. Check where setwall.");
    wprintf(L"Start at sign-in: on (registered for this user)\n");
    return 0;
}
static int startup(bool on) {
    HKEY key;
    if(RegCreateKeyExW(HKEY_CURRENT_USER,runKey,0,nullptr,0,KEY_SET_VALUE,nullptr,&key,nullptr)!=ERROR_SUCCESS)
        return error(L"Cannot access current-user startup settings.");
    LSTATUS result;
    if(on) {
        wchar_t value[512];
        if(!fmt(value,L"\"%ls\" --login",exe) || wcslen(value)>=MAX_PATH) {
            RegCloseKey(key);return error(L"Installation path is too long for Windows startup.");
        }
        result=RegSetValueExW(key,runName,0,REG_SZ,(BYTE*)value,(DWORD)((wcslen(value)+1)*sizeof(wchar_t)));
    }else{
        result=RegDeleteValueW(key,runName);
        if(result==ERROR_FILE_NOT_FOUND)result=ERROR_SUCCESS;
    }
    RegCloseKey(key);
    if(result!=ERROR_SUCCESS)return error(L"Could not change startup.");
    wprintf(L"Start at sign-in: %ls\n",on?L"on":L"off");return 0;
}

struct Sample {uint64_t ticks,ram,privateRam;bool havePrivate;};
static uint64_t ticks(FILETIME t) {return (uint64_t(t.dwHighDateTime)<<32)|t.dwLowDateTime;}
static bool snapshot(HANDLE p,Sample& sum,bool countPrivate) {
    FILETIME made,end,kernel,user;
    PROCESS_MEMORY_COUNTERS mem={};
    if(!GetProcessTimes(p,&made,&end,&kernel,&user)||!GetProcessMemoryInfo(p,&mem,sizeof(mem)))return false;
    sum.ticks+=ticks(kernel)+ticks(user);sum.ram+=mem.WorkingSetSize;
    if(!countPrivate)return true;
    SYSTEM_INFO info;GetSystemInfo(&info);
    DWORD bytes=(DWORD)((mem.WorkingSetSize/info.dwPageSize+4096)*sizeof(ULONG_PTR));
    auto ws=(PSAPI_WORKING_SET_INFORMATION*)HeapAlloc(GetProcessHeap(),0,bytes);
    if(ws && QueryWorkingSet(p,ws,bytes)) {
        for(ULONG_PTR i=0;i<ws->NumberOfEntries;i++)
            if(!ws->WorkingSetInfo[i].Shared)sum.privateRam+=info.dwPageSize;
    }else sum.havePrivate=false;
    if(ws)HeapFree(GetProcessHeap(),0,ws);
    return true;
}
static constexpr double MiB=1048576.0;
static int measure(bool benchmark,bool background=false) {
    HWND w=findMonitor();
    if(!w) {
        if(benchmark)return error(L"Start a wallpaper before benchmarking.");
        return report(nullptr,OFF);
    }
    if(benchmark) {
        if(background)wprintf(L"Cover the desktop with windows or switch to a fullscreen game within 8 seconds.\n"
                              L"Keep it covered for 40 seconds, then return here.\n");
        else wprintf(L"Minimize this terminal now. Leave the desktop visible for 40 seconds.\n"
                L"Sampling begins in 8 seconds. Restore this window afterwards.\n");
        fflush(stdout);
        Sleep(8000);
    }
    DWORD s=ask(w,Q_STATE);
    if(report(w,s))return 1;
    if(background && s!=PARKED && s!=COVERED)
        return error(L"Standby did not activate. Cover the primary desktop or enter fullscreen before sampling.");
    if(benchmark && !background && s!=PLAYING)return error(L"No active playback. Retry with an unmaximized terminal and a visible desktop.");
    DWORD pid=0;GetWindowThreadProcessId(w,&pid);
    DWORD vpid=ask(w,Q_PID);
    DWORD starts=ask(w,Q_LAUNCHES);
    if(background && vpid)return error(L"Player still running. Wait for standby and retry.");
    DWORD rights=PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE;
    HANDLE mon=OpenProcess(rights,FALSE,pid);
    HANDLE player=vpid?OpenProcess(rights,FALSE,vpid):nullptr;
    if(!mon || (vpid&&!player) || (s==PLAYING&&!player))return error(L"Could not read process metrics. Try again.");
    SYSTEM_INFO info;GetSystemInfo(&info);
    ULONGLONG begin=GetTickCount64(),last=begin;
    uint64_t initial=0,prev=0,peak=0,memSum=0,privateSum=0;
    bool havePrivate=true;
    double peakCpu=0;
    int duration=benchmark?30:1;
    for(int i=0;i<=duration;i++) {
        if(i)Sleep(1000);
        Sample sample={0,0,0,true};
        if(WaitForSingleObject(mon,0)!=WAIT_TIMEOUT ||
           (player && WaitForSingleObject(player,0)!=WAIT_TIMEOUT)||
           ask(w,Q_STATE)!=s || ask(w,Q_PID)!=vpid || ask(w,Q_LAUNCHES)!=starts ||
           !snapshot(mon,sample,true) || (player&&!snapshot(player,sample,true)))
            return error(L"State changed or metrics became unavailable. Keep the same window in front and retry.");
        ULONGLONG now=GetTickCount64();
        if(!i){initial=sample.ticks;begin=now;}
        else {
            double cpu=systemPercent(sample.ticks-prev,now-last,info.dwNumberOfProcessors);
            if(cpu>peakCpu)peakCpu=cpu;
        }
        last=now;prev=sample.ticks;
        if(sample.ram>peak)peak=sample.ram;
        memSum+=sample.ram;privateSum+=sample.privateRam;havePrivate&=sample.havePrivate;
    }
    CloseHandle(mon);if(player)CloseHandle(player);
    double avg=systemPercent(prev-initial,last-begin,info.dwNumberOfProcessors);
    double ram=memSum/(MiB*(duration+1));
    wprintf(L"Monitor PID %lu",pid);
    if(vpid)wprintf(L" + video PID %lu",vpid);
    wprintf(L"  |  %.1f seconds\n",(last-begin)/1000.0);
    wprintf(L"Player starts: %lu | Frame holds: %lu | Fullscreen unloads: %lu\n",
            ask(w,Q_LAUNCHES),ask(w,Q_HOLDS),ask(w,Q_UNLOADS));
    DWORD wake=ask(w,Q_WAKE_MS);
    wprintf(L"Desktop standby entries: %lu",ask(w,Q_PARKS));
    if(wake!=MAXDWORD)wprintf(L" | Last detected wake to rendered frame: %lu ms",wake);
    wprintf(L"\n");
    wprintf(L"SetWall CPU (percent of machine): %.3f%% average, %.3f%% highest 1s sample\n",avg,peakCpu);
    wprintf(L"RAM (combined working sets): %.1f MiB average, %.1f MiB sampled peak\n",ram,peak/MiB);
    if(havePrivate)wprintf(L"RAM (private resident pages): %.1f MiB average\n",privateSum/(MiB*(duration+1)));
    if(benchmark) {
        wprintf(L"Average CPU below 0.8%%: %ls\n",avg<0.8?L"yes":L"no");
        if(background)wprintf(L"Average RAM below 30 MB: %ls (%.2f MB)\n",
            memSum<30000000ULL*(duration+1)?L"yes":L"no",memSum/(1000000.0*(duration+1)));
        else wprintf(L"The 30 MB goal applies in standby. Use setwall benchmark idle to test.\n");
        wprintf(L"Working sets include shared pages. Excludes GPU memory, Windows compositor and this measuring command.\n");
    }
    wchar_t path[MAX_PATH];
    if(readSelection(path)) {
        // Identify the actual cached stream after sampling. Never add probe cost to playback.
        media::Source clip={};
        if(benchmark && inspectVideo(path,clip)) {
            wprintf(L"Playback profile: %ux%u at ",clip.size.w,clip.size.h);
            printRate(clip.rate);
            wprintf(L" (%.2fx the pixels/sec of 1080p at 24 fps)\n",
                double(clip.size.w)*clip.size.h*clip.rate.fps()/(1920.0*1080*24));
        }
        wprintf(L"Video: %ls\n",path);
    }
    return 0;
}
// Edit only the installed bin directory entry in the current user's PATH.
// Preserve unrelated entries, unexpanded variables and the registry value type.
static int pathEntry(bool add) {
    wchar_t home[MAX_PATH],expected[MAX_PATH];
    DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",home,MAX_PATH);
    if(!n||n>=MAX_PATH || !fmt(expected,L"%ls\\SetWall\\bin",home) ||
       _wcsicmp(bin,expected)||wcschr(bin,L';')||wcschr(bin,L'%'))
        return error(L"Run the supplied installer from a normal user account.");
    HKEY env;
    if(RegOpenKeyExW(HKEY_CURRENT_USER,L"Environment",0,KEY_QUERY_VALUE|KEY_SET_VALUE,&env)!=ERROR_SUCCESS)
        return error(L"Cannot open user environment settings.");
    wchar_t path[32768]={};
    DWORD size=sizeof(path)-2,type=REG_EXPAND_SZ;
    LSTATUS result=RegQueryValueExW(env,L"Path",nullptr,&type,(BYTE*)path,&size);
    if(result==ERROR_FILE_NOT_FOUND) {path[0]=0;type=REG_EXPAND_SZ;}
    else if(result!=ERROR_SUCCESS || (type!=REG_SZ && type!=REG_EXPAND_SZ) || size%2)
        return error(L"Unexpected user PATH format. PATH left unchanged.");
    wchar_t* found=nullptr;
    size_t len=wcslen(bin);
    for(wchar_t* start=path;;) {
        wchar_t* end=wcschr(start,L';');
        size_t count=end?size_t(end-start):wcslen(start);
        if(count==len && !_wcsnicmp(start,bin,len)){found=start;break;}
        if(!end)break;
        start=end+1;
    }
    if(add && !found) {
        if(wcslen(path)+1+len>=ARRAYSIZE(path))return error(L"User PATH is too long.");
        if(*path)wcscat(path,L";");
        wcscat(path,bin);
    }else if(!add && found) {
        if(found!=path)memmove(found-1,found+len,(wcslen(found+len)+1)*sizeof(wchar_t));
        else if(found[len])memmove(path,path+len+1,(wcslen(path+len+1)+1)*sizeof(wchar_t));
        else path[0]=0;
    }else{RegCloseKey(env);return 0;}
    result=RegSetValueExW(env,L"Path",0,type,(BYTE*)path,(DWORD)((wcslen(path)+1)*sizeof(wchar_t)));
    RegCloseKey(env);
    if(result!=ERROR_SUCCESS)return error(L"Cannot update user PATH.");
    DWORD_PTR ignored;
    SendMessageTimeoutW(HWND_BROADCAST,WM_SETTINGCHANGE,0,(LPARAM)L"Environment",
                        SMTO_ABORTIFHUNG,500,&ignored);
    return 0;
}

// Read-only checks also work before a wallpaper has been selected.
static int doctor() {
    wprintf(L"SetWall " SETWALL_VERSION L" " SETWALL_ARCH L"\n");
    wchar_t number[32]={},file[MAX_PATH],sys[MAX_PATH];
    DWORD size=sizeof(number);
    DWORD build=0;
    if(RegGetValueW(HKEY_LOCAL_MACHINE,L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
        L"CurrentBuildNumber",RRF_RT_REG_SZ,nullptr,number,&size)==ERROR_SUCCESS)
        build=wcstoul(number,nullptr,10);
    if(build)wprintf(L"Windows build %lu\n",build);
    else wprintf(L"Windows build unknown\n");
    bool ok=true;
    if(build && build<10240){wprintf(L"Requires Windows 10 or 11.\n");ok=false;}
    auto check=[&](const wchar_t* base,const wchar_t* name){
        bool found=fmt(file,L"%ls\\%ls",base,name) && exists(file);
        wprintf(L"%-27ls %ls\n",name,found?L"found":L"MISSING");
        if(!found)ok=false;
        return found;
    };
    DWORD count=GetModuleFileNameW(nullptr,exe,MAX_PATH);
    if(!count || count>=MAX_PATH)return error(L"Cannot locate SetWall.");
    wchar_t* sep=wcsrchr(exe,L'\\');
    if(!sep)return error(L"Cannot locate SetWall.");
    *sep=0;
    check(exe,L"setwall-video.exe");
    if(!check(exe,L"tools\\ffmpeg.exe"))wprintf(L"Run Install.cmd before importing a video.\n");
    if(!check(exe,L"tools\\ffprobe.exe"))wprintf(L"Run Install.cmd to install the video inspector.\n");
    count=GetSystemDirectoryW(sys,MAX_PATH);
    if(!count || count>=MAX_PATH)return error(L"Cannot locate the Windows system directory.");
    bool media=check(sys,L"mfplat.dll");
    media=check(sys,L"mfmediaengine.dll") && media;
    if(!media)wprintf(L"Restore Windows media components. Windows N needs the matching Media Feature Pack.\n");
    DWORD shell=windowPid(GetShellWindow());
    if(!shell || shell!=windowPid(FindWindowW(L"Progman",nullptr))){
        wprintf(L"Explorer desktop unavailable. Check again after signing in.\n");
        ok=false;
    } else {
        Layout mode=inspectDesktop().mode();
        const wchar_t* label=mode==Layout::Raised?L"raised icon layer":
             mode==Layout::Classic?L"classic WorkerW":L"layer inactive or unknown. Check again during playback";
        wprintf(L"Explorer desktop   %ls\n",label);
    }
    wprintf(L"Primary screen     %d x %d\n",GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN));
    if(startupStatus())ok=false;
    wprintf(L"These checks do not test video decoding or desktop rendering.\n");
    return ok?0:1;
}

static int help() {
    wprintf(L"SetWall " SETWALL_VERSION L" for Windows 10/11 " SETWALL_ARCH L"  |  Primary screen  |  Silent loop\n"
            L"  setwall \"D:\\Wallpapers\\Sunset.mp4\"  Convert once and play\n"
            L"  High quality by default. Choose frame rate and resolution with number keys.\n"
            L"  24/30/60 fps and 720p/1080p/1440p/2160p, limited by your video. Q cancels.\n"
            L"  setwall forest.mp4                Search Downloads, then current folder\n"
            L"  setwall pause                     Unload video until resumed\n"
            L"  setwall resume                    Start last saved wallpaper\n"
            L"  setwall stop                      Exit both background processes\n"
            L"  setwall version                   Version and binary architecture\n"
            L"  setwall doctor                    Windows and desktop compatibility check\n"
            L"  setwall status                    State, CPU and RAM\n"
            L"  setwall benchmark                 30-second playback measurement\n"
            L"  setwall benchmark idle            Measure SetWall while browsing or gaming\n"
            L"  setwall startup on|off|status     Start at sign-in (default on)\n");
    return 0;
}
int wmain(int argc,wchar_t** argv) {
    SetDllDirectoryW(L"");
    if(_fileno(stdout)>=0 && _isatty(_fileno(stdout)))_setmode(_fileno(stdout),_O_U16TEXT);
    if(argc==1)return help();

    auto is=[&](const wchar_t* name){return _wcsicmp(argv[1],name)==0;};
    if(argc==2 && (is(L"version") || is(L"--version"))){wprintf(L"SetWall " SETWALL_VERSION L" " SETWALL_ARCH L"\n");return 0;}
    if(argc==2 && is(L"doctor"))return doctor();
    if(argc==2 && (is(L"help")||is(L"--help")||is(L"/?")))return help();
    if(is(L"startup") && (argc==2 || (argc==3 && !_wcsicmp(argv[2],L"status"))))
        return startupStatus();
    if(!initPaths())return error(L"Cannot initialize LocalAppData paths.");
    if(is(L"benchmark") && argc==3 && !_wcsicmp(argv[2],L"idle"))return measure(true,true);
    if(is(L"startup") && argc==3) {
        if(!_wcsicmp(argv[2],L"on"))return startup(true);
        if(!_wcsicmp(argv[2],L"off"))return startup(false);
        return error(L"Use setwall startup on, off or status.");
    }
    // Preserve the old command spelling as an alias, with one encoder for all imports.
    const bool legacyAlias=is(L"hq");
    if(legacyAlias && argc!=3)return error(L"Use setwall hq \"original video.mp4\"");
    if(!legacyAlias && argc!=2){help();return error(L"Quote a file name containing spaces.");}
    if(is(L"--add-path"))return pathEntry(true);
    if(is(L"--remove-path"))return pathEntry(false);
    if(is(L"--watch"))return watch();
    if(is(L"--login"))return activate(true);
    if(is(L"stop"))return stop();
    if(is(L"status"))return measure(false);
    if(is(L"benchmark"))return measure(true);
    if(is(L"pause")) {
        if(!findMonitor())return error(L"Already stopped.");
        if(ask(findMonitor(),Q_PAUSE)!=1)return error(L"Pause failed.");
        return report(findMonitor(),PAUSED);
    }
    if(is(L"resume"))return activate();
    HANDLE importing=CreateMutexW(nullptr,TRUE,L"Local\\SetWall.Import.99B61.v1");
    if(!importing || GetLastError()==ERROR_ALREADY_EXISTS)return error(L"Another conversion is running.");
    wchar_t key[17];
    if(!prepare(argv[legacyAlias?2:1],key))return 1;
    if(!writeSelection(key))return error(L"Cannot save selection.");
    return activate();
}
