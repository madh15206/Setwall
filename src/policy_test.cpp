#include "policy.h"
#include <cassert>
#include <cmath>
#include <cstdio>

int main() {
    auto full=[](const wchar_t* image) {
        return classify(0,0,1920,1080,0,0,1920,1080,false,true,image);
    };
    const auto chrome=classify(-8,-8,1928,1048,0,0,1920,1080,true,true,L"chrome.exe");
    const auto desktop=View::Visible;
    const auto game=full(L"game.exe");
    const auto snip=full(L"ScreenClippingHost.exe");
    assert(chrome==View::Maximized);
    assert(game==View::Fullscreen);
    assert(snip==View::Capture);
    assert(full(L"ScreenSketch.EXE")==snip);
    assert(full(L"SnippingTool.exe")==snip);
    assert(full(L"ShellExperienceHost.exe")==snip);
    assert(full(L"ScreenClippingHost.exe.bak")!=snip);
    assert(full(L"CHROME.EXE")==chrome);
    assert(full(L"msedge.exe")==chrome);
    assert(full(L"firefox.exe")==chrome);
    assert(classify(-2560,0,0,1440,-2560,0,0,1440,false,false,L"game.exe")==game);
    assert(classify(0,0,1920,1030,0,0,1920,1080,false,true,L"app.exe")==desktop);
    assert(classify(1920,0,3840,1030,1920,0,3840,1080,true,false,L"app.exe")==desktop);
    assert(classify(100,100,1200,900,0,0,1920,1080,false,true,L"app.exe")==desktop);

    // Exercise the same time-dependent decision logic the monitor uses.
    Transitions t;
    assert(t.next(desktop,1,0)==Action::Play);
    assert(t.next(chrome,2,1)==Action::Hold);
    assert(t.next(chrome,2,1200)==Action::Hold);
    assert(t.next(chrome,2,1201)==Action::Park);
    assert(t.next(chrome,2,300000)==Action::Park);
    assert(t.next(snip,3,300010)==Action::Park);
    assert(t.next(desktop,1,300040)==Action::Play);
    puts("PASS: long maximized tab to Show desktop");
    assert(t.next(snip,3,300050)==Action::Play);
    assert(t.next(snip,3,360050)==Action::Play);
    assert(t.next(desktop,1,360060)==Action::Play);
    assert(t.next(chrome,2,360070)==Action::Hold);
    assert(t.next(snip,3,360080)==Action::Hold);
    assert(t.next(snip,3,390080)==Action::Hold);
    assert(t.next(chrome,2,390090)==Action::Park);
    assert(t.next(desktop,1,390100)==Action::Play);
    puts("PASS: Win+Shift+S overlay from desktop and browser, including long selections");
    assert(t.next(game,4,391000)==Action::Hold);
    assert(t.next(game,4,392499)==Action::Hold);
    assert(t.next(desktop,1,392500)==Action::Play);
    assert(t.next(game,4,393000)==Action::Hold);
    assert(t.next(game,4,394500)==Action::Unload);
    assert(t.next(snip,3,395000)==Action::Unload);
    assert(t.next(game,4,397000)==Action::Unload);
    assert(t.next(desktop,1,407000)==Action::Play);
    puts("PASS: brief overlay, sustained game, snip in game, game exit");
    assert(t.next(chrome,2,408000)==Action::Hold);
    assert(t.next(desktop,1,408500)==Action::Play);
    assert(t.next(chrome,2,410000)==Action::Hold);
    assert(t.next(chrome,2,412000)==Action::Park);
    assert(t.next(game,4,414000)==Action::Unload);
    assert(t.next(chrome,2,415000)==Action::Park);
    assert(t.next(desktop,1,416000)==Action::Play);
    puts("PASS: desktop, fast minimize, browser standby, game, browser, desktop");
    assert(std::abs(systemPercent(12000000,30000,8)-0.5)<0.00001);
    assert(systemPercent(80000000,1000,8)==100);
    assert(systemPercent(0,1000,8)==0);
    puts("PASS: CPU calculations");
}
