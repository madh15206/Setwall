#include "layout.h"
#include <cassert>
#include <cstdio>
int main() {
    // Test representative shell layouts including incomplete startup states.
    using L=Layout;
    assert(chooseLayout({true,false,false,false,false,true})==L::Classic);
    assert(chooseLayout({true,true,false,false,false,true})==L::Classic);
    assert(chooseLayout({true,true,true,true,true,false})==L::Raised);
    assert(chooseLayout({true,true,true,false,true,true})==L::Raised);
    assert(chooseLayout({true,true,false,true,true,false})==L::Raised);
    assert(chooseLayout({true,true,false,false,false,false})==L::Missing);
    assert(chooseLayout({true,false,true,true,true,true})==L::Missing);
    assert(chooseLayout({true,true,false,true,false,true})==L::Missing);
    for(int mask=0;mask<64;mask++){
        ShellEvidence s={bool(mask&1),bool(mask&2),bool(mask&4),bool(mask&8),bool(mask&16),bool(mask&32)};
        auto mode=chooseLayout(s);
        if(!s.shellOwned)assert(mode==L::Missing);
        if(mode==L::Raised)assert(s.directIcons && s.shellOwned);
        if(mode==L::Classic)assert(s.classicWorker && !s.noRedirection && s.shellOwned);
    }
    puts("PASS: Explorer layout policy, 64 input combinations");
}
