#include "conversion.h"
#include <cassert>
#include <cstdio>

using namespace media;

int main() {
    char text[]="width=3840\r\nheight=2160\r\nr_frame_rate=60/1\r\navg_frame_rate=60000/1001\r\n";
    Source input={};
    assert(parseProbe(text,input));
    auto m=choices(input);
    assert(m.rateCount==3 && m.sizeCount==4);
    assert(m.rates[0].num==24 && m.rates[1].num==30 && m.rates[2].num==60000 && m.rates[2].den==1001);
    assert(m.sizes[0].w==1280 && m.sizes[1].h==1080 && m.sizes[2].h==1440 && m.sizes[3].h==2160);
    char rotated[]="width=1920\nheight=1080\navg_frame_rate=0/0\nr_frame_rate=24/1\nrotation=-90";
    assert(parseProbe(rotated,input));
    m=choices(input);
    assert(m.rateCount==1 && m.rates[0].num==24 && m.sizeCount==2);
    assert(m.sizes[1].w==1080 && m.sizes[1].h==1920);
    char unknown[]="width=1920\nheight=1080\navg_frame_rate=0/0\nr_frame_rate=0/0";
    char broken[]="width=1920\nheight=1080\navg_frame_rate=25/1oops";
    char overflow[]="width=1920\nheight=1080\navg_frame_rate=4294967299/2";
    char invalid[]="width=-720\nheight=1080\navg_frame_rate=30/1";
    char missing[]="width=1920\navg_frame_rate=30/1";
    assert(!parseProbe(unknown,input) && !parseProbe(broken,input) && !parseProbe(overflow,input));
    assert(!parseProbe(invalid,input) && !parseProbe(missing,input));
    m=choices({{1280,720},{30000,1001}});
    assert(m.sizeCount==1 && m.rateCount==2 && m.rates[1].num==30000 && m.rates[1].den==1001);
    m=choices({{640,360},{15,1}});
    assert(m.sizeCount==1 && m.sizes[0].w==640 && m.sizes[0].h==360);
    assert(m.rateCount==1 && m.rates[0].num==15);
    m=choices({{2560,1440},{30,1}});
    assert(m.sizeCount==3 && m.rateCount==2 && m.rates[1].num==30);
    for(unsigned w=160;w<=8000;w+=257)
        for(unsigned h=90;h<=4800;h+=181)
            for(unsigned n=1;n<=120;n++) {
                m=choices({{w,h},{n,1}});
                assert(m.sizeCount>=1 && m.sizeCount<=4 && m.rateCount>=1 && m.rateCount<=3);
                for(unsigned i=0;i<m.sizeCount;i++) {
                    const Size box=m.sizes[i];
                    assert(box.w<=w && box.h<=h && !(box.w%2) && !(box.h%2));
                    assert(box.w<=(w>=h?3840u:2160u) && box.h<=(w>=h?2160u:3840u));
                }
                for(unsigned i=0;i<m.rateCount;i++)
                    assert(m.rates[i].fps()<=n && m.rates[i].fps()<=60);
            }
    assert(keyIndex('1',2)==0 && keyIndex('2',2)==1 && keyIndex('4',4)==3);
    assert(keyIndex('0',3)==-1 && keyIndex('3',2)==-1 && keyIndex('x',3)==-1);
    assert(keyIndex(27,2)==-2 && keyIndex('q',1)==-2 && keyIndex(-1,3)==-2);
    puts("PASS video metadata, menu limits, rotation, fractional rates, key selection and cancellation");
}
