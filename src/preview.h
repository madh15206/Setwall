#pragma once
#include "desktop.h"

// A controller-owned sibling of the video window keeps the first frame behind
// the icons. Its pixels are file-backed and mapped only during WM_PAINT.
static HWND preview;
static DesktopSite previewSite;
static ULONGLONG checkOrderAt;
static wchar_t previewFile[MAX_PATH];
static bool previewPainted;
static bool framePath(const wchar_t* mp4,wchar_t (&out)[MAX_PATH]) {
    if(!fmt(out,L"%ls",mp4))return false;
    wchar_t* dot=wcsrchr(out,L'.');
    if(!dot || _wcsicmp(dot,L".mp4"))return false;
    wcscpy(dot,L".bmp");return true;
}
static bool preparePreview(const wchar_t* file) {
    wchar_t output[MAX_PATH],temp[MAX_PATH],ff[MAX_PATH],command[2048];
    if(!framePath(file,output))return false;
    if(exists(output))return true;
    if(!fmt(temp,L"%ls.part",output) || !fmt(ff,L"%ls\\tools\\ffmpeg.exe",bin) || !exists(ff))return false;
    if(!fmt(command,L"\"%ls\" -hide_banner -loglevel error -nostdin -y -threads 1 "
        L"-protocol_whitelist file -i \"%ls\" -map 0:v:0 -an -sn -dn "
        L"-vf \"scale=w='min(iw,1920)':h='min(ih,1080)':force_original_aspect_ratio=decrease:force_divisible_by=2\" "
        L"-frames:v 1 -c:v bmp -threads 1 -pix_fmt bgr24 -f image2 -update 1 \"%ls\"",ff,file,temp))return false;
    PROCESS_INFORMATION pi={};
    if(!spawn(ff,command,CREATE_NO_WINDOW|BELOW_NORMAL_PRIORITY_CLASS,pi))return false;
    CloseHandle(pi.hThread);
    DWORD code=1;
    if(WaitForSingleObject(pi.hProcess,15000)==WAIT_OBJECT_0)GetExitCodeProcess(pi.hProcess,&code);
    else {TerminateProcess(pi.hProcess,1);WaitForSingleObject(pi.hProcess,500);}
    CloseHandle(pi.hProcess);
    if(!code && MoveFileExW(temp,output,MOVEFILE_REPLACE_EXISTING))return true;
    DeleteFileW(temp);return false;
}
static bool paintPreview(HDC dc,HWND w) {
    RECT rc={};
    if(!GetClientRect(w,&rc)||rc.right<=0||rc.bottom<=0)return false;
    HANDLE f=CreateFileW(previewFile,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,nullptr,
                         OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE)return false;
    LARGE_INTEGER length={};
    HANDLE map=nullptr;
    if(GetFileSizeEx(f,&length) && length.QuadPart>=54 && length.QuadPart<=6500000)
        map=CreateFileMappingW(f,nullptr,PAGE_READONLY,0,0,nullptr);
    CloseHandle(f);
    if(!map)return false;
    auto bytes=(const BYTE*)MapViewOfFile(map,FILE_MAP_READ,0,0,0);
    CloseHandle(map);
    if(!bytes)return false;
    BITMAPFILEHEADER head={};BITMAPINFO info={};
    memcpy(&head,bytes,sizeof(head));
    BITMAPINFOHEADER& h=info.bmiHeader;
    memcpy(&h,bytes+sizeof(head),sizeof(h));
    bool success=false;
    if(head.bfType==0x4d42 && head.bfOffBits==54 && h.biSize==40 && h.biPlanes==1 &&
       h.biWidth>0 && h.biWidth<=1920 && h.biHeight>0 && h.biHeight<=1080 &&
       h.biBitCount==24 && h.biCompression==BI_RGB &&
       54+((3*h.biWidth+3)&~3)*h.biHeight==length.QuadPart) {
        h.biClrUsed=0;h.biClrImportant=0;h.biSizeImage=0;
        int cw=h.biWidth,ch=h.biHeight;
        if(cw*rc.bottom>ch*rc.right)cw=MulDiv(ch,rc.right,rc.bottom);
        else ch=MulDiv(cw,rc.bottom,rc.right);
        SetStretchBltMode(dc,COLORONCOLOR);
        int lines=StretchDIBits(dc,0,0,rc.right,rc.bottom,(h.biWidth-cw)/2,(h.biHeight-ch)/2,
            cw,ch,bytes+head.bfOffBits,&info,DIB_RGB_COLORS,SRCCOPY);
        GdiFlush();success=lines>0;
    }
    UnmapViewOfFile(bytes);
    return success;
}
static LRESULT CALLBACK stillProc(HWND w,UINT m,WPARAM a,LPARAM b) {
    switch(m) {
    case WM_NCHITTEST:return HTTRANSPARENT;
    case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
    case WM_ERASEBKGND:return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps={};HDC dc=BeginPaint(w,&ps);
        if(!IsRectEmpty(&ps.rcPaint))previewPainted=paintPreview(dc,w);
        EndPaint(w,&ps);return 0;
    }
    case WM_NCDESTROY:if(w==preview){preview=nullptr;previewPainted=false;}break;
    }
    return DefWindowProcW(w,m,a,b);
}
static void dropPreview() {
    if(preview)DestroyWindow(preview);
    preview=nullptr;previewPainted=false;
}
static bool showPreview() {
    if(preview && IsWindowVisible(preview) && previewPainted) {
        if(GetTickCount64()<checkOrderAt)return true;
        checkOrderAt=GetTickCount64()+1500;
        if(previewSite.maintain(preview))return true;
        dropPreview();
    }
    if(!preview) {
        wchar_t mp4[MAX_PATH];
        if(!readSelection(mp4)||!framePath(mp4,previewFile)||!exists(previewFile))return false;
        previewSite=desktopLayer();
        HWND layer=previewSite.parent;
        if(!layer)return false;
        WNDCLASSW c={};c.lpfnWndProc=stillProc;c.hInstance=GetModuleHandleW(nullptr);
        c.lpszClassName=L"SetWall.Still.99B61.v1";
        if(!RegisterClassW(&c) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return false;
        POINT pt={0,0};ScreenToClient(layer,&pt);
        preview=CreateWindowExW(previewSite.exStyle(),c.lpszClassName,L"",
            previewSite.style(),pt.x,pt.y,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN),
            layer,nullptr,c.hInstance,nullptr);
        if(!previewSite.prepare(preview)){dropPreview();return false;}
    }
    // The already-running video can entirely clip this sibling. Bring the
    // still to the front under the icons before shutting down the renderer.
    if(!previewSite.reveal(preview)){dropPreview();return false;}
    RedrawWindow(preview,nullptr,nullptr,RDW_INVALIDATE|RDW_UPDATENOW|RDW_NOERASE);
    if(!previewPainted)dropPreview();
    return previewPainted;
}
