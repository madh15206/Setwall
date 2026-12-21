#pragma once
#include <wchar.h>
#include <stddef.h>

// Only a bare filename uses Downloads. Any directory component is explicit.
inline bool bareName(const wchar_t* arg) {
    return *arg && !wcspbrk(arg,L"\\/:") && wcscmp(arg,L".") && wcscmp(arg,L"..");
}
template<size_t N,typename Exists>
const wchar_t* preferDownload(const wchar_t* arg,const wchar_t* folder,
                              wchar_t (&candidate)[N],Exists exists) {
    if(!bareName(arg) || !folder || !*folder)return arg;
    const size_t n=wcslen(folder),m=wcslen(arg);
    const bool slash=folder[n-1]!=L'\\' && folder[n-1]!=L'/';
    if(n+m+slash>=N)return arg;
    wmemcpy(candidate,folder,n);
    if(slash)candidate[n]=L'\\';
    wmemcpy(candidate+n+slash,arg,m+1);
    return exists(candidate)?candidate:arg;
}
