#include <initializer_list>
#include "input_path.h"
#include <cassert>
#include <cstdio>
int main() {
    constexpr auto home=L"C:\\Users\\Example User\\Downloads";
    wchar_t buffer[260]={};
    auto present=[](const wchar_t*){return true;};
    auto absent=[](const wchar_t*){return false;};
    auto explicitOnly=[](const wchar_t*){assert(false);return false;};
    for(auto name:{L"forest.mp4",L"My wallpaper.mp4",L"夜空.mp4",L"new (2).mkv"}) {
        wchar_t expected[260]={};
        swprintf(expected,260,L"%ls\\%ls",home,name);
        assert(!wcscmp(preferDownload(name,home,buffer,present),expected));
        assert(preferDownload(name,home,buffer,absent)==name);
    }
    for(auto path:{L".\\forest.mp4",L"..\\forest.mp4",L"D:\\Mine\\a.mp4",
                   L"sub/file.mp4",L"D:abc.mp4",L".",L"..",L""})
        assert(preferDownload(path,home,buffer,explicitOnly)==path);
    assert(!wcscmp(preferDownload(L"X.mp4",L"E:\\Saved\\",buffer,present),L"E:\\Saved\\X.mp4"));
    wchar_t small[6];
    assert(!wcscmp(preferDownload(L"abc.mp4",home,small,explicitOnly),L"abc.mp4"));
    puts("PASS: Downloads priority, redirected folder, spaces, Unicode, fallbacks, explicit paths and size boundary");
}
