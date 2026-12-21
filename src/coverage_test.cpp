#include "coverage.h"
#include "policy.h"
#include <cassert>
#include <cstdio>
#include <random>

static void regression() {
    constexpr Box work={0,0,1920,1040};
    constexpr Box taskManager={440,138,1261,730};
    constexpr Box browser={-8,-8,1928,1048};
    DesktopCoverage primary(work);
    assert(primary.add(taskManager)==Cover::Exposed);
    assert(primary.add(browser)==Cover::Single);
    Transitions t;
    const bool hidden=primary.state()!=Cover::Exposed;
    assert(t.next(decideView(View::Maximized,hidden),1,0)==Action::Hold);
    // Alt+Tab to a smaller Task Manager while the browser stays maximized.
    assert(t.next(decideView(View::Visible,hidden),2,500)==Action::Hold);
    assert(t.next(decideView(View::Visible,hidden),2,1200)==Action::Park);
    assert(t.next(decideView(View::Visible,hidden),2,5000)==Action::Park);
    assert(t.next(decideView(View::Capture,false),3,5500)==Action::Park);
    assert(t.next(decideView(View::Visible,hidden),4,6000)==Action::Park);
    // Minimizing just the smaller window must leave the video unloaded.
    DesktopCoverage remaining(work);
    assert(remaining.add(browser)==Cover::Single);
    assert(t.next(decideView(View::Visible,remaining.state()!=Cover::Exposed),1,6100)==Action::Park);
    // Win+D. No remaining cover, even with obsolete foreground information.
    assert(t.next(decideView(View::Maximized,false),1,6101)==Action::Play);
    assert(t.next(decideView(View::Capture,true),3,6500)==Action::Play);
    assert(t.next(decideView(View::Fullscreen,false),5,7000)==Action::Hold);
    assert(t.next(decideView(View::Fullscreen,false),5,8500)==Action::Unload);
    assert(t.next(decideView(View::Visible,true),2,8510)==Action::Park);
    assert(t.next(decideView(View::Visible,false),2,8520)==Action::Play);
    puts("PASS: small foreground window over browser, capture, Win+D, game transitions");
}

static void layouts() {
    DesktopCoverage pair({0,0,1920,1040});
    assert(pair.add({0,0,960,1040})==Cover::Exposed);
    assert(pair.add({960,0,1920,1040})==Cover::Combined);
    DesktopCoverage gap({0,0,1920,1040});
    assert(gap.add({-200,0,959,1040})==Cover::Exposed);
    assert(gap.add({960,0,2200,1040})==Cover::Exposed);
    assert(gap.add({959,0,960,1040})==Cover::Combined);
    DesktopCoverage overlap({40,0,1920,1080});
    assert(overlap.add({-1920,0,0,1080})==Cover::Exposed);
    assert(overlap.add({40,-25,1010,1080})==Cover::Exposed);
    assert(overlap.add({950,0,1930,500})==Cover::Exposed);
    assert(overlap.add({1000,400,1920,1120})==Cover::Combined);
    DesktopCoverage hole({0,0,600,600});
    assert(hole.add({0,0,600,200})==Cover::Exposed);
    assert(hole.add({0,400,600,600})==Cover::Exposed);
    assert(hole.add({0,0,200,600})==Cover::Exposed);
    assert(hole.add({400,0,600,600})==Cover::Exposed);
    assert(hole.add({200,200,400,400})==Cover::Combined);
    DesktopCoverage overflow({0,0,220,100});
    for(int x=1;x<220;x+=2)assert(overflow.add({x,0,x+1,100})==Cover::Exposed);
    assert(overflow.add({0,0,220,100})==Cover::Single);
    for(unsigned mask=0;mask<64;mask++){
        WindowFacts flags={bool(mask&1),bool(mask&2),bool(mask&4),bool(mask&8),bool(mask&16),bool(mask&32)};
        assert(countsAsCover(flags)==(mask==33));
    }
    puts("PASS: tiles, taskbar, offsets, overlaps, gaps, holes, 64 flag combinations and bounded fallback");
}

// Compare each incremental decision with a simple independent grid model.
static void randomChecks() {
    std::mt19937 random(150);
    int covered=0;
    for(int n=0;n<10000;n++) {
        constexpr int w=12,h=9;
        DesktopCoverage area({0,0,w,h});
        bool grid[h][w]={};
        int pixels=0;
        for(int j=0;j<12;j++) {
            int x=int(random()%20)-6,y=int(random()%18)-6;
            Box b={x,y,x+int(random()%19),y+int(random()%15)};
            for(int row=0;row<h;row++)for(int col=0;col<w;col++)
                if(!grid[row][col] && col>=x && row>=y && col<b.right && row<b.bottom) {
                    grid[row][col]=true;++pixels;
                }
            bool full=area.add(b)!=Cover::Exposed;
            assert(full==(pixels==w*h));
            covered+=full;
        }
    }
    assert(covered>100 && covered<119900);
    puts("PASS: 120000 coverage decisions compared with a reference grid");
}
int main() {
    regression();
    layouts();
    randomChecks();
}
