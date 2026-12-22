#pragma once
#include <stdint.h>
#include <string.h>

// These decisions are independent of Win32 so the media tests can use them too.
namespace media {
struct Rate {
    unsigned num,den;
    double fps() const {return double(num)/den;}
};
struct Size {unsigned w,h;};
struct Source {Size size;Rate rate;};
struct Choices {
    Rate rates[3];
    Size sizes[4];
    unsigned rateCount,sizeCount;
};

inline bool number(const char*& s,unsigned& out) {
    if(*s<'0'||*s>'9')return false;
    unsigned n=0;
    do {
        unsigned d=*s++-'0';
        if(n>(2147483647u-d)/10)return false;
        n=n*10+d;
    } while(*s>='0' && *s<='9');
    out=n;
    return true;
}
inline bool dimension(const char* s,unsigned& out) {
    return number(s,out) && !*s && out>=2 && out<=65535;
}
inline bool fraction(const char* s,Rate& rate) {
    Rate r={};
    if(!number(s,r.num) || *s!='/' || !number(++s,r.den) || *s)return false;
    if(r.num && r.den)rate=r;
    return true;
}
// Parse only the numeric fields requested from the same video stream as the encoder.
inline bool parseProbe(char* text,Source& out) {
    Size size={};
    Rate avg={},nominal={};
    bool rotate=false;
    while(*text) {
        char* line=text;
        text+=strcspn(text,"\r\n");
        if(*text)*text++=0;
        if(!*line)continue;
        if(!strncmp(line,"width=",6)){
            if(size.w || !dimension(line+6,size.w))return false;
        } else if(!strncmp(line,"height=",7)){
            if(size.h || !dimension(line+7,size.h))return false;
        } else if(!strncmp(line,"avg_frame_rate=",15)){
            if(!fraction(line+15,avg))return false;
        } else if(!strncmp(line,"r_frame_rate=",13)){
            if(!fraction(line+13,nominal))return false;
        } else if(!strncmp(line,"rotation=",9)){
            const char* angle=line+9;
            if(*angle=='-')++angle;
            unsigned deg;
            if(!number(angle,deg) || *angle || deg%90)return false;
            rotate=deg%180!=0;
        }
    }
    if(!size.w || !size.h || (!avg.num && !nominal.num))return false;
    out={rotate?Size{size.h,size.w}:size,avg.num?avg:nominal};
    return true;
}

inline Choices choices(Source source) {
    Choices menu={};
    const unsigned fps[]={24,30,60};
    for(unsigned f:fps) {
        // 23.976, 29.97 and 59.94 stay fractional, even in the highest slot.
        const uint64_t target=uint64_t(f)*source.rate.den;
        if(source.rate.num>=target)menu.rates[menu.rateCount++]={f,1};
        else if(uint64_t(source.rate.num)*1001>=target*1000)
            menu.rates[menu.rateCount++]=source.rate;
    }
    if(!menu.rateCount)menu.rates[menu.rateCount++]=source.rate;

    const Size tiers[]={{1280,720},{1920,1080},{2560,1440},{3840,2160}};
    const bool portrait=source.size.h>source.size.w;
    for(Size box:tiers) {
        if(portrait)box={box.h,box.w};
        if(box.w<=source.size.w && box.h<=source.size.h)
            menu.sizes[menu.sizeCount++]=box;
    }
    if(!menu.sizeCount) {
        // Below the first tier, preserve the source within the overall limit.
        Size box=portrait?Size{2160,3840}:Size{3840,2160};
        if(source.size.w<box.w)box.w=source.size.w;
        if(source.size.h<box.h)box.h=source.size.h;
        menu.sizes[menu.sizeCount++]={box.w&~1u,box.h&~1u};
    }
    return menu;
}
inline int keyIndex(int key,unsigned count) {
    if(key<0 || key==27 || key=='q' || key=='Q')return -2;
    if(key<'1' || unsigned(key-'1')>=count)return -1;
    return key-'1';
}
} // namespace media
